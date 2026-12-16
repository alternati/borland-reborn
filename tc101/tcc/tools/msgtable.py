#!/usr/bin/env python3
"""Pair Turbo C++ 1.01's message table with Borland C++ 2.0's, and write 1.01's MSG.H.

    python3 tc101/tcc/tools/msgtable.py [--write] [--tcc EXE] [--bcc EXE]

Both compilers report a diagnostic by its number, an index into a table of word offsets at the
start of the message image: the text of number n is at image + word[n] (TCC.EXE seg004
BCC_MESSAGE_TEXT, file 0x5F04: `shl ax,1; les bx,image; add bx,ax; mov ax,es:[bx]`; BCC's is
bc20/bcc/src/diag/MSGGET.C). A 0 word is a number not used. The image is TCC.EXE's overlay
ovr092 (map/tcc-segments.tsv) and BCC.EXE's ovr095_C71MSG (bc20/bcc/src/diag/MESSAGES.C).
Each is found by its first text, "Noerror", whose offset is the table's own size (2 bytes a
number); TCC's must be ovr092 exactly, BCC's the 393 numbers and 13406 bytes of MESSAGES.C.

The numbers are paired by text (an alignment of the two lists, unused numbers included). The
report has one line per number, tab-separated:

    BCC  TCC  status  text

status is `same` (same number and text), `renumbered` (same text, another number),
`text-changed` (paired by place, wording differs; the text shown is 1.01's, 2.0's follows
after ` <- `), `only-2.0` or `only-1.01`; `-` for a number the other side lacks; an unused
number's text is `-`. A summary follows: counts and the runs with their shift.

--write regenerates src/include/MSG.H from bc20/bcc's MSG.H (names, format): every name keeps
its comment and takes 1.01's number; a name whose message 1.01 words differently keeps its
name and gets 1.01's text as comment; a name whose message 1.01 lacks is not defined (listed in
a comment at the end, so a carried source using it fails to compile); messages only 1.01 has
are listed there too, unnamed. EXTRA names the messages the 1.01 sources need besides.
"""
import argparse, difflib, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TCC_ROOT = os.path.dirname(HERE)                          # tc101/tcc
REPO = os.path.dirname(os.path.dirname(TCC_ROOT))
BC20_MSG_H = os.path.join(REPO, 'bc20', 'bcc', 'src', 'include', 'MSG.H')
OUT_MSG_H = os.path.join(TCC_ROOT, 'src', 'include', 'MSG.H')
SEGMENTS = os.path.join(TCC_ROOT, 'map', 'tcc-segments.tsv')
ANCHOR = b'Noerror\0'


def read_table(path):
    """(file offset, image size, texts): texts[n] is number n's text, None when unused."""
    data = open(path, 'rb').read()
    at = data.find(ANCHOR)
    if at < 0 or data.find(ANCHOR, at + 1) >= 0:
        sys.exit(f'{path}: "Noerror" not found exactly once')
    for count in range(1, 1024):
        base = at - 2 * count
        if base >= 0 and struct.unpack_from('<H', data, base)[0] == 2 * count:
            break
    else:
        sys.exit(f'{path}: no offset table before "Noerror"')
    offsets = struct.unpack_from(f'<{count}H', data, base)
    texts, end = [], 0
    for off in offsets:
        if off == 0:
            texts.append(None)
            continue
        if off < 2 * count:
            sys.exit(f'{path}: offset {off:#x} inside the table')
        stop = data.index(b'\0', base + off)
        texts.append(data[base + off:stop].decode('latin-1'))
        end = max(end, stop + 1 - base)
    return base, end, texts


def ovr092():
    for line in open(SEGMENTS):
        f = line.rstrip('\n').split('\t')
        if len(f) > 4 and f[1] == 'ovr092':
            return int(f[3], 16), int(f[4], 16)
    sys.exit('map/tcc-segments.tsv: no ovr092 row')


def pair(bcc, tcc):
    """Rows (bcc number or None, tcc number or None, status)."""
    rows = []
    ops = difflib.SequenceMatcher(None, bcc, tcc, autojunk=False).get_opcodes()
    for tag, i1, i2, j1, j2 in ops:
        if tag == 'equal':
            for k in range(i2 - i1):
                rows.append((i1 + k, j1 + k, 'same' if i1 == j1 else 'renumbered'))
            continue
        bi, tj = list(range(i1, i2)), list(range(j1, j2))
        # a replaced block: pair by place while the wordings are close
        while bi and tj and bcc[bi[0]] and tcc[tj[0]] and \
                difflib.SequenceMatcher(None, bcc[bi[0]], tcc[tj[0]]).ratio() >= 0.75:
            rows.append((bi.pop(0), tj.pop(0), 'text-changed'))
        rows += [(b, None, 'only-2.0') for b in bi]
        rows += [(None, t, 'only-1.01') for t in tj]
    return rows


def runs(rows):
    """Runs of consecutive paired numbers with one shift: (b1, b2, t1, t2, shift)."""
    out = []
    for b, t, st in rows:
        if b is None or t is None:
            continue
        if out and out[-1][1] + 1 == b and out[-1][3] + 1 == t:
            out[-1][1], out[-1][3] = b, t
        else:
            out.append([b, b, t, t, t - b])
    return out


def esc(text):
    return text.replace('\\', '\\\\').replace('"', '\\"')


# messages the 1.01 sources report that bc20/bcc's MSG.H leaves as literals: 1.01's number -> name
EXTRA = {40: 'MSG_UNEXPECTED_END_COMMENT', 60: 'MSG_TOO_MANY_MESSAGES', 105: 'MSG_OPERATOR_NOT_APPLICABLE',
         143: 'MSG_MUST_DECLARED_NONE', 145: 'MSG_MUST_DECLARED_TWO', 160: 'MSG_DEFAULT_ARG_CHANGED',
         163: 'MSG_FAR_CLASS_NEAR_BASE', 164: 'MSG_NEAR_CLASS_FAR_BASE', 181: 'MSG_NOT_ACCESSIBLE',
         196: 'MSG_EQUALS_EXPECTED', 217: 'MSG_LPAREN_EXPECTED', 259: 'MSG_ACCESS_PUBLIC_PROTECTED',
         275: 'MSG_FRIEND_SIGNATURE', 316: 'MSG_TEMPORARY_PARAMETER', 333: 'MSG_RESTARTING_ASSEMBLY'}

DEFINE = re.compile(r'#define (MSG_\w+) (\d+) +/\* (.*) \*/$')


def write_msg_h(rows, bcc, tcc):
    to_tcc = {b: (t, st) for b, t, st in rows if b is not None}
    lines = open(BC20_MSG_H, newline='').read().split('\n')
    defs, dropped = [], []
    for line in lines:
        m = DEFINE.match(line)
        if not m:
            continue
        name, num, comment = m.group(1), int(m.group(2)), m.group(3)
        if esc(bcc[num]) != comment:
            sys.exit(f'bc20 MSG.H: {name} {num}: comment is not BCC.EXE\'s text')
        t, st = to_tcc[num]
        if t is None:
            dropped.append((name, num, comment))
            continue
        if st == 'text-changed':
            comment = esc(tcc[t])
        defs.append((t, name, comment))
    for t, name in EXTRA.items():
        if any(t == d[0] or name == d[1] for d in defs):
            sys.exit(f'EXTRA: {name} {t} is in bc20 MSG.H already')
        defs.append((t, name, esc(tcc[t])))
    defs.sort()
    out = [
        '/* MSG.H: diagnostic message numbers of Turbo C++ 1.01.  Every error, warning and fatal',
        '   error is reported by its index in the message table (TCC.EXE\'s overlay ovr092; 2.0\'s',
        '   is bc20/bcc\'s src/diag/MESSAGES.C).  The names are bc20/bcc\'s (made from 2.0\'s',
        '   texts, so a _NNN suffix is a 2.0 number); the numbers and the comments are 1.01\'s.',
        '   Only the messages the sources report by number are named, some of them only here',
        '   (EXTRA in the tool).  Generated by tools/msgtable.py --write from TCC.EXE and',
        '   BCC.EXE; do not edit by hand.',
        '   Against 2.0: 0..8 are the same; 2.0 inserted one message at 9, so 2.0\'s 10..301 are',
        '   1.01\'s 9..300 (one lower); 2.0 inserted 18 messages and 4 unused numbers at 302..323,',
        '   so 2.0\'s 324..391 are 1.01\'s 301..368 (23 lower); 2.0 added 392 at the end. */',
        '#ifndef MSG_H',
        '#define MSG_H',
    ]
    for t, name, comment in defs:
        out.append(f'{"#define " + name + " " + str(t):<43} /* {comment} */')
    out.append('/* Not defined: 2.0 has these messages and 1.01 does not (2.0 number, text), so a')
    out.append('   carried source that reports one does not compile:')
    for name, num, comment in dropped:
        out.append(f'   {name} {num}: {comment}')
    only = [t for b, t, st in rows if st == 'only-1.01' and tcc[t] is not None]
    out.append('   Messages only 1.01 has (1.01 number, text): ' +
               ('none. */' if not only else ''))
    for t in only:
        out.append(f'   {t}: {esc(tcc[t])}')
    if only:
        out[-1] += ' */'
    out.append('#endif')
    out.append('')
    with open(OUT_MSG_H, 'w', newline='') as f:
        f.write('\n'.join(out))
    print(f'wrote {OUT_MSG_H}: {len(defs)} names defined, {len(dropped)} left undefined',
          file=sys.stderr)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--tcc', default=os.path.join(TCC_ROOT, 'toolchain', 'TC101', 'BIN', 'TCC.EXE'))
    ap.add_argument('--bcc', default=os.path.join(TCC_ROOT, 'toolchain', 'BC20', 'BIN', 'BCC.EXE'))
    ap.add_argument('--write', action='store_true', help='regenerate src/include/MSG.H')
    a = ap.parse_args()
    tbase, tsize, tcc = read_table(a.tcc)
    if (tbase, tsize) != ovr092():
        sys.exit(f'TCC.EXE table at {tbase:#x} size {tsize:#x} is not ovr092 {ovr092()}')
    bbase, bsize, bcc = read_table(a.bcc)
    if (len(bcc), bsize) != (393, 13406):
        sys.exit(f'BCC.EXE table: {len(bcc)} numbers, {bsize} bytes; MESSAGES.C has 393, 13406')
    rows = pair(bcc, tcc)
    counts = {}
    print('# BCC\tTCC\tstatus\ttext')
    for b, t, st in rows:
        text = tcc[t] if t is not None else bcc[b]
        shown = '-' if text is None else text
        if st == 'text-changed':
            shown += ' <- ' + bcc[b]
        print(f'{"-" if b is None else b}\t{"-" if t is None else t}\t{st}\t{shown}')
        key = st + (' (unused number)' if text is None else '')
        counts[key] = counts.get(key, 0) + 1
    print(f'# TCC.EXE: {len(tcc)} numbers at file {tbase:#x} ({tsize:#x} bytes, ovr092); '
          f'BCC.EXE: {len(bcc)} at file {bbase:#x} ({bsize:#x} bytes)')
    for k in sorted(counts):
        print(f'# {k}: {counts[k]}')
    for b1, b2, t1, t2, sh in runs(rows):
        print(f'# BCC {b1}..{b2} = TCC {t1}..{t2} (shift {sh:+d})')
    if a.write:
        write_msg_h(rows, bcc, tcc)


if __name__ == '__main__':
    main()
