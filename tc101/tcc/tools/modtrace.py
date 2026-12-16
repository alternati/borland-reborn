"""Run Borland's TCC.EXE over the test corpus in a tracing emu2, and report what it shows.

    ../../.venv/bin/python tools/modtrace.py [--jobs N] [--report]

Carried from bc20/bcc's tools/modtrace.py.  The tracing emu2 (Exhume's tools/emu2-trace, built
by tools/setup-emu2-trace.sh) marks every byte of memory with the program-file offset it was
loaded from and follows those marks through registers and copies.  tools/emu2-code.patch, put
on a copy of it in build-source/EMU2-CODE, adds the numbers inside instructions (immediates and
16-bit displacements), which the original drops: a DGROUP address written in the code as a
number shows as a used word of the code that has no fixup.  This runs the corpus of
tools/modtest.py (each source with its own switches and steps), merges the traces and writes:

- map/traced-pointers.tsv: the data-segment words used as DGROUP addresses or as code addresses
  at run time, with use counts: evidence that tools/findptrs.py reads when it writes
  map/data-pointers.tsv;
- build-source/MODTRACE/code-words.tsv: the words of the code used as DGROUP addresses that no
  fixup covers, the candidates for map/code-numbers.tsv (read in docs/LAYOUT.md);
- build-source/MODTRACE/coverage.tsv: for every module and function, the share of its code bytes
  that ran, and docs/COVERAGE.md, the summary.

A word counts as a DGROUP address when a register loaded from it still holds about the stored
value (plus under 100h, so a pointer moved through its item) and forms the address of a memory
access through DGROUP with a displacement under 100h.  --report reads the last run's traces
again.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import link      # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parent))    # before bc20/bcc's tools, which link.py adds
import modtest   # noqa: E402
import omfedit   # noqa: E402
from link import BSS_START, STACK   # noqa: E402

ROOT = link.ROOT
WORK = ROOT / "build-source" / "MODTRACE"
TRACER = ROOT / "build-source" / "EMU2-CODE"
PATCH = Path(__file__).resolve().parent / "emu2-code.patch"
# modules linked as code that hold data: the message texts, read as an image by MSGGET
NOT_CODE = {"MESSAGES"}


def tracer():
    """The tracing emu2 with emu2-code.patch, built in build-source/EMU2-CODE."""
    source, mark = link.EXHUME / "tools" / "emu2-trace", TRACER / ".patch"
    if not (source / "emu2").exists():
        raise SystemExit("the tracing emu2 is missing: run sh exhume/tools/setup-emu2-trace.sh")
    if not (TRACER / "emu2").exists() or mark.read_text() != PATCH.read_text():
        shutil.rmtree(TRACER, ignore_errors=True)
        shutil.copytree(source, TRACER, ignore=shutil.ignore_patterns(".git", "obj", "emu2"))
        subprocess.run(["patch", "-s", "-p1", "-i", str(PATCH)], cwd=TRACER, check=True)
        subprocess.run(["make", "-s"], cwd=TRACER, check=True, capture_output=True)
        mark.write_text(PATCH.read_text())
    return TRACER / "emu2"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--report", action="store_true", help="report the last run's traces again")
    args = ap.parse_args()
    modules, _ = link.init()
    if not args.report:
        trace(tracer(), args.jobs)
    report(modules)


def trace(emu2, workers):
    if WORK.exists():
        shutil.rmtree(WORK)
    WORK.mkdir(parents=True)
    modtest.headers(WORK)
    modtest.WORK = WORK     # so no outside program that a modtest run copied is in the corpus
    for exe, path in (("TCC.EXE", modtest.ORIGINAL), ("TLINK.EXE", modtest.TC101 / "BIN" / "TLINK.EXE"),
                      ("TASM.EXE", modtest.TASM)):
        shutil.copy(path, WORK / exe)
    jobs = [(name, path, opts, modes) for name, path, opts, steps in modtest.corpus() for modes in steps]
    (WORK / "JOBS").write_text(f"{len(jobs)} {len({j[1] for j in jobs})}\n")

    def run_in_dir(job):        # each run needs its own directory for T.C and its outputs
        index, (name, path, opts, modes) = job
        d = WORK / "runs" / f"{index:04d}"
        d.mkdir(parents=True)
        modtest.stage(d, path, WORK)
        modtest.config(d)
        for exe in ("TCC.EXE", "TLINK.EXE", "TASM.EXE"):
            (d / exe).symlink_to(WORK / exe)
        src = d / modtest.source_name(path)
        src.write_bytes(modtest.source_bytes(path))
        os.utime(src, (modtest.STAMP, modtest.STAMP))
        for step, mode in enumerate(modes):
            env = dict(os.environ, EMU2_TRACE=str(d / f"trace{step}"), EMU2_TRACE_DGROUP=f"{link.ORIG.dgroup // 16:X}")
            try:
                subprocess.run([str(emu2), "TCC.EXE", *modtest.command(mode, opts, src.name)],
                               cwd=d, env=env, capture_output=True, timeout=300)
            except subprocess.TimeoutExpired:
                return f"{name} {mode} timeout"
        return None
    with ThreadPoolExecutor(workers) as pool:
        for problem in pool.map(run_in_dir, enumerate(jobs)):
            if problem:
                print(problem)


def report(modules):
    data, orig = link.ORIG.data, link.ORIG
    base = orig.hdr + orig.dgroup
    P, C, E = defaultdict(int), defaultdict(int), set()
    for f in (WORK / "runs").glob("*/trace*.*"):
        for line in f.read_text().splitlines():
            kind, off, *n = line.split()
            off = int(off, 16)
            if kind == "P":
                P[off] += int(n[0])
            elif kind == "C":
                C[off] += int(n[0])
            else:
                E.add(off)
    lines = ["# DS offset\tvalue\tkind\tuses  (tools/modtrace.py: words of TCC.EXE's data used as"
             " addresses by the test corpus)"]
    for off in sorted(set(P) | set(C)):
        if base <= off < base + BSS_START:
            value = struct.unpack_from("<H", data, off)[0]
            lines += [f"{off - base:04X}\t{value:04X}\t{kind}\t{uses[off]}"
                      for kind, uses in (("data", P), ("code", C)) if off in uses]
    (ROOT / "map" / "traced-pointers.tsv").write_text("\n".join(lines) + "\n")
    words = code_words(modules, data, P)
    (WORK / "code-words.tsv").write_text("".join(
        f"{m.stem}\t{o:04X}\t{v:04X}\t{n}\n" for m, o, v, n in words))
    rows, totals = ["# module\tfunction\tbytes\tran\tshare"], []
    for m in modules:
        if m.stem in NOT_CODE:
            continue
        starts = sorted({o for _, o in m.functions} | {0})
        ends = dict(zip(starts, starts[1:] + [m.size]))
        names = {o: n for n, o in m.functions}
        total = 0
        for o in starts:
            size = ends[o] - o
            ran = ran_bytes(E, m.base + o, size)
            total += ran
            rows.append(f"{m.stem}\t{names.get(o, '(start)')}\t{size}\t{ran}\t{(100 * ran // size) if size else 0}%")
        totals.append((m, m.size, total))
    (WORK / "coverage.tsv").write_text("\n".join(rows) + "\n")
    write_summary(totals)
    print(f"{len(lines) - 1} data-segment words in map/traced-pointers.tsv; {len(words)} words of the code in "
          "build-source/MODTRACE/code-words.tsv; docs/COVERAGE.md")


def code_words(modules, data, used):
    """[(module, offset, value, uses)] of the code's words used as DGROUP addresses with no fixup."""
    out = []
    for m in modules:
        records = omfedit.read(link.CFG.obj(m.stem))
        index = next(i for i, s in enumerate(omfedit.segments(records), 1) if link.CFG.is_code_class(s[1]))
        _, fixed = omfedit.code_image(records, index)
        for o in range(m.size - 1):
            if m.base + o in used and o not in fixed and m.stem not in NOT_CODE:
                v = struct.unpack_from("<H", data, m.base + o)[0]
                if 0x22 <= v < STACK:
                    out.append((m, o, v, used[m.base + o]))
    return out


def ran_bytes(executed, start, size):
    """Bytes of [start, start+size) inside instructions that ran: from each executed start to the
    next executed start or the end, at most 6 (the longest 8086 instruction)."""
    marks = [o for o in range(start, start + size) if o in executed]
    return min(sum(min(b - a, 6) for a, b in zip(marks, marks[1:] + [start + size])), size)


def write_summary(totals):
    compiles, files = (WORK / "JOBS").read_text().split()

    def share(group):
        s, r = sum(x[1] for x in group), sum(x[2] for x in group)
        return s, r, (100 * r // s) if s else 0
    lines = ["# Code coverage of the test corpus", "",
             "Which of TCC.EXE's code the modding build's test corpus runs (`tools/modtrace.py`):",
             f"Borland's TCC.EXE runs the {compiles} compiles of `tools/modtest.py` ({files} files, each with its",
             "own switches) in a tracing emu2, which records every instruction that runs. The modding",
             "build is checked by these compiles, so code they never run is not checked by them.",
             "", "| Part | Code bytes | Ran | Share |", "|---|---|---|---|"]
    for label, group in (("resident", [t for t in totals if not t[0].overlay]),
                         ("overlays", [t for t in totals if t[0].overlay]), ("all", totals)):
        lines.append("| {} | {} | {} | {}% |".format(label, *share(group)))
    lines += ["", "Modules by share of code that ran (lowest first):", "",
              "| Module | Code bytes | Share |", "|---|---|---|"]
    for m, s, r in sorted(totals, key=lambda x: (x[2] / x[1] if x[1] else 0, -x[1])):
        lines.append(f"| {m.stem} | {s} | {(100 * r // s) if s else 0}% |")
    lines += ["", "MESSAGES, the message texts linked as an overlay and read as an image, is left out.",
              "", "Per function: `build-source/MODTRACE/coverage.tsv` after a run."]
    (ROOT / "docs" / "COVERAGE.md").write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
