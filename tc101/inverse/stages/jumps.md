# What `-O` does before state A, and what it leaves to see

With `-O` TCC works on the jumps before it chooses registers (`cgdriver.c:35-41`). State O is taken
before that: it is what the front end left, as A is without `-O`, so the same C is possible in both and
`possible.py` asks the same of them. Only the visible file of B is given, as always.

The O to look for is any that gives the same B, not TCC's own. The table says, for each thing the passes do, what
shows of it in B, and whether the C written straight from the code gives it again by itself. *In* counts the
functions, of 2000 generated ones, where it happened. (`path.c:n` is a line of `tc101/port/src/codegen`.)

| Step | What it changes | In | Trace in B | The straight C |
|---|---|---|---|---|
| labels, `jumpopt.c:310` | each jump goes to the first block after its label that does something, which is marked `CNF_REGS_UNKNOWN` (`:273`); labels go | 2000 | none: scopes and labels have no code. The mark: last row | enough |
| jump to an empty block, `:146` | the target is the next one | 2 | none | enough |
| jump to a jump, `:148` | goes to the end of the chain | 322 | only that conditional jumps cross: that of an `if` at the end of another's arm goes past the `else` | enough, but no nest of `if`s has such jumps: they are written `if (c) goto L;`, and the step of `:197` makes them one |
| code after a `jmp` that nobody refers to, `:152` | taken out | 661 | none | enough, without it |
| the same, when it had ops and a jump | its reference to the jump's target stays counted (`:128` only takes back that of an empty block) | 117 | sometimes: that target is kept although nobody reaches it, or a jump to the next block stays, or a block is not moved | **not enough**: one reference too many has to be made, below |
| an empty block, `:165` | taken out | 32 | none | enough |
| a block before a lone `jmp`, `:169` | takes that jump | 388 | none | enough |
| a jump to the next block, `:184` | taken out | 1985 | none. A `return` at the end is the usual one; a comparison without its jump, 19 times, shows by itself | the last `return` is put back always; the comparison is `if (c) goto L; L:` |
| a block with one jump to it, `:191` | moved to that jump | 46 | none | enough, in the order seen |
| a jump over a `jmp`, `:197` | one jump, the condition turned round | 15 | none | enough |
| `0 & x`, `codepass.c:622` | the constant 0; `x` is still worked out | 60 | sometimes: a 0 where the front end leaves none, or a value nobody uses | write `0 & x` where that 0 is |
| `0 \| x`, `0 ^ x`, `codepass.c:643` | a copy of `x`; not of bytes | 36 | a `mov` through a register that the instruction after it does not need | write `0 ^ x` where that `mov` is |
| the mark of a jump taken out | stays at the block (`jumpopt.c:273`) | 147 | none in B. After B, `peephole.c:142` forgets there what the registers hold | the same B; the final code is another in 11 |

**A reference too many** can be made in any function. After the last `return` nothing is reached, and code
there with ops and a jump, `return x; g = 1; goto L;`, goes out and leaves its reference on `L`. A bare `goto L;`
there leaves it only for the first round of the loop (`:141`), which is enough to keep a block from being moved.

**The mark** is the only thing here that B does not show and the final code does. It cannot be found from a visible B: two
C files that differ in it have the same one. From the bytes it shows when a load stayed that the register made needless
(`loads.py`, `after.md`), and that there is none, when a load went.

**How far the straight O goes.** With TCC's own ops and variables, and only the jumps written again from its state A,
one jump for each jump seen, TCC gave the same visible B in this many of the 2000:

| | same B | and same code |
|---|---|---|
| as seen | 1921 | 1907 |
| and the references too many | 1975 | 1964 |
| and those of one round, at each block that would have been moved | 1995 | 1984 |

So the jumps are calculated and not searched for. The references too many were taken there from TCC's counters. In the
code they show as a block that nobody reaches, a jump to the next block, or a block that was not moved.
In this test crossed jumps were left as they are, which no C has. Written `if (c) goto L;`, all of them, the same B came
in 1924 and not in 1975, and each leaves one mark more, after the jump. So an `if` is better where it fits.

## Where a failure comes from

`undocheck.py` gives each function that does not come out one cause: reading, jumps or registers. It
compares the ops with TCC's at O and at A, and then the jumps and the marks at A.

## How `undo.py` goes back over them

Everything is worked out from the visible blocks, once, and nothing is tried. `jumps.py` has the jumps.

- **An `if` where it fits.** A conditional jump that goes out of another's body half way is `if (c) goto L;`; the one that
  crosses most others goes first, until none does.
- **A jump to a jump.** One that crosses others is an `if` or a loop all the same when there is a place, after some
  `jmp`, where it can end or start without crossing: `goto X;` is written there, nobody comes to it but by that jump, and
  `jumpopt.c:148` sends the jump on to `X`. The `while` that ends the body of an `if`, or starts that of a loop, is like that.
  It leaves no mark behind the jump, and `if (c) goto L;` does. The place is one whose `jmp` goes to `X` already, or else the
  nearest; before a loop, not where the `goto` would be the only jump to `X`, which would be moved to it (`:64`).
  A conditional jump into a loop goes there too, when a `jmp` before the loop enters at the same place: no condition of a
  C enters a loop half way.
- **A test that leaves a loop.** `while (a) { while (b) ...; }`: when the inner loop ends, its test would go to the place after it, and from there back to the outer condition. `jumpopt.c:148` sends it
  there directly, so in B the inner loop ends outside of itself. `undo.py` gives the test its own end back (`out_of_loops`) before the statements are put together; that jump was led on, so it leaves no mark.
- **`if (c) goto L;`** is for when there is no such place. When the next block is only `jmp Y`, that would be a jump
  over a `jmp` turned round again: it is written `if (!c) goto Y; goto X;`.
- **Something without code.** `5;` as a statement is an op that gives no instruction, and its block is not empty for
  `IS_BLOCK_EMPTY` (`jumpopt.c:371`). It explains what the passes would have taken out otherwise: a jump to the next
  block, a block with only a `jmp` that others jump to, and a conditional jump over a `jmp`. The generated
  functions have `x = x` there, with `x` in a register.
- **A reference too many**, `5; goto L;` after a `return` or a `jmp`: for a block that nobody reaches, and for one
  with a single `jmp` to it that was not moved to that `jmp`. When it goes back it is no loop, and its variables do not count more with `-G`. When only the `return` at the end would have moved it, a
  bare `goto L;` is enough. The dead code does not go after a block that it would let move.
- **A comparison without a jump** is `if (c) ;`.
- **A `?:` with other code between its arms.** The block after an `if` whose `else` leaves was moved to the end of the
  first part, up to the first `jmp`, and that was the jump of an arm. The code between goes back to before the
  statement: `goto K; ... K:`.
- **`0 ^ x` and `0 & x`.** With the constant on the left the front end does not fold them. The first is written for a
  variable or an element that is loaded where the instruction could have had it as an operand. The second, for a 0 on
  the left of a sum or a comparison, for `and`, `or` and `xor` of a register with 0, and for a value that is worked
  out and not used, which is its `x`; when no `x` shows, it is any global.

At the end of the function there is no telling a `return` with a value from none: it has one when the last block makes
something in AX at its end.

Not told apart, because B is the same and only the final code differs: the mark, which `undocheck.py` counts under
`jumps`; `x = x` used as a value, and `0 ^ x`; `return c ? a : b;`, and an `if` with two `return`s.
