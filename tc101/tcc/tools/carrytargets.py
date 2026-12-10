#!/usr/bin/env python3
"""Target tables for TCC.EXE from the carry survey, in the format exhume/tools/match.py reads.

    python3 tc101/tcc/tools/carrytargets.py [--all] [--out DIR] BCCTARGET...

BCCTARGET is a bc20/bcc target name (`ovr118_TLOOK`, `CODE_34_RSTRICMP`). For each, the rows
of map/carry.tsv with that bcc_segment and bcc_module and status `same` or `similar` are
written as targets/<tcc_segment>_<module>.tsv:

    # segment ovr115_TLOOK base 0x4724B size 0x9B org 0x7B
    TYPE_LOOKUP	TLOOK same	0x0	0x9B

base is the FILE OFFSET in TCC.EXE of the module's first paired function (as in
bc20/bcc/targets: exhume/tools/config.py load_targets), org that function's segment-relative
offset (carry.tsv's tcc_offset: CS:IP offset for resident code, offset from the overlay code
start for an overlay), each row's offset is relative to base, and size runs to the end of the
last paired function. The listing-name column carries the module and the survey's status, so
match.py's output shows which rows the survey called `same`. Rows the survey placed by
alignment (`similar`) have approximate boundaries; absent rows are left out. A module whose rows
fall in two TCC segments gets one table per segment.
"""
import collections, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TCC = os.path.dirname(HERE)


def load():
    rows = []
    for l in open(os.path.join(TCC, 'map', 'carry.tsv')):
        if l.startswith('#') or not l.strip(): continue
        f = l.rstrip('\n').split('\t')
        rows.append(dict(bseg=f[0], mod=f[1], name=f[2], status=f[4], tseg=f[5],
                         toff=int(f[6], 16) if f[6] else None, tsize=int(f[7], 16) if f[7] else None,
                         tfile=int(f[12], 16) if f[12] else None))
    return rows


def tables(rows, want):
    by = collections.defaultdict(list)
    for r in rows:
        key = r['bseg'] + '_' + r['mod']
        if want is not None and key not in want: continue
        if r['status'] not in ('same', 'similar') or r['tfile'] is None: continue
        by[(r['tseg'], r['mod'])].append(r)
    for (tseg, mod), rs in sorted(by.items()):
        rs.sort(key=lambda r: r['toff'])
        org = rs[0]['toff']; base = rs[0]['tfile']
        size = max(r['toff'] + r['tsize'] for r in rs) - org
        lines = [f'# segment {tseg}_{mod} base 0x{base:X} size 0x{size:X} org 0x{org:X}\n']
        lines += [f"{r['name']}\t{mod} {r['status']}\t0x{r['toff'] - org:X}\t0x{r['tsize']:X}\n" for r in rs]
        yield f'{tseg}_{mod}', lines


def main(argv):
    out = os.path.join(TCC, 'targets')
    if '--out' in argv:
        i = argv.index('--out'); out = argv[i + 1]; argv = argv[:i] + argv[i + 2:]
    want = None if '--all' in argv else set(a for a in argv if not a.startswith('--'))
    if want is not None and not want: sys.exit(__doc__)
    os.makedirs(out, exist_ok=True)
    for name, lines in tables(load(), want):
        with open(os.path.join(out, name + '.tsv'), 'w', newline='\n') as f: f.writelines(lines)
        print(name, lines[0].strip())


if __name__ == '__main__':
    main(sys.argv[1:])
