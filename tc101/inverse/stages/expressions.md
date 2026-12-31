# From the bytes to a C with the same bytes

`undo.py` ends at a state A: ops, blocks and variables, and beside it the sizes of the arrays in the frame, the
prototypes that say `char` and the type of the function. `decomp.py` goes on to a C file, and gives it only after TCC
has compiled it into the same bytes and the same fixups. It is a trial of the way, only with `-ms`, `-ms -O` and `-ml`.
The C is ugly: every pointer is an `int`, memory is `*(int *)(x + 4)`, an array in the frame is `char m8[8]`, and
there are `goto`s.

```sh
python3 stages/fromcode.py of T.OBJ > code.txt
python3 stages/decomp.py -ms [-O] < code.txt    # the C, or a reason and exit code 1; "compilations N" on stderr
python3 stages/decomp.py -ml < code.txt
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
| that a function gives a `long`, when it ends with a call or a helper: DX is left with something in any case | an int, unless another `return` or the helper of a `*` shows it |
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

**Why the rest do not come out.** 30 of the 1200, a few for each cause. In 21 the true state does give a C, so the fault is in `undo.py`: a register given to
a variable that has none, no choice of variables, or one word read where a pair goes. In the other 9 it is in the C that `decomp.py` writes, which TCC folds before it
makes the ops: `x + 0L`, a product by 0 whose other side was already worked out, `!1000`; the others are a remainder of an `unsigned char`,
a test of a `char` just stored and a difference of pointers of which both words are used. A `?:` between two addresses of the same segment, `w = i ? t : t + 2` with `-ml`,
and a function that calls itself with a `long` that it does not use are not read either.

**Is there something that no C can give back from the state?** Nothing of that kind was seen with pairs. The nine above are ways of writing that are not known, and each state came from some C. What a state lacks is
the same as with `-ms`: the size of an array in the frame, prototypes with `char`, and now whether the function gives back one word or two,
which is in the last op, `TO_AX_DX`, and so is in the state after all.

**Medium and compact** were looked at and not tried. The states of one function in the four models show that they are the two halves of large:

| | code | data | what differs from `-ms` |
|---|---|---|---|
| `-mm` | far | near | `CALL_FAR` for `CALL_NEAR`, helpers `F_`, parameters from `[bp+6]`, `retf`. No pair but the `long`s, and pointers to functions |
| `-mc` | near | far | everything of the data as in `-ml`: `VAR_HIGH_W` of pointers, `ADDR_SEG`, `REG_W`, `les`. Calls, helpers and parameters as in `-ms` |

The programs have one switch, `large`, for both things. They would need two, one for calls and the frame and another for data, and `fromcode.py`
sees only the first in the bytes (`retf`): the second has to come from the option.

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

- `cgoper.c`: huge pointers, `far` and `near` written in the C, copies of structs, pseudo-registers;
- `cgexpr.c`: `float` and `double` (8087 code), bit-fields, a `?:` without a value (refused);
- `cgcall.c`: structs by value, `pascal`;
- `long` and `-ml` with `-O`;
- `switch`, strings, `static` and the other memory models.
