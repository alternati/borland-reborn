# The code generator's stages, one at a time

TCC makes a function's code in passes. The tools here stop it between two of them, write its
state as text, and start it from such a text. A program that undoes one pass can then be
checked against that pass alone: give TCC the state it found and see whether the rest comes out
the same.

**How far `decomp.py`, from the bytes to a C, goes today.** The small, medium, compact and large models (`-ms`, `-mm`, `-mc`, `-ml`),
with and without `-O`, `-N`, `-G`, `-Z` and `-k-`; `int`, `unsigned`, `char`, `long`, pointers and what is reached through them, arrays also in the frame,
calls, also through pointers and to the function itself, `switch`, structs also by value, `float`, `double` and `long double`. Not tried at all: the huge and tiny models, `far` written in the C, bit-fields.
Floating point is undone too, also with `-f87` and `-f287`, but not with `-ff-`, which is refused (`expressions.md`).
With `-mm` and `-ml`, a call to a function defined before in the same file is `push cs` and a near `call`: the C puts an empty definition of that function in front.
Not read yet: pointers to functions with `-mm`; local arrays with values; `pascal`.
It does one function. `wholefile.py` puts together the functions of an object file, with their data, strings and `static` ([A whole file](#a-whole-file)).

**On real programs**, counted apart from this work, function by function and from the bytes to a C:

| Program | options | functions | `tools/` | `stages/` | at least one of the two |
|---|---|---|---|---|---|
| gzip | `-ms -O` | 99 | 95 | 89 | 97 |
| zlib | `-ms -O` | 106 | 100 | 95 | 103 |
| Yacc, without three of its files | `-ms -O` | 153 | 138 | 151 | 151 |
| Lua, most of its files | `-mc`, and the options of each file | 184 | 181 | 172 | 182 |
| Bumpy, a game | `-mc -G -O -N -Z` | 236 | not compared: it wrote that C | 220 | |
| files of Lua and Yacc whose failures nobody has looked at, counted once | as above | 101 | 96 | 95 | 99 |

No C that came out was a wrong one. The last row is the fairest, but the functions are few, which leaves a margin of some five points, and the other part of those two programs has been read.
In the row of Lua 37 functions have floating point: `stages/` gives 32 of them and `tools/` 35. In the last row 14 more are left out: `stages/` gave none of them then, and it has not been counted again. Long functions come out least: of more than 200 instructions,
30 of 43 in gzip, zlib and Yacc and 2 of 7 in the game. All of this is code with near calls. With `-ml` it gives less: of the 358 functions of gzip, zlib and Yacc, 310 (84, 84 and 142),
where `tools/`, which was made with these same programs, gives 354.

**All the other numbers are of generated functions, and those come out better than the ones of real programs.**

**C as people write it comes first.** Functions made at random, not seen before, in the way programs are written (`expressions.md` tells how). With all the options
that make code fast, `-mc -G -O -N -Z`, 291 of 300 come out, long ones of 5 to 40 lines and short ones, and 91 of 100 of those that read and write files with `getc` and `putc` as macros.
With `-ms`, 250 of 256 of the longer ones and 343 of 344 of the short; with `-ms -O`, 250 of 260 and 338 of 340, and 192 of 200 of those with files.
**With all the forms mixed in one function it is a little less**: of 200 to 600 instructions, 94 of 100 with `-ms` and 178 of 200 with `-ms -O`; of shorter ones, 296 of 300 with `-ms -O`.
Of other functions of some 400 instructions, 89 of 100 with `-ms -O`. Of 386 functions of these three kinds and with files that come out with `-ms`, 369 come out with `-ms -O` too.
Of functions that work with bytes, 283 of 300 with `-mc -G -O -N -Z` and 287 of 300 with `-ms -O`; of those that copy, pass and return structs, 299 of 300 with `-ms`, 99 of 100 with `-ml`, and 99 of 100 with `-ms -O`.

**With floating point**, functions written in that same way, long and short. They were made and counted apart from this work, once; `tools/` is `tools/decompile.py` on the same ones:

| Functions | options | `stages/` | `tools/` | at least one of the two |
|---|---|---|---|---|
| long and short | `-ms` | 291 of 300 | 269 | 296 |
| | `-ms -O` | 266 of 300 | 254 | 286 |
| | `-mc -O` | 192 of 200 | 185 | 196 |
| | `-ms -O -f87` | 39 of 40 | 35 | 40 |
| | `-ms -O -f287` | 40 of 40 | 35 | 40 |
| with `long double`, and expressions so deep that they fill the 8087's stack | `-ms -O` | 90 of 100 | 76 | 96 |

**With far code and data**, functions most of which have more than 150 bytes, and about half of them written to have many far pointers and `long`. They were made and counted apart in the same way:

| Options | `stages/` | `tools/` | at least one of the two |
|---|---|---|---|
| `-ml` | 139 of 150 | 128 | 148 |
| `-ml -O` | 127 of 150 | 117 | 137 |

`decomp.py` compares the constants by their value, not by their place. In a function alone their order among the data can be another, or one can be missing that only code dropped by `-O` used:
it was so in 13 of 920 functions, counted apart, with the same code in all. `wholefile.py` compares the data too, and puts them in their place.

The other sets try one form at a time. Of functions not seen before either it gives the exact bytes for 988 of 1000 of the thirteen kinds it was made with and
584 of 600 of six other kinds; with `-O`, for 970 of 1000, 579 of 600, and 387 of 400 of four kinds made for `-O`;
and without it for 293 of 300 functions with `long`, 290 of 300 with `long` and `-ml`, 587 of 600 with `-ml` alone.
With what came last, also on functions not seen before: 296 of 300 functions with a `switch`; with `-O`, 274 of 300 with `long`, and 558 of 600 with `-ml`; 589 of 600 with `-mm` and `-mc`; 298 of 300 with `-N`.
With `-ms -G -O -Z`, 294 of 300 of the thirteen kinds.
Functions made only of forms with far pointers and `long` that failed in real programs (a pointer that is stored and used at once,
members that are pointers, differences of pointers, a `long` made of two words, strings in a `?:`), not seen before: 94 of 100 short ones and 88 of 100 of more than 150 bytes
with `-ml`, 93 and 83 with `-ml -O`; before these forms were added they were 72, 48, 68 and 43. About 20 of each 100 have a string in them, which `decomp.py` alone does not do and `wholefile.py` does.
With a `switch` and `-O`, 275 of 300. Of functions of some 200, 400 and 800 instructions, 98, 94 and 87 of 100 with `-ms`; of 400 instructions, 41 of 50 with `-ml`.
`expressions.md` has the rest.

The first stage is the choice of registers, in `GENERATE_FUNCTION_CODE` (`cgdriver.c:30`):

| Point | Where | What is there |
|---|---|---|
| O | before `RESOLVE_JUMP_TARGETS` | what the front end left. Without `-O` it is A |
| A | before `TALLY_WEIGHTED_USES` | ops, blocks, scopes, variables; no register yet |
| B | after the second `ASSIGN_REGISTER_VARIABLES`, before `RESOLVE_STACK_BALANCE` | the same with every register chosen, and the moves the allocator added |
| F | when the function's code is out | only the frame, which TCC lays out after B |

(`path.c:n` is a line of `tc101/port/src/codegen`.)

| File | |
|---|---|
| `states.py` | a compile that dumps its states or starts from one; reads and writes the text |
| `visible.py` | state B as the machine code shows it, and nothing more: the input of a program that undoes the stage |
| `statecheck.py` | the test, part of `make check` |
| `undo.py` | undoes the register stage: a visible file in, a small C and a state A out, and beside it what a state does not have (sizes, prototypes). `registers.md` explains it; with `-O` the state is O (`jumps.md`) |
| `jumps.py`, `items.py` | the parts of it that write the jumps `-O` has changed, and what it reads |
| `switches.py` | the part of it that puts a `switch` together again from its compares or its table (`expressions.md`) |
| `stackcheck.py` | takes the check of the stack of `-N` out of a listing, and puts it in a state |
| `longs.py`, `pairs.py` | the parts of it that find which registers have the two words of a `long` or of a far pointer (`expressions.md`) |
| `reals.py` | the part of it that follows the stack of the 8087 (`expressions.md`) |
| `structs.py` | the part of it that finds the copies of structs, and those that are passed (`expressions.md`) |
| `choose.py` | the part of it that finds the variables, by TCC's own sums |
| `repair.py` | the part of it that reads one place of a function another way when the whole did not come out (`registers.md`) |
| `possible.py` | says whether some C can lead TCC to a state O or A. It knows `-ms`, with and without `-O`, `-G`, `-Z` and `-k-`, and no `long`, floating point, `switch` or `-N`: such a state is refused as unknown |
| `undocheck.py` | checks the two over a folder of C files |
| `weights.py` | how much a use in a loop counts with `-G` (`registers.md`) |
| `unused.py` | finds the values of `?:`, `&&` and `||` that nobody uses, as `getc` and `putc` leave them, and marks them for `undo.py` (`expressions.md`) |
| `tails.py` | undoes the pass of `-O` that joins equal ends of blocks: a listing in, listings with the copies out (`after.md`) |
| `crossing.py` | does that pass forward, on a listing, to refuse the copies that TCC would not join into the code there is (`after.md`) |
| `loads.py` | undoes the last pass of `-O`, the loads it drops: a listing in, listings with them out, the likeliest first (`after.md`) |
| `fromcode.py` | the visible file from the bytes and the fixups of an object file, for when no state is known: of its only function, or of one of several |
| `undotest.py` | the test of these, part of `make check` |
| `decomp.py` | from the bytes and the fixups to a C with the same ones, through `undo.py`: a trial, with `-ms`, `-mm`, `-mc` or `-ml`, and `-O`, `-N`, `-G`, `-Z`, `-k-`, `-f87` and `-f287` if wanted (`expressions.md`) |
| `decomptest.py` | its test, part of `make check` |
| `wholefile.py` | from an object file with several functions to one C file with the same object ([A whole file](#a-whole-file)) |
| `filetest.py` | its test, part of `make check` |

`registers.md` is about the registers, `jumps.md` about what `-O` does before state A, and `after.md` about what it does
after B and how far `undo.py` goes from the bytes alone. `expressions.md` is about the way from state A or O to a C.

```sh
python3 stages/states.py show -- -ms -O -- T.C          # the states of T.C's functions, op names added
python3 stages/states.py start A.txt -- -ms -- T.C      # T.OBJ made from the state O or A in A.txt
python3 stages/visible.py B.txt F.txt                   # the visible file
python3 stages/fromcode.py of T.OBJ > code.txt          # the code and the fixups of a file with one function
python3 stages/undo.py --code -ms < code.txt            # a C and a state A that give that code
python3 stages/decomp.py -ms -O -G < code.txt           # a C that gives that code by itself
python3 stages/wholefile.py -ms -O T.OBJ > T.C          # a C that gives that object by itself
```

## A whole file

`wholefile.py` takes an object file with several functions and writes one C file. It ends with 0 only when TCC, with the same options, makes the same object of it:
code, data, publics, externals and fixups. If not, it says why on stderr, function by function or what differs in the file.

- Each function goes through `decomp.py` by itself. `fromcode.py` writes its text as if all the rest were in other files, so it is the same text that the function has alone.
- A function that `decomp.py` does not do is asked of `tools/decompile.py`, which knows `pascal` and bit-fields. stderr says which of the two did each function, or why neither did.
- When the file is not the same, `tools/whole.py` is tried alone, then `tools/decompile.py` first and `decomp.py` for the rest, and then the better of these with the functions that do not fit taken from the other.
- A near call to another function of the file has no fixup in the object. The text writes it as one to an external, `fixup 12 33 86 s3`; behind a `push cs` the listing says `callf s3`, and `defined=s3` in its `frame` line.
  The address of such a function has its segment from `CS`, if it had no prototype before; then the C has none either.
- `tools/whole.py` joins the pieces: one type for a variable, one prototype for a function, and casts where a function sees them in another way. So this needs iced-x86, and the rest of `stages/` does not.
- Where the variables end and the strings begin is not in the object. The likely place goes first, and up to three more are tried. The constants of the 8087 are among the strings, in the order in which the functions use them, whoever wrote their C.
- A string that is written twice in the C is there twice, so an end of code that names one is never a copy that `-O` joined. `decomp.py` is told which externals are strings.
- With `-O` TCC drops the code that nothing reaches, and the strings and the external names of it stay in the object. The strings are written as statements of their own, `"text";`, with a comment that says that only the text is left.
  The names can be missing from the C: it still ends with 0, and stderr names them.
- The constants of that code stay too. One that nothing else uses, or that only a later function uses, is put in a statement behind the end of a function, where nothing reaches it, with a comment that says so: `return; *(double *)0 = 2.5;`.
  It is not done when its place is in the middle of the constants of one function.
- When `tools/whole.py` cannot put the file together, the functions that came out are written one after another, each as a file by itself, and it ends with 1.
- `__turboFloat` is not one of those. TCC adds it when the file takes the address of something with floating point, and the linker uses it to put floating point
  in `printf` and `scanf`, so without it the program can be another one. When only that name is missing, the C gets a statement without code that takes such an address, `&*(float *)&x;`, and a comment: whose address it was is not known.
- A file has four and a half minutes. While there are functions that nobody has looked at, one gets at most a quarter of the time that is left; those that were cut
  are asked again at the end with what remains. stderr says which were cut. No file should take more than five minutes.
- A C that `tools/whole.py` wrote alone can have an `#include` of Turbo C++'s own headers. TCC needs `-I` with their directory to compile it.

**How many files come out whole.** The files of these two tables were made and counted apart from this work, once, and nobody chose their functions. The first ones, without floating point, when `wholefile.py` did not ask `tools/` yet:

| Options | `tools/whole.py` alone | `decomp.py` alone |
|---|---|---|
| `-ms` | 67 of 100 | 93 of 100 |
| `-ms -O` | 32 of 100 | 84 of 100 |
| `-ml` | 41 of 50 | 41 of 50 |

Five of the 84 are the same but for an external that nothing uses; counted like that, the 32 are 34. Of the second ones, 61 of the 150 files have floating point. They were counted again when `decomp.py` knew it, and that is the last column:

| Options | `tools/whole.py` alone | `decomp.py` alone, before floating point | the two, before | the two, now |
|---|---|---|---|---|
| `-ms -O` | 42 of 100 | 55 of 100 | 74 of 100 | 89 of 100 |
| `-ml` | 33 of 50 | 23 of 50 | 41 of 50 | 48 of 50 |

Each file that one of them gives alone comes out with the two, and before floating point 14 came out only with the two. Of the 89, seven are the same but for externals that nothing uses. In each of the 13 that fail now there is a function that neither gives.

Of gzip and zlib, 30 files with `-ms -O`: `tools/whole.py` alone gives 23, `decomp.py` alone 13, and the two 25. Each of the other five has a function that neither gives.

When the functions of a file are all of the kind with floating point it is less. Of files of 3 to 11 such functions, which nobody chose and nobody has looked at, 37 of 48 come out with `-ms -O` and 18 of 24 with `-ml`.

The tables that follow are of the work itself. Files made at random and not seen before, of 3 to 10 functions that `decomp.py` gives one by one, with calls among them, strings, and variables that are external, `static` or defined, with a value or without:

| Options | The same object | The same, harder files |
|---|---|---|
| `-ms` | 100 of 100 | 50 of 50 |
| `-ms -O` | 100 of 100 | 50 of 50 |
| `-ml` | 50 of 50 | 50 of 50 |
| `-mm -O` | 50 of 50 | 50 of 50 |
| `-mc -G -O -N -Z` | 49 of 50 | 49 of 50 |

A first round with as many other files gave 346 of 350 and 247 of 250. What failed was corrected after each round, and now 1199 of those 1200 come out. The slowest file took a minute.

No C that it gave for good was a wrong one, in any of these files. In the harder ones some functions are called without a prototype, and there are tables of functions and of strings, `static` in functions and variables defined between functions.

That was with `decomp.py` alone. With the two, files made at random of 3 to 10 functions that nobody chose, ordinary ones among others with floating point and a few `pascal`:

| Options | `tools/whole.py` alone | `decomp.py` alone | the two |
|---|---|---|---|
| `-ms -O` | 32 of 100 | 1 of 100 | 56 of 100 |
| `-ml` | 24 of 50 | 2 of 50 | 36 of 50 |

A first round with as many other files gave 34 of 100 and 31 of 50. Four of those came out with one of them alone and not with the two; this was corrected, and in the second round there is none.
In the second round each file that fails has a function that neither gives: 68 functions of 950. Of them 33 come out of `tools/decompile.py` near, 18 have
floating point that it does not read, and 14 call themselves in a way that it does not write.

A file fails when one function of it comes out with neither. Few fail in the joining, 3 of some 25 in the count above with `-ms -O`. One form is known: with `-mm` and `-ml`, a variable whose value is the address of a function that the source defines before it.

The library side is `tc101/port/include/stages.h` and `native/stages.c`. Without a call to it
the compiler does what it always did.

## How far they go

Functions made at random, one to a file. The first columns are those these programs were written with. The last were made
apart and only counted, so they say more.

| `undo.py` starts from | options | first 1500 | other 500 | 1500 not seen |
|---|---|---|---|---|
| the visible B, the choice of registers | `-ms` | 1494 | 489 | 1483 |
| | `-ms -O` | 1471 | 472 | 1458 |
| the bytes, `--code` | `-ms` | 1495 | 488 | 1478 |
| | `-ms -O` | 1475 | 475 | 1469 |

The last column was counted before `undo.py` knew the address of a local, arrays in the frame and calls through a
pointer, and its upper two before `loads.py` and `tails.py`. The causes of the rest are in `after.md` and `jumps.md`.

| `decomp.py`, from the bytes to a C as people write it | options | longer | short | with files |
|---|---|---|---|---|
| | `-ms` | 250 of 256 | 343 of 344 | |
| | `-ms -O` | 250 of 260 | 338 of 340 | 192 of 200 |
| | `-mc -G -O -N -Z` | 291 of 300, longer and short | | 91 of 100 |
| | `-ms -G -O -k-` | 98 of 100, longer and short | | |
| all the forms mixed | `-ms` | 94 of 100 | | |
| | `-ms -O` | 95 of 100 | 296 of 300 | |
| loops over characters | `-ms` | 200 of 200 | | |
| | `-ms -O` | 193 of 200 | | |
| bytes | `-ms -O` | 287 of 300, longer and short | | |
| | `-mc -G -O -N -Z` | 283 of 300, longer and short | | |
| structs by value | `-ms` | 299 of 300, longer and short | | |
| | `-ml` | 99 of 100, longer and short | | |
| | `-ms -O` | 99 of 100, longer and short | | |
| far pointers and `long` in pairs | `-ml` | 66 of 76 | 75 of 80 | |
| | `-ml -O` | 61 of 76 | 74 of 80 | |

The last two rows leave out the functions with strings, 24 of 100 longer ones and 20 of 100 short ones. `wholefile.py` gives 22 and 19 of them.

| `decomp.py`, from the bytes to a C | options | 1000 of the thirteen kinds, not seen | 600 of six other kinds, not seen | 400 of four kinds made for `-O`, not seen |
|---|---|---|---|---|
| | `-ms` | 988 | 584 | |
| | `-ms -O` | 970 | 579 | 387 |
| | `-ml` | 295 of 300 | 292 of 300 | |
| | `-ml -O` | 285 of 300 | 273 of 300 | |
| | `-mm` | 149 of 150 | 147 of 150 | |
| | `-mc` | 147 of 150 | 146 of 150 | |

## The text of a state

One record a line: its kind, its number, `name=value` fields; `;` starts a comment. No field is
an address: blocks are numbered in list order, variables in table order, ops as TCC numbers
them, and 0 is none. The fields are the ones of the table below. A byte of a record that no
field covers and that is not 0 is written as an `extra` line, so that nothing is lost in
silence. The reader wants every field of every record, refuses any other, and checks that
numbers name records of the right kind, that ops use earlier ops, that no op is in two blocks
and that scopes form a tree. It does not ask whether some C leads to the state.

A `switch` is a block of kind 4: its fields are `target`, the default, and `selector` and `selector_high`, the ops with the value (the second
one of a `long`, or 0). Its cases are records of their own after the blocks, in the order of their values:

    case 1 block=3 value=65532 high=0 target=9

`high` is the high word, of a `long` only. The front end leaves such a block and `LOWER_SWITCH` (switch.c:70), which runs after `RESOLVE_JUMP_TARGETS`,
makes blocks with compares or a table of it. So a function with a `switch` starts from O also without `-O`.
With compares it starts from A too: what is left in the block that was the switch is written as `extra`, and only those bytes are accepted.
With a table A is covered only in functions with 8087 code. Each table is a line, and the block that jumps through it has its cases, as at O:

    table 1 kind=2 flags=0 count=5 target=10 block=4

In the other functions the text says `not_covered a switch table`, and they start from O.

Not covered, and refused: inline assembler, and those tables.

### Floating point

Only `regalloc.c` keeps the stack of the 8087 (`PUSH_EVAL_STACK`, `POP_EVAL_STACK`, `SPILL_EVAL_STACK`), and it runs after A. So O and A say nothing of it: they have ops and no more.
What is new in the text is written only when it is there, and a function without floating point has the text it always had:

| Where | What | |
|---|---|---|
| O, A, B | `float_args=1` in the `global` line | a `float` or `double` is passed to a call, and `RESOLVE_STACK_BALANCE` has room to make for it |
| O, A, B | `const 1 offset=0 bytes=00:00:20:40` | a constant the function uses, and its place among the literals of the file. Its op names that place |
| B | `move` with `action=4` or `5` | the allocator stores the top of the 8087's stack in a temporary, or loads it again. `partner` is the variable, not an op |
| F | `narrowed=1` in the `frame` line | the prologue makes a `float` of a `double` parameter, as functions in the old style have |
| F | `fst=0` in the `frame` line | the file was compiled with `-ff-`, so a value that is stored and used again is loaded again |
| F | `table 1 at=139` | where the table of a `switch` is in the code |

A start looks for the bytes of each constant at the place the text says. If they are not there it adds them as TCC does (`EMIT_FLOAT_CONSTANT`), which uses an equal one if there is one, and
puts the new place in the op. So a state can start in the compile of another function, and a changed constant gives another object.

In the listings an instruction has the size of what it reads or writes: `fadd_flt [bp+4]`, `fld_dbl [s1]`, `fild_w [bp-2]`; `faddp` and its like work on the stack alone.
`fwait` is written where the code has one of its own. With the emulator, TCC's default, an instruction has a fixup that the linker uses to put an interrupt in its place:
`fromcode.py` reads the instruction below it, so the listing is the same with `-f87`. With `-f287` the compares are others, `fstsw ax`, and the listing shows it.

**What the text does not hold.** A start from O or A empties the function's pools (they are filled
with F4h bytes) and builds them from the text. These still come from the compile around it:

- the options: `OPTION_REGISTER_VARS`, `OPTION_TARGET_CPU` and `OPTION_OVERLAY_CODE` in the stage
  itself; the memory model, `-O`, `-G`, `-N`, `-v` and the standard frame after it;
- the function's symbol, its return type, calling convention, `CODEGEN_FUNCTION_FLAGS`, parameter
  list and source lines;
- for each named variable its symbol, type and segment. They are looked up by name (`x`, or `x~2`
  for the second `x` of the table), so that function must name every variable the state has;
- the numbers of the data, BSS and code segments, TCC's constant tables, and the object file as
  far as it is written.

## Visible and hidden

B holds two kinds of thing: what somebody could know who has only the machine code, and what
only TCC knew. The first is *visible*, and all that a program which undoes the stage may be
given. In doubt a thing is hidden.

`visible.py` does not copy the visible fields. It writes the instructions the state stands for,
by the emitter's own rules, each in the one way its bytes can be read:

```
visible B version=1
frame bp=1 locals=2 saved=si,di
block 1
  push [bp+4]
  call s1
  pop cx
  mov_w si, ax
```

(`call self` is a call of the function to itself.)

The reason is that a visible field can still say too much. The register of an op is visible, but
that an op of its own put it there, and not a move of the allocator's, is not. Written as
instructions the two are the same line. No number of TCC's is in the file: a variable is the place it
lives in, blocks and symbols are numbered as they appear.

What it reads is the table `READ` in `visible.py`; `statecheck.py` changes every other field, and
the bits outside `MASKS`, and wants the same file. *In part* means that the field decides an
instruction, but that its value is not in the file.

### Blocks (`CNODE_`)

| Field | In the text | | Why |
|---|---|---|---|
| `CNODE_KIND` | `kind` | in part | only code blocks have instructions. Scope entries and exits and labels leave none (`emitfunc.c:49-64`): hidden |
| `CNODE_FIRST_OP`, `CNODE_OP_COUNT` | `first`, `count` | in part | the order of the instructions is visible; op numbers, and how many ops, are not |
| `CNODE_JUMP_KIND` | `jump` | visible | the jump. The bits outside `JMP_KIND_MASK` are hidden |
| `CNODE_TARGET` | `target` | visible | as a place in the code. Which of several blocks that begin at that place is hidden |
| `CNODE_NEXT`, `CNODE_PREV` | the order of the lines | in part | the order of the code. A block shows only where a jump goes to it or stands before it; other boundaries, and empty blocks, are hidden |
| `CNODE_HISTORY` | `moves` | in part | where the block's moves begin: they show as instructions |
| `CNODE_JUMP_REFS` | `refs` | hidden | a counter |
| `CNODE_LOOP_WEIGHT` | `weight` | hidden | a weight of the choice |
| `CNODE_FLAGS` | `flags` | hidden | notes between passes (`CNF_`) |
| `CNODE_SCOPE_PARENT`, `CNODE_SCOPE_CHILD`, `CNODE_SCOPE_SIBLING`, `CNODE_SCOPE_ENTRY` | `parent`, `child`, `sibling`, `entry` | hidden | the braces of the C leave no code |
| `CNODE_SCOPE_INFO` | `info` | hidden | the front end's scope, for debug information only |
| `CNODE_SCOPE_REG_MASK`, `CNODE_SCOPE_OWN_REGS` | `tree_regs`, `own_regs` | hidden | the allocator's masks by scope |
| `CNODE_FRAGMENT`, `CNODE_PENDING_JUMPS`, `CNODE_PRED_LIST`, `CNODE_PRED_NEXT` | not there, not used yet | hidden | later passes |
| `CNODE_CASE_LIST`, `CNODE_CASE_COUNT`, `CNODE_SWITCH_LOW_OP`, `CNODE_SWITCH_HIGH_OP`, and `SWCASE_` | `case`, `selector`, `selector_high` | in part | at B they are compares, or a table in the code, whose values and labels are visible (`jumptable`, `scantable`; `fromcode.py`). The order in which the C has the cases is hidden |
| a table's record (`SWITCH_TABLE_LIST`) | `table` | in part | its place and its kind show in the code; its number is hidden |
| `CNODE_ASM_TEXT` | not covered | | such a function is refused |

### Ops (`COP_`, `OPND_`)

| Field | In the text | | Why |
|---|---|---|---|
| `COP_OPCODE` | `code` | in part | the instruction is visible; which of the ops that make the same one is not (below) |
| `COP_REGISTER` | `register` | in part | visible where an instruction names it. That of an op without code is hidden, and so is that of an op whose value moved before it was used: the code shows where it was then |
| `COP_REG_CLASS` | `class` | hidden | the allocator's wish |
| `COP_FLAGS` | `flags` | in part | `IN_OPERAND`, `IN_PLACE`, `USED`, `DEAD`, `DONE` decide the instruction's form or that there is none. `WRITTEN` and the pair bits are hidden |
| `OPND_LEFT`, `OPND_RIGHT` (ops) | `left`, `right` | in part | the operand is visible, as a register, a place or a number. Which op made a value is hidden |
| `OPND_VARIABLE` | `var` | in part | as the place the variable lives in |
| `OPND_RIGHT` of a variable | `offset` | in part | added to the place |
| `OPND_CONST_VALUE` | `low`, `high` | in part | the bits the instruction holds; the high word is hidden, but for `ADD_SP` |
| `OPND_REGISTER` | `word1` | visible | the register of `REG_B`, `REG_W` |
| `OPND_LEFT`, `OPND_SOURCE_LINE` of `LINE` | `word1`, `word2` | hidden | file and line |

**Ops that leave no trace** are hidden altogether:

- dead ops (`COPF_DEAD`) and those that never give code: `LINE`, `ARM_VALUE`, `CALL_REGS`,
  `LOST_REGS`, `CALLEE_POPPED`, `FPU_ARG`, the `TO_` and `FROM_` ops;
- variables, constants, addresses, reads and copies whose value is not used (an unused variable shows only
  when it is last before a conditional jump, as a compare with 0);
- `JOINED_VALUE`, which takes the register the first arm left its value in (`regalloc.c:474-483`), and
  `REG_B`/`REG_W` when the value is in its register already; `ADD_SP` of 0.

An op folded into another (`COPF_IN_OPERAND`) shows only as that one's operand: `[bx+si+4]`
does not say in what order the three were added, or that they were ops.

**A value joined after a `?:`**, or a comparison used as a value, is two `ARM_VALUE` ops, one in
each arm, and a `JOINED_VALUE` after them. None of the three gives code. What shows is that both
arms leave something in the same register and that an instruction after the join reads it. When the
second arm had its value in another register the allocator adds a move, which is a `mov` like any other.
That the arms belong together is hidden: an `if` and `else` that set a register look the same.

**A value used twice** (`p[i] += e`, `x = y = e`, `x++`, the dividend, which both `CWD` and `IDIV`
use) is one op that two others name. When it is in a register, the code shows two reads of that
register. When it is folded, it shows twice, as the same operand in two instructions
(`mov ax, [bx+2]`, `inc [bx+2]`). Neither says that it was one op and not two: hidden. A
`COPY_` op, made to keep the old value, shows as a `mov`.

**Ops the code cannot tell apart** are written as one: `PUSH_B` and `PUSH_W`; the quotient and the
remainder of a division; `COPY_`, `MOV_`, a read of a variable and a move of the allocator's, all
`mov`; `ADD` of 1, `SUB` of -1 and `INC`, all `inc`; `CMP` with 0 of a register, `or`; `MOV` of 0 to
one, `xor`; an 8087 op with its operands the other way round and the reversed one (`fsub`, `fsubr`); `TEST` of a register with memory, in either order, and the order of an `XCHG`; a shift by 3 and three shifts by 1; `ADD_SP` of 4 and two `POP`s of CX.

### Variables (`VAR_`)

| Field | In the text | | Why |
|---|---|---|---|
| `VAR_REGISTER`, `VARF_IN_REGISTER` | `register`, `flags` bit 2 | in part | the register is visible in each instruction. That two uses of SI are one variable is not: two variables of different scopes can share it |
| `VAR_SYMBOL` | `name` | in part | the name is hidden. That two instructions use the same global is visible (their fixups say so), and that a call is to the function itself (it has no fixup) |
| `VAR_SYMBOL_KIND` | `symbol_kind` | in part | frame or global shows in the operand |
| `VAR_TYPE_KIND` | `type_kind` | in part | only whether a parameter's load into its register is of a byte. The type is hidden |
| `VAR_FLAGS`, the other bits | `flags` | hidden | declared `register`, kept in memory, volatile, assigned, read |
| `VAR_SCOPE_BLOCK` | `scope` | hidden | the scopes |
| the entry's place in the table | the order of the lines | hidden | it decides ties (`regvars.c:169`). In part it can be worked out of the frame's order, by whoever knows TCC |
| `VAR_USE_COUNT`, `VAR_ES_CLASS_WEIGHT`, `VAR_INDEX_WEIGHT`, `VAR_SHIFT_COUNT_USES` | `uses`, `es_weight`, `index_weight`, `shift_uses` | hidden | the counters of the choice |
| `VAR_PREFERRED_REG`, `VAR_EXCLUDED_REGS` | `preferred`, `excluded` | hidden | the same. 1.01 never sets a preferred register: it is FFh in every entry (`regvars.c:115`, the only place that writes it) |
| `VAR_STORE_STAMP` | `stamp` | hidden | a later pass's |
| `VAR_FRAME_OFFSET` | `offset`, and `slot` in F | visible, from F | not known yet at B (0): see the frame |
| `VAR_TYPE`, `VAR_SEGMENT` | go with the name | hidden | the type; the segment decides a register only in models with ES |

A variable without a use left is hidden.

### Moves (`RHIST_`)

| Field | In the text | | Why |
|---|---|---|---|
| `RHIST_ACTION`, `RHIST_REGISTER`, `RHIST_IS_WORD` | `action`, `register`, `word` | in part | as a `push`, `pop`, `mov`, `xchg`, `fstp` or `fld` like any other. That the allocator made it is hidden |
| `RHIST_INSN_INDEX` | `before` | in part | its place among the instructions |
| `RHIST_VALUE_OP`, `RHIST_PARTNER` | `value`, `partner` | in part | the register the value was in, or the temporary of an 8087 value. Which op's value it is is hidden |

### Globals

| Global | In the text | | Why |
|---|---|---|---|
| `CODE_BLOCK_LIST_HEAD`, `_TAIL` | the order | in part | as `CNODE_NEXT` |
| `CODE_OP_NEXT_INDEX` | `ops` | hidden | a count of ops |
| `FUNCTION_RETURN_LABEL` | `return_label` | hidden | as a number; a jump to it is a jump to the end |
| `FUNCTION_OUTER_SCOPE_BLOCK` | `outer_scope` | hidden | the scopes |
| `CODEGEN_USED_REG_MASK`, `FUNCTION_CLAIMED_REG_MASK` | `used_regs`, `claimed_regs` | hidden | but whether SI and DI are saved shows: the frame |
| `ASM_OUTPUT_FLAGS` bit 4 | `params_address` | hidden | shows only as a frame that is made |
| `STACK_BALANCE_NEEDED` | `float_args` | hidden | the room that is made for an argument shows as an `add sp` |
| a constant among the file's literals | `const` | not there | a fixup names its place; the bytes are in the data of the object and not in the code |
| `VARIABLE_TABLE_END`, the pools' sizes, `HISTORY_END_OFFSET` | the number of lines | hidden | counts |
| `REGISTER_HISTORY_CURSOR`, the allocator's own (`PENDING_`, `BLOCK_`, `LIVE_VALUE_`, `EVAL_STACK_`...), `LVAL_OP`, `LVAL_USE_COUNT` | not there | hidden | work of the stage, gone at B |
| the options, segments and tables listed above | not there | known | whoever undoes a program has to know its options |

### The frame, from F

`frame` (whether BP is set up, the bytes of locals, SI and DI saved) and each `[bp+n]` are bytes of
the code, but no part of B: the next pass makes them. They are in the visible file, or a variable
in memory would have no place to be known by. The loads of register parameters, which the prologue
makes, are the first instructions for the same reason: the code does not tell them from the body's.

### With `-O`

After B, `-O` joins equal ends of blocks and drops loads it does not need (`CROSS_JUMP_PASS`,
`ELIMINATE_REDUNDANT_LOADS`). The visible file is B's, before that, so with `-O` it can show
instructions that the object no longer has (`after.md`). Without `-O` it shows exactly the object's.

## Checked

`make check` runs `statecheck.py`: a few invented functions, with and without `-O`. The dump
changes no object; from O and from A, also inside the compile of another function, come the same object and
states; changes to A that matter change the object, and damaged texts are refused (of floating point, one of each: an operation, a comparison, an argument, a constant and a conversion); the visible
file does not change when TCC's numbers are shuffled or the hidden fields are changed.
