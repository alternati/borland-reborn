# From the bytes to a C with the same bytes

`undo.py` ends at a state A: ops, blocks and variables. `decomp.py` goes on to a C file, and gives it only after TCC has
compiled it into the same bytes and the same fixups. It is a trial of the way, only with `-ms` and without `-O`. The C
is ugly: every pointer is an `int`, memory is `*(int *)(x + 4)`, and there are `goto`s.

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
- **`x++` has two forms.** In a statement it goes after it (`HOIST_SIDE_EFFECTS`, constfld.c:91). In a `return`, a
  condition or the value of a declaration it does not.
- **A char goes down** into the tree that makes it (`RETYPE_EXPR_TREE`, exprmake.c:268).

This is worked out, not tried. There are several texts to choose from only when two jumps cross: then one of them is an
`if (x) goto y`, the inner one first, as a `break` would be.

## How far it goes

1600 functions made at random, not seen before and counted once. The first 1000 are of the thirteen kinds that `undo.py`
was made with. The other 600 have commas, conversions, nested `?:`, `break`, fields, calls through pointers and arrays in
the frame. All compilations count, those of `undo.py` too, 12 at most.

| | 1000 | 600 |
|---|---|---|
| comes out at the first C (2 compilations: one for the state, one for the C) | 979 | 308 |
| comes out after choosing | 4 (4, 8, 10 and 12 compilations) | 3 (6, 6 and 7) |
| does not come out | 17 | 289 |

| kind | | kind | | kind | |
|---|---|---|---|---|---|
| blocks | 76 of 77 | calls | 75 of 77 | control | 79 of 82 |
| loops | 77 of 77 | many variables | 76 of 77 | fields | 108 of 108 |
| chars | 76 of 77 | few variables | 77 of 77 | expressions | 92 of 107 |
| ties | 77 of 77 | pointers | 76 of 77 | calls through pointers | 4 of 108 |
| ints | 77 of 77 | `register` | 76 of 77 | the frame | 19 of 109 |
| blocks side by side | 72 of 77 | all of it | 75 of 76 | a mixture | 9 of 86 |
| | | variables alive at once | 73 of 77 | | |

Why the rest do not:

| | 1000 | 600 |
|---|---|---|
| the state is not there, or it gives other bytes | 12 | 286 |
| known how, not done | 3 | 3 |
| ambiguous | 2 | 0 |
| impossible from the state | 0 | 0 |

**The state.** In the 600: the address of a local variable (101), a call through a pointer (47) or through one in a table
(72, a `ValueError` in `read_operand`), an element of an array in the frame (13), no choice of variables (17), a state
with other bytes (33), and 3 more. In the 1000: a state with other bytes (9), no answer in time (2), no choice of
variables (1).

**From TCC's own state A** the same step gives 998 of the 1000 and 598 of the 600, all with the first C. There the sizes
of the arrays in the frame, the prototypes and the type of the function are read from the original, because the
state does not have them. So this measures the expressions and the jumps, not the whole way.

**Known how.** A `(x & u) <= 0` that must stay a TEST; a `x ^ 0` whose 0 came from `0 * u`; `~(x - 7)` in a char; a comma
before `x = x`; two jumps to labels that were not written; and `g = 7 ? *++p : 0`, where `++p` is not taken out of the
statement, because the `?:` is folded after `HOIST_SIDE_EFFECTS`.

**Ambiguous.** Two sums of calls, shifts and products. The state does not say that a variable is unsigned when no op depends
on it, but the order of the operands does. In both, one variable declared unsigned gives the bytes; the state does not
say which one, and `decomp.py` changes the type of an operand, not of a variable. To try them one by one would be 5 or 6
compilations. It is not done, and not counted above.

## What the state does not say

Two C files with the same state A and other bytes. Both things are in the bytes, so nothing is lost for good, but a
program that starts from the state alone cannot know them:

| | seen with | where it is |
|---|---|---|
| the size of an array in the frame | `int f(int i) { char a[6]; a[i] = 1; return a[0]; }` and the same with `a[8]` | only in the frame, laid out after B. `a[5]` and `a[6]` give the same bytes |
| the calling convention | `int pascal f(int i) { return i; }` and without `pascal` | in the function's symbol; in the bytes, `ret 2` |

`decomp.py` reads the size from the C that `undo.py` writes beside the state. It does nothing about `pascal`.

No function of the 1600 needed anything that neither the bytes nor the state say.

## Is the way good?

Yes, for what was tried. With a right state, 99% and more come out, almost always with the first C, and the few
that do not are single rules and not a wall. What fails is before: `undo.py` has no state for the address of a local, an
array in the frame or a call through a pointer. That comes first.

What these functions never touch, so that nothing is known about it:

- `cgoper.c`: 32-bit values and their helpers, far and huge pointers, copies of structs, pseudo-registers;
- `cgexpr.c`: `long`, `float` and `double` (8087 code), bit-fields, a `?:` without a value (refused);
- `cgcall.c`: arguments wider than a word, structs by value, `pascal`, far calls;
- `switch`, strings, `static`, the other memory models and `-O`.

A real stage would need: those forms; the choice of types for the whole function at once and not for each expression,
which would end the ambiguous ones; the size of the arrays and the calling convention carried beside the state; and, for a C
that somebody would read, pointers and fields with their types.
