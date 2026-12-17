# tc101/tcc: Turbo C++ 1.01's TCC.EXE, as source

Every byte of TCC.EXE comes from this tree: the sources compile to its code and link to it
byte for byte ("The exact link" below). The functions, files, constants and record fields have
names, and the comments say what the code does in 1.01: most names come from bc20/bcc's readability
pass on 2.0, which 2.0's and TCC.EXE's code suggested, and only a few are Borland's own. Where a
comment compares with 2.0, it says so (`1.01:` marks a difference); `match:` marks a shape kept
for the bytes, and `name:` the evidence for a name.

To read it: [docs/SUBSYSTEMS.md](docs/SUBSYSTEMS.md) says how the compiler is organised and what
happens to a file on its way to an object, [docs/SOURCE-MAP.md](docs/SOURCE-MAP.md) has a line for
each source, and [docs/FINDINGS.md](docs/FINDINGS.md) has its bugs, dead and duplicated code,
differences from 2.0 and open questions.

## The original

`BIN/TCC.EXE` of Turbo C++ 1.01 (the WinWorld set "Turbo C++ 1.01 (3.5)"), 465,680 bytes,
SHA-256 `74cedc2863e9ba7776917b713cb2956b38d982731bebbd008468d203ba07d272`
(`scripts/toolchain-manifest.sha256`).

## What is known so far

From `exhume/tools/fingerprint.py` (2026-12-10):

| | TCC.EXE 1.01 | BCC.EXE 2.0, for comparison |
|---|---|---|
| MZ header | 0xC00 bytes, 697 relocations | 0x1000 bytes, 994 relocations |
| Resident load module | 0x13C00 bytes | 0x17CE0 bytes |
| VROOMM overlays (`FBOV`) | 0x5D310 bytes; segment table at file 0x7EF0, 184 entries, 126 overlay stubs (entries 53..178) | 0x61DC0 bytes; segment table at file 0xC390, 188 entries, 127 overlay stubs (entries 56..182) |
| Linker marker at 1Eh | `FB 30`, as TLINK 3.0, 3.01, 4.0 and 4.01 all write | `FB 30` |
| Entry, stack | 0000:0000, SS:SP 09D9:9E70 | 0000:0000, SS:SP 16B4:1194 |
| Code shapes | 240 `push bp; mov bp,sp`, 19 `enter`, 194 far calls, 1021 `INT 3Fh` overlay thunks, 64 far returns | 251, 8, 474, 1042, 69 |
| Banners | "Turbo C++  Version 1.01 Copyright (c) 1990 Borland International"; no C0 copyright string | |

TCC.EXE was linked by a TLINK build that no release has (see "The exact link" below).

**The compiler is proved** ([docs/TOOLCHAIN.md](docs/TOOLCHAIN.md)): Turbo C++ 1.01's own TCC,
`-mm -G -O -Z -p` with `-Y` in overlaid files; the run-time library and, it seems, the heap
manager by Turbo C 2.01. bc20/bcc's sources carried unchanged give functions that match under
TCC 1.01 and not under BCC 2.0.

## The sources and their names

| Directory of [src/](src) | Holds |
|---|---|
| `driver` | start-up, main, options, initialisation |
| `lexer`, `preproc`, `parser` | input and tokens; directives and macros; statements and declarations |
| `expr`, `types`, `cpp` | expression trees; types and symbols; C++ classes, members, overloading, names |
| `codegen`, `output`, `inlasm` | code generator; object, debug and assembly output; instruction encoder |
| `diag` | messages |
| `heap`, `overlay` | far-memory heap and pools; overlay manager |
| `float`, `rtl` | 80-bit real arithmetic; run-time library |
| `data` | DGROUP |
| `include` | headers ([README](src/include/README.md)) |

They are bc20/bcc's names and directories, so that the two trees can be compared file by file.
[map/filenames.tsv](map/filenames.tsv) has a row for every source: its segment, bcc's file, the
kind of name (none is Borland's own with a source for it: all are inferred or descriptive), how its
functions compare with 2.0's, and why the name fits in 1.01. `tools/filenames.py` checks it, and
with `--write` works out again what comes from the sources and tables. `tools/sourcemap.py` does
the same for [docs/SOURCE-MAP.md](docs/SOURCE-MAP.md), which must be written again when a source's
`Role:` line changes. Two files have another name
here, as bcc's was wrong: `rtl/RSTRUPR.C` (strupr; bcc's RSTRLOW.C) and `rtl/RITOA10.ASM` (int to
decimal; bcc's RMSET0.ASM). Their targets keep the old names.

No compile can show a comment that still names 2.0's things. `tools/commentnames.py` finds the
ones it can: a name or a file that does not exist here, a data address that is not symbols.tsv's,
a function marker (`/* ---- NAME (ovr088:0132) ---- */`) that is not the target table's.

## Carrying bc20/bcc back: the survey

[tools/carrysurvey.py](tools/carrysurvey.py) finds each function of bc20/bcc's target tables in
TCC.EXE, comparing instruction by instruction with addresses allowed for (relocated words,
calls that reach the paired function, DS offsets explained by a data map), as Exhume's
`skills/carry-forward` step 2 describes. It writes [map/carry.tsv](map/carry.tsv) (one row per
BCC function) and [map/tcc-segments.tsv](map/tcc-segments.tsv) (TCC.EXE's 184 segments). Control:
BCC.EXE against itself places 1971 of 1972 rows `same` (the miss is a 1-byte row).

```sh
cd ../..   # repository root
.venv/bin/python tc101/tcc/tools/carrysurvey.py --quiet          # about 45 s
.venv/bin/python tc101/tcc/tools/carrysurvey.py --self --quiet   # the control
```

Result (2026-12-10), of BCC.EXE's 1972 functions (413,550 bytes):

| Status | Functions | BCC bytes |
|---|---|---|
| same (equal apart from addresses) | 480 | 34,061 |
| similar (aligned, real differences) | 1204 | 344,181 |
| absent | 288 | 35,308 |

Same and similar cover 93.8% of TCC.EXE's code. 188 of the `same` rows differ in no operand
at all; the others rely on the data map, which is the weak part (62 rows on interpolated DS
addresses). Boundaries of about 875 rows were placed by alignment and are approximate.

What it shows:

- **The layout carried over.** BCC's ovrNNN is TCC's ovr(NNN-3), ovr(NNN-4) after BCC's ovr165
  (precompiled headers), which TCC lacks; modules keep their order. Resident CODE_0..45 map to
  seg000..043, except CODE_3 and CODE_8 (absent) and CODE_6, CODE_7 (overlaid in TCC).
- **The same run-time library**: all 37 rows of the modules BCC built with Turbo C 2.01 are
  `same`, and so are the TASM long-arithmetic modules.
- **Absent, as 2.0's new features**: the built-in assembler (CODE_8, 136 functions), precompiled
  headers (ovr165), Windows prologues, the EMS and C++-extension options, part of the heap
  manager.
- **Another code generator.** BCC.EXE has 179 `or byte ptr es:[..],imm`, TCC.EXE 1; in paired
  functions BCC's byte read-modify-write is `mov al,es:[x]; or al,n; mov es:[x],al` in TCC 49
  times and never the reverse. TCC.EXE was probably not built by BC 2.0's compiler. Both use the
  `-Y` overlay frame (`inc bp; push bp; mov bp,sp`); the 19 `enter` byte patterns that
  fingerprint.py counts are inside other instructions, so there is no evidence of `-1`.
- **TCC's heap manager (seg002) looks like a different build**: 2-byte frames with
  `sub sp,2` where the rest of both programs has `dec sp; dec sp`.
- **TCC code with no BCC module**: none. The survey listed seg003, ovr092, ovr101, ovr137 and
  ovr171, but they are bc20's overlay/OVRLOAD.ASM (CODE_3_R3OVR, less one `xor dl,HOST_MODE`:
  1.01 has no DOS extender), MESSAGES.C (the message table, data only), NAMEPOOL.C, OUTINIT.C
  and INITDATA.C, and are merged.

## The exact link

Every byte of TCC.EXE's code comes from a source: [tools/link.py](tools/link.py) links the 282
compiled objects with no byte taken from the original, and the result is TCC.EXE, byte for byte
(SHA-1 `a841d05c6f50155b60039e4431ba18588890c5bc`). `gate.py check --all` runs it as its exact
link ([gate] in [exhume.toml](exhume.toml)).

```sh
.venv/bin/python exhume/tools/gate.py --config tc101/tcc/exhume.toml check --all
```

It does not link with a TLINK as shipped. Every TLINK that can link TCC.EXE was tried
unpatched (2026-12-10), each from its own release's disks:

| TLINK | From | Bytes that differ from TCC.EXE |
|---|---|---|
| 1.0, 1.1, 2.0 | Turbo C 1.0, 1.5, 2.0, 2.01 | none linked: no overlays (`/o`) |
| 3.0 | Turbo C++ 1.00 | 7277 |
| 3.01 | Turbo C++ 1.01 | 7277 |
| 4.0, 4.01 | Borland C++ 2.0 (two builds) | 7277 |
| 5.0, 5.1 | Borland C++ 3.0, 3.1, Turbo C++ 3.0 | 148,055 |
| 6.00, 7.00 | Borland C++ 4.0, 4.5, 4.52 | 148,057 |
| 7.1 | Borland C++ 5.02, TASM 5 | none linked |

The 7277 bytes are two things, both the linker's:

- **The header's SS:SP**: 09D9:9E70 in TCC.EXE, 1240:1800 from them (the same address). TCC.EXE
  has DGROUP : DGROUP's length; they move SS up to the first stack piece. Turbo C++ 1.01's
  CPP.EXE also has SS = DGROUP.
- **Bit 2 of the segment word of every far call in overlay code** (7273 words: the segment
  table index ×8 + 4). The overlay manager masks the low bits, so it never mattered. Segment
  words loaded by `mov` have no +4: the bit marks a pointer (LOCAT 3) fixup.

TLINK 3.01 still has the code for both, behind a flag nothing sets (load image 5F81) and an
empty branch (3857; 4.0 has the same at 42A3). link.py runs a copy of 3.01 that takes the other
side of both, 18 bytes (`EARLY_TLINK`); the toolchain's file is not changed. The build that
linked TCC.EXE on 18 September 1990 was presumably an internal one. `link.py --released` links
with 3.01 as shipped.

## It runs: the compile test

[tools/modtest.py](tools/modtest.py), carried from bc20/bcc's, runs a linked TCC.EXE and
Borland's on the same files with the same switches, each compile in its own directory under
emu2, and compares every file written (object or `-S` assembly) byte for byte, the exit code
and the console text. It takes the EXE to test (default: the exact link's
`build-source/LINK/run/TCC.EXE`), so the modding build can be tested the same way.

```sh
cd tc101/tcc
../../.venv/bin/python tools/fetch-testsuites.py      # optional: GCC's and cfront's suites
../../.venv/bin/python tools/modtest.py [EXE] [--corpus-dir DIR]
```

The corpus (1759 compiles of 883 files, each as `-c` and as `-S` unless a test names its own steps):

| Part | Files | Compiles | Clean in Borland's TCC |
|---|---|---|---|
| this project's sources (every one TCC 1.01 builds, its `/* opts: */` switches; DIAGFMT.C with its context source in front, as the build does) | 183 | 366 | all |
| Borland's examples and class library from the Turbo C++ 1.01 disks ([tests/modbuild/BORLAND.TSV](tests/modbuild/BORLAND.TSV)) | 116 | 232 | 228 (INTRO23.C and PLOTEMP1.C are the manual's error examples) |
| GCC's torture tests and g++.old-deja, cfront 3.0.3's demos ([tests/modbuild/EXTERNAL.TSV](tests/modbuild/EXTERNAL.TSV), bc20/bcc's list) | 543 | 1086 | 307 (the rest stop with errors, alike) |
| the tests in [tests/modbuild/](tests/modbuild), each aimed at code the rest does not reach | 41 | 75 | 55 (the rest are errors on purpose, two recorded faults, and TLINK stopping) |

Result: **1759/1759 compiles identical** (2026-12-16), in about a minute on 12 cores. 23 of the
compiles run TASM through TCC (inline assembly and `-B`).

Two of GCC's files are left out, `limits-declparen.c` and `bound1.C`: Borland's own TCC.EXE does not
give one result for them, as what it does depends on the memory around it
([docs/FINDINGS.md](docs/FINDINGS.md)). Each full run names them. The exact link is the same bytes,
so it agreed on them too, when they were in.

The tests in `tests/modbuild/` give their switches in the first line (`/* modtest: ... */`) and, some,
their steps (`/* modes: ... */`). 30 are bc20/bcc's 31, changed only where 1.01 needs it, with a
note at the head of the file:

- `ASM.C` and `ASMCPP.CPP` are compiled with `-c` too: 1.01 has no assembler of its own and runs TASM;
- `BITFAIL.C` records a fault of 2.0 that 1.01 does not have; `ASMENUM.CPP` one that it has too;
- `CLASSES.CPP` no longer copies a const object, which stops 1.01 (`COPYCON.CPP`, below);
- `HEAPOPT.C`, `LINK.C`, `OPERATOR.CPP`, `PRAGMAS.C` and `USAGE.C` only have names corrected in
  their comments;
- `PCH.C` is left out: it tests precompiled headers, and 1.01 has no `-H` (it answers "Incorrect
  command line option", which `HEAPOPT.C` covers).

11 were written for 1.01: `COPYCON.CPP` (a fault, [docs/FINDINGS.md](docs/FINDINGS.md)), `PRAGMOK.C`,
`INLINE.C`, `SWITCH3.C`, `PREPRO.C`, `FOLDS.C`, `INTRIN.C`, `OPNAMES.CPP`, `ARRMEMB.CPP`, and the errors
on purpose of `ERRDECL.C` and `ERRTYPE.CPP`. With them the corpus runs 86% of the compiler's code
([docs/COVERAGE.md](docs/COVERAGE.md)); it was 83% without.

The bugs of the original have tests of their own, in [tests/bugs/](tests/bugs): 19 small sources that
Borland's TCC.EXE compiles wrongly, each with a contrast case that it compiles right
([docs/FINDINGS.md](docs/FINDINGS.md) explains them). They are run by themselves, not as part of the
corpus:

```sh
../../.venv/bin/python tools/bugtests.py        # "25 of 25 compiles show the bug, 31 of 31 controls are right"
```

An outside program built by Turbo C++ 1.01 can be added with `--corpus-dir` or
`$TC101_PROGRAM_CORPUS`; no count here includes one.

What the environment needs, found on the way:

- **Borland's examples** are installed by `scripts/setup-toolchains.py --tc101` (EXAMPLES,
  TCALC, BGI, CLASSSRC, CLASSINC, CLASSEXM, as for Borland C++ 2.0). Their switches come
  from Borland's own build files: the class library's BUILD.BAT, and each `.PRJ` project
  read with Turbo C++'s own PRJ2MAK; files in no project take `-ml -O`, as bc20/bcc's do.
- **The include path is in TURBOC.CFG** in the run directory, which TCC reads from its own
  directory: DOS passes at most 126 characters of command line, and the class library
  examples' project switches and the path do not fit together (Borland's own projects keep
  them in a `.CFG` too). modtest stops on a command line that would be cut.
- **TASM is in the run directory** (Borland C++ 2.0's 2.51, the one the build uses), so a
  source with inline assembly compiles to its object; bc20/bcc's modtest drops `-B` instead.
- **emu2 runs under `stdbuf -o0`**: it buffers console text written to a pipe and forks a
  child program (TASM) without flushing, so TCC's warnings came before or after TASM's lines
  by chance (2 of 1688 in one run). Unbuffered, they come in DOS's order (1200 runs, none
  differing).
- The source is pinned to TCC.EXE's date (28 February 1991) before each compile: the object
  records it. "Available memory" is taken out of the console text, as in bc20/bcc.

## It is live

The linked TCC.EXE comes from the sources, not from a stale object or the original's bytes
(Exhume's stage 7, `skills/link-and-diff` step 5). One message was changed in a copy of
MESSAGES.C, keeping its length, built into a scratch directory, and linked in that module's
place:

```sh
cd tc101/tcc
mkdir -p build-source/LIVE/copy
sed 's/"Declaration syntax error"/"Declaration syntax ERROR"/' src/diag/MESSAGES.C \
    > build-source/LIVE/copy/MESSAGES.C
EXHUME_BUILD=$PWD/build-source/LIVE/obj ../../.venv/bin/python ../../exhume/tools/build.py \
    --config exhume.toml build-source/LIVE/copy/MESSAGES.C
../../.venv/bin/python tools/link.py --obj MESSAGES=build-source/LIVE/obj/MESSAGES/MESSAGES.OBJ \
    --out build-source/LIVE/out
```

Result (2026-12-10): the link differs from TCC.EXE in exactly the 5 changed bytes (file
14BE1..14BE5, `error` -> `ERROR`, in the message overlay), and compiling `int x y;` with it
prints `Error bad.c 1: Declaration syntax ERROR` where Borland's prints `error`.
`EXHUME_BUILD` works because exhume.toml's `build` is `${EXHUME_BUILD:-build-source}`; without
it a scratch build overwrites the matched object (rebuild it, then run the gate).

The banner itself is not a source's: it is in DGROUP, which `tools/gendata.py` writes from
TCC.EXE (src/data/DGROUP.ASM). A change of any length is the modding build's, below.

## The modding build

`tools/link.py --mod` links sources changed by any size, TLINK placing everything (Exhume's
`docs/link.md`, "The modding build"; carried from bc20/bcc's modlink.py). The matched sources
and objects are not touched: work in a copy of `src/`.

```sh
cd tc101/tcc
mkdir -p build-source/MYMOD && cp -r src build-source/MYMOD/src    # then edit the copy
../../.venv/bin/python tools/link.py --mod --src build-source/MYMOD/src --out build-source/MYMOD/out
../../.venv/bin/python tools/modtest.py build-source/MYMOD/out/run/TCC.EXE --work build-source/MYMOD/test
```

Without `--src` it takes `src/`, without `--out` it writes `build-source/MODLINK/run/TCC.EXE`.
It needs the snapshot that an identical exact link leaves in `build-source/LINK/base` (after
the gate has verified every source). Changed sources are found by their hash against it and
compiled with their own `/* opts: */`; with none changed the result is TCC.EXE byte for byte,
which `gate.py check --all` checks (`mod_link` in [exhume.toml](exhume.toml)).

A new source joins a module's code segment with a line `/* link: with STEM */`, STEM being that
module's file name; functions it offers other segments get stub entries by themselves.

What a change of size moves, and [tools/modchange.py](tools/modchange.py) moves with it: each
module's place in its segment, labels other modules use inside a changed one (found again by
the bytes of their function), the overlays' stub entries, the stubs' paragraphs, and the near
code offsets in the option, directive, pragma and overlay event tables. After TLINK the segment
table, the stubs and the map are compared with what was worked out.

Data may change size too. Changed and new sources may define strings and variables: they come
after the original's data. Items of [DGROUP.ASM](src/data/DGROUP.ASM) may grow and new ones be
added, since every address of data, in the code and in DGROUP itself, is a name
([docs/LAYOUT.md](docs/LAYOUT.md) says how they were found, and which items must stay side by
side). A handler in the option, directive and pragma tables is a line `dw 0h ; @code FUNCTION`;
a new one needs a function that is not static, in the same overlay as the table's other
handlers. MESSAGES.C's texts are not in DGROUP and may change length too (with their array's size
and the file's own check of the total). After TLINK all of DGROUP is compared with the original's,
each byte at its new place.

It stops, naming what is in the way, on:

- **anything put before DS:0022 in DGROUP.ASM**: the start-up words there have fixed offsets;
- **data of its own in a source with a `/* context: */` line** (DIAGFMT.C, for one), which is
  compiled behind another source and cut out: define the data in another source;
- **an edited function that only its address names**: a static one another module or a data
  table uses (the option handlers in OPTIONS.C, for one). Its callers may be edited freely;
- a matched source left out, a new one with no `link:` line, a name nothing defines.

[tools/modedits.py](tools/modedits.py), carried from bc20/bcc's, is the permanent test of all this:

```sh
sh ../../exhume/tools/setup-emu2-trace.sh             # once: the tracing emu2
../../.venv/bin/python tools/modedits.py
```

It changes its own copy of `src/`: a resident and an overlay function grow (COMPILER_MAIN_ENTRY,
COMPILE_ONE_FILE), a context source and the source compiled behind it grow (MSGGET.C, DIAGFMT.C),
and two new sources join ([tests/modedit](tests/modedit)), one resident and one overlaid, each with
a string, initialised and zeroed data. The new functions check their data and their callers'
strings on every call, and end the compiler with exit code 7 if anything is wrong. The test then

1. links the copy and runs modtest over the whole corpus;
2. runs one compile in the tracing emu2: the four added calls and both new functions must be among
   the instructions that ran;
3. links the copy twice more with one value that does not hold, as negative controls: every compile
   tried must then fail with exit code 7.

Result (2026-12-16): 1759/1759 identical, all six ran, 6 of 6 compiles failed in each control.

Single edits made by hand (2026-12-16), each against Borland's TCC.EXE with modtest (1759 compiles):

| Change | Code | Compiles identical |
|---|---|---|
| none | | the EXE is identical |
| one overlay function (APPLY_OPTION, OPTIONS.C) | +26 bytes | 1759 |
| one resident function (COMPILER_MAIN_ENTRY, RMAIN13C.C) | +23 | 1759 |
| DIAGFMT.C, compiled behind its context source | +9 | 1759 |
| that context source itself (MSGGET.C) | +12 | 1759 |
| two functions of the code generator's shared overlay (EMITBLK.C, REGMOVOP.C) | +10, +11 | 1759 |
| a function put before the others of a resident module (HPADDFRE.C) | +15 | 1759 |
| a new function in an overlay (STORAGE.C), called from main | +15, +30 | 1759 |
| two new sources, one resident and one overlaid, called from main | +18, +22, +60 | 1759 |

The layout is tested without any edit by `--pad-data N`, which puts N bytes into DGROUP (early,
before the name `--pad-at` gives, or at its END), and `--pad-code N`, which puts N bytes before
the code of every segment and overlay. A changed source (OPTIONS.C) and a new one with strings,
initialised and zeroed variables of their own, which check each other's values as the compiler
runs, test data of that kind:

| Build (1759 compiles each) | Compiles identical |
|---|---|
| `--pad-code 16` | 1759 |
| `--pad-data 1` | 1759 |
| `--pad-data 16` | 1759 |
| `--pad-data 256` | 1759 |
| `--pad-data 16 --pad-at ASM_KEYWORD_TABLE` (the middle) | 1759 |
| `--pad-data 16 --pad-at END` | 1759 |
| OPTIONS.C and a new source, with strings and variables | 1759 |

Before the tests of `tests/modbuild/` joined, and with the two files that are left out now, some of
the builds in both tables gave 1684 to 1687 of 1688; every difference was in those two.
