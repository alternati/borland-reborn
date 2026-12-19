# How the port is checked

As in bc20/port ([its CHECKING.md](../../../bc20/port/docs/CHECKING.md)), function by
function: every translated function is replayed against calls recorded from Borland's
TCC.EXE running in the tracing emu2 (Exhume's `tools/emu2-trace`, built by
`sh ../../exhume/tools/setup-emu2-trace.sh`). The output-for-output check,
`tools/nativetest.py`, compares the native build with TCC.EXE ([NATIVE.md](NATIVE.md)).
The replay is blind to a byte TCC.EXE never reads: no record holds it, and a translation
that reads it there gets the replay's memory, not TCC's (stage 10e's native build found
such a read, FROM-BC20.md).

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

Stage 10c part 7 (1343 carried functions): its 111 functions were recorded function by
function, 28 at a time, about 2.5 min a batch over all 1759 compile steps; 109 replay every
call (200 each, fewer where the corpus makes fewer), COPY_VECTOR_ELEMENTS and
BCC_TYPE_FINISH have no call. The full `record.py --all --max 200` was started once and
stopped when Windows ran low on memory (a verification run elsewhere was stopped with it),
before it wrote any record; it is not run again yet, so `make check` over all functions,
`inject.py` and the counts below are part 6's.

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

Long jumps: COMPILE_ONE_FILE sets a C45_SETJUMP buffer, and TCC.EXE's REPORT_FATAL, the
error limit and the asm restart long-jump back to it from deep inside the compile. Under
replay `include/setjump.h` takes a host `setjmp` beside the C45_SETJUMP stand-in (and keeps
the 14 bytes the original stored in the buffer); a recorded C45_LONGJUMP to a buffer still
set and unchanged, with more recorded calls to come, jumps back there with the recorded
value, and the replay goes on as TCC.EXE did. Without it the call failed (`call of
C45_LONGJUMP did not return in TCC.EXE, but more calls follow`; COMPILER_MAIN_ENTRY recorded
over ASM.C, 1 of 2).

The stack limit is modelled under replay as in the native build (`include/stack.h`,
[NATIVE.md](NATIVE.md#the-stack-model)): build/replay links `native/stack.c` and its measured
table, the translations are compiled with `-finstrument-functions`, and each replayed call
starts the virtual SP at the SP TCC.EXE entered it with, so a STACK_CHECK fires where
TCC.EXE's `_SP < 892Ch` did. The calls during which TCC.EXE reached it (deep expression
nesting, g++.other/store-expr1.C: PARSE_EXTERNAL_DECLARATIONS calls 169 and 170, which
report "Out of memory" and long-jump out) match, as every other call; bc20/port's replay
left the check out, no recorded call of BCC.EXE reaching its limit. A long jump back into
the replayed call puts the model's depth back as native.c's C45_LONGJUMP does. Not a looser
comparison: the error is compared, where before the port printed a warning instead
(`calls RTL_DVPRINTF with argument 1 = A701084, TCC.EXE passed A70108C`). `make check` with
the model and with it off (`TCC_STACK_LIMIT=0`) differ only there: 200 of 200 against 198
(the model is the fix, and fires nowhere else).

That message pair is no sign of the limit by itself: A70108C is the format of an error's
line and A701084 of a warning's, so any call where TCC.EXE reported an error and the port
went on to its next warning fails with it. g++.law/`init3.C`'s calls do, through the unset
array count (a known difference, below), and a record sample that holds them but none of
the five compiles that reach the limit gives the same 198 of 200 with the model on or off
(2026-12-19: a `record.py --all --max 200` sample, its PARSE_EXTERNAL_DECLARATIONS calls 137
and 138; the model does not fire there because TCC.EXE's check did not either).

Checked in all five compiles that reach the limit (2026-12-19), each recorded alone
(`--only`, every call kept) at the levels of the chain above the recursion that the
recorder writes: all calls match with the model, and with it off exactly the `-c` and `-S`
calls that hold the limit fail, each replay starting at its own recorded SP. The functions
whose calls hold it: g++.other/`store-expr1.C`: PARSE_EXTERNAL_DECLARATIONS, C0DECL,
COMPILE_FUNCTION_DEFINITION, ANALYZE_AND_DECAY; COPYCON: the same, and PARSE_FUNCTION_BODY,
PARSE_STATEMENT_LIST, PARSE_STATEMENT_CPP; g++.other/`op2.C`: C0DECL,
COMPILE_FUNCTION_DEFINITION, PARSE_FUNCTION_BODY, PARSE_STATEMENT_LIST, PARSE_STATEMENT_CPP,
PARSE_DECLARATION, ANALYZE_AND_DECAY; gcc's `pr37669-2.c`: BCC_STATEMENT_MAIN, BCC_STMT_PARSE_NEXT,
BCC_STMT_MEMBER_NEAR, PARSE_BLOCK_BODY, PARSE_STATEMENT_C, PARSE_EXPRESSION,
BUILD_FUNCTION_CALL, STUNARY; `20030216-1.c`: NEW_RETURN_JUMP_BLOCK, EMIT_RETURN_VALUE.
The recorder writes no call of BEGIN_SESSION in any of the five, nor of
PARSE_EXTERNAL_DECLARATIONS in `op2.C` (they read a byte the overlay manager wrote before
their next child, or the long jump lands in them), and the two C compiles never reach
PARSE_EXTERNAL_DECLARATIONS (COMPILE_C_SOURCE parses C), so a sample of those two functions
shows the limit only through `store-expr1.C` and COPYCON.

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

bc20/port's way with a made call TCC.EXE does not run sanely is to leave it out in inject.py,
counted and named, as there is nothing to compare (it has no other filter: a garbage
argument TCC.EXE does run sanely is kept and compared, and a value the original leaves
unset is the translation's `UNSET_*` mark). One more rule here, which bc20/port's injection
did not need: **a call whose expression node argument is no node** is left out. The
functions are those whose 1.01 definition takes a parameter named `node` that its body reads
as an expression node (`EXPR_W(node, ...)` and the like: 108); the call is left out when its
record shows that TCC.EXE read the expression pool's segment word as 0 (the pool not made
yet: `no pool`), or, for a node other than 0, the node's operator word above 1.01's last
operator (EOP_FIELD_REF, 4Ah) or its kind word above the last type kind (TK_ENUM, 15h: `no
node`). Node 0 is let through: the compiler passes it for real (cfront's `sin.C` analyses
node 0, NATIVE.md). The compiler makes no such call: over every recorded call of the 108
functions in records/ (4108, each read by the same test), none is one. Such a value comes
only from inject.py's random words or the trigger's own words of another kind, and on it
1.01's code goes where the port cannot follow: GENERATE_OPERATOR, for an operator in neither
operand range, takes its operands from its own unset locals (TCC.EXE's stack garbage, used
as op numbers: NEW_CODE_NODE marks ops at garbage indices), EMIT_FLOAT_CONSTANT emits as
many bytes as its unset size says, and with no pool a node's bytes are the interrupt vectors
and its operator flags code past DGROUP. With 120 variants (2026-12-19):
GENERATE_REGISTER_ARGUMENT 72 calls kept, 20 left out (no node), all 72 matching, where one
of its 94 failed before (call 23: node 1055h, operator 7273h, `byte 61ABC is 00, TCC.EXE left
33`, the op pairs of TCC.EXE's garbage); COMPARE_MEMBER_POINTERS 16 kept, 23 left out (19 no
pool, 4 no node), all matching. The comparison of the calls kept is unchanged, and no call
of the corpus goes through the rule.

The rule was widened after a verification run on another machine (2026-12-19) found four
injected records failing, one of which crashed build/replay. Each was reproduced with
`inject.py LOWER_MEMBER_POINTER_CALL BCC_NODE_ERROR FATAL_EXIT GENERATE_REGISTER_ARGUMENT
--variants 120` over several seeds (1 to 5 for all four, 6 to 13 for LOWER_MEMBER_POINTER_CALL),
and each failing call is a state the compiler cannot make:

- **The node a pointer argument points to.** LOWER_MEMBER_POINTER_CALL takes far pointers
  to its caller's node words (`EXPR_W(*left, ...)`); the injected pointers point anywhere
  (the interrupt vectors, DOS's data), and the words there are no nodes. The rule now
  takes such parameters too (5 functions: C6PRE, ELIDE_COPY_ASSIGN,
  FINISH_CONSTRUCTOR_BODY, HOIST_SIDE_EFFECTS, LOWER_MEMBER_POINTER_CALL), and a node is
  also no node when it lies outside the pool's bytes in use (below 2, or at or past the
  pool's used count, EXPR_POOL_SEG_P + 4: nodes past the end read zeros that pass the
  operator test). One more state: REWRITE_MEMBER_CALL, LOWER_MEMBER_POINTER_CALL's only
  caller, sets `*sequence=0` and passes it on untouched, so another word there is left out
  (`POINTED_WORDS`). On such garbage 1.01's code and the port part on bytes TCC.EXE never
  read: one call made COUNT_BASE_PATHS recurse without end on poison (type F4F4h) until
  the host stack overflowed, the replay's segfault; others failed or hung. With the rule,
  every LOWER_MEMBER_POINTER_CALL call kept over the 13 seeds matches (11 to 21 a seed).
- **Pointer arguments that overlap.** REWRITE_MEMBER_CALL passes LOWER_MEMBER_POINTER_CALL
  `&target` and `&callee`, two locals of its own frame, and `sequence`, its own caller's
  pointer (PREPARE_CALL's, from ANALYZE_CALL's `&selected`, a frame further up): three
  distinct words. Injected pointers can share bytes, and then a write through one changes
  the node read through another. A later run (2026-12-19, `--variants 120`, another
  machine) failed on one: `sequence` DS:0001 over `right` DS:0000, both reading 0, so
  `*sequence=ANALYZE_EXPRESSION(...)` (0120h) turned `*right` into node 2000h, past the
  pool's bytes in use, and 1.01's code and the port parted there (`byte 0A700 is 00,
  TCC.EXE left 8B`, and words at 44C36 and 44C46 TCC.EXE wrote and the port did not). The node test
  sees only the word as read at entry. Left out: a call two of whose pointed words share a
  byte (`DISTINCT_POINTERS`, counted `overlap`), whole or in part; overlapping calls kept
  before matched by chance, but each is a state the compiler never makes. The test is for
  LOWER_MEMBER_POINTER_CALL alone, which the corpus never runs, so it leaves out no corpus
  call. With `--variants 400`, seeds 1 to 10: 197 calls kept (10 to 27 a seed), all
  matching, 229 left out by the new test; no crash.
- **Node 0 where the compiler never passes it.** GENERATE_REGISTER_ARGUMENT's only caller,
  GENERATE_CALL, loops `while((arg=NEXT_REGISTER_ARGUMENT(child))!=0)`, so node 0 is left
  out for it (`NEVER_NODE_0`); with node 0's garbage operator (C800h) 1.01's code generator
  uses its own unset locals (`byte 61106 is 00, TCC.EXE left 07`). Node 0 stays let through
  everywhere else.
- **A message number whose text asks for arguments.** BCC_NODE_ERROR and FATAL_EXIT pass
  a message number alone; with a random one whose text has a `%s`, RTL_DVPRINTF walks
  past the arguments into the target's saved frame pointer and return address, which in
  the port are its scratch frame (`before BCC_NODE_ERROR calls RTL_DVPRINTF, byte F0000 is
  54, TCC.EXE had F9`: F000:0000 is the scratch area the replay maps TCC's frame to).
  Left out: a call whose callee read the target's own return address or saved frame
  pointer (`no args`); the compiler passes each message the arguments its text asks for.

Over the records in records/ (4145 calls of the 112 functions the node rule covers, corpus
records but for these targets' injected ones) no corpus call is left out by the new tests,
and over all of records/ (69028 calls) no call's callee reads its own frame (above). build/replay itself now
catches a crash (SIGSEGV or SIGBUS, on an alternate stack so a host stack overflow is caught
too): the call fails with `crashed the replay`, and the run goes on, where it used to stop
with `Segmentation fault`.

records/ was then injected again with the rules: GENERATE_REGISTER_ARGUMENT 49 calls (32 left
out, no node) and FATAL_EXIT 43, `--variants 120`; LOWER_MEMBER_POINTER_CALL 41 (164 no
node, 6 cut, 2 stack) and BCC_NODE_ERROR 3, `--variants 400` (with 120, BCC_NODE_ERROR's one
call was left out, no args, and LOWER_MEMBER_POINTER_CALL kept 13). Every call kept matches.
With the overlap test LOWER_MEMBER_POINTER_CALL was injected again (`--variants 400`, seed
1): 17 calls (164 no node, 25 overlap, 6 cut, 2 stack), all matching.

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

An outside program built by Turbo C++ 1.01 can be added to the corpus as modtest adds it
(`--corpus-dir` or `$TC101_PROGRAM_CORPUS`); `tools/nativetest.py` takes it the same way
(stage 10f, [NATIVE.md](NATIVE.md#comparing-it-with-tccexe)). With one of 14 C files, the
native build and TCC.EXE agree on 1773 of 1787 steps, every one of the program's 28 among
them. The 14 left are the known differences, each confirmed by a record of the function
concerned made with every call kept, and its replay:

- PARSE_ARRAY_DECLARATOR over the whole corpus: 886 different calls, 884 matching. The 2
  that do not are `sizeof2.C`'s, where TCC.EXE's count, never set, was 0 and the port's is
  bc20/port's 2. That is the one place in the records where an unset value of TCC.EXE's
  stack decides the path inside a translated function, and the comparison is not loosened
  for it: those 2 calls stay failing, and are named here and in NATIVE.md. A `record.py
  --max 200` run that keeps one of them makes `make check` report it the same way. A record
  of a caller whose call holds the whole declaration (PARSE_EXTERNAL_DECLARATIONS,
  BEGIN_SESSION) also sees the follow-on messages the count decides, so its calls from four
  of the five compiles fail too, with the model on or off: `init3.C`'s `calls RTL_DVPRINTF
  with argument 1 = A701084, TCC.EXE passed A70108C` (TCC.EXE's "Array size too large"
  where the port goes on to its warning), `crash28.C`'s and `sizeof2.C`'s `calls
  RESIZE_POOL_BLOCK, where TCC.EXE called RTL_DVPRINTF`, `mangle10.C`'s RTL_DVPRINTF
  argument (PARSE_EXTERNAL_DECLARATIONS only; BEGIN_SESSION's calls there are not written).
  COMPILE_ONE_FILE, which holds the whole compile, fails the same way in `crash28.C` and
  `init3.C`; its calls in the other three are not written, and `inline4.C` has no call
  written of any of the four top-level functions (below).
- CHECK_DOT_MEMBER over cfront's `sqrt.C` and `sin.C`: 814 calls, all matching. Node 0's
  bytes come from the record, so the replay does not see that the native heap's bytes
  differ.

### The top-level functions over the whole corpus

A function's call holds everything its callees do, so a record of the top-level functions
with every call kept checks the translations on all of the corpus at once, bytes no output
shows included. Two samples of PARSE_EXTERNAL_DECLARATIONS and BEGIN_SESSION found two
faults in compiles nativetest calls identical (gcc's `inline1.C`: INPUT_REFILL; cfront's
`abs.C`: RTL_LDOUBLE_ROUND_TO_DOUBLE; both fixed, FROM-BC20.md). Then COMPILE_ONE_FILE,
COMPILE_C_SOURCE, BEGIN_SESSION and PARSE_EXTERNAL_DECLARATIONS were recorded over all 1759
compile steps (2026-12-19), every call kept (`--per-run 100000 --max 100000`), 40 corpus
names at a time with `--only`, each chunk replayed and its records deleted before the next
(about 22 min on 12 cores with `--jobs 8`):

| Function | Calls | Matching | Failing |
|---|---|---|---|
| COMPILE_ONE_FILE | 1485 | 1481 | 4: `crash28.C`, `init3.C` (`-c` and `-S`) |
| COMPILE_C_SOURCE | 859 | 859 | 0 |
| BEGIN_SESSION | 671 | 667 | 4: `crash28.C`, `init3.C` |
| PARSE_EXTERNAL_DECLARATIONS | 767 | 759 | 8: `mangle10.C`, `crash28.C`, `init3.C`, `sizeof2.C` |

Every failing call is the unset array count (above), with its documented message, each
confirmed by recording its compile alone and replaying it. No call of the other 1751 steps
fails, the five that reach the stack limit among them. The recorder writes fewer calls than
there are compiles (above: a call is not written when, for example, the long jump lands in
it), so such a step is checked only through the functions below it.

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
| LIST_FINISH (cpp, stage 10c part 7) | a far class marked near and a near one far | 0 of 200: `byte 714FE is 2C, TCC.EXE left 34` |
| C13EMIT (cpp, stage 10c part 7) | the slot table's last entry not emitted (`index < count`) | 1 of 200: `byte 3818D is F4, TCC.EXE left 00` |
| RANK_CONVERSION (cpp, stage 10c part 7) | MATCH_RANK's rank returned one higher | 125 of 200: `AX is 0008, TCC.EXE left 0007` |
| GENERATE_OPERATOR (codegen, stage 10c part 8) | rule 10's operands swapped | 159 of 200: `byte 6E620 is 03, TCC.EXE left 02` |
| EMIT_COMPARE (codegen, stage 10c part 8) | the block's jump kind inverted (`kind ^ 1`) | 2 of 200: `byte 3FA68 is 0A, TCC.EXE left 0B` |
| NEW_CONSTANT_NODE (codegen, stage 10c part 8) | the high word stored as the value | 35 of 200: `byte 6E61C is 00, TCC.EXE left 0D` |
| RECORD_REGISTER_MOVE (codegen, stage 10c part 8) | a history entry of 2.0's 9 bytes (1.01: 10) | 0 of 200: `byte 1279A is 09, TCC.EXE left 0A` |
| MAKE_BINARY_NODE (expr, stage 10c part 9) | the right operand stored as the left | 0 of 200: `byte 41D8E is 9E, TCC.EXE left 6A` |
| BCC_SYMBOL_CREATE (types, stage 10c part 9) | the name hash shifted by 5, not 6 | call 0: `did not return within 2 seconds` (the wrong bucket's chain) |
| C13SLOT (cpp, stage 10c part 9) | the binary search's comparison reversed | 23 of 200: `AX is 999A, TCC.EXE left 99A0` |
| COMMENT_LINE (preproc, stage 10c part 9) | the line end consumed, not left for the caller | 0 of 200: `byte 124AC is 1B, TCC.EXE left 1A` |
| GENERATE_CALL (codegen, stage 10d) | an ordinary call's register mask 1054h, not 1055h | 50 of 200: `byte 71EC6 is 54, TCC.EXE left 55` |
| EMIT_INITIALIZER_VALUE_FAR (codegen, stage 10d) | an int's high byte shifted by 9, not 8 | 149 of 200: `byte 4B899 is 01, TCC.EXE left 03` |
| SCAN_FINISH (preproc, stage 10d) | the line end consumed, not left for the caller | 0 of 200: `byte 124AC is B7, TCC.EXE left B6` |
| COMPILER_MAIN_ENTRY (driver, stage 10d) | the default heap size one paragraph short | 0 of 200: `calls INIT_HEAP with argument 2 = 9FFF, TCC.EXE passed A000` |
| REFINE_KIND_10_OPERAND_STUB (codegen, stage 10d) | a register variable in SI or DI given class 14, others 13 | 193 of 200: `AX is 000E, TCC.EXE left 000D` |
| STACK_CHECK under replay (after stage 10e) | the stack model off (`TCC_STACK_LIMIT=0`), or the table without the pairs of the compiles that reach the limit | PARSE_EXTERNAL_DECLARATIONS 198 of 200: `calls RTL_DVPRINTF with argument 1 = A701084, TCC.EXE passed A70108C` |
| PARSE_ENUM_SPECIFIER (parser, stage 10d) | the latent error put back: the tag's name read at 2.0's offset 9 | PARSE_EXTERNAL_DECLARATIONS call 181: `did not return within 2 seconds` (its own 200 records take no `enum name` path) |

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

Two more planted in stage 10c part 7 were not caught (200 of 200 each), checked against the
part's records made function by function (the full re-record was stopped for memory, below):
COMPILE_INLINE_BODY saving and restoring 2.0's 19-byte token records (1.01: 20h) loses only
the last byte, which no recorded call changes between the save and the restore; and
RANK_CONVERSION ranking a promotion 4, not 5, a path no recorded call reaches (MATCH_RANK
ranks every argument the corpus passes before it). A planted TYPE_RESOLVE returning the
function, not its slot, tried first, was not caught either: no recorded call finds a
virtual function to override in the class itself.

COMPARE_NAME's is not caught: no recorded call compares two bytes that differ by more than 127,
where the two forms part. Nor STREAM_PUT_INT's first: no recorded call writes the value 254.
A check is as good as the calls the corpus makes; the translation keeps the original's form
anyway, as bc20/port does.

Stage 10c part 8's codegen functions were recorded function by function (at most 15 a run,
beside a full re-record) and replayed: 135 match all their recorded calls. A record made
before a callee was translated holds the callee's calls as its caller's, so the 14 whose
callees came later (GENERATE_FUNCTION_CODE, NEW_SWITCH_BLOCK, NEW_EXPRESSION_BLOCK,
NEW_RETURN_JUMP_BLOCK, NEW_BRANCH_BLOCK, ELIMINATE_REDUNDANT_LOADS, EMIT_CALL_INSTRUCTION,
GENERATE_ARGUMENTS_BY_WEIGHT, GENERATE_BITFIELD_LOAD, GENERATE_BITFIELD_STORE,
GENERATE_BITFIELD_INC_DEC, PUSH_ARGUMENT_LIST, EMIT_EVAL_STACK_INSN, EMIT_REG_ASSIGNED_BINARY)
were recorded again after the last translation and match all. EMIT_HELPER_CALL_FOR_NODE has
no call over the corpus. EXPR_REGISTER_NEED was first checked only through
LABEL_REGISTER_NEED's records (its own were INLINEXP.C's static of that name, FROM-BC20.md);
record.py's SAME_NAME now records it at FLOWBLK.C's offset.

Stage 10c part 9's 100 functions were recorded function by function (at most 15 a run) and
replayed: all match every recorded call but three with no call over the corpus (TYPE_CHECK2,
FLUSH_PENDING_POOL, HANDLE_NEGATED_FLAG_OPTION). Their translation made 139 earlier records
stale (a record holds an untranslated callee's calls as its caller's: callers of
FIND_MEMBER_BY_NAME, MAKE_POINTER_TYPE, EMIT_DECIMAL, ENCODE_ASM_INSTRUCTION,
OBJ_RECORD_BUFFER, LEX_NEXT_TOKEN and the expression node makers above all); those 139 were
recorded again after the last translation and match all.

Stage 10d's 9 functions, their 14 callers, and the seven top-level functions that stopped
returning once stage 10c part 7 let an `enum name` inside a class reach PARSE_ENUM_SPECIFIER
(FROM-BC20.md) were recorded after the last translation (at most 15 a run) and replayed: all
match every recorded call (PARSE_ELIF has 2 calls over the corpus, PARSE_PRAGMA 178). The
four register-argument helpers have no call over the corpus (no source declares a function
with 1.01's register convention); they are checked only through GENERATE_CALL's records. Of
the six errors planted, one more was not caught at first: REFINE_KIND_10_OPERAND_STUB
returning 14 for the address of an auto or parameter (200 of 200; no recorded call takes that
path, though the corpus runs it), so another was planted on its register-variable path
(above).

## Looking into a failing call

As in bc20/port: `REPLAY_ONLY=N build/replay NAME records/NAME.rec` replays only call N,
`REPLAY_TRACE=1` prints each stand-in call beside the one TCC.EXE made, `REPLAY_WATCH=ADDR`
prints a byte before each stand-in call, and `record.py NAMES --only TEST --out DIR
--per-run 100000 --max 100000` records one corpus test with every call kept.
