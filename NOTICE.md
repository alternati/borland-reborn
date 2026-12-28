# Notice

Borland C++, Turbo C, Turbo Assembler and Turbo Linker are products of Borland International.
The rights to them now belong to Embarcadero Technologies. This project is not affiliated
with, endorsed by or supported by either company.

## What is in this repository

- **Recovered sources** (`*/src/`, `*/linkgroups/`, `*/reconstructed/` and the tables beside
  them): C and assembly sources reconstructed from the published binaries so that they
  rebuild those binaries byte for byte, together with the names, comments and documentation
  written while reading them, and the ports' translations of them (`bc20/port/src/`,
  `tc101/port/src/` and the headers declaring them). They are derived from Borland's copyrighted programs. They are
  provided for study, preservation and interoperability research. **No rights in them are
  claimed or granted.** The MIT licence in `LICENSE` does not apply to them.
- **Data from BCC.EXE for the native port** (`bc20/port/native/image.c`): the initial data,
  the inline assembler's tables and the message texts of Borland C++ 2.0's `BCC.EXE`,
  generated from the program by `bc20/port/tools/genimage.py`, because the native compiler
  cannot run without them; the port's release binaries contain them too. Like the recovered
  sources, they are derived from Borland's program and no rights in them are claimed or
  granted.
- **Data from TCC.EXE for the native port** (`tc101/port/native/image.c`): the same for Turbo
  C++ 1.01's `TCC.EXE`: initial data, tables and message texts, generated from the program by
  `tc101/port/tools/genimage.py`. No rights in them are claimed or granted.
- **Measurements of TCC.EXE** (`tc101/port/native/stack_table.c`, the stack each of its functions
  uses; `tc101/port/generated/adapters.c`, which holds their addresses): tables made by the
  port's tools from the program and from its runs. They hold none of its code.
- **Compiler output kept as a reference** (`tc101/port/tests/golden/`): what `TCC.EXE` writes,
  object files and messages, for sources of `tc101/tcc`, compiled with `-c` and so without any
  library code. They derive from Borland's program as those sources do.
- **A patch to emu2** (`tc101/tcc/tools/emu2-code.patch`): a change to
  [emu2](https://github.com/dmsc/emu2), the DOS emulator, which is not included here. The patch
  is GPL-2.0 like emu2; the MIT licence in `LICENSE` does not apply to it.
- **Project material** (`scripts/`, the build tools, `tc101/inverse/`, `docs/`, the READMEs and the findings):
  written for this project and licensed under the MIT licence in `LICENSE`.

## What is not in this repository

No Borland program, library, header or disk image is included, and apart from the data
above, nothing generated from them is committed (the port's call recordings, for example,
are made locally and never committed). To rebuild, you need your own copies of the original
programs. The setup guide names the WinWorld downloads used ([docs/SETUP.md](docs/SETUP.md)),
and the setup scripts check their SHA-256 hashes before anything is built.

If you hold rights in this material and have a concern, please open an issue or contact the
maintainer; it will be answered promptly.
