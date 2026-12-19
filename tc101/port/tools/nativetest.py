"""Compare the native build (build/tcc) with TCC.EXE over the corpus (docs/NATIVE.md; stage
10f): every step of every corpus test (tools/record.py's corpus_steps: -c, -S, a link or TCC
alone, several modes of a step in order in one directory) runs in TCC.EXE under emu2 and in
build/tcc, each in its own staged directory, and after each mode the output files (T.OBJ,
T.ASM), the exit status and the console text must be the same.  TASM and TLINK, which TCC
runs for inline assembly and for a link, go through emu2 in both (TCC_DOS_RUNNER).  The port
runs with TCC_EMU2_FIND set, so that like emu2 it neither cuts a name longer than 8.3 when
it opens a file nor finds such a name with find first (DOS cuts it in both).  The console's
"Available memory" figure comes from the heap and is left out of the comparison.

    python3 tools/nativetest.py [--runs N] [--only NAME] [--jobs J] [--keep] [--corpus-dir PROG] [--lib]

With --lib (stage 10g) the port side runs through the library (include/tcc101.h,
build/tcc101run): the source is given from memory, the run directory is the job's root for
the headers and TURBOC.CFG, the clock is pinned to the source's time, each compile runs twice
in one process, which must give the same output both times, and the compiler's explanation
of its choices is on (EXPLAIN.TXT), which must change nothing.  Link steps are left out there
(TLINK, a separate program, cannot see files that are only in memory); TASM, for inline
assembly, runs on the job's files in a scratch directory (docs/LIBRARY.md).

Carried from bc20/port's tools/nativetest.py (stage 10e): the run directories are staged as
tools/record.py stages them for TCC.EXE (the source with modtest's time stamp, TURBOC.CFG,
TASM.EXE and TLINK.EXE beside TCC).
--corpus-dir (or $TC101_PROGRAM_CORPUS) adds an outside program's sources as ../tcc's
modtest.py adds them (its FILES.TSV, each source -c and -S, the copy in this run's work
directory); it stands for bc20/port's gametest.py, which is not carried (stage 10f).
"""
import argparse
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import record   # noqa: E402

modtest = record.modtest
PORT = Path(__file__).resolve().parents[1]
WORK = PORT / "build" / f"nativetest-{os.getpid()}"


def console(text):
    return "\n".join(line for line in text.replace("\r\n", "\n").split("\n")
                     if "Available memory" not in line).strip()


def run_one(job, emu2, keep, lib=False):
    index, (name, path, opts, modes) = job
    if lib and "link" in modes:
        return name, " ".join(modes), None
    base = WORK / "runs" / f"{index:04d}"
    results = {}
    for side in ("orig", "port"):
        d = base / side
        d.mkdir(parents=True)
        modtest.stage(d, path, WORK)
        (d / "TLINK.EXE").symlink_to(WORK / "TLINK.EXE")    # what TCC runs for `link`
        (d / "TASM.EXE").symlink_to(WORK / "TASM.EXE")      # and for inline assembly
        src = d / modtest.source_name(path)
        src.write_bytes(modtest.source_bytes(path))
        os.utime(src, (modtest.STAMP, modtest.STAMP))
        record.stage_config(d, path)
        if side == "orig":
            (d / "TCC.EXE").symlink_to(WORK / "TCC.EXE")
        # emu2's find first (native.c); DOS programs the port runs go through emu2
        env = dict(os.environ, TCC_EMU2_FIND="1", TCC_HEAP_CUT=os.environ.get("TCC_HEAP_CUT", "0"),
                   TCC_DOS_RUNNER=emu2)
        steps = []
        for mode in modes:      # in order, in one directory
            args = modtest.command(mode, opts, src.name)
            if side == "orig":
                cmd = ["stdbuf", "-o0", emu2, "TCC.EXE", *args]
            elif lib:
                cmd = [str(PORT / "build" / "tcc101run"), "--file", f"{src.name}={src.name}", "--root", ".",
                       "--time", str(int(src.stat().st_mtime)), "--repeat", "2",
                       "--explain", "EXPLAIN.TXT", "--", *args]
            else:
                cmd = ["stdbuf", "-o0", str(PORT / "build" / "tcc"), *args]
            try:
                # one stream, so that a child program's text keeps its place
                done = subprocess.run(cmd, cwd=d, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                      timeout=300, env=env)
                out, rc = done.stdout.decode("latin1"), done.returncode
            except subprocess.TimeoutExpired:
                out, rc = "TIMEOUT", -1
            files = {p.name.upper(): p.read_bytes() for p in d.iterdir()
                     if p.is_file() and p.suffix.upper() in (".OBJ", ".ASM")}
            steps.append((console(out), rc, files))
        results[side] = steps
    problems = []
    for step, (o, p) in enumerate(zip(results["orig"], results["port"])):
        at_step = f"step {step + 1} ({modes[step]}): " if len(modes) > 1 else ""
        # emu2 buffers TCC's console text while the program a link runs (TLINK) writes its
        # own, in the same process, so there the order of the two differs from DOS's (and
        # the port's): a link's lines are compared in any order
        same = sorted(o[0].split("\n")) == sorted(p[0].split("\n")) if modes[step] == "link" else o[0] == p[0]
        if not same:
            problems.append(f"{at_step}console differs:\n--- TCC.EXE\n{o[0]}\n--- port\n{p[0]}")
        if o[1] != p[1]:
            problems.append(f"{at_step}exit status {o[1]} (TCC.EXE) and {p[1]} (port)")
        for f in sorted(set(o[2]) | set(p[2])):
            if f not in o[2] or f not in p[2]:
                problems.append(f"{at_step}{f} written only by {'the port' if f in p[2] else 'TCC.EXE'}")
            elif o[2][f] != p[2][f]:
                a, b = o[2][f], p[2][f]
                at = next((i for i in range(min(len(a), len(b))) if a[i] != b[i]), min(len(a), len(b)))
                problems.append(f"{at_step}{f} differs at byte {at:#x} (sizes {len(a)} and {len(b)})")
    if not keep and not problems:
        shutil.rmtree(base)
    return name, " ".join(modes), problems


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--runs", type=int, default=0)
    ap.add_argument("--only")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--keep", action="store_true", help="keep the directories of every run")
    ap.add_argument("--emu2", default=os.environ.get("EMU2_BIN", str(modtest.EMU2)))
    ap.add_argument("--corpus-dir", default=os.environ.get("TC101_PROGRAM_CORPUS"),
                    help="an outside program's sources, as modtest's --corpus-dir")
    ap.add_argument("--lib", action="store_true", help="the port through the library (build/tcc101run)")
    args = ap.parse_args()
    shutil.rmtree(WORK, ignore_errors=True)
    WORK.mkdir(parents=True)
    # modtest's corpus() reads the program's copy from its WORK: point it at this run's
    modtest.WORK = WORK
    modtest.program(args.corpus_dir, WORK)
    jobs = record.corpus_steps()
    if args.only:
        jobs = [j for j in jobs if j[0] == args.only]
    if args.runs and args.runs < len(jobs):
        jobs = [jobs[i * len(jobs) // args.runs] for i in range(args.runs)]
    modtest.headers(WORK)
    shutil.copy(modtest.ORIGINAL, WORK / "TCC.EXE")
    shutil.copy(modtest.ORIGINAL.parent / "TLINK.EXE", WORK / "TLINK.EXE")
    shutil.copy(modtest.TASM, WORK / "TASM.EXE")
    same = skipped = 0
    failed = []
    with ThreadPoolExecutor(args.jobs) as pool:
        for name, mode, problems in pool.map(lambda j: run_one(j, args.emu2, args.keep, args.lib), enumerate(jobs)):
            if problems is None:
                skipped += 1
            elif problems:
                failed.append(name)
                print(f"{name} {mode}: " + "\n  ".join(problems))
            else:
                same += 1
    print(f"nativetest: {same} of {len(jobs) - skipped} steps identical to TCC.EXE"
          + (" (through the library)" if args.lib else "")
          + (f" ({skipped} link steps left out)" if skipped else "")
          + (f"; differing: {' '.join(failed)}" if failed else ""))
    if not failed and not args.keep:
        shutil.rmtree(WORK, ignore_errors=True)
    elif not args.keep:
        # the outside program's copy goes whatever the result: it is not ours to keep
        shutil.rmtree(WORK / "PROGRAM", ignore_errors=True)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
