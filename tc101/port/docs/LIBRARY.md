# The library

`make lib` builds `build/libtcc101.a` and `build/tcc101run`; `make shlib` builds
`build/libtcc101.so` (`.dylib` on macOS, `.dll` with MinGW) for other languages. The
interface is [`include/tcc101.h`](../include/tcc101.h).

It is carried from bc20/port's library ([its LIBRARY.md](../../../bc20/port/docs/LIBRARY.md),
its roadmap step 6) in stage 10g: the same C interface with `tcc101_` for `bcc20_`, the same
server protocol, the same explain output, read from 1.01's code generator. "From bc20/port"
below lists what changed.

## Compiling from memory

`tcc101_compile` runs one TCC command line in-process: the files the job gives (the source,
headers) come from memory, every file TCC writes (object file, listing) comes back in the
result, and so does the console text. Each call starts TCC afresh, its whole memory image
reloaded, so compiles never share state. Files the job does not hold are read from its root
directory (standing for `C:\` and the current directory: the toolchain's headers, and
`TURBOC.CFG`, which TCC reads from the current directory); the host is never written. One
compile at a time per process. A job holds at most `TCC101_MAX_FILES` (4000) files;
`tcc101_compile` returns -1 without running for more.

A compile that runs TASM (inline assembly, which restarts the compile through TASM, or `-B`)
works in-process too when the environment's `TCC_DOS_RUNNER` names emu2: TCC compiles to
assembly in the port, the job's files go to a scratch directory, TASM runs there in emu2
with its console text added to the result, and the object comes back from memory like any
output.

```c
#include "tcc101.h"

tcc101_file source = {"T.C", text, length};
const char *args[] = {"-c", "-mm", "-O", "-IC:\\INCLUDE", "T.C"};
tcc101_job job = {0};
job.argc = 5;
job.argv = args;
job.files = &source;
job.n_files = 1;
job.root = "/path/to/TC101";      /* for <stdio.h> and the like */
job.time = 700000000;             /* pin the clock: object files carry file times */
job.stack_limit = 1;              /* stop where TCC.EXE's stack would */

tcc101_result result;
tcc101_compile(&job, &result);    /* result.outputs[0] is T.OBJ */
tcc101_free(&result);
```

A small function compiles in well under a millisecond: 1000 compiles of a one-line function
in one `tcc101run --repeat 1000` take 0.62 s (2026-12-19, WSL). `build/tcc101run` drives
the library from the command line (`--file NAME=PATH`, `--root
DIR`, `--time T`, `--repeat N`, `--explain PATH`, `--no-stack-limit`); `tools/nativetest.py
--lib` runs the whole corpus through it, each compile twice in one process.

Exhume's `tools/build.py` uses the library for projects on a Turbo C++ 1.01 profile with
`[toolchain] native = "tcc101"` (or `EXHUME_NATIVE=tcc101`; Exhume's docs/config.md), `../tcc`
among them (below).

## Server mode, for many compiles at once

`build/tcc101run --serve` keeps a compiler running and takes jobs on stdin, answering each on
stdout, so a client starts one server per core it wants busy and sends jobs without starting
a process. The protocol is bc20/port's, at the top of
[`tools/tcc101run.c`](../tools/tcc101run.c): plain length-prefixed records (`ROOT`, `KEEP`,
`FORGET`, `TIME`, `STACK`, `EXPLAIN`, `ARG`, `FILE`, `RUN`, `PAUSE`, `QUIT`). Files every job
needs, a project's headers say, are sent once (`KEEP`) and held by the server. A server that
crashes or hangs is killed and started again by the client, and only that job is lost.

Exhume's `tools/tcc101.py` has the client, `tcc101.Pool` (bcc20.Pool on `tcc101run`):

```python
with tcc101.Pool(workers=4, root="/path/to/TC101", nice=10, timeout=60) as pool:
    pool.keep({"PROJ.H": header})                   # held by every server
    results = pool.map([(["-c", "-mm", "A.C"], {"A.C": a}), (["-c", "-mm", "B.C"], {"B.C": b})])
```

Its default is one server fewer than the cores (`TCC101_WORKERS` to change it).

### Snapshots

As in bc20/port: the source includes the variable part (`#include "VARIANT.C"`); with
`PAUSE VARIANT.C` the server stops TCC where it first opens that file and keeps the paused
compiler, and each variant (`FILE VARIANT.C ...`, `RESUME`) is finished on a copy of it made
with `fork()`. In the library this is `tcc101_pause_at`, `tcc101_add_file` and
`tcc101_abandon`. POSIX hosts only. `tools/golden.py check` splits each case at its middle
line and compares with an ordinary compile of the same split source: 41 of the 54 cases
reach the split, and all 41 are the same.

## Explain output

The compiler can explain its choices: the job's `explain` callback (or `TCC_EXPLAIN=1` for
`build/tcc`, on stderr) receives one line per event. It reads TCC's memory without writing
it, so explaining never changes what is compiled; the corpus runs with it on
(`nativetest.py --lib`).

```
function name=sum
regvar_candidate var=n score=1 reg=si
regvar_candidate var=i score=12 reg=si
regvar_candidate var=total score=7 reg=si
regvar var=i reg=si score=12
regvar var=total reg=di score=7
reg op=17 preferred=bx,si,di allowed=ax,dx,bx,cx,si,di,bp,sp,es,ds,cs,ss free=dx,bx,cx narrowed_to=bx,si,di chose=bx
regvar_candidate var=n score=1 reg=dx
regvar var=n reg=dx score=1
crossjump merged=1 ops left_block=186 right_block=324 tail_block=232
```

The events are bc20/port's, at the same places in 1.01's code generator, whose passes are
2.0's (stage 10c part 8): `function` (GENERATE_FUNCTION_CODE), `regvar_candidate` and
`regvar` (FIND_BEST_REGISTER_VARIABLE, ASSIGN_REGISTER_VARIABLES), `reg` (PICK_FREE_REGISTER),
`spill` (SPILL_REGISTER), `crossjump` (the cross-jumping merge) and `peephole removed_load`
(MARK_REDUNDANT_OPERAND). A register pick shows the registers the value's users preferred,
those its class allows, those free at that point, the set the allocator chose from and the
register it took (the lowest-numbered of that set): what ruled the others out. Register
variables show every candidate's score for each free register in turn; they are chosen twice,
before allocation and again from the registers it left free (DX above), as in 2.0. One
difference of 1.01's shows in the lines: FIND_BEST_REGISTER_VARIABLE takes a candidate whose
score equals the best so far (`<=`; 2.0's `<`), so of equal candidates the last one listed
wins.

## States of the code generator

`tcc101_stages` hands over the code generator's state before and after the choice of registers, as
text, and `tcc101_start_from` puts such a text in place of a function's own state
([`stages.h`](../include/stages.h), `native/stages.c`; the format and the Python side are in
[`tc101/inverse/stages`](../../inverse/stages/README.md)). Without these calls nothing changes.

## From Python, and the permuter

Exhume's `tools/tcc101.py` binds the shared library with ctypes (the binding is
tools/bcc20.py's, with Turbo C++ 1.01's names):

```python
import tcc101
tcc = tcc101.Compiler()                     # TCC101_LIB: path of the shared library
r = tcc.compile(["-c", "-mm", "-O", "T.C"], files={"T.C": source}, root="/path/to/TC101",
                explain=True)
r.status, r.console, r.outputs["T.OBJ"], r.explain
```

`TCC101_LIB` defaults to `tc101/port/build` of the borland-reborn checkout Exhume is in.
Exhume's `tools/permute.py` takes `--compiler tcc101` (or `EXHUME_NATIVE=tcc101`):

```sh
python3 ../../exhume/tools/permute.py FILE.C FUNCTION --compiler tcc101 \
    --target-obj TARGET.OBJ --opts "-mm -G -O -Z -p" --out BEST.C
```

## Checking it

- `make smoke` (`tools/smoke.sh`): `build/tcc` and the library write the same object, and a
  second compile in one process the same as the first. Needs no Borland file.
- `tools/golden.py make` stores TCC.EXE's output (run in emu2) for the `../tcc` sources that
  include no `<...>` header, with their `opts:` switches less `-B`, `-c` only, leaving out
  the sources of another compiler (`compiler: TC201`) and those with inline assembly (TASM);
  `tools/golden.py check` runs each in `build/tcc`, through the library twice in one process
  and through one `tcc101run --serve`, and compares (bc20/port's golden.py; it also had its
  own test sources, which this port has none of). **2026-12-19: 54 cases, 162 of 162 runs
  the same as TCC.EXE**, and 41 of 41 snapshots the same as the split source compiled whole.
  The 54 include 6 that fail in TCC.EXE too (a project header includes `<dos.h>`, and the
  golden INCLUDE is empty), compared by their messages.
- `tools/nativetest.py --lib` runs the whole corpus through `tcc101run` against TCC.EXE in
  emu2, each compile twice in one process, the explanation on. **2026-12-19: 1744 of 1758
  steps identical** (the one link step left out): the 14 that differ are the native build's
  known differences (NATIVE.md), the same 14 with the same text; `build/tcc` gives 1745 of
  1759 in the same run. Every compile that runs TASM (inline assembly) is identical through
  the library too.

## In an Exhume project: `../tcc`

`../tcc/exhume.toml` builds in DOSBox-X (TCC runs TASM itself for inline assembly). With the
library, `EXHUME_NATIVE=tcc101` compiles every C source of the default compiler in-process,
TASM included (run in emu2); the sources of Turbo C 2.01 (`/* compiler: TC201 */`) and the
assembly sources still build in DOS:

```sh
EXHUME_NATIVE=tcc101 .venv/bin/python exhume/tools/gate.py --config tc101/tcc/exhume.toml check --all
```

**2026-12-19**, both from a full rebuild (the toolchain hash changed): CHECK PASSED with the
library, 282 of 282 sources compiled in 8 s, **183 in-process** and 99 in DOSBox-X (the
Turbo C 2.01 sources and the assembly), the whole gate in 42 s; the normal gate, everything
in DOSBox-X, 22 s of compiling and 50 s in all, CHECK PASSED. Both pass match and verify
for every source and link the original byte for byte. The permuter, given
STRING_COMPARE (`src/rtl/RSTRICMP.C`) with its two locals declared in the other order
(score 6), found the original order at its 4th variant (score 0, a match), each variant
finished on a snapshot.

## From bc20/port

| File | Change |
|---|---|
| `include/tcc101.h`, `native/lib.c` | `tcc101_` for `bcc20_`, `TCC101_MAX_FILES`, argv[0] `TCC.EXE` |
| `native/native.c` | library mode carried whole (memory files, the console kept, pauses, find first and next over memory files then the root, exec on memory files in a scratch directory); the job's root is not cut to 8.3 with the name under it (bc20/port cuts the whole path when a name is not found as written); the realpath buffers hold PATH_MAX (glibc's checked realpath stops a program with a smaller one, which bc20/port's 1024 would on Linux) |
| `native/explain.c`, `include/explain.h` | `TCC_EXPLAIN`; 1.01's pseudo-register table has 8-byte entries (2.0's 7) |
| `src/codegen/` | the `EXPLAIN` lines at bc20/port's places in cgdriver.c, regvars.c, regalloc.c, crossjmp.c and peephole.c; nothing else changes (EXPLAIN does nothing under replay) |
| `tools/tcc101run.c` | names only |
| `tools/smoke.sh` | `build/tcc`, `tcc101run` |
| `tools/golden.py` | `../tcc`'s sources (no test sources of the port's own); sources of another compiler and with inline assembly left out; the server runs in the same environment as the other sides (its time zone, which object files record) |
| `tools/nativetest.py` | `--lib` |
| `Makefile` | `lib`, `shlib`, `smoke` |
