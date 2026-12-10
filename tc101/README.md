# tc101: Turbo C++ 1.01, as source

Work in progress: Borland Turbo C++ 1.01 (1990), recovered from its executables by the same
method as [`bc20/`](../bc20/) (see [../docs/HOW-IT-WORKS.md](../docs/HOW-IT-WORKS.md)), so that
the recovered sources rebuild each program byte for byte.

| Directory | Program | Status |
|---|---|---|
| [`tcc/`](tcc/) | `TCC.EXE`, the command-line compiler (465,680 bytes) | compiler proved (Turbo C++ 1.01 itself); 3 sources carried |

The toolchains are the ones `bc20/` uses, installed by
[`../scripts/setup-toolchains.py`](../scripts/setup-toolchains.py) with `--tc101`, `--tc201` and
`--bc20` ([../docs/SETUP.md](../docs/SETUP.md)).

## Approach

Borland C++ 2.0's `BCC.EXE` is the next release of the same compiler: same VROOMM overlay
structure, same linker marker. `bc20/bcc` is already matched byte for byte, so this tree is built
by carrying it back one release (Exhume's `skills/carry-forward`): find each of BCC.EXE's
functions in TCC.EXE with addresses masked, carry the map, rebuild what did not change and match
what did.
