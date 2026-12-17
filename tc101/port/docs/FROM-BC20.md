# What comes from bc20/port, and what changed

The port starts from bc20/port as `../tcc` started from bc20/bcc: its files are carried and
changed only where TCC.EXE differs from BCC.EXE. This note lists each file and why it
changed, and what of bc20/port does not fit TCC.EXE yet.

## Carried unchanged, or with names only

| File | Change |
|---|---|
| `include/calls.h`, `hostjmp.h`, `longops.h`, `overflow.h`, `setjump.h`, `variadic.h` | none |
| `include/port.h` | `DGROUP_PARA` 09D9h (TCC.EXE's DGROUP paragraph; BCC.EXE's is 0DEFh); the opening comment |
| `replay/replay.c`, `replay.h` | messages say TCC.EXE |
| `replay/functions.c` | no hand-written adapters yet: bc20/port's four are for the variadic diagnostics and `RTL_DPRINTF`, whose translations are not carried |
| `src/port/runtime.c` | none |
| `tools/check.sh`, `segorder.py` | none |
| `tools/aliascheck.py`, `genheaders.py`, `genglobals.py` | read `../tcc` for `../bcc` |
| `Makefile` | the replay harness only (no native build or library yet); adapters remade when `../tcc/toolchain/TC101/BIN/TCC.EXE` is installed |
| `native/image.h` | none |

## Changed for TCC.EXE's layout

bc20/port reads BCC.EXE's layout from `../bcc/tools/modlink.py` (the modding link's
`Original` and `load_modules`, with `OVERLAY_BASE` and memory-block paragraphs). `../tcc`
has no modlink.py: its exact and modding links are both `tools/link.py`, whose `Original`
reads TCC.EXE's segment table and overlay stubs and whose `load_modules` gives each source's
piece of a code segment (and the gaps no source covers) with its file offset. So:

- `tools/record.py`: `layout()` takes `link.init()`; a function's file offset is the module's
  base plus its target-table offset, for resident and overlay code alike; a symbols.tsv
  stub entry `SSSS:OOOO` leads to its overlay through `link.Original`'s stub table, and
  `OVL:index:offset` names the segment-table index (hex), as link.py reads it. The overlay
  manager to leave out (EMU2_RECORD_IGNORE) is TCC's OVRMGR and OVRLOAD modules
  (file 53CB-5D7A, 5E2E-5F03); the long jump is TCC's C45_LONGJUMP (file 5B55). Each run
  gets modtest's TURBOC.CFG (TCC reads the include path from it; bc20's modtest passes
  `-I` instead), modtest's `source_bytes` (a context source in front) and its date stamp,
  and TASM.EXE beside TCC.EXE. Only the records of the TCC processes are read: TCC runs TASM
  and TLINK in emu2 processes of their own, which write records at their own program's
  offsets. `INNER_BODIES` (static functions inside another function's target-table row) is
  empty: bc20/port's 14 are at BCC.EXE's offsets, and TCC.EXE's are to be found as those
  functions are translated (21 C functions of `../tcc/src` have no offset yet, among them
  these).
- `tools/genadapters.py`: reads `../tcc/src` and `../tcc/symbols.tsv`; the stub entries come
  from link.py's stub table instead of a scan of the image for `CD 3F`; a module's base for
  near code pointers is its segment's file offset (module base minus org). bc20/port's
  hand-made declarations (`STRUCT_ARGUMENTS`, `SAME_NAME`, `DECLARATION_OVERRIDES`) apply
  to the functions `../tcc/src` defines; each is to be checked against TCC's source when
  that function is translated.
- `tools/ready.py`: modules and row sizes from link.py and the target tables.
- `tools/genimage.py`: TCC.EXE has no inline assembler of its own (it writes assembly and
  runs TASM), so its image parts are DGROUP's initial data (paragraph 09D9h, 589Ah bytes)
  and the message overlay's stub (segment 92, paragraph 084Eh) and texts (30BAh bytes).
  That the native build reads nothing else is still to be shown, as bc20/port showed it
  with the rest of the image filled with F4h.
- `include/data.h`: `_CTYPE` and the seven pool descriptors at TCC's offsets
  (`../tcc/symbols.tsv`).

## Generated from `../tcc`

- `include/fields.h`, `msg.h`, `token.h`, `kind.h`, `exprop.h`, `pool.h` (`genheaders.py`):
  1.01's field offsets, message numbers and pools. Five pools POOL.H names have no global
  in 1.01 (MACRO_SNAPSHOT, PCH_DEPENDENCY, PCH_INDEX, PREAMBLE, QUEUED_WORD): genheaders
  lists them; no translation may use them.
- `include/globals.h` (`genglobals.py`): 959 items of `../tcc/src/include/DATA.H` and 278
  that sources declare for themselves, at TCC's offsets.
- `include/protos.h` (`genadapters.py protos`): 1759 functions.
- `generated/adapters.c`: adapters, stand-ins and TCC.EXE's code address tables.
- `native/image.c` (`genimage.py`).

## Translations

Nine functions, chosen among those whose TCC.EXE code is BCC.EXE's
(`../tcc/map/carry.tsv`: same) and whose source in `../tcc/src` is the same as in
`../bcc/src`, small leaves in five subsystems: STRING_LENGTH, COMPARE_NAME (rtl),
HIGH_BIT_INDEX, INVERT_COMPARE_OP, MIRROR_COMPARE_OP, BYTE_POOL_LENGTH (codegen),
FOLD_ADD_SIGNED (expr), POOL_FREE_ITEM (heap), OBJ_PUT_WORD (output). Their C is bc20/port's,
unchanged: the globals they read come by name from `globals.h`, at TCC's offsets. 221
functions meet the same two conditions; 369 have the same code.

## What does not fit yet

- `INNER_BODIES` and the 21 functions with no offset in TCC.EXE (above).
- The variadic functions (`variadic.h`, `replay/functions.c`): carried with diag/ and
  rtl/dprintf.c.
- `tools/inject.py`, `coverage.py`, `genstack.py`, `nativetest.py`, `golden.py`,
  `gametest.py`, `native/`: not carried. The stack model will need TCC's stack limit:
  bc20/port's recorder measures BCC's `cmp sp,8F0Ch` (EMU2_RECORD_SP's K lines are that
  instruction's), and TCC.EXE's stack is DGROUP 8670h-9E70h.
- 1.01's own code: where TCC.EXE differs from BCC.EXE (carry.tsv's similar and changed
  rows, the `1.01:` comments in `../tcc/src`), bc20/port's translation is a start, not the
  answer. Of bc20/port's 1653 translated names, 1534 are defined in `../tcc/src`.
