# What comes from bc20/port, and what changed

The port starts from bc20/port as `../tcc` started from bc20/bcc: its files are carried and
changed only where TCC.EXE differs from BCC.EXE. This note lists each file and why it
changed, and what of bc20/port does not fit TCC.EXE yet.

## Carried unchanged, or with names only

| File | Change |
|---|---|
| `include/calls.h`, `hostjmp.h`, `ldouble.h`, `longops.h`, `overflow.h`, `setjump.h`, `variadic.h` | none |
| `include/port.h` | `DGROUP_PARA` 09D9h (TCC.EXE's DGROUP paragraph; BCC.EXE's is 0DEFh); the opening comment |
| `replay/replay.c`, `replay.h` | messages say TCC.EXE; `mapped()` maps only the replayed call's own frame (below its entry SP) onto the scratch area, not its callers' frames above it (stage 10c part 2: 1.01's EXPAND_INLINE_CALL passes a 6-byte context in its frame that lies within 256 bytes of a scratch local of PARSE_INLINE_STATEMENTS, and was read from scratch); a call during which the emulator ran a DOS or BIOS call (`BIOS n`) leaves the 6 bytes below its lowest SP out of the final comparison (a timer interrupt's FLAGS, CS and IP, which emu2-trace counts as written: LEAVE_LOOP_WEIGHT, 8 instructions, failed 1 of 200 so); after stage 10e each replayed call starts native/stack.c's model at its recorded SP (`include/stack.h`) |
| `replay/functions.c` | bc20/port's four hand-written adapters, for the variadic diagnostics and `RTL_DPRINTF`, came with their translations in stage 10e; until then `stand_in_variadic` answered a carried function's call of one of them from the recording (bc20/port had them all translated and needed none; it stays for a variadic original whose `_ARGS` form src/ lacks, of which there are none now) |
| `src/port/runtime.c` | the native build's scratch-fill switch is `TCC_SCRATCH_FILL` (stage 10e) |
| `tools/check.sh` | none |
| `tools/segorder.py` | GET_PREPARED_SYMBOL counted as a call that cannot allocate (`PURE`): it is not translated yet, so src/'s call graph cannot show that it is a leaf that reads one pool word |
| `tools/coverage.py` | runs each step as record.py does (TURBOC.CFG, source bytes and date, TASM.EXE) and reads only the TCC process's coverage file |
| `tools/inject.py` | a code segment is link.py's segment-table index; DGROUP is segment 0A70h in emu2 (BCC's 0E86h); a call whose stack went below TCC's STACK_LIMIT (892Ch; BCC's 8F0Ch) is left out; sources staged as record.py stages them; only the TCC process's record is read; prints how many calls it left out and why; leaves out a call whose expression node argument is no node (after stage 10e, below) |
| `tools/aliascheck.py`, `genheaders.py`, `genglobals.py` | read `../tcc` for `../bcc` |
| `Makefile` | adapters remade when `../tcc/toolchain/TC101/BIN/TCC.EXE` is installed (and, stage 10e, when native/ changes); the native build `build/tcc` (stage 10e); the library, `lib`, `shlib` and `smoke` (stage 10g) |
| `native/image.h` | none |
| `native/` (stage 10e) | native.c, heap.c, stack.c and native.h adapted to TCC.EXE, `tools/nativetest.py` and `genstack.py` carried: [NATIVE.md](NATIVE.md#from-bc20port) |
| the library (stage 10g) | `native/lib.c`, `explain.c`, `include/tcc101.h`, `explain.h`, `tools/tcc101run.c`, `golden.py`, `smoke.sh`, native.c's library mode, nativetest.py's `--lib`, and the EXPLAIN lines in five codegen files: [LIBRARY.md](LIBRARY.md#from-bc20port) |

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
  REPORT_AND_SKIP's. Stage 10d: it also finds a definition whose name is inside a
  function-pointer declarator (RTL_GETVECT), which genadapters' pattern misses.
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
  for the carried functions that test the stack (SUBSTITUTE_PARAMETERS). After stage 10e it
  compares native/stack.c's virtual SP under replay too (bc20/port's did nothing there): the
  Makefile links stack.c and its table into build/replay and compiles the translations
  with `-finstrument-functions`, and replay.c starts each call at its recorded SP and puts
  the model's depth back on a long jump.
- `tools/record.py --sp` passes `EMU2_RECORD_SP_LIMIT=892C` (after stage 10e).

## Generated from `../tcc`

- `include/fields.h`, `msg.h`, `token.h`, `kind.h`, `exprop.h`, `pool.h` (`genheaders.py`):
  1.01's field offsets, message numbers and pools. Five pools POOL.H names have no global
  in 1.01 (MACRO_SNAPSHOT, PCH_DEPENDENCY, PCH_INDEX, PREAMBLE, QUEUED_WORD): genheaders
  lists them; no translation may use them.
- `include/codeop.h`, `backend.h` (`genheaders.py`, stage 10c part 8): 1.01's CODEOP.H and
  BACKEND.H constants (code ops, operand kinds, register numbers, jump kinds, the op
  descriptor's offsets), copied as genheaders copies the other headers' constants; BACKEND.H's
  `LOW_WORD`, `HIGH_WORD` and `VOLATILE_*` macros are left out (they name the 16-bit
  compiler's registers).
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
| similar, cpp left in part 6 | differs (statements) | 111 | all (stage 10c part 7, written from 1.01's source), with 24 statics they reach |
| similar, in codegen | differs (statements) or renamed | 137 | all (stage 10c part 8, written from 1.01's source) |
| similar, left (output 16, driver 1, inlasm 1); absent; no row | differs (statements), renamed, or 1.01's own | 100 | all but GENERATE_CALL (stage 10c part 9, written from 1.01's source; below), with the statics they reach |
| absent or renamed, and 1.01's own (no bc20/port counterpart) | differs, renamed, or 1.01's own | 9 | all that TCC calls (stage 10d, written from 1.01's source; below) |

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
- Cpp, 105 not reached for time; IMPLMEMB with C12SCAN (above). All carried in part 7.
- PARSE_ERROR_DIRECTIVE has no record (CHECKING.md).

Stage 10c part 7 writes the rest of cpp from 1.01's source, bc20/port's C read beside it:
111 functions (access 4, baseconv 7, classdef 21, clsmemb 5, cppcall 10, cppcast 1, cppctor
11, cppexpck 4, cppexpr 3, cppfinal 8, cppinit 5, cppscope 1, ctorbody 2, implmemb 4, mangle
3, membptr 1, overload 6, specmemb 6, and two new files, funcdecl.c 7 and inlinebd.c 2)
and 24 statics they reach: 135, 1343 in all. Each file's header names them, and the comment
above each function its 1.01 differences. What it found:

- **IMPLMEMB carried.** IMPLMEMB.C's near static IMPLMEMB, which part 6 left out with its
  only caller C12SCAN, is implmemb.c's implmemb_101 and in record.py's RUN_THROUGH (the
  recorder stopped with `not in the matched tree: IMPLMEMB`).
- **TOKEN_IS_TYPE_START is TOKEN_IS_TYPE_START_BODY.** The far entry in overlay ovr115 leads to
  the body tokcheck.c translates, and the recorder runs through it, so a caller must call
  the body: TYPE_OPERATOR, TYPE_CLASSIFY (and TYPE_DISPATCH through them) said `calls
  TOKEN_IS_TYPE_START, where TCC.EXE called LEX_NEXT_TOKEN`. cppexpr.c's two calls, which no
  recorded call reached, call the body too now. TYPE_LOOKUP_FAR is TYPE_LOOKUP as part 6
  found: PARSE_OBJECT_INIT, LIST_PARSE, TYPE_DECLARE and TYPE_CLASSIFY call TYPE_LOOKUP.
- **A replay mapping fixed** (replay/replay.c, `mapped`): a byte of the original's stack goes
  to the translation's scratch through the nearest pointer below it the translation passed,
  not the first within 256 bytes. The scratch area grows up where the stack grows down, so
  C13WALK's `count` lies just below C13BUILD's slot table in TCC.EXE but above it in the
  scratch area; C13INHERITED's writes into the table went through `count`'s mapping, and
  C13BUILD and C13CLASSES replayed 0 and 124 of 200 (`calls MAKE_SYMBOL_NODE with argument 1
  = 128, TCC.EXE passed 1FCE`). Not a looser comparison: the same bytes are compared, now at
  the right place.
- **Known divergence: C14ARGUMENTS's search.** 1.01 keeps the parameter types already
  mangled in a local array, `seen[1..35]`, with the count in the stack word just past it
  (`seen[36]`), and its search for an earlier equal type has no bound but the count. A 36th
  parameter's type is stored over the count (the port does the same), so from then on the
  count is a type record's offset and the search reads on past the array into TCC.EXE's
  stack (saved registers, the return address, the caller's frame). The port's array holds
  the count as its word 36 too, and its search stops there (`search <= 36`): what TCC.EXE
  would compare beyond is stack contents the port does not have. Only a function with 36 or
  more parameters (after this and a hidden one) can tell; no recorded call has one, and all
  200 match.
- **Cpp, 1.01 differences** (each in its file): TYPE_RESOLVE returns the slot, not the
  function; no dynamically dispatched functions, huge classes or local-class checks; TYPE_PATH
  keeps the modifiers in its caller's set (no scratch parameter) and stores each
  PARSE_TYPE_MODIFIERS result whole, the pad byte with it; PARSE_DECLARATOR has no last
  modifier result; TYPE_VIRTUAL puts the static member in its segment itself; the
  friend list in the type record (word 12h); C13BUILD's slot table a 128-record local array;
  the inline body's token records 14h bytes and its context 52h; FUNCTION_DEF_POSITION a long.

Left in part 7: no similar cpp function. BCC_TYPE_LINK (FUNCDECL.C) has no carry.tsv row and
is not translated; COPY_VECTOR_ELEMENTS and BCC_TYPE_FINISH have no call over the corpus
(CHECKING.md).

Stage 10c part 8 writes codegen's similar functions from 1.01's source, bc20/port's C read
beside it: all 137 (bitfield 4, blklayot 5, cgcall 3, cgdriver 1, cgexpr 15, codenode 4,
codepass 11, crossjmp 3, emitinsn 8, flowblk 9, frame 7, intrins 3, jumpopt 4, peephole 4,
regalloc 15, regvars 3, saveregs 13, stmtblk 4, storage 8, switch 6, and seven new files:
cgoper.c 2, codeop.c 1, emitbin.c 1, emitblk.c 1, emitfpu.c 1, emitfunc.c 1, emithelp.c 1),
1480 in all. Each file's part 8 comment names them, and the comment above each function its
1.01 differences. What it found:

- **codeop.h and backend.h generated.** `tools/genheaders.py` writes `include/codeop.h` and
  `include/backend.h` from 1.01's CODEOP.H and BACKEND.H with their constants (`OPC_*`,
  `OPDF_*`, `COPF_*`, `CNK_*`, `CNF_*`, `RHA_*`, `REG_*`, `OPK_*`, `JMP_*`, `OPINFO_*`), as it
  did for the other headers; BACKEND.H's `LOW_WORD`, `HIGH_WORD` and `VOLATILE_*` macros, which
  name the 16-bit compiler's register halves, are left out. 1.01's code ops from 7Dh up are
  one lower than 2.0's (no POPF), so codegen's 2.0 numbers were replaced by these names.
- **Entry names are their bodies.** As in part 7, the recorder names a call by the
  definition at its address, so callers call EMIT_BLOCK_INSTRUCTIONS,
  EMIT_EVAL_STACK_INSN, EMIT_HELPER_CALL_FOR_NODE, EMIT_REG_ASSIGNED_BINARY and
  EMIT_REGISTER_HISTORY, not their `_ENTRY` names, and GENERATE_FUNCTION_CODE calls the
  overlay passes (RESOLVE_JUMP_TARGETS, CROSS_JUMP_PASS) directly, not their `_STUB` names.
- **Records remade after their callees.** A record made before a callee was translated
  holds the callee's calls as its caller's; GENERATE_FUNCTION_CODE replayed 0 of 200 against
  such a record and 200 against one made after. The part's functions were replayed against
  records made after the last translation, or recorded again where they failed so.
- **Known divergences (unset values).** As GEN_DEREF_FAR_ADD_ASSIGN's high word:
  GENERATE_BITFIELD_INC_DEC returns a value it never set on one path (UNSET_RETURN);
  GENERATE_ADDRESS_OF returns an unset high word for a near address of `...` and an unset
  pair for a mode that is no pointer kind; FREE_REGISTER_FROM returns an unset local after
  REPORT_FATAL, which never returns (the port returns 0 after `fatal()`). Replay does not
  compare those registers.
- **Not reached.** EMIT_HELPER_CALL_FOR_NODE has no call over the corpus (no record); it is
  translated from 1.01's source and checked only through its callers' records.
- **Codegen, 1.01 differences** (each in its file): the operand record of 10 bytes (kind 0,
  seg 2, index 3, reg 4, value 6, symbol 8); register-history records of 10 bytes (2.0: 9);
  NEW_CONSTANT_NODE's value given high word first; huge pointer arithmetic, ++ and -- always
  through helpers (no `__AHSHIFT`); a 32-bit store writes the low word first; byte division
  keeps the register copy as dividend; no `_FLAGS` assignment and no POPF; EOP_KEEP_LEFT
  generated in GENERATE_EXPRESSION; the stack check without a Windows test;
  GENERATE_DEREF_OF_ADDRESS's large objects read with one load op; GENERATE_STRUCT_ASSIGN
  returning 0 when the value is not wanted; ADD_REGISTER_REQUEST's non-live value only
  lowering an existing request; EMIT_INSN_REG_REG pushing and popping segment registers
  without testing that they differ.

Left in part 8: no similar codegen function. Output's 16 similar ones (debug information and
assembly listing: ASMEXTRN.C, ASMSYMS.C, ASMTEXT.C, DEBUGREC.C) not reached for time.

Stage 10c part 9 ends 10c. It writes from 1.01's source, bc20/port's C read beside it, the
last similar ones, the absent ones (carry.tsv: absent, 2.0 has the function but TCC.EXE's
code matched none) and those with no carry.tsv row: 100 (debugrec 11, asmsyms 5, asmextrn 3,
asmtext 2, asmcode 1, options 3, funcdecl 1, exprpool 23, lexer 9, namepool 2 (a new file),
outinit 1 (a new file), preproc 3, opprec 3, exprpars 2, exprchk 2, cppfinal 6, symscanc 2,
and one each in simplify, typesize, asmdata, stmtblk, omfwrite, typerec, constfld, csymtab,
declspec, bytepool, cgcall, codepass, cppscope, mangle, baseconv, clsmemb, asmstmt, specmemb,
inittype; objsegs 2), 1580 in all. Each file's part 9 comment names them, and the comment
above each function its 1.01 differences. What it found:

- **The unknown option handler.** Part 4 left HANDLE_SUBTABLE_OPTION because a call reached a
  handler at 0000:0DC2 that named no function. It is ovr100:0DC2, HANDLE_EMS_OPTION (OPTIONS.C;
  its table is in DGROUP.ASM), an option handler with no target table row. `tools/record.py`'s
  INNER_BODIES gives it its offset (DEFINE_COMMAND_LINE_MACROS + 60h), as for the other
  rowless statics, and so for two more: BEGIN_SOURCE_FILE (COMPILE_C_SOURCE + 2EAh, its near
  call) and HANDLE_NEGATED_FLAG_OPTION (HANDLE_WARNING_OPTION - 3Ch: ovr100:0408, after a
  switch table; the source's comment says 03F8). Each entry only names code that is already
  there; the prologue assertion checks each one, and no comparison changed.
- **Calls by the definition reached.** As in parts 7 and 8: INIT_CODEGEN_POOLS calls
  CREATE_ASM_OUTPUT, not its overlay stub CREATE_ASM_OUTPUT_FAR (replayed 93 of 200 against
  the stub's name, 200 after).
- **Records remade after their callees.** CREATE_TEMP_SYMBOL, CREATE_LOCAL_TEMP,
  SAVE_EXPR_IN_TEMP, CLASSIFY_IDENTIFIER, BCC_LEX_RESTORE and LEX_NEXT_TOKEN failed while
  BCC_SYMBOL_CREATE, EMIT_DECIMAL and COMMENT_BLOCK were stand-ins (their calls missing from
  the records); with those translated they match all, LEX_NEXT_TOKEN after being recorded
  again.
- **Known divergences (unset values).** EMIT_DEBUG_STRUCT_MEMBERS: TCC.EXE reads its `gap`
  local unset for a union's bit field; the port starts it at 0 (no recorded call sees the
  difference). PARSE_CONSTANT_EXPR: the node is unset in the original on a mode that sets
  none; the port starts it at 0. NEXT_POOL_CHARACTER keeps bc20/port's reading of the quote
  from the caller's DI (`reset + 1`, 0 when reset is 0).
- **Not reached.** TYPE_CHECK2 and FLUSH_PENDING_POOL have no call over the corpus; they are
  translated from 1.01's source and checked only through their callers' records.
- **1.01 differences** (each in its file): COPY_NAME_TO_BANK opens a new name bank when
  unit + length reaches FF00h (the bank index moves by four words, step and unit 1, used 0);
  BCC_SYMBOL_CREATE hashes `((h << 6) + first word + (last word << 3)) & 3FFh`; C7_TYPE_COMPAT
  has no reference-to-array branch; MAKE_POINTER_TYPE tests the class before the model, with
  no FIND_EQUIVALENT_TYPE; ADD_CV_QUALIFIERS copies a kind above TK_LDOUBLE by
  COPY_TYPE_RECORD; FIND_MEMBER_BY_NAME has no member cache; MERGE_DUPLICATE_BYTES is plain C;
  ADJUST_MEMBER_FUNC_PTR_BASE takes three parameters and always makes its temporary;
  SIMPLIFY_BLOCK_ZERO_CONSTS's copies are ops 96h/98h; CHECK_LOGICAL_OP and ANALYZE_COMMA_EXPR
  have no mode; C13SLOT..C13VIRTUAL fill the caller's slot table with the class offsets
  carried along; COMMENT_BLOCK and COMMENT_LINE are compiled C; INIT_CODEGEN_POOLS sets up 14
  pools (no queued-word pool); COMPILE_C_SOURCE and BEGIN_SOURCE_FILE have no precompiled
  header.

Left in part 9, for stage 10d: GENERATE_CALL (absent), which calls four register-argument
helpers 2.0 does not have (COUNT_REGISTER_ARGUMENTS, NEXT_REGISTER_ARGUMENT,
GENERATE_REGISTER_ARGUMENT, LOAD_REGISTER_ARGUMENT); 10d is 1.01's own functions with no
bc20/port counterpart (those, EMIT_INSN_VAR_REG, PARSE_INLINE_IF, POOL_SET_USED,
SCAN_FINISH, the two `_STUB`s and others in files whose sources mark no names) and the
assembly modules. CTORBODY, IMPLMEMB and BCC_STMT_CHECK_TYPE_NEAR, rowless names with no
offset of their own, are translated as the `_101` helpers of parts 6 and 7.

### Stage 10d: what is left, and where it goes

The list is every function `../tcc/src` defines (C and TASM procedures, as `tools/ready.py`
finds them through the target tables and symbols.tsv, and every other definition in its C
files) that `src/` does not define by its name: 232 after stage 10c, 14 of them already
translated under another name (the helpers below, and four TASM procedures inside float/'s C).
Each is placed by what bc20/port did with its counterpart, or, for 1.01's own, with the
nearest kind. The corpus coverage is TCC.EXE's (`../tcc/build-source/MODTRACE/coverage.tsv`).

**Translated in 10d** (from 1.01's source; checked as the rest, below):

| Function | File | 2.0 / bc20/port | Corpus runs |
|---|---|---|---|
| GENERATE_CALL | codegen/cgcall.c | 2.0's static GENERATE_CALL (carry.tsv: absent) | 55% |
| COUNT_REGISTER_ARGUMENTS, NEXT_REGISTER_ARGUMENT, GENERATE_REGISTER_ARGUMENT, LOAD_REGISTER_ARGUMENT | codegen/cgcall.c | none: 1.01's register calls (CC_REGISTER), which 2.0 dropped | 0% (GENERATE_CALL's records only) |
| REFINE_KIND_10_OPERAND_STUB | codegen/codeop.c | 2.0's static REFINE_KIND_10_OPERAND; 1.01 names it after its stub entry | 100% |
| EMIT_INITIALIZER_VALUE_FAR | codegen/initdata.c (new) | 2.0's static EMIT_INITIALIZER_VALUE (carry.tsv: absent under 2.0's name, so carrylist.py did not pair them) | 84% |
| SCAN_FINISH | preproc/preproc.c | 2.0's far copy BCC_SCAN_FINISH_FAR; 1.01's is the near function itself | 88% |
| COMPILER_MAIN_ENTRY | driver/rmain13c.c | 2.0's RMAIN13C | 94% |

9 functions, 1589 translations in all. What 10d found:

- **A latent error from stage 10c part 3** (declspec.c: PARSE_ENUM_SPECIFIER): `enum name`
  looked the tag up by the word at offset 9 of its copy of the token record, 2.0's place for
  the name; 1.01's 20-byte record has it at 10. The word read was the location's high byte
  and the name's low byte, so BCC_TYPE_PRIMARY walked a symbol chain from a name record that
  was none, reached F4F4h (the scratch fill of memory no call wrote) and never met its
  sentinel. No record showed it while TYPE_CLASSIFY and TYPE_CLOSE were stand-ins: an enum
  named inside a class body only reached the translation with stage 10c part 7, and then
  BEGIN_SESSION, PARSE_EXTERNAL_DECLARATIONS, COMPILE_FILE_REPORT_ERRORS, COMPILE_ONE_FILE,
  EXPAND_WILDCARDS, LG0A1 and PROCESS_FILE_ARGUMENT did not return on one corpus compile.
  With the name at 10 all seven, and PARSE_ENUM_SPECIFIER, TYPE_CLOSE and TYPE_CLASSIFY,
  match all 200 recorded calls.
- **A function the call graph did not see** (`tools/ready.py`): RVECT.C's RTL_GETVECT
  returns a function pointer, its name inside the declarator (`void interrupt (far * far
  pascal RTL_GETVECT(int))()`), which genadapters' definition pattern misses. With no call
  graph naming it, the recorder ran through it, and COMPILER_MAIN_ENTRY's records had
  RTL_SETVECT where the translation calls RTL_GETVECT (0 of 200). ready.py now finds such a
  definition too: the recording stops at RTL_GETVECT and replay answers it as a stand-in.
  Not a looser comparison: one more call is recorded and compared.
- **Entry names**: GENERATE_CALL calls the intrinsic generator through its overlay stub
  GENERATE_INTRINSIC_CALL_STUB, and the port calls the body, GENERATE_INTRINSIC_CALL, the
  name the recorder gives the call (as in stage 10c parts 7 to 9).
- **Not reached**: the four register-argument helpers run only for a call of a function
  declared with 1.01's register convention, which no corpus source does; they are checked
  only through GENERATE_CALL's records (the paths around them).

**Left out: nothing in TCC calls them**, as bc20/port leaves out POOL_SET_USED and
RETURN_MINUS_ONE_STUB (and STRING_APPEND_N, RTL_STRCHR): HIGHEST_SET_BIT, LOWEST_SET_BIT
(CODEOP.C publics with stub entries), EMIT_INSN_VAR_REG (EMITINSN.C's public where 2.0 has
EMIT_INSN_REG_STACK), IS_WORD_REGISTER (EMITINSN.C), COUNT_MASK_BITS (REGALLOC.C),
FPU_REGISTER_VARIABLE_SCORE (REGVARS.C), OBJ_WRITE_RAW_RECORD (OMFWRITE.C), and POOL_SET_USED
and RETURN_MINUS_ONE_STUB as in bc20/port. No source names them in a call, no code pointer
table holds them, and TCC.EXE runs none of their bytes over the corpus (0% in coverage.tsv).

**Already translated as helpers** (stage 10c parts 5 to 7, rowless statics the recorder runs
through): ALLOC_TYPE_RECORD, CTORBODY, IMPLMEMB, BCC_STMT_CHECK_TYPE_NEAR, COUNT_SYMBOL_USES,
PARSE_INLINE_IF and EXPRDISP.C's four C78 helpers.

**With a bc20/port translation, not carried yet**: the variadic diagnostics and printf,
REPORT_ERROR, REPORT_FATAL, REPORT_WARNING and RTL_DPRINTF (diag/errrept.c, fatal.c,
warnrept.c, rtl/dprintf.c in bc20/port); until then `stand_in_variadic` answers their calls.
Carried in stage 10e (below).

**The platform layer (stage 10e)**: what bc20/port did not translate as checked C but
replaced in `native/` (native.c, heap.c), its replay answering the calls from the
recordings: the heap manager and its banks (heap/: RHAPI.C, HEAPMAIN.C, EMSBANK.C, EXTBANK.C
and the HP*.C files, 124 C functions), the run-time library's DOS and console calls (rtl/:
RTL_OPEN, RTL_READ, RTL_WRITE, RTL_CLOSE, RTL_CREAT, RTL_LSEEK, RTL_EXEC, FINDFIRST, FINDNEXT,
DELETE_FILE, RTL_SETVECT, RTL_GETVECT, RTL_GETDATE, RTL_GETTIME, DOS_CALL_AH,
RTL_DOS_CALL_PTR, RTL_SEARCHPATH, SET_PROGRAM_TOP, SHRINK_MEMORY_FOR_EXEC,
RESTORE_MEMORY_AFTER_EXEC, RTL_DVPRINTF, _chmod; RTL_ATOI, RTL_STRCHR and STRING_APPEND_N are
already left out, nothing calling them), C0_TERMINATE, and the interrupt handlers RCTRL23 and
RIRQ1B (RMAIN13C.C).

**The assembly modules.** `../tcc/src` has 34 TASM files; bc20/port's precedent for BCC's
(roadmap step 5, "the TASM parts (80-bit reals, the inline assembler) in C") is a C
translation checked by replay for the routines the compiler computes with, and the platform
layer for the rest:

| Files | Procedures | Where |
|---|---|---|
| float/: I642LD, LD2DBL, LD2FLOAT, LD2I64, LD2LONG, LD2ULONG, LDARITH, LDCMP, LDRNDDBL, LDRNDFLT, LDUNPACK, LMULOVF, LONG2LD, RPOW10, RSTRTOD, ULONG2LD (16) | the 80-bit real routines | translated and checked (stage 10b, `src/float/`; RTL_LDOUBLE_UNPACK and RTL_LDOUBLE_ADDSUB are ldarith.c's statics, R12EXT and R12TRUNC, inner procedures of I642LD and LD2I64, are inside their callers' C, as in bc20/port) |
| rtl/RDIV, RLMUL, RLSHL, RLSHR, RSHAR, RCOPY, RSTACK (7) | Turbo C's helpers for long division, multiplication and shifts, structure copy and push (F_LDIV@, F_LXMUL@, F_SCOPY@, F_SPUSH@...) | none: the compiler emits calls to them for C operators, and the translations' C operators stand for them (shifts modulo 32: `longops.h`), as in bc20/port |
| rtl/RITOA10, RLTOA, RAHELP, ULDIV10 (4) | RTL_ITOA10, RTL_LTOA10, RTL_ULTOA10, RTL_UTOA10, the ltoa cores, RTL_ULDIV10 | platform layer, as bc20/port's native.c has RTL_ITOA10 (2.0's RMSET0.ASM) and RTL_DVPRINTF, their caller; RTL_ITOA10's calls are stand-ins in replay |
| heap/HPDOSIO, HPDOSDUP (2) | RH_DOS_OPEN, _CREATE, _READ, _WRITE, _SEEK, _DUP (HPDOSDUP is 1.01's own) | platform layer, with the heap manager's swap file |
| overlay/OVRMGR, OVRLOAD, OVREXMEM (3) | the overlay manager, C45_SETJUMP and C45_LONGJUMP, EMS and extended memory | platform layer: the native build has no overlays (bc20/port's heap.c has OVR_ENSURE_IMAGE_LOADED for the message texts) |
| driver/C0.ASM (1) | the start-up code | platform layer: bc20/port's native.c main() does what C0.ASM does |
| data/DGROUP.ASM (1) | the initial data | `native/image.c`, generated (`tools/genimage.py`, stage 10a) |

TCC.EXE has no inline assembler of its own (bc20/bcc's INLINASM.ASM, which bc20/port
translated, has no 1.01 counterpart), so no assembly module is left for a checked C
translation: those bc20/port's precedent puts in C are done, and the rest belong to the
platform layer.

### Stage 10e: the variadic diagnostics and the platform layer

**Translated** (from 1.01's source with bc20/port's C beside it, as bc20/port translated
them: the `_ARGS` form takes the argument block, `variadic.h`'s host form lays the block out
in scratch memory, and replay/functions.c's four hand-written adapters, carried, replay the
originals through the `_ARGS` forms):

| Function | File | 1.01 |
|---|---|---|
| REPORT_ERROR | diag/errrept.c | also stops when a warning limit is set and all the diagnostics so far reach it; message 60 (2.0: 61) |
| REPORT_FATAL | diag/fatal.c | no register copy of the number (no value changes) |
| REPORT_WARNING | diag/warnrept.c | the switch states read 310 bytes before WARNING_SWITCH_STATE by message number (2.0's WARNING_ENABLED_TABLE: 333); message 60 |
| RTL_DPRINTF | rtl/dprintf.c | none (carry.tsv: same) |

1593 translations in all. Each matches all its recorded calls (REPORT_ERROR 200,
REPORT_FATAL 23, REPORT_WARNING 200, RTL_DPRINTF 200). Their callers' older records end at
them, so those callers fail against records made before stage 10e (BEGIN_SESSION, 120 of
200, "calls RTL_DVPRINTF, where TCC.EXE called REPORT_ERROR"): with them translated, the
recorder runs through them to RTL_DVPRINTF and the message image, as bc20/port's
recordings do, and the records must be made again. Recorded afresh, ANALYZE_NEW_EXPRESSION,
C11BASE, C12SCAN, BEGIN_SESSION and REPORT_DIAGNOSTIC_AT match all 200 calls each.

**The platform layer**: `native/` and the native build, [NATIVE.md](NATIVE.md); the
functions of the list above that TCC reaches are native.c's and heap.c's, the others stay
stand-ins that stop the native build with their name.

**Found by the native build** (a first comparison with TCC.EXE, NATIVE.md):

- A latent error of stage 10c part 5 (opprec.c: top(), carried from bc20/port): the empty
  operator stack's code was 2.0's no-token code, 82h, where 1.01's TOK_NONE is 81h.
  STACK_PRECEDENCE_BY_OP is 82h bytes in 1.01, so [82h] is the next table's first byte, 7Eh,
  not 7Fh: at the end of every C++ expression the parser reduced an empty stack and
  reported "Expression syntax". The replay did not see it: TCC.EXE never reads that byte, so
  no record holds it, and the replay's memory there is not TCC's. With TOK_NONE,
  PARSE_EXPRESSION_PREC, REDUCE_OPERATOR and POP_OPERATOR match all their recorded calls.
- drvlink.c's RUN_LINKER walks the arguments with copies, so its parameters stay as they
  came across its C45_SETJUMP (the native build's compiler, with -finstrument-functions,
  warned they might be clobbered; no value changes, and RUN_LINKER matches its records).

**Found by checking records made after stage 10e** (each fix checked by putting the old form
back: the records fail as before):

- PARSE_DECL_SPECIFIERS (typedef name) and TYPE_CHECK2 copied a specifier in 2.0's 3 bytes.
  1.01 -a pads struct C16Spec to 4 and the struct copy takes the pad byte too, as
  NEW_DECLARATOR_NODE's (stage 10c part 5): with 3, `byte 105D5 is F4, TCC.EXE left 00`
  (PARSE_DECL_SPECIFIERS 198 of 200, TYPE_CHECK2's injected calls 0 of 56; with 4, all).
- EXPR_REGISTER_NEED is two statics, INLINEXP.C's far one and FLOWBLK.C's near one; the port's
  function is FLOWBLK's, but record.py took INLINEXP's offset (0 of 200, `AX is FFF4`).
  record.py's SAME_NAME now names the source whose static the port's function is; recorded
  at FLOWBLK's offset, 200 of 200.
- LIST_PARSE (classdef.c) passes ADD_UNIQUE_PARAM a base-list item whose pad byte after the
  used byte 1.01 never sets (its stack's garbage), and the whole record is copied: that
  byte of the new BASE record is marked unset, a known divergence (PARSE_EXTERNAL_DECLARATIONS
  calls 120 and 121, `byte 3200D is 00, TCC.EXE left 07`).
- C45_SETJUMP under replay: the harness could not follow TCC.EXE's long jump back into
  COMPILE_ONE_FILE (`call of C45_LONGJUMP did not return in TCC.EXE, but more calls follow`,
  COMPILER_MAIN_ENTRY on the asm restart and the error limit). setjump.h's replay form now
  takes a host setjmp beside the stand-in, and a recorded C45_LONGJUMP to a buffer still
  set and unchanged jumps back to it (replay.c, CHECKING.md).

Known divergences left at the end of stage 10e, both settled since (below):

- TCC.EXE's stack limit: a corpus compile whose expressions nest deep enough
  (g++.other/store-expr1.C: COMPILE_CONSTRUCTOR's ANALYZE_EXPRESSION recursion) reaches
  `_SP < 892Ch`, and TCC reports "Out of memory" (as an error) and long-jumps out. The port's
  STACK_CHECK did nothing under replay (the stack table was not measured), so the
  records of the calls around it failed: PARSE_EXTERNAL_DECLARATIONS calls 169 and 170
  (`calls RTL_DVPRINTF with argument 1 = A701084, TCC.EXE passed A70108C`: a warning where
  TCC.EXE printed the error).
- Injected calls given a value that is no node: GENERATE_OPERATOR with an operator in
  neither operand range (left and right unset in 1.01, TCC.EXE's stack garbage used as op
  numbers), EMIT_FLOAT_CONSTANT with a kind that is no floating type (size unset), and
  REPORT_EXPR_ERROR on a pool in the interrupt vectors, where a node's operator D400h puts
  EXPR_OP_FLAGS' byte past DGROUP in the overlay buffer (TCC.EXE read the code its overlay
  manager loaded there during the call, which the record holds as the call's last write;
  the replay reads poison). The compiler builds none of them; GENERATE_REGISTER_ARGUMENT
  and COMPARE_MEMBER_POINTERS failed one or two injected calls each for them.

**The stack model measured, and injected non-nodes left out** (after stage 10e):

- Exhume's emu2-trace recorder takes the stack checks' limit from `EMU2_RECORD_SP_LIMIT`
  (default BCC's 8F0C; a local commit on Exhume's `tc101-local` branch), and record.py's
  `--sp` gives it TCC's 892C. `record.py --all --max 1 --per-run 1 --sp` over the corpus,
  with the pairs only later calls show taken from the five compiles that reach the limit
  (`genstack.py`, NATIVE.md), gives `native/stack_table.c`: 1475 functions, 9062 pairs,
  the seven checks.
- build/replay links `native/stack.c` and its table, its translations compiled with
  `-finstrument-functions` as in the native build, and starts each replayed call at its
  recorded SP (`include/stack.h`, `replay/replay.c`), so STACK_CHECK fires under replay
  where TCC.EXE's did: PARSE_EXTERNAL_DECLARATIONS and BEGIN_SESSION match all 200 calls
  each, recorded afresh, and the five "Out of memory" steps of nativetest are identical.
- `tools/inject.py` leaves out an injected call whose expression node argument is no node
  (the expression pool not made yet, or an operator or kind none of 1.01's): a state the
  compiler never makes, which bc20/port's injection did not meet (CHECKING.md).
- `tools/record.py` prints where `--out` put a record (it said `records/` whatever `--out`
  was), and `--only` may be given more than once.

### Stage 10f: the whole corpus, output for output

- `tools/nativetest.py --corpus-dir PROG` (or `$TC101_PROGRAM_CORPUS`) adds an outside
  program's sources as `../tcc`'s modtest.py does: it copies the program into its work
  directory, points modtest's `WORK` there and takes modtest's corpus. bc20/port ran its
  game with `gametest.py` from the game's makefile and tree. That is not carried: modtest
  already takes a program built by TCC 1.01 from its FILES.TSV.
- Over all 1759 compile steps and an outside program's 28: 1773 of 1787 identical, nothing
  fixed, no translation changed. The 14 that differ are accepted as known differences
  (NATIVE.md), the way bc20/port accepted its 6. Cfront's `sqrt.C` and `sin.C` (node 0) are
  bc20/port's own. The unset array count is bc20/port's `mangle10.C`, here in five gcc
  compiles (`mangle10.C`, `crash28.C`, `init3.C`, `inline4.C`, `sizeof2.C`).
- PARSE_ARRAY_DECLARATOR's preset count. bc20/port's 2 was chosen because a small positive
  value gave BCC.EXE's follow-on messages in all its corpus's cases but one. 1.01's corpus has
  10 calls with the count unset. TCC.EXE's slot held TOKEN_TYPE_P's far address
  (0A70:7D7C) in 8 of them and 0 in 2, so 2 matches none of them. The port keeps bc20/port's
  2: another preset would be fitted to this corpus's garbage. Two of the 10 calls (`sizeof2.C`'s) fail under
  replay because of it (CHECKING.md). Whether to keep 2 is a decision for the project.

### Stage 10g: the library, explain output, the permuter

bc20/port's roadmap step 6, carried ([LIBRARY.md](LIBRARY.md)):

- `make lib shlib`: `build/libtcc101.a`, `build/libtcc101.so`, `build/tcc101run` (with
  `--serve` and snapshots); `include/tcc101.h` is bcc20.h with `tcc101_` names. native.c's
  library mode, left out in stage 10e, is bc20/port's, with two fixes bc20/port lacks: the
  job's root is not cut to 8.3 with the names under it, and realpath gets a PATH_MAX buffer
  (glibc's checked realpath stopped the program at the first TASM run through the library).
- Explain output at bc20/port's places in 1.01's code generator (cgdriver.c, regvars.c,
  regalloc.c, crossjmp.c, peephole.c); 1.01's pseudo-register table has 8-byte entries.
  EXPLAIN does nothing under replay: the five files compile for build/replay to the same
  code with and without the EXPLAIN lines.
- `tools/golden.py` (54 of `../tcc`'s sources, TCC.EXE's outputs in `tests/golden/`),
  `tools/smoke.sh`, `nativetest.py --lib`. The golden server runs in the other sides' time
  zone (bc20/port's inherits the caller's, which differs from UTC on a host in another zone).
- Exhume (its local branch): `tools/tcc101.py` (bcc20.py's binding and Pool on these names),
  `[toolchain] native = "tcc101"` in build.py with the gate's toolchain hash, `permute.py
  --compiler tcc101`, docs/config.md. `../tcc`'s gate passes with `EXHUME_NATIVE=tcc101`.

### After stage 10g: the top-level functions over the whole corpus

Larger samples of PARSE_EXTERNAL_DECLARATIONS and BEGIN_SESSION found two calls that
failed in compiles the native build gets right (the difference never reaches the output),
each with the stack model on or off. Both were translations that kept 2.0's code where
1.01's differs, or where bc20/port's C did not do what the assembly does:

- INPUT_REFILL (input.c), gcc's g++.eh/`inline1.C`: `calls RTL_CLOSE, where TCC.EXE called
  RTL_READ`. bc20/port's translation reads nothing when the context's buffer is already in
  DGROUP (2.0's test, `cmp [bx],ds`); 1.01 has no such test (`../tcc/src/lexer/INPUT.C`), so
  once a file's end has turned its buffer into the end-of-file text in DGROUP and the file
  was closed, the next refill reads the closed handle again (DOS: FFFFh, carry set) before
  the context is popped. The port now reads as 1.01 does; the native RTL_READ fails the same
  way on a closed handle.
- RTL_LDOUBLE_ROUND_TO_DOUBLE (ldrnddbl.c), cfront's `abs.C`: bytes of CURRENT_TOKEN_RECORD's
  value and of TOKEN_CONST_VALUE differ (`byte 1065C is 7E, TCC.EXE left 7D`). The original
  clears BX with `sub BX,BX` between its `add AX,4` and the `adc` chain into mantissa bytes
  3-7, and the subtraction clears the carry flag, so the round-up's carry out of bytes 1-2
  is lost: bytes 3-9 never change and the exponent increment and infinity case are never
  reached. bc20/port's C propagated the carry. cfront's GREATEST, 1.701411834604692293e38,
  is FFFFFFFFFF000000h exponent 407Dh in TCC.EXE (2^127, 8000000000000000h exponent 407Eh,
  in the port before). BCC.EXE's routine is the same code, so bc20/port has the same error.
  CONVERT_NUMBER_TOKEN (152 calls) and RTL_LDOUBLE_ROUND_TO_DOUBLE (8) recorded over abs.C
  now match all.

Then the four top-level functions were recorded over the whole corpus with every call kept
(CHECKING.md): the only failing calls are the known differences.

Four injected records failing on another machine (LOWER_MEMBER_POINTER_CALL, whose replay
crashed, BCC_NODE_ERROR, FATAL_EXIT, GENERATE_REGISTER_ARGUMENT) were states the compiler
cannot make, not translation errors: `tools/inject.py`'s node rule now also takes nodes
reached through pointer arguments, nodes outside the pool's bytes in use, node 0 for a
function the compiler never passes it, and a word the only caller always sets, and leaves
out a call whose callee read the target's return address (a message whose text asks for
arguments not passed); `replay/replay.c` fails a call that crashes it (an endless recursion
on poison, here COUNT_BASE_PATHS) and goes on, where bc20/port's replay died (CHECKING.md).

## What does not fit yet

- `INNER_BODIES` and the functions with no offset in TCC.EXE (above; stage 10c part 2
  found three more as carried functions called them).
- bc20/port's `gametest.py` is not carried. An outside program goes through `nativetest.py
  --corpus-dir` (stage 10f).
- 1.01's own code: where TCC.EXE differs from BCC.EXE (carry.tsv's similar and changed
  rows, the `1.01:` comments in `../tcc/src`), bc20/port's translation is a start, not the
  answer. Of bc20/port's 1653 translated names, 1534 are defined in `../tcc/src`
  (carrylist.py counts 1536, TASM procedures included): 1580 are translated, every one whose
  code carry.tsv calls the same, the similar ones, the absent ones and those with no row
  (stage 10c part 9), and the statics they reach; stage 10d adds GENERATE_CALL and the
  1.01 functions TCC calls that 10c's pairing by name did not reach (1589 in all), and
  stage 10e the variadic functions (1593). What is left is the platform layer's (stage 10d's
  list, above; `native/`).
