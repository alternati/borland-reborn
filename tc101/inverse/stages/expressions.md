# From the bytes to a C with the same bytes

`undo.py` ends at a state A: ops, blocks and variables, and beside it the sizes of the arrays in the frame, the
prototypes that say `char` and the type of the function. `decomp.py` goes on to a C file, and gives it only after TCC
has compiled it into the same bytes and the same fixups. It is a trial of the way, with `-ms`, `-mm`, `-mc` and `-ml`, each with or without `-O` and `-N`.
The C is ugly: every pointer is an `int`, memory is `*(int *)(x + 4)`, an array in the frame is `char m8[8]`, and
there are `goto`s.

```sh
python3 stages/fromcode.py of T.OBJ > code.txt
python3 stages/decomp.py -ms [-O] [-N] < code.txt    # the C, or a reason and exit code 1; "compilations N" on stderr
python3 stages/decomp.py -ml < code.txt              # or -mm, or -mc
```

## How

TCC turns a tree into ops in one fixed order, so one walk over the ops gives the trees back, with a stack of the values
that nobody has used yet. The jumps become `if`, `do` and `goto`. What makes it work is to know what TCC does to a
tree *before* it makes the ops, and to write the tree that ends as the one in the state:

- **The order of the operands is information.** The operand that needs more registers is made first
  (`LABEL_REGISTER_NEED`, flowblk.c:537). `decomp.py` does the same sum. When the ops are in another order the C had
  something that the ops do not show: the left side of a comma, a conversion, or a `x << 0` that is counted and then
  dropped. It writes the one that makes the sum right.
- **Constants say where a conversion was.** `x - 7` of `int`s is made `x + -7` (simplify.c:512), and constants of one type
  are gathered (`REASSOCIATE_OPERANDS`, constfld.c:663). One that was not is of another type.
- **`x++` has two forms.** In a statement it goes after it, and `++x` and `x += y` before it (`HOIST_SIDE_EFFECTS`,
  constfld.c:91). In a `return`, a condition or the value of a declaration they stay where they are, and so they do
  inside a `?:`. That is looked at before the `?:` is folded (constfld.c:43), so `1 ? (void)(x = y++) : (void)0;` is a
  statement that keeps its `y++`.
- **`!c` of a char is not `c == 0`.** `!` makes an `int` of its operand first (exprpars.c:1204), and that is compared as a word,
  `or ax,ax`; `c == 0` compares the byte.
- **A value that nobody reads** was a statement, `x + 1;`: TCC works it out and leaves it.
- **A char goes down** into the tree that makes it (`RETYPE_EXPR_TREE`, exprmake.c:268).

This is worked out, not tried. There are several texts to choose from only when two jumps cross: then one of them is an
`if (x) goto y`, the inner one first, as a `break` would be.

## How far it goes

Without `-O`. 1600 functions made at random, not seen before and counted once, when the programs were done. The first 1000 are of
the thirteen kinds that `undo.py` was made with. The other 600 have commas, conversions, nested `?:`, `break`, fields,
calls through pointers, the address of locals and arrays in the frame. All compilations count, those of `undo.py` too,
12 at most.

| | 1000 | 600 |
|---|---|---|
| comes out | 988 | 584 |
| at the first C (2 compilations: one for the state, one for the C) | 982 | 582 |
| after choosing | 6 (4, 6 and 10 compilations, two of each) | 2 (6 and 8) |
| does not come out | 12 | 16 |
| the same before local addresses, arrays and pointers to functions, on others | 983 | 311 |

| of the 1000 | | | | of the 600 | |
|---|---|---|---|---|---|
| blocks | 76 of 77 | many variables | 77 of 77 | control | 89 of 93 |
| loops | 76 of 77 | few variables | 77 of 77 | fields | 103 of 104 |
| chars | 77 of 77 | pointers | 77 of 77 | expressions | 103 of 104 |
| ties | 76 of 77 | `register` | 74 of 77 | calls through pointers | 103 of 104 |
| ints | 77 of 77 | all of it | 75 of 76 | the frame | 103 of 104 |
| blocks side by side | 73 of 77 | variables alive at once | 76 of 77 | a mixture | 83 of 91 |
| calls | 77 of 77 |  |  |  |  |

The longest took 18.6 s.

Why the rest do not:

| | 1000 | 600 |
|---|---|---|
| no state: `undo.py` cannot read it | 1 | 2 |
| a state that gives other bytes, or no choice of variables | 9 | 8 |
| the state gives the bytes, the C does not | 2 | 6 |

**The C.** In 5 of the 8 `x = y++`, or a `+ 0` in a `char`, stood in the declaration of a variable of an inner block,
where TCC does not take the `++` out nor drop the 0; `undo.py` had put the variable in the block around it, and there
it cannot be written as a declaration. The others are one each: a `%=` of a `char` made in a word, a copy of a
variable through AX, and a jump that left code out. The 5 are written with a `?:` now. The same 1600 again, after the
work on `-O` and so no longer new: 992 and 590.

**The state.** In 15 of the 20 TCC refused every answer, 12 or fewer. One has no choice of variables, one ran out of
the pieces that may be placed, and three were not read: two load a parameter where no variable is, and one seems to
call into a variable. Of all 28, 26 come out from TCC's own state.

**Types are chosen for each expression**, not for the whole function. A variable that no op shows as unsigned can be
so, and only the order of the operands of a sum says it; `~(x - 7)` in a `char` is another. To do it for all the
function at once every expression would have to say which types it allows, and today it gives one text. It is not
done.

## With `-O`

State O, the one before the jumps are changed (`jumps.md`), has the ops and the blocks of A, and `decomp.py` writes its C
with the same code; only the jumps that cross asked for more, as told below. What `undo.py` puts there for the passes, `if (c) goto L;`, `5;` and
dead `goto`s, is C already. Three sets of functions, not seen before and counted once, 12 compilations at most:

| | 1000 of the thirteen kinds | 600 of the six | 400 of four made for `-O` |
|---|---|---|---|
| comes out | 970 | 579 | 387 |
| at the first C | 959 | 560 | 371 |
| after choosing | 11 | 19 | 16 |
| does not come out | 30 | 21 | 13 |
| of these, the state found gives other bytes, or none was found | 26 | 16 | 11 |
| the state gives the bytes, the C does not | 4 | 5 | 2 |
| from TCC's own state O, of all | 999 | 598 | 400 |

The four kinds are for loads, joined tails, functions that call themselves and all of it. The longest took 57.6 s. Of the 53
without a good state, 31 ended at the 12 compilations, 9 ran out of the pieces that may be placed, in 7 TCC refused every
answer there was, and 6 were not read: `undo.py` has two passes more to go back over. In the 11 others nothing shows that the
state has no C. Two have in a `?:` what is not written yet; in the rest the C makes an expression in other registers or in
another width, keeps another variable in a register, leaves out a `+ 0`, or is refused by TCC (one).

**Has every O a C?** Not every one that can be written down. The jumps of true states O were changed at random, up to 13
in one, and TCC was started from them. Two kinds have no C, and `possible.py` refuses them now:

| No C leaves | Why | Seen with |
|---|---|---|
| a jump from outside into the middle of an expression, an arm of `?:` or the end of `&&` and `\|\|` | the labels there are made by the expression (`NEW_LABEL`, cgexpr.c:312, flowblk.c:221) and only its condition gets them. A `goto` gets the label of a statement (stmtc.c:848) | `if (x) g = 1; return x > 3 ? h : 5;` with the jump of the `if` sent to the 5 |
| a conditional jump that goes out of a block, or into one, other than from the test of an `if` or a loop | a condition only jumps to the ends of its own `if` or loop (stmtc.c:448). `if (c) goto L;`, `break` and `continue` are a jump over a `jmp` (`EMIT_JUMP`, stmtc.c:769, 783 and 835) | `while (x) { if (g) break; x--; }`: two jumps, never one |

The second kind has a C with the same bytes all the same: `OPTIMIZE_JUMPS` makes one jump of the two (jumpopt.c:197). In
two places it does not, and there the C is another. Before a `goto Y;` it is `if (!c) goto Y; goto X;`, since the jump over
the `jmp` would go on to `Y` first (`:148`). Where nobody comes it is `5; goto X;`: the jump goes out and only its
reference on `X` stays (`:128`).

Of the states that `possible.py` accepts and that give other code than before the change, 5051 of 5055 have a C with
that same code. The other 4 are two functions with an expression that does not come out with their own jumps either.
`crossjmp.c` comes after B, so it has no part in this.

## `long`, and the large model

On functions made at random by a generator and not seen before, with no `-O`; the last column starts from the true state and not from the bytes:

| Functions | options | the same bytes from the bytes | from the true state |
|---|---|---|---|
| 300 with `long` | `-ms` | 293 | 297 |
| 600 of the kinds measured with `-ms` before, without `long` | `-ml` | 587 | 596 |
| 300 with `long` | `-ml` | 290 | 298 |

Those that come out need 2 compiles, but for two of them.

**In the state, a value of two words is two ops.** They are made together, in an order that depends on the op:

| Value | Ops |
|---|---|
| a variable, `long` or far pointer | `VAR_HIGH_W` with the offset of the high word, `VAR_W` |
| through a pointer | `IND_W_NEXT`, `IND_W` |
| an address, `-ml` | `ADDR_OFF` and `ADDR_SEG`, or `REG_W` of DS or SS when an int was added to it or it is in the frame |
| a constant | two `CONST_W`, the high one first; the low one knows the other |
| a call | the call, and `FROM_DX` after it |
| `+` `-` | `ADD_LOW_W`, `ADC_W`; `SUB_LOW_W`, `SBB_W` |
| `&` `\|` `^` `~` | two ops alike, the low one first |
| a far pointer and an int, `p + 2`, `p++` | one op on the low word. The segment is the one there was |
| `<<` and `>>` by 1, by 16 | `SHL_W`, `RCL`; `SAR_W` or `SHR_W`, `RCR`; by 16, no op: a word changes places |
| an int made a `long` | `CWD`, `FROM_DX`; an unsigned one gets a `CONST_W` of 0 |
| `<` and the like, `==` | `CMP_W` of the high words in one block, of the low ones in another (`EMIT_COMPARE`, cgexpr.c:647) |

A `long` in registers is DX:AX or CX:BX. A far pointer is ES:BX when it is used, and anywhere when it is copied.
The order of two `PUSH` tells more: the segment before the low word is worked out, for an address in the segment of the data or of the stack
(`f(t + i)` with a prototype); both words made and then pushed, for a far pointer that is a value (`f(p + 1)`); and of two ints each is pushed
before the next one is worked out. A far function that calls itself does it with `push cs` and a near call, and is read as one far call.

**Helpers** are known by the name in their fixup, and nothing else is needed: `N_LXMUL@`, `N_LXLSH@`, `N_LXRSH@`, `N_LXURSH@`,
`N_LDIV@`, `N_LUDIV@`, `N_LMOD@`, `N_LUMOD@`, with `F_` where code is far. The name says the operation, whether it has a sign, and where the
operands go (cgoper.c:182-250): `*` takes DX:AX and CX:BX, a shift DX:AX and CL, and a division four words that it takes off the
stack itself. Which operand is made first is a flag of the expression (cgoper.c:183, :206), and it is seen: `x *= y` makes them in the
other order than `x = x * y`, and that is how the two are told apart.

**What the bytes do not show**, and what is done about it:

| Not seen | What is done |
|---|---|
| that a pair is a `long` and not a far pointer, when it is only copied, passed or returned | `long`, unless something is read through it or an int is added to its low word alone. The conversion makes no code |
| that two words are a pair, when both are in memory or are numbers: `f(a, b)` of two ints and `f(l)`, `a = 0, b = 0` and `l = 0L` | two ints, unless the same place is a pair somewhere else in the function. The bytes are the same |
| the same, when both are in registers and nothing carries from one to the other | a `long` first, and when no answer gives the bytes, two ints |
| the type of a `long` that is only added, moved or compared with `==` | signed. A `>>`, `/`, `%`, or `<` of it says it |
| that a function gives a `long`, when it ends with a call or a helper: DX is left with something in any case | an int, unless another `return` or the helper of a `*` shows it. After a helper of `/` or `%` a `long` is the other answer. With `-O` only one of them gives the code: two `return` of a `long` end in an equal op |
| `x - 5L`, `x * 8L`: TCC makes `x + -5L` and `x << 3` of them | written as what TCC made. When the subtraction, or the multiplication, is there all the same, the C had another form: `x - 5UL`, `x *= 8L` |

None of it stops the bytes from coming out.

**What was used as it was, and what was made.** `choose.py`, the sums that place the variables, changed in one line:
a place whose size is known now has that size and no other. In `decomp.py` the walk over the ops, the
jumps and the sum of registers are the same, and pairs are a new kind of value with its own ops, about a fourth more code.
In `undo.py` the reading of the blocks and the search are the same; the trees of pairs and the ops they make are new,
about a fifth more. New are `longs.py` and `pairs.py`, which run before and find which registers go together: `longs.py`
from the instructions that carry from one word to the other, from `CWD` and from the helpers, `pairs.py` from what uses ES,
DS and SS. After them a pair is one operand, and the rest reads it as it reads a word.
`fromcode.py` got the new instructions and the fixups of segments. `possible.py` knows nothing of pairs, and refuses `-ml`.
What came after, below, did not change that.

**Why the rest do not come out.** 30 of the 1200, a few for each cause. In 21 the true state does give a C, so the fault is in `undo.py`: a register given to
a variable that has none, no choice of variables, or one word read where a pair goes. In the other 9 it is in the C that `decomp.py` writes, which TCC folds before it
makes the ops: `x + 0L`, a product by 0 whose other side was already worked out, `!1000`; the others are a remainder of an `unsigned char`,
a test of a `char` just stored and a difference of pointers of which both words are used.

**Is there something that no C can give back from the state?** Nothing of that kind was seen with pairs. The nine above are ways of writing that are not known, and each state came from some C. What a state lacks is
the same as with `-ms`: the size of an array in the frame, prototypes with `char`, and now whether the function gives back one word or two,
which is in the last op, `TO_AX_DX`, and so is in the state after all.

**Two things that were not read then, and are now.** In `w = i ? t : t + 2` with `-ml` the arms are near and the segment is put after the `?:` (it is one
for both); it is written `(char far *)(i ? t : t + 2)`. Two arrays of the stack (SS) do not come out yet. And a function that calls itself says there what it takes: words pushed as a pair are one parameter,
a `long` or a far pointer, also when it uses it for nothing else; and what it does with DX after the call says that it gives two words.

`*++p` and `*(p += n)` of a far pointer make the pointer once: the sum, its segment in another register, and the two words stored (`cgexpr.c:197`). So they are
written as one expression, and not as `p++` and `*p`, which load it again.

## Medium and compact

They are the two halves of large:

| | code | data | what differs from `-ms` |
|---|---|---|---|
| `-mm` | far | near | `CALL_FAR` for `CALL_NEAR`, helpers `F_`, parameters from `[bp+6]`, `retf`. No pair but the `long`s, and pointers to functions |
| `-mc` | near | far | everything of the data as in `-ml`: `VAR_HIGH_W` of pointers, `ADDR_SEG`, `REG_W`, `les`. Calls, helpers and parameters as in `-ms` |

The programs have one mark for each. That of the code is in the bytes, the `retf`. That of the data is not, in a function that uses no pointer,
and it comes from the option.

**Huge** was not tried. What it lacks: the start of each function, `push ds`, `mov ax,SEG`, `mov ds,ax`, and `pop ds` at its end; a fixup to the
segment of the data of the file itself; globals of other files, that are reached through ES with a segment of their own, `mov ax,SEG x`, `mov es,ax`;
and that DS is no longer known to be the segment of every global. The sums with pointers are the same as in large, for they are huge only when
the C says so.

## `long` and far pointers with `-O`

The passes work on words, so what they do to a pair is done to each half.

- **`les bx,X` is two loads.** The pass that drops loads has a slot for BX and another for ES (`ELIMINATE_REDUNDANT_LOADS`, peephole.c:135). When only ES has what it
  needs `mov bx,X` is left; when only BX has, `mov es,X+2`. `loads.py` makes one `les` of them, and puts back those that are gone. SI and DI hold a far pointer for a moment
  when BX has another; that load can be dropped too.
- **The two compares of `l == m`** have jumps to one place, but with `-O` one of them can have been led past a block with only a jump, and the last one is gone when it goes to the next block,
  `if (l != m) continue;` at the end of a loop (`jumpopt.c:148`).
- **The second word of a `long` that is stored** counts as a store to all the variable, so what the first word was in is forgotten.
- **Only a constant 0 is folded** after the front end (`SIMPLIFY_BLOCK_ZERO_CONSTS`, codepass.c:600): `x | 0` and `x ^ 0` are x, `x & 0` is 0. Of a `long` that is
  mostly the high word: `l | u` has one `or` and not two. `undo.py` puts the other one back where the register beside has the high word of the same value.
- **The order**: with a far pointer the address in `p[2] = x + 3` is made before the value, and in `*p = x + 3` after it, for a sum in an address
  needs one register more (`LABEL_REGISTER_NEED`, flowblk.c:537).

**Equal ends that were not joined** say something too, in every model. In `if (x) return 1; ... return y > 5;` both ends are `mov ax,1` and a jump to the end, and the pass leaves them, for the arm of
a value ends with an `ARM_VALUE` and a `return` with a `TO_AX_DX` (crossjmp.c:82). So one of them is no `return` of its own, and `tails.py` gives the jump of the value back.

## `switch`

`LOWER_SWITCH` (switch.c:70) makes one of three things of it, and the bytes say which:

| Shape | When | Code |
|---|---|---|
| compares | up to three cases | the value in a register, `cmp R,v` and `je` for each, `jmp` to the default (switch.c:212) |
| a table of jumps | four or more, close together | `sub bx,first`, `cmp bx,n`, `ja` to the default, `shl bx,1`, `jmp cs:[bx+T]` (switch.c:300) |
| a table of values | four or more far apart, or a `long` with four | the value goes to a variable without a name, a loop looks for it, `jmp cs:[bx+n]` (switch.c:123) |

The tables are in the code after the last instruction. `fromcode.py` finds them by the fixups to the code itself, and its header says how they are written. `switches.py` puts the parts
together: one value, the cases with their numbers, and where each goes. In the C the cases are labels, written where they go to, so a case that falls into the next one needs nothing.
A `break` is a jump to the end of the braces.

Three things look like something else:

- With one case, `switch (e) { case 5: ... }` and `if (e == 5)` differ in the jumps, `je` and `jmp` against `jne`, and where the way is long they are the same bytes. Then what is compared says it: a `switch` works its value out
  in a register, and an `if` compares a variable where it is and leaves out the compare with 0 after an op that sets the flags, if it is signed (cgexpr.c:117).
- A value inside a table that goes to the default may be a case or none. It is taken for none, unless there would be too few cases for a table.
- A jump out of a `switch` in another one, past the end of the outer one as well, can be the `break` of an `if` in the outer. The inner braces never end after the outer ones.
- Statements before the first case are never run, but a `break` there leaves its jump.
- With `-O` a `return` or a `break` right after a case leaves nothing, and the case goes far out of the braces. It is written again: `case 0: return;`.

## Floating point

The 8087 has a stack of its own, and the allocator keeps every floating value there. So each instruction says which value it takes, the last one or the one below it, and `reals.py` follows
that stack as the rest follows the registers. Before that it joins the instructions that one op gives:

| In the code | What it was | Where |
|---|---|---|
| `mov [T],ax`, `fild_w [T]` | an `int` made a `double`. T is one temporary of the function; with two words it is a `long` or an `unsigned` | cgoper.c:391 |
| `fcomp`, `fstsw`, `fwait`, `mov ax`, `sahf` and a jump | a comparison; with `-f287`, `fstsw ax`. After `fcompp` the jump is the other way round | `REMAP_JUMP_KIND`, saveregs.c:101 |
| `add sp,-8`, `fstp_dbl [bp-n]`, `fwait` | an argument | `PUSH_FLOAT_ARGUMENT`, saveregs.c:244 |
| `call N_FTOL@` | an `int` or a `long` made of a floating value | |
| `fstp_ldbl [bp-n]`, and later `fld_ldbl [bp-n]` | a value that waits in the frame while a function is called, and no variable | `SPILL_EVAL_STACK_TO_TEMPS`, saveregs.c |

Nothing in a call says that it gives a floating value. It does when the instructions behind it need one more on the stack than there is.

What the bytes say, and how the C has it:

- **Constants.** TCC writes a constant as a `float` when nothing is lost, and if not as a `double`; 0 and 1 have instructions of their own (`EMIT_FLOAT_CONSTANT`, saveregs.c:264). So 0.1 read as a `float`
  is `(float)0.1`, and a `double` in memory that is exactly a `float`, like 2.5, is no constant: it is a `static double` with that value.
- **Which operand was first** shows in the reversed instructions, `fsubr` and `fdivr` (`GEN_FPU_BINARY_OP`, saveregs.c:201). `*p -= y` makes y first, and `x -= y` of a variable does not (`EXPAND_COMPOUND_ASSIGN`, exprmake.c:195).
- **A written `(double)` and the one C puts by itself** are not the same beside a `float`: in `m / n`, a `float` and an `int`, n is made a `float` (`USUAL_ARITHMETIC_CONVERSIONS`, convert.c:268) and is read first, and in `m / (double)n` m is made
  a `double` too and goes first. Everywhere else the bytes are the same, and the C leaves the cast out.
- **`fwait`** is not where the store was. TCC keeps it until an instruction uses memory or SP (emitinsn.c:307), or until the block ends (emitblk.c:390). So one in front of an instruction that uses only registers
  says that a block ended there, as before the `i++` of a `for`. `fromcode.py` writes each one next to its store and marks those ends.
- **What the C cannot say** is left out, because the bytes are the same without it: `(int)(float)d` and `(int)d`.

The passes of `-O` treat these instructions as the others: equal ends are joined with the value on the stack (`tails.py`), and a load of BX is dropped between two of them (`loads.py`).

With `-O`, a `?:` of two floating values in code that nothing reaches can leave bytes that are no instructions, and the function is refused. `-O` drops the first value with the block it is in (jumpopt.c:152), and the second
stays. The allocator, which never saw the first one, takes the 0 in its op for the register AX, finds that the second is not there, for it is in the 8087, and asks for a move (regalloc.c:451 and 467).
That is a `mov` from a register that is none (emithist.c:49), and it comes out as `8B D1 8B 48`.

Not read: a file compiled with `-ff-`, which stores and loads values again that are still on the stack; `possible.py` does not know these ops, so nothing checks such a state but the compile itself.

## Structs by value

One of 1, 2 or 4 bytes goes in registers, as a `char`, an `int` or a `long` does, and comes out as one. But its address needs fewer registers than that of a `long`
(`flowblk.c:537`): of `pa[i] = *q;` the left one is made first, and then the C says `*(struct s4 *)`.

For any other size TCC calls a routine of its library, with the number of bytes in CX:

| In C | the code | where |
|---|---|---|
| `x = y` | both far addresses are pushed, `call N_SCOPY@` | `GENERATE_STRUCT_ASSIGN`, `cgexpr.c:876` |
| `f(x)` | the address in DX:AX, `call N_SPUSH@`, which leaves a copy on the stack. An odd size is one more | `PUSH_STRUCT_VALUE`, `cgexpr.c:856` |
| `x = f()` | the address of a place in the frame is pushed as if it was the first argument, and then that is copied | the call is like any other |
| `return x;` | a copy to where the first parameter says, and its offset in AX | |

`structs.py` finds the two routines in the listing. A segment that is pushed from DS or SS says that the address was a near one: that push goes. What is left is a line `copy 6`, or the push of a struct,
and `undo.py` makes the ops of it. The C has `struct s6 { char c[6]; };` for each size, and copies with `*(struct s6 *)x = *(struct s6 *)y`. A function that gives a struct is written as what it is in the code: one that gets
a pointer to where it goes. Nothing in the bytes tells the two apart.

A struct of two `int` is copied as a `long`, and its members are read and written as `int`. So two words of the frame that are once moved together and else alone are one
object of 4 bytes, not two variables, and in a parameter too. The same goes for a global: when only one of its words is written it is not a `long`.

## Bytes

- **The far place `p[i + 1]`.** TCC turns `p + (i + 1)` into `(p + i) + 1` (`REASSOCIATE_OPERANDS`, `constfld.c:663`), but the addition to the segment's register shows that the `int` was made first.
- **An argument of a function that takes a `char` or an `unsigned char`** is pushed from a byte. `x - 1` of an `unsigned char` is `x + 255`, so one such call says what the prototype has.
- **`*p = x++` of two types of byte**: the conversion stays, and the value is worked out before the address.
- **`(unsigned char)(v >> 16)`** reads the high word and stores its low byte. Of an `int` the byte would have been read (`exprmake.c:268`), so this is a `long`.
- **The count of a shift of a `long` can be a byte** from memory, or one that is in CL already (`cgoper.c:237`).
- **`t[c][i]`** has the row added to `t` before `i` is added. So what is added to `i` is a sum, which counts one register, and not a product, which counts two
  (`flowblk.c:537` and its table). In `t[c][i] = e` it says which side is made first.
- **A `switch` of a byte with `-G`** moves AX to BX before a table of jumps that is one half of a tree of compares.

## The check of the stack, `-N`

`EMIT_STACK_CHECK` (cgexpr.c:802) makes four ops and three blocks, always the same, in front of the function. `stackcheck.py` takes them out of the listing, the function is read as one without them,
and they go back into the state. The C has nothing of it, for the option makes it.

With `-G` a table of values is only for a `long` (switch.c:83). Other cases that are far apart make a tree of compares: the middle one first, `cmp R,v`, `je` to it, `jg` to the half above, and the half below follows
(switch.c:240); a half whose values are close together gets a table of jumps of its own (:228);
of an `unsigned` selector it is `ja` (:248), and that is the only place where the type of the selector shows. `switches.py` goes down the tree and wants each half in its place; a value that is not in its half
makes it no tree.

## `-G`, `-Z` and `-k-`

| Option | What it changes | Where it is undone |
|---|---|---|
| `-G` | the weight of the uses in a loop, and so the registers | `weights.py`, `registers.md` |
| | the compares of a `switch` | above |
| | equal ends of two blocks that jump are not joined; `inc sp` twice | `after.md` |
| `-Z` | a store through a pointer does not make `-O` forget the variables | `after.md` |
| `-k-` | no `push bp` and `mov bp,sp` when the function has no parameter, no local and nothing on the stack to undo (`frame.c:180`) | `fromcode.py` reads the frame as it is. One that is made and holds nothing that is seen has a parameter that the function does not use, and the C declares it (`undo.asked_for`) |

In the C they ask for one thing more: with `-G` it matters which statement a loop is, so what `weights.py` took is what is written.

## What it gives now

Functions made at random by the generator, with seeds not used before, each set measured once:

| Functions | options | come out |
|---|---|---|
| with a `switch` | `-ms` | 296 of 300 |
| | `-ms -O` | 275 of 300 |
| with `long` | `-ms -O` | 274 of 300 |
| of the thirteen kinds, and of six others | `-ml -O` | 285 of 300, and 273 of 300 |
| | `-mm` | 149 of 150, and 147 of 150 |
| | `-mc` | 147 of 150, and 146 of 150 |
| of the thirteen kinds | `-ms -N` | 298 of 300 |
| | `-ml -N` | 195 of 200 |
| with chains of far pointers, and calls to itself with them | `-ml` | 192 of 200 |

Nearly all come out at the first answer tried. What does not:

- **the passes of `-O` in the way.** No listing from before them is found that gives the bytes. It is the most common one with `-O`;
- **one half of a pair without the other.** With `-O` a word of a `long` or of a far pointer is taken from a place where it was left, and what is left no longer looks like a pair;
- **ops with a constant that the front end leaves**, `x + 0L`, `!1` of a value: the C is right in what it does, but gives a shorter code;
- **which of the two values was first** in `a | b` and `a ^ b` of two `long`;
- **a far pointer read as a `long`**: a parameter that is only handed on, to the function itself, and stored. Only the order of `push ds` and `mov ax,offset` tells one from the other. It is most of the 8 with chains;
- **a `switch` with `-O`**, when its cases end in equal code that was joined: it is not known which cases had it (`after.md`), and there are more ways than
  the 12 compilations. With the true listing from before the passes most of these come out;
- **the choice of registers**, as without all this: many variables that live in turn in the same places.

## C as people write it

The sets above are made of forms chosen one by one. Three more are nearer to a program: `current`, functions of some 5 to 40 lines over the same
few structs, tables and buffers; `short`, the same in one to four lines; and `files`, that read and write through a `FILE` with macros like
`getc` and `putc`:

```c
#define putc(c, f) (++(f)->level < 0 ? (unsigned char)(*(f)->curp++ = (c)) : fputc(c, f))
```

What they needed, and where the reason is in TCC:

- **A step compared with 0.** `if (++g < 0)`, `while (--n)`: the code tests nothing after the `inc`, for the op says that it sets the flags
  (`RESULT_SETS_FLAGS`, `cgexpr.c:117`). It is written as a step with its value in the test. Of an `unsigned` it is `if (--u)` when the flags are read and
  `(unsigned)--u > 0` when the word is compared.
- **A `?:`, `&&` or `||` whose value nobody uses.** TCC makes the value all the same (`generate_conditional`, `cgexpr.c:307`): each arm leaves something in AX and
  no instruction reads it. No `if` does that. `unused.py` finds the arms and puts a line there that reads the value, so that the rest of `undo.py`
  sees a common `?:`. With `-O` two more things tell it. `ARM_VALUE` and `JOINED_VALUE` are ops without code, but they are ops: a block with
  one in it is not empty, and `OPTIMIZE_JUMPS` does not lead a jump past it (`jumpopt.c:148`); and two arms with equal ends are not joined, for
  each ends in an `ARM_VALUE` of its own (`crossjmp.c:245`). At the end of a function without `-O`, `x && f();`, it is known too: every `return` has its jump there, and the second arm has none.
- **`*p->curp++` when SI and DI are variables.** The address needs BX twice, for `p` and for what `p->curp` was, and there is no other. The allocator saves it with a push
  and moves the value out of the way (`regalloc.c:140`, `:706`). It is read as the one load it was.
- **The last statement of a `void` function, with `-O`.** `if (a) f(); else g();` and `if (a) return f(); return g();` have the same code. The first
  is tried first.
- **An assignment in a chain with a `long`**, `total = n = 0;`; **a `switch` without statements**, that leaves only the compares; **a `register` variable that nobody
  uses**, that leaves only the push of SI; **`t[10 - x]`**, and an index worked out in SI while BX is taken; **`(c & 2) == 0`** of a `char`, that is tested as a byte or as a word.

Seeds not used before, two sets of each, with at most 12 compilations:

| Functions | options | first set | second set | the slowest, seconds |
|---|---|---|---|---|
| `current` | `-ms` | 122 of 125 | 128 of 131 | 15 |
| `short` | `-ms` | 174 of 175 | 169 of 169 | |
| `current` | `-ms -O` | 118 of 125 | 132 of 135 | 14 |
| `short` | `-ms -O` | 173 of 175 | 165 of 165 | |
| `files` | `-ms -O` | 187 of 200 | 174 of 200 | 41 |

Between the two one rule was corrected, for far pointers. In the second set of `files` 175 came out, and one took 69 seconds; with a lower bound for the search
(`WORK`) it is the 174 of the table. Of all that come out 98 of 100 with `-ms`, and nine of ten with `-ms -O`, do so with the first C.

With `-G`, `-Z` and `-k-`, later, and each set measured once too:

| Functions | options | come out |
|---|---|---|
| `current` and `short` | `-mc -G -O -N -Z` | 291 of 300 |
| `files` | `-mc -G -O -N -Z` | 91 of 100 |
| `current` and `short` | `-ms -G -O -k-` | 91 of 100; 98 of 100 others after one correction |
| of the thirteen kinds | `-ms -G -O -Z` | 294 of 300 |

Later still, other kinds, each set measured once:

| Functions | options | come out |
|---|---|---|
| all the forms mixed, of 200 to 600 instructions | `-ms` | 94 of 100 |
| | `-ms -O` | 178 of 200; 95 of 100 others, later |
| the same, shorter | `-ms -O` | 296 of 300 |
| that work with bytes | `-ms -O` | 287 of 300 |
| | `-mc -G -O -N -Z` | 283 of 300 |
| that copy, pass and return structs | `-ms` | 299 of 300 |
| | `-ml` | 99 of 100 |
| | `-ms -O` | 99 of 100 |
| `files` | `-ms -O` | 192 of 200 |
| that go over characters in loops | `-ms` | 200 of 200 |
| | `-ms -O` | 193 of 200 |

The last ones are of a form that programs have everywhere, and that the other sets had little of: a loop that reads the same before it and at its end, in a `switch` or next to
others like it, and several `return` with a number.

```c
for (c = *p; kinds[c + 1] & 2; c = *++p) n = n * 10 + c - 48;
```

With `-O` the two reads may be one block or two, and that depends on what is an op (`after.md`).

In the mixed ones the errors are of many sorts, one or two of each. The most common are a place that is taken for a `long` in the whole function when it is one only in a part of it, as `[bx]` with other addresses
in BX, and the tails.

What does not come out in the others is of two sorts. Some forms are not known: `return n = 7;` of a `long`; with `-O` `(unsigned long)c << 16 | u`, and a comparison of two `long` with `<` and nothing after it. The others are of
`-O`: `getc` and `putc` in several arms of a `switch` or of a `?:`, with their tails joined, have more listings from before the passes than there are compilations. Most of those looked at in `files` are of this sort.

## Long functions

Made at random too, of some 200, 400 and 800 instructions, with loops in loops, `switch`, calls and up to a dozen variables. Seeds not used before, each set measured once, four at a time:

| Instructions, about | options | come out | with the first C | seconds, the middle one | the slowest |
|---|---|---|---|---|---|
| 200 | `-ms` | 98 of 100 | 91 | 0.3 | 14 |
| 400 | `-ms` | 94 of 100 | 88 | 0.5 | 14 |
| 800 | `-ms` | 87 of 100 | 78 | 0.9 | 14 |
| 400 | `-ms -O` | 89 of 100, later | | | 15 |
| 400 | `-ml` | 41 of 50 | 40 | 0.7 | 18 |

A long function is not harder in kind, it only has more places where something can be read wrong, and one is enough. So the place is found and only that is read
again (`repair.py`; `registers.md` tells how). Read as a whole each time, about half of the longest came out; this way seven of eight do, most of them with the first C.

With `-O` a place can be wrong in one thing more, the text from before the passes, of which each joined tail and each load that is missing has several. With `-ml` it can also be a pair:
which two words make a pointer is found for all the function before it is read, and `repair.py` does not go back over that. Later work on far pointers made all of these
50 with `-ml` come out, but they were no longer new then.

**Time.** What takes long is not the reading but the search of `choose.py`: which block of the C each variable is declared in. It tries the ways one after another, and in a function with many variables that live in turn in the same registers there are
thousands; most of the time goes into searches that end with nothing. Each reading of the bytes gets a short search first, and a long one only when no other came out,
and what one function may use in all has a bound (`WORK`).
Two of the 50 with `-O` took over a minute when this was measured. One was a loop that never ended, the other a list of crossing jumps made anew for each jump; both are corrected, and they now take 2 and 50 seconds.

## What the state does not say

Two C files with the same state A and other bytes. Both things are in the bytes, so nothing is lost for good, but a
program that starts from the state alone cannot know them:

| | seen with | where it is |
|---|---|---|
| the size of an array in the frame | `int f(int i) { char a[6]; a[i] = 1; return a[0]; }` and the same with `a[8]` | only in the frame, laid out after B. `a[5]` and `a[6]` give the same bytes |
| the calling convention | `int pascal f(int i) { return i; }` and without `pascal` | in the function's symbol; in the bytes, `ret 2` |

`undo.py` gives the size as data beside the state, and `decomp.py` takes it from there (`registers.md`). Nothing is done about
`pascal`.

## What has not been tried

These functions never touch, so nothing is known about it:

- `cgoper.c`: huge pointers, `far` and `near` written in the C, a struct that is given its value where it is declared, pseudo-registers;
- `cgexpr.c`: bit-fields, a `?:` without a value (`c ? v0() : v1()`, of two `void` functions: refused);
- `cgcall.c`: `pascal`;
- strings, `static`, and the huge and tiny models.
