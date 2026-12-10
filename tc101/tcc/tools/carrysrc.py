#!/usr/bin/env python3
"""Copy a bc20/bcc source for a TCC.EXE target, keeping its bytes apart from its header lines.

    python3 tc101/tcc/tools/carrysrc.py BC20SRC OUTFILE [--compiler NAME|none] [--opts "..."]

The `/* target: X */` line is rewritten to the TCC target carrytargets.py names for the BCC
target X (<tcc_segment>_<module>, from map/carry.tsv). `--opts` replaces the `/* opts: */`
line (or adds one after the target line); `--compiler` replaces, adds or (with `none`) removes
the `/* compiler: */` line, which selects one of exhume.toml's [toolchain.compilers]. Line
endings are kept (Turbo C 2.01 needs CR LF, and the BC20 sources have them).
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TCC = os.path.dirname(HERE)


def tcc_target(bcc_target):
    seg, _, mod = bcc_target.partition('_')
    if seg == 'CODE':
        n, _, mod = mod.partition('_'); seg = 'CODE_' + n
    segs = set()
    for l in open(os.path.join(TCC, 'map', 'carry.tsv')):
        if l.startswith('#'): continue
        f = l.split('\t')
        if f[0] == seg and f[1] == mod and f[4] in ('same', 'similar'): segs.add(f[5])
    if len(segs) != 1: sys.exit(f'{bcc_target}: TCC segments {sorted(segs)}')
    return segs.pop() + '_' + mod


def main(a):
    if len(a) < 2: sys.exit(__doc__)
    src, out = a[0], a[1]
    opts = a[a.index('--opts') + 1] if '--opts' in a else None
    comp = a[a.index('--compiler') + 1] if '--compiler' in a else None
    text = open(src, 'rb').read().decode('latin1')
    nl = '\r\n' if '\r\n' in text else '\n'
    m = re.search(r'/\*\s*target:\s*(\w+)\s*\*/', text)
    if not m: sys.exit(f'{src}: no target line')
    tgt = tcc_target(m.group(1))
    text = text[:m.start()] + f'/* target: {tgt} */' + text[m.end():]
    end_target = text.index(nl, text.index('/* target:')) + len(nl)
    if opts is not None:
        o = re.search(r'/\*\s*opts:[^*]*\*/', text[:4000])
        if o: text = text[:o.start()] + f'/* opts: {opts} */' + text[o.end():]
        else: text = text[:end_target] + f'/* opts: {opts} */' + nl + text[end_target:]
    if comp is not None:
        c = re.search(r'/\*\s*compiler:\s*\w+\s*\*/[ \t]*(\r?\n)?', text[:4000])
        new = '' if comp == 'none' else f'/* compiler: {comp} */' + nl
        if c: text = text[:c.start()] + new + text[c.end():]
        else: text = text[:end_target] + new + text[end_target:]
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    open(out, 'wb').write(text.encode('latin1'))
    print(out, tgt)


if __name__ == '__main__':
    main(sys.argv[1:])
