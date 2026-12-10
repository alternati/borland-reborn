# The toolchain that built TCC.EXE

What compiled Turbo C++ 1.01's TCC.EXE, proved by compiling bc20/bcc's matched sources and
comparing with TCC.EXE byte for byte (Exhume `skills/fingerprint-toolchain`, steps 6-7).
Experiments of 2026-12-10. Every "MATCH" below was printed by `exhume/tools/match.py`, which
masks the bytes fixups write (addresses of globals, call targets, segment values).

## Result

- **The compiler is Turbo C++ 1.01's own TCC.EXE**, Pascal calling convention, medium model:
  `-mm -G -O -Z -p`, with `-Y` in overlaid files, file by file as in bc20/bcc. Compiled
  unchanged, bc20/bcc's sources give TCC.EXE's code shapes under it and not under Borland C++
  2.0's BCC: the byte read-modify-write `mov al,es:[x]; or al,n; mov es:[x],al` where BCC
  writes `or byte ptr es:[x],n` (README, "Another code generator").
- **The run-time library modules are Turbo C 2.01's**, as in BCC.EXE (all 36 functions match
  under Turbo C 2.01's TCC).
- **The heap manager (seg002) was compiled by Turbo C 2.01** (its `sub sp,2` frames), not by
  either C++ compiler: four of its files match only under Turbo C 2.01.
- The linker is Borland C++ 2.0's TLINK 4.0 (marker `FB 30`, README).

## Set-up

[exhume.toml](../exhume.toml) uses the borland-bc20 profile (its Pascal names, no underscore,
fit both compilers). Three compilers can be named per source with `/* compiler: NAME */`:
`TC101` (toolchains/TC101/BIN/TCC.EXE), `BC20` (BCC.EXE, also the default when a source names
none) and `TC201` (Turbo C 2.01). Turbo C++ 1.01 has no TASM here; a source with inline
assembly (TCC restarts the compile through TASM, with or without `-B`) borrows BC 2.0's TASM
2.51, as bc20/bcc's TC201 entry does.

- **DGROUP** is paragraph 0x09D9: segment-table entry 179 (data, file 0xA990, 0x9E70 bytes),
  also the MZ header's SS (SS:SP 09D9:9E70). TCC.EXE has no C0 copyright string to anchor on,
  so it was checked with a string the code references: the banner "Turbo C++  Version 1.01
  Copyright (c) 1990 Borland International" is at file 0xA9B2 = 0xC00 + 0x09D9 * 16 + 0x22, and
  main (seg001, RMAIN13C, file 0x10ED) passes it as `mov ax,22h; push ax; call far` to the
  print routine.
- **Target tables** come from [map/carry.tsv](../map/carry.tsv):
  `python3 tools/carrytargets.py BCCTARGET...` writes `targets/<tcc_segment>_<module>.tsv`
  (base = file offset in TCC.EXE of the module's first paired function, org its
  segment-relative offset, rows for `same` and `similar` functions; the listing column carries
  the survey's status). Rows the survey aligned (`similar`) have approximate boundaries, so a
  function can show a size difference that is the table's, not the compiler's.
- **Sources**: `python3 tools/carrysrc.py BC20SRC OUT --compiler NAME --opts "..."` copies a
  bc20/bcc source, rewrites its target line to the TCC target and sets its compiler and opts
  lines, keeping CR LF. The headers are bc20/bcc's own (`include` in exhume.toml).
- **match.py needs no change for TCC.EXE**: it reads the EXE's bytes at the table's file offset
  and masks with the object's own fixups, never the EXE's, so TCC's overlay fixup words (flag 4,
  tools/carrysurvey.py) do not enter. verify.py, which reads the EXE's overlay fixups and stub
  tables, has not been tried on TCC.EXE.
- The DOS: emu2 and DOSBox-X give the same verdicts on the same sources (EXPRPOOL.C and
  STMTBLK.C under both compilers); the objects differ only outside the code (time stamps).

```sh
cd tc101/tcc     # ln -s ../../toolchains toolchain, if setup-toolchains.py has not made it
../../.venv/bin/python tools/carrytargets.py ovr160_C82UNIT CODE_6_RFILEIO ovr058_C77UNIT
EXHUME_DOS=emu2 ../../.venv/bin/python ../../exhume/tools/match.py src/output/SRCSEGS.C
```

Three carried sources are kept as the proof, all `/* compiler: TC101 */`:
[src/output/SRCSEGS.C](../src/output/SRCSEGS.C) (`-mm -G -O -Z -p -Y`, 4/4 MATCH, whole
segment ovr157), [src/rtl/RFILEIO.C](../src/rtl/RFILEIO.C) (`-mm -G -O -Z -p`, 5/5, whole
ovr140) and [src/codegen/STMTBLK.C](../src/codegen/STMTBLK.C) (`-mm -G -O -Z -p -Y`, 18 of 24,
eight of them `similar` rows that BCC does not match).

## Experiment 1: every carried source under both C++ compilers

Every bc20/bcc C source whose module the survey pairs with one TCC segment was compiled
unchanged, with its own opts line, under BCC 2.0 and under TCC 1.01 (about 200 files; seven
could not be built by the tools here: DIAGFMT, USAGE, RCTRL23, REXIT09F, RDRV388, RMAIN13C and
RINIT need bc20/bcc's compile-context helpers). Functions matched byte for byte:

| Functions (BC 2.0-built modules) | BCC 2.0 | TCC 1.01 |
|---|---|---|
| matched, all | 191 | **233** |
| matched by this compiler only | 2 | **44** |
| survey `same` rows matched | 163 | 167 |
| survey `similar` rows matched | 28 | **66** |

No function that BCC matches is lost under TCC 1.01 except two, and both are explained:

- `ADD_JUMP` (BLKLAYOT.C, ovr150): the source says `value &= 0xFDFF;`. BCC compiles that and
  `value &= ~0x200;` alike (`and si,0FDFFh`); TCC 1.01 compiles the hex spelling as load, AND,
  store through AX (an unsigned constant: profiles/borland-tc101/compiler.md, "`&=` with a large
  constant"). With `~0x200` it is MATCH under both. The original said `~0x200`.
- `ALLOCATE_OWNER_TAG` (HPOWNTAG.C) is in seg002, the heap manager, built by another compiler
  (below).

The 44 TCC-only matches are of the kind the survey reported: byte read-modify-writes
(`SWAP_OPERANDS`, `IS_NAMED_OBJECT_EXPR`, eleven STMTBLK.C/CPPCTOR.C node builders and more) and
one-byte differences in inline-assembly files (DIAG.C, CPPSCOPE.C). Modules the survey called
whole `same` (TLOOK, STRLIT, TCHECK, TCALL, SRCSEGS, OOMHAND, RSTRICMP, RFILEIO, RPUTS, RSTRLOW,
BANKINIT) match as whole segments under both compilers: their code has none of the shapes that
tell the two apart.

## Experiment 2: the byte read-modify-write

`DECLARE_RUNTIME_SYMBOL` (STORAGE.C, ovr054) has four byte read-modify-writes on `[es:si+6]`.
TCC.EXE has `mov al,[es:si+6]; or al,4; mov [es:si+6],al`. Compiled unchanged:

- TCC 1.01, `-mm -G -O -Z -p -Y -rd`: the same three instructions, all four times.
- BCC 2.0, the same opts: `or byte [es:si+6],4`, all four times; and with each switch changed
  one at a time (`-Z-`, `-O-`, `-G-`, `-r-`, `-k-`, `-d`, `-1`, `-1-`) never the TCC shape.

So the shape is the compiler's, not a switch's. The function is still not a MATCH under TCC
1.01 (one extra register variable and two struct offsets, see "What still differs").

## Experiment 3: the switches, one at a time under TCC 1.01

Each switch was added to a file's opts and the functions counted (STMTBLK.C 24 functions,
EXPRPOOL.C 14, STORAGE.C 25; base opts from bc20/bcc):

| Change | STMTBLK | EXPRPOOL | STORAGE | So |
|---|---|---|---|---|
| none | 18 | 5 | 13 | |
| `-Z-` | 17 | 3 | 13 | `-Z` proved |
| `-O-` | 11 | 1 | 1 | `-O` proved |
| `-r-` | 9 | 1 | 9 | register variables on (default) |
| `-1` | 11 | 2 | 12 | no 186 instructions |
| `-G`, `-G-`, `-k-`, `-d`, `-a` | 18 | 5 | 13 | no effect here |

- `-G` is proved by RFILEIO.C: 5/5 with `-G`, 3/5 with `-G-` or without. TLOOK, STRLIT and
  RSTRICMP match with or without it, as bc20/bcc's opts lines allow.
- `-Y` is proved by `C0RELINK` (EXTDECL.C, ovr053; made public for the test): MATCH with `-Y`;
  without it the `inc bp` of the overlay frame is missing. Most functions do not show it (a
  plain `push bp; mov bp,sp`), so STMTBLK, SRCSEGS and CODEPASS match with or without `-Y`.
- `-p` is needed for the names: every public is Pascal (upper case, no underscore).

## Experiment 4: seg002, the heap manager

TCC.EXE's seg002 has 2-byte frames as `sub sp,2` (17 functions); everywhere else, in TCC.EXE
and BCC.EXE, they are `dec sp; dec sp`. `RNEWNODE` (RNEWNODE.C, `-mm -G -O -Z -p -r-`, made
public for the test) gives `dec sp; dec sp` under both C++ compilers with any of `-G-`, `-O-`,
`-Z-`, and MATCH under Turbo C 2.01's TCC. Then all of bc20/bcc's seg002 sources under Turbo C
2.01: RNEWNODE.C, RHSETCUR.C, HPRESIZH.C and HPSWPDIS.C match only under it (whole files), and
RNOOPS, HPRELCB, HPCOPYD, HPDOSCLS and HPDOSDEL match under it as under BCC. Turbo C 2.01 needs
CR LF headers and its syntax, so that run used a scratch copy of the headers with CR LF and
another build directory; 21 of the 60 heap sources stop with "Conflicting type modifiers"
(syntax Turbo C 2.01 does not take) and were not compared.

## The run-time library

The 36 functions of the modules bc20/bcc builds with Turbo C 2.01 (RSCPY, RATOL, RFNSPLIT,
DVPRINTF and the rest): 36 MATCH under Turbo C 2.01, 17 under either C++ compiler.

## What still differs, and why it is the source

The functions TCC 1.01 does not match differ in what the source says, not in how it is
compiled:

- **Register parameters.** `SET_STORAGE_ARG_COUNT` and `SET_STORAGE_SEGMENT` (STORAGE.C) put
  their second parameter in DI because the BC 2.0 source declares it `register`; TCC.EXE reads
  it from the stack. Without that `register` both are MATCH, under TCC 1.01 and BCC alike.
  `FPU_STORE_NODE_6C` (SAVEREGS.C) copies its parameter into a register variable that TCC.EXE
  does not have.
- **Structure layouts.** Field offsets differ by one or two bytes (`[es:si+0Fh]` against
  `+0Eh`, `+12h` against `+11h`, `+0Dh` against `+0Bh` in `TYPE_ATTR_BYTE_0B`): TCC 1.01's
  records are laid out differently from 2.0's.
- **Message numbers.** `EMIT_FLOAT_CONSTANT` pushes 89h and 8Ah where 2.0 pushes 8Ah and 8Bh.
- **Table boundaries.** Many `similar` rows' sizes are the survey's alignment, not functions.

So no pre-release compiler is needed to explain anything seen so far.

## `-a`: word alignment, probably in every file

JUMPOPT.C (merged) needs `-a`, which bc20/bcc's sources do not have: the switch table in
RESOLVE_JUMP_TARGETS follows a pad byte, and IS_BLOCK_EMPTY indexes 0x14-byte records with a
long at +4 where 2.0 has 0x13 and +3, from the same struct declaration. So some of the "field
offsets one or two bytes off" below may be alignment, not a changed structure.

A sweep compiled every BC20-origin bc20/bcc source (199 that carry to one TCC segment) under
TCC 1.01 with its own opts and again with `-a` added (2026-12-10):

| | without `-a` | with `-a` |
|---|---|---|
| functions matched | 233 | 241 |
| whole segments matched | 36 | 36 |

Five sources gain functions with `-a` (CDECLR.C 0 to 3, SEGNAMES.C 1 to 3, BASECONV.C, DIAG.C,
OPPREC.C), none loses one. That fits `-a` for the whole program, but most code does not depend
on alignment, so it is not proved for every file; sources carried from now on start with `-a`
added, and a file whose bytes refuse it says so.

## The `-a` jump-table pad

With `-a`, TCC 1.01 may put one `00` byte between a function's code and its switch jump
tables (JUMPOPT.C, FLOWBLK.C and EXPRMAKE.C need it). It does not align the tables: they end
up at odd offsets as often as even. From five probe functions and checked on TCC.EXE's
TREE_HAS_SIDE_EFFECTS and RETYPE_EXPR_TREE (EXPRMAKE.C): the pad appears when the table's final
offset, plus 1 for each short `jmp` and 3 for each short conditional jump before it (a
`jcc +3; jmp near` pair counting 0), is odd; that is, the pad is decided on the offsets before
jumps are shortened. It predicts no pad in CONVERT_EXPRESSION_TYPE, where TCC.EXE has one, so
1.01's source of that function differs in a way that leaves the final instructions the same
(a `jne +2; jmp short` at +0x6B9 looks like a long jump shortened afterwards). Not yet tested
beyond these functions; not in Exhume's compiler.md.

## Checked again

The three kept sources were rebuilt from a clean shell (emu2): SRCSEGS.C 377/377 bytes and
RFILEIO.C 343/343 bytes, whole segments, STMTBLK.C as above. Negative control: SRCSEGS.C
compiled with BC20 instead also matches its whole segment, so those files prove the switches
and the tables, not the compiler. The compiler is told apart by EXPRPOOL.C and CONSTFLD.C,
carried unchanged and compiled under each:

| Function | TCC 1.01 | BCC 2.0 |
|---|---|---|
| `SWAP_OPERANDS` | MATCH | 26 bytes differ |
| `IS_NAMED_OBJECT_EXPR` | MATCH | 184 bytes differ |
| `LOG2_POWER_OF_TWO` | MATCH | 8 bytes differ |
| EXPRPOOL.C, whole file | 422 bytes matched | 175 bytes matched |

## Doubts

- The compiler is TCC 1.01 or a build of it with the same code generation; one release's
  internal builds cannot be told apart by code that matches under the shipped one.
- `-G`, `-Y` and `-Z` vary per file in bc20/bcc (TLOOK, STRLIT, OOMHAND use `-G-`); that is
  taken over unchanged, and only the files above test it.
- The seg002 attribution rests on four files. `HPRING.C` matches 2/2 under BCC (the run under
  TCC 1.01 was not made) but 1/2 under Turbo C 2.01, so the heap manager may be mixed, as it is
  in BCC.EXE.
- Inline assembly under TCC 1.01 was assembled by TASM 2.51, not the TASM of 1990;
  `ALLOCATE_OWNER_TAG` (seg002) comes out `mov dx,offset` where TCC.EXE has `lea dx,[..]`.
- No data segment has been compared (`-d` shows only there), and verify.py has not been run.
