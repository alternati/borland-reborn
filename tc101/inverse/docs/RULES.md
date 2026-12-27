# Exhume's compiler.md checked against TCC's source

Every compiler-behaviour rule of Exhume's `profiles/borland-tc101/compiler.md` (the
author's, 23c1db6, and the rules added to it from BUMPY), checked against Turbo C++ 1.01's recovered code generator
and against compiles: each rule has an id, its section and a paraphrase, where it was learned
(UW2: the author, from Ultima Underworld II; BUMPY: from another game, Bumpy), a status, the
mechanism in TCC's source and the probe that proves it (`tests/`, `make check`).

Source references are to `tc101/port/src/` at commit 05b8df8 (file:line, function), the
native port of TCC.EXE whose every function is checked against TCC.EXE
(`tc101/port/README.md`). Probes compile with libtcc101, which gives TCC.EXE's output.

Status:

- **confirmed**: the source and a probe agree with the rule as written.
- **refined**: true, but the source shows the condition is narrower, wider or different from
  what the rule says; the entry says what the condition is.
- **corrected**: the rule as written is wrong; the entry says what holds.
- **not reproduced**: a probe of the rule's own example does not give what it says; the
  rule may depend on context the probe lacks. The probe records what TCC does instead.
- **not settled**: the source does not decide it, or it needs the game's own code.
- **out of scope**: about a tool, the linker, the runtime or a game file, not the compiler.
- **pending**: not checked yet.

Ids follow compiler.md's order; numbers left out were folded into a neighbour (R-012 into R-007) or skipped.

Counts, over 233 rules (every id in the tables): 171 confirmed, 31 refined, 11 corrected, 0
not reproduced, 0 not settled, 20 out of scope, 0 pending; and 19 new rules. `make check`:
143 probes, all pass.

Out of scope as a whole: the "Tools" section (match.py, verify.py, targets, listings, sibling
builds); it describes Exhume's tools.

## Switches

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-001 | `-d` stores a repeated literal once | UW2 | confirmed | lexer/strlit.c:31-32 (EMIT_ARGS: only under OPTION_MERGE_STRINGS) calls codegen/bytepool.c:40-62 MERGE_DUPLICATE_BYTES | P-001 |
| R-002 | `-Y`: the address of a far function of the same file is a fixup (`seg _f`), not `cs` | UW2 | confirmed | not traced | P-002 |
| R-003 | without `-Z`, `mov bx,[p]` is reloaded after every store through it | UW2 | refined | see R-103 and N-010: only a pointer that lives in memory (a global, an address-taken or `-r-` variable) is forgotten after a store through a pointer; one in an auto or parameter is kept | P-003, P-052 |
| R-004 | passing a same-file function's address: `push cs` without `-Y`, a relocated segment with it | UW2 | confirmed | not traced | P-002 |
| R-005 | argument-less functions without a frame need `-k-`; `-Y` forces the frame even with `-k-` | UW2 | refined | codegen/frame.c:180-181 EMIT_PROLOGUE: a frame when there are locals, parameters, a stack balance, the standard-frame switch, or overlay code and a **far** function. `-Y` is refused outside medium, large and huge (P-004 D) | P-004 |
| R-006 | BUMPY T0BF9 and T0203 need `-Z`: stores through one far global pointer after one `les bx` | BUMPY | confirmed | codegen/peephole.c:213 ELIMINATE_REDUNDANT_LOADS: a store through a pointer forgets memory values unless OPTION_SUPPRESS_RELOADS (`-Z`) | P-003 |
| R-007 | `-N`: `push bp; mov bp,sp; cmp [__stklen],sp; ja +3; call N_OVERFLOW@` in every function, 9 bytes | BUMPY | confirmed | codegen/flowblk.c:181-182 APPEND_BLOCK_CHAIN emits the stack check with the outermost scope | P-005 |
| R-008 | which switches each UW2 and BUMPY file used (seg012, seg038, seg045, T7120 ...) | both | out of scope | facts about the game files | |
| R-009 | `#pragma option -a` works mid-file; `-a` pads a switch table; where the pad appears depends on the file's start | BUMPY | refined (settled) | codegen/switch.c:362-363 EMIT_SWITCH_JUMP_TABLE (and 334-335 for value tables) aligns under BCC_PACK_FLAG (`-a`) through output/objsegs.c:150-164 ALIGN_SEGMENT_EVEN: one 0 byte when the size of the file's own code segment so far is odd. So the pad depends on the parity of the table's offset from the start of the .OBJ's code segment, that is on every byte of code before it in the same file. `#pragma option -a` before the function gives the same bytes as `-a` | P-006 |
| R-010 | `-O-` turns cross-jumping off | BUMPY | confirmed | codegen/cgdriver.c:52-55 GENERATE_FUNCTION_CODE: CROSS_JUMP_PASS and ELIMINATE_REDUNDANT_LOADS run only when optimising; so do RESOLVE_JUMP_TARGETS and OPTIMIZE_JUMPS (33-36) | P-007 |
| R-011 | compact model: `char *` is far (`les bx`), a literal argument is `push ds; mov ax,offset; push ax`, helpers are `N_` | BUMPY | confirmed | not traced | P-008 |
| R-013 | without `-1` a constant argument is `mov ax,imm; push ax` (`mov al,imm` for a char) | BUMPY | confirmed | not traced | P-009 |
| R-014 | a `long` copy loads both halves first, stores the high word first, and is 2 bytes longer than two `int` copies | BUMPY | refined | near globals, `-mc`: the high half goes to AX, the low to DX, and the **low** word is stored first; still 2 bytes longer (DX moves have no short form). The store order seen in BUMPY must come from its context | P-010 |

R-009, settled: why `-a` on the whole of T0BF9 made sub_12A0A one byte short. Not the pad and
not the code: a struct in the C written for it. T0BF9.C
read the map through `struct s_27 { char pad[0x20]; struct { unsigned char a, b, c; } m[2]; char
pad2; }`, 27h bytes. `-a` rounds the size of every struct up to even (parser/cdecl.c:1020-1023
BCC_STMT_ALLOC) and aligns the members over one byte (types/fldplace.c:25-26), so the inner struct
grows from 3 to 4 bytes and the outer one from 27h to 2Ah. The index `[y >> 1]` is then a
multiplication by a power of two, which becomes shifts (expr/constfld.c:262-271 FOLD_EXPRESSION):
`mov dx,3; imul dx` (`BA 03 00 F7 EA`, 5 bytes) becomes `shl ax,1; shl ax,1` (`D1 E0 D1 E0`, 4
bytes), and the outer factor 27h becomes 2Ah (same size). Measured on the real file: 6Eh bytes
without `-a`, 6Dh with it, and 6Eh with the original bytes when only the struct is declared under
`#pragma option -a-`. Reduced in P-201.

The current source has the map as a plain array (`bg[20][13][3]`, board_draw_bg in GAME.C), and
arrays of char are not rounded, so the constraint is gone: GAME.C, MONSTER.C, BALLMOVE.C,
GFXSETUP.C and HISCORE.C each give the same code, data, fixup places and publics with `-a` as a
switch for the whole file as with their `#pragma option -a` (measured). So the bytes no longer
argue for a switch in the middle of the original file.

## Names and public order

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-040 | identifiers keep 32 characters (33 with the underscore) | UW2 | confirmed | lexer/lexer.c:1120-1135 LEX_WHITESPACE copies at most NAME_LIMIT characters and skips the rest; NAME_LIMIT (DS:168B) is 32 by default; that the `-i` switch sets it is not traced | P-030, P-180 |
| R-041 | two externs at one address: one function with two names | UW2 | out of scope | tools | |
| R-042 | publics in descending order of the key `(c0 + 256*c1 + 8*c[n-2] + 64*n) & 1023`, ties in reverse order of first sight | UW2 | confirmed | the key is TCC's identifier hash: types/namepool.c:64-68 BCC_SYMBOL_CREATE (one character: the character itself); a bucket's chain keeps first-sight order (70-82). How the public records come out bucket by bucket is not traced | P-031 |
| R-043 | ties are reordered by an early prototype | UW2 | confirmed | as R-042: a prototype is the first sight | P-031 |
| R-044 | a static function has no overlay stub | UW2 | out of scope | linker | |
| R-045 | byte-identical functions under two sibling names | UW2 | out of scope | sibling build | |
| R-046 | static data does not appear in a sibling's symbols | UW2 | out of scope | sibling build | |

## Data layout

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-050 | `_DATA`: initialised data in definition order, local array initialisers where their function is, then the literal pool in order of first use | UW2 | confirmed | not traced | P-032 |
| R-051 | `_DATA` starts word-aligned | UW2 | confirmed | the segment is `word` | P-032 |
| R-052 | `_DATA` items are not aligned between one another | UW2 | refined | true without `-a`; with `-a` every object over one byte is word-aligned (R-009) | P-032 |
| R-053 | `if (0) f("...")` keeps the literal, emits no code | UW2 | confirmed | literals enter the pool when lexed (lexer/strlit.c:31-32) | P-033 |
| R-047 | `-d` shares repeated literals | UW2 | confirmed | as R-001 | P-001 |
| R-048 | `-d` merges string tails too | UW2 | refined | codegen/bytepool.c:40-62 MERGE_DUPLICATE_BYTES looks for the new literal, NUL included, in the pool bytes **before** it, lowest offset first. So a literal merges into the tail of an earlier one, never the other way: `"gate"` after `"garden gate"` merges, before it does not. `""` takes the first NUL in the pool (N-004) | P-001, P-038 |
| R-056 | a block-local initialised array puts its initialiser in `_DATA` where the function is | UW2 | confirmed | | P-032 |
| R-057 | pointer tables in data carry fixups | UW2 | out of scope | verify.py | |
| R-058 | an empty string can be another file's padding byte | UW2 | out of scope | linker; within a file see N-004 | |
| R-059 | `_BSS` by ascending key, ties in definition order; ints word-aligned; function statics where defined | UW2 | confirmed | key as R-042; the function-static part is not probed | P-034 |
| R-060 | the `_BSS` key is computed on the name cut to 32 characters | UW2 | confirmed | the lexer cuts every identifier to NAME_LIMIT (32) before the symbol is made (lexer/lexer.c:1120-1135 LEX_WHITESPACE; preproc/preproc.c:573-579 for the preprocessor), so the key is the cut name's | P-180 |
| R-061 | in `_BSS` anything over a byte is at an even offset, even without `-a` | UW2 | confirmed | | P-034 |
| R-062 | an uninitialised public is a PUBDEF in `_BSS`, not a COMDEF | BUMPY | confirmed | | P-034 |
| R-063 | static uninitialised data is in `_BSS` | UW2 | confirmed | | P-034 |
| R-064 | a file's `_BSS` is one unit | UW2 | out of scope | linker | |
| R-065 | globals in another file's gap may be extern | UW2 | out of scope | method | |
| R-066 | each `far` variable has its own paragraph-aligned segment `FILE<n>_FAR`, class FAR_DATA, in definition order; an uninitialised far definition after an `extern` of it is near data | UW2 | refined | driver/segnames.c:157-184 DEFINE_FAR_SEGMENT; n starts at **5** (segnames.c:220, INIT_SEGMENT_NAMES) and counts every far segment the file makes, the one made for an `extern far` declaration included: after `extern int far fx; int far fx;` the next far variable is in `T6_FAR` | P-035, P-036 |
| R-067 | an array whose base looks two bytes early may be indexed from 1 | UW2 | confirmed | as R-068 | P-037 |
| R-068 | `table[i - 1]` with 7-byte records: `imul 7` and the base minus 7 | UW2 | confirmed | | P-037 |
| R-069 | `m[a + 1][b + 1]` folds into the displacement (`+4`) | UW2 | confirmed | | P-037 |
| R-070 | arrays indexed `[side][slot]` | UW2 | out of scope | reading of one game's code | |
| R-071 | struct field offsets must be exact | UW2 | out of scope | method | |

## Frames, locals and register variables

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-020 | locals go down from `bp-2` in declaration order; initialisers run in declaration order | UW2 | refined | codegen/frame.c:68-103 ASSIGN_LOCAL_OFFSETS, called twice (codegen/cgdriver.c:58-60): first every local of 10 bytes or less, in variable-table order (declaration order), each scope's children after it; then the larger ones below all of those. A local that is never used, or lives in a register, gets no slot (frame.c:72-74) | P-011, P-014 |
| R-021 | `-G` gives `add sp,N` (or `inc sp; inc sp`) after calls and `push bp; mov bp,sp; sub sp,N` instead of `enter`; `leave` at the end | UW2 | refined | codegen/emitblk.c:171-183 EMIT_BLOCK_INSTRUCTIONS: `add sp,N` with `-G` or above 4 bytes, else one or two `pop cx`. codegen/frame.c:183-184: `enter` only with `-1`, without `-G` and without `-Y`, when there are locals; frame.c:240-242: `leave` whenever `-1` and locals | P-012 |
| R-022 | locals of different blocks share stack slots | UW2 | confirmed | frame.c:96-100: each child scope starts where its parent ended | P-013 |
| R-023 | odd-sized local arrays go after the scalars, even-sized keep their place | UW2 | corrected | the test is the size, not its parity: every local **over 10 bytes** (any type) goes below all locals of 10 bytes or less (frame.c:83-87). `char x[11]` and `char y[12]` both go below, `char z[10]` keeps its place; a small initialised array keeps its place for the same reason | P-014 |
| R-024 | after a `char` local, an int or array starts at an even offset | UW2 | confirmed | frame.c:89-90: every type but char and unsigned char is aligned down to even | P-011 |
| R-025 | with `-Z` and `-r` up to two int-sized locals or parameters go in SI and DI; in T0BF9 the first declared went to DI | both | corrected | `-Z` plays no part (P-015 builds both). See N-001, N-002, N-006: candidates are scored and the best takes SI, the next DI; the first declared lands in DI when the later one scores at least as much | P-015 |
| R-026 | which candidate gets SI "is not a simple rule" | UW2 | refined (settled) | codegen/regvars.c:192-247 REGISTER_VARIABLE_SCORE and 155-180 FIND_BEST_REGISTER_VARIABLE: the highest score gets SI; ties go to the later entry (N-001); a parameter's score is 1 lower than an auto's with the same uses (N-002) | P-015, P-016 |
| R-027 | two `register` locals: sometimes the first gets SI, sometimes the second | UW2 | refined (settled) | both get 8000h added; between them the score decides, a tie the later declared | P-017 |
| R-028 | an explicit `register` overrides the default choice | UW2 | confirmed | regvars.c:228-229: 8000h | P-017 |
| R-029 | `register` on a parameter can put it in a register | UW2 | confirmed | as R-028 | P-017 |
| R-030 | a register copy of a parameter (`register int f = which;`) | UW2 | confirmed | the copy takes SI; the parameter keeps its stack slot and a direct use reads `[bp+N]`. Without a copy the parameter itself takes SI and is never read from the stack after the load (a parameter whose address is taken is no candidate: N-002) | P-023 |
| R-031 | a third int would usually go on the stack | UW2 | confirmed | codegen/codepass.c:132-137 RESERVE_ALL_REGISTERS: the first round can hand out only SI and DI | P-019 |
| R-032 | a register variable used in two blocks may need a block-scoped `register int` in each | UW2 | confirmed | the scores decide (N-001, N-002): a variable per block is a candidate per block, each with its own uses, while one function-level variable adds up the uses of all blocks (codegen/regvars.c:192-247 REGISTER_VARIABLE_SCORE), so it can pass another variable and take SI from it (regvars.c:145-180 FIND_BEST_REGISTER_VARIABLE). In P-204 the function's other variable, a `register` parameter, has 32771 against 32770 for each block's and takes SI, both blocks' variables DI; with one variable for both blocks (32773) SI and DI change places, at the same size. UW2 code behaves so too when its block variables are moved to the function (measured, not in this repository). When no other variable competes the two forms are the same (P-024) | P-024, P-204 |
| R-033 | `= i++` folded into a char store lets a register int take SI | UW2 | confirmed | a separate `buf[n] = i;` is a byte-sized use of `i`, which bars SI and DI (codegen/varuses.c:41-42, R-037), so `i` goes to DX in the second round; `buf[n] = i++` stores a copy of the value (`mov ax,di`), so `i` keeps its SI/DI candidacy (DI in P-025, SI going to the loop counter) | P-025 |
| R-034 | in a function with no calls a third int can live in CX | UW2 | refined | the second round (cgdriver.c:49-50, after allocation) gives the remaining candidates the registers still free in their scope, the lowest first: DX, then BX, then CX (P-019 gets DX). CX is first only for a char used as a shift count (regvars.c:206-207) | P-019 |
| R-035 | CX for a block-scoped `register int` in a block without calls | UW2 | confirmed | regvars.c:157: the free mask is per scope (CNODE_SCOPE_REG_MASK) | P-020 |
| R-036 | char register variables in CL and DL; the first char assigned takes CL | UW2 | corrected | chars are candidates only in the second round; the higher score takes the lowest free byte register, in the order DL, BL, CL (P-021: `b` with 3 uses DL, `a` with 2 BL). CL came first in UW2 only if DL and BL were busy | P-021 |
| R-037 | an int also stored as a char stays on the stack | UW2 | confirmed | codegen/varuses.c:41-42 TALLY_WEIGHTED_USES: a byte-sized use of a variable (op 0Fh) bars SI and DI | P-022 |
| R-038 | a free DI may be scratch, pushed and popped | UW2 | confirmed | SI and DI are allocatable registers when no register variable holds them, and any use saves them in the prologue: SI alone as scratch with no register variable (P-026 a), DI as scratch beside a register variable in SI (P-026 b). So `push si` or `push di` does not prove a register variable | P-026 |

## Reloads and register reuse

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-100 | control-flow shape changes register reuse | UW2 | confirmed | N-010 | P-054 |
| R-101 | without `-Z` a store through a global pointer reloads it; within a statement and into an if body BX is reused | UW2 | confirmed | N-010 | P-050 |
| R-102 | a direct store to a global keeps the register | UW2 | confirmed | codegen/peephole.c:192-210: a store to a variable leaves its register holding the variable | P-051 |
| R-103 | stores through a far pointer parameter do not force a reload, except after an if/else storing in both arms; through near globals always | UW2 | refined | the pointer's home decides, not near/far: codegen/peephole.c:75 REGISTER_HOLDS_VALUE forgets after a pointer store only variables that live in memory (VAR_FLAGS 4: globals, `-r-`, ...). The if/else case is N-010's jump target | P-052 |
| R-104 | an early `return` forces a reload | UW2 | confirmed | N-010: the code after `if (c) return;` was the branch's target before jump optimisation inverted it | P-053 |
| R-105 | an empty else-if arm forces a reload | UW2 | confirmed | N-010 | P-055 |
| R-106 | `if (x != K) continue;` forces a reload at the fall-through | UW2 | confirmed | N-010 | P-054 |

## Types and widening

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-110 | int parameter from a byte: `mov ah,0`; char return `mov al`; int `mov ax` | UW2 | confirmed | | P-060 |
| R-111 | `!f()`: `mov ah,0; neg; sbb; inc` for unsigned char, `cbw` for char | UW2 | confirmed | | P-061 |
| R-112 | only `!f()` widens an unsigned char result | UW2 | confirmed | `f() ? 1 : 0` not probed | P-061 |
| R-113 | `return f(0);` of a char keeps AL | UW2 | confirmed | | P-060 |
| R-114 | `!(...)` gives `or ax,ax`, `(...) == 0` `or al,al` | UW2 | confirmed | | P-062 |
| R-115 | `!c` on a char parameter: `mov al; cbw; or ax,ax`; `c == 0`: `cmp byte` | UW2 | confirmed | | P-062 |
| R-116 | unsigned char parameter: `if (c)` `cmp byte`; `if (!c) return;` widens | UW2 | confirmed | | P-062 |
| R-117 | `(g & K) == 0` is `test byte [g]`; `!(g & K)` widens | UW2 | confirmed | | P-063 |
| R-118 | `((c >> n) & 1) == 0`: `test al,1`; `!(...)`: `test ax,1` | UW2 | confirmed | | P-063 |
| R-119 | `g -= 4` against `g = g - 4`; `y += 2` against `y = y + 2` on a register; `g = g + -p[1]` against `g += -p[1]` | BUMPY | confirmed | the `add ax,0FFFCh` is R-141 | P-064, P-065 |
| R-120 | `c ? g++ : (g = 0);` against `++g` and if/else | BUMPY | confirmed | | P-066 |
| R-121 | `if ((c = f()) != 0)` tests AL; `c = f(); if (c)` the variable | BUMPY | confirmed | | P-067 |
| R-122 | a local aggregate initialiser is copied from its own file's `_DATA` | BUMPY | confirmed | the copy is a struct-copy helper call (`N_SCOPY@`, size in CX) from the file's `d@` data | P-068 |
| R-123 | keeping one call out of a shared call tail needs a void ternary ending in `(void)0` | BUMPY | corrected | the call must not be the last op of its block; no ternary is needed. An expression whose value is unused still leaves an op in the block when it is a constant or a variable (codegen/cgexpr.c:413-415 passes `(void)` through; cgoper.c:117-119 makes the constant op), and the op emits no code. Cross-jumping compares blocks from the last op back and stops at the first difference (crossjmp.c:109-121 SPLIT_COMMON_TAIL), skipping only dead ops, which this one is not: so the arm ending in `(void)0` shares nothing, keeps its own `push ax; call; inc sp; inc sp` and jumps to the join. In mon_try_up (MONSTER.C, 4Ah bytes at 2ACh) and its three twins, `if`/`else` with `{ mon_set_path(3); (void)0; }`, or with `0;` in place of `(void)0` (which warns "Code has no effect"), gives the whole file's original _TEXT; without it the function is 44h bytes. The value must come after the call, and in one arm only: before the call, or in every arm, the calls merge again. See N-018 | P-200 |
| R-124 | repeated calls in an else-if chain share one call | BUMPY | confirmed | the `jne next; jmp shared` shape not probed | P-069 |
| R-125 | byte `+=` with a char right side works in memory; int right side loads | UW2 | confirmed | | P-070 |
| R-126 | `i++` on a byte local is `inc byte` | UW2 | confirmed | | P-070 |
| R-127 | `x - 1` on unsigned char `add al,0FFh`, on char `dec al` | UW2 | confirmed | | P-071 |
| R-128 | `if (--g == 0)` on a byte global | UW2 | confirmed | | P-071 |
| R-129 | `p->a[i]++` is `inc byte [bx+N]` | UW2 | confirmed | the push/pop form of `p->a[i] = p->a[i] + 1` not probed | P-072 |
| R-130 | a byte destination keeps the constant's spelling: `- 0x1F` gives `sub al,1Fh` | UW2 | corrected | expr/constfld.c:374-390 FOLD_EXPRESSION turns `x - K` into `x + (-K)` unless the expression's type is unsigned. With an unsigned char `w` (promoted to int) `w - 0x1F` is `add al,0E1h`; only an `unsigned` (int-sized) operand gives `sub al,1Fh`. The spelling is not kept; the type decides | P-072 |
| R-131 | `cbw` on an unsigned char global means a `(signed char)` cast | UW2 | confirmed | | P-073 |
| R-132 | an unsigned mask against a signed int compares unsigned | UW2 | confirmed | | P-073 |
| R-133 | `if (b < 0)` on unsigned char is still compiled | UW2 | confirmed | the `jae` over a `jmp` is the long form of the inverted branch; with a near target it is one `jb` | P-073 |
| R-134 | `x &= 0xFFDF` loads; `x &= ~0x20` is `and word [x]` | UW2 | confirmed | | P-074 |
| R-135 | `return !x` against `return x == 0` | UW2 | confirmed | | P-074 |
| R-136 | `KL - (unsigned)c`: `xor dx,dx; mov ax,K; sub; sbb dx,0` | UW2 | confirmed | the register holding K can differ (BX in P-075) | P-075 |
| R-137 | `int += (int)(long - long)` | UW2 | confirmed | | P-075 |
| R-138 | `+=` on a word global with an int right side is `add [g],ax` for int and unsigned targets | UW2 | confirmed | the bitfield part not probed | P-075 |

## Expressions, operand order and constants

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-140 | constants keep their value as written (`-1` against `0xFF`) | UW2 | confirmed | | P-080 |
| R-141 | subtracting a constant often compiles as adding its negative | UW2 | refined | always when the expression is signed, never when unsigned (R-130) | P-080, P-072 |
| R-142 | `(a & ~K) + (b & ~K)` tested for zero needs no `or`; the mask spelled out (`0xFFE0` for `~0x1F`) adds it | UW2 | confirmed | not traced | P-081 |
| R-143 | constant on the right of `\|` is an immediate; on the left `mov dx,K; or dx,ax` | UW2 | confirmed | | P-082 |
| R-144 | constants move to the end of an addition chain; `(int)(...)` keeps the order | UW2 | refined | expr/constfld.c:663 REASSOCIATE_OPERANDS regroups so constants meet. The cast stops it only if it converts: `(int)` on an int sum is dropped and the constant still moves; on an `unsigned` sum it stays (N-011) | P-083 |
| R-145 | `a + (b << n)` and `(b << n) + a` differ | UW2 | confirmed | | P-084 |
| R-146 | pointer plus index keeps the operand order | UW2 | confirmed | | P-084 |
| R-147 | multiply operand order shows (`push; mov al; cbw; pop dx; imul dx`) | UW2 | confirmed | | P-085 |
| R-148 | `x *= K` loads K first; `x = x * K` loads x first | UW2 | confirmed | | P-085 |
| R-149 | `lx *= K` and `lx = lx * K` differ | UW2 | confirmed | | P-086 |
| R-150 | long arithmetic inside an int expression: `LXMUL@` then `LDIV@`, final add in 16 bits | UW2 | confirmed | | P-086 |
| R-151 | split chained divisions keep the first quotient in SI | UW2 | confirmed | with the result a local: the split form makes it a register variable (`idiv bx; mov si,ax`); one expression keeps the first quotient on the stack (`push ax ... pop dx`). With a global result the split form stores it to memory instead | P-092 |
| R-152 | `*a = *b = K` stores `*b` first | UW2 | confirmed | | P-087 |
| R-153 | assignment evaluates the right side first (push, call again, pop, store) | UW2 | confirmed | | P-087 |
| R-154 | a doubled load comes from a redundant assignment | UW2 | confirmed | | P-088 |
| R-155 | `x = x;` survives `-O` | UW2 | confirmed | | P-088 |
| R-156 | `g = g & ~bit` uses `not`; `g \|= e` is `or [g],ax` | UW2 | confirmed | | P-089 |
| R-157 | `if ((x -= 9) > 75)` reloads x into AX; two statements compare memory | UW2 | confirmed | | P-090 |
| R-158 | an assignment inside a condition compares the register (`or ax,dx` for a far pointer) | UW2 | confirmed | | P-090 |
| R-159 | `ok = (n = f()) != K` compares AX | UW2 | confirmed | | P-090 |
| R-160 | `if ((v = f()) > p->b)` keeps AX against `mov dl; mov dh,0` | UW2 | confirmed | | P-091 |
| R-161 | `x++; if (x >= n)` compares the register; `if (++x >= n)` copies to AX | UW2 | confirmed | | P-091 |
| R-162 | `switch (a = b->m = c)` | UW2 | confirmed | | P-091 |

## Control flow, tail merging and jumps

The merging rules come from codegen/crossjmp.c:208-271 CROSS_JUMP_PASS (equal instruction
tails of blocks that continue at the same place are kept once) and codegen/jumpopt.c
OPTIMIZE_JUMPS; both run only with `-O`. See N-012 for what `-G` changes.

The odd jumps of this section have one cause: cross-jumping runs **after** jump optimisation
(codegen/cgdriver.c:33-36 OPTIMIZE_JUMPS, 52-55 CROSS_JUMP_PASS). When SPLIT_COMMON_TAIL
(crossjmp.c:99-180) matches the whole of a block, the block keeps only its jump to the
merged copy (crossjmp.c:173); a jump to that block, a jump over it, a jump to the next
instruction, or a block nothing reaches any more stay as they are, since nothing threads,
merges or removes jumps after this point. So a lone `jmp`, `jcc +2; jmp short`, `jmp short
$+2` and dead `jmp`s in a row are the marks of a merged copy: the source had the statement
twice. The listing of `-S` does not show all of these (N-015): read them from the object.

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-170 | statement order is kept | UW2 | confirmed | no pass moves code across statements; cross-jumping only splits equal tails off (crossjmp.c:99) | P-113 |
| R-171 | a `jmp short $+2` is merged identical tails | UW2 | refined | it appears whenever a block is wholly equal to the tail of the block laid out right after it: its jump to the merged copy is a jump to the next instruction. The UW2 case (the same call in an inner and an outer `else`) is one; `if (x) { b = 1; g(); } else g();` is another. Not in the `-S` listing for the UW2 case (N-015) | P-114 |
| R-172 | `if (c) f(A); else f(B);` is one call with two argument paths; the ternary is not | UW2 | confirmed | CROSS_JUMP_PASS | P-101 |
| R-173 | an else-if chain ending in the same call has one call | UW2 | confirmed | | P-101 |
| R-174 | switch cases ending in the same call share it | UW2 | confirmed | | P-102 |
| R-175 | calls merge only when what follows them matches | UW2 | confirmed | tails are compared from the end (crossjmp.c:109-151 SPLIT_COMMON_TAIL) and only between blocks that continue at the same place (crossjmp.c:219-248), so the call is reached only through an equal trailing statement | P-115 |
| R-176 | `if (c) f(A); else f(B);` against `f(c ? A : B)` | UW2 | confirmed | | P-101 |
| R-177 | identical store tails are shared | UW2 | confirmed | | P-103 |
| R-178 | a repeated store becomes a jump | UW2 | confirmed | | P-103 |
| R-179 | `jne L; mov; jmp X; L: jmp X` from the same last statement in both arms | UW2 | refined | `L: jmp X` is a block wholly merged into another copy of its code; the conditional jump to it is not threaded (see above). The same last statement in both arms is one source (`if (a) { b = 2; r = 1; } else r = 1;` without `-G`); `if (c) k();` before a `return 0` that merges with the final one is another (`jcc L; call; jmp X; L: jmp X`, P-116 t). So the shape says "a duplicated statement", not which construct | P-116 |
| R-180 | a jump into another arm's stores: the statements followed the if/else | UW2 | corrected | the bytes cannot tell: equal trailing statements written in both arms are merged into one copy, and give exactly the bytes of writing them once after the if/else (P-117 s, R-177). Either source matches | P-117 |
| R-181 | the first assignment and the loop step share a call tail | UW2 | confirmed | CROSS_JUMP_PASS: the two calls continue at the same place (the loop test) | P-118 |
| R-182 | a first assignment duplicated before a loop | UW2 | confirmed | the first copy and the loop body's copy merge (the loop is one copy); the preceding `if (c) h();` then ends as `jcc L; call; jmp X; L: jmp X` (R-179) | P-116 |
| R-183 | early return against a nested block on an unsigned long | UW2 | confirmed | `x > K; return` tests the high word `jb` then `ja`, `x <= K { }` `ja` then `jne`; the same size. The `jbe +3; jmp` of UW2 is the long form of a conditional jump whose target is out of short range (codegen/blklayot.c:394-396 WRITE_OBJECT_CODE; N-016). The long-compare lowering is not traced | P-119 |
| R-184 | `if (p == 0) return; while` is 2 bytes shorter than `if (p != 0) { while }` | UW2 | refined | the guard's `jcc` goes straight to the loop test (the loop's opening `jmp` to the test is absorbed: jumpopt.c:197-199 MERGE_JUMP_OVER_JUMP), while the block form keeps `je end; jmp test`. Sizes: equal when the guard's `return` costs its own `jmp` (a void function with code after the loop: P-124 a1, P-104); 2 bytes shorter when the block form ends in a `return` of its own (`if (p != 0) { while ...; return 1; } return 0;`, P-124 a2) | P-104, P-124 |
| R-185 | how a guard is written changes the byte test | UW2 | refined | `ptr != 0 && g` compares the byte (`cmp byte ptr [g],0`); `ptr == 0 \|\| !g` widens: `mov al,[g]; mov ah,0; or ax,ax` for an unsigned char, `cbw` for a signed one. Not traced | P-120 |
| R-186 | `&&` with the success body first shares the failure return; the De Morgan form grows | UW2 | corrected | the `\|\|` form does not grow and nothing duplicates the epilogue, which is emitted once at the end (codegen/cgdriver.c:65). `if (!A \|\| !B) return K; return v;` has the two blocks of `if (A && B) return v; return K;` in the other order at the same size, in every shape tried (P-105, P-125, P-203) and in the UW2 function the rule came from (measured, not in this repository). What grows is two separate guards, `if (!A) return K; if (!B) return K;`: 5 bytes, a second `mov ax,K; jmp`, which `-G` does not merge (N-012: both copies jump to the join). That the author compared with that form is a guess | P-105, P-125, P-203 |
| R-187 | a shared `return 0` needs a reachable final `return 0;` | UW2 | confirmed | with it, each early `return 0` (`mov al,0; jmp`) is wholly merged into the final one and becomes `jcc +2; jmp short` to it; with a final `return 1` each keeps `mov al,0; jmp` | P-121 |
| R-188 | `return 0` against `break` in a switch case | UW2 | confirmed | `case 1: k(); return 0;` is merged into the tail `k(); return 0;`, leaving the case a lone `jmp` (the dispatch's `je` to it is not threaded); with `break` the function is 3 bytes longer | P-122 |
| R-189 | a trampoline to a shared return | UW2 | confirmed | `if (a \|\| b) return 0;`: the body is merged away, so the first term's `jne` lands on a lone `jmp`; `goto` to a label before the final `return 0` gives no `jmp` at all | P-123 |
| R-190 | `jcc +2; jmp short` to a shared `return 0` | UW2 | confirmed | an early-return statement whose whole body was merged into the final `return 0` (see R-187); the `jcc` over the `jmp` is not merged into one inverted jump because jump optimisation has already run | P-121 |
| R-191 | a dead jump before an `else` | UW2 | refined | the lone `jmp` is the then-block's own `return x;`, reached by the test before it, so it is not dead: it needs an `if (..) return ..;` just before that `return x;`, and a function that also ends in `return x;`. The block of the inner `return x;` holds only the load of `x`, all of it merges into the final `return x;` and its jump is left; cross-jumping runs after OPTIMIZE_JUMPS (codegen/cgdriver.c:35, 53), so the `jcc` to it is not threaded. Both conditions are needed: with another value returned at the end the block keeps its load (P-202 C), and with a call before the `return` it is not emptied (P-131). Without the inner `return x;` the `jcc` goes straight to the final one, 2 bytes less (P-202 B) | P-131, P-202 |
| R-192 | two `jmp`s in a row | UW2 | refined | dead `jmp`s in a row are blocks wholly merged into another copy and left unreachable (P-115: three `jmp`s in a row from `if (c) f(2); else f(3); r = 1;` against `f(4); r = 1;`, with no `return` in the source). A `return` before `else if` is one way to get them, not the only one | P-115 |
| R-193 | unreachable code is dropped, with a warning | UW2 | confirmed | | P-106 |
| R-194 | a test both arms jump to sat after the else | UW2 | confirmed | a block that ends in a conditional jump is never a cross-jumping candidate (crossjmp.c:224-229 takes only blocks that fall through or jump unconditionally), so a test written in both arms stays twice (P-117 t: 7 bytes longer, only the call merges). See N-017 | P-117 |
| R-195 | an empty `if` keeps its compare | UW2 | confirmed | | P-107 |
| R-196 | an empty-bodied `if` keeps its test with no jump | UW2 | confirmed | | P-107 |
| R-197 | `if ((x = f()) == 0) ;` keeps `or al,al` | UW2 | confirmed | | P-107 |
| R-198 | `x ? f() : (void)0` leaves a jump to the next instruction | UW2 | confirmed | the constant's op keeps the second arm's block from being empty (codegen/jumpopt.c:371-386 IS_BLOCK_EMPTY: not dead, and the block is a jump target), so the jump over it stays though it emits nothing; the same leftover op as R-123 (N-018) | P-108, P-200 |
| R-199 | a one-case `switch` is `cmp ax,K; je; jmp short` | UW2 | confirmed | the reload at the case label not probed | P-109 |
| R-200 | a grouped `switch` against an `\|\|` chain | UW2 | confirmed | the switch loads the field once into AX and compares twice; the `\|\|` chain loads and masks it again for the second compare (BX kept) | P-126 |
| R-201 | switch fallthrough for a shared tail | UW2 | confirmed | | P-102 |
| R-202 | switch jump tables can follow the last function | UW2 | confirmed | the table is emitted right after its function's code (`jmp word ptr cs:@1@C...[bx]`) | P-110, P-006 |
| R-203 | a `goto` | UW2 | refined | a `goto` is a jump block like the jumps of `if` and loops (jumpopt.c:310-359 RESOLVE_JUMP_TARGETS treats them alike), so a forward `goto` gives the same bytes as the nesting that expresses the same jump (P-127). Try `goto` only where no nesting gives the jump; the reloads at its label are N-010's jump target | P-127 |
| R-204 | the for-increment's comma order is kept | UW2 | confirmed | | P-111 |
| R-205 | `for` with the same init and step (`p->n++` twice) jumps straight to the step | UW2 | confirmed | | P-111 |
| R-206 | `while (A && B)` against `if (!B) break;` | UW2 | confirmed | | P-111 |
| R-207 | `while (f()) if (a <= b) break;` | UW2 | confirmed | with `-G` the loop test is laid out after the body, so the compare comes first and the call's `jne` jumps back to it | P-128 |
| R-208 | a far pointer tested in a loop condition, comma form | UW2 | confirmed | `q = f(), q` stores DX:AX, reloads and `or ax,[bp-2]`; `(q = f()) != 0` tests `or ax,dx` | P-128 |

## Bitfields

Layout: parser/cdecl.c:946-990 (struct members). Without `-a` the bit count is kept within
the byte holding the next free bit: after each field whole bytes are moved into the offset
(984-989), a field that would pass 16 bits from there starts at the next byte (959-962), and
a non-field member after fields starts at the next byte (973-976). Any type up to `unsigned
int` is accepted, chars included (963-966); a width of 16 is stored as 0 (953-954). Code:
codegen/bitfield.c. A field is reached through its unit (the byte offset the layout gave it)
as a char when shift + width <= 8, else as an int (bitfield.c:56-62, 93-104); unsigned fields
are read `shr` then `and`, signed ones `shl` then `sar` (64-77).

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-210 | `(w >> 6) & 7` in a condition is `test ax,7`; `and ax,7; or ax,ax` is a bitfield read | UW2 | confirmed | bitfield.c:71-77: the read is a shift and an AND op, which the test then compares | P-140 |
| R-211 | a bitfield reads shift-then-mask, or as a byte with no `mov ah,0` at bit 0; mask-then-shift is a macro | UW2 | refined | the byte load is used whenever the field fits in the low byte of its unit (shift + width <= 8), not only at bit 0: a field at bits 2-5 is `mov al,[bx]; shr ax,2; and ax,15` (P-141 e). Signed (`int`) fields read `shl` then `sar` (`int u:5` at bit 3: `shl ax,8; sar ax,11`). The `shr ax,0` of a macro not probed | P-141 |
| R-212 | a field in the top bits of a word is read with a byte load | UW2 | confirmed | the layout gives a 4-bit field after 12 bits the unit at byte 1, shift 4; 4 + 4 <= 8, so a char access | P-141 |
| R-213 | bitfields straddle bytes; clearing a field with 0xFF in one byte of its mask is a byte `and` | UW2 | confirmed | cdecl.c:959-962, 984-989 (the window); the byte `and` is bitfield.c:93-99: shift + width <= 8 within the unit, which is the same condition | P-142 |
| R-214 | `unsigned b:1` followed by a char array puts the array at +1 | UW2 | confirmed | cdecl.c:973-976 | P-142 |
| R-215 | setting a 1-bit field is a byte `and`/`or`; a field spanning two bytes a word `and`/`or` | UW2 | refined | a 1-bit field set from a constant is one `or` (1) or one `and` (0) (bitfield.c:105-116); any other store clears with `and` and ors the value in (117-143). Byte or word follows shift + width <= 8 in the unit, whatever the width: `p->a = 5` on a 6-bit field at bit 0 is `and byte [bx],0C0h; or byte [bx],5` | P-142 |
| R-216 | `x > 0` on an unsigned bitfield gives `or ax,ax; jbe` | UW2 | confirmed | an unsigned compare; `!= 0` gives `je` | P-143 |
| R-217 | `unsigned char` bitfields make the element one byte; a zero test is `and ax,1; or al,al`, an `unsigned` field `or ax,ax` | UW2 | confirmed | cdecl.c:963 accepts chars; the read's `and` is a word op either way (bitfield.c:75-76), the test follows the field's type | P-143 |
| R-218 | copying into a bitfield masks: `and ax,0Fh` with no `mov ah,0` from a char; twice between two bitfields | UW2 | confirmed | bitfield.c:118-121: a non-constant value is always ANDed with the field mask before the shift, after the read's own mask | P-144 |
| R-219 | a doubled mask survives only with a cast between | UW2 | confirmed | constant folding merges `(x & 7) & 7`; the `(unsigned)` cast stops it (as N-011). Not traced | P-144 |
| R-220 | `x = p->bitfield--` writes through DI and leaves an unbalanced `push bx` | UW2 | refined | reproduced: `push bx` with no `pop` (P-145 a, write through DI); through a far pointer it is `push bx; push es`, both unpopped. The code reads the unit's address three times (bitfield.c:170, 180, 182); where the push comes from in register allocation is not traced. Without `leave` or `mov sp,bp` the function would return to a wrong address, so in a working program it appears only where the epilogue restores SP | P-145 |
| R-221 | a mask macro with a ternary argument gives `mov al,1 / mov al,0; and al,1; shl al,N; pop dx; or dl,al` | UW2 | refined | the `mov al,1 / mov al,0; and al,1; shl al,N` and the real bitfield store (`and byte [..],mask; shl ax,N; or [..],al`) reproduced (P-146, N = 5); in P-146 the unit is loaded into DL after the value, with no `push`/`pop dx`, and a bare int `cond` gives `mov dl,[cond]; and dl,1`, not `mov ax,1 / xor ax,ax`. Those parts need the original operands | P-146 |
| R-222 | two bitfield-macro stores in an if/else share one store tail | UW2 | confirmed | cross-jumping (R-177): each arm keeps its own mask, one `shl ax,7` and store | P-147 |
| R-223 | a stray `xor ax,ax` before a bitfield store comes from a chained assignment | UW2 | refined | it comes when the outer target of the chain is a bitfield: the inner assignment is not a literal constant to the outer store (bitfield.c:105, 118, 125), so its 0 is put in a register and ORed in: `xor ax,ax ... or byte [s],al` for 1-bit fields (P-148 b); a 9-bit outer field gets `or word [bx],0` instead. The same chain with a plain int as its outer target has no `xor` | P-148 |
| R-224 | a three-deep chained bitfield assignment stores an uninitialised DX into the middle field | UW2 | confirmed | `shl dx,1; or byte [s],dl` with DX never loaded; two deep does not. Where the middle value's load is lost is not traced (bitfield.c:117-143 with a source that is itself a bitfield store) | P-148 |

## Pointers, memory model and far data

All with `-mm -1 -G -O` (UW2's switches). The instruction selection for these forms is in
codegen/ (not traced rule by rule); the probes settle the bytes. `MK_FP`, `FP_SEG` and
`FP_OFF` are those of Turbo C++ 1.01's own DOS.H (`INCLUDE/DOS.H:255-257`).

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-230 | medium model: globals near, no `ss:` on stack arrays; `les bx` means an explicit far pointer | UW2 | confirmed | | P-160 |
| R-231 | a literal as `char far *` is `push ds; push offset`; a local array `push ss; lea ax; push ax` | UW2 | confirmed | | P-160 |
| R-232 | `0L` as a far pointer argument is two `6A 00` | UW2 | confirmed | | P-160 |
| R-233 | a far function address argument is two pushes with segment and offset fixups | UW2 | confirmed | under `-Y` (`push seg _f; push offset _f`, same file or extern); without `-Y` a same-file function is `push cs` (R-004) | P-161, P-002 |
| R-234 | far pointers compare by offset for `<`/`>=`; `== 0` tests both halves | UW2 | confirmed | | P-162 |
| R-235 | far pointer subtraction is a long division by the element size (`F_LDIV@`); `(int)(...) >> N` for a plain `sar` | UW2 | confirmed | | P-162 |
| R-236 | `(p + i * n)[j + K]` is `les bx; add bx,...; es:[bx+K]`; `p[i * n + j + K]` adds in AX and loads ES apart | UW2 | confirmed | | P-163 |
| R-237 | `p[i - 1]`: an int index `mov bx; mov es,[seg]; add bx,[off]`, an unsigned one `les bx; add bx` | UW2 | confirmed | with an int index the `- 1` goes into the displacement (`es:[bx-1]`), with an unsigned one it is computed (`dec ax`) | P-163 |
| R-238 | `p += n` on a far pointer is `add [bp+N],ax`; `p = p + n` reloads and stores both halves | UW2 | confirmed | | P-164 |
| R-239 | `p = p + 1` loads, `inc ax; inc ax`, stores; `p++` adds in place | UW2 | confirmed | in a register variable: `mov ax,si; inc ax; inc ax; mov si,ax` against `inc si; inc si` | P-164 |
| R-240 | `tmp = *p++` on a far pointer in a used expression increments before the load; `(tmp = *p, p++, tmp)` loads first | UW2 | refined | true everywhere but in an expression statement. `*p++` copies the pointer, increments it in memory, then loads through the copy (codegen/cgexpr.c:977-1002 generate_post_inc_dec). In an expression statement (and `for`'s first expression) `p++` on a simple variable is first moved to after the whole statement (expr/constfld.c:91-132 HOIST_SIDE_EFFECTS, called through FOLD_STATEMENT_EXPR from parser/stmtc.c:507, 871), so `r = (tmp = *p++) + 1;` loads first (P-165). It is not moved out of `?:`, `&&`, `\|\|` and call arguments (constfld.c:124-126), and conditions and returned values do not pass there. The comma form always loads first. P-205 has a condition, a returned value, an argument and a `?:` arm. See N-019 | P-165, P-205 |
| R-241 | `a = b = expr` with far pointers stores both from DX:AX; `a = expr; b = a;` reloads | UW2 | confirmed | | P-164 |
| R-242 | `MK_FP` evaluates the offset before the segment; no hand-written shift-and-or form does that | UW2 | corrected | DOS.H's `MK_FP(fs(), fo())` calls `fs()` (the segment) **first**, pushes it, calls `fo()`, stores the offset from AX, then `pop ax` and stores the segment. `((unsigned long)fs() << 16) \| fo()` evaluates in the same order but ends `pop dx` and stores differently; the other operand order calls `fo()` first. So the macro's shape (store offset, `pop ax`, store segment) is still unique, but not its order | P-166 |
| R-243 | `buf = MK_FP(ws = f(), 0)` stores the segment from AX; two statements from the register variable | UW2 | confirmed | | P-166 |
| R-244 | `FP_OFF(MK_FP(seg, off))` evaluates the segment and throws it away, a redundant load | UW2 | corrected | a segment without side effects is not loaded at all (`FP_OFF(MK_FP(sg, of))` is `mov ax,[of]` alone); only a segment with side effects is evaluated (a call is kept). A redundant load in the original means something else | P-166 |
| R-245 | `FP_SEG` of a computed near pointer re-evaluates it: `strlen` twice, then `push ds`; a stack array `push ss` | UW2 | refined | DOS.H's `FP_SEG` casts the near pointer through `_seg`: the expression is evaluated for its effects and DS pushed. So `FP_SEG(s + strlen(s))` calls `strlen` again; `FP_SEG(d)` of a near variable is `push ds` with no load. The double `strlen` means the expression was written in the call, not kept in a variable | P-166 |
| R-246 | `((signed char near *)N)[c]` and `(tbl + 1)[c]` give the same bytes, the second with a fixup | UW2 | confirmed | | P-167 |
| R-247 | `if (tab[i]) tab[i]();` computes the index for the test and again for the call | UW2 | confirmed | | P-167 |

## Readability changes and porting

compiler.md's "Readability changes" (R-250 to R-269) and "Porting" (R-280 to R-288)
sections; the calls section of compiler.md comes after this one here.

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-250 | an unused `extern` or prototype leaves no EXTDEF | UW2 | confirmed | the include-file comment records are not probed | P-190 |
| R-251 | adding an `#include` changes nothing but comment records | UW2 | confirmed | | P-190 |
| R-252 | a header is the first sight; a `#define` of the name is a sighting, its body is not | UW2 | confirmed | R-042's mechanism; `#define af af` before the definitions reorders a tie (P-191). That a macro name enters the identifier pool when defined is not traced; the "body is not" part not probed | P-191, P-031 |
| R-253 | a shared prototype can change a caller | UW2 | confirmed | as R-083 | P-041 |
| R-254 | an uninitialised `far` definition after an `extern` of it is near data | UW2 | confirmed | as R-066 | P-036 |
| R-255 | `struct X;` works; an undefined tag draws "Undefined structure", a warning | UW2 | confirmed | | P-192 |
| R-256 | a tag first named in a prototype's parameters has prototype scope: "Type mismatch in redeclaration" | UW2 | confirmed | | P-192 |
| R-257 | struct sizes are evidence | UW2 | out of scope | method (the layout itself is R-281) | |
| R-258 | `p->f \|= x` is `or [bx+N],ax` on an `unsigned` field, load/`or`/store on an `int` one | UW2 | refined | the right side decides, not the field alone: `p->i \|= y` on an `int` field is load/`or`/store when `y` is **unsigned**, and `or [bx+N],ax` when it is int. A compound assignment whose right operand's type ranks above the left's (char < unsigned char < int < unsigned < long) is rewritten as `x = x op y` (expr/exprpars.c:1356-1368 TYPECHECK_OPERATOR, EXPAND_COMPOUND_ASSIGN). An `unsigned` field ranks above int, so it is written in memory with either. A constant from 8000h up is unsigned: `p->i \|= 0x8000` loads, `\|= 0x4000` does not. `(int)y` brings the memory form back; `+=` does the same. That the UW2 case had an unsigned right side is inferred (its original lines no longer show it) | P-193, P-206 |
| R-259 | `(unsigned char)s[i].value` compiles like an `unsigned char` field at that offset | UW2 | confirmed | | P-193 |
| R-260 | fields at the same offset compile alike whatever their names | UW2 | confirmed | `p->b` and `p->arr[4]` at the same offset give the same bytes | P-194 |
| R-261 | no anonymous unions in C | UW2 | confirmed | a compile error | P-195 |
| R-262 | a field compiles like the cast it replaces at the same address and scaling, not when the scaling differs | UW2 | confirmed | | P-194 |
| R-263 | pointer types of the same address are free | UW2 | out of scope | a reading of UW2's types and warnings; the code side is R-260 and R-262 | |
| R-264 | a `#define` of a literal compiles as the literal; `0x8000` is `unsigned`, `32768` `long` | UW2 | confirmed | `i < 0x8000` is an unsigned compare, `i < 32768` a long one; `sizeof` 2 and 4 | P-196 |
| R-265 | enum constants compile like the `int` literal | UW2 | confirmed | as an argument; the other places not probed | P-196 |
| R-266 | constant expressions fold before code generation | UW2 | confirmed | `FLAG \| 2` with `FLAG` 50h pushes 82 | P-196 |
| R-267 | setter macros fold constants: `x = x & 0xF00F \| ((0) & 0xFF) << 4` compiles like `x &= 0xF00F`; a shift by 0 costs `shr ax,0` | UW2 | corrected | it compiles like `x = x & 0xF00F` (load, `and`, store), **not** like `x &= 0xF00F` (`and word [x]`). The `shr ax,0` is confirmed; the masked-argument part is R-219 | P-197, P-144 |
| R-268 | under `-d` a `#define` of a literal changes nothing; a named char array is data in definition order | UW2 | confirmed | as R-001 and R-050 | P-001, P-032 |
| R-269 | a file's code segment is `FILE_TEXT` | UW2 | confirmed | the far segments are R-066 | P-198 |
| R-280 | `int` is 16 bits; literal types; an unsigned bitfield stays unsigned in a comparison | UW2 | confirmed | | P-196, P-143 |
| R-281 | structs are byte-aligned without `-a`; bitfields in the window at the next free bit | UW2 | confirmed | `struct { char c; int i; }` is 3 bytes, 4 with `-a`; the window is R-213 | P-199, P-142 |
| R-282 | a function with no return statement leaves AX as its last call left it | UW2 | confirmed | nothing is loaded after the call | P-199 |
| R-283 | a local read before it is set holds stack junk | UW2 | out of scope | runtime | |
| R-284 | overruns write into the slots laid out after an array | UW2 | out of scope | runtime; the frame layout is R-020 | |
| R-285 | names keep 32 characters | UW2 | confirmed | as R-040 | P-030 |
| R-286 | `char` is signed | UW2 | confirmed | `cbw` | P-199 |
| R-287 | the C library's behaviour | UW2 | out of scope | runtime | |
| R-288 | C0's null pointer check | UW2 | out of scope | runtime | |

## Calls, prototypes and the library

| Id | Rule | Origin | Status | Source | Probe |
|---|---|---|---|---|---|
| R-080 | a call to a function defined earlier in the file is `push cs; call near`, to a later one a far call | UW2 | confirmed | inlasm/asmcode.c:733-747 (the instruction encoder; the listing's form is output/asmtext.c:428-441): a far call becomes `0E E8` when its symbol is not of class extern and lies in the function's own code segment, otherwise `9A` with a far fixup. A function only declared so far is still extern at the call, hence "earlier". In the tiny model every far call is `push cs; call near` | P-040 |
| R-081 | calls to other files are far calls | UW2 | confirmed | | P-040 |
| R-082 | prototypes were not shared everywhere | UW2 | out of scope | reading of the game; the compiler side is R-083 | |
| R-083 | an old-style declaration pushes an int as it is; a char prototype converts | UW2 | confirmed | | P-041 |
| R-084 | `f(sizeof(struct S))` with an `unsigned long` parameter pushes `0, size` | UW2 | confirmed | | P-042 |
| R-085 | struct assignment calls `F_SCOPY@` with the size in CX | UW2 | refined | the prefix follows the model: `F_SCOPY@` (far call) in medium, `N_SCOPY@` (near call) in compact | P-043 |
| R-086 | long helpers `N_LXMUL@`, `H_LDIV@` and so on, called as far calls | UW2 | corrected | `N_` helpers are near calls (small and compact: near code), `F_` helpers far calls (medium); the names come from a table (codegen/emithelp.c:27-37). `H_` not probed | P-043, P-008 |
| R-087 | `abs()` inline `cwd; xor ax,dx; sub ax,dx`; `isdigit()` tests `_ctype` | UW2 | confirmed | | P-044 |
| R-088 | `outportb()` is inline | UW2 | confirmed | | P-044 |
| R-089 | `atoi` links as `_atol` | UW2 | confirmed | | P-044 |
| R-090 | recognise library code | UW2 | out of scope | method | |
| R-091 | unreferenced helpers sit in a neighbour's range | UW2 | out of scope | method | |

## New rules from the source

| Id | Rule | Source | Probe |
|---|---|---|---|
| N-001 | Register variables: equal scores go to the **later** variable-table entry. Entries are made at declaration: parameters in order, then locals in declaration order (parser/cdecl.c:386-391, 1569-1572); the scope tree is searched parent first, so an equal candidate of an inner block beats an outer one. (2.0 is the opposite: `<`) | codegen/regvars.c:169 FIND_BEST_REGISTER_VARIABLE (`<=`) | P-015, P-017 |
| N-002 | The score of a candidate: its weighted uses (an assignment counts as a use), plus its address uses when the register is BX, SI or DI (always so for SI/DI), plus 8000h if declared `register`, plus 2 if its preferred register is free; minus 1 for an auto, minus 2 for a parameter. Only int-sized types, near and `_seg` pointers, enums and (second round) chars qualify; it needs a score of at least 1 (ASSIGN_REGISTER_VARIABLES starts the best at 1). So a parameter needs three uses, an auto two | codegen/regvars.c:192-247, 65-97 | P-016 |
| N-003 | `-G` multiplies the weight of every use inside a loop body by 3 per nesting level (up to 8191); without `-G` all uses weigh 1. So `-G` alone can change which variables get SI and DI | parser/stmtc.c:64-75 ENTER_LOOP_WEIGHT, codegen/varuses.c:27-71 | P-018 |
| N-004 | Under `-d`, `""` is the first NUL already in the literal pool, so it points into the terminator of the first earlier literal | codegen/bytepool.c:40-62 | P-038 |
| N-005 | Floating constants in the pool are merged with an identical earlier copy even without `-d` | codegen/saveregs.c:315 EMIT_FLOAT_CONSTANT | P-039 |
| N-006 | Register variables are chosen in two rounds: before allocation only SI and DI (SI to the best, DI to the next); after allocation, the remaining candidates get the registers still free in their own scope, lowest first (DX, BX, CX; DL, BL, CL for chars). A scope whose code makes no call leaves those free | codegen/cgdriver.c:42-50, codegen/codepass.c:132-137, regvars.c:157 | P-019, P-020, P-021 |
| N-007 | Locals over 10 bytes go below all smaller locals, nested blocks' included; unused locals get no slot | codegen/frame.c:68-103 | P-014 |
| N-008 | `enter` appears only with `-1`, without `-G` and `-Y`, in a function with locals; `leave` whenever `-1` and locals. Without `-G` the stack is restored after a call by `pop cx` (2 bytes) or two (4 bytes) | codegen/frame.c:183, 240-242; codegen/emitblk.c:171-183 | P-012 |
| N-009 | `-a` aligns to the offset within the file's own segment: a jump or value table, a data object over one byte, a struct member, a floating constant. Code alignment is a 0 byte | output/objsegs.c:150-164 | P-006 |
| N-010 | Reload rule: with `-O`, a register keeps a loaded value until (a) a block that was the target of any jump in the code as first laid out (before jump optimisation: FIND_REAL_TARGET marks it), or (b) without `-Z`, a store through any pointer, which forgets values of variables that live in memory (globals, address-taken, `-r-`) but not autos or parameters in the frame, or (c) a store to that variable. Code reached only by falling through keeps registers. `-O-` turns this pass off entirely (every value is loaded where used; not probed) | codegen/jumpopt.c:261-275, codegen/peephole.c:57-84, 135-230 | P-050 to P-055 |
| N-011 | A cast that converts (unsigned to int) stops constant reassociation; one that does not is dropped | expr/constfld.c:663 | P-083 |
| N-012 | With `-G`, cross-jumping merges equal tails only into the block that falls through to the join point; when every block reaching the join jumps there, nothing is merged. Without `-G`, every pair of blocks reaching the same place is compared. So `-G` and no `-G` merge call tails differently | codegen/crossjmp.c:255 | P-100 |
| N-013 | A jump table is `cmp bx,max; ja default; shl bx,1; jmp word ptr cs:table[bx]`, the table right after the function's code | codegen/switch.c:358-376 | P-110 |
| N-014 | A switch whose case values span more than 3 times their count, with 4 or more cases, is a value-table scan without `-G`; with `-G` it is compares. A `long` switch always scans | codegen/switch.c:71-87 LOWER_SWITCH | P-112 |
| N-015 | Line marks change the code. With `-y`, `-v` or `-S` every statement's block starts with dead line-mark ops; the cross-jump pass and jump optimisation look at a block's op count, not at whether its ops are dead (crossjmp.c:192, 220; jumpopt.c:165, 169), so blocks holding only marks are neither skipped nor taken over, and fewer tails merge. The object of `-c -y` or `-c -v`, and the listing of `-S`, can differ from the plain `-c` object (P-129: 6 bytes in a 41-byte function; P-114's listing lacks the `jmp short $+2` the object has). So a target built with `-v` or `-y` must be matched with it, and a `-S` listing is not evidence for merged tails. Of part 1's probes only P-013's listing differs from its object | codegen/flowblk.c:391-401 line_marks, 467-477 NEW_JUMP_BLOCK | P-129, P-114 |
| N-016 | A forward jump is shortened only when its short displacement is below 127: one of exactly +127 stays long (`jne +3; jmp near 007Fh` for a conditional jump), though a short jump could reach it. Backward, -128 is shortened. A long conditional jump is always the inverted short jump over 3 bytes and `jmp near` (UW2's `jbe +3; jmp`, R-183) | codegen/blklayot.c:439 SHRINK_JUMPS_AND_EMIT (`displacement >= 127`), 394-396 WRITE_OBJECT_CODE | P-130 |
| N-017 | Only blocks that fall through or end in an unconditional jump are cross-jumped; a block ending in a conditional jump never is. So a compare and its `jcc` are never shared: a test seen once after an if/else was written once, and a test written in each arm stays twice (stores and calls before it may merge) | codegen/crossjmp.c:219-234 | P-117 |
| N-018 | A value nobody uses still leaves an op in its block when it is a constant or a variable: `0;`, `x;`, `(void)0;`, `f(), 0`. It emits no code and is not marked dead, so (a) a tail before it is not cross-jumped with a tail without it, and (b) a block holding only it is not empty, and a jump over it stays. Only the statement's last value matters, and `(void)0` alone gives no warning. So one unmerged copy of a call among merged ones may mean such a leftover (a macro that expands to `(void)0` or `0`) | codegen/cgoper.c:117-119, codegen/crossjmp.c:109-121, codegen/jumpopt.c:371-386 | P-200, P-108 |
| N-019 | In an expression statement, `x++` and `x--` on a simple variable inside a larger expression are done after the whole statement, and `x += c` and `x -= c` before it; not inside `?:`, `&&`, `\|\|` or a call's arguments. In a condition or a returned value `x++` is done in place, right after the old value is copied. The place of the increment so tells a statement from a condition. (`x += c` moved before is read in the source, not probed) | expr/constfld.c:91-132 HOIST_SIDE_EFFECTS; parser/stmtc.c:507, 871 | P-205, P-165 |
