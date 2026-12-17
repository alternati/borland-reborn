# How the port is checked

As in bc20/port ([its CHECKING.md](../../../bc20/port/docs/CHECKING.md)), function by
function: every translated function is replayed against calls recorded from Borland's
TCC.EXE running in the tracing emu2 (Exhume's `tools/emu2-trace`, built by
`sh ../../exhume/tools/setup-emu2-trace.sh`). The output-for-output check (bc20/port's
`nativetest.py`) comes with the native build.

## Recording and replaying calls

`tools/record.py` runs TCC.EXE over the corpus with the recorder on. For each call of a
chosen function it keeps the registers at entry and at return, every byte the call read
before writing it (with the value it had) and every byte it left written. Calls are found
by where their code came from in TCC.EXE (a file offset), so overlay functions are recorded
wherever they load. `build/replay` runs the translation from the same state and compares
the registers it returns and every byte of memory; bc20/port's CHECKING.md says what makes
the comparison exact, and all of it holds here unchanged (`replay/replay.c` is bc20/port's,
with TCC.EXE named in its messages).

A translated function may call one that is not translated: the recording carries the calls
the original made to such functions inside each call, and replay answers them in order,
checking each call's arguments and the memory it read. OBJ_PUT_WORD is checked this way:
its two calls of OBJ_PUT_BYTE are answered from the recording.

```sh
python3 tools/record.py --all --max 200         # 9 functions over 1759 compiles
make check
```

Measured on 12 cores: `record.py --all --max 200` for the 9 functions took 1 min 53 s
(21 min of CPU) over all 1759 compile steps of the corpus; replaying the 1600 recorded
calls takes 4 s (each call clears and compares the whole 1 MB address space). `make check` also runs `tools/aliascheck.py` and
`tools/segorder.py`; both find nothing in what is carried.

```
BYTE_POOL_LENGTH: 200 calls, 200 match
COMPARE_NAME: 200 calls, 200 match
FOLD_ADD_SIGNED: 200 calls, 200 match
INVERT_COMPARE_OP: 200 calls, 200 match
MIRROR_COMPARE_OP: 200 calls, 200 match
OBJ_PUT_WORD: 200 calls, 200 match (200 with calls to functions not yet translated)
POOL_FREE_ITEM: 200 calls, 200 match
STRING_LENGTH: 200 calls, 200 match
not reached by the corpus, so not checked: HIGH_BIT_INDEX
```

HIGH_BIT_INDEX is never run by the corpus (`../tcc/build-source/MODTRACE/coverage.tsv`: 0
of its 61 bytes). bc20/port checks such functions with calls it makes itself
(`tools/inject.py`), which is not carried yet.

## The corpus

The corpus is `../tcc`'s (`tools/modtest.py`: TCC.EXE's own sources, Borland's example
programs and class library, GCC and cfront test suites, the tests in
`../tcc/tests/modbuild`), 1759 compile steps where everything is installed. Each run gets
modtest's TURBOC.CFG (the include path) and the source as modtest compiles it (with its
context source in front, and its date pinned). TCC runs TASM for a source with inline
assembly and TLINK for a step that links, each in an emu2 process of its own that inherits
the recorder's settings; record.py reads only the records of the TCC processes it started,
since the others hold offsets of another program. The port has no tests of its own yet
(`tests/`, read when it exists, as in bc20/port).

## The check can fail

Each error below was planted in a carried function, the harness rebuilt and the function
replayed against its records, then the error removed (`make check` passes again):

| Function | Planted error | Replay |
|---|---|---|
| STRING_LENGTH | `return n - 1;` | 0 of 200 match: `AX is 0005, TCC.EXE left 0006` |
| STRING_LENGTH | count from 1 (`u16 n = 1;`) | 199 of 200 match: only the empty string differs (`AX is 397A, TCC.EXE left 0000`, a scan past the terminator into poison) |
| INVERT_COMPARE_OP | `INVERT_COMPARE_TABLE_AT(index + 1)` | 0 of 200: `AX is F4F4, TCC.EXE left 001F` (the byte after the table was never read: poison) |
| OBJ_PUT_WORD | `value >> 7` for the high byte | 36 of 200: `OBJ_PUT_WORD calls OBJ_PUT_BYTE with argument 1 = B, TCC.EXE passed 5` |
| POOL_FREE_ITEM | the free list head stored in word 2 | 0 of 200: `byte 123A8 is 00, TCC.EXE left 1E` |
| FOLD_ADD_SIGNED | `+ 1` | 0 of 200: `AX is 0006, TCC.EXE left 0005` |
| COMPARE_NAME | the difference in 16 bits instead of TCC's 8-bit `sub al` and `cbw` | 200 of 200 match |

The last is not caught: no recorded call compares two bytes that differ by more than 127,
where the two forms part. A check is as good as the calls the corpus makes; the translation
keeps the original's form anyway, as bc20/port does.

## Looking into a failing call

As in bc20/port: `REPLAY_ONLY=N build/replay NAME records/NAME.rec` replays only call N,
`REPLAY_TRACE=1` prints each stand-in call beside the one TCC.EXE made, `REPLAY_WATCH=ADDR`
prints a byte before each stand-in call, and `record.py NAMES --only TEST --out DIR
--per-run 100000 --max 100000` records one corpus test with every call kept.
