# Findings

Things learnt about TCC.EXE 1.01 while recovering and testing its source, in the manner of
bc20/bcc's `docs/FINDINGS.md`. Each item says how sure it is: **confirmed** (seen by running or
tracing Borland's program), **likely** (clear from the code, not tested), **possible** (an
inference).

## Likely bugs and odd behaviour (kept as they are: the source reproduces the original)

Both make the result of a compile depend on what lies in memory around the compiler, so a build
with another layout cannot be compared by them. Their two files are left out of the test corpus
([tests/modbuild/EXTERNAL.TSV](../tests/modbuild/EXTERNAL.TSV)); `tools/modtest.py` names them in
every full run.

- **Deeply nested declarators overflow the stack** (confirmed by tracing Borland's TCC.EXE,
  GCC's `gcc.c-torture/compile/limits-declparen.c`, `-c` and `-S`): PARSE_DECLARATOR_TREE
  (`CDECLR.C`) calls itself for each parenthesis, and in 1.01 it has no stack check (2.0 added
  one). SP falls to DS:7CDA, 996h bytes below the stack's bottom (DS:8670), over the variables;
  the program then runs bytes that are not code. Effect: such a file stops or hangs the compiler
  instead of giving an error; a port should check the depth.
- **The code generator goes past the end of its tables for casts of bound member pointers**
  (confirmed by tracing Borland's TCC.EXE, g++.old-deja's `g++.ext/bound1.C`). With `-c` it
  reads record 085Ch of the variable table (DS:809E), which has room for 100h bytes and never
  more than 0D4h in use, and goes on by what it finds there. With `-S` it sets bit 08h at 2C9h
  in the code operation pool (DS:80A8), which has room for 100h: that is code of a loaded
  overlay, where it turns a call's operand 0034h into 0834h, and the program runs a stub's header
  as code. Where the wrong record numbers come from was not followed (possible: an operand of the
  cast, a GCC extension that 1.01 takes, that is never set up). Effect: wrong code without a
  message (`-c` writes `mov ds:[0Ch],dx` for `mov [bp-2],dx`), or a crash.

### Borland's own program gives more than one result for them

Each was shown on the toolchain's TCC.EXE, not changed in any way, with the same file, switches
and command line, and one thing about the memory around it changed (2026-12-16; a result is the exit code, the
console text without the free memory, and the file written):

| What changed | limits-declparen.c | bound1.C `-c` | bound1.C `-S` | Controls |
|---|---|---|---|---|
| a longer DOS environment: a variable of 11 to 4000 characters, 27 lengths | 3 results with `-c` and with `-S`: an invalid opcode, another one, a hang | 1 | 1 | 1 |
| what free memory held before the program was loaded: every byte 00h..FFh | not tried | differs for 73 of the 256 values: hangs, crashes, false "Out of memory" errors | 1 | 1 |
| the end of DOS memory, 5400h to 9F80h paragraphs (336 to 638 KB), each 80h | not tried | 14 results | 4 results: the crash above 5A80h; at 5500h to 5A80h mostly a whole listing and exit code 0 | 1 |

- The environment is changed with emu2 as it is (`emu2 TCC.EXE -S -ml T.C -- PAD=xxx...`). The
  other two need a copy of it with a few lines added to `src/dos.c`: free memory filled after
  `mcb_init()`, and `mcb_init()`'s end address. On a PC both are what other programs left.
- The controls are other files of the corpus with the same switches: `g++.other/ptrmem8.C` for
  the environment; that file and `OPTIONS.C` for the contents; three C++ tests that compile
  cleanly (`copy5`, `eh46`, `mi2`) for the memory's end. Each gave one result throughout.
- Below 5400h paragraphs the controls, too, failed now and then (8 of 1152 runs, all at 5300h or
  less), so nothing is claimed from those sizes.
- What differs between those runs was not traced: that they go wrong by the reads and the write
  above is inferred. [LAYOUT.md](LAYOUT.md), "The compiles that differed", says what was traced.
