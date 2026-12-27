# tc101: Turbo C++ 1.01, as source

Borland Turbo C++ 1.01 (1990), recovered from its executables by the same
method as [`bc20/`](../bc20/) (see [../docs/HOW-IT-WORKS.md](../docs/HOW-IT-WORKS.md)), so that
the recovered sources rebuild each program byte for byte.

| Directory | Program | Status |
|---|---|---|
| [`tcc/`](tcc/) | `TCC.EXE`, the command-line compiler (465,680 bytes) | every source matched; the link is byte-identical |
| [`port/`](port/) | the same compiler as a native program and a library, `libtcc101` | works; its known differences are in [port/docs](port/docs/) |
| [`inverse/`](inverse/) | a decompiler of programs built with it, which proves its C by compiling it with `libtcc101` | experimental, in progress |

The toolchains are the ones `bc20/` uses, installed by
[`../scripts/setup-toolchains.py`](../scripts/setup-toolchains.py) with `--tc101`, `--tc201` and
`--bc20` ([../docs/SETUP.md](../docs/SETUP.md)).

Commits that the notes cite by an older hash are in [../docs/old-commits.tsv](../docs/old-commits.tsv).

## Approach

Borland C++ 2.0's `BCC.EXE` is the next release of the same compiler: same VROOMM overlay
structure, same linker marker. `bc20/bcc` is already matched byte for byte, so this tree is built
by carrying it back one release (Exhume's `skills/carry-forward`): find each of BCC.EXE's
functions in TCC.EXE with addresses masked, carry the map, rebuild what did not change and match
what did.
