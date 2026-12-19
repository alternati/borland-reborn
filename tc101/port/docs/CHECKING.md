# How the port is checked

As in bc20/port ([its CHECKING.md](../../../bc20/port/docs/CHECKING.md)), function by
function: every translated function is replayed against calls recorded from Borland's
TCC.EXE running in the tracing emu2 (Exhume's `tools/emu2-trace`, built by
`sh ../../exhume/tools/setup-emu2-trace.sh`). The output-for-output check (bc20/port's
`nativetest.py`) comes with the native build.

## Recording and replaying calls

`tools/record.py` runs TCC.EXE over the corpus with the recorder on. For each call of a
chosen function it keeps the registers at entry and at return, every byte the call read
before writing it (with the value it had) and every byte it left written. Calls are found
by where their code came from in TCC.EXE (a file offset), so overlay functions are recorded
wherever they load. `build/replay` runs the translation from the same state and compares
the registers it returns and every byte of memory; bc20/port's CHECKING.md says what makes
the comparison exact, and all of it holds here unchanged (`replay/replay.c` is bc20/port's,
with TCC.EXE named in its messages).

A translated function may call one that is not translated: the recording carries the calls
the original made to such functions inside each call, and replay answers them in order,
checking each call's arguments and the memory it read. OBJ_PUT_WORD is checked this way:
its two calls of OBJ_PUT_BYTE are answered from the recording.

```sh
python3 tools/record.py --all --max 200       # every translated function, one pass
make check > build/check.txt                  # lists the functions with no recorded call
python3 tools/record.py NAME ... --max 200    # those, each on its own (calls deeper than 32)
python3 tools/coverage.py NAME ...            # does TCC.EXE run them at all?
python3 tools/inject.py NAME ... --variants 120   # those TCC.EXE never calls: made calls
make check
```

Measured on 12 cores with the 1208 carried functions (stage 10c part 6): `record.py --all
--max 200` took about 45 min over all 1759 compile steps (PROCESS_FILE_ARGUMENT and the
other 3 of part 4 now get their calls from it too); `inject.py` with 120 variants, for the
49 left, about 36 min. `make check` replays 187907 calls of 1173 functions, every one
matching: 1124 reached by the corpus, 49 only by injected calls. Run one `record.py --all`
at a time: two at once ran the machine out of memory.

PROCESS_FILE_ARGUMENT's injected calls (part 5's open point), injected again on their own
in part 6: 192 of 200 match. In the other 8, after LG0A1 has printed the file name, TCC.EXE
calls FINDFIRST again on that name, from EXPAND_WILDCARDS's own call site (the same return
address as the first FINDFIRST), where 1.01's source and the port go on into
COMPILE_FILE_REPORT_ERRORS, COMPILE_ONE_FILE (an overlaid function, stub 0876) and its
C45_SETJUMP. No function on that path calls EXPAND_WILDCARDS, and the frame above the second
FINDFIRST returns into the resident overlay manager. Taken as a recording artifact: the
injected machine state sends the overlaid call somewhere TCC.EXE never goes in a real
compile, and every one of the 146 corpus calls, which do compile, matches. The corpus
record, not the injected one, is kept in records/.

Measured on 12 cores with the 1091 carried functions (stage 10c part 5): `record.py --all
--max 200` took about 50 min over all 1759 compile steps; the 4 that give calls only when
recorded on their own (part 4's, below) about 15 min; `inject.py` with 120 variants, for
the 47 left (and, run once by mistake before those 4 were recorded, for them too: their
injected records replaced the corpus ones, and 6 of PROCESS_FILE_ARGUMENT's injected calls
did not match, settled in part 6 above; recorded again from the corpus they all do), about 47
min. `make check` replays 171202 calls of 1079
functions, every one matching: 1032 reached by the corpus, 47 only by injected calls. Run
`make check > build/check.txt` after the functions recorded on their own, before
`inject.py`, which takes its list from that file.

Measured on 12 cores with the 973 carried functions (stage 10c part 4): `record.py --all
--max 200` took about 33 min over all 1759 compile steps, and reached 925; 4 more
(COMPILE_FILE_REPORT_ERRORS, COMPILE_ONE_FILE, LG0A1, PROCESS_FILE_ARGUMENT) gave calls
when recorded on their own; `inject.py` for the 41 left, with 120 variants, about
30 min. `make check` replays 151575 calls of 969 functions, every one matching: 929
reached by the corpus, 40 only by injected calls. `make check` also runs
`tools/aliascheck.py` and `tools/segorder.py`; both find nothing.

Not checked: PARSE_ERROR_DIRECTIVE. TCC.EXE runs it (`#error`, in a gcc test), but no call
is recorded, neither over the corpus, on its own, nor injected: it ends in REPORT_FATAL,
which stops the compile, and the recorder writes no record of it (to look into).
C0RELINK (EXTDECL.C, a near function in overlay ovr053), which the corpus never runs, now
has 3 injected calls: with record.py finding stub 078C's own entry (stage 10c part 4),
ovr053's functions run over the corpus and give inject.py a trigger. Three
carried TASM routines no C header declares (RTL_INT64_TO_LDOUBLE, RTL_LDOUBLE_TO_INT64,
RTL_LDOUBLE_SCALE_POW10) have no adapter, as in bc20/port, and are checked inside their
translated callers' calls.

Left out of the comparison as well: the BIOS clock (0040:006C, five bytes), which the
emulator's timer advances whenever a tick falls in a call (it did in one injected call of
RESERVE_ARRAY_REMAINDER); TCC.EXE never writes it.

### Functions TCC.EXE never calls

As in bc20/port ([its CHECKING.md](../../../bc20/port/docs/CHECKING.md#functions-bccexe-never-calls)):
`tools/coverage.py` says which functions TCC.EXE never runs over the corpus, and
`tools/inject.py` calls them from a function of the same code segment (link.py's segment
table index) that it does run, or through their far entry from anywhere, with the trigger's
own arguments, small constants and random words. Calls TCC.EXE does not finish sanely are
left out (cut short, through a null pointer, or with the stack below TCC's STACK_LIMIT,
892Ch). Over the corpus 42 carried functions are never run; inject recorded calls for 40
(the stage 10c part 3 run), among them HIGH_BIT_INDEX (74 calls in part 2;
a planted error below fails 34 of an earlier 42), the FOLD_* arithmetic SIMPLIFY never
reaches with those operators, FATAL_EXIT and LINE_HOOK (calls that end the program, recorded
up to their exit).

## The corpus

The corpus is `../tcc`'s (`tools/modtest.py`: TCC.EXE's own sources, Borland's example
programs and class library, GCC and cfront test suites, the tests in
`../tcc/tests/modbuild`), 1759 compile steps where everything is installed. Each run gets
modtest's TURBOC.CFG (the include path) and the source as modtest compiles it (with its
context source in front, and its date pinned). TCC runs TASM for a source with inline
assembly and TLINK for a step that links, each in an emu2 process of its own that inherits
the recorder's settings; record.py reads only the records of the TCC processes it started,
since the others hold offsets of another program. The port has no tests of its own yet
(`tests/`, read when it exists, as in bc20/port).

## The check can fail

Each error below was planted in a carried function, the harness rebuilt and the function
replayed against its records, then the error removed (`make check` passes again):

| Function | Planted error | Replay |
|---|---|---|
| STRING_LENGTH | `return n - 1;` | 0 of 200 match: `AX is 0005, TCC.EXE left 0006` |
| STRING_LENGTH | count from 1 (`u16 n = 1;`) | 199 of 200 match: only the empty string differs (`AX is 397A, TCC.EXE left 0000`, a scan past the terminator into poison) |
| INVERT_COMPARE_OP | `INVERT_COMPARE_TABLE_AT(index + 1)` | 0 of 200: `AX is F4F4, TCC.EXE left 001F` (the byte after the table was never read: poison) |
| OBJ_PUT_WORD | `value >> 7` for the high byte | 36 of 200: `OBJ_PUT_WORD calls OBJ_PUT_BYTE with argument 1 = B, TCC.EXE passed 5` |
| POOL_FREE_ITEM | the free list head stored in word 2 | 0 of 200: `byte 123A8 is 00, TCC.EXE left 1E` |
| FOLD_ADD_SIGNED | `+ 1` | 0 of 200: `AX is 0006, TCC.EXE left 0005` |
| COMPARE_NAME | the difference in 16 bits instead of TCC's 8-bit `sub al` and `cbw` | 200 of 200 match |
| HIGH_BIT_INDEX (injected calls) | loop while `value > 1` | 8 of 42: `AL is 03, TCC.EXE left 04` |
| RTL_TOUPPER | the upper-case class bit (4) for the lower-case one (8) | 29 of 200: `AX is 0074, TCC.EXE left 0054` |
| LOWEST_SET_BIT_INDEX | count from 1 | 0 of 200: `AX is 0009, TCC.EXE left 0008` |
| FIND_NAME_IN_LIST | the sentinel name not stored in symbol 0 | call 18 `did not return within 2 seconds` |
| MACRO_LOOKUP | the ordinal stepped by 2 | 188 of 200: `AX is 0003, TCC.EXE left 0002` |
| STREAM_PUT_BYTE | the cursor advanced by 2 | 0 of 200: `byte 32918 is 02, TCC.EXE left 01` |
| REPORT_DIAGNOSTIC | the token's line at 2.0's offset 5 | 0 of 200: `calls REPORT_DIAGNOSTIC_AT with argument 4 = 40F4, TCC.EXE passed 40` |
| RTL_LDOUBLE_SCALE_POW10 (through RTL_SCAN_LDOUBLE) | POW10_SMALL at 2.0's offset (bc20/port's as carried) | 24 of 200: bytes of the result differ |
| ADD_JUMP (codegen, stage 10c) | an unconditional jump counted 4 bytes | 137 of 200: `byte 40C7E is 40, TCC.EXE left 3F` |
| TYPE_LOOKUP (types) | a typedef's storage class 9 | 88 of 200: `AX is 0000, TCC.EXE left 016A` |
| ALIGN_SEGMENT_EVEN (output) | nothing done below an alignment of 3 | 127 of 200: `byte 12960 is 48, TCC.EXE left 49` |
| ALLOCATE_OWNER_TAG (heap) | the tag one higher | 0 of 200: `AL is 02, TCC.EXE left 01` |
| BUILD_BASE_ADJUST_EXPR (cpp) | token 17h for '+' (16h) | 192 of 200: `calls MAKE_BINARY_NODE with argument 1 = 17, TCC.EXE passed 16` |
| STREAM_PUT_INT (lexer) | a byte only below 254 | 200 of 200 match |
| STREAM_PUT_INT (lexer) | `value >> 7` for the high byte | 183 of 200: `byte 32F4D is 0C, TCC.EXE left 06` |
| INPUT_POSITION (lexer) | the buffer base read at 6 | 7 of 200: `AX is 0B24, TCC.EXE left 0000` |
| REPORT_AND_SKIP (parser) | in MACRO_MODE, skip to token 11 | 198 of 200: `calls LEX_NEXT_TOKEN, where TCC.EXE made no more calls` |
| REGISTER_NAME, BCC_TOKEN_FLAG (driver, stage 10c part 2) | a pseudo-register entry of 2.0's 7 bytes (1.01: 8) | 165 and 28 of 200: `AX is 0000, TCC.EXE left 7DDA` |
| ADVANCE_TOKEN (lexer, stage 10c part 2) | a token record of 2.0's 19 bytes (1.01: 20) | 5 of 200: `byte 1065D is F4, TCC.EXE left 00` |
| GENERATE_INTRINSIC_CALL (codegen, stage 10c part 2) | 2.0's OPC_CWD, ACh (1.01: ABh) | 198 of 200: `calls NEW_CODE_NODE with argument 1 = AC, TCC.EXE passed AB` |
| ALLOC_SCOPE (cpp, stage 10c part 2) | a scope record of 2.0's 15h bytes (1.01: 16h) | 0 of 200: `byte 11A5A is 17, TCC.EXE left 18` |
| ADD_STRUCT_MEMBER (types, stage 10c part 2) | a member record of 2.0's 11 bytes (1.01: 0Ch) | 0 of 200: `byte 11ACC is 0D, TCC.EXE left 0E` |
| LEAVE_LOOP_WEIGHT (parser, stage 10c part 2) | the weight divided by 2 | 147 of 200: `byte 11A20 is 0D, TCC.EXE left 09` |
| REPORT_DIAGNOSTIC_AT (diag, stage 10c part 3) | warnings from 2.0's 14Dh (1.01: 136h) | 104 of 200 (108 before its callees were recorded again; 200 after) |
| STREAM_PUT_END (lexer, stage 10c part 3) | 2.0's TOK_NONE, 82h (1.01: 81h) | 0 of 200 |
| TALLY_WEIGHTED_USES (codegen, stage 10c part 3) | code-op entries of 2.0's 19 bytes (1.01: 20) | 6 of 200 |
| KIND_TIMES_10 (types, stage 10c part 3) | `kind * 10` (1.01: 12) | 0 of 200 |
| SCAN_ASM_OPERANDS (parser, stage 10c part 3) | a pseudo-register entry of 2.0's 7 bytes (1.01: 8) | 175 of 200 |
| PRAGMA_CODESEG (preproc, stage 10c part 3) | a class 2 segment, 2.0's Windows test left in | 5 of 15 |
| C9TOKENS (driver, stage 10c part 4) | pseudo-register entries of 2.0's 7 bytes (1.01: 8) | 0 of 200 |
| DEFINE_SEGMENT (output, stage 10c part 4) | a segment record of 2.0's 1Bh bytes (1.01: 1Ch) | 2 of 200 |
| NEW_POINTER_TYPE (types, stage 10c part 4) | the target at 2.0's offset 3 (1.01: 4) | 0 of 200 |
| BCC_STMT_BEGIN (parser, stage 10c part 4) | the first two specifier bytes swapped in AX | 80 of 200 |
| SUBSTITUTE_PARAMETER (expr, stage 10c part 4) | param_index gives 0, not -1, for a name not in the map | 192 of 200 |
| TYPECHECK_OPERATOR (expr, stage 10c part 5) | the operator flags at op, not 1.01's op-8 | 4 of 200: `calls IS_ADDRESSABLE_EXPR, where TCC.EXE made no more calls` |
| BCC_PARSE_QUERY (parser, stage 10c part 5) | the closing ')' consumed, as 2.0 does | 0 of 200: `calls LEX_NEXT_TOKEN, where TCC.EXE made no more calls` |
| NEW_DECLARATOR_NODE (parser, stage 10c part 5) | 2.0's 3-byte modifier copy (1.01 -a: 4, the pad byte too) | 0 of 200: `byte 4180B is F4, TCC.EXE left 00` |
| PARSE_STATEMENT_C (parser, stage 10c part 5) | the function type's kind at 2.0's TYPE_KIND (1.01: TYPE_C_KIND) | 192 of 200: `calls REPORT_WARNING, where TCC.EXE called NEW_RETURN_JUMP_BLOCK` |
| INIT_COMPILER_TABLES (parser, stage 10c part 6) | pseudo-register entries of 2.0's 7 bytes (1.01: 8) | 0 of 200: `calls BCC_SYMBOL_CREATE with argument 1 = A7093F4, TCC.EXE passed A702693` |
| CREATE_TYPE (cpp, stage 10c part 6) | the record size from the kind alone, without 1.01's CPP_MODE | 0 of 200: `calls RESIZE_POOL_BLOCK with argument 2 = FFFF, TCC.EXE passed 100` |
| DECLARE_FUNCTION (parser, stage 10c part 6) | the unset `changed` byte given 0, not the scratch fill | `make check` fails: BEGIN_SESSION and COMPILE_FILE_REPORT_ERRORS `call REPORT_ERROR, where TCC.EXE called REGISTER_SYMBOL_VARIABLE` |

Two more planted in stage 10c part 4 were not caught (200 of 200 each), so the records do
not cover these cases: WARN_UNUSED_SYMBOLS reading an undefined tag's size at 2.0's
offset 3, and BCC_STMT_BEGIN clearing DH. Which recorded calls would have to differ is not
yet looked into.

One more planted in stage 10c part 5 was not caught (200 of 200): lowerexp.c's REAL_ONE_P put
back at BCC.EXE's DS:09B7, the latent error part 5 fixed (TCC.EXE's 1.0 is at DS:0960).
None of MAKE_STEP_CONSTANT's 200 recorded calls depends on it; which call would (a
floating-point step) is not yet looked into.

Three more planted in stage 10c part 6 were not caught (200 of 200 each). Two change nothing
TCC.EXE could see, so they test nothing: DECLARE_GLOBAL_SYMBOL storing its flags as a word
(the byte after is 0 already) and DECLARE_FUNCTION or-ing 80h into a word (the high byte
unchanged). The third, PARSE_MEMBER_INITIALIZERS and COMPILE_DESTRUCTOR expecting '{' with
2.0's message 216 (1.01: 215), is on an error path no recorded call takes.

COMPARE_NAME's is not caught: no recorded call compares two bytes that differ by more than 127,
where the two forms part. Nor STREAM_PUT_INT's first: no recorded call writes the value 254.
A check is as good as the calls the corpus makes; the translation keeps the original's form
anyway, as bc20/port does.

## Looking into a failing call

As in bc20/port: `REPLAY_ONLY=N build/replay NAME records/NAME.rec` replays only call N,
`REPLAY_TRACE=1` prints each stand-in call beside the one TCC.EXE made, `REPLAY_WATCH=ADDR`
prints a byte before each stand-in call, and `record.py NAMES --only TEST --out DIR
--per-run 100000 --max 100000` records one corpus test with every call kept.
