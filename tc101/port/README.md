# tc101/port: Turbo C++ 1.01's TCC.EXE as a native compiler

A port of `TCC.EXE`, Turbo C++ 1.01's command-line compiler, to modern hosts, to write
exactly the object files and assembly listings TCC.EXE writes. It is translated, function by
function, from the byte-matched source in [`../tcc`](../tcc/README.md), and checked against
Borland's own TCC.EXE.

It follows [bc20/port](../../bc20/port/README.md), the port of Borland C++ 2.0's BCC.EXE,
which is its starting point as bc20/bcc was for `../tcc`: the machine model, the recorder,
the replay harness and the generators are bc20/port's, carried and adapted to TCC.EXE's
layout ([docs/FROM-BC20.md](docs/FROM-BC20.md) says what changed and why). Most of TCC.EXE's
code is BCC.EXE's: 1534 of bc20/port's 1653 translated function names are defined in
`../tcc/src`, and `../tcc/map/carry.tsv` pairs every BCC function with its TCC.EXE code.

## Status

| | |
|---|---|
| Checking machinery | recorder, replay harness, generated adapters and headers, all on TCC.EXE. **Works** |
| Translation | 973 functions carried from bc20/port in 14 subsystems: every one whose TCC.EXE code is BCC.EXE's (`../tcc/map/carry.tsv`: same), whether 1.01's source is 2.0's (237), the same but for names and constants (87) or says the same in other statements (61, stage 10c; `tools/carrylist.py`); and 254 whose code is similar (stage 10c part 2): code ratio 0.95 or more with the source the same (32) or the same but for names and constants (106), and ratio 0.8 to 0.95 with the source the same (116); plus COPY_TO_END, a static the recordings needed; and 231 more similar ones (stage 10c part 3): the source the same but for names and constants (161) or the same (30) at the lower code ratios, and those of heap, inlasm, preproc, diag and lexer whose statements differ (40); and 100 more (stage 10c part 4): 10 that part 3 set aside, once the recorder, the generated adapters and the replay's stack mapping were fixed for them, and 90 of output (38), driver (21) and types (31, all); and 118 more (stage 10c part 5): expr's 74 similar ones (all) and 34 of parser's 64, with 10 statics and rowless functions they reach; and 117 more (stage 10c part 6), written from 1.01's source with bc20/port's C beside it: parser's last 30 (15 of them large rewrites), driver 9, inlasm 2, diag 1, lexer 1 and 51 of cpp, with 23 statics; and 135 more (stage 10c part 7), the same way: cpp's last 111 similar ones, with 24 statics; and 137 more (stage 10c part 8), the same way: codegen's similar ones, all; and 100 more (stage 10c part 9, which ends 10c), the same way: the last similar ones (output 16, driver 1, inlasm 1), the absent ones and those with no carry.tsv row, with the statics they reach, all but GENERATE_CALL (left for 10d with 1.01's own functions); and 9 more (stage 10d), the same way: GENERATE_CALL and its four register-argument helpers (1.01's own), and four 1.01 functions 2.0 has under other names (REFINE_KIND_10_OPERAND_STUB, EMIT_INITIALIZER_VALUE_FAR, SCAN_FINISH, COMPILER_MAIN_ENTRY), 1589 in all; and 4 more (stage 10e), the variadic diagnostics and printf (REPORT_ERROR, REPORT_FATAL, REPORT_WARNING, RTL_DPRINTF), 1593 in all; what is left belongs to the platform layer (`native/`), or nothing in TCC calls it ([docs/FROM-BC20.md](docs/FROM-BC20.md#stage-10d-what-is-left-and-where-it-goes)). 5 of stage 10c's needed a change in the C for 1.01, 2 a change in the recorder; part 2 follows 1.01's record sizes, field names, numbering and DGROUP addresses where they differ from 2.0's, and gives 3 more statics recorder offsets, part 9 three more rowless functions ([docs/FROM-BC20.md](docs/FROM-BC20.md#translations)) |
| Checked call by call | 1173 functions, every recorded call matching (187907 calls): 1124 reached by the corpus, 49 only by injected calls (`tools/inject.py`); PARSE_ERROR_DIRECTIVE has no record; 3 TASM routines with no C declaration are checked inside their callers. The four top-level functions (COMPILE_ONE_FILE, COMPILE_C_SOURCE, BEGIN_SESSION, PARSE_EXTERNAL_DECLARATIONS) recorded over the whole corpus with every call kept: 3782 calls, all matching but the 16 of the known differences, after two fixes they found (INPUT_REFILL, RTL_LDOUBLE_ROUND_TO_DOUBLE; [docs/CHECKING.md](docs/CHECKING.md#the-top-level-functions-over-the-whole-corpus)) |
| Proof the check fails | 75 planted errors: 63 caught, 12 not (stage 10d's seven: six caught, and one on a path no recorded call takes), a sign difference, a bound no recorded call reaches, two stage 10c part 4 cases and one of part 5 (BCC.EXE's address of the real 1.0) the records do not cover, three of part 6 (two that change nothing TCC.EXE could see, one on an error path no call takes), and three of part 7 on paths or bytes no recorded call reaches; part 8's four in codegen and part 9's four all caught; stage 10c part 2's six each put back a 2.0 value 1.01 changed, or a plain slip ([docs/CHECKING.md](docs/CHECKING.md#the-check-can-fail)) |
| Native build | `build/tcc` (`make native`, stage 10e): runs without TCC.EXE or a DOS emulator; bc20/port's platform layer adapted to TCC.EXE ([docs/NATIVE.md](docs/NATIVE.md)). First comparisons with TCC.EXE: 119 of 120 and 192 of 200 corpus steps identical; with TCC.EXE's stack measured and modelled ([details](docs/NATIVE.md#the-stack-model)), 197 of 200. The whole corpus (stage 10f): **1745 of 1759 steps identical**, every compile TCC.EXE finishes among them ([the other totals](#what-nativetestpy-ends-with)). The 14 left are 7 compiles TCC.EXE fails, each `-c` and `-S`, and they differ only in follow-on messages that come from bytes TCC.EXE never set. They are accepted as known differences, with the evidence for each ([details](docs/NATIVE.md#known-differences)) |
| Library | `libtcc101` (`make lib shlib`, stage 10g, bc20/port's roadmap step 6): one compile in-process, memory to memory ([API](docs/LIBRARY.md)); `tcc101run --serve` keeps compilers running for a pool of them, with snapshots. Through the library the corpus gives the native build's result (the same 14 known differences); `tools/golden.py check`: 162 of 162 runs the same as TCC.EXE |
| Explain output | why each register was chosen, what was merged or removed, from 1.01's code generator ([format](docs/LIBRARY.md#explain-output)) |
| Permuter and in-process build | Exhume's `tools/tcc101.py`, `permute.py --compiler tcc101`, and `[toolchain] native = "tcc101"`: `../tcc`'s gate passes with its C sources compiled in-process ([details](docs/LIBRARY.md#in-an-exhume-project-tcc)) |

## Use

The checks need the Borland toolchain installed for `../tcc` (`toolchain/TC101`) and
Exhume's tracing emu2 (`sh ../../exhume/tools/setup-emu2-trace.sh`).

```sh
make                                            # build/replay (and generated/adapters.c)
python3 tools/record.py --all --max 200         # records/*.rec from TCC.EXE over the corpus
make check > build/check.txt                    # every function against its recorded calls
python3 tools/coverage.py                       # of those not reached: does TCC.EXE run them?
python3 tools/inject.py --variants 120          # calls made for those it never calls
make check
```

The native build needs only a C compiler and `make`; comparing it with TCC.EXE needs the
toolchain and emu2:

```sh
make native                                     # build/tcc
build/tcc -c -ml -O -I../tcc/toolchain/TC101/INCLUDE HELLO.C   # writes hello.obj, as TCC.EXE would
python3 tools/nativetest.py --jobs 10           # build/tcc against TCC.EXE over the corpus
python3 tools/nativetest.py --corpus-dir PROG   # with an outside program's sources (FILES.TSV)
```

`-I` says where Borland's headers are. Give it a path relative to the current directory, which is
drive C:'s root for the compiler ([docs/NATIVE.md](docs/NATIVE.md)); an absolute path of the host
is not found.

### What nativetest.py ends with

It depends on the programs it is given:

| Run | Steps identical |
|---|---|
| as installed | 673 of 673 |
| with GCC's and cfront's tests, which `../tcc/tools/fetch-testsuites.py` fetches | 1745 of 1759 |
| the same with `--lib`, which leaves out the one link step | 1744 of 1758 |
| with those tests and the outside program we had, not in this repository | 1773 of 1787 |

In the last three the 14 that differ are always the known differences
([docs/NATIVE.md](docs/NATIVE.md#known-differences)), and the exit status is 1. Any other name in
the list is a fault.

The library (docs/LIBRARY.md):

```sh
make lib shlib                                  # build/libtcc101.a, .so, build/tcc101run
make smoke                                      # build/tcc and the library agree
python3 tools/golden.py check                   # both against TCC.EXE's stored outputs
python3 tools/nativetest.py --lib --jobs 10     # the library against TCC.EXE over the corpus
```

`python3 tools/carrylist.py` lists bc20/port's translations by whether TCC.EXE's code and
source are 2.0's (the work queue of carrying).

`python3 tools/genheaders.py` and `python3 tools/genadapters.py protos` remake the headers
from `../tcc/src/include` and the sources; `python3 tools/genimage.py` remakes
`native/image.c` from TCC.EXE. Records hold memory of Borland's program, so `records/` is
never committed: make them from your own TCC.EXE.

## Documentation

- [docs/CHECKING.md](docs/CHECKING.md): recording and replaying calls, injected calls, the
  corpus, the planted-error control.
- [docs/NATIVE.md](docs/NATIVE.md): the native build, its switches, the stack model,
  decisions and known differences.
- [docs/LIBRARY.md](docs/LIBRARY.md): the C API, server mode, explain output, Python, the
  permuter and the in-process build.
- [docs/FROM-BC20.md](docs/FROM-BC20.md): what was carried from bc20/port, what changed for
  TCC.EXE, and what does not fit yet.
- bc20/port's [docs/TRANSLATING.md](../../bc20/port/docs/TRANSLATING.md) holds for the
  translations here too, with `../tcc/src` for `../bcc/src`.

## Licence

The translations (`src/`, and the generated data in `native/image.c`) derive from Borland's
copyrighted TCC.EXE (now Embarcadero), like `../tcc`, and are provided for study and
preservation with no rights claimed. The machine model, the platform layer, the harness
and the tools are project material under the MIT licence. See [../../NOTICE.md](../../NOTICE.md).
