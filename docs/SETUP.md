# Setting up and rebuilding

This guide takes you from a fresh clone to a rebuilt `BCC.EXE` that is byte-identical to
Borland's. Expect about 20 minutes, most of it the DOS emulator assembling and compiling.
For Turbo C++ 1.01 follow sections 1 to 4, and then
[rebuild TCC.EXE](#turbo-c-101-rebuild-tccexe) or build
[the native compiler and the decompiler](#turbo-c-101-the-native-compiler-and-the-decompiler).

## 1. What you need

| Tool | Why | Install |
|---|---|---|
| Python 3.11 or later | build tools, checks | python.org, or your package manager; on Debian and Ubuntu `python3-venv` too |
| Node.js 20 or later (Ubuntu 24.04's 18.19 worked too, with warnings from npm) | drives the DOS emulator | nodejs.org, `brew install node`, `apt install nodejs` |
| DOSBox-X | runs Borland's DOS compiler, assembler and linker | `brew install --cask dosbox-x`, `apt install dosbox-x`, dosbox-x.com |
| 7-Zip | unpacks the WinWorld archives | `brew install p7zip`, `apt install p7zip-full` |
| mtools | reads files off the floppy images | `brew install mtools`, `apt install mtools` |
| unzip | unpacks Borland's disk archives | usually preinstalled |

Tested on macOS (Apple silicon) and Linux. Windows users can use WSL. On Ubuntu 24.04 this installs
all of it, with what Turbo C++ 1.01's native compiler needs too:

```sh
sudo apt update
sudo apt install git python3-venv nodejs dosbox-x p7zip-full mtools unzip build-essential
```

## 2. Get the code

```sh
git clone --recurse-submodules https://github.com/alternati/borland-reborn
cd borland-reborn
python3 -m venv .venv
.venv/bin/pip install -r exhume/tools/requirements.txt
```

`exhume/` is the [Exhume](https://github.com/abedegno/Exhume) toolkit, in
[a fork](https://github.com/alternati/Exhume) that knows Turbo C++ 1.01, pinned as a git
submodule. If you cloned without `--recurse-submodules`, run `git submodule update --init`.

## 3. Download the original Borland programs

`BCC.EXE` needs the first two of these Borland products; Turbo C++ 1.01's `TCC.EXE` needs the
three. None is included in this repository (see
[NOTICE.md](../NOTICE.md)). All are on [WinWorld](https://winworldpc.com), which preserves
historic software:

| Product | WinWorld page | Download to pick | Size |
|---|---|---|---|
| Borland C++ 2.0 (DOS) | [winworldpc.com/product/borland-c/20](https://winworldpc.com/product/borland-c/20) | **Borland CPP 2.0 (1991) (3.5-720k)**: eleven 3.5" 720 KB floppy images | 12 MB |
| Borland Turbo C 2.01 | [winworldpc.com/product/borland-turbo-c/2x](https://winworldpc.com/product/borland-turbo-c/2x) | **Borland Turbo C 2.01 (1989) (3.5-720k)**: three 3.5" 720 KB floppy images | 3 MB |
| Borland Turbo C++ 1.01 (only for `tc101/` and the utilities: `bc20/touch`) | [winworldpc.com/product/turbo-c/1x](https://winworldpc.com/product/turbo-c/1x) | **Borland Turbo C++ 1.01 (3.5)**: four 3.5" 720 KB floppy images | 3 MB |

Pick exactly these sets. Other disk sets of the same products exist, and a different release
(even a 5.25" set) may contain different files. The setup script checks every file it
installs against [scripts/toolchain-manifest.sha256](../scripts/toolchain-manifest.sha256),
so a wrong set is caught at once. WinWorld gives the Turbo C 2.01 set's SHA-1 as
`38be5268aed873fbecea89843c79553ae77f19da`. Each download has several servers: if one answers with
an error, use another.

Borland C++ 2.0 provides the compiler `BCC.EXE` that is rebuilt, and the Borland C++ 2.0
compiler, TASM 2.51 and TLINK 4.0 that rebuild it. Turbo C 2.01 compiled 29 of BCC.EXE's
run-time library modules, so they are recompiled with it. Borland built the Borland C++ 2.0
utilities (TOUCH and the others) with Turbo C++ 1.01, so their directories need that too.

## 4. Install the toolchains

```sh
python3 scripts/setup-toolchains.py \
    --bc20  ~/Downloads/"Borland CPP 2.0 (1991) (3.5-720k).7z" \
    --tc201 ~/Downloads/"Borland Turbo C 2.01 (1989) (3.5-720k).7z" \
    --tc101 ~/Downloads/"Borland Turbo C++ 1.01 (3.5).7z"
```

This unpacks the floppy images into `toolchains/BC20`, `toolchains/TC201` and
`toolchains/TC101` (git ignores all three). `--tc101` is optional, and each product can be
installed in a run of its own. It also installs the sources of Borland's example programs and container class
library, which the modding build's tests compile. It verifies every installed file against the manifest, then links each version's
`toolchain/` folder to them. No DOS installer is run. The command-line tools are in an
archive that Borland's installer splits across disks 3 and 8; the script joins the two parts.
You can also pass folders that hold the extracted `.IMG` files.

## 5. Generate the link inputs

```sh
cd bc20/bcc
../../.venv/bin/python scripts/prepare.py
```

The exact link needs some inputs that cannot be committed, because they are derived from
Borland's program. This step makes them on your machine from your own verified `BCC.EXE`:

- `memory_blocks/`: the original's resident code as DOS loads it;
- `groupobj/`: the link-group sources assembled with TASM;
- `linktest/`: small objects used to read TLINK's behaviour.

It takes about 10 minutes and checks every object it makes.

## 6. Build and verify everything

```sh
../../.venv/bin/python ../../exhume/tools/gate.py check --all
```

The gate:

1. compiles all 298 sources in DOS with the original compiler and assembler;
2. compares every function with the original executable, byte for byte (`match`);
3. checks what that comparison cannot see: every relocation target, public name, data and
   BSS layout (`verify`);
4. rebuilds the symbol table from scratch and checks it equals the committed `symbols.tsv`;
5. links the whole program with TLINK and compares the result with Borland's `BCC.EXE`.

A run ends with:

```
pass  match + verify             298/298 sources
pass  symbols.tsv from scratch   2630 names
pass  exact link                 byte-identical to the original

CHECK PASSED
```

The rebuilt executable is `build-source/SOURCELINK/run/BCC.EXE`. To see how two executables
differ, run `../../exhume/tools/exediff.py FILE --original toolchain/BC20/BIN/BCC.EXE`.

## Building with changes

The exact link fixes every address, so it only proves the sources. To change them, use the
modding build, which lets TLINK lay the program out:

```sh
sh ../../exhume/tools/setup-emu2.sh                      # once: the DOS emulator the comparison uses
../../.venv/bin/python tools/modlink.py                  # build-source/MODLINK/run/BCC.EXE
../../.venv/bin/python tools/fetch-testsuites.py         # once, optional: GCC's and cfront's tests (git)
../../.venv/bin/python tools/modtest.py                  # 1836 compiles, compared with Borland's BCC.EXE
sh ../../exhume/tools/setup-emu2-trace.sh                # once, optional: the tracing emu2
../../.venv/bin/python tools/modtrace.py                 # which data words are pointers, which code runs
../../.venv/bin/python tools/modedits.py                 # new files and edited context sources, tested
cp -R src ../my-src                                   # edit the copy, then:
../../.venv/bin/python tools/modlink.py --src ../my-src --out build-source/MYBUILD
```

It needs the objects that `gate.py check` compiles. [bc20/bcc/docs/MODDING.md](../bc20/bcc/docs/MODDING.md)
explains how it works, how it is checked and what cannot be changed yet.

## Turbo C++ 1.01: rebuild TCC.EXE

Sections 1 to 4 are all it needs, with the three products of section 4 installed. Section 5 is only for
`BCC.EXE`. From the root of the repository:

```sh
cd tc101/tcc
../../.venv/bin/python ../../exhume/tools/gate.py --config exhume.toml check --all
```

It compiles the 282 sources, compares them and links them as section 6 says, in a few minutes, and
ends with:

```
pass  match + verify             282/282 sources
pass  symbols.tsv from scratch   2413 names
pass  exact link                 byte-identical to the original
pass  modding build = exact      byte-identical

CHECK PASSED
```

The rebuilt program is `build-source/LINK/run/TCC.EXE`, and Borland's is `toolchain/TC101/BIN/TCC.EXE`.
To change the compiler, its modding build is an option of the linker script. In the same directory:

```sh
sh ../../exhume/tools/setup-emu2.sh                      # once: the DOS emulator the comparison uses
sh ../../exhume/tools/setup-emu2-trace.sh                # once, for modtrace.py: the tracing emu2
../../.venv/bin/python tools/link.py --mod               # the modding build
../../.venv/bin/python tools/fetch-testsuites.py         # once, optional: GCC's and cfront's tests (git)
../../.venv/bin/python tools/modtest.py                  # 1759 compiles, compared with Borland's TCC.EXE
../../.venv/bin/python tools/modtrace.py                 # which data words are pointers, which code runs
../../.venv/bin/python tools/modedits.py                 # new files and edited context sources, tested
cp -R src ../my-src                                   # edit the copy, then:
../../.venv/bin/python tools/link.py --mod --src ../my-src --out build-source/MYBUILD
```

[tc101/tcc/README.md](../tc101/tcc/README.md),
"The modding build", and [tc101/tcc/docs/LAYOUT.md](../tc101/tcc/docs/LAYOUT.md) explain it.

## Turbo C++ 1.01: the native compiler and the decompiler

`tc101/port` builds with GNU make and a C compiler (`apt install build-essential`; Xcode's command
line tools), without Borland's programs, and checks itself against the outputs of TCC.EXE it keeps.
From the root of the repository:

```sh
make -C tc101/port native lib shlib                   # build/tcc, libtcc101
python3 tc101/port/tools/golden.py check              # against TCC.EXE's stored outputs
```

`tc101/inverse` uses that library and the `.venv` of section 2. Its checks compile C that includes
Turbo C++'s headers, so they need the toolchain of section 4 (`--tc101`):

```sh
cd tc101/inverse
make check                                            # what TCC does, rule by rule
make deccheck                                         # the decompiler, and planted faults (2 to 5 minutes)
../../.venv/bin/python tools/decompile.py --opts "-ms -G -O" --src tests/dict/known.c
```

The last one compiles a file and decompiles the object, without looking at its source. For an object
of your own give `--obj X.OBJ` and the options it was compiled with. EXACT beside a function means
that its C compiles to the same bytes, with each address pointing to the same thing; not that it is
the author's text. NEAR and INCOMPLETE say what is missing
([DECOMPILER.md](../tc101/inverse/docs/DECOMPILER.md)).

## The preprocessor, CPP.EXE

`bc20/cpp/` rebuilds Borland C++ 2.0's standalone preprocessor with the same toolchains:

```sh
cd ../../bc20/cpp
../../.venv/bin/python scripts/prepare.py                # its data modules, from your own CPP.EXE
../../.venv/bin/python ../../exhume/tools/gate.py check --all
sh tools/runcheck.sh                                  # needs emu2 (see above)
```

The link is byte-identical to CPP.EXE. One link step restores the original order of one
object's fixups, which no source given to Borland's tools reproduces; it is explained in
[bc20/cpp/docs/FINDINGS.md](../bc20/cpp/docs/FINDINGS.md).

## Working on one file

```sh
../../.venv/bin/python ../../exhume/tools/match.py src/codegen/SWITCH.C    # compile and compare one source
../../.venv/bin/python ../../exhume/tools/verify.py src/codegen/SWITCH.C   # check its relocations and names
../../.venv/bin/python ../../exhume/tools/gate.py check --fast             # every changed source, no link
```

Each source starts with its build lines: `/* target: */` names the piece of BCC.EXE it
rebuilds, `/* opts: */` gives the compiler switches, and `/* compiler: TC201 */` marks the
Turbo C modules. These lines must stay within the first 4,000 bytes of the file.

## Troubleshooting

- **`setup-toolchains: these files do not match the manifest`**: a different release or a
  damaged download. Use the exact sets named above.
- **`node is needed` / DOS runs fail**: check `node --version` and that `dosbox-x` is on your
  PATH. The emulator can be chosen with `EXHUME_DOS` (see Exhume's documentation).
- **A source no longer matches after an edit**: run `match.py SRC --dis FUNCTION` for an
  instruction diff. The code shapes that look odd in the sources are kept for the byte match;
  their comments say so (`match:` notes).
