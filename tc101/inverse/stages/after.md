# From the bytes: what is known without a state, and what `-O` does after state B

`undo.py` is checked on the visible B. Who has only an object file has the code and its fixups. `fromcode.py` makes the
same listing from them: the frame from the prologue, a symbol from each fixup, `self` from a call without one.

**Without `-O` it is the visible B**, in all of 2000 generated functions. In one thing it need not be: a conditional
jump over a `jmp` whose target is far is written with the bytes of one far conditional jump (`SHRINK_JUMPS_AND_EMIT`), and
is read as one. `if (a) goto L;` over 130 bytes of code does it. It is another B and the same code.

**With `-O` it is not**: two passes work after B (`cgdriver.c:55-60`), `CROSS_JUMP_PASS` and then
`ELIMINATE_REDUNDANT_LOADS`. Neither changed the code in 971 of the 2000. (`path.c:n` is a line of `tc101/port/src/codegen`.)

## How many come out

`undocheck.py --code`: the state that `undo.py --code` gives makes TCC write the same code with the same fixups, and
`possible.py` accepts it. **It stops at a state that some C leads to; it is not a C program.**

| | first 1500 | other 500 |
|---|---|---|
| without `-O` | 1490, 99.3 % | 488, 97.6 % |
| with `-O` | 1078, 71.9 % | 331, 66.2 % |

Nothing of the two passes is undone. With `-O`, by what they did to the code:

| | functions | come out | functions | come out |
|---|---|---|---|---|
| neither did anything | 723 | 711 | 248 | 238 |
| loads only | 682 | 349 | 226 | 89 |
| tails only | 38 | 13 | 8 | 1 |
| both | 57 | 5 | 18 | 3 |

The same measure with a TCC in which a pass is turned off, for the code given and for the answers, says what
undoing that pass without a fault would bring at most:

| | first 1500 | other 500 |
|---|---|---|
| as TCC is | 71.9 % | 66.2 % |
| no `CROSS_JUMP_PASS` | 74.5 % | 68.8 % |
| no `ELIMINATE_REDUNDANT_LOADS` | 94.4 % | 91.6 % |
| neither | 98.9 % | 95.8 % |

So the loads come first, and they were also the last pass to work.

## `ELIMINATE_REDUNDANT_LOADS` (`peephole.c:135`)

**What it does.** It goes over the ops in the order of the code and keeps, for each register, one op: the variable or the constant
whose value the register holds, and when it got it. An op that loads a register with what it already holds gets no code
(`:174`, `:184`). A register gets its value from a load (`:177`) or from a store: after `mov [x], ax`, AX holds
`x` and nothing else (`:208`). It forgets

- everything at a block marked `CNF_REGS_UNKNOWN` (`:142`), which is one that some jump goes to, and at a call;
- a register that an instruction destroys (`:224`) or a move of the allocator's fills (`:157`);
- a variable that is stored to (its stamp, `:73`), and at a store through a pointer those that live in memory
  (`:75`); a `volatile` one always (`:77`).

It was also to take a register for a variable that is an operand, `cmp ax, 3` for `cmp [x], 3` (`:111`). It never does: it
gives the operand the operand's own register (`:117`), and that has none. The pass
marked 1438 operands in the 2000 functions, all of them without a register, and their code is as it was.

**Its trace.** 1583 loads gone in 983 functions; one in most, nine at most. The instruction is not there, and a register is read
after its value was used up: `inc ax; mov [x], ax; ...; mov [y], ax`. 1179 had been stored from that register and 403 loaded
into it. AX 1284 times, BX 233, DX 45, CX 20. 1325 stood in the same block as what gave the value; the others after a
conditional jump that was not taken. What it held is known, by doing the same sums on the code. A load that is still there
although the register holds the variable says something too: a jump comes to that place, or came and was taken out
(the mark of `jumps.md`, that B does not show).

**What stays ambiguous.**

- `x = e; y = x;` and `y = x = e;` give one code. Either will do when the value is used once, in the same expression.
  That is what `undo.py` reads now, and why it gets 438 of the 908 where only loads went.
- A variable that lives in AX, BX, CX or DX, and a value that was left there. The first is read across a statement
  too. `undo.py` tries it, finds that no choice of registers gives it, and stops: the commonest failure.
- Where between the two instructions the load stood. The front end's order leaves few places.
- Loads whose place in the code has another reason for being empty: `mov ax, si` after `mov si, ax`.

## `CROSS_JUMP_PASS` (`crossjmp.c:208`)

**What it does.** For each place it lists the blocks that go on there, by falling into it or by a `jmp`, empty blocks
skipped (`:219-246`, `:184`). It compares them two by two, backwards from the end (`SPLIT_COMMON_TAIL`, `:99`): two ops are the
same when the op, its flags, its register and its operands are (`:76`), and the moves the allocator put before them
too (`:123-144`). The equal tail stays in one, the one that falls or else the first, as a block of its own; the
other is cut and jumps to it. The new block is marked `CNF_REGS_UNKNOWN` (`:174`), so that no load is dropped across it. When
a block was emptied it all begins again (`:175`). With `-G` only a block that falls is compared (`:255`).

**Its trace.** 481 joins, but in 279 functions they changed no byte: the ops they shared give no code. The code is another in
121 functions, by up to 15 bytes less. What shows is a `jmp` into the middle of a straight run. A plain `if` with an
`else` and a `goto` show the same.

**What stays ambiguous.**

- Two copies, or one and a `goto`. When nothing is on its way at the join, either gives the code, and `undo.py`
  writes the `goto`: `k(a); return 0;` twice comes out like that.
- When something is on its way it can only be two copies: an argument pushed before the join and called
  after it (`if (a) k(1, a); else k(2, a);` shares `push ax; call; pop cx; pop cx`), or a value in a register.
  `undo.py` finds a push nobody takes, or a pop of something not saved.
- How long the copies were. It should not matter: if too much is copied TCC joins it again. This has not been tried.
- Which of the two was the one that stays: it is the one above the tail, without a jump.

The loads were dropped after the tails were joined, so they have to be put back first.
