#!/usr/bin/env python3
"""Pair Turbo C++ 1.01's code ops and token codes with Borland C++ 2.0's; write 1.01's TOKEN.H.

    python3 tc101/tcc/tools/codes101.py [--write] [--tcc EXE] [--bcc EXE]

Both numberings are indexes into tables in DGROUP (the data segment: TCC.EXE file 0xA990,
its MZ header's SS; BCC.EXE file 0xEEF0, found by the text "scopy@" at DS:3F8A), so the two compilers' tables are paired entry by
entry, as tools/msgtable.py pairs the message tables.

Code ops (COP_OPCODE of a code op record). OPCODE_DESCRIPTOR_TABLE has one entry per op:
a word pointing to the mnemonic text, a byte, a word, then the rest; CODE_OP_INFO_TABLE is
the address of that word (2.0: entry + 3, DS:3F9B; the code indexes it by op times the entry
size). 2.0's entries are 19 bytes (bc20/bcc's DGROUP.ASM: DS:3F98, 214 ops, up to
REG_CLASS_MASK_TABLE at DS:4F7A). 1.01's are 20: TCC.EXE was built with -a, which puts the
word at entry + 4, after a pad byte; everything after it is one byte later (SAVEREGS.C:
`mov dx,14h; imul dx`). The tool lays 2.0's entries out that way, finds 1.01's table by
2.0's ops 1..27 (no mnemonic pointer, so the same bytes in both), and pairs the entries by
mnemonic (first word, case ignored: 1.01 writes the 8087 mnemonics in capitals) and the
rest of their bytes.

Tokens (CURRENT_TOKEN, TOKEN.H's TOK_ names). Three tables give them:
- the C keyword groups (C31_KEYWORD_GROUPS, BCC DS:16CA: far pointer and count of
  {token word, text} entries; 1.01's found by the same shape): codes 1..0x73, paired by text;
- the inline assembler's keyword table (ASM_KEYWORD_TABLE, BCC DS:2AAE, 245 sorted {text,
  token byte, flags byte} entries; SCAN_ASM_TOKEN in bc20/bcc parser/ASMSTMT.C returns the
  token of a mnemonic, register or operand keyword): the codes above 0x73, each a class of
  asm keywords, paired by their keywords. The scanner's own codes 0x7B (any other character)
  and 0x7C (end of line) in 2.0 are literals in its code, not in the table; they sit between
  table classes, so they pair by place;
- the three precedence tables indexed by token, one byte per code up to and including the
  "no token" code (BINARY_PRECEDENCE_BY_TOKEN DS:1216, STACK_PRECEDENCE_BY_OP DS:1299,
  PREFIX_PRECEDENCE_BY_TOKEN DS:131C in 2.0, 0x83 bytes each, back to back): the number of
  codes, so the "no token" code is the last index (TOK_NONE), and a check of the pairing
  (every paired code must have the same three precedences in both).

The report prints each table's pairing and the runs with their shift. --write regenerates
src/include/TOKEN.H from bc20/bcc's (names, order, comments): every name takes 1.01's
number; a name whose code 1.01 lacks would be left undefined and listed at the end. Code
ops have no names in the headers (bc20/bcc's sources write them as numbers), so there is
nothing to write for them: a carried source that uses a code op above 0x73 writes 1.01's
number (one lower than 2.0's from 0x75 up) as a literal.
"""
import argparse, difflib, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TCC_ROOT = os.path.dirname(HERE)
REPO = os.path.dirname(os.path.dirname(TCC_ROOT))
BC20_TOKEN_H = os.path.join(REPO, 'bc20', 'bcc', 'src', 'include', 'TOKEN.H')
OUT_TOKEN_H = os.path.join(TCC_ROOT, 'src', 'include', 'TOKEN.H')

# 2.0's addresses (bc20/bcc src/data/DGROUP.ASM)
B_ANCHOR = (0x3F8A, b'scopy@\0ftol@\0')
B_OPTABLE, B_OPS, B_REGCLASS = 0x3F98, 214, 0x4F7A
B_KWGROUPS, B_KWGROUP_COUNT = 0x16CA, 6
B_ASMKW, B_ASMKW_COUNT = 0x2AAE, 245
B_PREC = (('BINARY_PRECEDENCE_BY_TOKEN', 0x1216), ('STACK_PRECEDENCE_BY_OP', 0x1299),
          ('PREFIX_PRECEDENCE_BY_TOKEN', 0x131C))
B_NTOKENS = 0x83
# Op numbers the merged SAVEREGS.C found in TCC.EXE (2.0 -> 1.01): its literals.
OP_EVIDENCE = {0x84: 0x83, 0x8F: 0x8E, 0xB7: 0xB6, 0xA9: 0xA8, 0xAD: 0xAC, 0xAE: 0xAD,
               0xB2: 0xB1, 0x8A: 0x89, 0x8B: 0x8A, 0x8C: 0x8B, 0x90: 0x8F, 0x7F: 0x7E,
               0x93: 0x92, 0x94: 0x93, 0x57: 0x57, 0x61: 0x61, 0x67: 0x67, 0x6C: 0x6C,
               0x73: 0x73}
# Token codes the merged OPPREC.C found: no token 0x81 (2.0 0x82).
TOKEN_EVIDENCE = {0x82: 0x81}


class Image:
    def __init__(self, path):
        self.data = open(path, 'rb').read()
        if self.data[:2] != b'MZ':
            sys.exit(f'{path}: not an MZ executable')
        hdr = struct.unpack_from('<H', self.data, 8)[0] * 16
        ss = struct.unpack_from('<H', self.data, 0x0E)[0]
        self.base = hdr + ss * 16
        self.path = path

    def ds(self, off, n):
        return self.data[self.base + off:self.base + off + n]

    def word(self, off):
        return struct.unpack_from('<H', self.data, self.base + off)[0]

    def text(self, off):
        p = self.base + off
        if not 0 <= p < len(self.data):
            return None
        e = self.data.find(b'\0', p, p + 64)
        if e < 0:
            return None
        s = self.data[p:e]
        if not s or any(c < 0x20 and c != 9 or c > 0x7E for c in s):
            return None
        return s.decode('latin-1')

    def find_all(self, needle, limit=0x10000):
        seg = self.data[self.base:self.base + limit]
        return [m.start() for m in re.finditer(re.escape(needle), seg)]


def pair_seq(a, b, close):
    """difflib pairing of two key lists: rows (i or None, j or None, changed). In a replaced
    block, entries are paired by place while close(a[i], b[j]) holds (changed = True)."""
    rows = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag == 'equal':
            rows += [(i1 + k, j1 + k, False) for k in range(i2 - i1)]
            continue
        bi, tj = list(range(i1, i2)), list(range(j1, j2))
        while bi and tj and close(a[bi[0]], b[tj[0]]):
            rows.append((bi.pop(0), tj.pop(0), True))
        rows += [(i, None, False) for i in bi] + [(None, j, False) for j in tj]
    return rows


def runs(pairs):
    out = []
    for b, t in sorted(p[:2] for p in pairs if None not in p[:2]):
        if out and out[-1][1] + 1 == b and out[-1][3] + 1 == t:
            out[-1][1], out[-1][3] = b, t
        else:
            out.append([b, b, t, t])
    return out


def fail(msg):
    sys.exit('codes101.py: ' + msg)


# ---- code ops ----

def relayout(entry19):
    """2.0's 19-byte entry laid out as 1.01's 20 bytes: a pad byte before the word at +3."""
    return entry19[:3] + b'\0' + entry19[3:]


def code_ops(bcc, tcc):
    b = [bcc.ds(B_OPTABLE + 19 * i, 19) for i in range(B_OPS)]
    if bcc.ds(B_OPTABLE + 19 * B_OPS, 4) != bcc.ds(B_REGCLASS, 4):
        fail('BCC.EXE: the op table does not end at REG_CLASS_MASK_TABLE')
    probe = b''.join(relayout(e) for e in b[1:28])
    hits = tcc.find_all(probe)
    if len(hits) != 1:
        fail(f'TCC.EXE: 2.0 ops 1..27 laid out under -a found {len(hits)} times')
    tstart = hits[0] - 20
    regclass = bcc.ds(B_REGCLASS, 16)
    end = tcc.find_all(regclass)
    end = [e for e in end if e > tstart and (e - tstart) % 20 == 0]
    if not end:
        fail('TCC.EXE: no REG_CLASS_MASK_TABLE after the op table')
    tops = (end[0] - tstart) // 20
    t = [tcc.ds(tstart + 20 * i, 20) for i in range(tops)]

    def key(img, e, skip):
        p = struct.unpack_from('<H', e)[0]
        m = img.text(p) if p else ''
        word = (m or '?').split()[0].lower() if m else ''
        return (word, e[2:] if skip else relayout(e)[2:])
    kb = [key(bcc, e, False) for e in b]
    kt = [key(tcc, e, True) for e in t]
    # same mnemonic and at most two bytes different: the same op, changed
    rows = pair_seq(kb, kt, lambda x, y: x[0] == y[0] and
                    sum(p != q for p, q in zip(x[1], y[1])) <= 2)
    return {'b': b, 't': t, 'tstart': tstart, 'tops': tops, 'kb': kb, 'kt': kt, 'rows': rows}


# ---- tokens ----

def kw_groups(img, at):
    groups = []
    for g in range(B_KWGROUP_COUNT):
        off, seg, count = struct.unpack_from('<HHH', img.data, img.base + at + 6 * g)
        groups.append((off, seg, count))
    return groups


def kw_entries(img, groups):
    """{code: set of texts}"""
    codes = {}
    for off, seg, count in groups:
        for k in range(count):
            tok, p = struct.unpack_from('<HH', img.data, img.base + off + 4 * k)
            s = img.text(p)
            if s is None or tok > 0xFF:
                return None
            codes.setdefault(tok, set()).add(s)
    return codes


def find_kw_groups(img, want_seg):
    """1.01's keyword group table: six {offset, segment, count} records whose entries tile
    one block and read as {token, text}."""
    found = []
    seg = img.data[img.base:img.base + 0x10000]
    for m in re.finditer(re.escape(struct.pack('<H', want_seg)), seg):
        at = m.start() - 2
        if at < 0 or at % 2:
            continue
        try:
            groups = kw_groups(img, at)
        except struct.error:
            continue
        if any(s != want_seg or not 0 < c < 0x80 for _, s, c in groups):
            continue
        spans = sorted((o, o + 4 * c) for o, _, c in groups)
        if any(spans[i][1] != spans[i + 1][0] for i in range(len(spans) - 1)):
            continue
        if kw_entries(img, groups):
            found.append(at)
    return found


def asm_table(img, at, count):
    out = []
    for i in range(count):
        p, tok, flags = struct.unpack_from('<HBB', img.data, img.base + at + 4 * i)
        s = img.text(p)
        if s is None:
            return out
        out.append((s, tok, flags))
    return out


def tokens(bcc, tcc):
    bg = kw_groups(bcc, B_KWGROUPS)
    bseg = bg[0][1]
    bkw = kw_entries(bcc, bg)
    tseg = struct.unpack_from('<H', tcc.data, 0x0E)[0]  # DGROUP's paragraph, before relocation
    kw_at = find_kw_groups(tcc, tseg)
    if len(kw_at) != 1:
        fail(f'TCC.EXE: keyword group table found {len(kw_at)} times')
    tg = kw_groups(tcc, kw_at[0])
    tkw = kw_entries(tcc, tg)
    # C keywords: a code pairs with the code that registers one of its texts
    kpairs = {}
    for cb, texts in bkw.items():
        ct = {c for c, tt in tkw.items() if tt & texts}
        if len(ct) > 1:
            fail(f'keyword code {cb:#x} pairs with {sorted(ct)}')
        kpairs[cb] = ct.pop() if ct else None
    # asm keywords
    basm = asm_table(bcc, B_ASMKW, B_ASMKW_COUNT)
    if len(basm) != B_ASMKW_COUNT:
        fail('BCC.EXE: ASM_KEYWORD_TABLE is not 245 entries at DS:2AAE')
    first = basm[1][0]                     # basm[0] is '$'
    cands = []
    for so in tcc.find_all(b'\0' + first.encode() + b'\0'):
        cands += [h - 4 for h in tcc.find_all(struct.pack('<H', so + 1))]
    cands = [c for c in cands if tcc.text(tcc.word(c)) == basm[0][0]]
    if len(cands) != 1:
        fail(f'TCC.EXE: ASM_KEYWORD_TABLE found {len(cands)} times')
    tasm_at = cands[0]
    tasm = asm_table(tcc, tasm_at, 400)
    n = 1                                  # the table is sorted: it ends where order breaks
    while n < len(tasm) and tasm[n][0] > tasm[n - 1][0]:
        n += 1
    tasm = tasm[:n]
    bclass, tclass = {}, {}
    for s, tok, _ in basm:
        bclass.setdefault(tok, set()).add(s)
    for s, tok, _ in tasm:
        tclass.setdefault(tok, set()).add(s)
    tdict = {s: tok for s, tok, _ in tasm}
    # each 2.0 class goes to the 1.01 class most of its keywords have; when two 2.0 classes
    # go to one 1.01 class, the larger keeps it and the smaller has no code of its own in 1.01
    votes = {}
    for cb, words in bclass.items():
        v = {}
        for w in words:
            if w in tdict:
                v[tdict[w]] = v.get(tdict[w], 0) + 1
        votes[cb] = max(v.items(), key=lambda x: x[1])[0] if v else None
    apairs, notes, merged = {}, [], {}
    for cb, ct in sorted(votes.items()):
        rivals = [c for c, t in votes.items() if c != cb and t == ct and t is not None]
        if any(len(bclass[c]) > len(bclass[cb]) for c in rivals):
            apairs[cb] = None
            merged[cb] = ct
            notes.append(f'2.0 asm class {cb:#x} ({", ".join(sorted(bclass[cb]))}) is part of '
                         f'1.01 class {ct:#x}, with 2.0 class '
                         f'{max(rivals, key=lambda c: len(bclass[c])):#x}')
        else:
            apairs[cb] = ct
    # precedence tables: their length is the number of codes
    bprec = [bcc.ds(off, B_NTOKENS) for _, off in B_PREC]
    if B_PREC[1][1] - B_PREC[0][1] != B_NTOKENS or B_PREC[2][1] - B_PREC[1][1] != B_NTOKENS:
        fail('the 2.0 precedence tables are not 0x83 bytes each')
    hits = tcc.find_all(bprec[0][:0x60])
    if len(hits) != 1:
        fail(f'TCC.EXE: BINARY_PRECEDENCE_BY_TOKEN found {len(hits)} times')
    t0 = hits[0]
    h1 = [h for h in tcc.find_all(bprec[1][:0x60]) if h > t0]
    h2 = [h for h in tcc.find_all(bprec[2][:0x60]) if h1 and h > h1[0]]
    if not h1 or not h2 or h1[0] - t0 != h2[0] - h1[0]:
        fail('TCC.EXE: the three precedence tables are not back to back and of one size')
    tn = h1[0] - t0
    tprec = [tcc.ds(t0, tn), tcc.ds(h1[0], tn), tcc.ds(h2[0], tn)]
    # the whole map: keyword codes, asm classes, the scanner's own codes by place, no token
    full = {}
    for cb in range(B_NTOKENS):
        if cb in kpairs:
            full[cb] = kpairs[cb]
        elif cb in apairs:
            full[cb] = apairs[cb]
    full[B_NTOKENS - 1] = tn - 1
    # codes in no table (0 end of input; 2.0's 0x7B and 0x7C, the asm scanner's own): by
    # place, when the paired codes on both sides have one shift (or there is one side only)
    for cb in range(B_NTOKENS):
        if cb in full:
            continue
        lo = max((c for c in full if c < cb and full[c] is not None), default=None)
        hi = min((c for c in full if c > cb and full[c] is not None), default=None)
        shifts = {full[c] - c for c in (lo, hi) if c is not None}
        full[cb] = cb + shifts.pop() if len(shifts) == 1 else 'gap'
    return {'bkw': bkw, 'tkw': tkw, 'kpairs': kpairs, 'basm': basm, 'tasm': tasm,
            'tasm_at': tasm_at, 'bclass': bclass, 'tclass': tclass, 'apairs': apairs,
            'notes': notes, 'bprec': bprec, 'tprec': tprec, 'tprec_at': (t0, h1[0], h2[0]),
            'tn': tn, 'full': full, 'tkw_at': kw_at[0], 'merged': merged}


DEFINE = re.compile(r'^(#define (TOK_\w+) )0x([0-9A-F]{2})(\s+/\*.*)$')


def write_token_h(full, notes):
    src = open(BC20_TOKEN_H, newline='').read()
    lines = src.split('\n')
    out, dropped, changed = [], [], []
    for line in lines:
        m = DEFINE.match(line)
        if not m:
            out.append(line)
            continue
        name, num = m.group(2), int(m.group(3), 16)
        t = full.get(num)
        if t is None or t == 'gap':
            dropped.append((name, num, m.group(4).strip()))
            continue
        if t != num:
            changed.append((name, num, t))
        out.append(f'{m.group(1)}0x{t:02X}{m.group(4)}')
    head_end = out.index(next(l for l in out if l.startswith('#ifndef')))
    parts = []
    for b1, b2, t1, t2 in runs(full.items()):
        sh = t1 - b1
        parts.append(f'2.0\'s {b1:#04x}..{b2:#04x} are 1.01\'s {t1:#04x}..{t2:#04x} (' +
                     ('the same' if not sh else f'{-sh} lower' if sh < 0 else f'{sh} higher') + ')')
    only = [b for b in range(B_NTOKENS) if b not in full]
    text = ('Turbo C++ 1.01: the numbers are 1.01\'s, written by tools/codes101.py --write from '
            'bc20/bcc\'s TOKEN.H (names, comments: 2.0\'s keyword table) and the token tables of '
            'TCC.EXE and BCC.EXE; do not edit them by hand.  Against 2.0: ' + '; '.join(parts) +
            '.  Only 2.0 has ' + ('; '.join(notes) if len(notes) == len(only) else
                                  ', '.join(f'{b:#04x}' for b in only) or 'no code') +
            ' (1.01 has no code 2.0 lacks).  The codes '
            'above 0x74 are the inline assembler\'s keyword classes and scanner codes, and the '
            '"no token" code, TOK_NONE.')
    note, line = [], '/*'
    for w in text.split(' '):
        if len(line) + 1 + len(w) > 92:
            note.append(line)
            line = '  '
        line += ' ' + w
    note.append(line + ' */')
    out[head_end:head_end] = note
    if dropped:
        end = out.index('#endif')
        out[end:end] = ['/* Not defined: 2.0 has these codes and 1.01 does not:'] + \
            [f'   {n} {v:#04x} {c}' for n, v, c in dropped] + ['*/']
    with open(OUT_TOKEN_H, 'w', newline='') as f:
        f.write('\n'.join(out))
    print(f'wrote {OUT_TOKEN_H}: {len(changed)} numbers changed '
          f'({", ".join(f"{n} {a:#04x}->{b:#04x}" for n, a, b in changed)}), '
          f'{len(dropped)} left undefined', file=sys.stderr)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--tcc', default=os.path.join(TCC_ROOT, 'toolchain', 'TC101', 'BIN', 'TCC.EXE'))
    ap.add_argument('--bcc', default=os.path.join(TCC_ROOT, 'toolchain', 'BC20', 'BIN', 'BCC.EXE'))
    ap.add_argument('--write', action='store_true', help='regenerate src/include/TOKEN.H')
    a = ap.parse_args()
    tcc, bcc = Image(a.tcc), Image(a.bcc)
    # BCC.EXE's SS is not DGROUP: anchor on STR_SCOPY_2 ("scopy@", "ftol@"), DS:3F8A
    at = bcc.data.find(B_ANCHOR[1])
    if at < 0 or bcc.data.find(B_ANCHOR[1], at + 1) >= 0:
        fail('BCC.EXE: the DGROUP anchor is not found exactly once')
    bcc.base = at - B_ANCHOR[0]
    if (tcc.base, bcc.base) != (0xA990, 0xEEF0):
        fail(f'DGROUP at file {tcc.base:#x}, {bcc.base:#x}; expected 0xa990, 0xeef0')
    bad = 0

    # code ops
    ops = code_ops(bcc, tcc)
    print(f'# Code ops: BCC.EXE OPCODE_DESCRIPTOR_TABLE DS:{B_OPTABLE:X}, {B_OPS} entries of 19 '
          f'bytes; TCC.EXE DS:{ops["tstart"]:X}, {ops["tops"]} entries of 20 bytes '
          f'(CODE_OP_INFO_TABLE = entry + 4, DS:{ops["tstart"] + 4:X})')
    print('# BCC\tTCC\tstatus\tmnemonic (every op; `changed`: other bytes in the entry, at the '
          '1.01 offsets shown as 2.0 -> 1.01)')
    opmap = {}
    for i, j, changed in ops['rows']:
        if i is not None and j is not None:
            opmap[i] = j
            st = 'changed' if changed else 'same' if i == j else 'renumbered'
            m = ops['kt'][j][0]
        elif i is not None:
            st, m = 'only-2.0', ops['kb'][i][0]
        else:
            st, m = 'only-1.01', ops['kt'][j][0]
        extra = ''
        if changed:
            x, y = relayout(ops['b'][i]), ops['t'][j]
            extra = '  ' + ', '.join(f'+{k} {x[k]:02X}->{y[k]:02X}' for k in range(2, 20)
                                     if x[k] != y[k])
        print(f'{"-" if i is None else hex(i)}\t{"-" if j is None else hex(j)}\t{st}\t'
              f'{m or "(no mnemonic)"}{extra}')
    for b1, b2, t1, t2 in runs(opmap.items()):
        print(f'# ops BCC {b1:#04x}..{b2:#04x} = TCC {t1:#04x}..{t2:#04x} (shift {t1 - b1:+d})')
    only2 = [i for i, j, _ in ops['rows'] if j is None]
    only1 = [j for i, j, _ in ops['rows'] if i is None]
    nchanged = sum(c for _, _, c in ops['rows'])
    print(f'# {len(opmap)} ops paired ({nchanged} with other bytes)')
    print(f'# only in 2.0: {", ".join(f"{i:#04x} {ops["kb"][i][0]}" for i in only2) or "none"}; '
          f'only in 1.01: {", ".join(hex(j) for j in only1) or "none"}')
    for b20, t101 in OP_EVIDENCE.items():
        ok = opmap.get(b20) == t101
        bad += not ok
        if not ok:
            print(f'ERROR: op {b20:#x}: SAVEREGS.C says 1.01 {t101:#x}, the tables {opmap.get(b20)}')
    print(f'# SAVEREGS.C\'s {len(OP_EVIDENCE)} op numbers agree: {"yes" if not bad else "NO"}')

    # tokens
    tk = tokens(bcc, tcc)
    print(f'\n# Tokens: TCC.EXE keyword groups DS:{tk["tkw_at"]:X}, ASM_KEYWORD_TABLE '
          f'DS:{tk["tasm_at"]:X} ({len(tk["tasm"])} entries; BCC {B_ASMKW_COUNT}), precedence '
          f'tables DS:{tk["tprec_at"][0]:X}, {tk["tprec_at"][1]:X}, {tk["tprec_at"][2]:X} '
          f'({tk["tn"]:#x} bytes each; BCC {B_NTOKENS:#x})')
    kdiff = [(c, tk['kpairs'][c]) for c in sorted(tk['kpairs']) if tk['kpairs'][c] != c]
    print(f'# C keyword codes: {len(tk["kpairs"])} in 2.0, '
          + ('all the same in 1.01' if not kdiff else
             'differ: ' + ', '.join(f'{b:#x}->{t}' for b, t in kdiff)))
    only_kw = sorted(set(tk['tkw']) - set(v for v in tk['kpairs'].values() if v is not None))
    if only_kw:
        print(f'# keyword codes only in 1.01: {", ".join(hex(c) for c in only_kw)}')
    aw_b = {s for s, _, _ in tk['basm']}
    aw_t = {s for s, _, _ in tk['tasm']}
    print(f'# asm keywords only in 2.0: {", ".join(sorted(aw_b - aw_t)) or "none"}; '
          f'only in 1.01: {", ".join(sorted(aw_t - aw_b)) or "none"}')
    print('# asm class\t2.0 -> 1.01\tkeywords (2.0)')
    for cb, ct in sorted(tk['apairs'].items()):
        words = sorted(tk['bclass'][cb])
        shown = ', '.join(words[:6]) + (f' (+{len(words) - 6})' if len(words) > 6 else '')
        print(f'  {cb:#04x}\t{"-" if ct is None else hex(ct)}\t{shown}')
    for n in tk['notes']:
        print('# ' + n)
    full = tk['full']
    print('# BCC\tTCC\tstatus (codes above 0x73 and those that differ)')
    for cb in range(B_NTOKENS):
        t = full.get(cb)
        if cb > 0x73 or t != cb:
            st = 'only-2.0' if t is None else 'GAP' if t == 'gap' else \
                'same' if t == cb else 'renumbered'
            print(f'{cb:#04x}\t{"-" if not isinstance(t, int) else hex(t)}\t{st}')
            if t == 'gap':
                bad += 1
    tm = {b: t for b, t in full.items() if isinstance(t, int)}
    for b1, b2, t1, t2 in runs(tm.items()):
        print(f'# tokens BCC {b1:#04x}..{b2:#04x} = TCC {t1:#04x}..{t2:#04x} (shift {t1 - b1:+d})')
    # check: the precedences agree for every paired code; every 1.01 code is paired
    for k, (name, _) in enumerate(B_PREC):
        diff = [b for b, t in tm.items() if tk['bprec'][k][b] != tk['tprec'][k][t]]
        if diff:
            bad += 1
            print(f'ERROR: {name}: codes {", ".join(hex(b) for b in diff)} differ')
    unpaired = sorted(set(range(tk['tn'])) - set(tm.values()))
    if unpaired:
        bad += 1
        print(f'ERROR: 1.01 codes paired with nothing: {unpaired}')
    for b20, t101 in TOKEN_EVIDENCE.items():
        if tm.get(b20) != t101:
            bad += 1
            print(f'ERROR: token {b20:#x}: OPPREC.C says 1.01 {t101:#x}, the tables {tm.get(b20)}')
    print(f'# precedence tables agree for all {len(tm)} paired codes; OPPREC.C\'s "no token" '
          f'agrees: {"yes" if not bad else "NO"}')
    if bad:
        sys.exit(1)
    if a.write:
        write_token_h(tm, [f'{b:#04x}, the class of the asm keyword'
                           f'{"s" if len(tk["bclass"][b]) > 1 else ""} '
                           f'{", ".join(sorted(tk["bclass"][b]))}, which 1.01 puts in its class '
                           f'{t:#04x}'
                           for b, t in sorted(tk['merged'].items())])


if __name__ == '__main__':
    main()
