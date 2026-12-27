# The inverse dictionary

A table from the bytes TCC 1.01 emits back to the C that emits them, by pieces: a script cuts
an unknown function into runs of instructions, looks each run up, puts the function's own
constants, offsets and variables into the C found, joins the pieces of a statement, and
checks each result by compiling it. Built by `make dictionary` (tools/gendict.py), queried
with tools/lookup.py and checked by `make dictcheck` (tools/dictcheck.py).

## The unit

A fragment is a piece of C with a declared context, compiled in a function of its own between
two calls that mark it:

```c
void F17(void) { int b; register int R0; register int R1; R0 = mkx(); R1 = mkx();
                 mk0(); ga_i = b + 5; mk1(); mk2(); }          /* the fragment: a = b + 5; */
```

The bytes between the marks are the fragment's. After a call no register holds anything
known, which is the state a statement in the middle of a function most often starts in; the
other states are fragments of their own (starts, below).

- Context: `k:kind`, `$:type`, `live:a`, then each variable as `name:type:storage`, and
  `ret:type` for a value: `k:stmt a:i:g b:uc:a`. Storages: `g` static data (an extern, a
  static, a member of a global struct: the same fixup), `a` in the frame (auto or parameter:
  the same code), `r` in SI or DI. Types: tools/grammar.toml.
- SI and DI are kept busy (R0, R1), so that an `a` variable stays in the frame. A piece that
  uses two addresses or more is also compiled with them free (`free:1`), because TCC then
  takes them as scratch.
- The option set: `bumpyz` = `-mc -G -O -N -Z`, `uw2` = `-mm -1 -G -O -Z`, `bumpy` = bumpyz
  without `-Z`. Never `-a`, `-y`, `-v` or `-S` (R-001, N-015).

Kinds. The first six are whole statements or conditions, the others parts of a statement:

| kind | the C | what is cut |
|---|---|---|
| stmt | `a = b + 5;` | all of it |
| head | `if (a < 5) {` | the test and its jump |
| back | `do ... while (a < 5);` | the test and the jump back |
| leg, legback | the same after another condition and `&&` | (chars are compared another way there) |
| switch | `switch (a) { case 0..5:` | up to the jump through a table |
| ret | `return a + 5;` | a value left in AX or DX:AX |
| arg, argc | `arg(a + 5)` | an argument and its push; argc: to a function declared `f(char)` |
| call, callend | `fv(#3);` | the call after 3 words pushed; callend: at a function's end, where the stack is not cleaned |

Starts: `plain`; `hold`, `$` is a value already in AX or DX:AX (`via:1`: a variable the
statement before assigned, rather than something this one computes first); `live`, a pointer is
already in ES:BX or BX; `both`.

`else`, `for`, `while`, `&&`, `||` need no fragments of their own: they are heads, backs and
legs with jumps between them.

Many functions go into one file (200). `make dictcheck` checks that this changes nothing:
fragments of every kind and form compiled alone give the key they got in their batch.

## Normalisation and keys

The bytes are decoded (iced-x86) and what depends on where things are becomes a token; the
rest stays hex:

- Fixups, with their targets from the object: `<S1o>`, numbered by first appearance, with the
  location kind (`o` offset, `s` segment base, `p` far pointer, `r` self-relative). A run-time
  helper keeps its name (`<$N_LXMUL@or>`).
- Frame displacements `<F1>`, numbered, autos and parameters alike, whether disp8 or disp16.
- Jumps: `<@n>` to instruction n of the run, `<E>` just past it, `<J>` further on, `<B>` back.
  A long conditional jump (`jcc $+5; jmp near`) is written as the short one it stands for.

Four keys, as 64-bit hashes:

| key | what is left out |
|---|---|
| `strict` | nothing more |
| `loose` | which symbol is which: used only when the targets are unknown (hex with `??`) |
| `canon` | strict after exchanging SI and DI when DI is met first |
| `shape` | canon with immediates `<K>` and displacements `<D>` masked, whatever their size |

Entries with one key form a class: C the bytes cannot tell apart. All are kept.

## From entries to C (tools/fit.py, tools/lookup.py)

1. Match. Every run of instructions that no jump from outside enters is looked up; a table of
   the shapes' prefixes stops a run early. What a run can be is limited by the words pushed
   at each point (an argument leaves more, a call fewer, a statement none).
2. Fit. A run found only by shape has other constants, member offsets, element sizes or a
   constant index. The run's own are put into the entry's C and struct, that is compiled, and
   only the exact canon key counts. So the grammar needs one constant of each kind the code
   generator treats apart, and any struct layout.
3. Choose the cover: dynamic programming over instruction boundaries, by bytes, less a cost
   for each piece; a value left in AX must be used by the next piece.
4. Bind. Each variable of an entry is matched field by field with the run's: a symbol, a
   frame offset, SI or DI. One target variable is one name through the function's pieces
   (`loc_4`, `arg_6`, `si`, the symbol; members by offset, `p->i_20`).
5. Join. The parts of a statement (values, arguments, call, use of the result, the two sides
   of a `?:`) are put together, with one type for one variable, and compiled: only an exact
   match counts.
6. Context. A statement that takes a value or a pointer from a register is proved by compiling
   it after one to four of the statements before it.

So a piece has one of these levels, and the first group is all compiled proof:

| level | meaning |
|---|---|
| `strict`, `loose`, `canon`, `fit`, `joined` | exact: the C proposed compiles to these bytes |
| `part` | exact, but a part of a statement that was not joined, or one that takes a register nothing before it explains |
| `jump` | a lone `jmp`: control flow, no C |
| `shape` | only the instructions look alike |

## The grammar

tools/grammar.toml holds types, storages, constants, option sets, struct layouts, the cap of
each form and the weights; gendict.py the typing and the forms. The core takes, form by form,
every combination of plain variables, constants and `$` when it fits the cap, then a seeded
weighted sample of the rest, half of it with a single operand that is not plain. Random
statements with expressions to `--depth` 2 fill up to `--limit`. The layouts, sizes and
constants are arbitrary: nothing comes from a decompiled program.

## Results

On functions of a program whose C is known, not looked at before: exact for 73% of the bytes, and
for 66% the C says what the source says, names aside. More than one C gives the same bytes: a
proposal has its bytes proved, not the source's wording.

## Size, time, memory

`make dictionary` (`--limit 220000 --optset bumpyz,uw2`, seed 1), 10 workers:

| | bumpyz | uw2 |
|---|---|---|
| fragments stored (with 10,000 `free`/`via` twins) | 228,676 | 228,710 |
| left out: does not compile / other | 144 / 1,227 | 144 / 1,227 |
| distinct strict / canon / shape keys | 177,233 / 172,031 / 142,857 | 177,282 / 172,092 / 140,128 |
| compile and normalise | 75 s | 77 s |

184 s in all, 146 MB of database, at most 302 MB in the main process and 275 MB in each
worker. `bumpyz` alone takes about 90 s and 75 MB. The same seed gives the same content. Of
what does not compile, 143 are the generator's fault (`$` assigned to) and one is `Fatal:
Irreducible expression tree`, a bug of Turbo C++ 1.01 itself (`char op= unsigned char` with
`* / %`), which the typing otherwise avoids. "Other": `$` is not what the statement evaluates
first (1,082), and pieces without code (28) or whose pointer load is not where expected (117).

A cover takes about 0.3 s of processor time a function.

## Storage

`build/dict.sqlite`: `frag` (optset, id, form, kinds, c, ctx, the four keys, nbytes, ninstr,
hex with `??` for fixup bytes), `keys` (per option set and level, the sorted hashes and what
kinds have them, loaded whole by a cover), `prefix` (the shapes' prefixes) and `meta`.
`build/dict.stats.json` has the build's stats. Nothing under `build/` is in git.

## The check (`make dictcheck`, 20 s)

A dictionary of 24,000 fragments for both option sets, and on it: three fragments of every
kind, start and form (382 an option set) compiled alone, their bytes looked up, and their hex
with `??` looked up; the cover of tests/dict/known.c (78% exact or jumps; ten statements that must come
out with their own constants, offsets and names; every exact piece compiled again); and a
negative control that plants a wrong key, a wrong C and a wrong constant, requires each to be
caught, and checks that the dictionary is unchanged.

## Limits

- Not generated: bitfields; chars in CL, DL or BL (functions without calls, R-036); a second
  far pointer kept in ES:SI across a statement beyond `x[i] = y[j]`; pointers reached through
  pointers (`p->q[i]`); arrays initialised in a function (a struct copy of another shape);
  sparse switches (N-014); floating point.
- Two calls that end in the same pushes are merged by TCC (N-012); their halves stay `part`.
- The pieces' C is not put together into a function: `if`/`else`/loops are left as heads,
  jumps and backs.
- A statement that the joiner can make from parts is not always stored whole: `--hex` of
  `a = b + c;` on three ints shows other types' forms of it.
- Of the C forms in a class the shortest with the commonest types comes first. A strict match
  is taken before a fit: `x = x - 2` on an int pointer hides `x = x - 4` on an int, though
  both give the same bytes.
