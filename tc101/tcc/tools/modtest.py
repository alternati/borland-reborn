"""Check a build of TCC.EXE against Borland's: both compile the same files with the same
switches, and every output must be identical.  Carried from bc20/bcc/tools/modtest.py.

    python3 tools/modtest.py [EXE] [NAME ...] [--jobs N] [--work DIR] [--corpus-dir PROG]
                                default build-source/LINK/run/TCC.EXE (the exact link; give
                                the modding build's EXE to test that); NAMEs limit the run to
                                those sources; N compiles at once (default: CPUs); DIR for
                                the runs (default build-source/MODTEST); PROG an outside
                                program's sources (or $TC101_PROGRAM_CORPUS; see program)

The corpus is the project's own C sources (every source Turbo C++ 1.01 builds, each with the
switches its /* opts: */ line gives, as object code and with -S as assembly), Borland's own
example programs and class library where scripts/setup-toolchains.py installed them
(tests/modbuild/BORLAND.TSV lists them with their switches), files of GCC's and cfront's
test suites where tools/fetch-testsuites.py fetched them (tests/modbuild/EXTERNAL.TSV, which
also names the two it leaves out; every full run prints them), the
sources of an outside program built by Turbo C++ 1.01 when one is given (its own FILES.TSV
lists them with their switches; nothing of it is in this repository), and the tests in
tests/modbuild/ (bc20/bcc's, and some written for 1.01; README, "It runs"), each aimed at
code the rest does not reach.  The include path is in the run directory's TURBOC.CFG
(config).  A test there gives its switches in its first lines,
`/* modtest: SWITCHES */` (or `// modtest:` in C++; default -ml -O -G), and may give its
steps, `/* modes: STEP ... */`: each step is -c, -S or `link` (no switch: TCC compiles and
runs Borland's TLINK, which stops for want of the C libraries) or `alone` (TCC with no
arguments, which prints its usage text); the default is -c and -S, each run on its own.
Several steps given together run one after the other in the same directory.
A source with inline assembly (or -B) makes TCC write assembly and run TASM itself: the run
directory holds Borland C++ 2.0's TASM 2.51, the one the build uses (exhume.toml), so such a
compile goes the whole way to the object, and its -T switches are kept.
The runs go through emu2 (Exhume's tools/emu2, built by tools/setup-emu2.sh), one compile
per process, each in its own scratch directory under build-source/MODTEST/runs (kept when
the compilers differ: the line names it).  Everything a run leaves (the object or assembly
file) is compared byte for byte, with its exit status and its console text.  A compile that
crashes or hangs in one compiler and not the other counts as a difference.
"""
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXHUME = next(p for p in (ROOT / "exhume", ROOT.parent / "exhume", ROOT.parent.parent / "exhume") if (p / "tools").is_dir())
EMU2 = EXHUME / "tools" / "emu2" / "emu2"
WORK = ROOT / "build-source" / "MODTEST"
TC101 = ROOT / "toolchain" / "TC101"
ORIGINAL = TC101 / "BIN" / "TCC.EXE"
TASM = ROOT / "toolchain" / "BC20" / "BIN" / "TASM.EXE"
STAMP = 667742400  # 1991-02-28 12:00 UTC, the date of Borland's TCC.EXE


CPP_FILES = set()     # .C files of GCC and cfront: C++ by their convention


def source_name(path):
    """The name a test's source gets in its run directory: T.C or T.CPP."""
    return "T.CPP" if path in CPP_FILES else "T" + path.suffix.upper()


def corpus():
    """(name, file, switches, steps) for every test compile.  steps is a list of runs, each
    a list of modes run one after the other in one directory."""
    out = []
    for path in sorted((ROOT / "src").rglob("*.C")):
        head = path.read_bytes()[:4000].decode("latin1")
        if re.search(r"compiler:\s*(TC201|BC20)", head):
            continue  # built by Turbo C 2.01 (or Borland C++ 2.0), not TCC 1.01
        opts = re.search(r"opts:\s*([^*\n]*)", head).group(1).split()
        out.append((path.stem, path, opts, [["-c"], ["-S"]]))
    # Borland's examples and class library, where setup-toolchains.py installed them
    for line in (ROOT / "tests" / "modbuild" / "BORLAND.TSV").read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        rel, switches, *steps = line.split("\t")
        path = TC101 / rel
        if path.exists():
            out.append((f"TC101:{rel}", path, switches.split(),
                        [steps[0].split()] if steps and steps[0].strip() else [["-c"], ["-S"]]))
    # files of outside test suites, where tools/fetch-testsuites.py fetched them
    for line in (ROOT / "tests" / "modbuild" / "EXTERNAL.TSV").read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        suite, rel, switches = line.split("\t")[:3]
        path = ROOT / "testsuites" / suite / rel
        if path.exists():
            if path.suffix == ".C":
                CPP_FILES.add(path)
            out.append((f"{suite}:{rel}", path, switches.split(), [["-c"], ["-S"]]))
    # an outside program built by Turbo C++ 1.01, where one is given (program)
    copy = WORK / "PROGRAM"
    if (copy / "FILES.TSV").exists():
        for line in (copy / "FILES.TSV").read_text(encoding="latin1").splitlines():
            if not line.strip() or line.startswith("#"):
                continue
            rel, switches = line.split("\t")[:2]
            rel = rel.replace("\\", "/")
            out.append((f"program:{rel}", copy / rel, switches.split(), [["-c"], ["-S"]]))
    for path in sorted((ROOT / "tests" / "modbuild").glob("*.C*")):
        head = path.read_bytes()[:1000].decode("latin1")
        found = re.search(r"modtest:\s*([^*\n]*)", head)
        opts = found.group(1).split() if found else ["-ml", "-O", "-G"]
        modes = re.search(r"modes:\s*([^*\n]*)", head)
        steps = [modes.group(1).split()] if modes else [["-c"], ["-S"]]
        out.append((path.stem, path, opts, steps))
    return out


def left_out():
    """[(name, reason)]: the files EXTERNAL.TSV leaves out, since Borland's TCC.EXE itself does
    not give one result for them (docs/FINDINGS.md)."""
    lines = (ROOT / "tests" / "modbuild" / "EXTERNAL.TSV").read_text().splitlines()
    rows = [line.split("\t") for line in lines if line.startswith("#left-out\t")]
    return [(f"{suite}:{rel}", reason) for _, suite, rel, reason in rows]


def source_bytes(path):
    """What is compiled for a file.  A source of this project that names a context source
    (`/* context: FILE.C */`, DIAGFMT.C) is built with that file's text in front of its own
    (Exhume's tools/compile_context.py, compose_source), so it is compiled that way here."""
    data = path.read_bytes()
    found = re.search(rb"/\*\s*context:\s*(\S+?)\s*\*/", data)
    if found and ROOT / "src" in path.parents:
        name = found.group(1).decode().upper()
        helper, = [p for p in (ROOT / "src").rglob("*") if p.name.upper() == name
                   and ROOT / "src" / "include" not in p.parents]
        data = helper.read_bytes() + b"\n" + data
    return data


def run(exe, args, cwd, timeout=120):
    """One DOS program under emu2.  emu2 buffers the console text it writes to a pipe and
    runs a child program (TCC's TASM) in a forked process without flushing first, so TCC's
    warnings came before or after TASM's lines by chance (a timer tick flushes); unbuffered
    (stdbuf -o0, which the child inherits) they come in the order DOS writes them."""
    try:
        r = subprocess.run(["stdbuf", "-o0", str(EMU2), exe, *args], cwd=cwd, capture_output=True,
                           timeout=timeout)
        return r.returncode, r.stdout
    except subprocess.TimeoutExpired:
        return "timeout", b""


def command(mode, opts, src):
    """TCC's arguments for one step: -c or -S, `link` (none: compile and link), or `alone`
    (TCC with no arguments at all, which prints its usage text).  The include path is in
    TURBOC.CFG (config).  DOS passes at most 126 characters of command line; a longer one
    would not be the same test, so it stops."""
    if mode == "alone":
        return []
    args = [*([] if mode == "link" else [mode]), *opts, src]
    if len(" " + " ".join(args)) > 126:
        raise SystemExit(f"command line longer than DOS allows: {' '.join(args)}")
    return args


def config(d):
    """TURBOC.CFG, which TCC reads from its own directory before its command line, as
    Turbo C++'s INSTALL leaves it: the include path.  C:\\SRC is the source's own folder,
    C:\\PROJ the project's headers and C:\\CLASSINC Borland's class library headers (stage).
    Borland's own projects keep their switches in a .CFG file too: on the command line, the
    longest (the class library examples' warnings) and this path do not fit in DOS's 126
    characters together."""
    (d / "TURBOC.CFG").write_bytes(b"-IC:\\SRC;C:\\INCLUDE;C:\\PROJ;C:\\CLASSINC\r\n")


def headers(work):
    """Copy the compiler's headers to work/INCLUDE and the project's to work/PROJ.  DOS cuts a
    name to 8.3 when it opens a file and emu2 does not, so <strstream.h> (STRSTREA.H on the
    disks) gets a copy under its long name."""
    shutil.copytree(TC101 / "INCLUDE", work / "INCLUDE")
    shutil.copytree(ROOT / "src" / "include", work / "PROJ")
    if (work / "INCLUDE" / "STRSTREA.H").exists():
        shutil.copy(work / "INCLUDE" / "STRSTREA.H", work / "INCLUDE" / "STRSTREAM.H")


def program(source, work):
    """Copy an outside program's sources to work/PROGRAM, if one is given: a folder that
    holds FILES.TSV (one line per source: its path, a tab, its switches) and the sources and
    headers it names (none of it is in this repository).  Its owner builds each file with
    every header (any .H under the folder) copied next to it, so each source's folder in
    the copy gets them all; the files are compiled from the copy, never in place."""
    if not source:
        return
    source = Path(source).resolve()
    if not (source / "FILES.TSV").exists():
        raise SystemExit(f"{source} has no FILES.TSV")
    copy = work / "PROGRAM"
    shutil.copytree(source, copy, symlinks=False)
    headers = [p for p in copy.rglob("*") if p.is_file() and p.suffix.upper() == ".H"]
    for line in (copy / "FILES.TSV").read_text(encoding="latin1").splitlines():
        if line.strip() and not line.startswith("#"):
            folder = (copy / line.split("\t")[0].replace("\\", "/")).parent
            for h in headers:
                if not (folder / h.name).exists():
                    shutil.copy(h, folder / h.name)


def stage(d, path, work):
    """Link a run directory to what its compiles read: the headers, the source's folder (for
    its own headers) and the class library's headers."""
    links = {"INCLUDE": work / "INCLUDE", "PROJ": work / "PROJ", "SRC": path.parent,
             "CLASSINC": TC101 / "CLASSLIB" / "INCLUDE"}
    for name, target in links.items():
        if target.is_dir() and not (d / name).exists():
            (d / name).symlink_to(target.resolve(), target_is_directory=True)


def compare(job):
    """Compile one file with both compilers in its own directory; None if all is identical,
    else a line saying how they differ."""
    index, name, path, opts, modes = job
    d = WORK / "runs" / f"{index:04d}"
    d.mkdir(parents=True)
    keep = {"INCLUDE", "PROJ", "SRC", "CLASSINC", "ORIG.EXE", "NEW.EXE", "TLINK.EXE", "TASM.EXE",
            "TURBOC.CFG"}
    stage(d, path, WORK)
    config(d)
    # TCC runs TASM for inline assembly and TLINK for a test that links: it finds them here
    # (TLINK stops for want of the libraries), so both compilers run the same programs
    (d / "TLINK.EXE").symlink_to(WORK / "TLINK.EXE")
    (d / "TASM.EXE").symlink_to(WORK / "TASM.EXE")
    src = source_name(path)
    results = {}
    for exe in ("ORIG.EXE", "NEW.EXE"):
        for stale in d.iterdir():   # all the other compiler left (DOS writes lower case names)
            if stale.name.upper() not in keep:
                stale.unlink()
        if not (d / exe).exists():
            (d / exe).symlink_to(WORK / exe)
        (d / src).write_bytes(source_bytes(path))
        # the object and the -S listing record the source's date and time: pin it
        os.utime(d / src, (STAMP, STAMP))
        steps = []
        for mode in modes:
            code, text = run(exe, command(mode, opts, src), d)
            # the console text names the compiler's free memory, which moves with the
            # length of the command line and environment; the compilers' are the same
            text = re.sub(rb"Available memory \d+", b"", text)
            text = text.replace(exe.encode(), b"TCC.EXE")
            files = {f.name.upper(): f.read_bytes() for f in sorted(d.iterdir())
                     if f.name.upper() not in keep and f.name.upper() != src and f.is_file()}
            steps.append((code, text, files))
        results[exe] = steps
    if results["ORIG.EXE"] == results["NEW.EXE"]:
        shutil.rmtree(d)
        return None
    why = []
    for exe, steps in results.items():
        code, text, files = steps[-1]
        why.append(f"{exe}: exit {code}, {len(text)} chars of console, "
                   + (", ".join(f"{n} {len(b)} bytes" for n, b in files.items()) or "no output"))
    return f"DIFFERS {name} {' '.join(modes)} {opts} | {'; '.join(why)}  ({d})"


def main():
    args = sys.argv[1:]
    jobs_n = os.cpu_count() or 4
    if "--jobs" in args:
        i = args.index("--jobs")
        jobs_n = int(args[i + 1])
        del args[i:i + 2]
    global WORK
    if "--work" in args:    # to run several builds' tests at once
        i = args.index("--work")
        WORK = Path(args[i + 1]).resolve()
        del args[i:i + 2]
    corpus_dir = os.environ.get("TC101_PROGRAM_CORPUS")
    if "--corpus-dir" in args:
        i = args.index("--corpus-dir")
        corpus_dir = args[i + 1]
        del args[i:i + 2]
    only = set(a for a in args if not a.upper().endswith(".EXE"))
    exes = [a for a in args if a.upper().endswith(".EXE")]
    new = Path(exes[0]) if exes else ROOT / "build-source" / "LINK" / "run" / "TCC.EXE"
    if not EMU2.exists():
        raise SystemExit("emu2 is missing: run sh exhume/tools/setup-emu2.sh")
    if not new.exists():
        raise SystemExit(f"{new} is missing: link it first (tools/link.py)")
    if WORK.exists():
        shutil.rmtree(WORK)
    WORK.mkdir(parents=True)
    headers(WORK)
    program(corpus_dir, WORK)
    shutil.copy(ORIGINAL, WORK / "ORIG.EXE")
    shutil.copy(ORIGINAL.parent / "TLINK.EXE", WORK / "TLINK.EXE")
    shutil.copy(TASM, WORK / "TASM.EXE")
    shutil.copy(new, WORK / "NEW.EXE")
    jobs = []
    for name, path, opts, steps in corpus():
        if only and name not in only:
            continue
        for modes in steps:
            for mode in modes:
                command(mode, opts, source_name(path))   # stop now on a command line too long
            jobs.append((len(jobs), name, path, opts, modes))
    differ = 0
    with ThreadPoolExecutor(jobs_n) as pool:
        for line in pool.map(compare, jobs):
            if line:
                differ += 1
                print(line, flush=True)
    if not only:
        for name, reason in left_out():
            print(f"left out, not compiled: {name} ({reason}; docs/FINDINGS.md)")
    print(f"{len(jobs) - differ}/{len(jobs)} compiles identical")
    if differ:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
