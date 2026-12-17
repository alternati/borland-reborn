#!/usr/bin/env python3
"""Check what the comments of src/ name: identifiers, files, data addresses, function markers.

    python3 tc101/tcc/tools/commentnames.py [--list] [DIR_OR_FILE ...]

The comments came with bc20/bcc's sources, so a name, an address or a place in one can be
2.0's. No compile shows it, and nothing else checks comments. This reads every comment and
string-free stretch of code under src/ (or only the given directories or files, named as
under src/) and reports:

- `name`: an identifier in capitals with an underscore that is neither in the code of any source
  or header nor in symbols.tsv. A sentence that names 2.0 or bc20 may use 2.0's names.
- `file`: a source or header (NAME.C, NAME.ASM, NAME.H, NAME.INC) that is not in src/, under
  the same rule.
- `address`: `extern ... NAME; /* DS:xxxx */` whose address is not symbols.tsv's.
- `marker`: `/* ---- FUNCTION (ovrNNN:OOOO) ---- */` with another segment than the source's target,
  another offset than the target table's, or not after the marker above it. A static function
  that the target table folds into the one before it has no offset there; only its order is
  checked (--list shows them).

Names that are right and in no source are in EXCEPTIONS, each with the reason. The exit code
is 1 when something is reported.
"""
import argparse, os, re, sys

TCC = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(TCC, 'src')
EXTS = ('.C', '.H', '.ASM', '.INC')
EXCEPTIONS = {
    'SEEK_SET': 'C library', 'SEEK_CUR': 'C library', 'SEEK_END': 'C library',
    'LONG_MIN': 'C library (limits.h)',
    'OVR_STUB_FIRST': "the 2.0 ports' name, compared in OVRMGR.ASM",
    'OVR_STUB_LIMIT': "the same", 'SEGTAB_SELECTOR': "the same",
    'EMS_CALL': "the 2.0 ports' name, compared in OVREXMEM.ASM",
    'M00_05': "one of the ports' files (OVREXMEM.ASM)",
}
# the target tables give these names to other rows; the functions are at the rows named here
ROWS = {('ovr088', 'FREE_EXPR_TREE'): 'X023_20', ('ovr088', 'IS_CONSTANT_EXPR'): 'X023_1C'}
COMMENT = re.compile(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
ASM_COMMENT = re.compile(r'(?m);[^\r\n]*(?:\r?\n[ \t]*;[^\r\n]*)*')
IDENT = re.compile(r'(?<![\w@$.\\])([A-Z][A-Z0-9]*_[A-Z0-9_]*[A-Z0-9])(?![\w@])')
FILE = re.compile(r'\b([A-Z][A-Z0-9]{1,7}\.(?:C|ASM|H|INC))\b')
OTHER = re.compile(r'\b(?:2\.0|bc20|bccx)\b')
MARKER = re.compile(r'/\* ---- (\w+) \((\w+):([0-9A-F]{4})\) ----')
EXTERN = re.compile(r'^extern\b[^;\n]*?\b(\w+)(?:\[[^;\n]*\])?;[ \t]*/\* DS:([0-9A-F]{4})\b', re.M)


def comments(path, text):
    """[(start, text)] of the comments, and the text without them."""
    found = [(m.start(), m.end(), m[0]) for m in
             (ASM_COMMENT if path.endswith(('.ASM', '.INC')) else COMMENT).finditer(text)
             if m[0][0] in '/;']
    code, at = [], 0
    for a, b, _ in found:
        code.append(text[at:a])
        at = b
    return [(a, c) for a, _, c in found], ' '.join(code + [text[at:]])


def target(name):
    """(first offset, {function: offset}) of a target table, or None."""
    path = os.path.join(TCC, 'targets', name + '.tsv')
    if not os.path.exists(path):
        return None
    lines = open(path).read().splitlines()
    org = int(re.search(r'org (\w+)', lines[0])[1], 16)
    rows = [x.split('\t') for x in lines[1:] if x.strip() and x[0] != '#']
    return {r[0]: org + int(r[2], 16) for r in rows}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--list', action='store_true', help='show the markers that are not checked')
    ap.add_argument('only', nargs='*', help='directories or files under src/')
    a = ap.parse_args()
    texts = {}
    for d, _, files in os.walk(SRC):
        for f in files:
            if f.endswith(EXTS):
                p = os.path.join(d, f)
                texts[os.path.relpath(p, SRC)] = open(p, encoding='latin1', newline='').read()
    parts = {p: comments(p, t) for p, t in texts.items()}
    files = {os.path.basename(p) for p in texts}
    symbols = {}
    for line in open(os.path.join(TCC, 'symbols.tsv'), encoding='latin1'):
        f = line.rstrip('\n').split('\t')
        if len(f) > 1 and f[0][:1] != '#':
            symbols[f[0]] = f[1]
    known = set(symbols) | set(EXCEPTIONS)
    for _, code in parts.values():
        known |= set(re.findall(r'[A-Za-z_]\w*', code))
    # a name cut before its suffix (NAME_POOL for NAME_POOL_SEG) or after its prefix is no mistake
    stems = {k[:m.start()] for k in known for m in re.finditer('_', k)}
    names = markers = addresses = 0
    bad, unchecked = [], []
    for p in sorted(texts):
        if a.only and not any(p == o or p.startswith(o.rstrip('/') + '/') for o in a.only):
            continue
        t = texts[p]
        for at, c in parts[p][0]:
            line = t.count('\n', 0, at) + 1
            # sentence by sentence; "2.0" does not end one
            for m in re.finditer(r'(?:[^.;]|[.;](?=\S))+[.;]?', re.sub(r'\s*\n[ \t;*]*', ' ', c)):
                s = m[0]
                ids = IDENT.findall(s)
                names += len(ids)
                if OTHER.search(s) or '2.0' in c and 'ot defined: 2.0' in c:
                    continue
                for n in ids:
                    if n not in known and n not in stems:
                        bad.append((p, line, 'name', n))
                for f in FILE.findall(s):
                    if f not in files:
                        bad.append((p, line, 'file', f))
        for m in EXTERN.finditer(t):
            addresses += 1
            if symbols.get(m[1], symbols.get(m[1].upper())) != 'DS:' + m[2]:
                bad.append((p, t.count('\n', 0, m.start()) + 1, 'address',
                            f'{m[1]} DS:{m[2]}, symbols.tsv {symbols.get(m[1])}'))
        tg = re.search(r'target:\s*(\w+)', t)
        table = target(tg[1]) if tg and not p.endswith('.ASM') else None
        last = -1
        for m in MARKER.finditer(t) if table is not None else ():
            name, seg, off = m[1], m[2], int(m[3], 16)
            line = t.count('\n', 0, m.start()) + 1
            markers += 1
            row = ROWS.get((seg, name), name)
            if seg != tg[1].split('_')[0]:
                bad.append((p, line, 'marker', f'{name}: the target is in {tg[1].split("_")[0]}'))
            elif row not in table:
                unchecked.append((p, line, 'marker', f'{name} {seg}:{off:04X} (not in the table)'))
            elif table[row] != off:
                bad.append((p, line, 'marker', f'{name} {off:04X}, target {table[row]:04X}'))
            if off <= last:
                bad.append((p, line, 'marker', f'{name} {off:04X} after {last:04X}'))
            last = off
    for p, line, kind, what in bad + (unchecked if a.list else []):
        print(f'{p}:{line}: {kind}: {what}')
    print(f'{names} names in comments, {addresses} data addresses, {markers} function markers '
          f'({len(unchecked)} static, not in a target table): {len(bad)} wrong')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
