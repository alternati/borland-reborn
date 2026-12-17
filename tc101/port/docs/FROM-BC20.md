# What comes from bc20/port, and what changed

The port starts from bc20/port as `../tcc` started from bc20/bcc: its files are carried and
changed only where TCC.EXE differs from BCC.EXE. This note lists each file and why it
changed, and what of bc20/port does not fit TCC.EXE yet.

## Carried unchanged, or with names only

| File | Change |
|---|---|
| `include/calls.h`, `hostjmp.h`, `ldouble.h`, `longops.h`, `overflow.h`, `setjump.h`, `variadic.h` | none |
| `include/port.h` | `DGROUP_PARA` 09D9h (TCC.EXE's DGROUP paragraph; BCC.EXE's is 0DEFh); the opening comment |
| `replay/replay.c`, `replay.h` | messages say TCC.EXE |
| `replay/functions.c` | no hand-written adapters yet: bc20/port's four are for the variadic diagnostics and `RTL_DPRINTF`, whose translations are not carried; instead `stand_in_variadic`, which answers a carried function's call of one of them from the recording (bc20/port had them all translated and needed none) |
| `src/port/runtime.c` | none |
| `tools/check.sh` | none |
| `tools/segorder.py` | GET_PREPARED_SYMBOL counted as a call that cannot allocate (`PURE`): it is not translated yet, so src/'s call graph cannot show that it is a leaf that reads one pool word |
| `tools/coverage.py` | runs each step as record.py does (TURBOC.CFG, source bytes and date, TASM.EXE) and reads only the TCC process's coverage file |
| `tools/inject.py` | a code segment is link.py's segment-table index; DGROUP is segment 0A70h in emu2 (BCC's 0E86h); a call whose stack went below TCC's STACK_LIMIT (892Ch; BCC's 8F0Ch) is left out; sources staged as record.py stages them; only the TCC process's record is read; prints how many calls it left out and why |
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
  offsets. `INNER_BODIES` (static functions inside another function's target-table row)
  holds TCC.EXE's as carried functions call them: COPY_TO_END (FNSPLIT+1A5h, as in BCC) and
  MAKE_VOID_ZERO_NODE (SIMPLIFY_BINARY+2B2h; BCC +23Fh), each checked by its frame's bytes.
  bc20/port's other 12 are still to be found at TCC's offsets (21 C functions of `../tcc/src`
  have no offset yet, among them these).
- `tools/genadapters.py`: reads `../tcc/src` and `../tcc/symbols.tsv`; the stub entries come
  from link.py's stub table instead of a scan of the image for `CD 3F`; a module's base for
  near code pointers is its segment's file offset (module base minus org). bc20/port's
  hand-made declarations (`STRUCT_ARGUMENTS`, `SAME_NAME`, `DECLARATION_OVERRIDES`) apply
  to the functions `../tcc/src` defines; each is to be checked against TCC's source when
  that function is translated (of the carried ones only PARSE_PP_IF_EXPRESSION is listed,
  in `RETURN_OVERRIDES`, and holds for 1.01's identical source). Prototypes of TASM
  functions also come from 1.01's headers' declarations without `extern` (HEAP.H declares
  RESIZE_POOL_BLOCK so; 2.0's sources declared it extern): 12 more prototypes, each the same
  as bc20/port's. The variadic originals not translated get host forms (`report_fatal_v` and
  the others, variadic.h) that call `stand_in_variadic`.
- `tools/ready.py`: modules and row sizes from link.py and the target tables.
- `tools/genimage.py`: TCC.EXE has no inline assembler of its own (it writes assembly and
  runs TASM), so its image parts are DGROUP's initial data (paragraph 09D9h, 589Ah bytes)
  and the message overlay's stub (segment 92, paragraph 084Eh) and texts (30BAh bytes).
  That the native build reads nothing else is still to be shown, as bc20/port showed it
  with the rest of the image filled with F4h.
- `include/data.h`: `_CTYPE` and the seven pool descriptors at TCC's offsets
  (`../tcc/symbols.tsv`); and two names 1.01's DATA.H gives as `#define`s over other items,
  which genglobals.py does not read: BCC_TREE_LINK is STMT_SCOPE_BLOCK's word (DS:5CE0) and
  CODE_UNREACHABLE the low byte of STRUCT_RETURN_PARAM (DS:5CE2), where 2.0 has items of
  their own (DS:5EE2, 5EE4).

## Generated from `../tcc`

- `include/fields.h`, `msg.h`, `token.h`, `kind.h`, `exprop.h`, `pool.h` (`genheaders.py`):
  1.01's field offsets, message numbers and pools. Five pools POOL.H names have no global
  in 1.01 (MACRO_SNAPSHOT, PCH_DEPENDENCY, PCH_INDEX, PREAMBLE, QUEUED_WORD): genheaders
  lists them; no translation may use them.
- `include/globals.h` (`genglobals.py`): 959 items of `../tcc/src/include/DATA.H` and 278
  that sources declare for themselves, at TCC's offsets.
- `include/protos.h` (`genadapters.py protos`): 1771 functions.
- `generated/adapters.c`: adapters, stand-ins and TCC.EXE's code address tables.
- `native/image.c` (`genimage.py`).

## Translations

325 functions in 14 subsystems (codegen 44, cpp 34, diag 8, driver 17, expr 70, float 19,
heap 3, inlasm 12, lexer 20, output 25, parser 26, preproc 15, rtl 26, types 6), chosen by
`tools/carrylist.py`, which compares, for each of bc20/port's translated functions that
`../tcc/src` defines (1536), its code status in `../tcc/map/carry.tsv` and its source in
`../tcc/src` and `../bcc/src` as code tokens (comments and layout left out):

| carry.tsv | source | functions | carried |
|---|---|---|---|
| same | identical | 237 (221 C, 16 TASM) | all |
| same | the same but for names and constants | 87 | 86 |
| same | differs (statements) | 61 | none: stage 10c |
| none (no row) | identical | 2 TASM | RTL_INT64_TO_LDOUBLE, RTL_LDOUBLE_TO_INT64, which carried long double routines call |

Each is bc20/port's C, in the file named after the `../tcc/src` file that defines it
(original subsystem directories; a header comment names that file, its overlay or resident
segment, the bc20/port file it comes from, and which functions it carries). Static helpers of
the bc20/port file come with the functions that call them; the file's other functions stay
stand-ins. The globals come by name from `globals.h`, at TCC's offsets.

What needed a change for 1.01 (each said in its file's header comment too):

- **The token record** (diag.c: REPORT_DIAGNOSTIC, REPORT_DIAGNOSTIC_LINE,
  REPORT_NAME_DIAGNOSTIC): 1.01's is 20 bytes with word-aligned fields (2.0's 19), so its
  location words are at 4, 6 and 8, not 3, 5 and 7. Source and code are the same, the
  displacements being DGROUP addresses that carry.tsv explains; bc20/port's offsets were
  wrong for 1.01 (0 of 200 calls matched).
- **Field names** (storage.c: TYPE_ATTR_BYTE_0C): 1.01's fields.h names a function type's
  bytes 0Ch and 0Dh TYPE_CALL_CONV and TYPE_FUNC_FLAGS, 2.0's names 0Bh and 0Ch so; the
  function reads byte 0Ch in both, TYPE_CALL_CONV here. It is the only constant carried code
  uses whose value differs between the two ports' headers.
- **DGROUP addresses in the C** (rpow10.c: RTL_LDOUBLE_SCALE_POW10): its power tables were
  named by BCC's DS offsets (5AFC, 5B1C); TCC's are 5700 and 5720 (RTL_SCAN_LDOUBLE matched
  24 of 200 calls before).
- **A stand-in's recorded reads** (mangle.c: C14LENGTH): 1.01's C14SYMBOL (carry.tsv:
  similar) is not translated; its recording lists the text bytes it fills among those it
  read, holding TCC.EXE's stack garbage, so C14LENGTH marks them UNSET_BYTES.

Not carried, though carry.tsv says same: REPORT_AND_SKIP (cdecl.c), where 2.0's source calls
NEXT and 1.01's C_NEXT_TOKEN; replay showed TCC.EXE calling another function there than
bc20/port's LEX_NEXT_TOKEN (20 of 200 calls matched). A name that differs can be a callee
that differs: for 10c, a renamed call is a statement difference.

## What does not fit yet

- `INNER_BODIES` and the 21 functions with no offset in TCC.EXE (above).
- The variadic functions' translations (diag/fatal.c, errrept.c, warnrept.c,
  rtl/dprintf.c): until then their calls are stand-ins (`stand_in_variadic`).
- `tools/genstack.py`, `nativetest.py`, `golden.py`,
  `gametest.py`, `native/`: not carried. The stack model will need TCC's stack limit:
  bc20/port's recorder measures BCC's `cmp sp,8F0Ch` (EMU2_RECORD_SP's K lines are that
  instruction's), and TCC.EXE's stack is DGROUP 8670h-9E70h.
- 1.01's own code: where TCC.EXE differs from BCC.EXE (carry.tsv's similar and changed
  rows, the `1.01:` comments in `../tcc/src`), bc20/port's translation is a start, not the
  answer. Of bc20/port's 1653 translated names, 1534 are defined in `../tcc/src`
  (carrylist.py counts 1536, TASM procedures included): 325 are carried; left are 62 with
  the same code and other statements in the source (codegen 43), 1047 similar, 42 absent
  and 60 with no carry.tsv row.
