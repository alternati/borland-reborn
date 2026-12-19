# What comes from bc20/port, and what changed

The port starts from bc20/port as `../tcc` started from bc20/bcc: its files are carried and
changed only where TCC.EXE differs from BCC.EXE. This note lists each file and why it
changed, and what of bc20/port does not fit TCC.EXE yet.

## Carried unchanged, or with names only

| File | Change |
|---|---|
| `include/calls.h`, `hostjmp.h`, `ldouble.h`, `longops.h`, `overflow.h`, `setjump.h`, `variadic.h` | none |
| `include/port.h` | `DGROUP_PARA` 09D9h (TCC.EXE's DGROUP paragraph; BCC.EXE's is 0DEFh); the opening comment |
| `replay/replay.c`, `replay.h` | messages say TCC.EXE; `mapped()` maps only the replayed call's own frame (below its entry SP) onto the scratch area, not its callers' frames above it (stage 10c part 2: 1.01's EXPAND_INLINE_CALL passes a 6-byte context in its frame that lies within 256 bytes of a scratch local of PARSE_INLINE_STATEMENTS, and was read from scratch); a call during which the emulator ran a DOS or BIOS call (`BIOS n`) leaves the 6 bytes below its lowest SP out of the final comparison (a timer interrupt's FLAGS, CS and IP, which emu2-trace counts as written: LEAVE_LOOP_WEIGHT, 8 instructions, failed 1 of 200 so) |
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
  table: carry.tsv has it absent), each checked by its frame's bytes; stage 10c part 2 adds
  three more 1.01 statics with no row: PARAMS_UNCHANGED_BY_PROMOTE (SIZE_OF_TYPE_CHECKED+CDh,
  ovr133:02B8), ARRAY_DATA_LENGTH (BCC_INTEGER_COERCE+FDh, ovr133:06FD, after that row's
  switch table; TYPEREC.C's comment said 06F0, since corrected) and INITTYPE (C9INIT+0, the row the target
  table names C9INIT). bc20/port's other 12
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
  their own (DS:5EE2, 5EE4). Stage 10c part 2 adds the operand records' fields over
  FIRST_ASM_OPERAND and SECOND_ASM_OPERAND as 1.01's DATA.H names them
  (FIRST_OPERAND_SEG_REG and the others at +2, +3, +4 and +6), where bc20/port's data.h
  has 2.0's 9-byte record.
- `include/stack.h` (stage 10c part 2): STACK_CHECK with TCC's limit, 892Ch (BCC's 8F0Ch),
  for the carried functions that test the stack (SUBSTITUTE_PARAMETERS).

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

973 functions in 14 subsystems (codegen 143, cpp 108, diag 30, driver 74, expr 161, float 19,
heap 11, inlasm 28, lexer 59, output 101, parser 105, preproc 45, rtl 31, types 58), chosen by
`tools/carrylist.py`, which compares, for each of bc20/port's translated functions that
`../tcc/src` defines (1536), its code status in `../tcc/map/carry.tsv` and its source in
`../tcc/src` and `../bcc/src` as code tokens (comments and layout left out):

| carry.tsv | source | functions | carried |
|---|---|---|---|
| same | identical | 237 (221 C, 16 TASM) | all (stage 10b) |
| same | the same but for names and constants | 87 | all: 86 in stage 10b, REPORT_AND_SKIP in 10c |
| same | differs (statements) | 61 | all (stage 10c) |
| none (no row) | identical | 2 TASM | RTL_INT64_TO_LDOUBLE, RTL_LDOUBLE_TO_INT64, which carried long double routines call |
| similar, code ratio 0.95 or more | identical | 32 | all (stage 10c part 2) |
| similar, code ratio 0.95 or more | the same but for names and constants | 106 | all (stage 10c part 2) |
| similar, code ratio 0.8 to 0.95 | identical | 116 | all (stage 10c part 2) |
| none (static, no row) | bc20/port's | 1 | COPY_TO_END (stage 10c part 2; below) |
| similar, code ratio below 0.95 | the same but for names and constants | 169 | 161 (stage 10c part 3; 7 set aside, below; ARRAY_DATA_LENGTH, a static far function with no target table row, left) |
| similar, code ratio below 0.8 | identical | 32 | 30 (stage 10c part 3; STCVT3 and TYPE_APPLY set aside) |
| similar, in heap, inlasm, preproc, diag and lexer | differs (statements) | 46 | 40 (stage 10c part 3; 6 left, below) |
| similar, set aside in part 3 | (as above) | 16 | 10 (stage 10c part 4, the blockers fixed; 5 heavy ones not started; ARRAY_DATA_LENGTH carried, counted in the next row) |
| similar, in output, driver and types | differs (statements) or renamed | 116 | 90 (stage 10c part 4; types all 31, driver 21 of 31, output 38 of 54) |
| similar, in expr and parser | differs (statements) or renamed | 138 | 108 (stage 10c part 5; expr all 74, parser 34 of 64), with 10 statics or rowless functions they reach |
| similar, left in parts 4 and 5, and cpp | differs (statements) or renamed | 201 | 94 (stage 10c part 6, written from 1.01's source: parser's last 30, driver 9 of 10, inlasm 2 of 3, diag 1, lexer 1, cpp 51 of 156), with 23 statics they reach |

Stage 10c part 2 carries 254 of the similar ones (codegen 33, cpp 21, diag 6, driver 30,
expr 38, heap 5, inlasm 7, lexer 17, output 25, parser 42, preproc 16, rtl 2, types 12),
with the code ratio carry.tsv gives (TCC's function size beside BCC's matched code), read
the same way: each in `../tcc/src` beside `../bcc/src` and bc20/port's C, then the
constants and field names bc20/port's C uses checked against 1.01's headers (a define whose
value differs, a 2.0 number that 1.01's source names, a field name 1.01's source does not
use). The code being "similar" rather than "same", most differences are 1.01's record
layouts and numbering, which leave the source text the same; they are listed below and in
each file's header comment.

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

Stage 10c part 2 (the similar functions), each a 1.01 fact the C now follows:

- **Records padded under -a** (TCC.EXE is compiled with word alignment): the scope record
  is 16h bytes (cppscope.c: ALLOC_SCOPE; 2.0 15h), the base-list record 0Ah (inittype.c:
  C9BANKS; 9), the C member record 0Ch (csymtab.c: ADD_STRUCT_MEMBER; 11), the token
  record 20 (tokadv.c: ADVANCE_TOKEN; 19), the code-op information entry 20
  (regalloc.c: OP_FLAGS; 19), a pseudo-register entry 8 (segnames.c: REGISTER_NAME,
  BCC_TOKEN_FLAG; 7), an inline-assembly operand record 10, its value at +6 and symbol at
  +8 (emitinsn.c, asmcode.c; 9, +5, +7). Areas cleared whole are larger: BCC_TREE_SPECIAL's
  52h (C9BANKS; 50h), NODE_SERIAL_COUNTER's 44h (backinit.c: CLEAR_BACKEND_STATE; 43h).
  Each failed its replay before (REGISTER_NAME 165 of 200, BCC_TOKEN_FLAG 28,
  CLEAR_BACKEND_STATE 0 of 52, ADVANCE_TOKEN and its callers on the token's 20th byte).
- **The C type record's fields**: 1.01's fields.h names the C layout's kind byte, element,
  size and member list TYPE_C_KIND (0), TYPE_C_ELEMENT, TYPE_C_SIZE and TYPE_C_MEMBERS, as
  1.01's sources do; the names bc20/port's C uses (TYPE_KIND, TYPE_TARGET,
  TYPE_MEMBER_CLASS, TYPE_TAG_BODY, TYPE_C_PARAMS, TYPE_C_BYTE9, MEMB_FLAGS) are other
  fields in 1.01 (TYPE_KIND is the C++ record's word at 2, TYPE_TARGET 8), so they compile
  and read the wrong bytes (cdecl.c, cdeclr.c, stmtc.c, objsyms.c, cpragfn.c, exprpars.c).
  symscan.c's T() reads the kind word at TYPE_KIND as 1.01's source does.
- **Numbering**: message numbers one lower than 2.0's from some point on (POP_SCOPE,
  BUILD_VBASE_INITS, EXPAND_FUNCTION_BODY, BCC_STMT_LOOKUP, stmtcpp.c's expected-token
  messages), now by their MSG_* names; code ops 2.0 numbers 8Bh and up one lower (CODEOP.H; saveregs.c,
  cgcall.c, intrins.c, asmcode.c); TOK_NONE 81h (82h: tokadv.c, declspec.c, cppexpr.c);
  SEGDEF_NAME 12h (omfwrite.c). POOL_ALLOC reports "Out of memory": 1.01 has no "Compiler
  table limit exceeded".
- **BCC's DGROUP addresses** bc20/port wrote in the C: FUNCTION_BODY_DEPTH and LOOP_CONTEXT
  (inittype.c), ARGUMENT_LIST_TAIL, DEFINE_LIST_TAIL and _HEAD, INCLUDE_DIR_LIST (options.c),
  the 10-byte real constants (simplify.c: DS:0956), now TCC's.
- **1.01's names** for two callees: SCAN_FINISH, near in the overlay (preproc.c; 2.0's far
  entry BCC_SCAN_FINISH_FAR), and EMIT_INITIALIZER_VALUE_FAR (stmtblk.c).
- **Stand-ins whose recordings list bytes they write among those they read** (as C14LENGTH
  above): POWER_OF_TWO_SHIFT (simplify.c: power_of_two marks its flag byte UNSET_BYTES)
  and COPY_TO_END, a static of FNSPLIT whose recording lists the destination's bytes,
  stack garbage, as read: it is translated (rfnsplit.c, bc20/port's loop), so
  EXPAND_WILDCARDS no longer reads them through a stand-in.

Stage 10c part 3 carries 231 more of the similar ones (codegen 23, cpp 45, diag 16, driver
6, expr 49, heap 1, inlasm 8, lexer 19, output 8, parser 33, preproc 15, rtl 1, types 7):
every one whose source is 2.0's but for names and constants, or the same, at any code ratio
below those of part 2, and those of the small subsystems whose statements differ. Each was
read as in part 2, with two aids that are not part of the port: an audit that aligns the
1.01 and 2.0 sources token by token and lists every pair whose values differ (a 2.0 number
1.01 names, a name whose value moved) and the names and numbers bc20/port's C uses that
1.01's headers give another value; and, where the 1.01 source reads a record field by name
(`TYPE_W(t, TYPE_C_KIND)`) and bc20/port's C by 2.0's offset or 2.0's name for another
field, the C rewritten with 1.01's name. Numbers 1.01's source writes otherwise (code ops,
which `include/` has no header for) are 1.01's value with a `1.01:` comment. What it found,
beyond part 2's kinds (each in its file's header comment):

- **More records padded under -a**: the opcode descriptor (STRUCTS.H `struct Descriptor`,
  20 bytes: flags at 4, size byte at 8, opcode 16, mode 18; 2.0 19: 3, 7, 15, 17; asmcode.c,
  asmtext.c, regmovop.c), and the code-op information entries read through
  CODE_OP_INFO_TABLE (jumpopt.c, varuses.c), as regalloc.c's in part 2; an instruction
  operand of 10 bytes, its value at +6 and symbol at +8 (emitinsn.c, asmtext.c); the
  preprocessor's directive table (`struct Keyword`, 6 bytes, function at +4; 2.0 5, +3:
  preproc.c); the inline expander's parameter map (`struct C25Entry` 10 bytes, so count,
  list and result at AAh, ACh, AEh; 2.0 9, 99h-9Dh: inlinexp.c); TYPEREC.C's enum and
  function type records (12 bytes, words at 4 and 6; 2.0 10, 3 and 5: typerec.c); a
  variable entry VAR_RECSIZE 1Eh, a register history entry 0Ah, a label 0Eh (frame.c,
  regvars.c, objsyms.c, emithist.c, cppscope.c); areas cleared whole 22h and 0Ah
  (flowblk.c, cdecl.c).
- **The token record** (20 bytes) in five more files (cppifexp.c, convert.c, exprpars.c,
  inlinexp.c, declspec.c, opprec.c), and in the token stream: locations at 4, 6, 8, value
  at 10 (tokstrm.c, diag.c).
- **No tag body pool**: 1.01's TYPESPEL.C reads a class's symbol and flags in its type record
  itself (`TAG_W(type, TAG_SYMBOL)`); bc20/port's C went through TYPE_TAG_BODY into 2.0's
  pool (typespel.c).
- **The C layout** in more callers (typerec.c, csymtab.c, exprpars.c, objsyms.c, asmenc.c):
  TYPE_C_KIND, TYPE_C_ELEMENT, TYPE_C_MEMBERS, TYPE_C_ARRAY_HUGE where bc20/port's C names
  2.0's TYPE_KIND, TYPE_TARGET, TYPE_C_PARAMS, TYPE_C_BYTE9.
- **Numbering**: code ops 80h and up one lower (emitinsn.c, emithist.c, saveregs.c,
  cgexpr.c, cgcall.c, regmovop.c, asmcode.c); the assembler's tokens from TOK_ASM_REP on
  one lower (asmenc.c, asmenc2.c, asmstmt.c); the stream's line and file marks 82h, 83h;
  9 fatal messages and warnings from 136h (REPORT_DIAGNOSTIC_AT); 59 warning switches
  (options.c); messages by their MSG_* names throughout.
- **BCC's addresses in the C**: REAL_ONE and REAL_MINUS_ONE (simplify.c; TCC's DS:0960,
  096A), SAVED_INT1B_VECTOR (rmain13c.c; DS:58A2), the message image's stub paragraph
  (msgget.c; 084Eh, BCC's 0C5Bh), POOL_HASH for STRING_POOL_SEG (convert.c, exprpars.c).
- **What 1.01 does not have**: Windows mode (PRAGMA_CODESEG, MACRO_DEFINED), precompiled
  headers (POP_INPUT_CONTEXT's REPLAY_PREAMBLE; PRAGMA_WARN's, PRAGMA_OPTION's and
  CHECK_NAME_CONTEXT's saves for an included file), RVECSET (EXIT calls RTL_SETVECT), a
  serial node per file unless -y, -v or the compiler mode asks (OPEN_SOURCE_FILE,
  POP_INPUT_CONTEXT).
- **Other statements**: KIND_TIMES_10 multiplies by 12; FIND_ASM_MEMBER does not skip enum
  tags; NAME_VALIDATE's first name in any mode but 0; LEX_CHARACTER's long value;
  READ_MACRO_ARGUMENT's missing room test and terminator; MACRO_DEFINE's list length for
  flag 0; DIRECTIVE_START reports an unknown directive while skipping; FORMAT_CALL_SIGNATURE
  keeps the caller's owner; the token stream carries the file name; SEEK_ECHO_FILE's
  simpler test; FREE_OWNER_TAG's int parameter.

Set aside in part 3, each with its reason (the functions stay stand-ins):

- BCC_STMT_BEGIN, PARSE_TYPE_MODIFIERS: they return `struct C16Spec` (3 bytes);
  genadapters.py's hand-made prototype (bc20/port's hidden far pointer for the result)
  does not fit 1.01's return (the replay writes the result at 0000:0000); to be read in
  TCC.EXE's code.
- C12SPECIAL, C12CONSTRUCT, C12COPY, TYPE_APPLY: their recordings have no call of
  SET_FUNCTION_SYMBOL_TYPE or DECLARE_TYPEDEF (overlay ovr053, reached through stub
  078C), nor of anything those call, where the translations call them: the recorder loses
  the calls across that overlay (to be looked into).
- SUBSTITUTE_PARAMETER, SUBSTITUTE_LVALUE_PARAM: 1.01 calls its static EXPR_REGISTER_NEED
  (ovr090:04AB, the parameter's index in the map) where bc20/port's C has the lookup
  inline; protos.h gives EXPR_REGISTER_NEED another function's one-argument prototype.
  carrylist.py calls their source "renamed": its shape sets callee names aside too.
- STCVT3: its replay does not return (its STCVT4 stand-in writes through a pointer to a
  scratch word where TCC.EXE passed one to its own stack).
- INIT_MEMORY_MANAGER: 1.01 drops the DOS extender's heap top, but the paragraphs of
  INIT_REGION_START_MARK and INIT_END_C_START_MARK in TCC.EXE are not known (carry.tsv
  has the mark absent).
- Not started: ENCODE_ASM_INSTRUCTION, ENCODE_ASM_SYMBOL, ENCODE_ASM_SYMBOL_ALT (the
  assembler's encoder, rewritten in 1.01), APPEND_TYPE_SPELLING, COLLECT_MACRO_ARGUMENTS.

Stage 10c part 4 fixes what kept 10 of those back, and carries 90 more similar ones (output
38, driver 21, types 31): 100 in all. The blockers:

- **Overlay recording** (C12SPECIAL, C12CONSTRUCT, C12COPY, TYPE_APPLY): record.py found a
  stub's overlay through link.py's paragraph index, which maps stub 078C to segment-table
  entry 51h, an empty one; the stub is entry 53h's. Seven ovr053 functions
  (SET_FUNCTION_SYMBOL_TYPE, DECLARE_TYPEDEF, DECLARE_FUNCTION, DECLARE_VARIABLE,
  MERGE_FUNCTION_DECLARATION, PARSE_DECL_INITIALIZER, PARSE_EXTERNAL_DECLARATIONS) were
  being recorded at the stub's `int 3Fh`, which never runs. record.py now finds the stub by
  its own paragraph.
- **A 3-byte struct returned in registers** (BCC_STMT_BEGIN, PARSE_TYPE_MODIFIERS): TC++ 1.01
  returns `struct C16Spec` in DX:AX (`retf 4`, DH the caller's), where BCC 2.0 used a hidden
  far pointer. genadapters.py's RETURN_OVERRIDES now give both a u32 return, and the C
  builds DX:AX, keeping the argument's high byte.
- **A static the recorder must run through** (SUBSTITUTE_PARAMETER, SUBSTITUTE_LVALUE_PARAM):
  1.01's INLINEXP.C calls its static EXPR_REGISTER_NEED (ovr090:04AB, the parameter's index
  in the map), a name protos.h gives FLOWBLK's near function. The translation calls it
  `param_index`, and record.py's RUN_THROUGH keeps the recorder going through it.
- **A stack address passed down** (STCVT3): its STCVT4 stand-in gets a pointer to TCC.EXE's
  own stack word. replay.c's `mapped()` now maps an address at or above the entry SP only
  below the caller's arguments, and only through a mapping whose original address is also
  above the entry SP.
- **The region marks** (INIT_MEMORY_MANAGER): TCC.EXE pushes the stub paragraphs 08D3h and
  08DAh (segment-table entries 78h and 7Ah), read in its code. 1.01 has no DOS-extender
  branch.

What the 90 found, beyond the kinds above (each in its file's header comment):

- **More records padded under -a**: the segment record 1Ch (objsegs.c; 2.0 1Bh); a
  pseudo-register entry 8 in C9TOKENS (inittype.c; 2.0 7); 1.01's OptionBlock 86h bytes
  (options.c; 2.0 90h); a C tag's size word at 4 (csymtab.c; 2.0 3); the C type record's
  fields TYPE_C_TARGET 4, TYPE_C_PTR_BASE 6, TYPE_C_ELEMENT 8 and the struct and huge bytes at
  Ah (typerec.c, written from 1.01's source); TOKEN_TEXT_BUFFER's clear 1086h (initpool.c;
  1083h).
- **No tag body for enums**: an enum's base and member list are in its type record
  (typesize.c, debugrec.c; TAG_ENUM_BASE, TAG_MEMBERS).
- **The heap limit in paragraphs**: COMPILE_ONE_FILE keeps 6250 free, BEGIN_SESSION 8437, the
  shortfall shifted left by 4 to bytes (2.0 100000 and 135000 bytes).
- **TCC's addresses** where bc20/port's C named BCC's: the region-mark stubs 091Dh, 0994h,
  08DAh, 0991h (options.c; COMPILE_ONE_FILE's code pushes segment-table entries times 8,
  87h, A1h, 7Ah, A0h, which the overlay's fixups make stub paragraphs), the wildcard
  callback 050Ah (drvlink.c), the saved vectors
  DS:589A, 589E and the Ctrl-C and Ctrl-Break handlers (rmain13c.c), COMMAND_OPTION_TABLE
  DS:1704 (options.c).
- **What 1.01 does not have**: Windows mode (PATH_PROCESS, BEGIN_BACKEND_PHASE,
  INIT_SEGMENT_NAMES, COMPILE_ONE_FILE, the OMF writers), precompiled headers
  (RECORD_SOURCE_NAME, OPEN_SESSION_SOURCE), POOL_HASH (INIT_POOLS_AND_KEYWORDS,
  TYPES_COMPATIBLE, TYPE_RECORDS_COMPATIBLE), a fourth replay stream (INIT_PARSER),
  __BORLANDC__ and __BCPLUSPLUS__ (__TURBOC__ is 0x0296, __TCPLUSPLUS__ 0x0100),
  FIND_EQUIVALENT_TYPE in C9POINTER, the search for an earlier declaration in C9NAMED and
  C9INTRINSICS, MODE_HOOK for _stklen's type (DECLARE_NAMED_GLOBAL), a pool copy of the .asm
  path (CREATE_ASM_OUTPUT), DEFAULT_SOURCE_EXT (the extension by OPTION_FLAGS).
- **Other statements**: MERGE_DECLARED_TYPES takes the second type whenever the first has no
  parameter list; SIZE_OF_TYPE_CHECKED has no enum case; C10PROMOTE replaces a struct by its
  body record; TYPES_COMPATIBLE has no test of references to arrays of different counts;
  WRITE_LINKER_NAME puts '$' after the name (2.0 '@' before); EMIT_DB_DATA writes before it
  tests; the data buffer grows by delta+400h with no clamp.

C10DEFAULTS and C10PROMOTE (TYPESIZE.C statics) have no recorded call over the corpus; they
are not checked.

Left in part 4, each with its reason (the functions stay stand-ins):

- Not started (heavy): ENCODE_ASM_INSTRUCTION, ENCODE_ASM_SYMBOL, ENCODE_ASM_SYMBOL_ALT,
  APPEND_TYPE_SPELLING, COLLECT_MACRO_ARGUMENTS; EMIT_ASM_INSTRUCTION and EMIT_ASM_OPERAND
  (many opcode numbers renumbered).
- Output, read but not carried: DUMP_ALL, DUMP_FINISH, DUMP_NODE, DUMP_ONE,
  NEEDS_CPP_MANGLING, EMIT_ASM_SYMBOL_NAME, EMIT_ASM_FUNCTION_DEBUG (1.01 has no tag body
  pool there, restructured class tests, other SC_LOCAL_STATIC handling), and DEBUGREC.C's
  BCC_SYMBOL_SWEEP, BCC_TYPE_EMIT_SPECIAL, EMIT_DEBUG_CLASS, EMIT_DEBUG_GLOBALS,
  EMIT_DEBUG_METHOD_TYPE, EMIT_DEBUG_SCOPE_SYMBOLS, EMIT_DEBUG_STRUCT_MEMBERS (bc20/port's C
  reads 2.0's raw offsets throughout; to be written from 1.01's source).
- HANDLE_SUBTABLE_OPTION (driver): carried and taken out again; a recorded call reaches an
  option handler at 0000:0DC2 that names no known function, which the replay cannot answer
  for (173 of 174 calls matched).
- Driver: READ_CONFIG_AND_ARGS, RUN_LINKER, APPLY_OPTION, BCC_SET_OPTION_LIBRARY,
  HANDLE_EXT_MEMORY_OPTION, C9CLASS, C9MEMBER, C9SCALAR, C9TYPES (larger 1.01 rewrites).
- Expr: all 74 (not started; carried in part 5).

A translation's callers recorded before it was translated hold its calls as stand-in
answers, not its own callees: their replays fail until they are recorded again
(REPORT_DIAGNOSTIC_AT, after typespel.c's functions were carried). `record.py --all` after
a carry makes them whole.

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

Stage 10c part 5 carries the similar ones of expr (all 74) and 34 of parser's 64, each from
bc20/port's C read beside 1.01's source: 108, with 10 functions they reach that have no
TCC.EXE symbol or no carry.tsv row (exprdisp.c's four C78 helpers, inlinexp.c's
COUNT_SYMBOL_USES and PARSE_INLINE_IF, unaryop.c's C6PRE and C6KIND, BUILD_LOGICAL_NOT,
LOWER_EXPRESSION). What it found:

- **Statics with no symbol run through.** A 1.01 static with no TCC.EXE symbol (carry.tsv's
  `-` or absent) cannot be a recorded child: the recorder runs through it, so its caller's
  records hold its callees, and the port must translate it as a helper. ANALYZE_EXPRESSION
  and the inline expander failed (calls to C78_apply_value_type's and PARSE_INLINE_IF's
  callees where the port's stand-in made none) until they were; then 200 of 200. They are
  static and lowercase in the port (as part 4's `param_index`): `record.py --all` records
  every non-static name protos.h declares and stops at one TCC.EXE has no offset for. As
  statics they also left the set record.py's `boundary()` walks through, so a full
  re-record stopped no longer at their callees (CAST_EXPRESSION run through, its
  DEREF_REFERENCE_EXPR recorded instead: 40 functions, ANALYZE_EXPRESSION's callers, short
  of 200 of 200). record.py's RUN_THROUGH now names them, and `boundary()` walks through
  RUN_THROUGH as through the port's own definitions (a recorder fix: the records again
  stop where the port's helpers call stand-ins).
- **Two latent errors in earlier carries.** lowerexp.c's REAL_ONE_P was BCC.EXE's address
  (DS:09B7); TCC.EXE's 1.0 is at DS:0960. No record shows it: MAKE_STEP_CONSTANT's 200 calls
  match both ways (a control in CHECKING.md). exprchk.c's report_kind used 2.0's message
  numbers (1.01's are one lower).
- **A 3-byte structure copied whole under -a**: DECLARE_TYPEDEF and NEW_DECLARATOR_NODE copy
  their `struct DeclarationAttributes` and `struct C16Spec` arguments, 4 bytes in 1.01,
  into the record, the caller's pad byte included (DECLARE_TYPEDEF: 191 of 194 until then,
  `byte 3DFD5 is F4, TCC.EXE left 00`). genadapters.py's STRUCT_ARGUMENTS now pass both
  high words whole (u16), as part 4 did for PARSE_POINTER_DECLARATOR, and classdef.c passes
  MEMBER_DECL_ATTRIBUTES' high word. Not a looser comparison: the byte is now compared.
- **Expr, 1.01 differences** (each in its file's header comment): no context or mode
  argument to the unary builders and checkers; C type kind at TYPE_C_KIND (0), STBIN5's
  target at TYPE_C_TARGET (4; 2.0 3); TYPECHECK_OPERATOR's flags at op-8 and compound
  widening by kind; a comma simplified by SIMPLIFY_BINARY (2.0 SIMPLIFY_COMMA); SIMPLIFY_MEMBER
  always a size_t offset; an enum's base in its type record; BUILD_ADDRESS_OF with no -ss
  test, a byte SYM_FUNC_FLAGS and message 181 (2.0 0xB6); the inline context 6 bytes and
  its map B0h; STUNARY leaving no type after the sizeof-bitfield error (TCC.EXE then reads
  an unset stack word, which the port starts at 0).
- **Parser, 1.01 differences**: IS_PAREN_TYPE_NAME takes no argument; BCC_PARSE_QUERY does
  not consume the ')'; SCAN_DECLARATOR skips "name :" first; the token record's name at 10;
  a 14-byte DCLR node; no saved flag around the for step; PARSE_RETURN leaves analysis to
  APPEND_RETURN_JUMP_BLOCK; MERGE_FUNCTION_DECLARATION has no default-argument check;
  BEGIN_FUNCTION_BODY clears 52h bytes; BEGIN_BACKEND_OUTPUT's code segment is always kind
  1; no "file must contain a declaration" or "array variable is near" checks.

Left in part 5, each with its reason (the functions stay stand-ins):

- Parser, larger 1.01 rewrites (diffs of 125 to 950 lines against 2.0's source):
  PARSE_RECORD_SPECIFIER, ACCEPT_TYPE_WORD, LOOKUP_OR_DECLARE_TAG, DECLARE_TAG_SYMBOL,
  NEW_RECORD_TYPE, PARSE_DECLARATOR, ATTACH_DECLARATOR_BASE, PARSE_FUNCTION_DECLARATOR,
  PARSE_ARRAY_DECLARATOR, PARSE_POINTER_DECLARATOR, PARSE_DECLARATION, BCC_STMT_PARSE_NEXT,
  DECLARE_VARIABLE, INIT_COMPILER_TABLES; PARSE_ASM_STATEMENT (1.01 restarts the compile
  through the assembler).
- Parser, not reached for time (diffs of 40 to 100 lines): C0DECL, BCC_LEX_TOKEN,
  BCC_STMT_MEMBER_NEAR, PARSE_KR_PARAMETERS, SCAN_FILE_SYMBOLS_C, PARSE_PARAMETER_LIST,
  COMPILE_FUNCTION_DEFINITION, DECLARE_PARAMETERS, PARSE_DECLARATOR_TREE, BCC_STMT_ALLOC,
  PARSE_PARAM_LIST, BCC_STMT_BUILD, SCAN_ASM_TOKEN, STINIT, INIT_SCALAR.
- Driver: the 10 of part 4, not started (9 carried in part 6).

Stage 10c part 6 writes the rest of parser (30), driver 9, inlasm's ENCODE_ASM_SYMBOL and
ENCODE_ASM_SYMBOL_ALT, diag's APPEND_TYPE_SPELLING, lexer's COLLECT_MACRO_ARGUMENTS and 51 of
cpp's 156 from 1.01's source, the truth, with bc20/port's C read beside it, plus 23 statics
they reach: 117, 1208 in all. Each file's header names them, and the comment above each
function its 1.01 differences. What it found:

- **1.01 names for recorded functions.** Several symbols that tcc/symbols.tsv marks
  provisional are other names of functions TCC.EXE records under another one, the same
  stub entry: BCC_TYPE_FINISH_FAR is TYPE_DISPATCH, BCC_DECL_CASE0/2/3/4 are TYPE_APPLY,
  TYPE_ARRAY, TYPE_RECORD and TYPE_VIRTUAL, C11_EXPECT is TREE_ASSERT (TASSERT.C),
  TYPE_OFFSET_FAR is TYPE_OFFSET, TYPE_LOOKUP_FAR is TYPE_LOOKUP, PARSE_CONSTANT_EXPR_VALUE is
  CONST_EXPR_VALUE_BODY (overlay ovr115). The port calls the recorded name, the 1.01 name in
  a comment beside it; the replay had said `calls BCC_TYPE_FINISH_FAR where TCC.EXE called
  TYPE_DISPATCH`.
- **Three more near statics with no symbol** (part 5's finding): CPPSCOPE.C's
  ALLOC_TYPE_RECORD, CTORBODY.C's CTORBODY and CDECL.C's BCC_STMT_CHECK_TYPE_NEAR, now
  cppscope.c's alloc_type_record, ctorbody.c's ctorbody_101 and cdecl.c's
  check_type_near_101, and in record.py's RUN_THROUGH. IMPLMEMB (IMPLMEMB.C) is one too, but
  only C12SCAN, not carried, calls it: left out, as record.py stops at a name TCC.EXE has no
  offset for.
- **Pseudo-register entries of 8 bytes** in INIT_COMPILER_TABLES as everywhere else in 1.01
  (2.0: 7): BCC_SYMBOL_CREATE got the wrong name pointer until then.
- **The C16Spec pad byte.** Callers fill only the specifier's three fields; the fourth byte
  is whatever the stack held, and PARSE_DECLARATOR copies it on. PARSE_DECLARATOR,
  PARSE_PARAM_LIST, PARSE_KR_PARAMETERS and PARSE_DECLARATION now mark it unset
  (UNSET_BYTES), so the replay takes TCC.EXE's byte, as it does for any unset stack byte
  (`byte F00xx is F4, TCC.EXE had 02` before). C0DECL copies a whole record and needs none.
- **An unset flag TCC.EXE branches on.** After a multiple declaration
  MERGE_FUNCTION_DECLARATION does not set DECLARE_FUNCTION's `changed` byte, and TCC.EXE
  then tests stack garbage, which was not 0 in any recorded call. extdecl.c gives the byte
  the scratch fill, F4h, the same any unset byte reads in the port; with 0 (what was left
  there once more of the parser ran natively) BEGIN_SESSION and COMPILE_FILE_REPORT_ERRORS
  fail. A known divergence of the native port, not a looser comparison: the byte is not
  compared, only what follows from it, and that matches.
- **ADD_UNIQUE_PARAM's record copied whole**: 1.01 copies the 10-byte record with its pad,
  so genadapters.py passes its "used" word whole (u16), as part 5 did for DECLARE_TYPEDEF.
- **Cpp, 1.01 differences** (each in its file): the tag's fields in the type record itself
  (members 8, symbol 0Eh, bases 14h, vtable size 18h and symbol 1Ah, this type 1Ch, own size
  1Eh, class flags a byte at 20h), a BASE record of 10 bytes, messages 215, 181 and 257, no
  '0' mangling marker, no member cache, no C13_ORDER_BANK, CREATE_TYPE with no tag body,
  SYM_GLOBAL_FLAGS a byte.

Left in part 6, each with its reason (the functions stay stand-ins):

- HANDLE_SUBTABLE_OPTION (driver): part 4's unknown handler at 0000:0DC2.
- ENCODE_ASM_INSTRUCTION (inlasm): not in 1.01 as such.
- Cpp, 105 not reached for time; IMPLMEMB with C12SCAN (above).
- PARSE_ERROR_DIRECTIVE has no record (CHECKING.md).

## What does not fit yet

- `INNER_BODIES` and the functions with no offset in TCC.EXE (above; stage 10c part 2
  found three more as carried functions called them).
- The variadic functions' translations (diag/fatal.c, errrept.c, warnrept.c,
  rtl/dprintf.c): until then their calls are stand-ins (`stand_in_variadic`).
- `tools/genstack.py`, `nativetest.py`, `golden.py`,
  `gametest.py`, `native/`: not carried. The stack model will need TCC's stack limit:
  bc20/port's recorder measures BCC's `cmp sp,8F0Ch` (EMU2_RECORD_SP's K lines are that
  instruction's), and TCC.EXE's stack is DGROUP 8670h-9E70h.
- 1.01's own code: where TCC.EXE differs from BCC.EXE (carry.tsv's similar and changed
  rows, the `1.01:` comments in `../tcc/src`), bc20/port's translation is a start, not the
  answer. Of bc20/port's 1653 translated names, 1534 are defined in `../tcc/src`
  (carrylist.py counts 1536, TASM procedures included): 1208 are carried, every one whose
  code carry.tsv calls the same, the 787 similar ones above and the statics and rowless
  functions they reach; left are 260 similar (codegen 137, cpp 105, output 16, driver 1,
  inlasm 1; the heavy ones of part 3 among them), and the absent ones and those with no
  carry.tsv row not reached.
