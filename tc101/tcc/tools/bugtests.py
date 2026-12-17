"""Repeat the confirmed bugs of docs/FINDINGS.md: compile the small sources of tests/bugs/ with
Borland's own TCC.EXE and look for what the findings say it answers.

    ../../.venv/bin/python tools/bugtests.py [EXE] [NAME ...] [--show]

EXE is the compiler to try (default: Borland's, in the toolchain; a modding build can be given to see
which bugs it no longer has); NAMEs limit the run to those sources; --show prints what each compile
said.  Each source has a line for each compile in its first comment:

    run: SWITCHES | exit CODE | says TEXT | writes TEXT

`says` is looked for in the console text, `writes` in the assembly file (blanks count as one; `;`
comments are left out); `says not` and `writes not` ask that the text is absent.  A run marked
`control:` instead of `run:` is the contrast case: nearly the same source, and the right behaviour.
Each source has both.  SWITCHES may name another of the sources, to be compiled first.  The
compiles go through emu2, each in a directory of its own under build-source/BUGTEST.  The exit code
is 1 when something is not as written.
"""
import argparse
import re
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import modtest

ROOT = modtest.ROOT
TESTS = ROOT / 'tests' / 'bugs'
WORK = ROOT / 'build-source' / 'BUGTEST'
LINE = re.compile(r'^\W*(run|control):\s*(.*?)\s*(?:\*/)?\s*$', re.M)


def squeeze(text):
    return ' '.join(text.split())


def steps(path):
    """[(run or control, switches, [(exit/says/writes, wanted, text)])] of a source"""
    out = []
    head = path.read_text(encoding='latin1').split('*/')[0] + '*/'
    for kind, line in LINE.findall(head):
        switches, *asked = [part.strip() for part in line.split(' | ')]
        wants = []
        for part in asked:
            m = re.fullmatch(r'(exit|says|writes)( not)? (.*)', part)
            if not m:
                sys.exit(f'{path.name}: what is "{part}"?')
            wants.append((m[1], not m[2], m[3]))
        out.append((kind, switches.split(), wants))
    kinds = {kind for kind, _, _ in out}
    if kinds != {'run', 'control'}:
        sys.exit(f'{path.name}: wants run: and control: lines')
    return out


def compile_one(exe, path, switches, d):
    """(exit code, console text, assembly text)"""
    d.mkdir(parents=True)
    (d / 'TCC.EXE').symlink_to(exe)
    (d / 'TURBOC.CFG').write_bytes(b'')
    for source in [path, *(TESTS / s for s in switches if not s.startswith('-'))]:
        (d / source.name).write_bytes(source.read_bytes().replace(b'\r\n', b'\n').replace(b'\n', b'\r\n'))
    code, said = modtest.run('TCC.EXE', [*switches, path.name], d)
    said = re.sub(r'(?m)^\s*Available memory.*$|^.*Copyright.*$', '', said.decode('latin1').replace('\r', ''))
    asm = next((p.read_text(encoding='latin1') for p in d.iterdir()
                if p.name.upper() == path.stem + '.ASM'), '')
    return code, '\n'.join(x for x in said.split('\n') if x.strip()), re.sub(r'(?m)^\s*;.*$', '', asm)


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('names', nargs='*', metavar='EXE or NAME')
    ap.add_argument('--show', action='store_true', help='print what each compile said')
    args = ap.parse_args()
    exe = modtest.ORIGINAL
    if args.names and args.names[0].upper().endswith('.EXE'):
        exe = Path(args.names.pop(0))
    if not exe.exists() or not modtest.EMU2.exists():
        sys.exit(f'missing: {exe if not exe.exists() else modtest.EMU2} (README, "It runs")')
    paths = sorted(p for p in TESTS.iterdir() if p.suffix in ('.C', '.CPP'))
    if args.names:
        paths = [p for p in paths if p.stem in [n.upper().split('.')[0] for n in args.names]]
    if not paths:
        sys.exit('no such test')
    shutil.rmtree(WORK, ignore_errors=True)
    total = {'run': [0, 0], 'control': [0, 0]}
    for path in paths:
        for number, (kind, switches, wants) in enumerate(steps(path), 1):
            code, said, asm = compile_one(exe.resolve(), path, switches, WORK / path.stem / str(number))
            faults = []
            for what, wanted, text in wants:
                if what == 'exit':
                    found = str(code) == text
                else:
                    found = squeeze(text) in squeeze(said if what == 'says' else asm)
                if found != wanted:
                    faults.append(f'{what} {"" if wanted else "not "}{text}')
            total[kind][0] += not faults
            total[kind][1] += 1
            name = 'the bug    ' if kind == 'run' else 'the control'
            print(f'{path.name:13} {" ".join(switches):22} {name} '
                  + ('as the findings say' if not faults else f'NOT: {"; ".join(faults)}; exit code {code}'))
            if args.show or faults:
                lines = said.split('\n')
                for line in lines[:6] + ([f'... {len(lines) - 7} lines'] if len(lines) > 7 else []) + lines[6:][-1:]:
                    print(f'    {line}')
    bugs, controls = total['run'], total['control']
    print(f'{len(paths)} sources: {bugs[0]} of {bugs[1]} compiles show the bug, '
          f'{controls[0]} of {controls[1]} controls are right')
    return 0 if bugs[0] == bugs[1] and controls[0] == controls[1] else 1


if __name__ == '__main__':
    sys.exit(main())
