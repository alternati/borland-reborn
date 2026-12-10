#!/usr/bin/env python3
"""Survey which of BCC.EXE 2.0's mapped functions are in TCC.EXE 1.01, with addresses allowed for
(exhume/skills/carry-forward, section 2).

    python3 tc101/tcc/tools/carrysurvey.py [--self] [--out-dir DIR] [--quiet]

Inputs: the originals under toolchains/ (BC20/BIN/BCC.EXE, TC101/BIN/TCC.EXE), the target
tables bc20/bcc/targets/*.tsv and, to label each table's origin (BC20 C, Turbo C 2.01 C, TASM),
the `/* target: */` and `/* compiler: */` lines of bc20/bcc/src.

A target table's header `# segment NAME base B size S org O` gives B as a FILE OFFSET in
BCC.EXE (exhume/tools/config.py load_targets); a row's offset is relative to B; the row's
segment base (CS:0) is at file B - O. For resident CODE_n tables that is the segment-table
paragraph; for ovrNNN tables it is the overlay's code start in the FBOV area (entry NNN of the
segment table is the overlay's stub).

Both executables are read whole: the MZ relocations (resident words that hold a paragraph) and
each overlay's fixup table (words after its code giving offsets of words that hold a segment
table index << 3) mark every relocated word and the segment it designates; far calls through a
stub (`9A entry stub`) are resolved through the stub's `CD 3F offset 00` entries to the
overlay function they reach, and the linker's same-overlay rewrite `90 0E E8 rel16` is read as
the same far call.

Each BCC function is decoded (iced_x86, 16-bit) and normalised: far call/jump targets, near
call targets, jumps leaving the function, relocated words, 16-bit absolute and non-BP-based
displacements and 16-bit immediates >= 100h are masked in the token used for searching and
alignment. Candidates in TCC come from 8-byte raw grams of the unmasked bytes (votes for a start
offset); a candidate is then compared position by position (exact compare), and every differing
masked field must be explained:
  * relocated words: masked, but both sides must be relocated at the same position;
  * call / jump targets: must reach the TCC function this survey pairs with the BCC target
    (checked after all pairs are known; a target whose BCC function has no pair is `callunk`);
  * data addresses ([disp16] operands): pairs BCC DS offset -> TCC DS offset form a map, built
    from the exact compares; a differing [disp16] or [reg+disp16] or imm16 is explained if it is
    the map's value for that offset, or if its delta equals the delta of the nearest mapped
    offsets below or above it (piecewise constant DGROUP shift);
  * words that point into the function itself (switch tables, cs:[bx+table]) explained if they
    differ by exactly the function's own move.
Anything else is a real difference. `same` = exact compare, nothing unexplained, no call that
reaches a different function. Rows not `same` are aligned (difflib over tokens) inside the TCC
region left between the `same` neighbours of their own module, giving `similar` (score =
2*matched/(bcc+tcc instructions) >= 0.5) or `absent`.

Writes tc101/tcc/map/carry.tsv and tc101/tcc/map/tcc-segments.tsv (not with --self unless
--out-dir is given) and prints a summary. --self compares BCC.EXE with itself (control: every
row must be `same` at its own offset)."""
import argparse, bisect, collections, difflib, re, struct, sys
from pathlib import Path
from iced_x86 import Decoder, Code, Mnemonic, OpKind, Register

HERE = Path(__file__).resolve().parent
TCCDIR = HERE.parent
REPO = TCCDIR.parent.parent
BCCDIR = REPO / 'bc20' / 'bcc'
K = 8            # gram length for candidates
MAXOCC = 24      # grams occurring more often than this in TCC do not vote
w16 = lambda d, i: struct.unpack_from('<H', d, i)[0]

BRANCH_KINDS = {OpKind.NEAR_BRANCH16}
ADDRK = ('abs', 'disp', 'imm', 'cabs', 'cdisp')


class Exe:
    def __init__(self, path):
        d = self.d = Path(path).read_bytes()
        self.path = str(path)
        self.hdr = w16(d, 8) * 16
        cblp, cp = w16(d, 2), w16(d, 4)
        self.end = (cp - 1) * 512 + cblp if cblp else cp * 512
        self.reloc = {}         # file position of a relocated word -> file offset of the paragraph it designates
        self.mzrel = set()
        for k in range(w16(d, 6)):
            off, seg = struct.unpack_from('<HH', d, w16(d, 0x18) + 4 * k)
            at = self.hdr + seg * 16 + off
            self.reloc[at] = self.hdr + w16(d, at) * 16
            self.mzrel.add(at)
        if d[self.end:self.end + 4] != b'FBOV':
            sys.exit(f'{path}: no FBOV block')
        tab, n = struct.unpack_from('<II', d, self.end + 8)
        self.ents = [struct.unpack_from('<4H', d, tab + 8 * i) for i in range(n)]
        self.segs, self.stubs = [], {}
        self.fixflags = collections.Counter()
        for i, (para, size, flags, aux) in enumerate(self.ents):
            f = self.hdr + para * 16
            if flags == 3:
                if d[f:f + 2] != b'\xcd\x3f':
                    sys.exit(f'{path}: entry {i} is not a stub')
                fo, = struct.unpack_from('<I', d, f + 4)
                cs, rs, ne = struct.unpack_from('<3H', d, f + 8)
                o = self.end + 0x10 + fo
                ents = [w16(d, f + 0x20 + 5 * k + 2) for k in range(ne)]
                for p in range(o + cs, o + cs + rs, 2):
                    at = o + w16(d, p)
                    enc = w16(d, at)
                    self.fixflags[enc & 7] += 1
                    # flags 0 in BCC.EXE; TCC.EXE's overlays mostly carry 4 (same index << 3)
                    if enc & 3 or (enc >> 3) >= n:
                        sys.exit(f'{path}: overlay {i} fixup at {at:#x} unsupported ({enc:#x})')
                    self.reloc[at] = self.hdr + self.ents[enc >> 3][0] * 16
                s = dict(index=i, kind='overlay', name=f'ovr{i:03d}', file=o, cs=o, size=cs, stub=f,
                         stubsize=size, entries=ents, nrel=rs // 2, code=cs > 0)
                self.stubs[f] = s
            else:
                # resident entry: (paragraph, end offset, flags, start offset); code runs CS:start..CS:end
                kind = {1: 'code', 0: 'data', 4: 'other'}.get(flags, f'flags{flags}')
                ext = 0 if size == 0xFFFF else max(0, size - aux)
                s = dict(index=i, kind=kind, name=f'seg{i:03d}', file=f + aux, cs=f, size=ext,
                         stub=None, stubsize=0, entries=[], nrel=0, code=(flags == 1 and ext > 0))
            self.segs.append(s)
        # DGROUP: the data entry whose paragraph is the initial SS
        ss = w16(d, 0x0E)
        self.dgroup = next((s for s in self.segs if s['kind'] == 'data' and s['cs'] == self.hdr + ss * 16), None)
        nrel_res = sum(1 for p in self.reloc if p < self.end)
        cod = sorted((s for s in self.segs if s['code']), key=lambda s: (s['file'], -s['size']))
        self.code = []
        for s in cod:     # keep the largest of entries sharing a start (a 1-byte entry inside another)
            if self.code and s['file'] < self.code[-1]['file'] + self.code[-1]['size'] and s['kind'] != 'overlay':
                continue
            self.code.append(s)
        self.codestarts = [s['file'] for s in self.code]
        self.nrel_res = nrel_res

    def seg_at(self, pos):
        k = bisect.bisect_right(self.codestarts, pos) - 1
        if k >= 0 and pos < self.code[k]['file'] + self.code[k]['size']:
            return self.code[k]
        return None

    def resolve_far(self, segbase, off):
        s = self.stubs.get(segbase)
        if s is not None:
            k, r = divmod(off - 0x20, 5)
            if r == 0 and 0 <= k < len(s['entries']):
                return s['file'] + s['entries'][k]
            return ('stub?', s['index'], off)
        return segbase + off


def decoder(exe, start, end):
    return Decoder(16, exe.d[start:end], ip=0)


def one(exe, dec, base, pos, end, cs, fs, fe):
    """Decode one instruction at file pos (dec covers exe.d[base:...]); returns
    (pos, len, key, fields); fields are (kind, field position, size, value)."""
    d = exe.d
    if d[pos:pos + 3] == b'\x90\x0e\xe8' and pos + 5 <= end:
        # TLINK's rewrite of a far call into the same overlay/segment (same size as 9A)
        rel = struct.unpack_from('<h', d, pos + 3)[0]
        return (pos, 5, b'FARCALL', [('far', pos + 1, 4, cs + ((pos + 5 - cs + rel) & 0xFFFF), 'nop')])
    if d[pos:pos + 2] == b'\x0e\xe8' and pos + 4 <= end:
        # the compiler's own `push cs; call near` to a far function in its segment (4 bytes)
        rel = struct.unpack_from('<h', d, pos + 2)[0]
        return (pos, 4, b'FARCALL', [('far', pos + 2, 2, cs + ((pos + 4 - cs + rel) & 0xFFFF), 'pushcs')])
    dec.position = pos - base
    dec.ip = (pos - cs) & 0xFFFF
    ins = dec.decode()
    n = ins.len
    if ins.code == Code.INVALID or pos + n > end or n == 0:
        return (pos, 1, b'?' + d[pos:pos + 1], [])
    raw = bytearray(d[pos:pos + n])
    fields, kinds, masked = [], [], set()
    if ins.op0_kind == OpKind.FAR_BRANCH16:
        sp = pos + n - 2
        if sp in exe.reloc:
            tgt = exe.resolve_far(exe.reloc[sp], w16(d, pos + n - 4))
            key = b'FARCALL' if ins.mnemonic == Mnemonic.CALL else b'FARJMP'
            return (pos, n, key, [('far', pos + n - 4, 4, tgt, '9a')])
    if ins.op0_kind == OpKind.NEAR_BRANCH16:
        tgt = cs + ins.near_branch16
        dsz = 2 if n >= 3 and raw[-3] in (0xE8, 0xE9) else 1
        if ins.mnemonic == Mnemonic.CALL or not (fs <= tgt < fe):
            fields.append(('near', pos + n - dsz, dsz, tgt))
            masked.update(range(n - dsz, n)); kinds.append('n')
        else:
            # internal branch: decode() replaces the displacement by the target's instruction
            # distance, so code that grew or shrank elsewhere does not change the token
            fields.append(('ibr', pos + n - dsz, dsz, tgt))
            masked.update(range(n - dsz, n)); kinds.append('b')
    for p in range(pos, pos + n - 1):
        if p in exe.reloc:
            fields.append(('seg', p, 2, exe.reloc[p])); masked.update((p - pos, p - pos + 1)); kinds.append('s')
    if ins.op0_kind != OpKind.NEAR_BRANCH16:
        co = dec.get_constant_offsets(ins)
        if co.displacement_size == 2:
            dp = co.displacement_offset
            v = w16(d, pos + dp)
            cs_ = ins.memory_segment == Register.CS
            if ins.memory_segment in (Register.ES, Register.SS):
                # es:[n] / es:[bx+n]: an offset into a far (paragraph) structure, a constant
                k = None
            elif ins.memory_base == Register.NONE and ins.memory_index == Register.NONE:
                k = 'cabs' if cs_ else 'abs'
            elif ins.memory_base in (Register.BP,) or ins.memory_index == Register.BP:
                k = None
            else:
                k = 'cdisp' if cs_ else 'disp'
            if k and (pos + dp) not in exe.reloc:
                fields.append((k, pos + dp, 2, v))
                if k in ('abs', 'cabs') or v >= 0x100:
                    masked.update((dp, dp + 1)); kinds.append(k[0])
        for io, isz in ((co.immediate_offset, co.immediate_size), (co.immediate_offset2, co.immediate_size2)):
            if isz == 2 and (pos + io) not in exe.reloc:
                v = w16(d, pos + io)
                fields.append(('imm', pos + io, 2, v))
                if v >= 0x100:
                    masked.update((io, io + 1)); kinds.append('i')
    for m in masked:
        raw[m] = 0
    return (pos, n, bytes(raw) + b'#' + ''.join(kinds).encode(), fields)


def decode(exe, start, end, cs, fs=None, fe=None):
    fs = start if fs is None else fs
    fe = end if fe is None else fe
    dec = decoder(exe, start, end)
    out, p = [], start
    while p < end:
        i = one(exe, dec, start, p, end, cs, fs, fe)
        out.append(i)
        p += i[1]
    at = {i[0]: k for k, i in enumerate(out)}
    for k, (p, n, key, fields) in enumerate(out):
        for f in fields:
            if f[0] == 'ibr':
                j = at.get(f[3])
                if j is None:      # into the middle of an instruction: keep the raw displacement
                    key = key + b'@raw' + exe.d[f[1]:f[1] + f[2]]
                else:
                    key = key + b'@' + str(j - k).encode()
                out[k] = (p, n, key, fields)
    return out


def decode_n(exe, start, limit, cs, n):
    """The first n instructions from start (function bounds taken as their own extent)."""
    first = decode(exe, start, limit, cs, start, limit)
    if len(first) < n:
        return None
    end = first[n - 1][0] + first[n - 1][1]
    return decode(exe, start, end, cs)


# ---------------------------------------------------------------- inputs

def load_tables():
    tables = []
    for t in sorted((BCCDIR / 'targets').glob('*.tsv')):
        base = size = org = None
        rows = []
        for l in open(t):
            m = re.match(r'# segment \S+ base 0x([0-9A-Fa-f]+) size 0x([0-9A-Fa-f]+)(?: org 0x([0-9A-Fa-f]+))?', l)
            if m:
                base, size, org = int(m.group(1), 16), int(m.group(2), 16), int(m.group(3) or '0', 16)
                continue
            if l.startswith('#') or not l.strip():
                continue
            f = l.rstrip('\n').split('\t')
            rows.append((f[0], f[1], int(f[2], 16), int(f[3], 16)))
        name = t.stem
        m = re.match(r'(CODE_\d+|ovr\d{3})_(.+)$', name)
        tables.append(dict(name=name, seg=m.group(1), module=m.group(2), base=base, size=size, org=org,
                           cs=base - org, rows=rows))
    return tables


def load_origins():
    """table name -> (origin, source file) from bc20/bcc/src."""
    out = {}
    for p in (BCCDIR / 'src').rglob('*'):
        if p.suffix.upper() not in ('.C', '.ASM') or not p.is_file():
            continue
        text = p.read_text(encoding='latin1')
        origin = 'TASM' if p.suffix.upper() == '.ASM' else (
            'TC201' if re.search(r'/\*\s*compiler:\s*TC201\s*\*/', text) else 'BC20')
        for m in re.finditer(r'/\*\s*target:\s*(\w+)\s*\*/', text):
            out.setdefault(m.group(1), (origin, str(p.relative_to(BCCDIR / 'src'))))
        for m in re.finditer(r';\s*target:\s*(\w+)', text):
            out.setdefault(m.group(1), (origin, str(p.relative_to(BCCDIR / 'src'))))
    return out


# ---------------------------------------------------------------- comparison

def selfip(bv, tv, ctx):
    """A word pointing into the function itself (a switch table, cs:[bx+table]): it must point
    to the corresponding instruction of the TCC function (same index), or, for a point that is
    not an instruction start, move by the function's own move when both are the same size."""
    if bv in ctx['ipmap']:
        return tv == ctx['ipmap'][bv]
    if not (ctx['bip0'] <= bv <= ctx['bip0'] + ctx['bsize']) or ctx['bsize'] != ctx['tsize']:
        return False
    return tv == (bv - ctx['bip0'] + ctx['tip0']) & 0xFFFF


def exact(B, T, r, t, seg):
    """Compare row r instruction by instruction with the TCC code at t (as many instructions
    as the BCC function has). Returns None if TCC has too few instructions there, else a dict:
    hard (instruction indexes whose tokens differ), pairs (address-like operands that differ,
    classified later), calls (far/near targets), callform (`push cs; call near` against
    `call far`), tsize (the TCC extent of those instructions)."""
    bins = r['ins']
    tcs = seg['cs']
    limit = min(seg['file'] + seg['size'], t + r['size'] + r['size'] // 4 + 16)
    # trailing bytes that did not decode within the BCC row (an instruction cut by the row's
    # end: data after the code) are taken as the same number of bytes on the TCC side
    m = len(bins)
    for j in range(max(0, len(bins) - 8), len(bins)):
        if bins[j][2][:1] == b'?':
            m = j
            break
    tail = r['bstart'] + r['size'] - (bins[m - 1][0] + bins[m - 1][1] if m else r['bstart'])
    if m:
        body = decode_n(T, t, limit, tcs, m)
        if body is None:
            return None
        tend = body[-1][0] + body[-1][1] + tail
    else:
        tend = t + tail
    if tend > seg['file'] + seg['size']:
        return None
    tins = decode(T, t, tend, tcs)
    if len(tins) < len(bins):
        return None
    tsize = tend - t
    ctx = dict(bip0=r['bstart'] - r['bcs'], bsize=r['size'], tip0=t - tcs, tsize=tsize,
               ipmap={b[0] - r['bcs']: (x[0] - tcs) & 0xFFFF for b, x in zip(bins, tins)})
    ctx['ipmap'][r['bstart'] + r['size'] - r['bcs']] = (t + tsize - tcs) & 0xFFFF
    hard, pairs, calls, callform = set(), [], [], set()
    nseg = 0
    for k, ((bp, bn, bkey, bf), (tp, tn, tkey, tf)) in enumerate(zip(bins, tins)):
        if bkey == tkey and len(bf) == len(tf):
            # equal tokens: same opcode bytes, the same fields relocated, branches to the same
            # instruction; what is left to check is the masked fields' values
            for bfl, tfl in zip(bf, tf):
                bk, bv, tk, tv = bfl[0], bfl[3], tfl[0], tfl[3]
                if bk != tk:
                    hard.add(k); continue
                if bk == 'far':
                    calls.append((k, bv, tv))
                    if bfl[4] != tfl[4] and 'pushcs' in (bfl[4], tfl[4]):
                        callform.add(k)
                elif bk == 'near':
                    calls.append((k, bv, tv))
                elif bk == 'ibr':
                    pass
                elif bk == 'seg':
                    nseg += 1
                elif bv != tv or bk == 'abs':
                    pairs.append((k, bk, bv, tv))
        elif bn == tn:
            # byte fallback (data decoded as code): each differing byte must lie in a word
            # pointing into the function itself, relocations at the same places
            bb, tb = B.d[bp:bp + bn], T.d[tp:tp + bn]
            q, ok = 0, True
            while q < bn:
                if bb[q] == tb[q] and ((bp + q) in B.reloc) == ((tp + q) in T.reloc):
                    q += 1; continue
                found = False
                for a in (q, q - 1):
                    if a < 0 or bp + a + 2 > r['bstart'] + r['size'] or tp + a + 2 > t + tsize:
                        continue
                    if selfip(w16(B.d, bp + a), w16(T.d, tp + a), ctx):
                        found = True; q = a + 2; break
                if not found:
                    ok = False; break
            if not ok:
                hard.add(k)
        else:
            hard.add(k)
    return dict(hard=hard, pairs=pairs, calls=calls, callform=callform, nseg=nseg, t=t, tcs=tcs,
                tsize=tsize, ctx=ctx, seg=seg)


class DataMap:
    def __init__(self):
        self.votes = collections.defaultdict(collections.Counter)
        self.map, self.keys = {}, []

    def add(self, b, t):
        self.votes[b][t] += 1

    def build(self):
        self.map = {}
        for b, c in self.votes.items():
            (t, n), tot = c.most_common(1)[0], sum(c.values())
            if n * 2 > tot:
                self.map[b] = t
        self.keys = sorted(self.map)

    def explains(self, b, t):
        if self.map.get(b) == t:
            return 'map'
        if b in self.map:
            return None
        k = bisect.bisect_left(self.keys, b)
        for j in (k - 1, k):
            if 0 <= j < len(self.keys):
                b0 = self.keys[j]
                if (self.map[b0] - b0) & 0xFFFF == (t - b) & 0xFFFF:
                    return 'near'
        return None


def dsctx(r):
    """Which DS a row's [disp16] operands are taken in. CODE_2 (the heap, EMS/XMS and overlay
    manager) addresses its own segments' data through DS (BCC ds:[2Ah..59h] there map to TCC
    +60h while DGROUP's low offsets map to themselves), so it gets a map of its own; every other
    row (overlays: compiler output; the run-time library) is taken with DS = DGROUP."""
    return 'CODE_2' if r['seg'] == 'CODE_2' else 'DGROUP'


class DataMaps:
    def __init__(self):
        self.maps = collections.defaultdict(DataMap)

    def add(self, r, b, t):
        self.maps[dsctx(r)].add(b, t)

    def build(self):
        for m in self.maps.values():
            m.build()

    def explains(self, r, b, t):
        m = self.maps.get(dsctx(r))
        return m.explains(b, t) if m else None

    def __len__(self):
        return sum(len(m.map) for m in self.maps.values())


def classify(res, r, dm):
    """Turn pairs into explained address differences or real differences."""
    soft = collections.Counter()
    diffins = set(res['hard'])
    naddr = collections.Counter()      # how each differing address-like operand was explained
    for k, kind, bv, tv in res['pairs']:
        if bv == tv:
            continue
        if selfip(bv, tv, res['ctx']):
            naddr['self'] += 1; continue
        how = dm.explains(r, bv, tv) if kind in ('abs', 'disp', 'imm') else None
        if how:
            naddr[f'{kind}-{how}'] += 1; continue
        soft[kind] += 1; diffins.add(k)
    return diffins, soft, naddr


# ---------------------------------------------------------------- main survey

def build_index(T):
    idx = {}
    for s in T.code:
        d = T.d
        for p in range(s['file'], s['file'] + s['size'] - K + 1):
            g = d[p:p + K]
            v = idx.get(g)
            if v is None:
                idx[g] = p
            elif type(v) is int:
                idx[g] = [v, p]
            elif len(v) <= MAXOCC:
                v.append(p)
    return idx


def votes_for(r, B, idx):
    mask = bytearray(r['size'])
    for (p, n, key, fields) in r['ins']:
        for f in fields:
            if f[0] == 'ibr':
                continue
            for q in range(f[1], f[1] + f[2]):
                mask[q - r['bstart']] = 1
        if key == b'FARCALL':
            for q in range(p, p + n):
                mask[q - r['bstart']] = 1
    d = B.d
    votes = collections.Counter()
    run = 0
    for i in range(r['size']):
        run = run + 1 if not mask[i] else 0
        if run >= K:
            p = i - K + 1
            v = idx.get(d[r['bstart'] + p:r['bstart'] + p + K])
            if v is None:
                continue
            if type(v) is int:
                votes[v - p] += 1
            elif len(v) <= MAXOCC:
                for q in v:
                    votes[q - p] += 1
    return votes


def survey(B, T, quiet=False):
    log = (lambda *a: None) if quiet else (lambda *a: print(*a, file=sys.stderr))
    tables = load_tables()
    rows = []
    for tb in tables:
        for (name, listing, off, size) in tb['rows']:
            r = dict(table=tb['name'], seg=tb['seg'], module=tb['module'], name=name, listing=listing,
                     bstart=tb['base'] + off, size=size, bcs=tb['cs'])
            rows.append(r)
    log(f'{len(rows)} rows in {len(tables)} tables')
    for r in rows:
        r['ins'] = decode(B, r['bstart'], r['bstart'] + r['size'], r['bcs'])
    idx = build_index(T)
    log(f'TCC gram index: {len(idx)} grams')

    # pass 1: vote candidates, exact compares
    for r in rows:
        v = votes_for(r, B, idx)
        r['votes'] = v
        cands = [c for c, n in v.most_common(6) if n >= 1]
        r['cands'] = []
        for c in cands:
            s = T.seg_at(c)
            if s is None:
                continue
            res = exact(B, T, r, c, s)
            if res is None:
                continue
            res['votes'] = v[c]
            r['cands'].append(res)
    dm = DataMaps()
    for r in rows:
        for res in r['cands']:
            if not res['hard']:
                for k, kind, bv, tv in res['pairs']:
                    if kind == 'abs':
                        dm.add(r, bv, tv)
    dm.build()
    log(f'data map: {len(dm)} DS offsets')

    def is_same(r, res):
        if res['hard'] or res['callform'] or res['tsize'] != r['size']:
            return False
        diffins, soft, naddr = classify(res, r, dm)
        return not diffins

    # pass 2: choose among exact candidates using module context, propagate to neighbours
    bytable = collections.defaultdict(list)
    for r in rows:
        bytable[r['table']].append(r)
    for tname, trs in bytable.items():
        trs.sort(key=lambda r: r['bstart'])
        segw = collections.Counter()
        for r in trs:
            good = [c for c in r['cands'] if is_same(r, c)]
            if len(good) == 1:
                segw[good[0]['seg']['index']] += r['size']
        if not segw:
            for r in trs:
                if r['cands']:
                    segw[r['cands'][0]['seg']['index']] += r['cands'][0]['votes']
        major = segw.most_common(1)[0][0] if segw else None
        for r in trs:
            good = [c for c in r['cands'] if is_same(r, c)]
            r['pick'] = None
            if len(good) == 1:
                r['pick'] = good[0]
            elif good:
                inm = [c for c in good if c['seg']['index'] == major]
                r['pick'] = (inm or good)[0] if len(inm) <= 1 else None
                r['multi'] = [c['t'] for c in (inm or good)]
        for r in trs:
            r['major'] = major
    # propagate along each BCC segment (its modules in link order): a row's predicted place is
    # its same neighbour's place plus the BCC distance between them
    byseg = collections.defaultdict(list)
    for r in rows:
        byseg[r['seg']].append(r)
    for sname, trs in byseg.items():
        trs.sort(key=lambda r: (r['bstart'], r['size']))
        changed = True
        while changed:
            changed = False
            for i, r in enumerate(trs):
                if r['pick'] is not None:
                    continue
                preds = []
                if i > 0 and trs[i - 1]['pick'] is not None:
                    p = trs[i - 1]
                    preds.append(p['pick']['t'] + (r['bstart'] - p['bstart']))
                if i + 1 < len(trs) and trs[i + 1]['pick'] is not None:
                    n = trs[i + 1]
                    preds.append(n['pick']['t'] - (n['bstart'] - r['bstart']))
                for c in preds:
                    s = T.seg_at(c)
                    if s is None:
                        continue
                    res = exact(B, T, r, c, s)
                    if res is None:
                        continue
                    res['votes'] = r['votes'].get(c, 0)
                    if is_same(r, res):
                        r['pick'] = res; changed = True; break

    # pass 3: same rows
    for r in rows:
        r['status'] = None
        if r['pick'] is not None:
            diffins, soft, naddr = classify(r['pick'], r, dm)
            r.update(status='same', t=r['pick']['t'], tsize=r['pick']['tsize'], tseg=r['pick']['seg'], score=1.0,
                     ndiff=0, naddr=naddr, kinds='')

    # pass 4: align the rest between same neighbours in their module's TCC segment
    occupied = collections.defaultdict(list)
    for r in rows:
        if r['status'] == 'same':
            occupied[r['tseg']['index']].append((r['t'], r['t'] + r['tsize']))
    for k in occupied:
        occupied[k].sort()
    segby = {s['index']: s for s in T.segs}

    def clip(si, lo, hi, anchor):
        """Shrink [lo,hi) to the free stretch of segment si around anchor."""
        for a, b in occupied.get(si, []):
            if b <= anchor:
                lo = max(lo, b)
            elif a >= anchor:
                hi = min(hi, a)
        return lo, hi

    def align_run(run, lo, hi, si):
        s = segby[si]
        lo, hi = max(lo, s['file']), min(hi, s['file'] + s['size'])
        if hi - lo < 1:
            return
        tins = decode(T, lo, hi, s['cs'])
        bins, owner = [], []
        for j, r in enumerate(run):
            bins.extend(r['ins']); owner.extend([j] * len(r['ins']))
        sm = difflib.SequenceMatcher(None, [i[2] for i in bins], [i[2] for i in tins], autojunk=False)
        bmap = {}
        for a, b, n in sm.get_matching_blocks():
            for q in range(n):
                bmap[a + q] = b + q
        starts = {}
        first = 0
        for j, r in enumerate(run):
            ks = [q for q in range(first, first + len(r['ins'])) if q in bmap]
            r['_m'] = ks
            if ks:
                b0 = ks[0]
                starts[j] = max(lo, tins[bmap[b0]][0] - (bins[b0][0] - r['bstart']))
            first += len(r['ins'])
        found = sorted(starts)
        for x, j in enumerate(found):
            r = run[j]
            ts = starts[j]
            if x > 0:
                pj = found[x - 1]
                ts = max(ts, starts[pj] + 1)
                starts[j] = ts
            ks = r['_m']
            if x + 1 < len(found):
                te = starts[found[x + 1]]
            else:
                bl = ks[-1]
                te = min(hi, tins[bmap[bl]][0] + tins[bmap[bl]][1] + (r['bstart'] + r['size'] - bins[bl][0] - bins[bl][1]))
            if te <= ts:
                continue
            m = sum(1 for q in ks if ts <= tins[bmap[q]][0] < te)
            lt = sum(1 for i in tins if ts <= i[0] < te)
            lb = len(r['ins'])
            score = 2 * m / (lb + lt) if lb + lt else 0
            if r.get('tcand') is None or score > r['tcand'][3]:
                r.update(tcand=(ts, te - ts, s, score, max(lb, lt) - m))

    for sname, trs in byseg.items():
        i = 0
        while i < len(trs):
            if trs[i]['status'] == 'same':
                i += 1; continue
            j = i
            while j + 1 < len(trs) and trs[j + 1]['status'] != 'same':
                j += 1
            run = trs[i:j + 1]
            prv = trs[i - 1] if i > 0 else None
            nxt = trs[j + 1] if j + 1 < len(trs) else None
            span = run[-1]['bstart'] + run[-1]['size'] - run[0]['bstart']
            slack = span // 2 + 64
            si = None
            lo = hi = None
            if (prv is not None and nxt is not None and prv['tseg']['index'] == nxt['tseg']['index']
                    and nxt['t'] > prv['t'] + prv['tsize']):
                si, lo, hi = prv['tseg']['index'], prv['t'] + prv['tsize'], nxt['t']
            elif prv is not None:
                si, lo = prv['tseg']['index'], prv['t'] + prv['tsize']
                lo, hi = clip(si, lo, lo + span + slack, lo)
            elif nxt is not None:
                si, hi = nxt['tseg']['index'], nxt['t']
                lo, hi = clip(si, hi - span - slack, hi, hi - 1)
            else:
                # no same neighbour: the best voted candidate of the run, in the module's segment
                best = None
                for r in run:
                    for res in r['cands']:
                        if best is None or res['votes'] > best[0]:
                            best = (res['votes'], res['t'] - (r['bstart'] - run[0]['bstart']), res['seg']['index'])
                if best and best[0] >= 2:
                    si = best[2]
                    lo, hi = clip(si, best[1] - slack, best[1] + span + slack, max(best[1], segby[si]['file']))
            if si is not None and lo is not None and hi > lo:
                if hi - lo > 4 * span + 512:
                    hi = lo + 4 * span + 512
                align_run(run, lo, hi, si)
            # a row that aligns badly here may have moved: try its own best voted candidate
            for r in run:
                tc = r.get('tcand')
                if (tc is None or tc[3] < 0.5) and r['cands']:
                    best = max(r['cands'], key=lambda c: c['votes'])
                    if best['votes'] >= 2:
                        sv = best['seg']
                        old = r.get('tcand')
                        r.pop('tcand', None)
                        align_run([r], best['t'] - 32, best['t'] + r['size'] + r['size'] // 2 + 64, sv['index'])
                        if old is not None and (r.get('tcand') is None or r['tcand'][3] < old[3]):
                            r['tcand'] = old
            i = j + 1

    for r in rows:
        if r['status'] == 'same':
            continue
        tc = r.get('tcand')
        # a same-length candidate with only a few real differences is reported from the exact compare
        ex = None
        cands = list(r['cands'])
        if tc:
            res = exact(B, T, r, tc[0], tc[2])
            if res is not None:
                cands.append(res)
        for res in cands:
            diffins, soft, naddr = classify(res, r, dm)
            diffins = diffins | res['callform']
            if len(diffins) <= max(1, len(r['ins']) // 10):
                if ex is None or len(diffins) < len(ex[1]):
                    ex = (res, diffins, soft, naddr)
        if ex is not None:
            res, diffins, soft, naddr = ex
            nins = len(r['ins'])
            kinds = dict(soft)
            if res['hard']:
                kinds['code'] = len(res['hard'])
            if res['callform']:
                kinds['callform'] = len(res['callform'])
            if not diffins and res['tsize'] == r['size']:
                r.update(status='same', pick=res, t=res['t'], tsize=res['tsize'], tseg=res['seg'], score=1.0,
                         ndiff=0, naddr=naddr, kinds='')
                continue
            r.update(status='similar', t=res['t'], tsize=res['tsize'], tseg=res['seg'],
                     score=round(1 - len(diffins) / max(1, nins), 3), ndiff=len(diffins), naddr=naddr,
                     kinds=','.join(f'{k}:{v}' for k, v in sorted(kinds.items())), exactres=res)
        elif tc and tc[3] >= 0.5:
            r.update(status='similar', t=tc[0], tsize=tc[1], tseg=tc[2], score=round(tc[3], 3), ndiff=tc[4],
                     naddr='', kinds='aligned')
        else:
            kinds = ''
            if r['size'] < K and not r['cands']:
                # too short to place without a same neighbour; say how often its bytes occur
                pat = B.d[r['bstart']:r['bstart'] + r['size']]
                kinds = f'tiny:{sum(T.d[s["file"]:s["file"] + s["size"]].count(pat) for s in T.code)}'
            r.update(status='absent', t=None, tsize=None, tseg=None, score=round(tc[3], 3) if tc else 0.0,
                     ndiff='', naddr='', kinds=kinds)

    # pass 4b: an aligned row's start is only as good as its first matched instruction; where
    # callers compared instruction by instruction call one TCC address for its BCC start, and
    # that address lies just before or inside the aligned range, take it as the start
    cvotes = collections.defaultdict(collections.Counter)
    for r in rows:
        res = r.get('pick') if r['status'] == 'same' else r.get('exactres')
        if res is not None:
            for k, bt, tt in res['calls']:
                if isinstance(bt, int) and isinstance(tt, int):
                    cvotes[bt][tt] += 1
    nref = 0
    for f in rows:
        if f['status'] != 'similar' or f['kinds'] != 'aligned' or f['bstart'] not in cvotes:
            continue
        tt, n = cvotes[f['bstart']].most_common(1)[0]
        end = f['t'] + f['tsize']
        if tt == f['t'] or not (f['t'] - 256 <= tt < end) or T.seg_at(tt) is not f['tseg']:
            continue
        if any(a <= tt < b for a, b in occupied.get(f['tseg']['index'], [])):
            continue
        tins = decode(T, tt, end, f['tseg']['cs'])
        sm = difflib.SequenceMatcher(None, [i[2] for i in f['ins']], [i[2] for i in tins], autojunk=False)
        m = sum(b[2] for b in sm.get_matching_blocks())
        lb, lt = len(f['ins']), len(tins)
        f.update(t=tt, tsize=end - tt, score=round(2 * m / (lb + lt), 3), ndiff=max(lb, lt) - m,
                 kinds='aligned,start-by-calls')
        nref += 1
    log(f'aligned starts moved to their callers\' target: {nref}')

    # pass 5: calls must reach the paired function
    rows_by_b = sorted(rows, key=lambda r: r['bstart'])
    bstarts = [r['bstart'] for r in rows_by_b]

    def expected(bt):
        if not isinstance(bt, int):
            return None, None
        k = bisect.bisect_right(bstarts, bt) - 1
        if k < 0:
            return None, None
        f = rows_by_b[k]
        if bt >= f['bstart'] + f['size'] or f['status'] == 'absent':
            return f if bt < f['bstart'] + f['size'] else None, None
        if bt == f['bstart']:
            return f, f['t']
        if f['status'] == 'same':
            return f, f['t'] + (bt - f['bstart'])
        return f, None
    ncall = collections.Counter()
    for r in rows:
        res = r.get('pick') if r['status'] == 'same' else r.get('exactres')
        r['callbad'] = r['callunk'] = 0
        if res is None:
            continue
        bad = set()
        for k, bt, tt in res['calls']:
            f, e = expected(bt)
            if e is None:
                r['callunk'] += 1; ncall['unk'] += 1
            elif e == tt:
                ncall['ok'] += 1
            else:
                r['callbad'] += 1; ncall['bad'] += 1; bad.add(k)
        if bad and r['status'] == 'same':
            n = len(bad)
            r.update(status='similar', score=round(1 - n / max(1, len(r['ins'])), 3), ndiff=n,
                     kinds=f'call:{n}')
        elif bad:
            r['kinds'] = (r['kinds'] + ',' if r['kinds'] else '') + f'call:{len(bad)}'
            r['ndiff'] += len(bad)
    return rows, tables, dm, ncall


# ---------------------------------------------------------------- reports

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--self', action='store_true', help='control: compare BCC.EXE with itself')
    ap.add_argument('--out-dir', help='where to write carry.tsv and tcc-segments.tsv (default tc101/tcc/map)')
    ap.add_argument('--quiet', action='store_true')
    a = ap.parse_args()
    B = Exe(REPO / 'toolchains/BC20/BIN/BCC.EXE')
    T = Exe(REPO / ('toolchains/BC20/BIN/BCC.EXE' if a.self else 'toolchains/TC101/BIN/TCC.EXE'))
    rows, tables, dm, ncall = survey(B, T, a.quiet)
    origins = load_origins()
    out = Path(a.out_dir) if a.out_dir else (None if a.self else TCCDIR / 'map')
    tname = 'BCC.EXE (control)' if a.self else 'TCC.EXE'

    stat = collections.Counter(r['status'] for r in rows)
    byts = collections.Counter()
    for r in rows:
        byts[r['status']] += r['size']
    total = sum(r['size'] for r in rows)
    print(f'BCC.EXE rows {len(rows)} ({total:#x} = {total} bytes) against {tname}')
    for st in ('same', 'similar', 'absent'):
        print(f'  {st:8} {stat[st]:5} functions  {byts[st]:7} BCC bytes ({100 * byts[st] / total:5.1f}%)')
    interp = [r for r in rows if r['status'] == 'same' and isinstance(r['naddr'], collections.Counter)
              and any(k.endswith('-near') for k in r['naddr'])]
    noaddr = [r for r in rows if r['status'] == 'same' and not r['naddr']]
    print(f'  of the same: {len(noaddr)} with no differing operand at all; {len(interp)} '
          f'({sum(r["size"] for r in interp)} bytes) rely on an interpolated data address '
          '(delta of the nearest mapped DS offset), the rest on mapped DS offsets or self-pointers')
    sim = [r for r in rows if r['status'] == 'similar']
    for lo in (0.95, 0.9, 0.8, 0.5):
        print(f'  similar with score >= {lo}: {sum(1 for r in sim if r["score"] >= lo)} '
              f'({sum(r["size"] for r in sim if r["score"] >= lo)} bytes)')
    tcov = sum(r['tsize'] for r in rows if r['status'] != 'absent')
    tcode = sum(s['size'] for s in T.code)
    print(f'  TCC bytes covered by same+similar: {tcov} of {tcode} code bytes ({100 * tcov / tcode:.1f}%)')
    print(f'  calls checked: {ncall["ok"]} reach the paired function, {ncall["bad"]} do not, '
          f'{ncall["unk"]} unverifiable (target unpaired); data map {len(dm)} DS offsets')
    if a.self:
        place = sum(1 for r in rows if r['status'] == 'same' and r['t'] == r['bstart'])
        print(f'CONTROL: {place}/{len(rows)} same at their own offset')

    # overlaps in TCC claimed twice
    claims = sorted((r['t'], r['t'] + r['tsize'], r['name']) for r in rows if r['status'] != 'absent')
    ov = [(x, y) for x, y in zip(claims, claims[1:]) if y[0] < x[1]]
    print(f'  TCC ranges claimed by two rows: {len(ov)}' + (
        '  e.g. ' + '; '.join(f'{x[2]}/{y[2]} at {y[0]:#x}' for x, y in ov[:5]) if ov else ''))

    # per origin
    print('\nBy origin of the BCC source (bc20/bcc/src):')
    orig = collections.defaultdict(collections.Counter)
    for r in rows:
        o = origins.get(r['table'], ('?', ''))[0]
        r['origin'] = o
        orig[o][r['status']] += 1
        orig[o]['bytes_' + r['status']] += r['size']
    for o, c in sorted(orig.items()):
        print(f'  {o:6} same {c["same"]:4} similar {c["similar"]:4} absent {c["absent"]:4}   '
              f'bytes same {c["bytes_same"]:6} similar {c["bytes_similar"]:6} absent {c["bytes_absent"]:6}')

    # per module
    mods = collections.OrderedDict()
    for r in sorted(rows, key=lambda r: r['bstart']):
        m = mods.setdefault(r['table'], dict(c=collections.Counter(), size=0, tsegs=collections.Counter(),
                                             origin=r['origin'], order=[]))
        m['c'][r['status']] += 1; m['size'] += r['size']
        if r['status'] != 'absent':
            m['tsegs'][T_name(r['tseg'])] += r['size']
            m['order'].append((r['tseg']['index'], r['t']))
    print('\nPer BCC module (target table), largest first: same/similar/absent, TCC segment(s), order')
    for name, m in sorted(mods.items(), key=lambda kv: -kv[1]['size']):
        o = m['order']
        inv = sum(1 for x, y in zip(o, o[1:]) if y <= x)
        segs = ' '.join(f'{s}' for s, _ in m['tsegs'].most_common(3))
        print(f'  {name:24} {m["origin"]:5} {m["size"]:6}  {m["c"]["same"]:3}/{m["c"]["similar"]:3}/{m["c"]["absent"]:3}'
              f'  {segs or "-":28} {"in order" if not inv else f"{inv} order breaks"}')

    # TCC segments
    seginfo = []
    for s in T.segs:
        if s['kind'] == 'overlay' and s['size'] == 0:
            pass
        mods_here = collections.Counter()
        cov = 0
        for r in rows:
            if r['status'] != 'absent' and r['tseg']['index'] == s['index']:
                mods_here[r['table']] += r['tsize']; cov += r['tsize']
        seginfo.append((s, mods_here, cov))
    print(f'\n{tname} code segments with no BCC module (or under half covered):')
    for s, mh, cov in seginfo:
        if not s['code']:
            continue
        if cov * 2 < s['size']:
            print(f'  {s["name"]:7} {s["kind"]:7} file {s["file"]:#7x} size {s["size"]:#6x}  covered {cov:#6x}'
                  f'  {" ".join(mh) if mh else "(no BCC module)"}')

    # enter / 80186 instructions
    if not a.self:
        report_186(B, T, rows)

    if out is not None:
        out.mkdir(parents=True, exist_ok=True)
        with open(out / 'carry.tsv', 'w', newline='\n') as f:
            f.write('# bcc_segment\tbcc_module\tfunction\tbcc_size\tstatus\ttcc_segment\ttcc_offset\ttcc_size\tscore\t'
                    'ndiff\tbcc_file\tbcc_offset\ttcc_file\taddr_explained\tdiff_kinds\tcalls_bad\tcalls_unverified\torigin\n')
            f.write(f'# carrysurvey.py: BCC.EXE vs {tname}; offsets hex; bcc_offset/tcc_offset are segment-relative '
                    '(CS:IP offsets; overlay = from the overlay code start); *_file are file offsets\n')
            for r in sorted(rows, key=lambda r: r['bstart']):
                ts = r['tseg']
                f.write('\t'.join(str(x) for x in (
                    r['seg'], r['module'], r['name'], f'{r["size"]:#x}', r['status'],
                    T_name(ts) if ts else '', f'{r["t"] - ts["cs"]:#x}' if ts else '',
                    f'{r["tsize"]:#x}' if ts else '', r['score'], r['ndiff'],
                    f'{r["bstart"]:#x}', f'{r["bstart"] - r["bcs"]:#x}', f'{r["t"]:#x}' if ts else '',
                    fmt_counter(r['naddr']), r['kinds'], r['callbad'], r['callunk'], r['origin'])) + '\n')
        with open(out / 'tcc-segments.tsv', 'w', newline='\n') as f:
            f.write('# index\tname\tkind\tfile\tsize\tstub_file\trelocs\tcovered\tbcc_modules (bytes)\n')
            for s, mh, cov in seginfo:
                nrel = s['nrel'] if s['kind'] == 'overlay' else sum(
                    1 for p in T.mzrel if s['file'] <= p < s['file'] + s['size'])
                f.write('\t'.join(str(x) for x in (
                    s['index'], s['name'], s['kind'], f'{s["file"]:#x}', f'{s["size"]:#x}',
                    f'{s["stub"]:#x}' if s['stub'] is not None else '', nrel, f'{cov:#x}',
                    ' '.join(f'{m}({n:#x})' for m, n in mh.most_common()))) + '\n')
        print(f'\nwrote {out / "carry.tsv"} and {out / "tcc-segments.tsv"}')


def fmt_counter(c):
    if isinstance(c, collections.Counter):
        return ','.join(f'{k}:{v}' for k, v in sorted(c.items()))
    return c


def T_name(s):
    return f'{s["name"]}' if s else ''


def report_186(B, T, rows):
    """The raw `enter` pattern (C8 xx xx 00, as fingerprint.py counts it in the load module) in
    each image: where each hit is, and whether it is an instruction (an instruction boundary in a
    decode from the start of the paired function that holds it). Then the prologue forms at the
    start of every paired function on both sides."""
    owner = sorted(((r['t'], r['t'] + r['tsize'], r) for r in rows if r['status'] != 'absent'),
                   key=lambda x: (x[0], x[1]))
    bown = sorted(((r['bstart'], r['bstart'] + r['size'], r) for r in rows), key=lambda x: (x[0], x[1]))
    print('\n`enter` pattern C8 xx xx 00 in the load module (fingerprint.py\'s count) and the overlays:')
    for X, own, side in ((T, owner, 'TCC'), (B, bown, 'BCC')):
        hits = [(m.start(), m.start() < X.end) for m in re.finditer(rb'\xc8..\x00', X.d, re.S)
                if m.start() >= X.hdr]
        nres = sum(1 for p, res in hits if res)
        ninsn = 0
        lines = []
        for p, res in hits:
            seg = X.seg_at(p)
            r = next((x[2] for x in own if x[0] <= p < x[1]), None)
            isins = False
            if r is not None:
                st, cs_ = (r['t'], r['tseg']['cs']) if side == 'TCC' else (r['bstart'], r['bcs'])
                en = st + (r['tsize'] if side == 'TCC' else r['size'])
                isins = any(q == p for q, *_ in decode(X, st, en, cs_))
            ninsn += isins
            if res:
                where = seg['name'] if seg else next((s['name'] + '/' + s['kind'] for s in X.segs
                                                     if s['size'] and s['file'] <= p < s['file'] + s['size']), '?')
                lines.append(f'    {p:#7x} {where:12} {X.d[p:p + 4].hex(" ")}  '
                             + (f'in {r["name"]} ' if r else '') + ('INSTRUCTION' if isins else 'not an instruction'))
        print(f'  {side}: {nres} in the load module, {len(hits) - nres} in overlays; {ninsn} decode as instructions '
              'inside a paired function')
        for l in lines:
            print(l)
    pro = collections.Counter()
    for r in rows:
        if r['status'] == 'absent':
            continue
        for side, X, p in (('BCC', B, r['bstart']), ('TCC', T, r['t'])):
            b = X.d[p:p + 3]
            k = ('push bp;mov bp,sp' if b == b'\x55\x8b\xec' else 'enter' if b[:1] == b'\xc8'
                 else 'inc bp;push bp;mov bp,sp' if X.d[p:p + 4] == b'\x45\x55\x8b\xec' else 'other')
            pro[(side, k)] += 1
    print('  first instruction of every paired function: ' + ', '.join(
        f'{s} {k}: {n}' for (s, k), n in sorted(pro.items())))


if __name__ == '__main__':
    main()
