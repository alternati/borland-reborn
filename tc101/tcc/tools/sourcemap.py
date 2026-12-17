"""Write docs/SOURCE-MAP.md: one line for every source, so that the index cannot drift.

    ../../.venv/bin/python tools/sourcemap.py            # check
    ../../.venv/bin/python tools/sourcemap.py --write    # write it again

A line has the source, linked; the segment and module of its `/* target: */` line; its job: the
first part of the header's `Role:` line, or where there is none (assembly) or it only names the
run-time library, the evidence of map/filenames.tsv; and its functions in the order of the target
table, as the source spells them: the first five, and how many more.  The check fails when the file is not what the sources and the map give, when a source
has neither a role nor a row in the map, or when a directory has no text in DIRS.
"""
import argparse
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import filenames

ROOT = filenames.ROOT
OUT = ROOT / 'docs' / 'SOURCE-MAP.md'
SHOWN = 5
DIRS = {
    'driver': 'Start-up, main, options, initialisation, running TASM and TLINK',
    'lexer': 'Input and tokens',
    'preproc': 'Directives, macros, `#if` expressions',
    'parser': 'Statements and declarations, for C++ and for C',
    'cpp': 'Classes, members, overloading, constructors, mangled names',
    'types': 'Types and symbols',
    'expr': 'Expression trees: parsing, checking, folding, inline expansion',
    'diag': 'Messages',
    'codegen': 'Code generator: operations, registers, optimisation, code bytes',
    'inlasm': '`asm` operands',
    'output': 'Object, assembly and debug output',
    'heap': 'Far-memory heap and pools (the `HP*`, `RH*` and bank files are Borland\'s heap library)',
    'overlay': 'Overlay manager',
    'rtl': 'Run-time library',
    'float': '80-bit real arithmetic',
    'data': 'DGROUP',
}
HEAD = """# Source map

Every source of [src/](../src), by directory: what it does, where its code is in TCC.EXE (`segNNN`
is resident, `ovrNNN` an overlay) and its first functions. [SUBSYSTEMS.md](SUBSYSTEMS.md) says how
the parts work together; [src/include/README.md](../src/include/README.md) lists the headers, and
[map/filenames.tsv](../map/filenames.tsv) the evidence for each file's name.

`tools/sourcemap.py --write` writes this page from the sources' `Role:` and `target:` lines, the
target tables and map/filenames.tsv; without `--write` it checks it. Do not edit it by hand.
"""


def role(text):
    """the job in a header comment: the Role line up to its lists and its pointer to this page"""
    m = re.search(r'\bRole:\s*(.*?)\*/', text, re.S)
    if not m:
        return None
    said = ' '.join(m[1].split())
    return re.split(r'\.?\s*(?:Entry points?:|Map of all sources)', said)[0].rstrip(' .;')


def page():
    """(the text, what is wrong)"""
    rows, faults = filenames.kept(), []
    lines = {}
    for path, (target, text) in filenames.sources(ROOT).items():
        folder, name = path.split('/')
        told = role(text)
        if told in (None, 'run-time library'):
            told = rows[path][5] if path in rows else ''
        if not told:
            faults.append(f'{path}: no Role line and no row in map/filenames.tsv')
        names = []
        if target:
            code = filenames.code(path, text)
            found = [re.search(rf"(?<![\w@])_*{re.escape(n.lstrip('_'))}(?![\w@])", code)
                     for n, _ in filenames.table(ROOT, target)]
            names = [m[0] for m in found if m] or re.findall(r'(?m)^\s+public\s+([\w@]+)', code)
        shown = ', '.join(names[:SHOWN]) + (f' and {len(names) - SHOWN} more' if len(names) > SHOWN else '')
        cells = [f'[{name}](../src/{path})', target or 'DGROUP', told.replace('|', '\\|'), shown or '-']
        lines.setdefault(folder, []).append('| ' + ' | '.join(cells) + ' |')
    faults += [f'{d}: no text in DIRS' for d in lines if d not in DIRS]
    out = [HEAD]
    for folder in [d for d in DIRS if d in lines]:
        n = len(lines[folder])
        out += [f'## {folder}', '', f'{DIRS[folder]} ({n} source{"s" * (n != 1)}).', '',
                '| Source | Segment | Job | Functions |', '|---|---|---|---|', *lines[folder], '']
    return '\n'.join(out).rstrip('\n') + '\n', faults, sum(map(len, lines.values()))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--write', action='store_true', help='write the page')
    args = ap.parse_args()
    text, faults, count = page()
    if args.write:
        OUT.write_text(text)
    elif not OUT.exists() or OUT.read_text() != text:
        faults.append('out of date; run with --write')
    for fault in faults:
        print(fault)
    print(f'{OUT.relative_to(ROOT)}: {count} sources' + (f'; {len(faults)} to correct' if faults else '; in step'))
    return 1 if faults else 0


if __name__ == '__main__':
    sys.exit(main())
