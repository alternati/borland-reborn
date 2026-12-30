# The register stage and how to undo it

State A goes into the stage, state B comes out (`README.md`). `undo.py` is given the visible file
of a B, and writes an A that leads to it inside a C of its own; `possible.py` says whether some C
could have led TCC to an A. This page is about the first half, from the instructions back to the
ops. (`path.c:n` is a line of `tc101/port/src`.)

## What each pass does

| Pass | What it does | Undone by |
|---|---|---|
| `TALLY_WEIGHTED_USES` (`varuses.c:27`) | counts the uses of each variable | nothing: the counters go back to 0 |
| `ASSIGN_REGISTER_VARIABLES`, first (`regvars.c:65`) | gives SI and DI to variables | each register that no single expression explains is a variable's |
| `ALLOCATE_REGISTERS` (`regalloc.c:237`) | walks the ops: folds operands, takes the lowest register free (`PICK_FREE_REGISTER`, `:664`), moves or pushes what is in the way (`SPILL_REGISTER`, `:692`) | reading the block with symbols: a register holds the tree that made it; a move, a `push` and its `pop` carry the tree along |
| `ASSIGN_REGISTER_VARIABLES`, second | gives the registers left over to variables compiled as memory | as the first |

## What the front end had put

The ops are made again in the order the front end makes them. The operand that needs more registers goes
first (`LABEL_REGISTER_NEED`, `flowblk.c:528`; its use in `cgoper.c:67`), with these exceptions: the left
one of a comparison (`cgexpr.c:647`), the arguments from the last (`cgcall.c:343`). The groups of ops are
those of `/`, `%` (`cgoper.c:191`), `*=` and the `/=` of bytes (`:258`), `!` (`:332`), `x++` as a value
(`cgexpr.c:1022`), `?:` (`:307`) and calls (`cgcall.c:389`).

The same order tells expressions from statements: when a value was made before another that the
front end would make first, it was a statement of its own, and its register a variable's. So
does a word whose low byte is read, if it is a sum or a like op: a conversion to `char` is made on the
operands (`RETYPE_EXPR_TREE`, `exprmake.c:268`).

## What stays ambiguous

These give the same code, and one is taken:

- `x = y; g = x;` and `g = x = y;`; `x += y` read again and `x += y` as a value;
- which of two variables of an address was the left one; a comparison with its constant on the left;
- `x - 1` and `x + -1`; `x ^= x` and `x = 0`; a `!=` that jumps over an `else` and its `if` turned round;
- a parameter in a register and a local that starts as a copy of it;
- `while`, `for` and `do`: the loops are written as jumps and a `do`, and the scopes are one.

**The choice of variables is not undone yet.** One variable for each register and each place in
the frame, none declared `register`, in the order of first use, all in one scope. Two variables that share a
register become one, and the counts, the order and the scopes that made TCC choose are not looked for.

## Which states are possible

`possible.py` checks an A with the C around it: the fields that the stage fills are as they were made; the
variable table is the C's (parameters, locals as declared, globals at their first use, `regvars.c:105`)
and its flags are what the ops do (`codenode.c:105`); every op belongs to a whole tree, in the order above, with
the flags its users give it (`codenode.c:57`), or to one of the groups; what a call destroys, its pushes
and what is taken off the stack agree; blocks, scopes and labels are nested as statements are. Not
checked, so that a state can pass that no C gives: that a label's `first` is that of its own statement
(only that it is the start of one), and types that need a cast.

## Out of it

`long`, floating point, far data and `_seg`, `volatile`, `-rd`, calls through a pointer, `switch`, inline
assembler; not read either: local arrays and the address of a local. Only with `-ms`. With `-O` the blocks are worked on
before A (`RESOLVE_JUMP_TARGETS`, `OPTIMIZE_JUMPS`, `cgdriver.c`): it is another stage's work to undo, and
both programs refuse the option.

## Checking it

```sh
python3 stages/undocheck.py FOLDER --index indice.tsv --list -- -ms     # a folder of C files, one function each
python3 stages/undotest.py                                              # part of make check
```

`undocheck.py` compares the visible file and the code with its fixups. A failure is `operations` when
the ops are not TCC's own, whatever variables they name, and `registers` when they are and only
the choice of variables differs.
