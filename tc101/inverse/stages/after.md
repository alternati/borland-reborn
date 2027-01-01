# From the bytes: what is known without a state, and what `-O` does after state B

`undo.py` is checked on the visible B. Who has only an object file has the code and its fixups. `fromcode.py` makes the
same listing from them: the frame from the prologue, a symbol from each fixup, `self` from a call without one.

**Without `-O` it is the visible B**, in all of 2000 generated functions. In one thing it need not be: a conditional
jump over a `jmp` whose target is far is written with the bytes of one far conditional jump (`SHRINK_JUMPS_AND_EMIT`), and
is read as one. `if (a) goto L;` over 130 bytes of code does it. It is another B and the same code.

**With `-O` it is not**: two passes work after B (`cgdriver.c:55-60`), `CROSS_JUMP_PASS` and then
`ELIMINATE_REDUNDANT_LOADS`. Neither changed the code in 971 of the 2000. (`path.c:n` is a line of `tc101/port/src/codegen`.)

## How many come out

`undocheck.py --code`: the state that `undo.py --code` gives makes TCC write the same code with the same fixups, and
`possible.py` accepts it. **It stops at a state that some C leads to; it is not a C program.** `decomp.py` goes on from there (`expressions.md`).

| | first 1500 | other 500 | 1000 more | 1500 not seen | 1000 not seen |
|---|---|---|---|---|---|
| without `-O` | 1494, 99.6 % | 489, 97.8 % | 993, 99.3 % | 1478, 98.5 % | 985, 98.5 % |
| with `-O` | 1479, 98.6 % | 476, 95.2 % | 983, 98.3 % | 1469, 97.9 % | 967, 96.7 % |
| with `-O`, before `tails.py` | 1416, 94.4 % | 454, 90.8 % | 801, 80.1 % | | |
| with `-O`, before `loads.py` too | 1078, 71.9 % | 331, 66.2 % | | | |

The two columns of a thousand are made of what costs most here: 250 for loads, 250 for joined tails, 250 that call
themselves and 250 of everything. Those not seen were made when all this was written, and counted once. 1409 of another 1500
not seen came out with `-O` before `tails.py`.

The two columns not seen, and what follows, were counted before `undo.py` knew the address of a local, arrays in the
frame and calls through a pointer. With `-O`, by what the two passes did to the code:

| | first 1500 | come out | other 500 | come out | 1000 more | come out |
|---|---|---|---|---|---|---|
| neither did anything | 723 | 717 | 248 | 239 | 301 | 298 |
| loads only | 682 | 669 | 226 | 214 | 322 | 319 |
| tails only | 38 | 38 | 8 | 5 | 168 | 168 |
| both | 57 | 54 | 18 | 16 | 209 | 193 |

Nearly all come out at the first answer tried: 1455 of the 1469 and 932 of the 967 not seen.

**What does not come out.** Of the 64 not seen, by what comes out of the same function when less is asked:

| from the bytes it fails, and | 1500 | 1000 |
|---|---|---|
| from TCC's own B and without `-O` too | 16 | 10 |
| from TCC's own B too, but without `-O` it comes out | 7 | 11 |
| from B it comes out | 6 | 11 |
| from B it comes out, but `possible.py` refuses the state | 2 | 1 |

- The first two rows are 44, and no matter of the passes after B: the choice of registers. Many variables that share the
  registers (blocks side by side, and `register`), so that 12 tries, or the pieces placed in the search, are not enough; two calls of the
  function that ask for other types of its parameters; an instruction read as one that no variable gives.
- The third is what is left to the two passes. In 2 of the 17 the right listing is there and the tries end before: the 12 are
  shared by all the listings, one each in turn. For that 5 functions of the first three columns that came out before
  `tails.py` do not now; to give the first listing more gained three and lost four. In the other 15 no listing is B.
  Six differ in one or two instructions, loads most of them. In most others a tail with nothing half done stayed as a `goto`: the
  code is the same, but the variables are counted once where TCC counted them twice, and that can change the registers.
- The fourth is a state in which a conversion to `char`, or the order of two operands, is as no C makes it.

## `ELIMINATE_REDUNDANT_LOADS` (`peephole.c:135`)

**What it does.** It goes over the ops in the order of the code and keeps, for each register, one op: the variable or the constant
whose value the register holds, and when it got it. An op that loads a register with what it already holds gets no code
(`:174`, `:184`). A register gets its value from a load (`:177`) or from a store: after `mov [x], ax`, AX holds
`x` and nothing else (`:208`). It forgets

- everything at a block marked `CNF_REGS_UNKNOWN` (`:142`), which is one that some jump goes to, and at a call;
- a register that an instruction destroys (`:224`) or a move of the allocator's fills (`:157`);
- a variable that is stored to (its stamp, `:73`), and at a store through a pointer those that live in memory
  (`:75`); a `volatile` one always (`:77`).

Of a far pointer that is loaded, `les bx,X`, it may drop either half, and of a `long` it takes each word by itself; what `loads.py` does with
them is in `expressions.md`. For both passes a table of a `switch` is a jump to several places.

It was also to take a register for a variable that is an operand, `cmp ax, 3` for `cmp [x], 3` (`:111`). It never does: it
gives the operand the operand's own register (`:117`), and that has none. The pass
marked 1438 operands in the 2000 functions, all of them without a register, and their code is as it was.

**Its trace.** 1583 loads gone in 983 functions; one in most, nine at most. The instruction is not there, and a register is read
after its value was used up: `inc ax; mov [x], ax; ...; mov [y], ax`. 1179 had been stored from that register and 403 loaded
into it. AX 1284 times, BX 233, DX 45, CX 20. 1325 stood in the same block as what gave the value; the others after a
conditional jump that was not taken. What it held is known, by doing the same sums on the code. A load that is still there
although the register holds the variable says something too: a jump comes to that place, or came and was taken out
(the mark of `jumps.md`, that B does not show).

### How it is undone: `loads.py`

A listing goes in and listings come out, the likeliest first. It is a piece of its own: it knows nothing of what is done
with them.

**What makes it a calculation.** A load put back where the register holds that value is always dropped again. So a wrong one
does no harm to the code; it can only make the C stranger. The program does the sums above on the listing, and at each
register that an instruction reads it asks what became of the value there:

| The value | |
|---|---|
| nobody has read it | it is read now |
| it was stored, `x = e`, and nothing else | see 1, below |
| it was used, and the register holds a variable or a constant | the load goes back, here |
| it was used, and the register holds nothing known | the register is a variable's |

**What is not known, and in what order it is tried.** What needs less to be true goes first:

1. **`x = e; y = x;` before `y = x = e;`**. Two plain statements before a value used twice. The second listing has them the
   other way round. It is the second for sure when something was worked out in DX in between, without AX: the allocator takes the lowest register that is free
   (`regalloc.c:664`), so AX still had the value, as in `a[i & m] = x = e;`.
2. **A load before a variable in a register.** AX is never a variable's. BX, CX and DX are when they are read again and
   hold nothing known; when nobody reads what was put there; when they are alive where a jump arrives, as what they
   held is forgotten there; when a plain variable or a number goes to them through AX, as a temporary would have been loaded
   directly; and when they are a copy of another register, unless it is BX for an address. CX as a word is always a
   variable's: a temporary is there only to shift by it, and that is CL.
3. **Where the load stood.** Just before the instruction, but for the front end's order:
   the first operand before the CL of a shift, before the divisor, and before the BX of an address that is compared with it;
   the address before the other operand in `x + *p` and `*p = x`, and before the push that makes room for `*p`.
   For `x++` as a value, before the `inc`. In `if (--p->n >= 0)` of an `unsigned` the value is read again where it was stored, by the same address, and none is loaded in between.
4. **`x *= e` with an element as `x`** makes its address once, `x = x * e` twice, with the second one dropped. The second
   goes first: it is the same code, and it needs nothing new. But it is `x *= e` for sure when the multiplication has `e` in DX and `x` in AX, and `x` came last:
   there `x` has to be in AX (`cgoper.c:258`), and in `x * e` what comes last goes to DX.
   A place that is only read once and then stepped, `*p->next++`, has its address in SI or DI if these are free, and in BX
   with a push around it if not; no second load of the address goes there.
5. **A parameter in a register that only the prologue loads** is a variable's, and at last it is tried as any other load.
6. **A constant** that was only stored is never loaded again: `y = 0;` stores the number at once, without a register, so this is `y = x = 0;`.
7. **Nothing went**: the listing as it is, for a value of `y = x = e;` that the others took for a load.

A store whose value is used, `if ((*p = e) != 0)`, makes the pass forget what the register held before and remember the place stored to (`peephole.c:183`).

Variables in BX, CX and DX are given out last (`regvars.c:220`): the code was made as if they were in memory, so what
would have been an operand in SI goes through a register from CX.

**The load that stayed.** If the register holds the value and the load is there, the pass forgot it: a jump came to a
place before the load and was taken out, and left its mark (`jumpopt.c:273`). The block is divided at the last place before
the load where a statement can start, with no value waiting. In the listings a block that nobody jumps to, after one
without a jump, means that; `visible.py` never writes one. `undo.py` makes it `goto L; L:`.

**What a load that went says of the frame.** If a variable kept its value through a store to where a pointer points, its address is not taken and it is in no array (`peephole.c:75`).
If it kept it through a store to another place of the frame, the two are two variables. `loads.py` marks those loads with `; dropped`, and `undo.py` divides the frame by them.

**How near it is.** Of the 983 functions with loads gone, the first listing is TCC's own state B in 918. Most of the
others differ in a load at the very end, `return x;` or nothing, which no code shows.

**What it needs first.** Where a tail was joined, a value or a push comes from two blocks at once, and this does not know
whose it is. The pass below is undone before; at the line `; tail` that it leaves the registers are forgotten.

## `CROSS_JUMP_PASS` (`crossjmp.c:208`)

**What it does.** For each place it lists the blocks that go on there, by falling into it or by a `jmp`, empty blocks
skipped (`:219-246`, `:184`). It compares them two by two, backwards from the end (`SPLIT_COMMON_TAIL`, `:99`): two ops are the
same when the op, its flags, its register and its operands are (`:76`), and the moves the allocator put before them
too (`:123-144`). The equal tail stays in one, the one that falls or else the first, as a block of its own; the
other is cut and jumps to it. The new block is marked `CNF_REGS_UNKNOWN` (`:174`), so that no load is dropped across it. When
a block was emptied it all begins again (`:175`). With `-G` only a block that falls is compared (`:255`).

**Its trace.** 481 joins, but in 279 functions they changed no byte: the ops they shared give no code. The code is another in
121 functions, by up to 15 bytes less. What shows is a `jmp` into the middle of a straight run. A plain `if` with an
`else` and a `goto` show the same.

### The same pass in Python: `crossing.py`

It does the pass forward, on a listing: the same lists of blocks, in the same order, and the same comparison from the end. **A listing
that could have been before the pass is only worth trying if `crossing.py` makes of it the code there is.** This asks TCC nothing, and refuses
nearly all that is wrong.

What a listing does not show had to be found out, for the pass compares ops and not instructions:

- the ops without code: the value of an arm of a `?:` (`ARM_VALUE`, which also says which arm it is of, `cgexpr.c:324`), the place where the arms meet
  (`JOINED_VALUE`, `:353`) and the value of a `return` (`TO_AX_DX`, `:576`). A value left in AX that nobody reads shows a `?:` too: no statement makes one,
  except a call;
- the instructions that are one op: what a call took off the stack, a shift by 2 or 3, a step of 2;
- a register that is taken back from the stack, or an address that goes to BX, goes with the op after it, as a move of the allocator's (`crossjmp.c:123`, `emithist.c:36-50`);
- a register that is pushed to make room, and taken back later, goes with the op that needed it (`SPILL_REGISTER`, `regalloc.c:692`);
- the value of `++x` and of `x += e`, which is one op with the change and the load: `inc [p]; mov bx, [p]`. So in `for (c = *p; t[c]; c = *++p)` the load
  before the loop is not joined with the one at its end, though the instruction is the same, and only what comes after it is. In `p++; c = *p;` they are
  two ops. Both are tried, and where it was one op the listing says so with a line `; value`, for the C has to be written that way;
- what goes from CX or DX to BX, which is a variable's, and an op too;
- the high word of a `long`, which is another op than an `int` in the same place.

Some functions give a number in some places, `if (x) return -2;`, and end without a `return`. Then only the first have a `TO_AX_DX`. That is tried after the two plain cases.

**Does it do what TCC does?** On TCC's own ops before the pass: in all of 1316 functions, those with a `switch` by compares or a table apart. On the listings, which is what there is
in practice: 1413 of 1440. Nearly all the others have a `?:` whose value nobody uses, which a listing cannot always tell from two statements.

It is no proof that the listing was the one there was. One with less copied gives the same code as well, and the variables are then
counted another way. So it says what cannot be, and `tails.py` what is likely.

### How it is undone: `tails.py`

A listing goes in and listings come out, the likeliest first, as in `loads.py`. The tail is copied into the blocks that
jump to it, and TCC joins the copies again.

**Each place is decided on its own.** What is likely is worked out for each tail, and for each block that comes to it. If `crossing.py` makes other code of the result, the
answers are turned round one by one, those that were least sure first, and one that leaves fewer differences stays. Then, when the code is the same, the places that could be either
are turned round one at a time, and each that still gives the code is one more listing. Before, one kind of answer was taken for the whole function.

**When.** What comes half done to a block is worked out, not tried: the pushes nobody has taken back, one list of them for
each way to come, and the registers with a value from more than one place that is not a variable's. If nothing is half
done nothing is copied: `k(a); return 0;` twice comes out as one and a `goto`, which is the same code. Else

- **an argument in the stack**, pushed in different places: one copy for each place. Those that come with the same one share
  a copy;
- **a value in BX, CX or DX**: one copy for each block that jumps there. Only for DX it can be a `?:`, when an arm ends in
  `mov dx, ax`: the other left a remainder there, and the allocator moved this one to it;
- **a value in AX**: the same, unless it is of the arms of a `?:`. Those are never joined by this pass, each ends in an
  `ARM_VALUE` of its own. See below. A plain load of an arm that waits with `push ax` while an address is made with a call or a
  spill is of a `?:` too: in a statement of its own the address that needs more registers is made first (`flowblk.c:537`).

**When it is certain.** A tail with nothing half done is a copy all the same, and the whole of it, when no C could have made that jump:

- it goes to the next block, for `OPTIMIZE_JUMPS` takes such jumps out;
- it goes back to a `return`, for without a test only a loop goes back;
- the tail begins with the high word of a sum of two `long`, `sbb [x+2], 0`: what the low word left is in the carry;
- it goes from a `return` out of a `switch`: a `break` does not go there;
- it goes into another case of a `switch`, with cases still to come. A `break` goes past all of them, and an `if` stays in its own case. But if the code goes
  on from the tail to the compares of that `switch`, it is the head of a loop with the `switch` in it: the `break` went to the jump at the end of the loop, and was led on
  (`jumpopt.c:148`).

**A tail or not at all.** When no answer that is turned round gives the code, it is asked first of each block whether it is the tail of anybody. The head of a loop is not:
all who jump there did so before the pass.

**The start of a loop.** The test stands at the end of the body, and a jump goes to it. A test that begins with a statement, `c = *++p; if (t[c]) ...`, had that statement
at the end of the body, and the same one before the loop: `while (c = *p, t[c])` is the other way to have that code, and a rare one. Once something is put back before the
jump, all who seem to jump into the loop from before it came to that place, for C has no such jump.

**What was led past a place.** A block that only jumps, and nobody comes to it, after the compares of a `switch`, was the default: its jump goes there again.

**The jump after a table.** To the pass the block with the table of a `switch` goes on to the first case, as it has no jump. When all of that case was joined with
another end and only its jump is left, the block with the table gets the same jump (`crossjmp.c:236`). So there are two equal jumps after the table, and nobody comes to the
first. `crossing.py` makes it too, and `tails.py` takes it out.

**A variable in CX or DX** is no value half done. A value only goes from AX to another register to make room in AX (`regalloc.c:121`). So if it is read there while AX
still has it, or is in CX with DX free, it is a variable (`as_variables`).

**A return with nothing equal in it.** `return a;` and `return b;` both end in an op without code, `TO_AX_DX`, and a jump, and that
is a tail too: one goes to the jump of the other. Each gets its own back (`returned`).

**A block that only jumps** lost all it had to another. But the compares of a `switch` end in one, the jump to the default, and that
is as it was; unless all of the default was joined, and then it looks the same. Both are tried. After the test at the head of a loop it is not known either.

**A far jump.** `if (c) return x;` of which the pass took all but the jump is `jcc L; jmp T; L:`, and if T is far those are the bytes of one conditional jump.
`fromcode.py` marks the far ones with `; far`. One that goes to a `return` was mostly two, and both are tried. So it is with `c ? 1 : 0` whose first arm is gone.

**A comparison of two `long`** has three jumps, and it shows when there was a jump after it: `if (a < b) return;` is `ja L; jb N; cmp; jae L; N: jmp X; L:`. `OPTIMIZE_JUMPS` led the
second one on to X and made one jump of the third and the `jmp` (`jumpopt.c:119`). The jump is put back, with a line `; led` (`after_longs`). For the same reason `jumps.py` writes no such comparison
as `if (a < b) goto L;` if another jump will do: its three jumps would be others.

**How far.** Else only to the first place where nothing is half done; from there everybody goes on together. So a `return` that
two tails share is not written twice.

**Does it matter if too much is copied?** For the code, hardly: TCC joins it again. For the answer it does. Copying all the
blocks that somebody jumps to, whole, 338 of 400 functions full of tails still come out, with 387 as it is done. A copy
changes three things:

- what waits in AX may have been a `?:`. Then `mov ax, di; mov [x], ax` is no copy of anything: `x = a` is
  `mov [x], di`;
- it uses the variables once more, and the choice of registers counts uses;
- a block that is left empty makes the pass begin again, and the second time it joins what the first did not.

**A `?:` or two statements.** `x = a ? e : f;` and `if (a) x = e; else x = f;` with the store joined are the same code. It was a
`?:` for sure when something from before the arms waits as well; when a conditional jump comes to the join; when the two arms end in the same
instruction, for in two statements it would be in the tail; when an arm is a load that a statement would not need
(`mov ax, 5; mov [x], ax`), or the 1 and 0 of a comparison; and when an `int` was made and a `char` is stored, for in a statement
it is made in a byte (`exprmake.c:268`); and when a sum that came back from the stack is in AX, for a statement leaves it where its first operand
came back to, and only an arm wants it in AX (`cgexpr.c:324`). It was two statements for sure when an arm stores something and goes on with
something else. Otherwise it is not known, and both are tried, first the statements. What is stored last, or by `x++` and
`x += e`, can be part of the value, but is more likely a statement: one of the listings takes only these for statements.

**The value of a `?:` that nobody uses.** The join of its arms has a `JOINED_VALUE`, an op without code. So a block that is only a jump, and that others
jump to, is no empty block: from an empty one the jumps would have been led on (`jumpopt.c:148`). And two arms that end in the same instruction were not
joined because an `ARM_VALUE` follows it. In both cases a line `unused ax` goes there (`lost_values`), and the listings with it are tried in turn with those without.

When others come to the block too, from before the `?:`, the two arms have a place of their own before it (`with_places`). So have the two arms of a `?:` inside another one,
`x = c ? d ? a : b : e;`: with the place where the inner ones meet gone, all three arms seem to belong to one (`own_joins`). In a function that gives a `char`, `return c ? a : b;` is known by the
byte that the other ways leave in AX.

**An op without code.** `c ? f(1) : (f(3), (void)0);` has an op for the `(void)0`, and no instruction. Two blocks that end alike and were not joined can have one between them
(`crossjmp.c:245`). Then one of the listings has a line `nothing 0` at the end of one of the two (`without_code`), and the C a `0`. Not in the middle of an expression, where no such op can be.
The op may also name another variable in the same place, of another pair of braces (`crossjmp.c:77`). With registers the `0` does for that too; for two variables
in the same bytes of the frame there is no way to write it yet.

**The pass that begins again** (`:175`) has not to be undone in turns. Each copy is made in the listing as the one before left
it, and that goes through the tails of tails until none is left. But two of its marks are read:

- **a block that only jumps, and nobody comes to it.** Several ways met there, and the whole of what followed was equal
  to another tail. The block was emptied, the jumps to it were led on to the end (`continuation`, `:182`), and its own
  `jmp` stayed. The copy goes back in it and the ways meet there again. A constant condition leaves such a block too, so
  the listing without this is tried after;
- **the test of a loop.** The last block before the body jumps to the test, and others too. If the tail stayed in that
  last one, it fell: there was a block with only the jump after it, where the others met. Had it jumped like
  them, the first would have kept the tail. When `crossing.py` makes other code of that, they did not meet. Had another come to the test first, the last
  would be next in the list, and keep the tail too. A jump to such a place that was not led past it says that it has an op without code, `i = i`;
- **a jump alone after the jump of an arm, where nobody comes, that goes into another arm.** It is an end that was split off and then emptied,
  and no place where ways met (`without_ends`). If it goes to where the arm after it ends, it is what `if (0)` left.

**How near it is.** Of the 121 functions of the first 2000 whose code the pass changed, the first listing is TCC's own state B
in 68, and one of the listings in 91. It need not be B to give the code: a copy with nothing half done stays as a `goto`.

## The same with `-G` and with `-Z`

**`-G` (`OPTION_OPTIMIZE_SPEED`)** changes three things after B:

- `CROSS_JUMP_PASS` compares a tail only with the block that falls into the place (`crossjmp.c:255`), so two blocks that both jump there keep
  their equal ends. `tails.py` gives a tail back only to the ones that jump to where another falls, and never makes the pushes or the values of two
  that jump into one. Equal ends that are still there say nothing now;
- what a call took goes off the stack with `add sp,n` also when it is 2 or 4 bytes, and not with `pop cx` (`emitblk.c:176`). For 2 the bytes are `inc sp; inc sp`, and `fromcode.py` reads it as the `add sp,2` it is;
- the compares of a `switch` (`expressions.md`).

**`-Z` (`OPTION_SUPPRESS_RELOADS`)** changes one: a store through a pointer no longer makes `ELIMINATE_REDUNDANT_LOADS` forget the variables that live in
memory (`peephole.c:213`). So more loads are gone, and `loads.py` keeps what a register holds at such a store. In the sums it is one condition, and nothing more is guessed. Also with
`-Z`, a register that goes into another register is the value of an assignment and no load that was dropped: only an operand of an ordinary op is ever
changed for a register that has its value (`peephole.c:216`).

**Two values that were joined.** The `JOINED_VALUE` of two `?:` in the two arms of an `if` can be the same op with the same operands, and then they are a tail like any other
(`crossjmp.c:229`). What is left is one jump into the arms of the other. `joins_apart` gives each its own, as one more listing. The commonest is `putc(a, f); while (x) putc(b, f);`: the value of the first and that of the last meet at the condition.

**Helpers that take their operands from the stack**, a division of two `long` and the copy of a struct, take 8 bytes: the pushes before them are of that call and wait for nothing.

### Which of the two is undone first

TCC drops the loads after it joins the tails, so to undo them in order the loads would go first. **They go last.** To put back a
load one has to know which value is in a register, and in a joined tail there are two, from two places. Once the tail is
copied each has one. The other way round nothing is lost: which instructions are equal does not depend on the loads
that are missing before them, since the block that TCC made of the tail starts with all registers forgotten (`:174`), and
no load at its beginning was dropped. That has to be said to `loads.py`, or it would put loads there: a line `; tail`
stands where each copy begins, and it forgets the registers at it, as TCC did.

So each goes once, and neither again. `undo.py` looks at two answers of each text, in turn, and then goes on with the likeliest one alone;
after six questions to TCC, or when most of the work is spent, the others have their turn again. 12 compilations is the most in all.
