"""Test the modding build with edits that change sizes: grown functions, new source files with
data of their own, and changed sources that are compiled with a context source.

    ../../.venv/bin/python tools/modedits.py [--jobs N]

Carried from bc20/bcc/tools/modedits.py.  It needs what the gate leaves (build-source/LINK/base)
and the tracing emu2 (sh exhume/tools/setup-emu2-trace.sh); everything else it makes itself.  It
copies src/ to build-source/MODEDIT/src and changes the copy:

- two new files, tests/modedit/MODNOTE.C (resident, joining RMAIN13C's code segment) and
  tests/modedit/MODOVL.C (in NAMEPOOL's overlay), each with a string, initialised and zeroed
  data of its own;
- COMPILER_MAIN_ENTRY (RMAIN13C.C, resident) and COMPILE_ONE_FILE (OPTIONS.C, an overlay) grow:
  each calls one of them with a string of its own;
- MSGGET.C, the context source of DIAGFMT.C, and DIAGFMT.C, compiled behind it, grow by a call.

The new functions check their data and their callers' strings on every call and end the compiler
with exit code 7 if anything is wrong, and change nothing otherwise.  So the build is linked with
tools/link.py --mod and compared with Borland's TCC.EXE by tools/modtest.py over the whole
corpus.  Then one compile runs in the tracing emu2, and each of the added calls and the first
instructions of both new functions must be among those executed.

Last, the negative controls: the same edit with one value that does not hold, once in each new
file's check.  Every compile of a few sources must then fail in modtest with exit code 7; if one
passes, the checks check nothing, and the test fails.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import link      # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parent))    # before bc20/bcc's tools, which link.py adds
import modtest   # noqa: E402
import omfedit   # noqa: E402

ROOT = link.ROOT
OUT = ROOT / "build-source" / "MODEDIT"
TRACE_EMU2 = link.EXHUME / "tools" / "emu2-trace" / "emu2"
NEW = {"MODNOTE": "MOD_NOTE", "MODOVL": "MOD_OVL_NOTE"}     # the new files and their functions
CALLS = {"RMAIN13C": "MOD_NOTE", "MSGGET": "MOD_NOTE",      # each changed source and what it calls
         "OPTIONS": "MOD_OVL_NOTE", "DIAGFMT": "MOD_OVL_NOTE"}
# the negative controls: (what is wrong, file, the text, the wrong text)
WRONG = [("MODNOTE.C expects another sum of its string", "MODNOTE.C",
          "#define NOTE_SUM 1685", "#define NOTE_SUM 1686"),
         ("OPTIONS.C passes another string than MODOVL.C holds", "OPTIONS.C",
          '"the overlaid note"', '"the overlaid nose"')]
CONTROL_SOURCES = ["STMTC", "DIAGFMT", "LEXER"]   # names no test in tests/modbuild/ shares


def edit(tree):
    files = {p.name.upper(): p for p in tree.rglob("*") if p.suffix.upper() in (".C", ".ASM")}

    def change(name, function, old, new, callee):
        """In name, declare callee before function (its header's text) and change old to new."""
        declare = f"extern void far pascal {callee}(char near *,unsigned int);\n"
        replace(files[name], [(function, declare + function), (old, new)])

    change("RMAIN13C.C", "void far cdecl COMPILER_MAIN_ENTRY(int argc,ArgVector argv)\n",
           "    register int saved_count;\n\n    SAVED_INT18_VECTOR=",
           '    register int saved_count;\n\n    MOD_NOTE("the resident note",argc);\n    SAVED_INT18_VECTOR=',
           "MOD_NOTE")
    change("OPTIONS.C", "int far pascal COMPILE_ONE_FILE(char far *name)\n{",
           "    FNSPLIT(name,0,0,0,TOKEN_TEXT_BUFFER);\n    /* 1.01: -P is",
           '    MOD_OVL_NOTE("the overlaid note",1);\n    FNSPLIT(name,0,0,0,TOKEN_TEXT_BUFFER);\n'
           "    /* 1.01: -P is", "MOD_OVL_NOTE")
    # these two cannot hold data of their own, so no string: 0
    change("MSGGET.C", "static char far * far pascal BCC_MESSAGE_TEXT(unsigned int index)\n",
           "    table=OVR_ENSURE", "    MOD_NOTE(0,index);\n    table=OVR_ENSURE", "MOD_NOTE")
    change("DIAGFMT.C", "static void near pascal BCC_FORMAT_DIAGNOSTIC(",
           "{\n    RTL_DPRINTF(format);", "{\n    MOD_OVL_NOTE(0,error);\n    RTL_DPRINTF(format);", "MOD_OVL_NOTE")
    for stem in NEW:
        shutil.copy(ROOT / "tests" / "modedit" / f"{stem}.C", tree / "driver" / f"{stem}.C")


def replace(path, pairs):
    text = path.read_bytes().decode("latin1")
    for old, new in pairs:
        if text.count(old) != 1:
            raise SystemExit(f"modedits: {path.name} no longer has the text the test edits: {old!r}")
        text = text.replace(old, new)
    path.write_bytes(text.encode("latin1"))


def build(tree, out):
    subprocess.run([sys.executable, str(ROOT / "tools" / "link.py"), "--mod", "--src", str(tree), "--out", str(out)],
                   check=True)
    return out / "run" / "TCC.EXE"


def call_offsets(records, code, callee):
    """Offsets of the instructions that call callee: where a fixup in the code names it."""
    names, out, last = omfedit.externs(records), [], None
    for kind, body in records:
        if kind == 0xA0:
            segment, j = omfedit.index(body, 0)
            last = (segment, body[j] | body[j + 1] << 8)
        elif kind == 0x9C and last and last[0] == code:
            for _, _, locat, method, span in omfedit._fixups(body):
                if span and method & 3 == 2 and names[omfedit.index(body, span[0])[0] - 1] == callee:
                    out.append(last[1] + (locat & 0x3FF) - 1)       # the 9Ah before the address
    return out


def in_program(data, image, fixed, stem):
    """File offset of a module's code in the program: the one place that has its bytes, those
    that fixups fill in left open.  TLINK makes a far call (9Ah) of its own segment a nop, push
    cs and near call, so the call's first byte may be the nop's, 90h."""
    far = {i for i in range(len(image)) if image[i] == 0x9A and fixed.issuperset(range(i + 1, i + 5))}
    pattern = b"".join(b"." if i in fixed else rb"[\x9a\x90]"
                       if i in far else re.escape(image[i:i + 1]) for i in range(len(image)))
    found = [m.start() for m in re.finditer(b"(?=" + pattern + b")", data, re.S)]
    if len(found) != 1:
        raise SystemExit(f"modedits: {stem}'s code is at {len(found)} places in the program")
    return found[0]


def traced(exe, objects):
    """[(what, ran)]: each added call and each new function's first instructions, in one compile
    of the edited build in the tracing emu2."""
    run = OUT / "trace"
    run.mkdir()
    shutil.copy(exe, run / "TCC.EXE")
    (run / "T.C").write_text("int f(int x) { return x + 1; }\nint g = 1 +;\n")     # one error: a message
    env = dict(os.environ, EMU2_TRACE=str(run / "trace"))
    subprocess.run([str(TRACE_EMU2), "TCC.EXE", "-c", "T.C"], cwd=run, env=env, capture_output=True, timeout=300)
    executed = set()
    for f in run.glob("trace.*"):
        executed |= {int(line.split()[1], 16) for line in f.read_text().splitlines() if line.startswith("E ")}
    data, out = exe.read_bytes(), []
    for stem in [*CALLS, *NEW]:
        records = omfedit.read(objects / f"{stem}.OBJ")
        code = next(i for i, s in enumerate(omfedit.segments(records), 1) if link.CFG.is_code_class(s[1]))
        image, fixed = omfedit.code_image(records, code)
        start = in_program(data, image, fixed, stem)
        if stem in NEW:
            out.append((f"{NEW[stem]} ({stem}.C)", any(start + i in executed for i in range(8))))
            continue
        calls = call_offsets(records, code, CALLS[stem])
        if len(calls) != 1 or image[calls[0]] != 0x9A:
            raise SystemExit(f"modedits: {stem} has {len(calls)} far calls of {CALLS[stem]}, not the one added")
        out.append((f"{stem}.C's call of {CALLS[stem]}", start + calls[0] in executed))
    return out


def control(number, what, name, old, new, jobs):
    """One negative control: whether every compile with the wrong value ended with exit code 7."""
    top = OUT / f"WRONG{number}"
    shutil.copytree(OUT / "src", top / "src")
    path, = [p for p in (top / "src").rglob(name)]
    replace(path, [(old, new)])
    exe = build(top / "src", top / "build")
    r = subprocess.run([sys.executable, str(ROOT / "tools" / "modtest.py"), str(exe), *CONTROL_SOURCES,
                        "--jobs", jobs, "--work", str(top / "test")], capture_output=True, text=True)
    lines = r.stdout.splitlines()
    caught = [line for line in lines if line.startswith("DIFFERS") and "NEW.EXE: exit 7," in line]
    compiles = 2 * len(CONTROL_SOURCES)
    ok = r.returncode != 0 and len(caught) == compiles and lines[-1] == f"0/{compiles} compiles identical"
    print(f"negative control: {what}: {len(caught)} of {compiles} compiles ended with exit code 7, "
          f"{'as they must' if ok else 'NOT ALL: the check is worth nothing'}")
    return ok


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", default=str(os.cpu_count() or 4))
    args = ap.parse_args()
    sys.stdout.reconfigure(line_buffering=True)     # in order with what the tools it runs print
    if not TRACE_EMU2.exists():
        raise SystemExit("the tracing emu2 is missing: run sh exhume/tools/setup-emu2-trace.sh")
    link.init()
    shutil.rmtree(OUT, ignore_errors=True)
    OUT.mkdir(parents=True)
    shutil.copytree(ROOT / "src", OUT / "src")
    edit(OUT / "src")
    exe = build(OUT / "src", OUT / "build")
    test = subprocess.run([sys.executable, str(ROOT / "tools" / "modtest.py"), str(exe), "--jobs", args.jobs,
                           "--work", str(OUT / "test")])
    ran = traced(exe, OUT / "build" / "obj")
    for what, yes in ran:
        print(f"traced: {what} ran: {'yes' if yes else 'NO'}")
    controls = [control(n, *wrong, args.jobs) for n, wrong in enumerate(WRONG, 1)]
    if test.returncode or not all(yes for _, yes in ran) or not all(controls):
        raise SystemExit("modedits: FAILED")
    print("modedits: passed")


if __name__ == "__main__":
    main()
