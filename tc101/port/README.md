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
| Translation | 9 functions carried from bc20/port (rtl, codegen, expr, heap, output) |
| Checked call by call | 8 of the 9, every recorded call matching (1600 calls); HIGH_BIT_INDEX is never run by the corpus |
| Proof the check fails | 7 planted errors in 6 carried functions: 6 caught, 1 not, a sign difference no recorded call reaches ([docs/CHECKING.md](docs/CHECKING.md#the-check-can-fail)) |
| Native build, library | not started (bc20/port's `native/` is not carried yet); `native/image.c` is generated |

## Use

The checks need the Borland toolchain installed for `../tcc` (`toolchain/TC101`) and
Exhume's tracing emu2 (`sh ../../exhume/tools/setup-emu2-trace.sh`).

```sh
make                                            # build/replay (and generated/adapters.c)
python3 tools/record.py --all --max 200         # records/*.rec from TCC.EXE over the corpus
make check                                      # every function against its recorded calls
```

`python3 tools/genheaders.py` and `python3 tools/genadapters.py protos` remake the headers
from `../tcc/src/include` and the sources; `python3 tools/genimage.py` remakes
`native/image.c` from TCC.EXE. Records hold memory of Borland's program, so `records/` is
never committed: make them from your own TCC.EXE.

## Documentation

- [docs/CHECKING.md](docs/CHECKING.md): recording and replaying calls, the corpus, the
  planted-error control.
- [docs/FROM-BC20.md](docs/FROM-BC20.md): what was carried from bc20/port, what changed for
  TCC.EXE, and what does not fit yet.
- bc20/port's [docs/TRANSLATING.md](../../bc20/port/docs/TRANSLATING.md) holds for the
  translations here too, with `../tcc/src` for `../bcc/src`.

## Licence

The translations (`src/`, and the generated data in `native/image.c`) derive from Borland's
copyrighted TCC.EXE (now Embarcadero), like `../tcc`, and are provided for study and
preservation with no rights claimed. The machine model, the harness and the tools are
project material under the MIT licence. See [../../NOTICE.md](../../NOTICE.md).
