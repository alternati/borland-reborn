# From the bytes to a C with the same bytes

`undo.py` ends at a state A: ops, blocks and variables, and beside it the sizes of the arrays in the frame, the
prototypes that say `char` and the type of the function. `decomp.py` goes on to a C file, and gives it only after TCC
has compiled it into the same bytes and the same fixups. It is a trial of the way, only with `-ms` and without `-O`.
The C is ugly: every pointer is an `int`, memory is `*(int *)(x + 4)`, an array in the frame is `char m8[8]`, and
there are `goto`s.

```sh
python3 stages/fromcode.py of T.OBJ > code.txt
python3 stages/decomp.py -ms < code.txt         # the C, or a reason and exit code 1; "compilations N" on stderr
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
  constfld.c:91). In a `return`, a condition or the value of a declaration they stay where they are.
- **A char goes down** into the tree that makes it (`RETYPE_EXPR_TREE`, exprmake.c:268).

This is worked out, not tried. There are several texts to choose from only when two jumps cross: then one of them is an
`if (x) goto y`, the inner one first, as a `break` would be.

## How far it goes

1600 functions made at random, not seen before and counted once, when the programs were done. The first 1000 are of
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
variable through AX, and a jump that left code out.

**The state.** In 15 of the 20 TCC refused every answer, 12 or fewer. One has no choice of variables, one ran out of
the pieces that may be placed, and three were not read: two load a parameter where no variable is, and one seems to
call into a variable. Of all 28, 26 come out from TCC's own state.

**Types are chosen for each expression**, not for the whole function. A variable that no op shows as unsigned can be
so, and only the order of the operands of a sum says it; `~(x - 7)` in a `char` is another. To do it for all the
function at once every expression would have to say which types it allows, and today it gives one text. It is not
done.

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

- `cgoper.c`: 32-bit values and their helpers, far and huge pointers, copies of structs, pseudo-registers;
- `cgexpr.c`: `long`, `float` and `double` (8087 code), bit-fields, a `?:` without a value (refused);
- `cgcall.c`: arguments wider than a word, structs by value, `pascal`, far calls;
- `switch`, strings, `static`, the other memory models and `-O`.
