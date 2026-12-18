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
  MAKE_VOID_ZERO_NODE (SIMPLIFY_BINARY+2B2h; BCC +23Fh) and SIMPLIFY_BLOCK_ZERO_CONSTS
  (SIMPLIFY_ZERO_CONST_INSNS+2Fh, a static function with no row of its own in TCC's target
  table: carry.tsv has it absent), each checked by its frame's bytes. bc20/port's other 12
  are still to be found at TCC's offsets (at stage 10b, 21 C functions of `../tcc/src` had no
  offset, among them these). Without its entry a function is not a boundary of the
  recording: the recorder runs through it and records its callees as the caller's
  (SIMPLIFY_ZERO_CONST_INSNS matched 0 of 200 calls before).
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
- `tools/ready.py`: modules and row sizes from link.py and the target tables. Its call graph
  (which record.py's boundary of a recording comes from) reads through function-like macros:
  a use of `../tcc/src/include`'s macros, or of a source's own, is a call of the functions
  their bodies name. 1.01's sources read tokens through FRONTEND.H's `C_NEXT_TOKEN()`
  (LEX_NEXT_TOKEN unless a token is pushed back), where 2.0's define a NEXT in each file;
  without this the recorder ran through LEX_NEXT_TOKEN and recorded the lexer's calls as
  REPORT_AND_SKIP's.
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

387 functions in 14 subsystems (codegen 87, cpp 38, diag 8, driver 18, expr 71, float 19,
heap 4, inlasm 13, lexer 22, output 30, parser 28, preproc 15, rtl 26, types 8), chosen by
`tools/carrylist.py`, which compares, for each of bc20/port's translated functions that
`../tcc/src` defines (1536), its code status in `../tcc/map/carry.tsv` and its source in
`../tcc/src` and `../bcc/src` as code tokens (comments and layout left out):

| carry.tsv | source | functions | carried |
|---|---|---|---|
| same | identical | 237 (221 C, 16 TASM) | all (stage 10b) |
| same | the same but for names and constants | 87 | all: 86 in stage 10b, REPORT_AND_SKIP in 10c |
| same | differs (statements) | 61 | all (stage 10c) |
| none (no row) | identical | 2 TASM | RTL_INT64_TO_LDOUBLE, RTL_LDOUBLE_TO_INT64, which carried long double routines call |

The 61 whose statements differ (stage 10c: codegen 43, output 5, cpp 4, types 2, lexer 2,
and one each in parser, heap, driver, inlasm, expr) were each read in `../tcc/src` beside
its `../bcc/src` text and bc20/port's C. In all of them 1.01's source says what 2.0's says
in other words: it names with fields.h's and its own constants (CNODE_W(n,CNODE_KIND) ==
CNK_SWITCH, FRAG_W, SEGDEF_UL, EOP_*, JMP_*) the fields and values 2.0's wrote as raw
offsets, word indices and numbers; a few more: a union for an int's bytes (STREAM_PUT_INT),
struct Slot records for a word pointer stepped by 2 (CLEAR_REGISTER_SLOTS,
CLEAR_SLOTS_BY_MASK), STRING_POOL_SEG a plain word where 2.0's is a structure's member
(BCC_INTERN_STRING), DGROUP:-qualified asm operands (ALLOCATE_OWNER_TAG), FOLD_EXPRESSION
called where 2.0 names its in-overlay body FOLD_EXPRESSION_BODY (FOLD_STATEMENT_EXPR; replay
shows the same callee). Every constant bc20/port's C uses was compared with 1.01's value
(fields.h, token.h and the sources' own defines), and every number it writes with the
1.01 source's name for it.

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
  function reads byte 0Ch in both, TYPE_CALL_CONV here.
- **A layout the names absorb** (typerec.c: GET_TYPE_FLAGS_ALT): 1.01's C-layout type
  record has its fields after the kind one byte further on than 2.0's
  (`../tcc/src/include/README.md`), so TYPE_C_FUNC_FLAGS is 9 in 1.01's fields.h (8 in
  2.0's); bc20/port's C reads it by that name and needs no change. With TYPE_CALL_CONV
  above, these are the two constants carried code uses whose values differ between the two
  ports' headers.
- **A DGROUP address in a define of the file's own** (hpowntag.c: ALLOCATE_OWNER_TAG):
  bc20/port's hpowntag.c defines OWNER_TAG_BITMAP_P as BCC's DS:06DA; the define is left out
  and globals.h's (TCC's DS:0686) used.
- **DGROUP addresses in the C** (rpow10.c: RTL_LDOUBLE_SCALE_POW10): its power tables were
  named by BCC's DS offsets (5AFC, 5B1C); TCC's are 5700 and 5720 (RTL_SCAN_LDOUBLE matched
  24 of 200 calls before).
- **A stand-in's recorded reads** (mangle.c: C14LENGTH): 1.01's C14SYMBOL (carry.tsv:
  similar) is not translated; its recording lists the text bytes it fills among those it
  read, holding TCC.EXE's stack garbage, so C14LENGTH marks them UNSET_BYTES.

And what needed a change in the tools, not the C:

- **A call inside a macro** (cdecl.c: REPORT_AND_SKIP): stage 10b left it out, its replay
  meeting LEX_NEWLINE where the translation calls LEX_NEXT_TOKEN (20 of 200 calls matched),
  and took it for a different callee in 1.01. It is not: 1.01's `C_NEXT_TOKEN()` is 2.0's
  NEXT, and TCC.EXE calls LEX_NEXT_TOKEN (stub 0884:0061, overlay 67h+0101h). The recorder
  had not stopped at LEX_NEXT_TOKEN, since the call graph did not see a call inside the
  macro, and recorded the lexer's own calls (LEX_NEWLINE, BCC_INTEGER_COERCE, SCAN_EMIT_FAR)
  as REPORT_AND_SKIP's. With ready.py reading through macros (above): 200 of 200.
- **A static function with no row** (codepass.c: SIMPLIFY_ZERO_CONST_INSNS): its callee
  SIMPLIFY_BLOCK_ZERO_CONSTS had no offset, so the recorder ran through it (0 of 200); an
  `INNER_BODIES` entry (above) gives it one: 200 of 200.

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
  (carrylist.py counts 1536, TASM procedures included): 387 are carried, every one whose
  code carry.tsv calls the same; left are 1047 similar (cpp 226, codegen 193, expr 164,
  parser 141, output 87, driver 68, types 50, lexer 37, preproc 31, diag 23, inlasm 18,
  heap 7, rtl 2), 42 absent and 60 with no carry.tsv row.
