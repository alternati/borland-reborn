# How TCC.EXE 1.01 is organised

A map of Turbo C++ 1.01's command-line compiler as recovered here, from the command line to the
object file. The sources are grouped the same way, one directory per part under [src/](../src);
[SOURCE-MAP.md](SOURCE-MAP.md) has a line for each file, with its segment, and the comment at the
head of each file says more than fits here. [FINDINGS.md](FINDINGS.md) has the faults. What a part
does is read from the code; where a role is inferred, the file's comment says "probably".

It is bc20/bcc's [SUBSYSTEMS.md](../../../bc20/bcc/docs/SUBSYSTEMS.md) written again from 1.01. The
parts are nearly the same; what 1.01 lacks is listed at the end.

## Resident part and overlays

TCC.EXE has 184 segment-table entries. Three kinds matter:

| Where | What | Sources |
|---|---|---|
| seg000 to seg043, always in memory | start-up, main, messages, far heap, overlay manager, run-time library, 80-bit arithmetic | `driver` (2 files), `diag` (5), `heap` (all but POOLS.C), `overlay`, `rtl`, `float` |
| ovr053 to ovr178, 126 overlays | options, both front ends, the back end, the output, the pools | the rest, with LMULOVF.ASM, FILETIME.C and RFILEIO.C |
| DGROUP (seg179), 9E70h bytes with the stack | tables, strings, variables | `data/DGROUP.ASM` |

The overlay manager is Borland's VROOMM (`OVRMGR.ASM`, `OVREXMEM.ASM`, `OVRLOAD.ASM`), and it has no
memory of its own. An overlay's code is a block of the far heap that the heap may discard, like any
other. A call into an overlay that is not loaded runs `INT 3Fh`; the manager loads the code and
rewrites the overlay's entries as far jumps.

Nine of the overlays hold no code of their own. ovr120, ovr122, ovr135, ovr160 and ovr161 have one
byte each and only mark a place: ADOPT_EXTERNAL_REGIONS (`RHAPI.C`) reads the overlays between two
marks in one go, as many as fit, so that they need not be loaded one by one. At start-up that is
ovr121 (the pools). At the first compile it is ovr123 to ovr159 for C (the C front end and most of
the back end), and ovr136 to ovr159 for C++ (that part of the back end). ovr091, ovr138, ovr147 and
ovr170 are empty.

## The path of a compile

1. `C0.ASM` starts the program; main (`RMAIN13C.C`) hooks Ctrl-C and Ctrl-Break, sizes the heap,
   starts it (INIT_MEMORY_MANAGER) and expands `@file` arguments (EXPAND_RESPONSE_FILES).
2. READ_CONFIG_AND_ARGS (`CONFIG.C`) applies the options: `-I` and `-L` of the command line, then
   TURBOC.CFG, then the rest of the command line.
3. PROCESS_FILE_ARGUMENT (`DRVLINK.C`) takes each file argument. A `.obj` or `.lib` file waits for
   the link, a `.asm` file goes to TASM (PATH_PROCESS), and anything else to COMPILE_ONE_FILE
   (`OPTIONS.C`).
4. COMPILE_ONE_FILE picks the front end and sets a place to jump back to (ERROR_JUMP_BUFFER). The
   C++ front end starts at BEGIN_SESSION (`INITPOOL.C`), the C one at COMPILE_C_SOURCE
   (`SYMSCANC.C`). Each copies its own table of 49 function pointers over OBJ_RECORD_HOOK; through
   it the shared parts (preprocessor, back end, output) reach the front end that is running.
5. The front end parses one function at a time into flow blocks. At its end GENERATE_FUNCTION_CODE
   (`CGDRIVER.C`) turns them into machine code in the current segment.
6. When the file ends, the front end checks its symbols (`SYMSCAN.C`, `SYMSCANC.C`), and the module
   is written: OBJ_WRITE_MODULE (`OMFWRITE.C`) for an object file, EMIT_ASM_TRAILER (`ASMTEXT.C`)
   for assembly text.
7. After the last file, RUN_LINKER (`DRVLINK.C`) writes TURBOC.$LN and runs TLINK on it.

**The restart.** 1.01 has no assembler of its own for `asm` statements. If one is met while an
object file is being made, PARSE_ASM_STATEMENT (`ASMSTMT.C`) jumps back to COMPILE_ONE_FILE with
code 3, which compiles the file again from the start into assembly text and runs TASM on it.
`#pragma inline` does the same (MODE_FALLBACK), and `-B` asks for it from the beginning.

**Phases.** SESSION_PHASE is 0 outside a compile, 1 while only the front end has run, and 2 once the
back end is open (BEGIN_BACKEND_PHASE in C++, BEGIN_BACKEND_OUTPUT in C: at the first code or data).
An option's level is compared with it, so some options cannot change after code was made.

## Driver and options (`driver`)

- **Job**: the steps above; running TASM and TLINK with as much memory as can be given back
  (RUN_PROGRAM, SHRINK_MEMORY_FOR_EXEC); names of segments and predefined macros (`SEGNAMES.C`).
- **Entry points**: APPLY_OPTION, COMPILE_ONE_FILE, MODE_FALLBACK, PROCESS_FILE_ARGUMENT,
  PATH_PROCESS, RUN_LINKER, INIT_SEGMENT_NAMES, OPEN_INCLUDE_FILE.
- **Data**: OPTION_BLOCK, 86h bytes with nearly all option values; SAVED_OPTION_BLOCK, the copy put
  back after each file; COMMAND_OPTION_TABLE, a row for each option letter (letter, level, handler,
  address of the value, value) and more tables for two-letter options.
- **Rules**:
  - A row's level is 0 (command line and TURBOC.CFG only), 1 (also `#pragma option`, until the back
    end is open) or 2 (at any time).
  - `-w.` gives the warnings their defaults back. `-x.` of a flag does not put it back but keeps its
    value for the files that follow, a bug ([FINDINGS.md](FINDINGS.md)).
  - Between file names only `-Yo` and `-Yo-` are allowed (`CONFIG.C`).
  - Any bit of OPTION_FLAGS chooses the C++ front end, and only bit 0 makes the language C++. A
    `.cpp` file leaves bit 1 set, so the `.c` files after it are compiled as C by the C++ front end.
- **Left in the program**: support for OS/2 in RUN_LINKER (DOSCALLS.LIB, EMU2.LIB, a `.def` file,
  TLINK's `/2`). No option sets C52_OS2_OPTION or its four companions, and no code writes them.
- **Open**: what the long jump with code 4, which COMPILE_ONE_FILE allows for, was for: nothing
  sends it.

## Input and tokens (`lexer`, `preproc`)

- **Job**: a stack of inputs (files, macro expansions, pushed-back text; `INPUT.C`) read by one
  scanner (`LEXER.C`), which also collects macro bodies and arguments; directives and pragmas
  (`PREPROC.C`); the macro table (`MACROS.C`).
- **Entry points**: LEX_NEXT_TOKEN; PEEK_TOKEN and ADVANCE_TOKEN (`TOKADV.C`, C++ front end);
  DIRECTIVE_START, called for a line that begins with `#`; MACRO_DEFINE; OPEN_SOURCE_FILE.
- **Data**: TOKEN_TYPE and TOKEN_CONST_VALUE (the token just read), CURRENT_TOKEN_RECORD (the C++
  parser's current one), three character-class tables that make one scanner do three jobs,
  DIRECTIVE_TABLE, PRAGMA_TABLE. Token codes are in [TOKEN.H](../src/include/TOKEN.H).
- **Rules**:
  - Macro text has marker bytes: 80h and up a parameter, FDh `#`, FEh `##`, FCh a name that must not
    be expanded again, FFh "the next byte as it is", 1Ah the end.
  - The C++ front end often reads tokens now and parses them later (inline bodies, default
    arguments, "is this a declaration?"). It records them in token streams (`TOKSTRM.C`) and plays
    them back; the C front end reads each token once, with one token of push-back.
  - `#if` uses the front end's own expression parser, through EVAL_EXPRESSION.
- **Open**: PRAGMA_WARN never finds that a name is unknown; NEXT_POOL_CHARACTER reads a variable
  that was not set ([FINDINGS.md](FINDINGS.md)).

## The two front ends (`parser`, `cpp`, `types`, `expr`)

There is no parser generator: statements and declarations are recursive descent. The program holds
two complete front ends:

| | C | C++ |
|---|---|---|
| top of the file | BCC_STATEMENT_MAIN, `CDECL.C` | PARSE_EXTERNAL_DECLARATIONS, `EXTDECL.C` |
| declarations | `CDECL.C`, `CDECLR.C` | `EXTDECL.C`, `DECLSPEC.C`, `FUNCDEF.C`, `FUNCDECL.C`, `INITLIST.C`, `CPPINIT.C` |
| statements | PARSE_STATEMENT_C, `STMTC.C` | PARSE_STATEMENT_CPP, `STMTCPP.C` |
| expressions | `EXPRPARS.C`: parses and checks at once | `OPPREC.C` (operator precedence), then ANALYZE_EXPRESSION, `EXPRDISP.C` |
| folding | FOLD_EXPRESSION, `CONSTFLD.C` | SIMPLIFY_EXPRESSION, `SIMPLIFY.C` |
| expression nodes | `EXPRMAKE.C`, 20 bytes | `EXPRPOOL.C`, 1Ah bytes |
| symbols | CSYM_ records, `CSYMTAB.C` | SYM_ records, `CPPSCOPE.C` |
| types | `TYPEREC.C`, "C layout" (TYPE_C_ fields) | `TYPESIZE.C`, TYPE_ fields |
| end of file | `SYMSCANC.C` | `SYMSCAN.C`, `CPPFINAL.C` |

- **Job of `cpp`**: classes (`CLASSDEF.C`, `CLSMEMB.C`), members the compiler writes itself
  (`IMPLMEMB.C` declares them, `SPECMEMB.C` builds their bodies), overloading (`OVERLOAD.C`), access
  (`ACCESS.C`), constructors (`CPPCTOR.C`, `CTORBODY.C`), names for the linker (`MANGLE.C`), and
  what is left when the file ends: virtual tables, static constructors, inline functions that need a
  copy (PROCESS_DEFERRED_DECLS, `CPPFINAL.C`).
- **Data**: TYPE_POOL, SYMBOL_POOL_SEG, MEMBER_SEGMENT, SCOPE_POOL_SEG, EXPR_POOL_SEG, NAME_POOL_SEG
  (one record for each spelling, so names are compared by number). The record layouts are in
  [FIELDS.H](../src/include/FIELDS.H).
- **Rules**:
  - The C++ front end also has all the rules of C (CPP_MODE 0), used as said above.
  - Inline functions are expanded by parsing their recorded tokens again as one expression
    (EXPAND_INLINE_CALL, `INLINEXP.C`).
  - The back end knows only C's expression shapes. LOWER_EXPRESSION (`LOWEREXP.C`) rewrites a C++
    tree to them, and PREPARE_SYMBOL makes for a C++ symbol the record that the back end can read.
  - Seven recursive routines compare SP with STACK_FLOOR and report "Out of memory";
    PARSE_DECLARATOR_TREE does not.
- **Open**: modes 5 and 6 of PTR_TYPE_FOR_MODIFIER (`PTRMOD.C`).

## Code generator (`codegen`)

- **Job**: a function arrives as a list of flow blocks (`FLOWBLK.C`) holding code operations
  (`CODENODE.C`) and leaves as bytes or assembly lines. GENERATE_FUNCTION_CODE runs the passes in
  this order:

| Pass | Where | When |
|---|---|---|
| jumps | RESOLVE_JUMP_TARGETS, OPTIMIZE_JUMPS, `JUMPOPT.C` | `-O` |
| switches | LOWER_SWITCHES, `SWITCH.C`: compares, table scan or jump table | always |
| operations with a zero constant | SIMPLIFY_ZERO_CONST_INSNS, `CODEPASS.C` | `-O` |
| uses of variables, weighted by loops | TALLY_WEIGHTED_USES, `VARUSES.C` | always |
| register variables (SI, DI), twice | ASSIGN_REGISTER_VARIABLES, `REGVARS.C` | unless `-r-` |
| operands an instruction can take directly | MAP_SEGMENTS_MARK_OPERANDS, `CODEPASS.C` | always |
| registers | ALLOCATE_REGISTERS, `REGALLOC.C`, a block at a time | always |
| common ends of blocks | CROSS_JUMP_PASS, `CROSSJMP.C` | `-O` |
| loads of what a register already holds | ELIMINATE_REDUNDANT_LOADS, `PEEPHOLE.C` | `-O` |
| frame, prologue, body, epilogue | `FRAME.C`, `EMITFUNC.C`, `EMITBLK.C`, `EMITINSN.C` | always |
| jumps to short jumps, output | SHRINK_JUMPS_AND_EMIT, `BLKLAYOT.C` | always |

- **Entry points**: the parsers call `STMTBLK.C` (C++) or `FLOWBLK.C` (C) to add blocks;
  GENERATE_EXPRESSION (`CGEXPR.C`) turns an expression into operations, with the help of `CGOPER.C`,
  `CGCALL.C`, `BITFIELD.C`, `SAVEREGS.C` (8087) and `INTRINS.C`.
- **Data**: FLOW_BLOCK_POOL_SEG, CODE_OP_POOL_SEG with CODE_OPERAND_POOL_SEG, VARIABLE_TABLE_SEG,
  REG_HISTORY_POOL_SEG; CODE_OP_INFO_TABLE, which gives for each code operation the registers it
  takes, returns and destroys. Operations are named in [CODEOP.H](../src/include/CODEOP.H).
- **Rules**:
  - Registers are numbered 0 AX, 1 AH, 2 DX, 4 BX, 6 CX, 8 SI, 9 DI, 10 BP, 11 SP, 12 to 15 ES, DS,
    CS, SS. `_FLAGS` is 0FFFFh.
  - The allocator never changes an operation. Moves, pushes and pops it needs go to the register
    history, and EMIT_REGISTER_HISTORY (`EMITHIST.C`) plays them back.
  - Variables of up to 10 bytes lie nearest to BP, larger ones below them (ASSIGN_LOCAL_OFFSETS).
- **Open**: operation and operator numbers without a name (CODEOP.H, EXPROP.H).

## Output (`output`, `inlasm`)

- **Job**: the same calls write an object file or assembly text. A second table of 24 function
  pointers, from EMIT_DEPENDENCY_HOOK on, is filled when the output file is opened: OPEN_OUTPUT_FILE
  (`ASMCODE.C`) copies OBJ_OUTPUT_DEFAULT_HOOKS there, CREATE_ASM_OUTPUT (`ASMTEXT.C`, under `-S` or
  `-B`) ASM_TEXT_DEFAULT_HOOKS.

| | object file | assembly text |
|---|---|---|
| instructions | ENCODE_ASM_INSTRUCTION, `ASMCODE.C` | EMIT_ASM_INSTRUCTION, `ASMTEXT.C` |
| data | `OBJSEGS.C` | `ASMDATA.C` |
| symbols and debug records, C | `OBJSYMS.C` | `ASMEXTRN.C` |
| the same, C++ | `OBJPUBS.C`, `DEBUGREC.C` | `ASMSYMS.C`, `DEBUGREC.C` |
| `asm` operands | none | `ASMENC.C` (C), `ASMENC2.C` (C++) |
| the file | OBJ_WRITE_MODULE, `OMFWRITE.C` | EMIT_ASM_TRAILER, `ASMTEXT.C` |

- **Rules**:
  - A segment's data is kept in memory and written at the end, in blocks of up to 1 KB; a segment is
    at most 64 KB.
  - Debug records are made the same way for both; in assembly text each becomes a `?debug C` line.
  - Floating-point instructions for the emulator get fixups to FIDRQQ and its companions, which the
    library uses to patch them at link time.
  - All text goes through the one buffered file of `RFILEIO.C` (in `rtl`), which also writes
    TURBOC.$LN.
- **Open**: what relocation kind 0 patches in (`OMFWRITE.C`).

## Messages (`diag`)

- **Job**: 369 message numbers (`MSG_` names in [MSG.H](../src/include/MSG.H)). The texts are data
  in an overlay, ovr092 (`MESSAGES.C`), loaded when one is needed (BCC_MESSAGE_TEXT, `MSGGET.C`).
- **Entry points**: REPORT_ERROR, REPORT_WARNING, REPORT_FATAL; the C++ front end goes through
  REPORT_DIAGNOSTIC_AT (`DIAG.C`), which picks one of the three by the number: below 9 fatal, below
  136h an error, else a warning. `TYPESPEL.C` spells types and functions in messages.
- **Rules**: REPORT_FATAL and the limits of `-j` and `-g` leave the compile by a long jump (code 2).
  "Out of memory" is also what a full table or a too deep expression reports.

## Memory (`heap`)

Three layers:

1. **The far heap** (seg002, `HP*.C`, `RH*.C`, `HEAPMAIN.C`, the bank files), a library of its own
   that Turbo C 2.01 compiled. Memory is in six banks: 0 conventional, 1 and 2 swap files, 3 EMS
   (`EMSBANK.C`), 4 extended memory (`EXTBANK.C`), 5 no memory at all, only the records of blocks
   that were discarded. Each bank has a 50h-byte control record with its own functions. Blocks are
   described by 22-byte nodes and reached through a handle, a word that the heap rewrites when it
   moves the block: a segment (1000h or more) while the block is in bank 0, else the node's place in
   the table. TCC gives INIT_HEAP no path for a swap file, so banks 1 and 2 are not used.
2. **Pools** (`POOLINIT.C`, `POOLS.C`): one block holds records of one kind, and a record is named
   by its offset. A pool is four words in DGROUP: segment, capacity, bytes used, list of freed
   records. POOL_ALLOC doubles the capacity from 100h to 4000h, then adds 2000h at a time, up to 64
   KB, where the compiler stops with "Out of memory".
3. **MALLOC** (`R5ALLOC.C`): a pool for the driver's strings. Nothing is freed singly; a compile
   marks the pool (SAVE_MALLOC_POOL_MARK) and goes back to the mark.

- **Entry points**: INIT_MEMORY_MANAGER, INIT_EMS_EXT_BANKS, POOL_INIT, POOL_ALLOC, MALLOC,
  CHANGE_HEAP_NODE_MODE, SHUTDOWN_HEAP_BANKS.
- **Rules**:
  - Every block carries an owner tag. A compile takes new tags (INIT_OPTION; the back end two more)
    and FREE_TAG_NODES gives everything back at once, also after an error.
  - To make room the heap moves blocks that may move (flag 20h) to another bank and drops those that
    can be read again (flag 40h, overlay code). A ring of 256 entries (`HPRING.C`) remembers the
    blocks used last.
  - Overlay code and data share the heap. With `-Qs-` a C compile reserves 100000 bytes for overlay
    code and a C++ one 135000 (C31_SET_MEMORY_LIMIT); by default it is the size of the largest
    overlay (__OVRINIT).
  - OUT_OF_MEMORY_HANDLER ends the compile and never returns, so the heap's code for trying again
    does not run in TCC.
- **DGROUP**: one segment with the stack at its end (SP starts at 9E70h, STACK_FLOOR is 892Ch). The
  stack faults of [FINDINGS.md](FINDINGS.md) come from there; [LAYOUT.md](LAYOUT.md) says which of
  its addresses are written as numbers.
- **Open**: the condition ADOPT_EXTERNAL_REGIONS tests for an overlay that is already in memory.

## Run-time library (`rtl`, `float`)

Turbo C 2.01's library functions, some C and some assembly, under names of their own (`RTL_` and
others; [SOURCE-MAP.md](SOURCE-MAP.md) gives the library's name for each). `float` does 80-bit
arithmetic in software, so that constants fold without an 8087. The compiler helpers (F_LDIV@ and
the rest, in seg000) are Borland's, under Borland's names.

## What 1.01 does not have

For readers who know bc20/bcc: no built-in assembler (INLINASM.ASM), no precompiled headers (PCH.C),
no DOS extender, no Windows code, no pool for class bodies (a class's body lies in its type record),
no sharing of equal type records. [FINDINGS.md](FINDINGS.md), "Differences from 2.0", has the list.
