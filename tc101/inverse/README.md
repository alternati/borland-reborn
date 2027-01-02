# tc101/inverse: Turbo C++ 1.01 read backwards

Decompiling a program built with Turbo C++ 1.01 means finding C that TCC.EXE turns into the
given bytes. Exhume's `profiles/borland-tc101/compiler.md` collects what TCC does, learned
from outside by byte-matching. This folder checks those rules against TCC's own code
generator, recovered in [`../port`](../port/README.md), and goes the other way: from the machine
code back to C, proved by compiling it.

It reads TCC's source and calls its library, nothing else of this repository. It is experimental
and in progress.

## What there is

| | |
|---|---|
| The rules against the source | [docs/RULES.md](docs/RULES.md): 233 rules, 171 confirmed, 31 refined, 11 corrected, 20 out of scope; 19 new rules. `make check` compiles 143 probes for them |
| The inverse dictionary | [docs/DICTIONARY.md](docs/DICTIONARY.md): 220,000 fragments of C compiled for two option sets, lookup of bytes, and a cover of whole functions whose C is proved by compiling |
| The decompiler | [docs/DECOMPILER.md](docs/DECOMPILER.md): a whole function to a C file that compiles by itself, and an object with its data to one C file that compiles to the same object, when every function is exact. How far it gets is under Results there |
| One stage at a time | [stages/README.md](stages/README.md): the code generator's state before and after the choice of registers, as text; a compile that starts from one; what of it the machine code shows. `stages/decomp.py` goes from the bytes to a C with the same bytes through those states: `-ms`, `-mm`, `-mc` and `-ml`, with and without `-O`, `-N`, `-G`, `-Z` and `-k-`, with `int`, `char`, `long`, pointers, `switch`, structs by value and floating point; the huge model and bit-fields are not tried. It does one function; `stages/wholefile.py` puts together those of an object file, with their data, strings and `static`, in one C with the same object; it asks `tools/` for the functions that `decomp.py` does not do, and of files made at random and counted apart, 61 of 150 with floating point, it gives 89 of 100 with `-ms -O`, where `tools/whole.py` alone gives 42, and 48 of 50 with `-ml`, where it gives 33; of the 30 files of gzip and zlib, 25, where it gives 23. Of real programs, all with near calls: gzip, zlib and Yacc without three files, with `-ms -O`, 335 of 358 functions (89 of 99, 95 of 106, 151 of 153); most files of Lua, with `-mc`, 172 of 184; a game, Bumpy, with `-mc -G -O -N -Z`, 220 of 236; files of Lua and Yacc whose failures nobody has looked at, 95 of 101; of more than 200 instructions, 30 of 43 in the first three and 2 of 7 in the game; no wrong C. `tools/` gives more in gzip, zlib and Lua, and the two together more than either in gzip, zlib, Lua and the files not looked at (99 of 101). Generated functions come out better than real ones. Of those, none seen before, and written like programs, 291 of 300 with `-mc -G -O -N -Z`, 593 of 600 with `-ms`, 588 of 600 with `-ms -O`, and 192 of 200 that use `getc` and `putc` macros, or 91 of 100 with `-mc -G -O -N -Z`; with all forms mixed, of 200 to 600 instructions, 94 of 100 with `-ms` and 178 of 200 with `-ms -O`; with bytes, 283 of 300 with `-mc -G -O -N -Z`; with structs by value, 299 of 300 with `-ms`; 988 of 1000 generated functions of the thirteen kinds it was made with, and 584 of 600 of six others, none seen before; with `-O` 970, 579, and 387 of 400 of four kinds made for it; with `long`, 293 of 300 with `-ms` and 290 with `-ml`; the rest with `-ml`, 587 of 600; with a `switch`, 296 of 300, and 275 with `-O`; of some 200, 400 and 800 instructions, 98, 94 and 87 of 100; with `-ml -O`, 558 of 600; with `-mm` and `-mc`, 589 of 600; made only of far pointers and `long` in the forms that failed in real programs, 182 of 200 with `-ml` and 176 of 200 with `-ml -O`; with floating point, 291 of 300 with `-ms`, 266 with `-ms -O` and 192 of 200 with `-mc -O`, more than `tools/` in each |

## Use

```sh
make check                                   # every probe in tests/ (tools/rulecheck.py), and the stages
python3 tools/rulecheck.py P-015 P-100       # some of them; -v prints the compiler's messages
python3 tools/probe.py -o "-mc -G -O" T.C    # one file: each function's asm, bytes, explain

make dictionary                              # build/dict.sqlite (docs/DICTIONARY.md)
make dictcheck                               # a small one: round trip, cover of tests/dict/known.c
P=../../.venv/bin/python3
$P tools/lookup.py --optset bumpyz --hex "8b46fe 0346fc 8946fa"   # ?? for a fixup byte
$P tools/lookup.py --optset bumpyz --obj X.OBJ [--func _f]        # cover each function
$P tools/lookup.py --optset uw2 --src T.C                        # compile, then cover

$P tools/decompile.py --opts "-mc -G -O -Z" --obj X.OBJ [--func _f]   # whole functions to C
                                             # --strings LIST: where strings begin, if known
                                             # --constants LIST: "offset size" of 8087 numbers
$P tools/decompile.py ... --whole                                     # the object as one C file
make deccheck                                # the decompiler on hand-written functions
```

`tools/probe.py` disassembles with iced-x86 when it is installed; the checks need only
Python 3.11 or later. The dictionary's tools and the decompiler need iced-x86 (`DICTPY` in the
Makefile, by default this repository's `.venv`).

## Dependencies

- `TCC101_LIB`: the tc101 port's shared library (`../port`: `make shlib`), default
  `../port/build/libtcc101.so`. `TCC101_ROOT`, the installed
  Turbo C++ 1.01 that stands for `C:\` (for `<...>` headers), defaults to
  `tc101/tcc/toolchain/TC101` beside the library's port.
- TCC's source, for reading: `tc101/port/src` at commit 05b8df8
  ([old-commits.tsv](../../docs/old-commits.tsv)), which docs/RULES.md cites as file:line.

## Layout

- `docs/RULES.md`: each compiler.md rule with its status, mechanism and probe; new rules.
  `docs/DICTIONARY.md`: the inverse dictionary's design and numbers. `docs/DECOMPILER.md`: the
  decompiler's.
- `tests/*.toml`: the probes, as data ([tests/README.md](tests/README.md) has the format).
  `tests/dict/known.c`: functions the dictionary check covers. `tests/decompile/*.c`:
  hand-written functions for `make deccheck`.
- `tools/tcclib.py`: the ctypes binding of libtcc101. `tools/probe.py`: compile and take
  apart. `tools/rulecheck.py`: run the probes.
- `tools/grammar.toml`, `tools/gendict.py`: the fragments and the generator.
  `tools/dictlib.py`: OMF with fixup targets, the frame cut, the keys. `tools/lookup.py`:
  look up and cover. `tools/fit.py`: the target's constants and variables into the C found,
  and the joining of pieces. `tools/dictcheck.py`: `make dictcheck`.
- `tools/decompile.py`: a function to C, its proof and the search. Its passes: `tools/objview.py`
  (the object, the comparison), `tools/callwords.py` (the arguments of pascal calls),
  `tools/lift.py` (instructions to statements), `tools/shape.py` (control flow), `tools/cgen.py`
  (types, names and text), with `tools/headers.py` (what the library's headers say) and
  `tools/kinds.py` (which types TCC cannot tell apart).
  `tools/whole.py`: the functions of an object and its data as one C file, and
  the comparison of the two objects. `tools/deccheck.py`: `make deccheck`, with
  `tools/style.py` (one definition of each struct).
- `stages/`: the states of the code generator ([stages/README.md](stages/README.md)).
- `build/` (not in git): the generated dictionaries.
