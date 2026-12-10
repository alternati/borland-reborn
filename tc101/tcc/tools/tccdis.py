#!/usr/bin/env python3
"""Disassemble TCC.EXE and built objects with every operand shown, and diff them aligned.

Run from tc101/tcc (or pass --config PATH to exhume.toml):

    python3 tools/tccdis.py exe SEG [START [END]]
    python3 tools/tccdis.py obj SRC [FUNC]
    python3 tools/tccdis.py diff SRC [FUNC] [--build] [--all] [--ctx N]

exe   disassembles TCC.EXE. SEG is a target table name (ovr145_C203UNIT: the table's range,
      by default) or a segment of map/tcc-segments.tsv (ovr145, seg002, or its index: the
      whole segment). START and END (hex, END exclusive) are segment offsets: CS offsets, so
      the overlay body offset for an overlay, org + table offset for a table.
obj   disassembles build-source/<STEM>/<STEM>.OBJ (built by match.py or --build), the code
      segment at segment offsets (org + object offset, as it will sit in TCC.EXE), with
      publics and statics as labels and every fixup named.
diff  aligns the object's code with TCC.EXE's from the table's base and prints them side by
      side, then a line per function (statics included). With FUNC, every instruction of
      that function; without, only the differences with --ctx lines around them (default
      3), or everything with --all. Never compiles unless --build (match.py's build path);
      without it the last build is read. Exit status 0 when the code equals TCC.EXE's for
      the whole table (or, with FUNC, the function has no difference), else 1.

Offsets are segment offsets everywhere (the object's are shifted by the table's org; org is
0 for almost every table, so they are also the table's +offsets that match.py prints).
Operands are printed in full (NASM syntax, iced-x86 as match.py): branch and call targets,
displacements, immediates. Names come from:
  - TCC.EXE: symbols.tsv (far code by paragraph:offset, overlay stub entries resolved to
    their body offsets, DS:offset data: `NAME` for an exact address, `NAME+k` up to 0x3F past
    one), and the target tables of the segment for near targets. A far call's segment word
    is read through the MZ relocation (resident code) or the overlay's own fixup list
    (overlay code names a segment by its segment table entry offset + 4); an
    immediate that is a relocated segment value is named `seg NAME`. `&NAME?` marks an
    immediate that equals a DS symbol's address (it may be one).
  - the object: its fixups (externs, `_DATA+X`/`_BSS+X` with a short string preview,
    DGROUP, its own code by label), its publics, and its statics. Statics have no symbol in
    a Turbo C object: their starts are found by the walk below (near calls not written by
    a fixup, far calls and function addresses into the object's own code, prologues), and
    their names are the static function definitions of the source between the same two
    publics, in order (or the table's row at the same offset, else `static_XXXX`).
Floating-point emulator calls (INT 34h-3Dh) read as the 8087 instructions they stand for,
and the emulator's fixups are applied to the object as match.py does.

Instructions are found by walking the code from the function entries (publics and table
rows, far-call targets, switch jump tables: `jmp [cs:bx+T]`, and a table scan's `mov
bx,VALUES` ... `jmp [cs:bx+2n]`) and from function prologues nothing calls (`inc bp; push
bp; mov bp,sp` anywhere, `push bp; mov bp,sp` after a return). Bytes the walk does not
reach (switch tables, a pad) are listed as data words, `dw` (a last odd byte `db`), so they
never shift the instructions after them.

What counts as equal in diff (marks in the first column):
  ' '  the same bytes, where bytes a fixup writes in the object match anything (names and
       addresses need not be right yet, as in match.py; verify.py checks them), and the
       object's far call `9A oooo ssss` (fixup-written) equals TCC.EXE's `90 0E E8 rel16`,
       TLINK's rewrite of a far call into the same overlay (nop; push cs; call near).
       One exception, stricter than match.py: a fixup into the object's own code (a switch
       table entry or table address, a function's address) has a value the object fixes,
       org + its offset, and TCC.EXE's bytes must be that value.
  '~'  a near jump or call whose bytes differ only because its displacement crosses a
       difference elsewhere: both targets are instructions the alignment pairs as equal.
       Not a match (the bytes differ), but not a difference of its own either. (A shifted
       `jmp [cs:bx+T]` or table entry shows as '!'.)
  '!'  paired lines that differ (same shape, other bytes, or another instruction).
  '-'  only in TCC.EXE;  '+' only in the object.
The first difference of each function is marked `<-- first`. Alignment is difflib over the
lines with numbers hidden, so a missing or extra instruction shows as one '-'/'+' line and
the rest realigns. A function MATCHes when all its lines are ' ' and its size is the same
in both; the summary also says when its place or size differs from the target table's row,
and the last line says when the code equals TCC.EXE's for the whole table.
"""
import sys, os, re, struct, difflib
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.normpath(os.path.join(HERE, '..', '..', '..', 'exhume', 'tools')))
import config
from iced_x86 import (Decoder, Formatter, FormatterSyntax, OpKind, Register, Code,
                      FlowControl)

FMT = Formatter(FormatterSyntax.NASM)
NUM = re.compile(r'\b[0-9][0-9A-Fa-f]*h?\b')
word = lambda b, i: struct.unpack_from('<H', b, i)[0]


# ---- decoding --------------------------------------------------------------------------
class Ins:
    __slots__ = ('off', 'n', 'raw', 'text', 'key', 'i', 'rw')

    def __init__(self, off, n, raw, text, i, rw=None):
        self.off, self.n, self.raw, self.text, self.i, self.rw = off, n, raw, text, i, rw
        self.key = 'call far' if rw is not None or (i is not None and i.op_count and
                                                    i.op_kind(0) == OpKind.FAR_BRANCH16) \
            else NUM.sub('#', text)


def decode(buf, ip0, rewrite=False):
    """Instructions of buf, the first at segment offset ip0. rewrite: read TLINK's
    `90 0E E8 rel16` as one instruction (the far call it replaced)."""
    out = []; buf = bytes(buf); p = 0
    while p < len(buf):
        b0 = buf[p]; b1 = buf[p + 1] if p + 1 < len(buf) else 0; ip = ip0 + p
        if rewrite and buf[p:p + 3] == b'\x90\x0e\xe8' and p + 5 <= len(buf):
            tgt = (ip + 5 + word(buf, p + 3)) & 0xFFFF
            out.append(Ins(ip, 5, buf[p:p + 5], f'call {tgt:04X}h (nop; push cs; call: far call rewritten)', None, tgt))
            p += 5; continue
        if b0 == 0xCD and 0x34 <= b1 <= 0x3B:
            i = Decoder(16, bytes([0xD8 + b1 - 0x34]) + buf[p + 2:p + 16], ip=ip + 1).decode(); n = i.len + 1
        elif b0 == 0xCD and b1 == 0x3C and p + 2 < len(buf):
            i = Decoder(16, bytes([0x26, 0xD8 + buf[p + 2] - 0x34]) + buf[p + 3:p + 16], ip=ip + 1).decode(); n = i.len + 1
        elif b0 == 0xCD and b1 == 0x3D:
            out.append(Ins(ip, 2, buf[p:p + 2], 'fwait', None)); p += 2; continue
        else:
            i = Decoder(16, buf[p:p + 16], ip=ip).decode(); n = i.len
        if i.code == Code.INVALID or n < 1 or p + n > len(buf):
            out.append(Ins(ip, 1, buf[p:p + 1], f'db {b0:02X}h', None)); p += 1; continue
        out.append(Ins(ip, n, buf[p:p + n], FMT.format(i), i)); p += n
    return out


def near_target(x):
    i = x.i
    if x.rw is not None: return x.rw
    if i is not None and i.op_count and i.op_kind(0) == OpKind.NEAR_BRANCH16: return i.near_branch16
    return None


STOP = {FlowControl.RETURN, FlowControl.UNCONDITIONAL_BRANCH, FlowControl.INDIRECT_BRANCH,
        FlowControl.EXCEPTION}


def reach(buf, ip0, entries, rewrite=False, mask=None):
    """Recursive descent from entries (segment offsets): ({instruction start: length}, near
    call targets and function heads found). A jump through a table in the code (`jmp
    [cs:bx+T]`, a switch) follows the table's words while they point inside the function.
    mask (an object's): a branch whose displacement a fixup writes goes elsewhere (an
    extern near call), so it is not followed."""
    n = len(buf); seen = {}; calls = set(); entries = sorted(e for e in entries if ip0 <= e < ip0 + n)
    work = list(entries); movbx = {}
    while work:
        p = work.pop()
        while ip0 <= p < ip0 + n and p not in seen:
            x = decode(buf[p - ip0:p - ip0 + 16], p, rewrite)[0]
            if x.i is None and x.text.startswith('db'): break
            seen[p] = x.n
            fc = FlowControl.CALL if x.rw is not None else (x.i.flow_control if x.i else FlowControl.NEXT)
            t = near_target(x)
            if t is not None and mask is not None and any(mask[p - ip0 + 1:p - ip0 + x.n]): t = None
            if t is not None:
                work.append(t)
                if fc == FlowControl.CALL: calls.add(t)
            if x.raw[:1] == b'\xbb': movbx[p] = word(x.raw, 1)
            if fc == FlowControl.INDIRECT_BRANCH and x.i.memory_segment == Register.CS \
                    and x.i.memory_displ_size:
                tab = x.i.memory_displacement & 0xFFFF
                lo = max([e for e in entries if e <= p] or [ip0])
                hi = min([e for e in entries if e > p] or [ip0 + n])
                count = 0x200
                if x.i.memory_base == Register.BX and tab < 0x200:
                    # a table scan (`mov bx,VALUES` ... `jmp [cs:bx+2n]`): n labels follow
                    # the n values
                    m = [o for o in movbx if lo <= o < p]
                    if m: tab = (movbx[max(m)] + tab) & 0xFFFF; count = (x.i.memory_displacement & 0xFFFF) // 2
                q = tab
                while ip0 <= q and q + 2 <= ip0 + n and (q - tab) // 2 < count and q not in seen:
                    w = word(buf, q - ip0)
                    if not lo <= w < hi or tab <= w < q + 2: break
                    work.append(w); q += 2
            if fc in STOP: break
            p += x.n
        if not work:
            # functions nothing reached calls (an unused static): a far prologue (-Y: `inc
            # bp; push bp; mov bp,sp`) anywhere not yet reached, or `push bp; mov bp,sp`
            # right after a reached return
            inside = set()
            for s, k in seen.items(): inside.update(range(s, s + k))
            ends = {s + k for s, k in seen.items() if s + k not in seen} | {ip0}
            for q in range(ip0, ip0 + n - 3):
                if q in inside: continue
                b = buf[q - ip0:q - ip0 + 4]
                if b == b'\x45\x55\x8b\xec' or (q in ends and b[:3] == b'\x55\x8b\xec'):
                    work.append(q); calls.add(q); break
    return seen, calls


def listing(buf, ip0, code, rewrite=False):
    """Lines of buf: an instruction at each offset of code (what reach() found), data words
    (`dw`, a last odd byte `db`) for the bytes between, such as switch tables."""
    out = []; p = ip0; end = ip0 + len(buf)
    while p < end:
        if p in code:
            x = decode(buf[p - ip0:min(p - ip0 + 16, len(buf))], p, rewrite)[0]
            out.append(x); p += x.n; continue
        q = p
        while q < end and q not in code: q += 1
        for r in range(p, q - 1, 2):
            out.append(Ins(r, 2, buf[r - ip0:r - ip0 + 2], f'dw {word(buf, r - ip0):04X}h', None))
        if (q - p) & 1: out.append(Ins(q - 1, 1, buf[q - 1 - ip0:q - ip0], f'db {buf[q - 1 - ip0]:02X}h', None))
        p = q
    return out


def mem_displacement(i):
    """(displacement, direct) of a DS-relative memory operand, or None."""
    if i is None or not any(i.op_kind(k) == OpKind.MEMORY for k in range(i.op_count)): return None
    if i.memory_segment != Register.DS or i.memory_base == Register.BP: return None
    if i.memory_displ_size == 0: return None
    direct = i.memory_base == Register.NONE and i.memory_index == Register.NONE
    return i.memory_displacement & 0xFFFF, direct


# ---- TCC.EXE ---------------------------------------------------------------------------
class Image:
    def __init__(self, cfg):
        from symbol_address import parse
        self.cfg = cfg; e = self.e = cfg.exe; m = cfg.mz()
        self.hdr, self.end, self.relocs = m['hdr'], m['end'], m['relocs']
        self.segtab, self.ents = cfg.segtable()
        self.ovl = {}
        for k, (para, mx, flags, mn) in enumerate(self.ents):
            if flags != 3: continue
            stub = self.hdr + para * 16
            _, _, fo, cs, fs, _, _ = struct.unpack_from('<2sHI4H', e, stub)
            body = self.end + 16 + fo
            fix = {body + w for w in struct.unpack_from(f'<{fs // 2}H', e, body + cs)}
            self.ovl[k] = dict(para=para, stub=stub, body=body, size=cs, fix=fix)
        self.stubpara = {v['para']: k for k, v in self.ovl.items()}
        self.respara = {}
        for k, (para, mx, flags, mn) in enumerate(self.ents):
            if flags != 3 and mx > mn: self.respara.setdefault(para, k)
        self.far, self.ds, self.ovlsym = {}, {}, {}
        for l in open(cfg.symbols):
            if l.startswith('#') or not l.strip(): continue
            f = l.rstrip('\n').split('\t')
            try: a = parse(f[1])
            except ValueError: continue
            if a[0] == 'DS': self.ds.setdefault(a[1], f[0])
            elif a[0] == 'FAR': self.far.setdefault(a[1:], f[0])
            else: self.ovlsym.setdefault(a[1:], f[0])
        self.ds_sorted = sorted(self.ds)
        self.tables = {}
        for t in sorted(os.listdir(cfg.targets)):
            if t.endswith('.tsv'): self.tables.setdefault(t.split('_')[0], []).append(t[:-4])
        self._labels = {}

    def segname(self, k):
        return ('ovr' if self.ents[k][2] == 3 else 'seg') + f'{k:03d}'

    def labels(self, k):
        """{segment offset: name} for segment table entry k."""
        if k in self._labels: return self._labels[k]
        out = {}
        if k in self.ovl:
            o = self.ovl[k]
            for (para, off), n in self.far.items():
                if para == o['para'] and self.e[o['stub'] + off:o['stub'] + off + 2] == b'\xcd\x3f':
                    out.setdefault(word(self.e, o['stub'] + off + 2), n)
            for (idx, off), n in self.ovlsym.items():
                if idx == k: out.setdefault(off, n)
        else:
            para = self.ents[k][0]
            for (p, off), n in self.far.items():
                if p == para: out.setdefault(off, n)
        for t in self.tables.get(self.segname(k), []):
            far = getattr(self.cfg, 'far_hints', None)
            base, size, rows, org = self.cfg.load_targets(t)
            if far is not None: self.cfg.far_hints = far
            for c, _, off, sz in rows: out.setdefault(org + off, c)
        self._labels[k] = out
        return out

    def label(self, k, off, exact=False):
        lab = self.labels(k)
        if off in lab: return lab[off]
        if exact: return None
        below = [o for o in lab if o < off]
        if not below: return None
        o = max(below); return f'{lab[o]}+{off - o:X}'

    def ds_name(self, v, exact=False):
        if v in self.ds: return self.ds[v]
        if exact: return None
        import bisect
        j = bisect.bisect_right(self.ds_sorted, v) - 1
        if j >= 0 and v - self.ds_sorted[j] <= 0x3F: return f'{self.ds[self.ds_sorted[j]]}+{v - self.ds_sorted[j]:X}'
        return None

    def far_name(self, para, off):
        """`NAME = segment:offset` for far address para:off (an overlay's stub entry read
        through to its body offset), or None."""
        nm = self.far.get((para, off)); loc = None
        if para == self.cfg.dgroup_para:
            loc = f'DGROUP:{off:04X}'
        elif para in self.stubpara:
            k = self.stubpara[para]; o = self.ovl[k]
            if self.e[o['stub'] + off:o['stub'] + off + 2] == b'\xcd\x3f':
                bo = word(self.e, o['stub'] + off + 2)
                loc = f'{self.segname(k)}:{bo:04X}'; nm = nm or self.label(k, bo, True) or '?'
            else: loc = f'{self.segname(k)} stub+{off:X}, not an entry'
        elif para in self.respara:
            k = self.respara[para]
            loc = f'{self.segname(k)}:{off:04X}'; nm = nm or self.label(k, off) or '?'
        if nm is None and loc is None: return None
        return (nm or '?') + (f' = {loc}' if loc else '')

    def seg_word(self, ctx, pos):
        """(paragraph, how) of a relocated segment word at file position pos, or None."""
        if ctx.ovl is not None and pos in self.ovl[ctx.ovl]['fix']:
            v = word(self.e, pos); k = v >> 3
            if k < len(self.ents): return self.ents[k][0], k
        if pos in self.relocs:
            para = word(self.e, pos)
            return para, self.respara.get(para)
        return None


class Seg:
    """A segment of TCC.EXE: entry k, file position of CS:0, CS range."""
    def __init__(self, img, key):
        self.img = img; cfg = img.cfg; self.table = None
        m = re.fullmatch(r'(?:(?:seg|ovr)(\d{3})|(\d+))', key)
        if m:
            k = int(m.group(1) or m.group(2))
        else:
            m = re.fullmatch(r'(?:seg|ovr)(\d{3})_\w+', key)
            if not m or not os.path.exists(os.path.join(cfg.targets, key + '.tsv')):
                sys.exit(f'{key}: not a target table nor a segment of map/tcc-segments.tsv')
            k = int(m.group(1)); self.table = key
        if not 0 <= k < len(img.ents): sys.exit(f'{key}: no segment table entry {k}')
        self.k = k; self.ovl = k if k in img.ovl else None
        if self.ovl is not None:
            o = img.ovl[k]; self.cs0 = o['body']; self.lo, self.hi = 0, o['size']
        else:
            para, mx, flags, mn = img.ents[k]
            self.cs0 = img.hdr + para * 16; self.lo, self.hi = mn, mx
        if self.table:
            far = getattr(cfg, 'far_hints', None)
            base, size, rows, org = cfg.load_targets(self.table)
            if far is not None: cfg.far_hints = far
            if base - org != self.cs0:
                print(f'note: {self.table} base 0x{base:X} - org 0x{org:X} is not {img.segname(k)} CS:0 (0x{self.cs0:X})')
                self.cs0 = base - org
            self.tlo, self.thi = org, org + size
        self.name = img.segname(k)

    def bytes(self, lo, hi):
        return self.img.e[self.cs0 + lo:self.cs0 + hi]

    def decode(self, lo, hi, entries=None):
        """Instructions from lo to hi, resynchronised on what recursive descent reaches from
        entries (default: lo and the segment's names in the range)."""
        if entries is None: entries = {lo} | {o for o in self.img.labels(self.k) if lo <= o < hi}
        buf = self.bytes(lo, hi); rw = self.ovl is not None
        seen, calls = reach(buf, lo, entries, rw)
        return listing(buf, lo, seen, rw)

    def note(self, x):
        """Names for one TCC.EXE instruction."""
        img = self.img; i = x.i; pos = self.cs0 + x.off; out = []
        t = near_target(x)
        if t is not None:
            n = img.label(self.k, t)
            if n: out.append(n)
            return out
        if i is not None and i.op_count and i.op_kind(0) == OpKind.FAR_BRANCH16:
            sw = img.seg_word(self, pos + x.n - 2)
            para = sw[0] if sw else i.far_branch_selector
            n = img.far_name(para, i.far_branch16)
            out.append(n if n else f'{para:04X}:{i.far_branch16:04X}' + ('' if sw else ' (not relocated)'))
            return out
        for p in range(pos, pos + x.n - 1):
            sw = img.seg_word(self, p)
            if sw:
                para, k = sw
                out.append('seg DGROUP' if para == img.cfg.dgroup_para else
                           (f'seg {img.segname(k)}' if k is not None else f'seg {para:04X}'))
        md = mem_displacement(i)
        if md and (md[1] or md[0] >= 0x100):
            n = img.ds_name(md[0])
            if n: out.append(n)
        if i is not None and not out:
            for k in range(i.op_count):
                if i.op_kind(k) == OpKind.IMMEDIATE16 and i.immediate16 >= 0x100:
                    n = img.ds_name(i.immediate16, exact=True)
                    if n: out.append(f'&{n}?')
        return out


# ---- the object ------------------------------------------------------------------------
KEYWORDS = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'else', 'do'}


def source_functions(src):
    """[(NAME, static)] of the function definitions in src, in order."""
    t = open(src, encoding='latin1').read()
    t = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group(0)), t, flags=re.S)
    t = re.sub(r'//[^\n]*', '', t)
    t = re.sub(r'"(\\.|[^"\\\n])*"', '""', t)
    out = []
    for m in re.finditer(r'^([A-Za-z_][^;{}()=#]*?)\b([A-Za-z_]\w*)\s*\(([^;{}]*?)\)\s*\{', t, re.M):
        if m.group(2) in KEYWORDS: continue
        out.append((m.group(2).upper(), bool(re.search(r'\bstatic\b', m.group(1)))))
    return out


class Obj:
    def __init__(self, cfg, src, build_first=False):
        import match
        from omf import module_masked, publics
        from fixups import fixups
        self.cfg = cfg; self.src = src; self.stem = cfg.stem(src)
        self.seg, _ = cfg.directives(src)
        if build_first:
            from build import build
            ok, msgs = build(cfg, [os.path.abspath(src)])[self.stem]
            for l in msgs: print(l)
            if not ok: sys.exit(1)
        path = cfg.obj(self.stem)
        if not os.path.exists(path): sys.exit(f'{path} does not exist: build it (match.py, or --build)')
        d = open(path, 'rb').read()
        _, segs, data, mask, _ = module_masked(d)
        ci = match.code_segment(cfg, segs)
        if not ci: sys.exit(f'{path}: no code segment')
        self.ci = ci = ci[0]
        self.code, self.mask = data[ci], mask[ci]
        match.apply_emulator(d, ci, self.code, self.mask)
        self.fx = fixups(d); self.segs = segs; self.data = data
        self.org = 0; self.table = None
        if self.seg and os.path.exists(os.path.join(cfg.targets, self.seg + '.tsv')):
            far = getattr(cfg, 'far_hints', None)
            self.table = cfg.load_targets(self.seg)
            if far is not None: cfg.far_hints = far
            self.org = self.table[3]
        self.at = {}                     # object offset -> [fixup]
        for f in self.fx['fixups']:
            if f['seg'] == ci: self.at.setdefault(f['off'], []).append(f)
        # an offset fixup into this object's own code (a switch table entry or address) has
        # a value the object fixes: org + the offset; the comparison checks it. (Not loc 5,
        # a far function's address in an overlay: TLINK points it at the stub's entry.)
        self.expect = {}
        for f in self.fx['fixups']:
            if f['seg'] == ci and f['target'] == (0, ci) and f['loc'] == 1 and f['off'] + 1 < len(self.code):
                v = (word(self.code, f['off']) + f['disp'] + self.org) & 0xFFFF
                self.expect[f['off']] = v & 0xFF; self.expect[f['off'] + 1] = v >> 8
        self.funcs = self.find_functions(publics(d))
        self.ins = listing(self.code, self.org, self.seen)

    def find_functions(self, pubs):
        """[(object offset, name, kind)] in order; kind 'public' or 'static'. Also sets
        self.seen, the instruction starts recursive descent reaches."""
        n = len(self.code); starts = {}
        for name, (s, o) in pubs.items():
            if s == self.ci: starts[o] = (name, 'public')
        cand = set(); ptrs = []
        for f in self.fx['fixups']:
            if f['seg'] != self.ci or f['target'] != (0, self.ci) or f['loc'] not in (1, 3, 5): continue
            a = (word(self.code, f['off']) + f['disp']) & 0xFFFF
            if not 0 <= a < n: continue
            at = f['off']
            if f['loc'] == 3: cand.add(a)
            # a switch's table (`jmp [cs:bx+T]`) or a table scan's base (`mov bx,VALUES`)
            # is data, not code
            elif self.code[max(at - 3, 0):at] == b'\x2e\xff\xa7' or self.code[at - 1:at] == b'\xbb': pass
            else: ptrs.append((at, a))
        # an object of statics only (CROSSJMP.C): nothing public to start from, but a code
        # segment starts with a function
        if n and not starts: cand.add(0)
        # a static reached only through a hook another object sets (ASMENC.C) has no
        # reference here: a target-table row named after a function the source defines
        # is a function
        src_defs = {nm for nm, _ in source_functions(self.src)}
        if self.table:
            cand |= {off for c, _, off, _ in self.table[2] if c in src_defs and 0 <= off < n}
        # code reached from the publics and far calls; then from own-code words that lie
        # outside any instruction (switch table entries: code) and from immediates of own
        # code (a function's address taken: a function), until nothing new is reached; an
        # own-code memory displacement (`jmp [cs:bx+T]`) names a table, not code
        entries = {o + self.org for o in set(starts) | cand}
        while True:
            self.seen, calls = reach(self.code, self.org, entries, mask=self.mask)
            owner = {}
            for s, k in self.seen.items():
                for b in range(s - self.org, s - self.org + k): owner[b] = s
            new = set()
            for at, a in ptrs:
                if at not in owner: new.add(a + self.org); continue
                i = decode(self.code[owner[at] - self.org:owner[at] - self.org + 16], owner[at])[0].i
                # a far function's address (medium model, -Y: `inc bp; push bp`), not a
                # table's (`mov bx,VALUES` of a table-scan switch)
                if i is not None and not any(i.op_kind(k) == OpKind.MEMORY for k in range(i.op_count)) \
                        and (self.code[a:a + 2] == b'\x45\x55' or self.code[a:a + 3] == b'\x55\x8b\xec'):
                    new.add(a + self.org); cand.add(a)
            new -= entries
            if not new: break
            entries |= new
        cand |= {t - self.org for t in calls if 0 <= t - self.org < n}
        for a in sorted(cand - set(starts)): starts[a] = (None, 'static')
        # names of statics: the source's static definitions between the same publics
        defs = source_functions(self.src)
        rows = {off: c for c, _, off, _ in self.table[2]} if self.table else {}
        order = sorted(starts)
        pub_pos = {nm: j for j, (nm, st) in enumerate(defs) if not st}
        gap = []; prev_def = -1

        def assign(gap, lo_def, hi_def):
            names = [nm for nm, st in defs[lo_def + 1:hi_def] if st]
            if len(names) == len(gap):
                for o, nm in zip(gap, names): starts[o] = (nm, 'static')
        for o in order + [None]:
            if o is None or starts[o][1] == 'public':
                hi = len(defs) if o is None else pub_pos.get(starts[o][0], None)
                if hi is not None and hi > prev_def:
                    assign(gap, prev_def, hi)
                gap = []
                if hi is not None: prev_def = hi
            else:
                gap.append(o)
        for o in order:
            if starts[o][0] is None:
                starts[o] = (rows.get(o, f'static_{o + self.org:04X}'), 'static')
        if 0 not in starts and n: starts[0] = ('(start)', 'code')
        return [(o, starts[o][0], starts[o][1]) for o in sorted(starts)]

    def label(self, cs, exact=False):
        o = cs - self.org; best = None
        for fo, nm, _ in self.funcs:
            if fo == o: return nm
            if fo < o: best = (fo, nm)
        if exact or best is None: return None
        return f'{best[1]}+{o - best[0]:X}'

    def preview(self, seg, off):
        b = self.data.get(seg, b'')
        if off >= len(b): return ''
        e = b.find(b'\0', off)
        s = b[off:e if e >= 0 else len(b)]
        if not 2 <= len(s) or not all(32 <= c < 127 for c in s): return ''
        return ' "' + s[:24].decode('latin1') + ('..' if len(s) > 24 else '') + '"'

    def note(self, x, img=None):
        """Names for one object instruction: its fixups, its near target."""
        out = []; o = x.off - self.org; fx = self.fx
        for p in range(o, o + x.n):
            for f in self.at.get(p, []):
                tm, ti = f['target']; loc = f['loc']
                add = (word(self.code, p) + f['disp']) & 0xFFFF if loc in (1, 3, 5) and p + 1 < len(self.code) else f['disp']
                if tm == 2:
                    nm = fx['ext'][ti]
                    if nm in ('FIDRQQ', 'FIWRQQ', 'FIERQQ', 'FICRQQ', 'FISRQQ', 'FIARQQ', 'FJCRQQ', 'FJSRQQ', 'FJARQQ'): continue
                    s = nm + (f'+{add:X}' if add and loc != 2 else '')
                elif tm == 0 and ti == self.ci:
                    s = self.label(add + self.org) or f'code+{add:X}'
                elif tm == 0:
                    sn = fx['segs'][ti][0] if fx['segs'][ti] else f'seg{ti}'
                    s = f'{sn}+{add:X}' + self.preview(ti, add) if loc != 2 else f'seg {sn}'
                elif tm == 1:
                    s = 'DGROUP' if loc == 2 else f'DGROUP+{add:X}'
                else:
                    s = f'?{tm}:{ti}'
                out.append(('seg ' if loc == 2 and not s.startswith('seg') else '') + s)
        t = near_target(x)
        if t is not None and not out:
            n = self.label(t)
            if n: out.append(n)
        if img is not None and not out:
            md = mem_displacement(x.i)
            if md and (md[1] or md[0] >= 0x100):
                n = img.ds_name(md[0])
                if n: out.append(n)
        return out


# ---- output ----------------------------------------------------------------------------
def line(x, note):
    s = f'{x.off:04X} {x.raw.hex():12} {x.text}'
    return s + (f'   ; {", ".join(note)}' if note else '')


def cmd_exe(cfg, a):
    if not a: sys.exit(__doc__)
    img = Image(cfg); s = Seg(img, a[0])
    lo, hi = (s.tlo, s.thi) if s.table else (s.lo, s.hi)
    if len(a) > 1: lo = int(a[1], 16)
    if len(a) > 2: hi = int(a[2], 16)
    print(f'; {a[0]}: {s.name}, file 0x{s.cs0 + lo:X}, segment offsets {lo:04X}-{hi:04X}')
    lab = img.labels(s.k)
    for x in s.decode(lo, hi):
        for o in range(x.off, x.off + x.n):
            if o in lab: print(f'{lab[o]}:' + ('' if o == x.off else f'   ; (at +{o - x.off} inside the next instruction)'))
        print('  ' + line(x, s.note(x)))
    return 0


def find_func(funcs, name):
    for j, (o, nm, _) in enumerate(funcs):
        if nm.upper() == name.upper(): return j
    sys.exit(f'{name}: no such function in the object (' + ', '.join(n for _, n, _ in funcs) + ')')


def cmd_obj(cfg, a):
    if not a: sys.exit(__doc__)
    ob = Obj(cfg, a[0], '--build' in a)
    rest = [x for x in a[1:] if not x.startswith('--')]
    img = Image(cfg)
    lo, hi = 0, len(ob.code)
    if rest:
        j = find_func(ob.funcs, rest[0])
        lo = ob.funcs[j][0]; hi = ob.funcs[j + 1][0] if j + 1 < len(ob.funcs) else len(ob.code)
    print(f'; {cfg.obj(ob.stem)}: code segment {ob.segs[ob.ci - 1][0]}, 0x{len(ob.code):X} bytes'
          + (f', target {ob.seg} (org 0x{ob.org:X})' if ob.table else ''))
    starts = {o: (nm, k) for o, nm, k in ob.funcs}
    for x in ob.ins:
        o = x.off - ob.org
        if not lo <= o < hi: continue
        if o in starts: print(f'{starts[o][0]}:   ; {starts[o][1]}')
        print('  ' + line(x, ob.note(x, img)))
    return 0


def equal(ex, ox, ob):
    """ex (TCC.EXE) and ox (object) are the same, fixup-written bytes and the rewrite aside."""
    o = ox.off - ob.org
    if ex.rw is not None:
        return ox.raw[:1] == b'\x9a' and ox.n == 5 and all(ob.mask[o + 1:o + 5])
    if ex.n != ox.n: return False
    return all(ex.raw[k] == ob.expect[o + k] if o + k in ob.expect else (ob.mask[o + k] or ox.raw[k] == ex.raw[k])
               for k in range(ex.n))


def cmd_diff(cfg, a):
    ctx = 3
    if '--ctx' in a: j = a.index('--ctx'); ctx = int(a[j + 1]); a = a[:j] + a[j + 2:]
    flags = {x for x in a if x.startswith('--')}; a = [x for x in a if not x.startswith('--')]
    if not a: sys.exit(__doc__)
    ob = Obj(cfg, a[0], '--build' in flags)
    if not ob.table: sys.exit(f'{a[0]}: no /* target: SEG */ table')
    img = Image(cfg); s = Seg(img, ob.seg)
    base, size, rows, org = ob.table
    hi = org + max(size, len(ob.code))
    if hi > s.hi: hi = s.hi
    E = s.decode(org, hi)

    def same_bytes(es, os_, ob):
        """The same bytes at the same offsets; where the object has a fixup (its value is
        the link's) any byte is accepted."""
        if not es or not os_ or es[0].off != os_[0].off: return False
        eb = b''.join(bytes(x.raw) for x in es); obb = b''.join(bytes(x.raw) for x in os_)
        if len(eb) != len(obb): return False
        o0 = os_[0].off - ob.org
        return all(x == y or (ob.mask is not None and o0 + k < len(ob.mask) and ob.mask[o0 + k])
                   for k, (x, y) in enumerate(zip(eb, obb)))
    # code that only another object reaches (an .ASM module's entry stubs, OVREXMEM.ASM):
    # the exe side starts from symbols.tsv's names in the range, so the object starts there too
    extra = {o for o in img.labels(s.k) if org <= o < hi and o - org < len(ob.code)} - set(ob.seen)
    if extra:
        ob.seen, _ = reach(ob.code, ob.org, set(ob.seen) | extra, mask=ob.mask)
        ob.ins = listing(ob.code, ob.org, ob.seen)
    O = ob.ins
    sm = difflib.SequenceMatcher(None, [x.key for x in E], [x.key for x in O], autojunk=False)
    pairs = []                         # [mark, exe Ins | None, obj Ins | None]
    ops = []                           # consecutive differences as one block
    for op in sm.get_opcodes():
        if op[0] != 'equal' and ops and ops[-1][0] != 'equal':
            ops[-1] = ('replace', ops[-1][1], op[2], ops[-1][3], op[4])
        else: ops.append(op)
    for tag, a1, a2, b1, b2 in ops:
        if tag == 'equal':
            for k in range(a2 - a1):
                e, o = E[a1 + k], O[b1 + k]
                pairs.append([' ' if equal(e, o, ob) else '!', e, o])
        elif same_bytes(E[a1:a2], O[b1:b2], ob) and \
                any(x.i is None for x in E[a1:a2] + O[b1:b2]):
            # the same bytes, data on one side and decoded as code on the other (a string
            # the walk runs into: OVREXMEM.ASM's "EMMXXXX0", OVRMGR.ASM's "PATH="): equal
            for k in range(max(a2 - a1, b2 - b1)):
                pairs.append([' ', E[a1 + k] if a1 + k < a2 else None, O[b1 + k] if b1 + k < b2 else None])
        else:
            for k in range(max(a2 - a1, b2 - b1)):
                e = E[a1 + k] if a1 + k < a2 else None
                o = O[b1 + k] if b1 + k < b2 else None
                pairs.append(['!' if e and o and not equal(e, o, ob) else (' ' if e and o else ('-' if e else '+')), e, o])
    # a branch whose displacement differs only because it crosses a difference
    eidx = {p[1].off: j for j, p in enumerate(pairs) if p[1]}
    oidx = {p[2].off: j for j, p in enumerate(pairs) if p[2]}
    for p in pairs:
        if p[0] != '!' or not p[1] or not p[2]: continue
        te, to = near_target(p[1]), near_target(p[2])
        if te is None or to is None or p[1].rw is not None: continue
        if p[1].n != p[2].n or p[1].raw[0] != p[2].raw[0]: continue
        j1, j2 = eidx.get(te), oidx.get(to)
        if j1 is not None and j1 == j2 and pairs[j1][0] == ' ': p[0] = '~'
    # functions
    fstart = [o + org for o, _, _ in ob.funcs]
    fn = []; cur = 0
    for p in pairs:
        if p[2]:
            while cur + 1 < len(fstart) and p[2].off >= fstart[cur + 1]: cur += 1
        fn.append(cur)
    trow = {c.upper(): (off, sz) for c, _, off, sz in rows}
    summary = []; first = {}; matched = 0
    for j, (o, nm, kind) in enumerate(ob.funcs):
        idx = [q for q, f in enumerate(fn) if f == j]
        ps = [pairs[q] for q in idx]
        osz = sum(p[2].n for p in ps if p[2]); esz = sum(p[1].n for p in ps if p[1])
        es = next((p[1].off for p in ps if p[1]), None)
        bad = [q for q in idx if pairs[q][0] in '!-+']
        tilde = [q for q in idx if pairs[q][0] == '~']
        if bad or tilde: first[j] = (bad or tilde)[0]
        if not bad and not tilde and osz == esz: state = 'MATCH'; matched += 1
        else:
            q = first[j]; p = pairs[q]
            where = (f'obj {p[2].off:04X}' if p[2] else 'obj -') + (f', exe {p[1].off:04X}' if p[1] else ', exe -')
            rel = (p[2].off - o - org) if p[2] else ((p[1].off - es) if p[1] and es is not None else 0)
            state = f'{len(bad)} differ' + (f' (+{len(tilde)} displacements that follow)' if tilde else '') + \
                    f', first at +0x{rel:X} ({where})' + ('' if osz == esz else f'; size 0x{osz:X}, exe 0x{esz:X}')
        t = trow.get(nm.upper())
        tnote = ''
        if t and (t[0] + org != es or t[1] != esz): tnote = f'  [table: {t[0] + org:04X} size 0x{t[1]:X}]'
        elif not t and kind != 'code': tnote = '  [no table row]'
        summary.append(f'{nm:32} {kind:6} obj {o + org:04X}  exe {es if es is not None else 0:04X}  {state}{tnote}')
    # listing
    print(f'; {a[0]} vs TCC.EXE {ob.seg} ({s.name}, file 0x{base:X}, org 0x{org:X}); segment offsets;'
          f" marks: ' ' equal, '~' displacement only, '!' differ, '-' exe only, '+' obj only")
    firsts = set(first.values())
    want = None
    if a[1:]:
        want = find_func(ob.funcs, a[1])

    def row(q):
        m, e, o = pairs[q]
        le = (f'{e.off:04X} {e.raw.hex():12} {e.text}' + (f' ; {", ".join(s.note(e))}' if s.note(e) else '')) if e else ''
        lo_ = (f'{o.off:04X} {o.raw.hex():12} {o.text}' + (f' ; {", ".join(ob.note(o, img))}' if ob.note(o, img) else '')) if o else ''
        return f'{m} {le:62.62} | {lo_}' + ('   <-- first' if q in firsts else '')
    shown = False
    for j, (o, nm, kind) in enumerate(ob.funcs):
        if want is not None and j != want: continue
        idx = [q for q, f in enumerate(fn) if f == j]
        if not idx: continue
        if want is None and '--all' not in flags and j not in first: continue
        print(f'== {nm} ({kind})')
        shown = True
        if want is not None or '--all' in flags:
            for q in idx: print(row(q))
            continue
        keep = set()
        for q in idx:
            if pairs[q][0] != ' ':
                keep.update(range(max(idx[0], q - ctx), min(idx[-1], q + ctx) + 1))
        last = None
        for q in sorted(keep):
            if last is not None and q != last + 1: print('  ...')
            print(row(q)); last = q
    if not shown and want is None: print('(no differences)')
    print()
    for l in summary if want is None else [summary[want]]: print(l)
    ok = all(p[0] == ' ' for p in pairs) and len(ob.code) >= size
    if want is None:
        print(f'-- {matched}/{len(summary)} functions match' + ('; code equal for the whole table' if ok else '') +
              ('' if len(ob.code) == size else f'; object 0x{len(ob.code):X} bytes, table 0x{size:X}'))
        return 0 if ok else 1
    return 0 if want not in first else 1


def main(argv):
    path, a = config.pop_config(argv)
    if not a or a[0] not in ('exe', 'obj', 'diff'): sys.exit(__doc__)
    cfg = config.load(path)
    return {'exe': cmd_exe, 'obj': cmd_obj, 'diff': cmd_diff}[a[0]](cfg, a[1:])


if __name__ == '__main__':
    try:
        sys.exit(main(sys.argv[1:]))
    except BrokenPipeError:
        pass
