# The register stage and how to undo it

State A goes into the stage, state B comes out (`README.md`). `undo.py` is given the visible file
of a B, and writes an A that leads to it inside a C of its own; `possible.py` says whether some C
could have led TCC to an A. This page is about the first half, from the instructions back to the
ops. (`path.c:n` is a line of `tc101/port/src`.)

## What each pass does

| Pass | What it does | Undone by |
|---|---|---|
| `TALLY_WEIGHTED_USES` (`varuses.c:27`) | counts the uses of each variable | nothing: the counters go back to 0. `choose.py` counts them again |
| `ASSIGN_REGISTER_VARIABLES`, first (`regvars.c:67`) | gives SI and DI to variables | each register that no single expression explains is a variable's; whose, below |
| `ALLOCATE_REGISTERS` (`regalloc.c:237`) | walks the ops: folds operands, takes the lowest register free (`PICK_FREE_REGISTER`, `:664`), moves or pushes what is in the way (`SPILL_REGISTER`, `:692`) | reading the block with symbols: a register holds the tree that made it; a move, a `push` and its `pop` carry the tree along |
| `ASSIGN_REGISTER_VARIABLES`, second | gives the registers left over in each block of the C to variables compiled as memory | as the first |

## What the front end had put

The ops are made again in the order the front end makes them. The operand that needs more registers goes
first (`LABEL_REGISTER_NEED`, `flowblk.c:528`; its use in `cgoper.c:67`), with these exceptions: the left
one of a comparison (`cgexpr.c:647`), the arguments from the last (`cgcall.c:343`). The groups of ops are
those of `/`, `%` (`cgoper.c:191`), `*=` and the `/=` of bytes (`:258`), `!` (`:332`), `x++` as a value
(`cgexpr.c:1022`), `?:` (`:307`) and calls (`cgcall.c:389`). In a call through a pointer the arguments are pushed, then
comes `CALL_REGS`, then the pointer is made and `CALL_IND_NEAR` uses it (`cgcall.c:209-226`).

A variable and a constant need no register, whatever they are cast to; an address that is made an `int` needs one, and so
does an `int` read as a `char` for an op of bytes. `x /= y` and `x %= y` are made in the order of an assignment. A
constant goes to the right of a sum, a product and a comparison (`simplify.c:431`, `cgexpr.c:651`).

The same order tells expressions from statements: when a value was made before another that the
front end would make first, it was a statement of its own, and its register a variable's. When that cannot be, the
statement was the left side of a comma, `x + (y = 5, z)`: so is always one between two pushes of a call. So
does a word whose low byte is read, if it is a sum or a like op: a conversion to `char` is made on the
operands (`RETYPE_EXPR_TREE`, `exprmake.c:268`).

## What stays ambiguous

These give the same code, and one is taken:

- `x = y; g = x;` and `g = x = y;`; `x += y` read again and `x += y` as a value;
- which of two variables of an address was the left one; a comparison with its constant on the left;
- `x - 1` and `x + -1`; `x ^= x` and `x = 0`; a `!=` that jumps over an `else` and its `if` turned round;
- a parameter in a register and a local that starts as a copy of it;
- `while`, `for` and `do`: a loop is a `do`, with a jump to its test when that goes first.

## Which variables, and where

The code shows places: a register or a `[bp-n]`, from where it gets a value to its last use (a
*piece*). It hides which pieces are one variable, in which block of the C each is declared, their
order in the table, and which are declared `register`. TCC's choice is a sum that can be done
again, so `choose.py` calculates and does not try:

- the choice itself: `FIND_BEST_REGISTER_VARIABLE` (`regvars.c:157`; the block's own variables, then its inner
  blocks from the last to the first, and among equals the last one seen) with `REGISTER_VARIABLE_SCORE` (`:194`), over
  the counts of `varuses.c:27`: uses; as an address, also with a constant or a global added (`:52`); as the count of a
  shift. A variable read as a byte is never in SI or DI (`:42`);
- the registers that the expressions of each block take (`CLAIM_REGISTERS`, `regalloc.c:81`) are in the
  instructions; what is left of them is the second round's;
- the frame says which blocks are inside which: a block's places start where those around it end
  (`ASSIGN_LOCAL_OFFSETS`, `frame.c:68`). `layers` builds the blocks from the places;
- a block of the C is around an `if` or a loop, inside it, or apart;
- parameters in registers are loaded in the order of the table (`frame.c:406`), straight from the frame. A local
  that is a copy of one, `x = p`, goes through AX unless it is in SI or DI.

An answer counts only if its sums give every register and every place seen. The answers are tried from the
one that supposes least, and this is the order:

1. The plain reading of the instructions, and the fewest variables and blocks: one variable for each place, all in
   the function's block. Each more costs, a block (2) more than a variable (1): a block with nothing
   in the code that asks for it is a guess.
2. The same with fewer parameters in registers and more locals that are copies.
3. `register`, and only on the variables that lost theirs to another: it adds 8000h (`regvars.c:229`), so with it anything
   can be explained, and it explains nothing.
4. Another reading: `x += y` as a value; another register taken for a variable's; and again 1 and 3.

Before 4 is tried for all of the function it is tried in one place, as the next part tells.

The order of the table is taken from the choice: parameters, what is in the frame from the top down, and then the
registers' so that the one chosen first goes last.

**With `-G` a use in a loop counts three times**, in a loop inside it nine, and so on up to 8191 (`ENTER_LOOP_WEIGHT`, `stmtc.c:64`), and with that the
choice is another one. The sums are the same, only each use has the weight of its block. `weights.py` gives the weights. What a block weighs depends on which statement the loop was: the condition of a
`while` is made outside of the loop and weighs less (`stmtc.c:672`), that of a `for` and of a `do` inside (`:518`, `:613`), and a jump back that is a `goto` or a `continue` weighs nothing. The
code does not tell them apart, so the likeliest is taken first: a step before the condition and a first value before the loop make a `for`, a jump to the
condition a `while`. Then one loop at a time is taken for another thing, 10 ways at most, and the first with which the sums give every register is the answer. The
C then has to say the same statement, so here `while` and `for (;;)` are written as such.
With `-G`, too, a register that was free and not given says something: two words of the frame that in a loop are only stepped, or only pushed one after the other, would be in SI or DI if they were `int`s, and are a far
pointer.

**The need of a comparison is that of an `int`.** The table of register needs goes by the type of the result (`flowblk.c:528`), and the result of `l == m` or `p != 0` is an `int` whatever
is compared. It decides the order in `t[x] = p != 0`.

**TCC is asked at the end**, to compare the visible file: 12 times for a function at most (`RUNS`, set before anything
was measured). Four more bounds are only for time: 12000 lines in all the texts that are tried with `-O` (`LINES`), 60 readings (`READINGS`), 2500 answers for a reading
(`choose.LIMIT`), and `WORK`, the lines read and the pieces placed in all of them together. Time goes with this last one: some 20 s, and
with `-O` what the texts take besides. A first look at each reading gets little of it, and what is left goes to those that need more. When TCC says no to all of them the first is given, and it is
wrong.

## In a long function

The plain reading is right nearly everywhere. With 400 or 800 instructions there is nearly always a place where it is not, and one is enough
for the whole to fail. To try another way for all of the function does not come to an end, and spoils what was right.
But where it is wrong is known (`repair.py`):

| What happens | Where the fault is |
|---|---|
| an instruction fits nothing | in the block where the reader stopped, or where a value it needs was made |
| no choice of variables gives the registers | where the variables are used that are left over in the choice that comes nearest |
| TCC started from the state gives other code | at the lines that differ, but for the numbers of the frame, which all move when one variable more is in it |

Only what was decided there is changed: whether a move is an assignment or the allocator's, which of two registers is a variable's, whether a
statement is the left side of a comma, whether `x += e` is a value. All the places that differ are changed at once, so that one answer of TCC's serves
for all of them, and a change that did not help is taken back before the next one. With `-O` what TCC gave goes back before the passes too
(`after.md`), and of its texts the one most like ours is compared.

Some moves need no guess. A temporary goes to the first free register, AX, DX, BX, CX (`PICK_FREE_REGISTER`,
`regalloc.c:664`), so `mov cx, ax` with DX free is an assignment to a variable in CX.

## The address of a local, and arrays in the frame

`&x` marks the variable with 34h (`codenode.c:105`), and the 4 of it takes it out of the choice of registers; so does being
an array (`regvars.c:229`). What shows is a `lea`, or an index beside BP: `[bp+si-6]` is an element, because only SI or DI,
as a variable, goes into such an operand (`codeop.c:46`). Such a variable is called an *object* here.

- What is read and written in an object is read again as memory with a symbol of its own, so a store through a
  pointer or a call does not mix with the variables, and the need of its address is 1 (`flowblk.c:566`), not 0 as a global's.
- **Its size** is not in the state. It is in the frame: TCC puts the variables of up to 10 bytes first and the larger ones
  after them (`frame.c:68`, `cgdriver.c:60`). `layouts` gives the ways to divide it: each address seen is a variable by itself;
  an object goes on to the next one; the whole frame is one array. `choose.py` then has to give every place seen, the
  objects' too.
- **An array of which only `a[2]` is used**, with a number, shows no address: a place in the frame like any other, and
  a gap beside it. The whole frame as one array has no gaps. A far pointer is not put in an array, so with them
  the frame is what is between the pointers; there no array may have more than 10 bytes, or TCC would put it after the pointers, and
  `small_parts` cuts it.
- **A struct in the frame** of which only a far pointer is used looks like that pointer and a gap. The whole frame as one object is tried for it.
- **A struct of which some members are used** leaves gaps: places of the frame that no instruction reads or writes. Each variable that is used has its place, so a gap is always part of an object. And as
  the objects of more than 10 bytes go below all the rest (`cgdriver.c:60`), one array from the bottom of the frame up to above the highest gap can be all of them (`above_holes`). That way is tried first.
- **`a[i - 1]` of the lowest array** has a `lea` of a place that is below the frame. It is of that array.
- **Two blocks side by side share their places**, so an `int` can be where a far pointer or a `long` is in the other block. They are two variables:
  nobody writes one word of a `long` alone.
- `undo.answer` gives the sizes beside the state, in an `About`: the bytes of each array by the number of its variable, the
  prototypes that say `char`, and whether the function returns a `char`. The C it writes says the same. An array is written as one
  of `char`: its type leaves nothing in the state but the ops that read it.

## Which states are possible

`possible.py` checks an A with the C around it: the fields that the stage fills are as they were made; the variable
table is the C's (parameters, locals as declared, globals at their first use, `regvars.c:105`) and its flags are what
the ops do (`codenode.c:105`), and their types allow the ops (a byte made a word with its sign or without, `x >>= n`,
a comparison of bytes, `cgexpr.c:724`); every op belongs to a whole tree, in the order above, with the flags its users
give it (`codenode.c:57`), or to one of the groups; what a call destroys, its pushes and what is taken off the stack
agree; an argument is pushed as a byte when the prototype says `char`, and only then (`cgcall.c:153`); a call through a
pointer has its `CALL_REGS` after the pushes and before what makes the pointer (`cgcall.c:221`); the address of something in the
frame needs a register (`flowblk.c:566`) and is marked as taken (`codenode.c:105`); blocks, scopes
and labels are nested as statements are, and a loop has its three labels (`stmtc.c:494`, `608`, `661`: `continue`,
`break` and the top). A conditional jump goes to a label of its own `if` or loop, so it does not leave a block of the
C, or enter one, half way (`stmtc.c:448`), and no jump enters a `?:`, `&&` or `||` from outside (`expressions.md`).

The weight of a block is 1, and with `-G` a power of 3, more than 1 only inside a loop.

It lets through some states that no C gives. They do not touch the choice of registers:

- **A label's `first`.** It is the op that came next when the label was made (`NEW_BLOCK`, `flowblk.c:53`), so a C
  leads to one value only: that of the start of its `if` or loop. Checked: it is the start of a statement or of an
  operand of `?:`, and not after the first test that jumps to it. Another earlier start passes. To know the exact one
  the statements would have to be put together again. That of an empty block is as loose; a block's end (`kind=2`) is
  exact.
- **Neighbours in the table of variables.** Two globals in each other's place are refused: they go in the order of their
  first use (`regvars.c:105`). Only their names changed is another C, and possible. A local and a global are
  refused, unless a local of the same block is before them: `int x = g; int y;` does put `g` between `x` and `y`
  (`extdecl.c:708`), and whether `g` is in that first value is not looked at.
- Which of two labels at the same place a jump goes to, and conversions that need a cast. A `char` made a word as the
  other kind of `char` is one of these: `(char)b` of an `unsigned char` makes no op (`exprmake.c:268`).
- The arguments of a call through a pointer that is no variable with a prototype: the state does not say its type.
- **The mark of a loop** (`flags`, `flowblk.c:481`). A loop makes two or three labels at once, one of them is marked,
  and the last, for `break`, never is: a mark that does not fit in that is refused. A loop with a label of the C
  inside has none, and that is not looked at.

A statement that does nothing, `5;` or `x;`, is possible: TCC makes the op and no code. Two operands that change
places are another C, `b - a`, unless one is a constant that would be on the left. Even that is possible after a comma,
`(x = 3, 1) > y` (`cgexpr.c:425`), if a statement ends just before it.

It refuses a few that a C does give. They are in TCC's own states of 6 of 600 random functions with commas,
and of none of 1000 without:

- an order of the operands that only a comma on the left explains, `(x = 3, x) + y * z`: to let it through would let any order
  through in the first expression after a statement;
- a loop whose condition is a false constant.

## Out of it

A call to the function itself is seen: it has no fixup, and its bytes say how far back it goes. The visible file
says `call self`. Other functions of the same file are not told apart from external ones.

`_seg`, `volatile`, `-rd`, structs by value, inline
assembler, and the models huge and tiny. `long`, `switch`, floating point, the models other than small and `-N` are in `expressions.md`. With `-O` the state is O, before the passes on the jumps, which are undone only in part
(`jumps.md`); there, the address of a local, arrays in the frame and calls through a pointer have been tried on the functions of
`undotest.py` only.

The visible file writes a direct call `call s1`, and one through a pointer with what is read: `call [s1]`, `call [s2+4]`,
`call [bx+s2]`, `call si`.

Not read: a statement in an argument when a value made before the call is pushed first, `f() + g((x = 5, x))`.

## Checking it

```sh
python3 stages/undocheck.py FOLDER --index index.tsv --list -- -ms     # a folder of C files, one function each
python3 stages/undotest.py                                              # part of make check
```

`undocheck.py` compares the visible file and the code with its fixups. A failure is `reading` when
the ops are not TCC's own, whatever variables they name, `registers` when they are and only
the choice of variables differs, and with `-O` `jumps` when the blocks do (`jumps.md`).
