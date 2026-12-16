# Layout audit

What in TCC.EXE is an address although it looks like a number, and what the modding build
(`tools/link.py --mod`) does about it. Matching cannot show these: `mov ax,06B0h` and
`mov ax,offset "friend"` are the same bytes, and nothing moves in the exact link. The method is
Exhume's `docs/link.md`, "Layout audits", and bc20/bcc's `docs/MODDING.md`.

Four searches, each for what the others miss:

1. `addrscan.py`, over every operand without a fixup (below);
2. `tools/findptrs.py`, over the words of DGROUP's initialised data
   (`map/data-pointers.tsv`);
3. `tools/modtrace.py`, which runs the test corpus in an emulator that marks every word the
   original uses as an address (`map/traced-pointers.tsv`; `docs/COVERAGE.md` says how much of
   the code that runs: 86%);
4. the padding tests of `link.py --mod`, which move everything and compile the corpus again.

## Addresses written as numbers in the code

Found by the tracer (numbers of the code used as DGROUP addresses) and by comparing every
number without a fixup with the starts of strings and named items. All are names now. The
bytes are the same: each source still matches and verifies, and the exact link is identical.
bc20/bcc has to keep most of these as numbers in a `map/code-numbers.tsv`, because names change
the code BC 2.0 makes around them; 1.01's compiler makes the same code for both, so this
project has no such list.

| Where | Number | Name |
|---|---|---|
| C0.ASM, `mov sp` | 9E70 | STACK_TOP, the end of DGROUP |
| seven stack checks, `_SP<STACK_FLOOR` (BUILD.H; LOWEREXP, EXPRPARS, CONSTFLD, SIMPLIFY, INLINEXP, EXPRDISP, CGEXPR) | 892C | STACK_LIMIT, 2BCh above the stack's bottom |
| OVREXMEM.ASM, three `es:[...]` | 5AAE | HEAP_DEFAULT_OWNER_TAG |
| EXTDECL.C | 06B0, 06B7 | STR_FRIEND_5, STR_VIRTUAL_5 |
| ASMCODE.C, the floating-point emulator's fixup names | 519D..51D5 | STR_FIARQQ, STR_FJARQQ, STR_FIERQQ, STR_FISRQQ, STR_FJSRQQ, STR_FICRQQ, STR_FJCRQQ, STR_FIDRQQ, STR_FIWRQQ |
| CGOPER.C, the huge pointer helpers' names | 3B7A..3B92 | STR_PADD, STR_PSUB, STR_PSBA, STR_PADA, STR_PSBP |

The tracer still lists five words of INLINEXP.C (00AAh, 00ACh, 00AEh) as used for addresses with no
fixup. They are not: each is a field's offset in a record on the stack (`les bx,[bp+6]`,
`es:[bx+0AAh]`), which lies in DGROUP like everything on the stack.

The stack limit matters most: with the old number, a DGROUP grown by more than 2BCh bytes
would have let the recursive parsers run the stack down into the data.

## addrscan's `*` lines

`../../.venv/bin/python ../../exhume/tools/addrscan.py --config exhume.toml` lists 323 numeric
operands and marks 178 that may reach DGROUP. Each was read. None is a DGROUP address that
has to move; the first two rows are DGROUP addresses that stay where they are.

| Module, offsets | What it is | Address? |
|---|---|---|
| C0 +1A..+34, +3D (`es:[12h]`, `[16h]`, `[1Ah]`, `[1Ch]`, `[20h]`, `[1Eh]`) | the start-up words at DGROUP's front | yes, fixed: `link.py --mod` stops if anything before DS:0022 moves |
| OVRMGR +1BA, +1F2 (`ds:[1Eh]`), +282 (`es:[1Ch]`) | the same words: ENVIRONMENT_SEG, PROGRAM_PSP | yes, fixed |
| C0 +39, +44, +49 (`ds:[2Ch]`, `81h`, `ds:[80h]`) | fields of the PSP; DS is the PSP there | no |
| C0 +5A, +AB, +D5; RPOW10 +33; ULONG2LD +26; OVREXMEM +7, +493 (the `bx` line), +4CB, +4CD, +543; OVRMGR +30B, +5D9, +5F4, +65C, +68E, +6B0, +8D9, +8FB, +90A, +918, +92E, +938, +944, +951 (the `bx` line), +977 | a register the scan still holds to be the 81h, 1387h or 400h loaded earlier, at a call or in other code after it | no |
| I642LD +43; LD2I64 +9; LDARITH +148, +246, +2A0, +2B5, +43B, +60B; LDRNDDBL +2D; LDRNDFLT +33; RPOW10 +19 (40h, 7FFFh, 8000h, 1387h) | bit counts, exponents and the sign bit of the long double routines; 1387h is 4999, the largest power of ten | no |
| OVREXMEM +336 (400h) | the divisor that turns bytes into KB | no |
| OVREXMEM +29..+102, +36F, +372, +3B3, +3B6, +454..+493, +553, +564; OVRMGR +3A6, +6E2, +6EF, +6F5, +6F8, +8C8, +8EE, +91E, +922, +933, +951 (`ds:[10h]..[0D0h]`) | the overlay manager's own data: DS is \_\_OVRGROUP there | not DGROUP; see below |
| OVREXMEM +2A3, +380, +389, +392, +399, +3F9, +408, +40F (`es:[64h]`, `[66h]`) | the vector of interrupt 19h, in segment 0 | no |
| RHAPI +A68; OVRLOAD +7A; OVRMGR's `es:[10h]`, `[12h]`, `[18h]`, `[1Ah]`, `[20h]`, and its `di` = 20h and 23h | fields and entries of an overlay's stub (OVRMGR.ASM, OVH_...) | no |
| MESSAGES, 18 lines | message texts decoded as code | no |
| ASMSTMT, BASECONV, CODEPASS, DEBUGREC, EXPRPOOL, FUNCDECL, INLINEXP, LEXER, LOWEREXP, MANGLE, OBJSYMS, STMTC, 19 lines | switch tables decoded as code | no |

The last row was checked by following each module's code from its functions, through branches
and through the tables' own entries: none of the 19 places is ever reached as an instruction.
The bytes say the same. `add ds:[3700h],dh` is `00 36 00 37`, two case values out of a row of
them, and `[8B55h]` and `[5545h]` are the `55 8B EC` and `45 55 8B EC` that begin the next
function, read one byte into the last word of a jump table.

## The overlay manager's segments

OVRMGR.ASM and OVREXMEM.ASM have offsets in their own group (\_\_OVRGROUP, segment 0714h) as
numbers. `OVR_SEGMENT_TABLE` (1B0h) is the length of the five pieces before TLINK's segment
table, `OVR_SEGMENT_TABLE_END` (770h) is that plus 8 bytes for each of its 184 entries, and
`SEGTABLE_OVR_NAME` (5C0h) is the file name that follows the entries, counted from the
table's start. They stay right while the group keeps its pieces and the program its 184
segments. Both hold in a modding build: the pieces come from the original, a new source joins
an existing segment, and `check_layout()` stops if the segment table's entries or the group's
distance from the stubs differ. A build with a segment more would have to change them.

## Near pointers inside DGROUP

`map/data-pointers.tsv` has 920: 781 to data and 139 to code, with the evidence for each.
They are found by structure (a field that holds the address of a string or a named item in
record after record), by the tracer, and five by reading the tables (`READ_WORDS` in
findptrs.py, which says why the search misses them). How the table was checked:

- every word the tracer saw used as a data address is in it. Fifteen words it marked as code
  addresses are not: they lie inside strings and number tables (`tr` of "dtr", 0000h in
  OPCODE_DESC_BYTE8) or, one, across two pointers of JUMP_MNEMONIC_TEXT, and none is a function's offset, so the mark is taken for a false one; how
  the tracer came to it was not followed;
- `gendata.py` writes each as a name, and the exact link gives the same bytes, so each name
  is at the offset its word holds;
- each table was read for gaps: every option record, every instruction descriptor and every
  entry of the name tables has its pointer listed;
- false finds were removed by reading: two byte tables (C18_OPERATOR_TOKENS,
  JUMP_CONDITION_INVERSE_TABLE) and the text `$*$*$*` before `TURBOC`;
- the padding tests below.

A near pointer into code (the option, directive and pragma handlers) is tagged
`; @code FUNCTION` in DGROUP.ASM, and the modding build writes the function's new offset. The
table of the overlay manager's event handlers is the only one outside DGROUP (`NEAR_CODE` in
`tools/modchange.py`).

After each modding link, `check_data()` compares DGROUP with the original's byte by byte, each
at its new place: the 920 pointers must point at the new place of what they pointed at, and
nothing else may differ unless DGROUP.ASM itself was edited.

## Items that must stay together

`map/data-spans.tsv` (`tools/dataspans.py`) lists the 102 cases where the code reaches one item
from another's name: KIND_SIZE_TABLE inside KIND_INFO_TABLE, the words of each memory pool's
record, CURRENT_SWITCH and SWITCH_STATE_SCOPE, or the end of DIRECTIVE_TABLE, which the code has
as DIRECTIVE_TABLE+48h and where PRAGMA_TABLE starts. Data may go between two items of
DGROUP.ASM unless one of these joins them. One case that the table cannot show:

- OPTION_BLOCK to COMMAND_OPTION_TABLE (DS:167E..1704), the option settings, are saved to
  SAVED_OPTION_BLOCK and restored as one block of 86h bytes.

## Padding tests

Each is `link.py --mod` with the options shown, then `modtest.py` against Borland's TCC.EXE.

| Build (1759 compiles each) | Compiles identical |
|---|---|
| `--pad-code 16` | 1759 |
| `--pad-data 1` | 1759 |
| `--pad-data 16` | 1759 |
| `--pad-data 256` | 1759 |
| `--pad-data 16 --pad-at ASM_KEYWORD_TABLE` (the middle) | 1759 |
| `--pad-data 16 --pad-at END` | 1759 |
| OPTIONS.C and a new source, with strings and variables | 1759 |

`tools/modedits.py` (README, "The modding build") tests changed and new sources in the same way.

## The compiles that differed

Two files of GCC's test suite, left out of the corpus since: in both, Borland's TCC.EXE goes
outside its own data, so its result depends on what happens to lie there, and the original gives
more than one result itself ([FINDINGS.md](FINDINGS.md)). With them in the corpus, and
before the tests of `tests/modbuild/` joined it, the same seven builds gave 1684, 1686, 1688, 1686, 1686, 1686 and 1686 of 1688, and every difference was in
them. What was traced:

**`limits-declparen.c`**, traced in the original and in the `--pad-code 16` build (`-c` and `-S`)
and in the `--pad-data 1` build (`-c`). The file nests parentheses thousands deep in a
declaration. PARSE_DECLARATOR_TREE calls itself for each, and in 1.01 it has no stack check (2.0 added one). In the original SP
falls to DS:7CDA, where the stack's bottom is DS:8670, and the variables below it are
overwritten; the program then runs bytes that are not code. The traced builds do the same
and end elsewhere. The other builds in which it differs (some never end) were not traced; that
the cause is the same there is inferred.

**`bound1.C -c`**, traced in the original and in `--pad-code 16`. Up to the first difference the
two run the same instructions. There both take record 085Ch of the variable table
(VARIABLE_TABLE_SEG, DS:809E), which has room for 100h bytes and never more than 0D4h in use. No
instruction writes the byte read there (085Ch+0Fh) during the compile; it is
9Ah in one and E9h in the other, and the two go different ways.
The padded build ends with "Size of '' is unknown or zero". In the build with a function added to
STORAGE.C the bad number is another, record 040Eh of the C symbol pool, also past its end: the
word read there is the operand it writes (the original's 000Ah).

**`bound1.C -S`**, traced in the original and in `--pad-code 16`. A bit (08h) is set 2C9h bytes
into the code operation pool (CODE_OP_POOL_SEG, DS:80A8), which has room for 100h; what lies there
is code of a loaded overlay. In the original it changes a
call's operand from 0034h to 0834h, and the program runs a stub's header as code. In the padded
build the overlay's code lies 10h further on, and the same write, 2C9h bytes into the same table,
changes a prefix byte from 26h to 2Eh, after which the compile happens to end well.

## Limits

- The corpus runs 86% of the code. A pointer that only the rest uses, in a table with no
  structure to find it by, could still be a number. The searches found none. The last one came
  when the corpus grew from 83%: DS:55B4, the last entry of ASM_TYPE_NAME_TABLE ("word"), was two
  bytes of data, because STR_BYTE had been named one byte early, over its high byte. No build had
  shown it: no test reached that entry. STR_BYTE is now DS:55B6, the text "byte" itself.
- What does not run (`docs/COVERAGE.md`) is mostly functions nothing calls in 1.01, or that its
  switches never turn on (based pointers, register arguments, the C forms of some C++ front end
  functions), the heap manager's paths for a full memory, EMS and extended memory, response files,
  and the handlers of interrupts and critical errors.
- Padding was put at three places of `_DATA`, at its end, and before the code of each segment.
  Between other items, `map/data-spans.tsv` is the guide; an index that runs past its item, or
  a copy of several items by size, is not in it.
- Nothing can go before DS:0022.
- DGROUP is one segment: with its stack it may grow from 9E70h to at most 64 KB.
