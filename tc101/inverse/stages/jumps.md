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
| `x & 0`, `codepass.c:622` | the constant 0; `x` is still worked out if it is a call | 60 | none | enough |
| `x \| 0`, `x ^ 0`, `codepass.c:643` | a copy of `x` | 36 | a `mov` through a register that an assignment does not need | write `x \| 0` where that `mov` is |
| the mark of a jump taken out | stays at the block (`jumpopt.c:273`) | 147 | none in B. After B, `peephole.c:142` forgets there what the registers hold | the same B; the final code is another in 11 |

**A reference too many** can be made in any function. After the last `return` nothing is reached, and code
there with ops and a jump, `return x; g = 1; goto L;`, goes out and leaves its reference on `L`. A bare `goto L;`
there leaves it only for the first round of the loop (`:141`), which is enough to keep a block from being moved.

**The mark** is the only thing here that B does not show and the final code does. It cannot be found from a visible B: two
C files that differ in it have the same one.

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

`undo.py` knows one of these things so far: it puts back the `return` at the end.
