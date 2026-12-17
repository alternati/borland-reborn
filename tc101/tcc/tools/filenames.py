"""Keep map/filenames.tsv: every source's segment, name and the evidence for the name.

    ../../.venv/bin/python tools/filenames.py            # check
    ../../.venv/bin/python tools/filenames.py --write    # rewrite the columns it works out

Columns of map/filenames.tsv, one row per .C and .ASM file of src/ (the headers are listed in
src/include/README.md):

    segment    the source's `/* target: */` line, or - (DGROUP.ASM, which has none)
    file       its path under src/
    bcc file   where bc20/bcc has the same functions, or - (found by the old module names in
               both projects' target tables, not by file name; several when 1.01 has in one
               module what 2.0 has in more)
    kind       original (Borland's name, with a source for it), inferred or descriptive
    functions  how many the target table has, how many of them tools/carrysurvey.py found the
               `same` or `similar` in BCC.EXE (other: found or carried by hand), and the names
               that only one of the two projects has (a name that 2.0's table has and its
               source no longer uses, or a leading underscore, is left out)
    evidence   why the name fits what the file does in 1.01, written by hand

--write keeps kind and evidence, and leaves them as ? for a new file.  The check compares the
other columns with the sources and tables, and looks for each function or variable the
evidence names (a word in capitals with an underscore) in the source it is about.
"""
import argparse
import os
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BCC = ROOT.parent.parent / 'bc20' / 'bcc'
OUT = ROOT / 'map' / 'filenames.tsv'
HEAD = ['segment', 'file', 'bcc file', 'kind', 'functions', 'evidence']
KINDS = ('original', 'inferred', 'descriptive')
TARGET = re.compile(r'/\*\s*target:\s*(\w+)\s*\*/')


def sources(root):
    """{path under src/: (target or None, text)}"""
    found = {}
    for p in sorted((root / 'src').rglob('*')):
        if p.suffix in ('.C', '.ASM') and 'include' not in p.parts:
            text = p.read_text(encoding='latin1')
            m = TARGET.search(text)
            found[p.relative_to(root / 'src').as_posix()] = (m and m[1], text)
    return found


def table(root, target):
    """[(function, the rest of its second column)] of a target table"""
    path = root / 'targets' / f'{target}.tsv'
    rows = [line.split('\t') for line in path.read_text().splitlines()
            if line.strip() and not line.startswith('#')]
    return [(r[0], r[1].split()) for r in rows]


def unit(target):
    """the module name of a target: R3OVR of seg003_R3OVR, or of bc20/bcc's CODE_3_R3OVR"""
    return re.sub(r'^(CODE_\d+|[a-z]+\d+)_', '', target)


def has(text, name):
    return re.search(rf'(?<![\w@])_*{re.escape(name)}(?![\w@])', text)


def code(path, text):
    """a source without its comments"""
    return re.sub(r';.*' if path.endswith('.ASM') else r'(?s)/\*.*?\*/', '', text)


def work_out():
    """{file: (segment, bcc file, functions, text)}"""
    bcc = {unit(t): (path, table(BCC, t), code(path, text)) for path, (t, text) in sources(BCC).items() if t}
    rows = {}
    for path, (target, text) in sources(ROOT).items():
        if not target:
            rows[path] = ('-', '-', '-', text)
            continue
        ours = table(ROOT, target)
        units = dict.fromkeys([u[0] for _, u in ours] + [unit(target)])
        theirs = [bcc[u] for u in units if u in bcc]
        names, old = [n.lstrip('_') for n, _ in ours], [n.lstrip('_') for _, t, _ in theirs for n, _ in t]
        there = '\n'.join(t for _, _, t in theirs)
        how = Counter(u[1] if u[1:] in (['same'], ['similar']) else 'other' for _, u in ours)
        told = f'{len(ours)}' + ''.join(f', {how[k]} {k}' for k in ('same', 'similar', 'other') if how[k])
        if theirs:
            for label, some in (('only 1.01', [n for n in names if n not in old and not has(there, n)]),
                                ('only 2.0', [n for n in old if n not in names and has(there, n)])):
                if some:
                    told += f"; {label}: {' '.join(some)}"
        rows[path] = (target, ' '.join(p for p, _, _ in theirs) or '-', told, text)
    return rows


def kept():
    """{file: row} of the map as it is"""
    if not OUT.exists():
        return {}
    lines = [line.split('\t') for line in OUT.read_text().splitlines()]
    if lines[0] != HEAD or any(len(row) != len(HEAD) for row in lines):
        sys.exit(f'{OUT.name}: want the columns {", ".join(HEAD)} in every line')
    return {row[1]: row for row in lines[1:]}


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--write', action='store_true', help='rewrite the worked-out columns')
    args = ap.parse_args()
    old, new, faults = kept(), {}, []
    for path, (target, bcc, told, text) in work_out().items():
        kind, evidence = (old[path][3], old[path][5]) if path in old else ('?', '?')
        new[path] = [target, path, bcc, kind, told, evidence]
        if kind not in KINDS or evidence in ('', '?'):
            faults.append(f'{path}: no kind or evidence')
        for name in re.findall(r'(?<![\w@])(?!CODE_\d)[A-Z][A-Z0-9]*_[A-Z0-9_]*[A-Z0-9]@?(?![\w@*])', evidence):
            if not has(text, name):
                faults.append(f'{path}: the evidence names {name}, which the source does not have')
    if args.write:
        OUT.write_text('\n'.join('\t'.join(row) for row in [HEAD, *new.values()]) + '\n')
    else:
        faults += [f'{path}: no such source' for path in old if path not in new]
        faults += [f'{path}: out of date; run with --write' for path in new if old.get(path) != new[path]]
        if not faults and list(old) != list(new):
            faults.append('rows out of order; run with --write')
    for fault in faults:
        print(fault)
    kinds = Counter(row[3] for row in new.values())
    print(f'{OUT.relative_to(ROOT)}: {len(new)} sources, ' + ', '.join(f'{kinds[k]} {k}' for k in KINDS)
          + (f'; {len(faults)} to correct' if faults else '; all in step'))
    return 1 if faults else 0


if __name__ == '__main__':
    sys.exit(main())
