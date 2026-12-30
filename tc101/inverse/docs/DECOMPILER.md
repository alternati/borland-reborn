# The decompiler of whole functions

From the bytes of one function compiled by Turbo C++ 1.01 to a C file that compiles by itself,
proved by compiling it with libtcc101 and comparing. No model or agent takes part: the same
bytes and options always give the same C.

```sh
P=../../.venv/bin/python3
$P tools/decompile.py --opts "-mc -G -O -N -Z" --obj X.OBJ [--func _f]
$P tools/decompile.py --opts "-mm -G -O" --src T.C [--func f]     # compile T.C first
$P tools/decompile.py ... --strings LIST       # where strings begin (What it is given)
$P tools/decompile.py ... --whole              # the object as one C file (The whole file)
$P tools/decompile.py ... --whole --names-out F [--names G]    # new names of publics (below)
$P tools/whole.py F1 F2 ... --out G [--objects X.OBJ ...]      # the names of a program, joined
$P tools/decompile.py ... --old-names          # arg_4, loc_2, si_ (Names of variables)
make deccheck                      # hand-written functions, and planted faults
```

Verdicts:

| | |
|---|---|
| EXACT | the C compiles to the function's bytes, from the prologue to the end of its switch tables, and each fixup points to the same thing |
| NEAR | it compiles, to other bytes: how many differ, and where |
| INCOMPLETE | something was not explained: what, and at which address. If there is a text it has holes, and when TCC does not compile it the reasons say so |

A function whose C needs `__emit__` says so beside the verdict, `EXACT, 12 bytes; no C gives pushf,
popf: __emit__`, and in the result's field `emits` (Interrupts, ports, registers).

EXACT is about bytes, not about the author's text: several C texts give the same bytes, and
names of variables, members and types are made up (below).

Whatever a function's bytes are, `decompile()` and `whole()` end and raise nothing. An error of the
tools' own is INCOMPLETE, `internal: KeyError 39 (lift.py:1893)`; it is in the result's field
`faults` too, also when another reading gave the C after all. `DECOMPILE_DEBUG=1` lets it out as it
is. A `TimeoutError` is a clock of the caller's and goes through. The other functions of the object
lose nothing by it, nor does the whole file. And a function may take so much work and no more (The
search).

### Not TCC's code

`Func.foreign()` in tools/objview.py, and the field `foreign` of a result that is not EXACT: what
shows that a function is not C that TCC compiled but assembler, a file of it or inline. A list of
reasons with their places, or nothing. Nothing does not mean that TCC made the function, only that
none of these is in it:

| what | what TCC does |
|---|---|
| a string instruction, `loope`, `loopne`, `jcxz` | calls the library |
| `loop` | only in the search of a switch's table, which it reads by `cs:[bx]` |
| `pop bp` and then something else than a return | the frame is left at the end |
| a `ret` that is not the last | one exit for each function |
| no `ret`; a jump to after the last one | as above |
| `pop ds`, but in the huge model, `_loadds`, `_saveregs`, `interrupt` | saves DS nowhere else |
| AX, BX, DX or ES taken back at the end, but in `_saveregs`, `interrupt` | saves SI and DI |
| SI taken back before DI | DI first |
| a variable at `cs:[...]`, but in the tiny and huge models | a cast to `_cs *` of a fixed name reads by DS; a name with `_cs` is refused |

Each was looked for in 6,932 functions that TCC made, tests/decompile among them
under nine option sets. The only ones with any of them have `__emit__` or `asm` in their source.
`push cx`, `and ax,ax`, `nop`, `xchg` or a port with its number are no reason: TCC makes some of
them, and `_AX & _AX` or `__emit__` the others. Inline assembly in a C function is told as a file of
assembler is.

## What it is given

The object (code, fixups, symbol names) and the compiler's options. The dictionary
(DICTIONARY.md) is not used: a fragment there is proved between marks, and what decides a whole function (registers,
types, merged tails) is agreed over all of it. What RULES.md says of TCC
is what the passes below are made of.

A stripped program lacks, and somebody has to supply: where each function starts and ends; the
fixups, which tell an address from a number and say which segment; the names of externs and
functions (and with them which calls are pascal); the options.

An address is of a function or of data. For a name of the object its segment says it; for an
external, whether its address is one in DGROUP. An object made from an EXE has no groups, and then
the other uses of the name in the object do: called; read, written, taken with DS, or an address
past its beginning (`Object.kind`). Under `-Y` the kind of its offset says it (Proof). If nothing does, a near address is a function's in the models
where data has far ones, and data's in the others; the search tries the other way.

### The huge model

A variable that the code reaches through its segment is `extern T x;`, one that it reaches by DS
`extern T near x;`, be it of this file or of another: in huge that is what the two mean
(cdecl.c:1511-1515). A variable of the file that is reached through its segment was declared extern
before it was defined; the whole file writes both. If it is an array, `t[i]` goes by DS all the
same, so the C of one function has `extern T t[];` and then `extern T near t[];` (constfld.c:629). In
the whole file, one whose `t[i]` goes through the segment is defined after the function.

### A list of strings

`_DATA` here is the segment of the file's own data: FILE_DATA in huge, or what `-zR` says.

An object made from an EXE can have the data of two source files in one `_DATA`: strings, then the
variables of the second file, then its strings. TCC never makes that, and the rules on where a
string can be (Proof) take the first ones for variables. `--strings FILE`, or
`objview.Object(data, opts, strings)`, says where strings of `_DATA` begin: one offset a line,
decimal or `0x` and hexadecimal, `#` for comments. Without it nothing changes.

- A listed place is a string for the C. For the judge it may be one: text and NUL have to be the
  same, and the places have to agree over the function as always (Proof). What is not listed is read
  as without a list, and so are the strings at the end.
- An offset outside `_DATA`, or a line that is no offset, is an error. One that the object
  contradicts is left out, with a notice (`Object.notices`; on the command line, on stderr): a
  public there or before the NUL, nothing points to it (the middle of a string), it is written to
  or read as a variable, no text or no NUL, an address in it, a second place that points to it or
  into it (under `-d` a place after it can have the same text: another file's). The C is then as
  without it.
- A variable that only looks like a string, listed, comes out as a string: that is what the list
  says.
- A listed string is read up to its first NUL. If other bytes come before the next place that
  something points to, a notice says so: they are of `"ab\0cd"` or of a variable nothing uses.
- Constants of the 8087 have the same problem, and a list of strings does not settle it: a number
  in the middle, also between two strings, can be a static of the second file. Without the list
  below it is `data_8`, a variable, never a wrong number; the C is exact unless TCC loads a
  constant and a variable in another order.

`--constants FILE`, or `objview.Object(data, opts, constants=[(offset, size), ...])`, says where
constants of the 8087 are in `_DATA`: an offset and a size in bytes (4, 8 or 10) a line, numbers and
comments as above. It also settles a number right after a table that is indexed (What an object
does not tell). As with strings, a listed place is a constant for the C and may be one for the
judge: the values have to be the same. A pair that does not hold is left out with a notice: another
size, outside `_DATA`, a public there or a listed string, two that overlap, written to, an address
in it, nothing that reads a number of that size there, something that uses it in another way, a
number that TCC keeps in fewer bytes.

## Passes

`tools/objview.py`: the object as functions, statics included (found between the publics by
following the code); prologue, epilogue, frame, parameters, SI/DI saved, stack check, switch
tables; and the comparison (Proof). `near` and `far` are read from the return, `_loadds` from
the prologue. In a model with far code the frame of an explicitly near function begins with `inc bp`
under `-Y`, that of a far one under `-Yo`; only when it has a frame. A `_loadds` function without
`near` or `far` returns near.

### Lifting

`tools/lift.py`. Each basic block is executed symbolically: registers and the stack hold trees, a
store or a call becomes a statement. Where paths meet with different values in a register there
is a `?:`, and what follows is still the same expression, so it can be an arm or the test of
another; where they meet with different things pushed, or a tail was merged (RULES.md, N-012),
the code after the meeting is copied back into each path. Compares in a row become `&&` and `||`;
compares of one value with constants, a table, or a search in a table become a `switch`; pairs of
words become longs and far pointers.

A long with an int in its high half, `l |= (long)i << 16`, is `or [l],0; or [l+2],ax`: a shift by 16
only moves the words (cgexpr.c:367-370). The 0 and the int are one value when the int was loaded
before the 0 was used.

Bytes joined into a long, `p[0] | (long)p[1] << 8 | (long)p[2] << 16`, are full of zeros: the high
half of `(long)c`, the low half of what was shifted by 16. With `-O` TCC leaves out `x | 0` and
`x ^ 0` (codepass.c:597-658), so each half of the long shows only the operands that are not 0 in it.
`join` puts back the ones left out in the high half and those in the low half, and of two operators in
a chain it undoes first the one made last.

`c ? ++i : 0` with i in SI and `-O` ends its arm with `inc si; mov ax,si`: that is the value of the
step. An if with `i++; x = i;` stores SI itself.

A value that nothing uses is a statement of its own. TCC makes the code of the whole expression
though its value is dropped: `c ? *p : f();` loads `*p`, and `n * k;` multiplies. What is left in
AX or BX and set again before it is read may be one, and it may be a load that belongs to
something else, so the first text is without them and the configuration `idle` writes them.

Bit-fields: one inside a byte is read from its `and` and shifts. One across a byte's edge has the
code of a mask on an unsigned, but for two things: what is stored is masked before the word is
cleared, and its value is tested by `and ax,k; or ax,ax`. With such a field in the struct, what
shares a byte with it and cuts no field is a field too; with none, `n >> 3 & 511` stays a mask. So
a struct whose fields across an edge are only read, or set to constants, comes out as an unsigned
with masks, and EXACT.

### Calls

In a far model `E8` without `push cs` is a call to a near function, `push cs; E8` to a far one of
this file. A cdecl call shows its arguments' size by the `add sp` after it. A pascal one does not,
and what lies under its arguments may be another call's: `f(a, g(b))`. `tools/callwords.py`
settles it: the stack is empty between statements, so along each path what the calls take is what
was pushed; an equation for each path of each function of the object, solved together. A function
the equations leave open gets one guess for all its calls, the most that every one of them finds.

With `-u-` the name of a cdecl function is written as it is, and one in capitals looks like a pascal
one. If the caller takes off the stack all that it pushed, it is `cdecl STOP(int)`: a pascal function
leaves at most what stands for the dots of `(int, ...)`.

So the words each call takes are often proved, but not always: **where a pascal call is an
argument of another and the equations do not settle it, the split of the arguments between the two
may not be the author's, in a C that is EXACT**, because the bytes are the same.

Which words of a call are one pointer the bytes do not always say: `put(fmt, q->p, q->n)` pushes
three words in a row, and with `-G -O` `put(fmt, int, pointer)` pushes the same. What counts, in
order: the pointer loaded again between two words (they are not one value); a place used as one
value, or by halves, elsewhere in the function; what other calls of the function show; and when
nothing tells, a pointer and then an int from the lowest place on. The other readings are a choice
of the search.

### Interrupts, ports, registers

Measured on the compiler (1.01), what C gives each instruction, and what the tool writes:

| instruction | C |
|---|---|
| `int n`, `int 3` | `geninterrupt(n)`, which is `__int__(n)` |
| a register set for it, or read after it | `_AH = 9`, `x = _BX`, `_DS = FP_SEG(p)` |
| `pushf; pop ax`; a jump right after an interrupt | `_FLAGS`; `if (_FLAGS & 1)`, one bit: 1, 4, 40h, 80h, 800h |
| `in al,dx`, `out dx,al` | `inportb(p)`, `outportb(p, v)`, the intrinsics `__inportb__`, `__outportb__` |
| `cli`, `sti` | `disable()`, `enable()`: DOS.H has them as `__emit__` of the one byte |
| `les si,p`, any register | `_ES = FP_SEG(p); _SI = FP_OFF(p)`, two loads that TCC joins |
| `pushf` alone, `popf`, `clc`, `stc`, `cmc`, `cld`, `std`, `hlt`, `lahf`, `sahf` | none: `__emit__` |
| `in` and `out` of a word, or with the port in the instruction | none: `inport` is a call |
| `lds`; `push ds` ... `pop ds` (also BP, SI, DI) | none: `_DS = ..., _DX = ...` are two moves |
| `loop` to itself (a delay) | none |

The C brings DOS.H's macros it uses. `cli` and `sti` are not counted as `__emit__`, since a person
writes `disable()`. `asm` is never written. `__emit__` is written for the instructions of the last
four rows and no other, and never with an address in it. A `loop` with a body and the string
instructions (`movs`, `cmps`, `stos`, `lods`, `scas`, with `rep` or not) stay INCOMPLETE, and the
tool says why: only inline assembly gives them. Looked for in what TCC 1.01 makes of struct
copies, arguments and results, initialised arrays, memcpy, memset and str*, counted loops, `while
(--_CX)`, long shifts and switches, under fifteen option sets: only a switch's search of its table
has a `loop`, for the rest TCC calls N_SCOPY@ or the library. It has no option for intrinsics
(`-Oi`, `-Ox` and `-Os` are refused), and `#pragma intrinsic` changes nothing.

A register is written as one, `_AH = 9`, when it is set and nothing but an interrupt (or an
instruction written by `__emit__`) comes to use it, found backwards over the paths. What is looked
at in between was a step of a calculation: `mov ax,[x]; add ax,4; mov cx,ax` is `_CX = x + 4`. The
configuration `machine` also takes those. After an interrupt AX, BX, CX and DX hold what it left;
ES may be what TCC loaded before, and is read so when an address uses it with a pointer of then.

A local that is not in SI or DI although it could be: TCC keeps a variable out of the register the
function names itself (`_SI = x`), so with `_SI` and `_DI` both named they all stay in the frame;
AX, BX, CX, DX and ES do not count. The C gives those by itself. With a register free, something
of the C that leaves no code kept it out: `volatile`, a member of a struct, `&x` in a part that
TCC left out. The bytes are the same; the tool writes `volatile`, when nothing else is exact.
This comes from synthetic cases only.

### Floating point

An instruction of the 8087 is a `wait` and the instruction, with a fixup the linker's emulator
library turns into an interrupt: FIDRQQ, FIERQQ (an `es:` in it), FISRQQ and FJSRQQ (`ss:`),
FICRQQ and FJCRQQ (`cs:`), FIWRQQ (a `nop; wait` before the 8086 uses the result). Measured:
`-f87`, `-f-` and `-ff` give the same code and fixups as the default (only a record of the object
differs), `-f287` reads the comparison with `fnstsw ax`, and `-ff-` stores and loads again what a
cast rounds.

The lifter keeps the 8087's stack as it keeps the registers. A place of the frame that `fild` or
`fnstsw` use is TCC's own, not a variable. So is ten bytes stored as often as loaded, a number
that waits while a function is called; `long double x = f(a); g(b) + x` leaves the same, and is
tried when that is not exact.

- Type: from the operand's size. What the bytes do not say is written `double`: the result of a
  function, and an argument that takes eight bytes (four are a `float` of a prototype). `float x` of
  an old style definition shows, for the function begins by rounding it.
- Constants: a number that the 8087 reads from where the strings are, and nothing writes to,
  points to or indexes. Nor may it be a part of something: what comes before it, the numbers read
  by themselves apart, is no array or struct that is indexed or has its address taken, only a
  string that ends right there; and no variable comes after it. TCC keeps it in the smallest form
  that holds it, so 2.5 in eight bytes, or 1.0 in any, is a variable. The text is the shortest
  decimal that rounds to it, then longer ones, then with `f` or `L`; compiling says which one
  gives the bytes. Some cannot be had: a denormal (TCC reads 0), and most of the sums of constants
  that TCC works out in 64 bits, for it reads a long decimal some bits off. Then the function is
  not EXACT.
- Order: TCC loads what is more work first, and of two variables the smaller type. A double loaded
  before a float, or before an integer, was cast: `(float)d * f`. `d += e` and `d = d + e` differ
  only in a `wait` before the next instruction of the 8086, and are told apart by it.
- `x = d` with x an integer calls N_FTOL@; how much of DX:AX is used gives the type.

### Structure

`tools/shape.py`. The blocks, in the order they have in memory, become `if`/`else`, `while`, `do`,
`for`, `switch`, `break`, `continue` and early `return`s. TCC lays code out in source order, so
the order is evidence, not only the graph. `goto` is what is left when nothing fits.

What the graph does not tell, the code around a jump may:

- `jne T; jmp B` and a `while` after it. TCC starts a `while` with a jump to its test, and a test
  that goes there goes straight to it; the jump left is what comes first in the C. If it goes to the
  loop's test, the text is `if (c) while ... else B`; if elsewhere, `if (c) B; else while ...`.
  The lifter does the same for any test before the loop that jumps to the loop's test: the jump was
  to the `jmp` the loop starts with (jumpopt.c:147-149), the end of an `if` before the loop or the
  `||` of one around it. And a test of an `&&` or `||` that goes where the `jmp` after the last test
  goes is one of them.
- `jmp T` and after it a test that nothing reaches, one of whose ways is T: `1 || x` or `0 && x`.
  TCC decides the constant and writes the other test all the same (flowblk.c:212-216, :257-260).
  Which number but 0 it was the bytes do not tell: 1 is written. With `-O` the test is gone.
- TCC leaves out a `case` that only breaks. One that is there, with a jump alone or none, had a
  statement without code: `(void)0;`. If its jump goes to a tail, it is that tail, merged, and its
  place among the others is the jump's.
- `return 0;` at the end and another before it that did not become a jump there: the last is an arm
  of `return c ? -1 : 0;`. A constant stored from AX is an arm of `x = c ? 0 : 1;`.
- A jump into the middle of a later loop goes to the end of its body, which TCC merged with the end
  of what jumps: it is written again there. So is an early `return -1;`.
- Without `-O` TCC leaves each jump it writes, also to the next instruction: a `break`, `continue`
  or `return` of its own. Whose it is, is told by where it goes straight to, not by where it ends.
  A jump to the next instruction with `-O` is an else without
  code, `(void)0`.
- A way out of a function with a value that leaves in AX only what was there: `return;`.
- `if (c) S; else return;` against `if (!c) return; S`, with `-O`, and so with `break`, `continue` and
  `goto`. In the second TCC has a label before S and forgets there what the registers hold, also when
  the jump to it goes (jumpopt.c:273, peephole.c:142-143): S loads again what a register had. In the
  first S uses it. And a char is widened to be compared with 0 only by a `!` on it, so the test itself
  says which way round it was written; `a || c` with c widened is `!(!a && !c)`, and where nothing else
  fits, it is `!!c`. A load that nothing but a label asks for also tells where S ends. When only a
  `goto` explains the load, the search tries it.
- A then part whose last test goes past what follows has no else: `if (a) { ...; if (c) return; } S`. One
  that ends in a jump over a jump goes, if the test holds, somewhere else than past the else.
- With `-G` a `for` and a `while` are told apart by where the step stands and what the loop jumps to
  first; without `-G` they are the same code (stmtc.c:592-699).
- With `-O` two arms that both jump to what they share are two statements with one tail; the last arm
  of a `?:` falls into it. A test that no jump follows is `if (c) ;`.

A tail that TCC merged is written again where a jump shows there was one: a jump to the next
instruction (R-171), a jump over a jump (N-012), a jump to a jump. With `-y` or `-v` each source
line is a block of its own (N-015), which tells `if (c) return x; y;` from the same with `else`;
only then the search tries those forms.

### Types

`tools/cgen.py`. Every use of a place votes for a type (size, sign, pointer, index scale); the
votes are united over the function, and members of structs are named by offset. An extern is
declared with what the function shows of it, so another function may show another type.

In the frame only a char lies at an odd place. A word there is a member of the struct that begins
below it, and with `-a` so is what comes after a byte with a hole.

TCC's own places in the frame, the value of a switch that searches a table and the 8087's
scratch and spills, are entries of the outer scope made after its declarations (regvars.c:117,
switch.c:121, saveregs.c:388, :404): below the function's variables of ten bytes or less, above
those of its blocks and above every larger object (frame.c:68-103, cgdriver.c:59-60). A place of
ten bytes or less below one is therefore a block's variable, and is declared in the innermost
braces that hold its uses (`Gen.frame_blocks`). Its uses get an offset of their own for the
passes after that, so a block's variable has its own type; `Result.frame` shows it as `bp-4_1`.

An array that is indexed has more than one element: what is used right after its first is its own.
A local that is only set, or only read, and lies after one whose address is taken is a part of that
one, with all between them: who does the other half does it by the address.

With far data four bytes that are only copied and compared for equality may be a long or a far
pointer. If they are copied from or to a long, and nothing says pointer of either, they are a long.
TCC takes one for the other with a warning, but refuses `i = p = l` with an int i
(exprpars.c:936-941, :974-978).

The difference of two far pointers is the difference of their offsets: TCC makes both unsigned and
takes one from the other as longs (exprpars.c:1288-1295), which is `sub` and `sbb` with constant
zeros (cgoper.c:307-313). So the words taken there are the offsets of pointers, also in `p + i + 5 - q`,
where one of the words added is (`Gen.summands`). Where both halves of the result are used
`(long)u - v` of two unsigned leaves the same, and the search asks which it was.

The difference of two near pointers is that of the words, divided by the size of what they point
to (exprpars.c:1281-1297). `p - n` with a number is a pointer, and C does not divide those
(:1125, :504-515). So where a difference is divided and one side is known to be a pointer, the
other is a pointer to the same, also a variable that nothing else shows to be one, and the base in
`p + i - base` (`Gen.divided`). Where nothing is divided and the elements are of more than a byte,
the text takes bytes, `(int)p - n`: in `p - n` C would multiply n.
The same with a sum of two words that are both pointers, one variable having held several
things: `(int)p + (unsigned)q`.

`s + (p - q)`: where the difference is made first and s, loaded after it, is what it is added to, `p - q`
is a number, for of a pointer and an int TCC adds to the pointer. So p and q are both pointers or
neither.

What a sum of an address begins with says nothing: `(p + i)[j]` begins with p, but `q[n + i]` with n, for
the operand that needs more is made first (flowblk.c:528-588), and with q in a register the two are the
same code. The first reading takes p for an index; the other comes last, when no C was exact.

What `p++` adds is the size of one element, also where only its old value is used and nothing shows
what p points to (cgexpr.c:977-1015).

`i * 3 * u`: with operands of one type TCC moves the 3 to the end (constfld.c:340-343, :714-741).
If the 3 is multiplied first, `i * 3` was converted: i is an int and the other side is unsigned.
The same is true of `&`, `|` and `^`, and of `u + (i + 4)`.

### Writing C

`tools/cgen.py` too: declarations in an order that gives the frame and the registers, then the
text. A far pointer put together from a segment and an offset is written with `MK_FP`, as TC++
1.01's dos.h has it, `(void _seg *)(seg) + (void near *)(off)`: the C carries the macro. Whether
the offset is added inside it or to its result is seen in what is loaded first.

A variable of an inner block is declared with its value where only that gives the code. Before a
statement is compiled `++x` of a variable goes in front of all of it and `x++` after all of it
(constfld.c:91-132, called at stmtc.c:507 and :871); an initialiser does not go that way. So a
pointer that is stepped before what it pointed to is stored is `char c = *p++;` and not
`c = *p++;`, and a block begins there, in a register or in the frame (`Gen.begun`). With the pointer or
the index in SI, `long l = t[++n];` is told by `inc si; mov bx,si`.

A sum in an index is multiplied once by the size of the element; a product is not opened
(constfld.c:712-720). So `p[a + i]` is one product, two products added one by one are `(p + a)[i]`,
and a constant added after the product of `n - 1` is `p + (n - 1) + 2` or `(p + 2)[n - 1]`: `n - 1 + 2`
would be folded to `n + 1`. A constant past a pointer that is loaded is a displacement, `[bx-2]`,
only if it is the pointer's: `(p - 1)[i]`; `p[i - 1]` leaves a `dec` before the product. If every
index past the pointer has a constant of an element or more, it is read as an array in a struct,
`p->a_12[i]`. In an array with a name both are in its address, and the text is `t[i - 1]`; with an
unsigned index it is `(t - 1)[i]`, for there TCC takes the 1 from the index first. With elements of
a byte there is no product, and the order of the loads tells: the pointer first and each index added
to its register is `(p + i)[j]`, the sum of the indexes made first is `p[i + j]`.

Names: what has a name in the object is declared so that it gets that one. Measured on the
compiler, for functions and variables, `extern` or not, wherever `near`, `far` or `cdecl` stand: a
cdecl name is written as it is in the C, with an underscore before it unless `-u-` is given; a
pascal one in capitals, without. `-p` changes only which of the two a declaration without a
keyword is, not the underscore. So `_AB` in the object is `cdecl AB`, and under `-u-` `cdecl _AB`.
Under `-u-` a name all in capitals can be of either kind; it is read as pascal.

The other names are `a_30` (a member at 30h), `bss_10` (a static, by its place), and those of
the parameters and locals (Names of variables). A function of the same file
that is called gets an empty body "standing for the one in this file", since a near call to it
is compiled another way than one to an extern. With far code its address, `h(f)`, is `push cs` only
if no prototype of it was read before: then the whole file has `/* no prototype of f: its address
goes by push cs */` in the place of the prototype.

### Readable C

The search looks for the bytes with the forms that say most exactly what the code does. Once the
text is EXACT it is written again with those that read better, and compiled again: all of them; if
that is not EXACT, without the ones next to what differs; then by kinds and by halves, up to 6
compiles more or a tenth of the budget. What does not give the same bytes stays as it was, and the
last compile from nothing is of the text that is given. NEAR and INCOMPLETE texts are not touched:
the names of their structs are always `t1`, `t2`..., their own.

| written | in place of | when |
|---|---|---|
| `(x >> 16) & 0xFFFFUL`, `x = y & 0xFFFFUL`, `(int)x` | `((unsigned *)&x)[1]`... | the halves of a long; two parameters are one long when a half of it is masked with -1, as `& 0xFFFFL` does |
| `printf("%lu", total)`, `f(fd, buf)` | two halves; one long | two words of a call side by side in memory are one value if the function uses them as one elsewhere, two if it uses one of them alone |
| `f(char *, struct s1 *)` | `f(void *)` | all the calls in the function give that |
| `'A'` | `65` | below |
| `x & 0xFF`, `x &= ~8` | `x & 255`, `x & -9` | the constants of `&`, `\|` and `^` |
| `1 << n`, `p->x`, `a \|\| (b && c)` | casts of the count, `(*p).x`, no parentheses | |
| `if (c) x = a; else y = b;` | `c ? (x = a) : (y = b);` | |

**Letters.** A number is written as a character when it is compared with, stored in or taken from a
char, or an int that is copied from or to one, and all that variable meets in the function can be
written so, or is 0, -1, or the end of a line and the like. Nothing may count with it (`++`, `*`,
`<<`, `&`; adding or taking 32 is allowed), and what it meets has to look like text: two different
letters that are no round numbers (multiples of 10 or 16), or both `'0'` and `'9'`. For what a
pointer to characters points to, one letter or sign is enough, and so it is for a string: what
is given to the library as a `char *`. There 0 is `'\0'`. Otherwise it stays a number, since
kinds, counts and sizes are kept in chars too: a 38 given to a function that takes a char is not
written `'&'`. So some letters stay numbers; the other error would invent a meaning.

**One struct for the object.** Each function shows some members of a struct. When something in the
object ties two of them, they are written as one, with the members of both: a pointer that one
function gives to another as an argument, or gets from it; the same variable, or what it points to;
or two pointers into one segment, when what they show has a member in common and none against it.
What a function outside gives (`malloc`) ties nothing. `s1`, `s2`... are the object's; `t1`, `t2`...
are of that function alone.

A name has one definition, letter by letter the same in every text that has it, so that the
functions of a file can be put together one day. Each member is settled once, from what all the
functions see there (`Settle` in tools/cgen.py). A member that more functions see goes before one
that lies across it. It is unsigned if more of its uses tell that than signed; a pointer to a struct
of the object rather than `char *`; a pointer, unless more functions use it as a number; an array
where one function indexes it, up to the next member. A function that sees something else there
writes a cast at that place. If the bytes are not the same with that, the function uses a struct
of its own for it, `tN`. Each text still compiles alone, so it carries the whole of the structs it
looks into, with the members it does not use; of the ones it only has pointers to, just the name.
A name says only where the member is and its size.

**The library's headers.** `tools/headers.py` reads those of TC++ 1.01 (`TCC101_ROOT`/INCLUDE), in
the model of the object: prototypes, variables, structs and macros. A call of a cdecl function that
a header declares, and that the file does not define, is written with that prototype when all its
calls in the function give as many words as it takes and its result is used as one of that size.
What is given to it takes the type that it has there (`struct ffblk`, `union REGS`, `FILE *`), if
the members used are members of that struct, and the text has the `#include` and no declaration of
its own. A few macros are written back too, since nothing else gives them: `getc`, `putc`, `isdigit`
and its like, `abs`, `NULL`, `stdin`. A header is not included when it has a name of the object for
something else. Nor is DOS.H when the object's references to `__stklen` (one in each prologue, with
`-N`) are in no group: DOS.H declares it, and then they are in DGROUP. All of it proved by the same
compile. Without headers.py, or without an INCLUDE, every name is declared as before; and when a C
to compile has `#include` and there is no INCLUDE, the tool says so.

**One type for the object.** What each function shows of a parameter, a result or a variable that
others see too is put together (`agree` in tools/cgen.py), as for the members of structs: what is
given to it, what it does with it, and what a header says of where it goes. A function takes that
type where nothing it does is against it: a parameter that is only passed on is a `char *` if the
one that it goes to is. In the models with far data the same says whether two words are a far
pointer. A difference of two pointers tells that both are, and that what is left is a number.

**Names of variables.** The last pass (`Naming` in tools/cgen.py): when the text is settled, the
statements are walked once more for what is done with each parameter and local, and the C is
written again from the same tree with names for them. It is taken if it compiles to the same bytes.

| name | what is done with it |
|---|---|
| `i`, `j`, `k` | stepped in a loop, and an index or compared |
| `n`, `m` | counted down, or what a counter is compared with |
| `count` | stepped, and nothing else |
| `p`, `q`, `r` | a pointer, to a struct or one that walks |
| `s`, `t` | a pointer to chars that stays |
| `c` | a char, or what `getc` gives |
| `fp`; `fn` | a `FILE *`; a pointer to a function |
| `path`, `len`, `fd`, `src`, `mode`... | given to a parameter with that name in a header, or got from `strlen`, `open`... |
| `result`; `flag` | got from calls, or returned; only 0 and 1 |
| `buf`, `tab`, `rec`; `regs`, `ffblk`... | arrays and structs; the library's by their name |
| `x`, `y`, `z` | floating point |
| `a1`, `v1`... | nothing of that is seen: the parameter's number, the local's order |

The second of a kind is `len2`. None is a name of the object, of a header, or a keyword.
`Result.frame` says where each one is: `{"len": "bp-2", "i": "si", "s": "bp+4"}`, and
`"bp-4_1"` for a variable of an inner block that shares bp-4 with another's (the number is the
block's). With
`--old-names` (`cgen.BY_USE = False`) they are `arg_4`, `loc_2` and `si_`.

`x = x | y` stays on purpose: `x |= y` gives other bytes. A `goto` stays where no loop,
`switch` or `if` is known to give those jumps.

## Proof

The file is compiled with the function's options and both functions are compared by instruction:
the bytes, and each fixup by what it points to: by symbol and offset for externs, by segment and
offset for statics, by content for what the C does not name; an address that is only a segment
(`mov ax,seg _DATA`) by the segment's name. The text finally given is compiled
once more from nothing before it is called EXACT; where the last compile the search made was of
that very text with the same names, as it is after the names by use, that compile is the proof
and no other is made : the same text is the same object but for the time of the source
in a comment record (omfwrite.c:361-372), which is not compared.

The address of data is counted from its group and the address of a function from its segment. So,
outside the huge model, an address in the original that is in DGROUP is not matched by that of
something the C declares as a function, `extern int t();` for `extern int t[];`. The other way
round is let pass: objects made from a program have lost their groups.

The linker joins by name, so a name counts only if it is the original's in the object, letter by
letter: `REPORT` is not `_REPORT`, nor `_Report`. The same goes for the function's own public name.
Only a place without a name in the original (a static) may have one that the C gives it, for that
place alone: a name that two places would share, or that the original gives to something else,
stands for none.

A variable of the C, static or not, does not stand for a place that the object shows to be a string
(but under `-d`, where a variable can lie among them). And in the C of one function alone, a
variable that the C gives a place itself, `int n = 3;` and not `extern int n;`, has to hold the bytes
that the original has there.

The kind of a fixup has to be the same: a segment, an offset, both, or from its own place; and
under `-Y` the offset of a far function, which is not that of a variable or of a near function
(omfwrite.c:491-496). An object made from an EXE that names no group and marks no such offset is let
pass there.

What has no name in the C is a string, or the values an initialised local array or struct is copied
from. How many bytes of it count is read from the code, not from what the passes thought:

- Copied by TCC's helper, or read by its address: all the bytes the count in CX or the instruction
  says, zeros or not, and what each pointer among them points to.
- A constant of the 8087: its four, eight or ten bytes, and the original's place must be able to be
  one (Floating point): not a variable that has the same value today.
- A name that the C gives stands for its own object only. TCC puts the strings of a file after all
  its variables, in the order of the text, one after another; so from the end of the segment back,
  what is only pointed to, comes after a NUL and is text belongs to them. The same past a public
  anywhere: text after a NUL that is only pointed to. An address there is no part of the public
  before it, and a C that reaches it so, `&banner[17]` for `"C"`, is not exact.
- Only its address is taken: a string. All of the C's string has to be there, past a NUL inside it
  too. The original's place is refused if it has a public name, has no value in the file
  (`_BSS`), is written by its address anywhere in the object, or has something other than zeros
  after the string and before the next thing the object points to. So `""` does not pass for
  whatever begins with a 0. Nor may the C's string run past its first NUL over a place that
  something else points to: `"half\0q"` is not `"half"` beside another function's `"q"`. Under
  `-d`, where ends are shared, only a place that was there before it is refused.
- Each string of the text is in the data once, and one place of the code points to it. A text that
  something else points to, or into (`"AB"` without a NUL, then `"%d"`), is a variable.
- With `-d` TCC looks for each new string, NUL included, among the strings it has, not among the
  variables. It takes the first place where those bytes are, so the end of a longer one too
  (`"abc"`, then `"bc"` and `""`), in any function and in initialisers. Not the other way round:
  `"bc"`, then `"abc"`, are two. So a text is a variable if a later place has its end again, or if
  a function points into it before any points to it.

And all of it together, over the function: the places of the original and the unnamed data of the
compiled file have to correspond. One place is one place, two are two, what lies inside a string
lies as far inside it in both, two halves read one after the other are of one thing, and no
string comes before or around a variable of the C. Under `-d` one difference is allowed, if a
function before or an initialiser explains it: `"bc"`, `"abc"` are apart in the compiled file, and
one in the original where a function before had `"abc"`; or the other way round.

What the bytes cannot tell, and EXACT does not claim:

- a string from an unnamed static with the same contents, when nothing in the object writes to it by
  its address, and nothing else points to it (under `-d`, also when something does);
- under `-d`, a string from an unnamed static without a NUL and the string after it: `"Db"` and then
  `"b"` leave the same as `{ 'D' }` and `"b"`. Only the order tells them apart, when the
  end comes first: in a function before, or in this one;
- a constant from the next element of a table, `v[3]` after `v[2]`: it is given as a variable,
  `data_18`, so a true constant after a table that is indexed is one too. When TCC would load the
  constant in another order that is NEAR;
- of numbers: `2` from `2.0`, a cast that changes nothing (`(double)f`), the order of the operands
  of `+` and `*` when TCC changes it, a float constant from a static float with the same value
  that nothing writes to, `f()` that returns a float from one that returns a double;
- why a local is in the frame when a register is free: `volatile` stands for all the reasons, the
  elements of an `int p[2]` that only constants index among them;
- a step inside the value of a declaration, `int n = i += 2;`, from `i += 2; n = i;` where both give
  the same: the two statements are written;
- zeros after a string's NUL (`"ab"` and `"ab\0"`), and characters before the place pointed to
  (`"xab" + 1` for `"ab"`);
- where a public ends, when the object does not show it: a static after it is written as a member of
  it (`_BSS` shows nothing but reads and writes), and so is a string after a variable that ends
  with two letters and no NUL, which looks like `&title[6]` (after a static it is given as another
  static; under `-d`, so is the end of such a string); `&t[4]` of `int t[4]` against the next
  variable, when that has a name;
- which words of a call are one pointer (Calls), and whether two words loaded in DS and DX were;
- what an interrupt leaves for the caller: `_AX = 0; geninterrupt(0x33);` ends the same with
  `return _AX;`, and is written without;
- the initial values of the publics and statics the function uses: they are declared `extern`, and
  only which one it is gets compared.

### Strings that are a guess

`"\037\213"` is written for bytes that are not all letters when everything from there to the end of
the literals can be strings, and `"-"[0]` for a letter that is only read, with a NUL after it. A
static array with those bytes gives the same object, and so can an int or a long: the text is EXACT
and may not be the author's. One control letter and a NUL is left as `data_N`, for an int is as
likely.

## Search

Where bytes do not say which of several forms was written, the passes ask `choose(key, n,
address)`, whose first answer is what the evidence favours. Kinds: a variable's type and sign, a
scratch register read as a register variable, declaration order and which variables are `register`
(worth more than any number of uses, regvars.c:228-229), `if` or `?:`, the sense and the arms of
an `if`, `for` or `while`, the order of operands, a tail copied or not, where a value is assigned.

Which of two terms of an address is the pointer: with both in memory the one loaded first, but
in `p[i - 1]` with elements of a byte the second. Where the code does not tell, the configuration `near` 1 takes the other; `near` 2 does so everywhere.
So with `++p; *p` and `*++p` for a p in the frame, which are one code when nothing after them tells:
the first is written, and `inner` tries the other.

When the first C is not exact: other readings of the registers first, alone and in pairs (up to
a third of the budget), then from up to four of the texts one choice is changed at a time, those
nearest to the first difference first, keeping what brings it nearer. The budget is 400 compiles
a function (`--budget`); over 1,200 bytes it goes down as the length goes up, to a quarter at least,
because each try costs more.

What a function takes is also counted in steps of work, of the lifter and of the text (`lift.Work`),
and not in seconds, so that the result is the same on any machine: `decompile.WORK`, 67 million; the
most seen in a function of a program is 7.7 million. Past it the result is the best text until then, with the reason in the field `cut`, or
INCOMPLETE if there was none; `work` says how many it took. One reading is given up before that if
it copies 64 KB of code into the paths that share it (`lift.COPIES`) or has an expression of 8,192
operations (`lift.TREE`): no function has either.

A variable of an inner block is a reading of its own (`block`). TCC gives SI and DI first, and
then to each variable left a register that the code of its own scope leaves free (cgdriver.c:42-50,
regvars.c:157), so a block that calls nothing can keep one in DX, BX, CX or AX in a function that
could not; and two blocks that are not one inside the other can have the same register, SI and DI
too (regvars.c:66-100). `Lifter.scopes` finds where a scratch register keeps a value past a store
or a jump, `Lifter.webs` where SI or DI is set anew with nothing of its old value read after; in
those addresses the register is a variable with a name of its own, and cgen declares it in the
innermost braces that hold all its uses, or in braces of its own. These readings are tried after
the others and before the choices, with compiles of their own (an eighth of the budget, and a
quarter more for the choices if one of them is the nearest), so the rest of the search is what it
was without them. `Lifter.parts` cuts a scratch register's addresses where it is set anew and no
jump takes its value over, for two blocks beside each other; and a reading is tried only
if the nearest plain C differs at an instruction of one of its variables (`Decompiler.matters`). Two compiles
of the choices come before the first of these readings and, if it brings the C no nearer, as
many more as the other readings would take; the readings with only the variables that can
matter come last, for a function that nothing else made exact.

A value of DX, BX or CX in one stretch of code is a block's variable or the code's own, and
often nothing there tells which. So where these readings leave the C inexact, `nearer` goes on from
the plain text and from the nearest of them by one variable at a time, only at values where the C
differs: one more, two that follow one another as one, SI and DI by blocks, the function's
registers by blocks, one less; it keeps the first that brings the C nearer and goes on from
there, with an eighth of the budget on top of it. A value never read is joined to the one
before it. What it leaves is climbed first, after a few steps from every other start. Some
things are known before any compile: a value moved to another register and back is in a variable
(regalloc.c:144-160); a register loaded from a parameter before anything else is the function's
(frame.c:406-419); a part of SI or DI that is never read belongs to the part beside it, since a
variable named once gets no register (regvars.c:77, :169, :243). In the C, a block's variable whose
register the rest of its list uses has braces of its own (regvars.c:89-94), and those of one
block are declared so that of two used as often the one that chose first comes last: DI and
SI after the others, for they are given out first (regvars.c:169, codepass.c:130-137).

SI and DI can be a block's variable and the code's own in one function: the registers free for
the code are set again where each block begins and ends (regalloc.c:256-263, codepass.c:161-164),
and the lowest free one is taken where a base is needed while BX is busy (regalloc.c:664-685),
as for the offset of a far pointer in putc. `Lifter.lent` finds the parts of each kind, and the
reading is `scratch` for the register together with `block` for the parts that are a variable's.
It is tried only for a function that has both kinds.

Without `-O` a far `if (c)` jump straight to the top of a loop is a goto and not `continue`,
which goes to the place before the jump back (stmtc.c:586-594).

Blocks beside each other have the same bytes of the frame (frame.c:96-100), and a variable of
each is the same frame as one variable for all. They are other entries of TCC's table all the
same: each has its type, is counted alone for a register (regvars.c:155-180), and with `-O` two
ends are joined only where they name the same entry (crossjmp.c:82-84). The configuration
`fblock` reads a place that several arms of a statement each set first, or that statements of
one list set anew by `n = e;`, as a variable of each arm or part, with every smaller place below
it a block's too; a place between a block and the scope around it is that scope's. It is tried
once after the readings of the registers, with a compile of its own, and beside each reading of
the blocks' registers; it is lifted for itself, since cgen leaves its marks in a graph.

With `-O` the ends of the blocks that go on at one place are compared from the last operation
back, and what is the same operation on the same entries is kept once (crossjmp.c:76-90,
:109-151, :219-268). A joined end is copied
into the paths that reach it otherwise, and a whole statement that all end with is written once
after them. Three things the bytes tell are read first. Paths that reach a block alike,
each having made for itself what its first statement goes on with: the ends were the same
bytes and not the same entries, so that statement is each path's own, and where they use a
place of the frame `fblock` is tried straight after the first text. A variable of the frame
loaded again though the register holds it: the registers were forgotten there, at the block
the arms met in before their ends were joined (jumpopt.c:273, peephole.c:142-143), so the
statements before it are each arm's. And a for's third expression, whose steps are not taken
out of it as a statement's are (stmtc.c:565 against :507 and :871): the step before it goes
inside, `v = *++q`, where `mov bx,si` or a load left apart from the first expression's shows
that the step's value was used.

`sub r,K` on an int is written `x - 16U`: `x - K` stays a subtraction only where it is
unsigned (constfld.c:384-387).

A try that starts from what an earlier one started from, the same configuration, choices and
state of the graph, is not even written again: it has that one's result. A text compiled
before is not compiled again (the memo, by text). Nor is one that differs from
a text compiled before only in `int` for `void` as the type the function itself returns, where
no `return` has a value, the function's name comes once in the text and there is no `-v` or
`-P`: TCC reads that type at a `return` with a value, for the hidden parameter of a
struct, in the epilogue of a struct, a long, a far pointer or a floating value, and in the
debug records (stmtc.c:792-814, cdecl.c:373-376, frame.c:274-314). Such a try is given the
result of its twin and counts for the budget as if compiled, so the search goes the way it
would have gone; the compiles reported are those made.

Nor is a text compiled that differs from one compiled before, with the same names, only in an
`int` for an `unsigned` or the other way in declarations, where TCC cannot read the sign.
tools/kinds.py reads the C that cgen wrote the way TCC's C front end types it, with the
sign of every `int` and `unsigned` of a declaration left open, and marks the ones that reach
a place where TCC reads it: `/ % >>`, `< > <= >=`, a widening to long, far pointer or
floating, a test against zero of the flags an operator leaves, `x - K`, an index that is not
a name, `x op= y` with the greater kind on the right, a switch, a constant outside 0..32767
converted to the kind, a bit-field, and a cast that only one of the two texts would have
except where it is shown to make no difference (the list with TCC's lines is in kinds.py). `kinds.same(text, opts)` is the text with all the others
written `int`; two texts with one `same` give one object. It errs to one side: what it cannot
follow it takes for read, and a text it cannot parse, or with `-A`, `-P` or `-v`, has no
`same` and is compiled. Only `int` against `unsigned` is covered: not `char`, not `long`, not
a far pointer for a long, not a cast written in the body. Here too the try is given its
twin's result and counts for the budget.

A type of the library, as `FILE`, reaches a function also through what the object's other
functions agree on, with no name of the library used in it: the header that has the type is
included wherever the type is written, unless the object bars it. And a readable form that TCC cannot take is not compiled,
where that is sure from the text (`cgen.Gen.refusal`): a name of a type that only a
header gives in a text that includes no header with it; a name declared in the text that an
included header declares as another type (csymtab.c:71-76, typerec.c:388-460); `return
f(x);`, in a function that gives a value, of a library function that gives none
(stmtc.c:795-797, exprpars.c:984-986). It counts as the one compile that would have refused
it. The whole file has the headers its functions ask for, so that one too; and where only the
file's own declarations write such a type it is put together once more with the header
(`Whole.compose`; tests/decompile/said.c).

## The whole file

`decompile.whole(ob, opts, budget)`, or `--whole`: the functions of an object and its data in one C
file, compiled whole under the object's options and compared with the object, all of it. It is in
tools/whole.py, apart from cgen.py: it starts where that ends, from the pieces of functions already
exact (`Result.parts`: signature, body, the type each name has there), and knows nothing of code.
What `decompile.decompile()` gives does not change.

### Three results

- Of each function, `funcs`: EXACT, the same code and targets **in the whole file's object**; or
  NEAR or INCOMPLETE, and why.
- Of each thing in the data, `data`: SAME, MOVED (the same bytes, addresses and public name, at
  another place) or DIFFERS.
- Of the file, `verdict`:

| | |
|---|---|
| IDENTICAL | code, data, publics, externals and fixups are the same |
| FUNCTIONS | every function is exact, something else is not the same |
| JOINED | the same, and the object shows that it is of two source files or more |
| HOLES | every function is exact or not TCC's code (above), and no variable DIFFERS: all that TCC compiled is right |
| ASSEMBLER | no function is TCC's code |
| PARTIAL | some function is not exact, and nothing shows that it is not TCC's |

Left out of the comparison: the file's name, comments (the compiler's, dependencies, debug
records), line numbers, how the bytes are cut in records, the order of the external names, empty
segments, and a segment's class and alignment, which the options decide. Whether an address is one
in a group is compared, unless the original has none that is: a program that makes objects from an
EXE loses them.

The verdicts are in the text too, for scripts:

```
/* FILE T PARTIAL 6 of 7 functions */
/* DATA _DATA 28 DIFFERS */
/* ITEM _DATA 0x12 4 MOVED _x */
/* WHY ... */
/* FUNCTION _f 42 EXACT */
/* FUNCTION _g 107 NEAR: 4 of 107 bytes differ */
/* FILE T HOLES 6 of 7 functions, 1 hole */
/* HOLE _g: not C that TCC compiled: lodsb (at 4h) */
```

The holes are in `holes` too, {function: reasons}. With holes the bytes of the code are never the
same, so what else differs (the file's `diffs`) says little; the functions and the data are
compared one by one, as always. The verdict of a function that is a hole is still NEAR or
INCOMPLETE.

A function that is not exact by itself stays in its place as text, between `#if 0` and `#endif`,
with an extern prototype if something calls it. No bytes are given as code. In a far-code model a
near call to one of those (`push cs`) needs it in the file: such a caller is judged with a function
in its place that has nothing but a string, and `funcs` says so. The string is there because what
comes after those of the function left out must not come right after a variable; and under `-a`
that function is also tried one byte longer, for where a function begins decides the byte before
the table of its switch. The file given does not have it: it would link, and do nothing.

### Types

A variable that some functions see as char and others as unsigned char is what needs fewer casts:
one that only stores it sees either. So once the file is right, the type of most casts of each
variable is tried as its own, all at once, and stays where casts are fewer (`fewer_casts()`). A
table of pointers that no function tells the type of points to what is there.

Each variable has one type and each function one prototype: what tells most (a struct over an int, a
pointer to a struct over one to char) and most functions see. A function defined in the object has
the prototype of its definition. Each function is first compiled as the file has things. If that
gives other bytes, with a cast at every name it sees in another way; then those that are not needed
are taken out by halves. All functions go at once, so a file takes some ten compiles, not some for
each function. This always ends well, for in TCC a cast at a name leaves no trace (below).

A declaration that does not compile does not take the functions with it. It is put in another form:
a variable as bytes and addresses, then as bytes alone; an external as `extern char x[]`; a
prototype as `extern int f()`; a struct as so many bytes; at last it is left out. Then the search
begins again. `forms` says which, and the causes give the message and the line. A function that
cannot do without it is NEAR, "does not compile in the file"; the others are judged as always.

What nobody explains is an array of bytes, or of pointers where the object has addresses, marked
`/* type unknown */`. Statics are named by their place, `data_1c`, `bss_2`.

### How TCC lays out data

Found by compiling:

- `_DATA`: the variables with a value, in the order of their definitions, statics and publics alike;
  `int e = 0;` too. The values of a function's initialised arrays and statics go where the function
  is, so a variable after them is defined after that function.
- After all the variables come the strings and the constants of the 8087, in order of appearance,
  those of the initialisers included. `-d` keeps equal strings once.
- `_BSS`: first the statics inside functions, as they come. The rest at the end of the file, **in
  the order of TCC's table of names**, not of the declarations. So the name of a static decides its
  place, and since the name is ours, one is chosen that sorts right (`bss_2_gf`). The place in the
  table is R-042's, `(c[0] + 256*c[1] + 8*c[n-2] + 64*n) & 1023` over the first 32 letters; what
  has the same place is laid out as it is declared. The order that comes out is compiled and looked
  at, always.
- At an odd place of `_BSS`, or of `_DATA` with `-a`, there is only a char or an array of char.
- `__stklen` and `__brklvl`, which `-N` uses, are in a group only if the file declares them.
- Even places: with `-a` everything but char and arrays of char, and a struct is one byte longer if
  its size is odd. In `_BSS`, at the end of the file, also without `-a`.
- Far data: a segment for each variable, `T5_FAR`, `T6_FAR`... In far-code models the code's segment
  has the file's name, so the text is compiled under that name.
- `(*(T *)&x)`, `((T *)a)[i]` and `((R (*)(args))f)(...)` give the bytes of a name declared so. With
  more arguments than f was declared with, a pascal call pops the rest itself, whatever the cast
  says, unless it is written `(*(R (pascal *)(args))f)(...)`; under `-Y` that `*` gives a static
  function a name in the object, so it is only written where it is needed. Under `-p` a cast to a
  pointer to function has to say `pascal`.

### Names that are not the program's

An object made from an EXE calls its variables by their address, `_g_6BBA`, and with those names TCC
gives `_BSS` in another order. The publics of an object that TCC made are always in the order of
their places in the table; if those of an object are not, the names are not the program's, and new
ones are given: the old name and something more, `_g_751E_0a`, so that the address is still seen.

- As few publics as can be get one, then as few statics, then the shortest names: `_in_order()`
  finds the cheapest way, always the same one. Never a name of the library's, by its headers or by
  an underscore at the beginning.
- `Whole.names` has the map, {public: new name}, and `--names-out` writes it, `name new_name` a
  line. The text has a line `/* NAMES 40 of 108 publics have another name... */`.
- Other files use those variables, so a program takes two passes: `whole()` on each file, without
  names; `whole.join_names({file: map}, all the names of the program)` gives one map and what is
  wrong with it; `whole()` on each file again with `names=` that map, which is followed to the
  letter, for the externs too. `{}` means that no name may be changed.
- `join_names()` decides nothing: two new names for one variable, one for two, a new name that is
  another's already, one that is not the old one with something more or that is over 32 letters, are
  said and left out of the map. `whole()` does not take such a map (ValueError).
- The comparison reads the compiled object through the map and only through it: a new name stands
  for its variable, and a variable that keeps a name that the map changes is taken for another
  thing.

### Two source files in one object

Strings before variables need two groups of literals, which one C file cannot give. With a list of
strings (What it is given) the verdict is JOINED and says where another file begins: "at 0x12 of
_DATA or before, from _g on in the code". It is not split. The same if there is a byte between two
functions, which TCC never leaves. Without the list strings in the middle are static arrays, and one
file does give those: IDENTICAL, though the source was not so. If a function is not exact the
verdict is PARTIAL and the cause is said all the same.

### What an object does not tell

- The size of the last thing in `_BSS`, and of any whose end nothing marks: it goes as far as the
  next. Bytes at its end that nobody uses are given to it, not to another variable.
- The bounds inside a run of data without names: two variables may come out as one struct, or one as
  two.
- That a string in the middle is one (above).
- That a constant of the 8087 right after a table that is indexed is not the table's last element:
  `double t[3]` with `t[i] * 2.6`, and `double t[4]` with `t[i] * t[3]`, give the same object, all
  of it. It is written as a variable, `t[3]` or `data_82`, never guessed; `--constants` says it.
- Whether a static was inside a function.
- The names of statics; but with `-Y` TCC gives the name of a static function that is called before
  its definition, or whose address is taken. **Which** those are is compared (unless the original
  names none and has no groups either: made from an EXE); the names are not used.
- `__turboFloat`, an external that TCC adds when the address of a float is taken; it brings in the
  conversions of `scanf`. A function may show no float: `scanf("%f", &x)` alone. If the object has
  the external and the file would not, something of four or eight bytes of which only the address is
  seen is a float: one given together with a format that says so, or else the first that gives the
  external with every function still exact. That it is that one, and not another, only the format
  says. With nothing of the kind the verdict is FUNCTIONS.

## Results

EXACT functions, of objects that the compiler made from sources that are known:

| | options | functions | EXACT | bytes | in EXACT |
|---|---|---|---|---|---|
| a game | `-mc` and its files' own | 252 | 252 | 29,485 | 29,485 |
| TCC.EXE, eleven directories of `tc101/tcc/src` | `-mm` and its files' own | 285 | 266 | 43,094 | 35,693 |
| zlib 1.1.4 | `-ms` | 106 | 102 | 31,148 | 28,868 |
| zlib 1.1.4 | `-mc` | 106 | 103 | 41,789 | 36,237 |
| gzip 1.2.4a | `-ms` | 99 | 98 | 29,922 | 28,222 |
| gzip 1.2.4a | `-mc` | 99 | 98 | 33,599 | 31,743 |
| Lua, most of its files | `-mc` | 161 | 158 | 22,751 | 17,533 |
| Yacc, most of its files | `-mc` | 144 | 141 | 38,615 | 34,122 |

These programs were read while the decompiler was written, so the figures say which of their
functions it manages, not what it does on a program it has not seen. That was measured twice,
each time once, on functions kept apart until then: 133 of 168 of TCC.EXE (79%, 54% of the bytes),
and 76 of 91 of Borland's TCALC example (84%, 69% of the bytes).

A file whose functions are all exact by themselves comes out as one C file that compiles to the
same object. The large and the huge models have been tried less than the others. Most functions take a few
hundredths of a second, the longest some tens of seconds.

## The check (`make deccheck`)

tests/decompile/*.c (3000 functions), each under the options of its first line, must come back
EXACT, or what a line `/* near: f */` or `/* incomplete: f */` says, and twice the same. A line `/*
text f: x */` says what f's C must have in it, `/* emit: f */` which ones need `__emit__`, and no
other may; x can have the names by use or those by place. Then faults are planted in each exact C,
one at a time: a constant changed by one, a condition negated, an extern replaced by another of the
same declaration, every number of an initialiser, every string (first and last letter, one more,
one less, a NUL and more); and in the models with far code a call to another near function, one
parameter for another, and `near` taken from or given to the function and each one it calls. Each
name the object has is given another underscore, another case and the other calling convention, as
if the generator had taken it for the right one. Of what works on the machine: another interrupt,
register, port or bit of `_FLAGS`; an interrupt, `disable()`, `enable()` or `__emit__` left out,
one of the two for the other, `les` for `lds`. And each string is written as a place past the
public before it. Of numbers: the last bit of each constant, float for double and back, `<` for
`<=`, the two sides of `-` and `/`. The judge must call none of them exact.

With the 8087 the objects are damaged too, after the compiler: the right C against its own object
with each fixup of the emulator made another or left out, and one bit of each byte of each constant
changed, 3,630 in all.

The structs that the functions of a file share (`s1`, `s2`...) must have one definition in all their
texts, and all of them must compile in one file.

The judge is also tried alone, without the decompiler, under three option sets: on pairs of C
written by hand, right and wrong (`""` for a table that begins with 0, a string for a variable,
two strings exchanged, a near call for a far one, the wrong parameter, `_loadds` left out...), and
on each function of init.c as it is written, right and with each value and string wrong. init.c
has local arrays and structs that begin with zeros; copies are judged there even where the
decompiler does not manage the function. Other pairs have options of their own (`-p`, `-u-`,
`-mh`): the name of an extern, of a variable and of the function itself; one name for two statics,
or that of another variable for a static; another segment where the code has only a segment's
address.

A function that stands for one of the file must return near or far as that does, also where only its
address is used; and of a string of which one letter is read, all of it is compared.

With the judge as it was before the Proof section's rules, this check fails: 26 planted faults pass
as exact, and 189 of the 282 wrong texts given to the judge alone. With one that
took `X`, `_X` and capitals for the same: 1,409 of the 1,819 planted in names, and 10 of the
320 texts, nine for a name and one for a segment (in the huge model any segment whose name ends in
`_DATA` passed for the file's own).

Of a place past the end of a public, a judge without that rule calls six of its own pairs exact.
Of the pairs on how places lie together, eight pass with the judge before that rule. Five pairs
give a constant of the 8087 for a static that only its surroundings show to be one: its address is
taken (before or after, by code or by data), a public comes after it, it is in an array that the
code indexes. Without the rule on what can be a constant they pass, and nothing else fails.

Last, 400 small files made at random, the same ones each time: one to four variables, and calls
that are given strings and addresses of variables, under six option sets, two with `-d`. The C of
each has to be exact, and each argument is compared with the source the file was made from. What
the object does not show is counted apart, with a ceiling that is today's count: 53 with a string
after two letters, 9 with a static given as a string, 5 with one given as the beginning of a string
(`-d`). Before the rules above, 36 others were wrong and 3 not exact. `--random N` makes more:
with 30,000 none is wrong.

And 300 with one to three statements over variables of eleven types, with sums, casts, conversions
and comparisons, under the same option sets and some `-f287`. The C is worked out beside the
source, for six sets of values: none may give another result. Counted apart, with today's count as
ceiling: 101 with another cast, 66 with another order, 62 with another form (`d += e`, `2` for
`2.0`, a long as its two halves), 2 not exact. Of 3,000, 22 are not exact: a cast that leaves
nothing but another order, and integer forms (`b *= b` of a char).

Parts of tables: 15 functions that read by itself a number of an array or a struct that the rest
of the file writes, indexes or passes, under four option sets; none may be a constant in the C,
nor pass as one with the judge. And 200 files at random with one to three static tables: no
element is given as a constant; 195 constants come out as variables, and 7 functions are not exact
for that.

Joined objects: the test puts the code and the data of two compiled files in one object, and gives
the list of strings: eight by hand, with every string changed, without the list (where the C with
strings must not be exact), and with nine wrong offsets; and 200 pairs of the small files at random,
2,000 arguments compared with the sources: none wrong, none not exact.

Whole files: each file of tests/decompile must come back IDENTICAL if all its functions are exact
(whole*.c have the data for it), but for those that say what they lack, `/* whole: FUNCTIONS
externals */`; and each function has to have in the file the verdict it has alone. Then faults are
planted in the text, and none may pass as IDENTICAL: a number of an initialiser, two variables
with a value exchanged, a static made public and the other way round, two functions exchanged,
another type in a prototype, a string made the same as another, a `_BSS` array one element longer.
A text that compiles to the same records as the right one is no fault, and is not counted: 1,322
are. A wrong initialiser must leave every function exact and be seen in the data; a wrong string
must be seen in its function. The eight joined objects by hand must be told by that name.

Names by address: ten programs of two files made at random, their variables renamed `_g_XXXX`.
Each file must ask as few new names as another count says, the same twice, and be IDENTICAL; the
maps must join, and with the joined map both must be IDENTICAL again, with no old name left. Then
each name of a map is left out, exchanged with the next or made the same, given to `whole()` and to
the judge alone: 190 wrong maps, none may be IDENTICAL. Eight wrong maps for `join_names()`, a
public of the library's, and a name inside an address.

Also: a declaration of each kind in each file is made one that does not compile, until it is in
another form or left out, and the functions that do not name it must stay as exact as they were. No
function without `__emit__` in its source may be taken for assembler, nor the forms of TCC that come
nearest (NATIVE). And each function's text is the same from an Object of its own, and from one that
was asked for all the others first, in order and in reverse; and its verdict is the same in an
object without groups.

A list of constants (LISTED, 50 functions and texts): with it the function that has the constant is
EXACT and the one with a table's element is not, a constant of another value is not, and every kind
of wrong pair is left out with its notice and leaves the text as without it.

Compiles that are not made: 43 pairs of texts with an `int` for an `unsigned` (SIGNS),
under three sets of options. Where `kinds.same` calls the two one, TCC must make one object of
them; each place where TCC reads the sign is there once read, where the objects must differ
with `-O` and `kinds.same` must tell them apart, and once not; and no text with `-A`, `-P`,
`-v` or a `#define` is read. And 17 texts for `Gen.refusal`, refused and taken: it may say
so of none that TCC compiles. said.c has a type of the library on a variable of the file, on
an extern and on a function's parameter: its whole file must be IDENTICAL, and so it must be
with the header when no function asks for one.

Functions that have to end: seven kinds of long expression, and invented assembler where paths with
something else in a register go on at one chain of ifs. Twice the length may take five times the
work, no more. Assembler whose text doubles with each instruction has to end too. And objects where
the tools are made to fail on one function, or one has no `ret`: that one is INCOMPLETE and says
where, and the others and the whole file are as without it. An error of the tools' own in any
function of tests/decompile is a failure of the check, whatever the verdict.

## Limits

- Initialisers it does not write back, though it can judge them (tests/decompile/init.c): pointers
  to strings among other members.
- Nothing for: data reached through a DS changed inside a function (`_DS = x` itself is written),
  the segment of a function as a value, `_loadds` in the tiny model, `_saveregs`, inline assembly
  beyond the instructions listed above, `interrupt` functions. When the lifter stops there is no
  partial C.
- Floating point: constants no decimal gives, in the huge model what TCC itself gets wrong (it
  leaves stores out with `-O`, and adds a long double as a double), pascal functions called inside
  each other's arguments, a conversion of an integer with a variable of an inner block below it,
  and under `-ff-` an assignment used as a value.
- A pseudo-register set before a call, or never read: left out of the C, so NEAR.
- `lds` from a variable with an address, which `__emit__` does not give in an object that can be
  read; registers named in a function without an interrupt or a port (`x = _AX` alone); one that TCC
  spoils before it is read, `(_AL << 8) | _AH`: NEAR. `*p = _BX`, spoilt too, is recognised.
- Types that agree only in part: a member that some functions use as a number and others compare
  with a pointer stays a number, with casts; a function given as an int; what is returned by
  `return p += 3` with p far.
- An array in the frame that is used from an element below its first, `x[i - 1]`, when what lies
  there is another array, or a char that is used too; which of a parameter and a local gets CX when
  both could; `p += di` where the pointer's type is only seen elsewhere, which may give C that does
  not compile; a function near in a model where they are far, given as a pointer. NEAR, or
  INCOMPLETE with the compiler's message.
- A struct of four bytes given by value, taken for a long; a local set to the struct that a function
  returns; a struct in the structs of an array with `-a`: NEAR.
- Variables of inner blocks in the frame: blocks that are not one inside the other share their
  bytes (frame.c:68-103). Two variables there are one variable in the first text, which is the
  same frame, and a variable of each block only by the reading `fblock`, where arms or statements
  set the place anew ; blocks one after the other that begin otherwise stay
  one variable. A long over two ints, a struct over an array come out as one of them with casts,
  EXACT or NEAR. An array of char of an odd size in a block, used by constant indexes only, is
  often NEAR.
- `m & 0xFFFF | (long)c << 16` with `-O`; `c ? ++i : i` and `c ? ++i : --i` with i in a register;
  `(f(1), ++i)` as a value: NEAR.
- Arithmetic of huge pointers, `p + n` and `p - q`: TCC calls helpers of its own for it (N_PADD@,
  N_PSBP@...), which are not read. INCOMPLETE.
- `f(5 || g)` with `-O`: the test of g is gone, and the arm for 0 is left with nothing that goes
  there. NEAR.
- Weak: bit-fields with `-a`, or `s.b++` used as a value; the large model without `-Z`;
  code without `-O`; two values of comparisons that share a tail without `-G`; an
  extern far function called from a near-code model (its `push cs` is taken for an argument).
- Under `-u-`, a cdecl function whose name begins with no underscore is declared right but its
  arguments are read in pascal's order: NEAR when there are two or more.
- The options are the whole file's: a `#pragma option` in the middle is not found out.
- Structs are joined over one object, not over a program, and only where something ties them;
  prototypes are those that one function's calls show. A long set by its two constant halves in a
  function that shows nothing else of it stays as two members there.
- An array inside a struct is one only if a function indexes it (of those that share the struct);
  elsewhere it is a gap.
- The whole file: its types are of one object, not of a program. The order of `_BSS` cannot be
  given when statics of a function lie among them; of two files joined it is given with new names,
  which the files did not have. A static is never put
  inside the function that uses it. A place that a call and its function take in different ways gets
  a cast at the call, not a better prototype.
- A few forms look odd though proved: `(f(3), (void)0)` keeps two equal calls from being merged
  (RULES.md, N-018).
