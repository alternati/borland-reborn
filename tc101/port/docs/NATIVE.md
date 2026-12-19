# The native build

`make native` builds `build/tcc`, which behaves like TCC.EXE run in a DOS directory:

```sh
build/tcc -c -ml -O HELLO.C          # writes hello.obj, as TCC.EXE would
build/tcc                            # TCC.EXE's usage text
```

It is self-contained. TCC's initial data (DGROUP) and the message texts are compiled in
(`native/image.c`, generated from TCC.EXE by `tools/genimage.py`). TCC's code is not needed:
all of it is translated (stage 10d), and what is not translated is this platform layer.
`build/tcc` treats the current directory as drive C:'s root, so give it Borland's headers
(`INCLUDE\`) there, with `-I` or in `TURBOC.CFG`, which TCC reads from the current
directory. The headers come with Turbo C++ 1.01, which is not part of this repository.

It is carried from bc20/port's native build ([its NATIVE.md](../../../bc20/port/docs/NATIVE.md))
and adapted to TCC.EXE (stage 10e); "From bc20/port" below lists what changed. bc20/port's
library and explain output (its roadmap step 6) are carried too, in stage 10g: the same
compiler as a library call, `libtcc101`, and its compile servers ([LIBRARY.md](LIBRARY.md)).

## The platform layer (`native/`)

- **Start-up** (`native.c`) does what DOS and 1.01's C0.ASM do: places the image, builds the
  PSP (with the command tail, cut to DOS's 126 characters) and an environment below it,
  fills the start-up words, clears the BSS, copies the command tail onto TCC's stack and
  splits it into argv there, and calls the driver, COMPILER_MAIN_ENTRY. TCC's exit
  (C0_TERMINATE) comes back to `native_run` with its status.
- **Files**: DOS handles are numbered as DOS numbers them (the lowest free one from 5),
  each standing for a host descriptor; TCC never sees the host's numbers. Drive C:'s root is
  the current directory, or `TCC_ROOT` (below); a name is cut to 8.3 when the host has no
  file under the full name, and a name's case is folded to the host's. Find first and next
  read host directories.
- **Heap** (`heap.c`): one bank of conventional memory from DGROUP's end (HEAP_START_SEG,
  as TCC.EXE's) to the scratch segment, no EMS, extended memory or swap files, no overlays;
  pools grow and move as TCC expects (their handle words rewritten). The malloc pool is
  fixed (FIX_HEAP_NODE_LOW): when it grows the blocks after it move instead. The message
  image is read from `image.c` the first time OVR_ENSURE_IMAGE_LOADED is asked for it.
- **Stack model** (`stack.c`): see below.
- **The run-time library's DOS and console routines** (TCC's rtl/ and heap/ assembly and
  DOS calls): open, create, read, write, seek, close, delete, find first and next, date and
  time, getvect and setvect (words of the vector table at 0:0), the Ctrl-Break poll,
  RTL_DVPRINTF's printf subset, RTL_ITOA10, searchpath and exec.
- **DOS programs** (TASM for inline assembly and -B, TLINK for a link) cannot run natively.
  With `TCC_DOS_RUNNER=emu2` they run in that emulator and their exit code comes back;
  without it the exec fails as for a missing file, and TCC reports so.
- **Not reached natively**, and so left as stand-ins that stop the program with their name:
  the interrupt handlers RCTRL23 and RIRQ1B (no interrupt comes), the overlay manager's
  other entries, the heap manager's internals (heap.c replaces the API they serve) and the
  functions nothing in TCC calls (FROM-BC20.md, stage 10d).

## Environment switches

| Variable | Effect |
|---|---|
| `TCC_TRACE=1` | print every file the native build opens or looks for |
| `TCC_STACK_LIMIT=0` | no model of TCC.EXE's stack: a source nested too deeply for TCC.EXE compiles (build/replay reads it too) |
| `TCC_DOS_RUNNER=emu2` | run TASM and TLINK in that DOS emulator |
| `TCC_ROOT=DIR` | DIR stands for drive C:'s root, and the current directory is the DOS one under it |
| `TCC_SCRATCH_FILL=n` | fill each new translated local with byte n (finds results that depend on unset locals) |
| `TCC_EMU2_FIND=1` | find and open names longer than 8.3 as emu2 does (the reference for the checks) |
| `TCC_HEAP_CUT=n` | end the heap n paragraphs below the scratch segment |
| `TCC_EXPLAIN=1` | explain the compiler's choices (register variables and picks, spills, merged tails, removed loads) on stderr ([LIBRARY.md](LIBRARY.md#explain-output)) |

## Comparing it with TCC.EXE

```sh
python3 tools/nativetest.py [--runs N] [--only NAME] [--jobs J] [--keep] [--corpus-dir PROG]
```

runs each corpus step (tools/record.py's `corpus_steps`) in TCC.EXE under emu2 and in
`build/tcc`, each in its own staged directory, and compares the output files (T.OBJ,
T.ASM), the exit status and the console text, leaving out the "Available memory" figure
(it comes from the heap). `--corpus-dir` (or `$TC101_PROGRAM_CORPUS`) adds an outside
program built by Turbo C++ 1.01, as `../tcc`'s modtest.py adds one (its FILES.TSV, each
source `-c` and `-S`, compiled from a copy); nothing of it is in this repository. It stands
for bc20/port's `gametest.py` (bc20/port's game was built by MAKE from its own tree; the
program here comes with its switches in FILES.TSV, as modtest takes it).

**The whole corpus** (stage 10f, 2026-12-19): all 1759 compile steps and an outside
program's 28 (14 C files built by Turbo C++ 1.01, `-c` and `-S`), with `--jobs 10` about a
minute: **1773 of 1787 steps identical**. Every one of the outside program's steps is
identical, and every compile that succeeds in TCC.EXE. The 14 that differ are 7 compiles
TCC.EXE fails, each `-c` and `-S`, and differ only in follow-on error messages that come from
bytes TCC.EXE never set (the known differences below). The same 14 differ, with the same
text, in a second run and with `TCC_SCRATCH_FILL=255` and `=85`: no output depends on a
local the port leaves unset.

Stage 10g (2026-12-19), with the library carried and its EXPLAIN lines in the code
generator: the corpus's 1759 steps (the outside program was not at hand), **1745
identical**, the same 14 known differences; through the library (`--lib`), 1744 of 1758,
the same 14 ([LIBRARY.md](LIBRARY.md#checking-it)).

Stage 10e's first comparisons (2026-12-19), steps spread over the corpus: `--runs 120`, 119
identical; `--runs 200`, 192 identical. Every difference is in a compile TCC.EXE fails, and
each has a cause named here:

- 5 steps (gcc's `20030216-1.c` and `pr37669-2.c`, -c and -S; gcc's `store-expr1.C` and
  `op2.C`, the modbuild test COPYCON): TCC.EXE stops with "Out of memory" at its stack
  limit, and the port, with no stack model yet, went on: it wrote the object, or kept
  printing the warnings of a recursion TCC.EXE cut short (until the warning limit). With
  the stack table measured (below) all five are identical: `--runs 200`, 197 identical,
  the three left the two cfront steps and `sizeof2.C` below.
- cfront's `sqrt.C` and `sin.C`: one follow-on message fewer in the port, bc20/port's known
  difference (below).
- gcc's `sizeof2.C` (a failing compile): after "Constant expression required" TCC.EXE adds
  "Array must have at least one element" and the port does not, and the port has one
  "Declaration was expected" more later. Most likely bc20/port's decision for
  PARSE_ARRAY_DECLARATOR's unset count (the port uses 2 where TCC.EXE's stack held its own
  value; bc20/port's `mangle10.C`); confirmed in stage 10f (known differences, below).

A first run of 30 showed every C++ step failing: a latent error of stage 10c, fixed
(FROM-BC20.md, stage 10e).

## The stack model

TCC.EXE's seven recursive functions with a stack check (the expression analyser,
simplifier, constant folder, lowering, inline expansion, the C expression parser and the
code generator; 2.0 has an eighth, PARSE_DECLARATOR_TREE) stop with "Out of memory" when the
8086 SP is below 892Ch (BCC.EXE's 8F0Ch). bc20/port's model is carried: the translations
are compiled with `-finstrument-functions`, each call between translated functions lowers a
virtual SP by the drop TCC.EXE showed for that caller and callee, starting from the SP
TCC.EXE's start-up code enters COMPILER_MAIN_ENTRY with (native.c computes it as 1.01's C0
does: the tail and argv on the stack below 9E70h), and each check compares it with 892Ch.

**Measured** (2026-12-19), as bc20/port measured BCC.EXE's, plus one step:

```sh
python3 tools/record.py --all --max 1 --per-run 1 --out DIR --sp build/stack.json
python3 tools/record.py --all --max 1 --per-run 100000 --out DIR2 --sp build/stack-deep.json \
    --only gcc:gcc/testsuite/g++.old-deja/g++.other/store-expr1.C \
    --only gcc:gcc/testsuite/g++.old-deja/g++.other/op2.C \
    --only gcc:gcc/testsuite/gcc.c-torture/compile/20030216-1.c \
    --only gcc:gcc/testsuite/gcc.c-torture/compile/pr37669-2.c --only COPYCON
python3 tools/genstack.py build/stack.json build/stack-deep.json
```

- The recorder's `K` lines (a check's SP) were BCC's instruction only, `cmp sp,8F0Ch`
  (81 FC 0C 8F). Exhume's emu2-trace now takes the limit from `EMU2_RECORD_SP_LIMIT`
  (default 8F0C, BCC's), and record.py's `--sp` gives it TCC's 892C (81 FC 2C 89).
- The corpus run (all 1759 compile steps, 35 min on 12 cores) gives 8372 caller and callee
  pairs over 1475 functions, and the seven checks' frames: ANALYZE_EXPRESSION 0Ch,
  FOLD_EXPRESSION 10h, LOWER_EXPR_TREE 12h, SIMPLIFY_NODE 6, STEVALN 10h,
  SUBSTITUTE_PARAMETERS 4, GENERATE_EXPRESSION 24h. COMPILER_MAIN_ENTRY is most often
  entered with SP 9E44h (native.c computes it from the command line).
- With `--per-run 1` the recorder follows only the first call of each function in a
  compile, so a pair met only later is missing, and the model then lowers the SP by the
  callee's usual drop. Two such pairs lie on the recursion of g++.other/store-expr1.C
  (CONVERT_ARGUMENT calling ANALYZE_EXPRESSION, 28 bytes where the usual drop is 14;
  CHECK_CPP_INITIALIZATION calling TRY_BINARY_OPERATOR_CALL, 22 for 16), 25 times each:
  the model stayed 370 bytes above TCC.EXE's SP and the check did not fire. The second run
  follows every call of the five corpus compiles that reach the limit (those nativetest
  found), and genstack.py takes from it only the pairs the first lacks (690). Deeper than 32
  recorded calls the recorder follows nothing, so the deep levels of a recursion take the
  pairs its first levels show.

The five steps that stopped at TCC.EXE's limit now stop in `build/tcc` at the same point
with the same messages, and under replay PARSE_EXTERNAL_DECLARATIONS' calls during which
TCC.EXE reached it match (CHECKING.md). Checked again in all five, each recorded alone at
the levels of its chain the recorder writes (C0DECL down to ANALYZE_AND_DECAY for the C++
ones, BCC_STATEMENT_MAIN down to STUNARY or EMIT_RETURN_VALUE for the C ones): every call
matches with the model and only those calls fail without it, so the replayed model fires
where TCC.EXE's check did from whatever SP a call starts at, not only from
PARSE_EXTERNAL_DECLARATIONS'. A failing call that reports an error where the port prints a
warning (`argument 1 = A701084, TCC.EXE passed A70108C`) is not by itself the limit:
`init3.C`'s unset array count (known differences, below) fails the same way in
PARSE_EXTERNAL_DECLARATIONS and BEGIN_SESSION, with the model on or off.

## Decisions

Carried from bc20/port where they hold for 1.01:

- **Unset values that do not reach the output**: the port uses 0 or the scratch fill
  (marked unset for the replay), as listed in FROM-BC20.md for each translation (for example
  DECLARE_FUNCTION's `changed` byte, stage 10c part 6).
- **PARSE_ARRAY_DECLARATOR** (DECLSPEC.C) keeps an unset count when the bound is not a
  constant (an error): the port uses 2, as bc20/port does. This one does reach the output
  (known differences, below).
- **The "Available memory" line** comes from the heap and differs; the comparison leaves it
  out.
- **Names longer than 8.3**: DOS cuts them, emu2 does not; the native build follows DOS, or
  emu2 with `TCC_EMU2_FIND`.
- **The port's own near locals** (port.h's near scratch area) take TCC's stack in DGROUP
  (8670h-9E70h) from the SP COMPILER_MAIN_ENTRY is entered with, down: TCC's DGROUP ends at
  its stack's top, and its heap begins there (bc20/port's DGROUP is a full 64 KB, and its
  near scratch area the top of it).

## Known differences

Accepted on 2026-12-19 (stage 10f), as bc20/port accepted its own. 14 of the 1787 steps
differ: 7 compiles that fail in both, each `-c` and `-S`, and only in their follow-on error
messages, because TCC.EXE reads bytes it never set, whose contents come from its memory
history. No compile that succeeds differs, so matching is not affected. Each was confirmed
with a record of the function concerned, every call kept (`record.py NAME --per-run 100000
--max 100000`, with `--only` the compiles), and its replay.

- **The unset array count** (5 compiles, 10 steps; bc20/port's `mangle10.C`): gcc's
  g++.other/`mangle10.C`, g++.pt/`crash28.C`, g++.law/`init3.C`, g++.other/`inline4.C` and
  g++.pt/`sizeof2.C`. An array bound that is no constant makes PARSE_CONSTANT_EXPR_VALUE
  report "Constant expression required" and leave the count as it was, and 1.01's
  PARSE_ARRAY_DECLARATOR never set it (decisions, above). PARSE_ARRAY_DECLARATOR recorded
  over the whole corpus has 886 different calls; exactly 10 read the count's slot (BP-4,
  four bytes) before writing it, the `-c` and `-S` of these five compiles and no others. In
  the first four's 8 the slot holds 7C 7D 70 0A, the far address 0A70:7D7C of TOKEN_TYPE_P
  in DGROUP that an earlier call at the same depth left there; as a long it is 0A707D7Ch, so
  TCC.EXE builds the array and reports "Array size too large" when it sizes it (and in
  `mangle10.C` "Structure size too large" after). In `sizeof2.C`'s 2 the slot holds 0, which
  in C++ is "Array must have at least one element". The port's 2 gives neither message: the
  port prints one error fewer, or, where TCC.EXE reaches its limit of 25 (`mangle10.C`,
  `sizeof2.C`), one or two later messages more before the limit. Under replay 884 of the 886 calls
  match. The 2 that fail are `sizeof2.C`'s: `PARSE_ARRAY_DECLARATOR calls RESIZE_POOL_BLOCK,
  where TCC.EXE called RTL_DVPRINTF`. They are the only calls where the unset value changes
  the path inside the function (in the other 8 the bound's bytes in the type are marked
  unset). The value is TCC.EXE's stack history, and the port's locals do not lie on TCC's
  stack as its frames did, so the port cannot have it. bc20/port chose 2 because a small
  positive value gave BCC.EXE's messages in all its corpus's cases but one. Over 1.01's
  corpus it gives them in none. Another preset would trade one corpus's garbage for another:
  TOKEN_TYPE_P's address would make four of the five the same, and 0 the fifth. So it stays
  bc20/port's, which is a decision for the project (FROM-BC20.md, stage 10f).
- **Node 0** (cfront's `sqrt.C` and `sin.C`, 4 steps; bc20/port's too): after an earlier
  error a member access has no left operand, and CHECK_DOT_MEMBER analyses node 0, the
  first bytes of the expression pool. CHECK_DOT_MEMBER recorded over the two files has 814
  calls (408 and 406), and all of them match under replay: the translation does with
  TCC.EXE's bytes what TCC.EXE did. In the call that reports "Left side must be a structure",
  TCC.EXE read node 0's operator word as C800h (bytes 00 C8) and byte 8 as 1. The same bytes
  were in each expression pool block those compiles had, at four segments (62A9h, 64AEh,
  6E22h, 7128h): leftover memory that was carried along each time the heap moved the block.
  The port's heap clears the memory it hands out (heap.c), so its node 0 has operator 0, and
  CHECK_DOT_MEMBER returns quietly. The error before has already been reported.

bc20/port found two more of BCC.EXE's outside its corpus: a long `-I` list that outgrows the
fixed malloc pool, and a macro called with too few arguments
([its NATIVE.md](../../../bc20/port/docs/NATIVE.md#known-differences)). 1.01's corpus does
not reach them, and TCC.EXE has not been tested on them.

## From bc20/port

| File | Change |
|---|---|
| `native/native.c` | TCC's memory map: DGROUP at paragraph 09D9h of the load module, its BSS 589Ah-866Ch cleared, the environment below the PSP (bc20/port puts it above DGROUP, where TCC's heap starts); 1.01's start-up words (the top of memory at 0Eh and 12h, the point halfway to DGROUP's end at 16h and 1Ah, PSP and environment at 1Ch-20h; HEAP_START_SEG is DGROUP_END in the image, relocated); argv built on TCC's stack in DGROUP as 1.01's C0 builds it, argv[0] the start of the tail (1.01 passes no program path); RTL_GETVECT and RTL_SETVECT (2.0: RVECGET, RVECSET); RTL_SEARCHPATH's buffer and "PATH" at TCC's DS:85EC and 5892; the switches named `TCC_*`; library mode (memory files, pauses, exec on memory files) left out in stage 10e and carried in stage 10g ([LIBRARY.md](LIBRARY.md#from-bc20port)); the realpath buffers hold PATH_MAX (stage 10g: glibc's checked realpath stopped the exec of TASM with 1024); on Windows a found file's time comes from GetFileAttributesExA, not stat (the UCRT's stat converts by the system's time zone and back by TZ's, so with golden.py's TZ=UTC0 on a machine not set to UTC every object's file times were an hour or more off; bc20/port has the same stat, unnoticed since CI runners are set to UTC) |
| `native/heap.c` | OVR_ENSURE_IMAGE_LOADED takes the header's segment as it is (1.01's OVRLOAD has no DOS extender; 2.0 XORs DOS_HOST_MODE into it) |
| `native/stack.c`, `stack_table.h`, `tools/genstack.py` | TCC's limit 892Ch, seven checks (no PARSE_DECLARATOR_TREE), COMPILER_MAIN_ENTRY for RMAIN13C; stack.c serves build/replay too (each replayed call's recorded SP as the root); genstack.py takes later measurements that add only the pairs the first lacks (above) |
| `native/native.h` | the library's job is `tcc101_job` (stage 10g; until then none) |
| `tools/nativetest.py` | TCC.EXE; runs staged as record.py stages them (modtest's source bytes and date, TURBOC.CFG, TASM.EXE); `stdbuf -o0` as modtest runs emu2; `--lib` since stage 10g; no .SYM (1.01 has no precompiled headers); `--corpus-dir` for an outside program, as modtest's (stage 10f), in place of `gametest.py` |
| `Makefile` | `native` (build/tcc); the library targets `lib`, `shlib`, `smoke` since stage 10g; the adapters are remade when native/ changes too |
| `src/port/runtime.c` | `TCC_SCRATCH_FILL` |
| `lib.c`, `explain.c`, `include/tcc101.h`, `explain.h`, `tools/tcc101run.c`, `golden.py`, `smoke.sh` | carried in stage 10g ([LIBRARY.md](LIBRARY.md#from-bc20port)) |
| not carried | `gametest.py` (`--corpus-dir`, above) |
