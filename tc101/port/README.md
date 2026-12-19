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
| Translation | 973 functions carried from bc20/port in 14 subsystems: every one whose TCC.EXE code is BCC.EXE's (`../tcc/map/carry.tsv`: same), whether 1.01's source is 2.0's (237), the same but for names and constants (87) or says the same in other statements (61, stage 10c; `tools/carrylist.py`); and 254 whose code is similar (stage 10c part 2): code ratio 0.95 or more with the source the same (32) or the same but for names and constants (106), and ratio 0.8 to 0.95 with the source the same (116); plus COPY_TO_END, a static the recordings needed; and 231 more similar ones (stage 10c part 3): the source the same but for names and constants (161) or the same (30) at the lower code ratios, and those of heap, inlasm, preproc, diag and lexer whose statements differ (40); and 100 more (stage 10c part 4): 10 that part 3 set aside, once the recorder, the generated adapters and the replay's stack mapping were fixed for them, and 90 of output (38), driver (21) and types (31, all); and 118 more (stage 10c part 5): expr's 74 similar ones (all) and 34 of parser's 64, with 10 statics and rowless functions they reach; and 117 more (stage 10c part 6), written from 1.01's source with bc20/port's C beside it: parser's last 30 (15 of them large rewrites), driver 9, inlasm 2, diag 1, lexer 1 and 51 of cpp, with 23 statics, 1208 in all. 5 of stage 10c's needed a change in the C for 1.01, 2 a change in the recorder; part 2 follows 1.01's record sizes, field names, numbering and DGROUP addresses where they differ from 2.0's, and gives 3 more statics recorder offsets ([docs/FROM-BC20.md](docs/FROM-BC20.md#translations)) |
| Checked call by call | 1173 functions, every recorded call matching (187907 calls): 1124 reached by the corpus, 49 only by injected calls (`tools/inject.py`); PARSE_ERROR_DIRECTIVE has no record; 3 TASM routines with no C declaration are checked inside their callers |
| Proof the check fails | 54 planted errors: 46 caught, 8 not, a sign difference, a bound no recorded call reaches, two stage 10c part 4 cases and one of part 5 (BCC.EXE's address of the real 1.0) the records do not cover, and three of part 6 (two that change nothing TCC.EXE could see, one on an error path no call takes); stage 10c part 2's six each put back a 2.0 value 1.01 changed, or a plain slip ([docs/CHECKING.md](docs/CHECKING.md#the-check-can-fail)) |
| Native build, library | not started (bc20/port's `native/` is not carried yet); `native/image.c` is generated |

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

`python3 tools/carrylist.py` lists bc20/port's translations by whether TCC.EXE's code and
source are 2.0's (the work queue of carrying).

`python3 tools/genheaders.py` and `python3 tools/genadapters.py protos` remake the headers
from `../tcc/src/include` and the sources; `python3 tools/genimage.py` remakes
`native/image.c` from TCC.EXE. Records hold memory of Borland's program, so `records/` is
never committed: make them from your own TCC.EXE.

## Documentation

- [docs/CHECKING.md](docs/CHECKING.md): recording and replaying calls, injected calls, the
  corpus, the planted-error control.
- [docs/FROM-BC20.md](docs/FROM-BC20.md): what was carried from bc20/port, what changed for
  TCC.EXE, and what does not fit yet.
- bc20/port's [docs/TRANSLATING.md](../../bc20/port/docs/TRANSLATING.md) holds for the
  translations here too, with `../tcc/src` for `../bcc/src`.

## Licence

The translations (`src/`, and the generated data in `native/image.c`) derive from Borland's
copyrighted TCC.EXE (now Embarcadero), like `../tcc`, and are provided for study and
preservation with no rights claimed. The machine model, the harness and the tools are
project material under the MIT licence. See [../../NOTICE.md](../../NOTICE.md).
