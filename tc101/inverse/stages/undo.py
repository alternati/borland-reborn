"""Undoes the register stage, first half: from the instructions of a visible B (visible.py) to a
state A that gives them, inside a minimal C; with -O a state O.  registers.md says what is undone and why.

    python3 undo.py -ms < visible.txt         the C, a line "=== A", and the state A; -mm, -mc or -ml for -ms, and
                                              -O, -N, -G, -Z, -k-, -f87 and -f287 if wanted
    python3 undo.py --code -ms < code.txt     the same from the code text fromcode.py writes of an object file;
                                              TCC is then asked for that code, and not for that visible file

    source, state = undo(text)

It is given the visible file and nothing else.  It reads each block by running it with symbols:
a register holds the tree that made it, a memory operand or a tree is an operand of the next
instruction, and a tree nobody waits for is a statement.  Moves the allocator needed carry a
tree along; a register that no single expression explains is a variable's.  Then it makes the ops
again as the front end does (cgexpr.c, cgoper.c, cgcall.c, flowblk.c).

Which variables there are, in which blocks of the C and which are declared register comes from
choose.py: it does TCC's own sums until they give the registers seen.  Only then is TCC asked, once
for an answer and at most RUNS times.  (`path.c:n` is a line of tc101/port/src.)"""
import itertools
import re
import sys

import choose
import crossing
import fromcode
import jumps
import loads
import longs
import pairs
import reals
import repair
import stackcheck
import structs
import switches
import tails
import unused
import visible
import weights
from items import Jump, Node
from reals import Unread

WORD = {"ax": 0, "dx": 2, "bx": 4, "cx": 6, "si": 8, "di": 9}
BYTE = {"al": 0, "ah": 1, "dl": 2, "dh": 3, "bl": 4, "bh": 5, "cl": 6, "ch": 7}
AX, AH, DX, BX, CX, SI, DI = 0, 1, 2, 4, 6, 8, 9
NAME = {number: name for name, number in WORD.items()}
INVERSE = {2: 7, 7: 2, 3: 6, 6: 3, 4: 9, 9: 4, 5: 8, 8: 5, 10: 11, 11: 10}
JUMPS = {"jmp": 1, "jl": 2, "jg": 3, "jb": 4, "ja": 5, "jle": 6, "jge": 7, "jbe": 8, "jae": 9, "je": 10, "jne": 11, "case": 12}
CASE, DEFAULT = 12, 13                  # the jumps of a switch (switches.py)
ARRAY, FAR, LONG_KIND = 17, 15, 7        # type kinds
HELPED = {"lxmul": ("*", ""), "ldiv": ("/", ""), "ludiv": ("/", "unsigned "), "lmod": ("%", ""), "lumod": ("%", "unsigned "),
          "lxlsh": ("<<", ""), "lxrsh": (">>", ""), "lxursh": (">>", "unsigned ")}
FRAME, NO_REGISTER = 0x20000, 0x100      # FRAME + bp is the number of a place in the frame, as a register's
LOST = 0x1055                   # what a call destroys (cgcall.c:389)
REAL = 50                       # the top of the 8087's stack, as the register of an arm of ?:


class NoValue(Exception):
    """a return gives nothing: AX has something there, but it is no one value"""


class IsVariable(Exception):
    """a register's value is not one expression's: the register is a variable's, or one of others is"""
    def __init__(self, web, *others, order=False):
        self.web, self.others, self.order = web, others, order


class Turn:
    """an instruction where some register had to be a variable's: the webs it could be, and the one that was taken.
    order: it was the order of two operands that said so"""
    def __init__(self, key, webs, web, order):
        self.key, self.webs, self.web, self.order = key, webs, web, order
        self.block = web[0] if order else key[0]


# ---------------------------------------------------------------- the text
class Reg:
    def __init__(self, number, size):
        self.number, self.size, self.home = number, size, number & ~1 if number < 8 else number


class Mem:
    def __init__(self, registers, symbol, place, segment=None, upper=False):
        self.registers, self.symbol, self.place, self.segment = registers, symbol, place, segment
        self.upper = upper                          # the high word, alone, of the long that is there
        self.above = None                           # the segment of a far address, when it is a number

    def key(self):
        return (self.registers, self.symbol, self.place) + ((self.segment,) if self.segment else ()) + ("high",) * self.upper


NAMES = {0: "AX", 1: "AH", 2: "DX", 3: "DH", 4: "BX", 5: "BH", 6: "CX", 7: "CH", 8: "SI", 9: "DI", 11: "SP", 12: "ES", 13: "DS", 15: "SS"}


def as_text(line):
    """an instruction for a message"""
    def operand(one):
        if isinstance(one, Reg):
            return NAMES.get(one.number, "?").lower()
        if isinstance(one, Mem):
            inner = "+".join([*one.registers, *([str(one.symbol)] if one.symbol else [])]) + (f"{one.place:+d}" if one.place else "")
            return f"[{one.segment + ':' if one.segment else ''}{inner or 0}]"
        return str(one[1]) if isinstance(one, tuple) and len(one) > 1 else str(one)
    return f"{line.name}{'' if line.size == 'w' else '_' + line.size} {', '.join(map(operand, line.operands))}"


class Line:
    def __init__(self, name, operands):
        self.name, _, size = name.partition("_")
        self.size = size or "w"
        self.operands = operands
        self.repeat = 1
        self.extra, self.wide = set(), False        # pairs.py: registers it takes too; it changes the low word of a pair
        self.out = self.high = False                # it is of the high word
        self.near = False                           # the segment it stores was in no other register
        self.how, self.before, self.then, self.kind = {}, [], [], None      # longs.py
        self.value, self.default, self.temp, self.unsigned = 0, False, None, False      # switches.py
        self.aside, self.kept = False, set()    # the push of an address that comes back; who has a segment here (pairs.py)
        self.moved = False                          # see put_back
        self.late = False                           # a push of a far pointer that was made before its segment went
        self.data, self.struct = False, 0           # the push of an address in DS or SS; of a struct there, its bytes (structs.py)
        self.dropped = False                        # a load that is not in the code, but was before the passes
        self.valued = False                         # a load that is a part of the op before it (crossing.py)
        self.led = False                            # who went to this jump was led on (tails.py)
        self.number = None                          # which line of the listing it is
        self.ended = False                          # reals.py: a block ended after it
        self.real = self.wait = self.whole = None   # reals.py: it gives a floating value; FWAIT was after it; what is made floating

    @property
    def jump(self):
        return self.name in JUMPS

    def targets(self):
        """the blocks it goes to"""
        if self.name in ("jumptable", "scantable"):
            return [target for _, target in self.operands]
        return self.operands[:1] if self.jump or self.name == "loop" else []


def off_the_stack(line):
    """`pop cx`: what a call took"""
    return line.name == "pop" and isinstance(line.operands[0], Reg) and line.operands[0].home == CX


def read_operand(text):
    if text in WORD or text == "sp":
        return Reg(WORD.get(text, 11), "w")
    if text in BYTE:
        return Reg(BYTE[text], "b")
    if text in pairs.SEGMENTS:
        return Reg(pairs.SEGMENTS[text], "w")
    symbol = re.fullmatch(r"(offset )?(s\d+|self)([+-]\d+)?", text)
    if symbol:                                  # of an address, or of a call
        return ("offset" if symbol[1] else "symbol", symbol[2], int(symbol[3] or 0))
    if text[:4] == "seg ":                      # of a function (pairs.py)
        return ("seg", text[4:], 0)
    if text.endswith("@"):                      # what multiplies, divides and shifts longs
        return ("symbol", text, 0)
    if text.startswith("["):
        registers, symbol, place = [], None, 0
        segment, _, inner = text[1:-1].rpartition(":")
        for part in re.findall(r"[+-]?[^+\-]+", inner):
            bare = part.lstrip("+")
            if bare in WORD or bare == "bp":
                registers.append(bare)
            elif re.fullmatch(r"s\d+|self", bare):
                symbol = bare
            else:
                place += int(bare)
        return Mem(tuple(registers), symbol, place, segment or None)
    return int(text)


def passed_to(blocks, first, known):
    """the places of the parameters that a call to the function itself gives a long or a far pointer; and those of what is
    given, two words, to one that is known"""
    for block in blocks:
        for i, line in enumerate(block):
            if line.name not in ("call", "callf") or line.operands[0] != ("symbol", "self", 0):
                continue
            after, words = block[i + 1:], 0
            if after and after[0].name == "add" and getattr(after[0].operands[0], "number", None) == 11:
                words = after[0].operands[1] // 2
            else:
                words = sum(1 for _ in itertools.takewhile(off_the_stack, after[:2]))
            bp, inner = first, 0
            for one in reversed(block[:i]):             # the first one is pushed last
                if words <= 0:
                    break
                if one.name == "add" and getattr(one.operands[0], "number", None) == 11:
                    inner += one.operands[1] // 2
                elif one.name == "pop":
                    inner += 1
                elif one.name == "rpush":
                    size = reals.BYTES[one.size] // 2
                    if inner:
                        inner -= size
                    else:
                        bp, words = bp + 2 * size, words - size
                elif one.name == "push":
                    size = 2 if one.size == "d" else 1
                    if inner:
                        inner -= size
                        continue
                    if size == 2:
                        yield ("bp",), None, bp
                    elif bp in known and isinstance(one.operands[0], Mem):
                        yield one.operands[0].key()
                    bp, words = bp + 2 * size, words - size


def only_stepped(blocks):
    """the places in the frame where only p++ is seen, or that they are arguments, in a loop: with -G it counts three times
    (stmtc.c:66), and an int would be in SI or DI, one of which is free.  So it is a far pointer"""
    steps, others, pushed, once = set(), set(), set(), set()
    for b, block in enumerate(blocks):
        around = any(line.jump and line.operands[0] <= b <= c for c, other in enumerate(blocks[b:], b) for line in other[-1:])
        for i, line in enumerate(block):
            if line.name == "push" and line.size == "w" and i and block[i - 1].name == "push" and block[i - 1].size == "w":
                high, low = block[i - 1].operands[0], line.operands[0]
                if isinstance(high, Mem) and isinstance(low, Mem) and low.registers == ("bp",) and high.key() == (*low.key()[:2], low.place + 2):
                    once.update([(b, i - 1), (b, i)])
                    if around:
                        pushed.add(low.key())
        for i, line in enumerate(block):
            for n, operand in enumerate(line.operands):
                if isinstance(operand, Mem) and operand.registers == ("bp",) and (b, i) not in once:
                    tested = i + 1 < len(block) and block[i + 1].jump and block[i + 1].name != "jmp"      # of a pointer both words are
                    step = not n and not tested and line.size == "w" and (line.name in ("inc", "dec") or line.name in ("add", "sub") and isinstance(line.operands[1], int))
                    (steps if step and around else others).add(operand.key())
    return {key for key in (steps | pushed) - others if (key[0], key[1], key[2] + 2) not in others | steps | pushed}


def alone(blocks):
    """What the loads that the pass dropped say of the frame (REGISTER_HOLDS_VALUE, peephole.c:55).  (the places that kept their value
    through a store to where a pointer points: no array has them, and nobody has their address; the pairs of places of which one kept it
    through a store to the other: they are two variables)"""
    targets, whole, apart = {line.operands[0] for block in blocks for line in block if line.jump}, set(), set()

    def before(b, i):
        """the lines before that one, until somebody else comes there"""
        while True:
            for n in range(i - 1, -1, -1):
                yield blocks[b][n]
            if not b or b in targets or blocks[b - 1] and blocks[b - 1][-1].name in ("jmp", "jumptable", "scantable"):
                return
            b, i = b - 1, len(blocks[b - 1])

    for b, block in enumerate(blocks):
        for i, line in enumerate(block):
            if not line.dropped or not isinstance(line.operands[1], Mem):
                continue
            place, register, near, through = line.operands[1], line.operands[0], set(), False
            for other in before(b, i):
                if other.jump or other.name in ("cmp", "test", "push") or not other.operands or not isinstance(other.operands[0], Mem):
                    if other.name in ("call", "callf"):
                        break
                    if other.name == "mov" and isinstance(other.operands[0], Reg) and other.operands[0].home == register.home \
                            and isinstance(other.operands[1], Mem) and other.operands[1].key() == place.key():
                        whole |= {place.place} if through else set()
                        apart |= {(place.place, one) for one in near}
                        break
                    continue
                target = other.operands[0]
                if target.key() == place.key():
                    if other.name == "mov" and isinstance(other.operands[1], Reg) and other.operands[1].home == register.home:
                        whole |= {place.place} if through else set()
                        apart |= {(place.place, one) for one in near}
                    break
                if target.registers == ("bp",):
                    near.add(target.place)
                elif target.registers:
                    through = True
    return whole, apart


def read(text, optimized=False, ints=False, data=None, wide=None, least=1, other=False, fast=False, gives=False):
    """the frame and the blocks, each a list of Line; a jump's operand is a block's index.  ints: no two words are a long;
    data: the pointers to data are far, or None if they are as the code is (-ms and -ml)"""
    frame, blocks = {}, []
    dropped, led = ({number + 1 for number, line in enumerate(text.splitlines()) if line == one} for one in (loads.DROPPED, loads.LED))
    ended = {number for number, line in enumerate(text.splitlines()) if line == reals.ENDED}
    valued = {number - 1 for number, line in enumerate(text.splitlines()) if line == crossing.VALUE}
    lines = [line.split(";")[0].rstrip() for line in text.splitlines()]
    numbers = [number for number, line in enumerate(lines) if line]
    lines = [line for line in lines if line]
    if not lines or lines[0].split() != ["visible", "B", "version=1"]:
        raise Unread("this is no visible B")
    for number, line in zip(numbers[1:], lines[1:]):
        words = line.split(None, 1)
        if words[0] == "frame":
            frame = dict(word.split("=") for word in words[1].split())
        elif words[0] == "block":
            blocks.append([])
        else:
            operands = words[1].split(", ") if len(words) > 1 else []
            if words[0] in JUMPS or words[0] == "loop":
                operands = [int(operands[0]) - 1]
            elif words[0] in ("jumptable", "scantable"):
                operands = [(int(value), int(block) - 1) for value, block in (one.split(":") for one in operands)]
            else:
                operands = [read_operand(operand) for operand in operands]
            blocks[-1].append(Line(words[0], operands))
            blocks[-1][-1].number, blocks[-1][-1].dropped, blocks[-1][-1].valued = number, number in dropped, number in valued
            blocks[-1][-1].ended = number in ended
    if not blocks or blocks[-1]:                # who jumps to the last code does not return
        blocks.append([])
    for block, after in zip(blocks, blocks[1:]):
        if block and block[0].number in led and [line.name for line in after] == ["jmp"]:
            after[0].led = True
    blocks = reals.cut(blocks) if ended else blocks
    reals.prepare(blocks, Line, frame)
    frame["alone"], frame["apart"] = alone(blocks) if dropped else (set(), set())
    frame["code"] = frame.get("far") == "1"         # a function ends with RETF: -mm and -ml
    frame["large"] = frame["code"] if data is None else data    # nothing in the code says it for sure: -mc and -ml
    frame["first"] = 6 if frame["code"] else 4      # where the parameters start
    shapes = switches.Switches(blocks, Line, (AX, BX, CX), optimized, least)
    whole, frame["doubt"] = shapes.run(), shapes.doubt
    if whole is None:
        raise Unread("a table that no switch explains")
    blocks, frame["switched"] = whole
    frame["single"] = any(sum(line.name == "case" for line in blocks[b]) == 1 and [line.name for line in blocks[b + 1]] == ["jmp"] for b in range(len(blocks) - 1))
    if optimized:                               # the last return has lost its jump (jumpopt.c:184)
        frame["ends"] = len(blocks) > 1 and not (blocks[-2] and blocks[-2][-1].jump)
        if frame["ends"]:
            blocks[-2].append(Line("jmp", [len(blocks) - 1]))
            blocks[-2][-1].real = "return" if frame.get("real") else None
        joined = not ints and two_words(blocks)
        unfolded(blocks)
    respilled(blocks)
    copied = structs.run(blocks, Line, frame["large"])
    found = longs.Longs(blocks, Line, Reg)
    found.known |= copied
    if any(line.name == "rint" and line.size == "d" for block in blocks for line in block):
        found.known.add((("bp",), None, frame["scratch"][0]))
    carry = any(line.name in ("adc", "sbb", "rcl", "rcr") and not found.borrow(line)
                or line.name in ("call", "callf") and longs.helper(line.operands[0]) for block in blocks for line in block)
    if wide:                                    # what the calls to itself say
        found.known |= wide[0]
        found.gives = wide[1]
    found.gives = found.gives or gives
    if not ints:
        blocks = found.run()
    frame["gives"] = found.maybe                # nothing proves that it gives one
    frame["either"] = not carry and bool(found.known or found.dropped or optimized and joined)     # nothing proves that they are longs
    # the frame places of longs and of far pointers: their bytes
    frame["known"] = {place: 4 for registers, _, place in found.known if registers == ("bp",)}
    if frame["large"]:
        places, found = found.known | copied, pairs.Pairs(blocks, Line)
        found.known |= places
        if fast and "di" not in frame["saved"]:
            found.known |= only_stepped(blocks)
        blocks = found.run()
        frame["known"].update({place: 4 for registers, _, place in found.known if registers == ("bp",)})
    reals.join_ints(blocks, frame)
    if not wide and not ints:
        more = {place for place in passed_to(blocks, frame["first"], frame["known"]) if place[0] != ("bp",) or place[2] not in frame["known"]}
        gives = gives or any(line.name in ("call", "callf") and line.size == "d" and line.operands[0] == ("symbol", "self", 0)
                    for block in blocks for line in block)
        if more or gives and not any(line.name == "long" for block in blocks for line in block[-2:-1]):
            return read(text, optimized, ints, data, (more, gives), least, other, fast)
    high_words(blocks, frame["known"])
    if frame["switched"]:
        switches.long_selectors(blocks)
        for line in (line for block in blocks for line in block):
            if line.temp and line.size == "d":
                frame["known"].pop(line.temp[1], None)
    blocks = unused.put_in(blocks, lambda now, void=(): Webs(now, frame.get("ends"), optimized, void), Line, Reg(AX, "w"), optimized)
    if optimized:
        blocks, frame["hidden"] = split_tests(blocks)
        frame["back"] = set()
        while put_back(blocks, frame):          # one in another; each arm once, for one that is in a loop would go round for ever
            pass
        frame["led"] = out_of_loops(blocks) | {n for n, block in enumerate(blocks) if len(block) == 1 and block[0].led}
        frame["marked"] = mark(blocks)
    frame["point"] = "O" if optimized else "A"
    if optimized:                               # `if (x) f(); else g();` at the end is as `if (x) return f(); return g();`
        ways = Webs(blocks, frame["ends"]).ways_out()       # so is `return f();` at the end of one that gives a value as `f();`
        frame["part"] = "call" in ways and (None in ways or "value" in ways)
        frame["calls"] = frame["part"] and ("last" if other == "last" else (None in ways and "value" not in ways) != other)
    return frame, [join_repeats(block) for block in blocks]


def respilled(blocks):
    """p->next++ as an address, when SI and DI are variables: the old value is to be in BX, where the address of p is that
    the step needs.  So BX is saved, and the value makes room for it in another register (regalloc.c:140, :706).  It is read
    as if it had gone there at once"""
    for block in blocks:
        for i in range(len(block) - 4, -1, -1):
            save, load, move, back = block[i:i + 4]
            if [save.name, load.name, move.name, back.name] == ["push", "mov", "mov", "pop"] and all(
                    isinstance(line.operands[0], Reg) for line in (save, load, move, back)) and isinstance(load.operands[1], Mem):
                r = save.operands[0].number
                same = [load.operands[0].number, back.operands[0].number, getattr(move.operands[1], "number", None)] == [r] * 3
                if same and load.size + move.size == "ww" and r not in (SI, DI):
                    load.operands[0] = move.operands[0]
                    block[i:i + 4] = [load]


def two_words(blocks):
    """with -O `(unsigned long)h << 16 | l` has no op left: h | 0 is h and 0 | l is l (codepass.c:640), and the two words are only made, h first,
    and used as one long.  The 0 and both ops go back.  Is there any?  They may also be two ints: an int is returned, and DX has a variable"""
    joined = False
    for b, block in enumerate(blocks):
        for i in range(len(block) - 1, 0, -1):
            line = block[i]
            if line.name != "mov" or line.size != "w" or not isinstance(line.operands[0], Reg) or not isinstance(line.operands[1], (int, Mem, Reg)) \
                    or getattr(line.operands[1], "number", SI) not in (SI, DI):
                continue
            low = line.operands[0].number
            end = next((n for n in range(i + 1, len(block)) if not (block[n].size == "w" and block[n].name in IN_PLACE and low == getattr(
                block[n].operands[0], "number", None) and not any(isinstance(operand, Reg) and operand.number not in (SI, DI) for operand in block[n].operands[1:]))), len(block))
            high = pair_of(blocks, b, end, low)
            if high is None or high in (low, SI, DI) or end > i + 1 and CX in (low, high):
                continue
            start = next((n for n in range(i, 0, -1) if high in (getattr(one, "number", None) for one in block[n - 1].operands)
                          or block[n - 1].name in ("call", "callf", "cwd", "imul", "idiv", "div")), 0)
            made = block[start - 1] if start else None
            if made and made.name == "mov" and getattr(made.operands[1], "number", None) == high == AX and start > 1 and \
                    block[start - 2].name in ("call", "callf") and not longs.helper(block[start - 2].operands[0]):
                made = Line("mov", [made.operands[1], made.operands[0]])        # (x = g()) << 16 | x
            if made is None or made.size != "w" or made.name not in (*IN_PLACE, "mov") or getattr(made.operands[0], "number", None) != high \
                    or number_in(made) is not None or made.name == "mov" and not isinstance(made.operands[1], Mem) and getattr(made.operands[1], "number", 99) > DI \
                    or len(made.operands) > 1 and any(longs.above(made.operands[1], operand) for other in block[i:end] for operand in other.operands[1:]):
                continue
            if any(isinstance(other.operands[0], Mem) for other in block[start:i] if other.operands and other.name in (*IN_PLACE, "mov")):
                continue                                    # a store between the two: another statement, and h is a variable's
            joined = True
            r, q = line.operands[0], Reg(high, "w")         # the 0 was made before the address of l
            for other in block[start:i]:                    # which had that register later
                other.operands = [Reg(CX, "w") if getattr(operand, "number", None) == low else operand for operand in other.operands]
            if end == i + 1:
                block[i:end] = [Line("or", [r, line.operands[1]]), Line("or", [q, 0])]
                block.insert(start, Line("xor", [r, r]))
                continue
            for other in block[i:end]:                      # the low word was worked out, in any register that was free
                other.operands[0] = Reg(CX, "w")
            block[end:end] = [Line("or", [r, Reg(CX, "w")]), Line("or", [q, 0])]
            block.insert(start, Line("xor", [r, r]))
    return joined


IN_PLACE = ("add", "sub", "and", "or", "xor", "inc", "dec", "neg", "not", "shl", "shr", "sar")


def pair_of(blocks, b, i, low):
    """the register with the high word, if what comes at line i of block b takes the two as one long"""
    block = blocks[b]
    rest = [line for line in block[i:] if not (line.name in ("mov", "les") and isinstance(line.operands[0], Reg) and line.operands[0].number not in (AX, DX, low))]
    first, second = (rest + [None, None])[:2]
    if first is None or first.name == "jmp":                # return
        end = b + 1 if first is None else first.operands[0]
        return DX if low == AX and end == len(blocks) - 1 and not blocks[-1] and blocks[b][i - 1].operands[0].number == AX else None
    one, two = ([getattr(operand, "number", None) for operand in line.operands] if line else [] for line in (first, second))
    if first.size != "w" or second is None:
        return None
    if first.name == "mov" == second.name and second.size == "w" and one[1:] == [low] and longs.above(second.operands[0], first.operands[0]):
        return two[1]
    if first.name == "push" == second.name and second.size == "w" and two == [low]:
        return None if taken_back(block[next(n for n, line in enumerate(block) if line is second) + 1:]) else one[0]
    if first.name == "cmp" and second.jump:
        after = next((other for other in blocks[b + 1:] if len(other) > 1), None)
        if after and after[0].name == "cmp" and getattr(after[0].operands[0], "number", None) == low and longs.above(first.operands[1], after[0].operands[1]):
            return one[0]
    return None


def taken_back(rest):
    """what was pushed before these lines comes back to a register: an int that waited (regalloc.c:706), and no argument"""
    depth = 0
    for line in rest:
        if line.name == "push":
            depth += 1
        elif line.name == "pop":
            if not depth:
                return line.operands[0].number != CX            # POP CX is as short as ADD SP, 2
            depth -= 1
        elif line.name == "add" and getattr(line.operands[0], "number", None) == 11:
            depth -= line.operands[1] // 2
            if depth < 0:
                return False
    return False


def near_address(node):
    return node.kind == "ADDR" and node.size == "w" or of_address(node) or node.kind == "JOIN" and node.size == "w" and all(near_address(kid) for kid in node.kids)


def unfolded(blocks):
    """with -O the high word of `u | l`, 0 | h, is only h (codepass.c:640): the 0 and the op go back"""
    for block in blocks:
        for i in range(len(block) - 1, 0, -1):
            high, low = block[i - 1:i + 1]
            if low.name not in ("or", "xor") or high.name != "mov" or low.size + high.size != "ww":
                continue
            r = high.operands[0]
            if isinstance(r, Reg) and isinstance(low.operands[0], Reg) and longs.above(high.operands[1], low.operands[1]) \
                    and r.number not in (low.operands[0].number, SI, DI):
                block[i - 1:i + 1] = [low, Line(low.name, [*high.operands])]
                number = i > 1 and block[i - 2].name == "mov" and number_in(block[i - 2]) is not None
                block.insert(i - 1 - number, Line("xor", [r, r]))
            elif isinstance(r, Reg) and isinstance(low.operands[0], Reg) and longs.above(low.operands[1], high.operands[1]) \
                    and r.number not in (low.operands[0].number, SI, DI):
                block[i - 1:i] = [Line("xor", [r, r]), Line(low.name, [*high.operands])]      # h << 16 | l: here the low word is 0 | l
        for i in range(len(block) - 2, 0, -1):              # and 0 | 0 is 0
            load, high, low = block[i - 1:i + 2]
            if low.name in ("or", "xor") and high.name == "xor" and load.name in ("mov", "and") and high.size + low.size == "ww" \
                    and (load.size == "w" or getattr(load.operands[0], "number", 8) in (1, 3, 5, 7) and load.operands[1] == 0) \
                    and isinstance(high.operands[0], Reg) and isinstance(load.operands[0], Reg) and isinstance(low.operands[1], (int, Mem)) \
                    and high.operands[0].number not in (SI, DI) and high.operands[0].number == getattr(high.operands[1], "number", None) != load.operands[0].home \
                    and load.operands[0].home == getattr(low.operands[0], "number", None) \
                    and not (i + 2 < len(block) and block[i + 2].name == low.name and getattr(block[i + 2].operands[0], "number", None) == high.operands[0].number):
                block.insert(i + 2, Line(low.name, [high.operands[0], 0]))
        for i in range(len(block) - 1, 1, -1):              # 3 ^ u: both words of the 3, and that of u is 0
            high, load, low = block[i - 2:i + 1]
            if low.name in ("or", "xor") and load.name in ("mov", "xor") and low.size + load.size + high.size == "www" \
                    and number_in(high) is not None and number_in(load) is not None and isinstance(low.operands[0], Reg) \
                    and low.operands[0].number == load.operands[0].number != high.operands[0].number not in (SI, DI) \
                    and number_in(low) is None and not (i + 1 < len(block) and block[i + 1].name == low.name
                                                        and getattr(block[i + 1].operands[0], "number", None) == high.operands[0].number):
                block.insert(i + 1, Line(low.name, [high.operands[0], 0]))
        for i in range(len(block) - 2, 0, -1):              # l ^ u, and the high word is that of l
            line = block[i]
            if line.name in ("or", "xor") and line.size == "w" and isinstance(line.operands[0], Reg) and isinstance(line.operands[1], (int, Mem)):
                high = above_in(block[:i], line.operands[0].number)
                if high is not None and block[i + 1].name != line.name and wanted_in(block[i + 1:], high):
                    block.insert(i + 1, Line(line.name, [Reg(high, "w"), 0]))
        for i, line in enumerate(block):                    # 3 ^ l, and the high word is that of l
            if line.name in ("or", "xor") and line.size == "w" and all(isinstance(operand, Reg) for operand in line.operands) \
                    and line.operands[0].number != line.operands[1].number and above_in(block[:i], line.operands[0].number) is None \
                    and (constant_in(block[:i], line.operands[0].number) or wanted_in(block[i + 1:], above_in(block[:i], line.operands[1].number))) \
                    and above_in(block[:i], line.operands[1].number) is not None \
                    and not (block[i + 1].name == line.name if i + 1 < len(block) else False):
                line.size, line.how = "l", {0: 0}


def wanted_in(rest, register):
    """the register is read before it gets another value; at the end, what the function gives is"""
    if register is None:
        return False
    for line in rest:
        first = line.operands[0] if line.operands else None
        if line.name in ("call", "callf"):
            return register in (AX, DX) and longs.helper(first) in ("LMUL", "LSHL", "LSAR", "LSHR")
        if any(isinstance(operand, Reg) and operand.number == register for operand in line.operands[1:]):
            return line.name != "xor" or getattr(first, "number", None) != register
        if isinstance(first, Reg) and first.number == register:
            return line.name not in ("mov", "pop", "lea")
        if register == DX and line.name in ("cwd", "imul", "idiv", "div"):
            return line.name in ("idiv", "div")
        if line.name == "jmp":
            return register == DX
    return False


def number_in(line):
    """the number that the line gives to a register, or None"""
    if not line.operands or not isinstance(line.operands[0], Reg) or len(line.operands) < 2:
        return None
    if line.name == "xor" and getattr(line.operands[1], "number", None) == line.operands[0].number:
        return 0
    return line.operands[1] if line.name == "mov" and isinstance(line.operands[1], int) else None


def constant_in(before, register):
    """the register has a number"""
    for line in reversed(before):
        if line.operands and getattr(line.operands[0], "number", None) == register:
            return line.name == "mov" and isinstance(line.operands[1], int)
        if line.name in ("cwd", "call", "callf", "imul", "idiv", "div", "cbw") and register in (AX, DX) or line.name in ("call", "callf"):
            return False
    return False


def above_in(before, register):
    """the register with the high word of the long whose low one is in this one, or None; a variable in SI or DI is a word"""
    if register in (SI, DI):
        return None
    for n in range(len(before) - 1, -1, -1):
        line = before[n]
        if line.name == "cwd" and register == AX:
            return DX if not any(other.name in ("pop", "mov") and getattr(other.operands[0], "number", None) == DX for other in before[n:]) else None
        if line.operands and getattr(line.operands[0], "number", None) == register:
            if line.name == "mov" and isinstance(line.operands[1], Reg):
                return above_in(before[:n], line.operands[1].number)
            if line.name == "pop" and any(other.name == "pop" for other in before[max(0, n - 1):n]):
                return before[n - 1].operands[0].number
            for other in before[max(0, n - 1):n + 2]:
                if other is not line and other.operands and isinstance(other.operands[0], Reg) and other.size == "w" and (
                        line.name == other.name == "mov" and n and other is before[n - 1] and longs.above(other.operands[1], line.operands[1])
                        or (line.name, other.name) in (("add", "adc"), ("sub", "sbb"))):
                    return other.operands[0].number if other.operands[0].number not in (SI, DI) else None
            return None
        if line.name in ("call", "callf") and register == AX and longs.helper(line.operands[0]):
            return DX                                       # what multiplies, divides or shifts a long gives one (cgoper.c:182-250)
        if line.name in ("call", "callf") or line.name in ("imul", "idiv", "div", "cbw") and register in (AX, DX):
            return None
    return None


def high_words(blocks, known):
    """the high word of a long of the frame, read alone: l >> 16"""
    lines = [line for block in blocks for line in block]
    written = {line.operands[0].place for line in lines if line.name == "mov" and isinstance(line.operands[0], Mem)
               and line.operands[0].registers == ("bp",)}
    for line in lines:
        for n, operand in enumerate(line.operands):
            if isinstance(operand, Mem) and operand.registers == ("bp",) and operand.place - 2 in known \
                    and operand.place not in known and operand.place not in written:
                line.operands[n] = Mem(("bp",), None, operand.place - 2, upper=True)


# ---------------------------------------------------------------- what is in the frame and is no plain variable
def seen_in(blocks, frame):
    """the places of the frame whose address is used, by a lea or beside an index; those read or written; and how far
    these go beyond the variables, where only an a[2] of int a[2] is"""
    addressed, direct, beyond = set(), set(), 0
    for block in blocks:
        for line in block:
            for operand in line.operands:
                if isinstance(operand, Mem) and "bp" in operand.registers:
                    plain = operand.registers == ("bp",) and line.name != "lea"
                    (direct if plain else addressed).add(operand.place)
                    if plain and operand.place < frame["first"]:
                        beyond = max(beyond, operand.place + (reals.BYTES.get(line.size) or (1 if line.size == "b" else 2)))
    return addressed, direct, beyond


def small_parts(start, end, begins, direct, inside, bottom):
    """start..end as arrays of 10 bytes at most, the fewest, for TCC puts a larger one after all the rest (cgdriver.c:60).
    begins: where one has to begin; inside: where none can; bottom: where that larger one begins"""
    def good(low, high):
        if low in inside or any(low < place < high for place in begins):
            return False
        used = any(low < place < high for place in direct)
        return (used or low in direct or low in begins) and (high - low <= 10 or low in begins and (low == bottom or not used))

    ways = {start: ()}                          # up to each place, the parts
    for high in range(start + 2, end + 1, 2):
        found = [(*ways[low], (low, high)) for low in ways if good(low, high)]
        if found:
            ways[high] = min(found, key=len)
    return ways.get(end, ((start, end),))


def struct_sizes(blocks):
    """the places of the frame that are copied or passed as structs, and how many bytes they have"""
    out = {}
    for block in blocks:
        for i, line in enumerate(block):
            ends = structs.pushes(block, i, 2) if line.name == "copy" else [i] if line.struct else []
            for end in ends:
                where = block[end].operands[0]
                made = next((one for one in reversed(block[:end]) if one.operands and isinstance(where, Reg) and isinstance(one.operands[0], Reg)
                             and one.operands[0].home == where.home), None)
                if block[end].data and made and made.name == "lea" and made.operands[1].registers == ("bp",):
                    size = (line.struct or line.operands[0]) + 1 & ~1
                    out[made.operands[1].place] = max(size, out.get(made.operands[1].place, 0))
    return out


def reals_temps(frame):
    """(place, bytes) of what the 8087 has in the frame besides the variables: the temporary, and the values that wait"""
    return ([frame["scratch"]] if "scratch" in frame else []) + [(place, 10) for place in frame.get("spills", ())]


def above_holes(blocks, size, frame, addressed):
    """Bytes of the frame that no line reads or writes are of a struct or an array.  All those of more than 10 bytes go below the rest
    (cgdriver.c:60), and one array can be all of them, from the bottom up to above the highest hole.  That place, and the next ones"""
    used = {place + n for place in frame["known"] for n in range(4)}
    starts = set(frame["known"])
    for place, count in reals_temps(frame):
        starts.add(place)
        used.update(range(place, place + count))
    for block in blocks:
        for line in block:
            places = [operand.place for operand in line.operands if isinstance(operand, Mem) and operand.registers == ("bp",) and line.name != "lea"]
            if line.temp and line.temp[0] == "frame":   # what a switch looks for in a table
                places.append(line.temp[1])
            starts.update(places)
            used.update(place + n for place in places for n in range(reals.bytes_of(line.size)))
    top = 0
    while top > -size:
        low = top
        while low > -size and low - 1 not in used:
            low -= 1
        if top - low > 2 or top - low == 2 and low not in addressed:
            return [top - low > 2, top, *sorted(place for place in {*starts, *addressed, 0} if top < place <= 0)[:3]]
        top = low - 1
    return []


def layouts(blocks, size, frame):
    """the ways to divide the frame into objects, variables that are never in a register because their address is
    taken (codenode.c:105, the 4 of 34h) or because they are arrays (regvars.c:229); the plainest first.  Each is
    a list of (base, end); what is read or written in an object is a part of it, and the rest are variables"""
    addressed, direct, beyond = seen_in(blocks, frame)
    if size:                                    # a[i - 1] of the lowest array is below the frame
        addressed = {max(place, -size) for place in addressed}
    copied = struct_sizes(blocks)
    parameters = [(place & ~1, (place & ~1) + (4 if place & ~1 in frame["known"] else copied.get(place, 2))) for place in sorted({place & ~1 for place in addressed if place >= frame["first"]})]
    parameters = [(start, end) for start, end in parameters if not any(one < start < other for one, other in parameters)]
    # a long variable is never at an odd place (ASSIGN_LOCAL_OFFSETS, frame.c:93): that is a member of a struct, as in struct { char c; long l; }
    inner = sorted({*(place for place in addressed if place < 0), *(place for place in frame["known"] if place < 0 and place & 1)})
    between = sorted(place for place in frame["known"] if place < 0 and place not in inner)
    single = {place for place in frame["alone"] if place < 0 and place not in between
              and not any(start <= place < start + 2 for start in inner)}
    extent = {**dict.fromkeys(single, 2), **dict.fromkeys(between, 4)}
    extent.update({place: 1 for place in single if place & 1 or place + 1 in direct})
    between = sorted({*between, *single})
    out = [[(place, place + 1) for place in inner]] if not beyond else []
    below = [place for place in direct if inner and place < inner[0]]
    starts = sorted({place & ~1 for place in inner} | ({-size} if inner and not below else set()))
    if starts:                                  # up to the next one, all is of the array
        out.append([(start, min(place for place in [*starts, *between, beyond] if place > start)) for start in starts])
    if size and (inner or any(place < frame["first"] for place in direct)):     # all of it one array
        if not between:
            out.append([(-size, beyond)])
        else:                                   # or one before a far pointer, and another after it
            gaps = [(start, end) for start, end in zip([-size, *(place + extent[place] for place in between)], [*between, beyond]) if start < end]
            seen = [place for place in {*addressed, *direct} if place not in between]
            inside = {operand.place + n for block in blocks for line in block for operand in line.operands if isinstance(operand, Mem)
                      and operand.registers == ("bp",) and line.name != "lea" for n in range(1, reals.bytes_of(line.size))}
            gaps = [gap for gap in gaps if any(gap[0] <= place < gap[1] for place in seen)]
            out.append(gaps)
            out.append([part for gap in gaps for part in small_parts(*gap, {place & ~1 for place in inner}, direct, inside, -size)])
            if size > 4 * len(between):         # a struct, of which only the pointer is used
                gaps = [(start, end) for start, end in zip([-size, *(place + extent[place] for place in sorted(single))], [*sorted(single), beyond]) if start < end]
                out.append([gap for gap in gaps if any(gap[0] <= place < gap[1] for place in {*addressed, *direct})])
    seen = []
    halved = sorted({operand.place - n for block in blocks for line in block if line.size in ("w", "b") and line.name != "lea" for operand in line.operands
                     if isinstance(operand, Mem) and operand.registers == ("bp",) for n in (2, 3) if operand.place - n in frame["known"]})
    if single:
        out = [objects for objects in out if not any(start <= place < end for place in frame["alone"] for start, end in objects if place not in inner)] or out
    tops = above_holes(blocks, size, frame, addressed) if not beyond else []
    if tops:                                    # a struct of which only some members are used
        rest = lambda top: [(-size, top)] + [(place, place + 1) for place in inner if place >= top]
        sure, *tops = tops                      # two bytes may be an int that nobody uses
        out[0 if sure else 1:0 if sure else 1] = [rest(top) for top in tops[:1]] if sure or len(out) > 1 else []
        out[-1:-1] = [rest(top) for top in tops if rest(top) not in out]        # the last one is looked at with more care (answer)
    for one, other in frame["apart"]:
        cut = max(one, other)
        out = [[part for start, end in objects for part in ([(start, cut), (cut, end)] if start <= min(one, other) and cut < end else [(start, end)])]
               for objects in out]
    for objects in out:                         # what is where a far pointer is in another block of the C
        objects = objects + [(place, place + 1) for place in inner if not any(start <= place < end for start, end in objects)]
        if objects not in seen:
            seen.append(objects)
            yield objects + parameters
            if halved and len(seen) == 1:       # two ints that are also copied as one
                yield [part for part in objects + parameters if not any(start <= part[0] < start + 4 for start in halved)] + [(start, start + 4) for start in halved]


class Divided(list):
    extent = {}                                 # the bytes of each object, by its base


def divided(blocks, objects, size=0):
    """the blocks, with what is in an object as if it had a symbol: ("object", base)"""
    lowest = min((base for base, _ in objects if base < 0), default=0)
    lowest = lowest if lowest == -size else None

    def place_in(place):
        for base, end in objects:
            if base <= place < end or place < base == lowest:
                return ("object", base), place - base
        return None

    def changed(line, operand):
        if not isinstance(operand, Mem) or "bp" not in operand.registers:
            return operand
        found = place_in(operand.place)
        if not found:
            return operand
        if line.name == "lea" and operand.registers == ("bp",):
            return ("offset", *found)
        return Mem(tuple(r for r in operand.registers if r != "bp"), *found, operand.segment)

    out = Divided()
    out.extent = {base: end - base for base, end in objects}
    for block in blocks:
        out.append([])
        for line in block:
            new = Line(f"{line.name}_{line.size}", [changed(line, operand) for operand in line.operands])
            new.repeat, new.extra, new.wide, new.how, new.kind = line.repeat, line.extra, line.wide, line.how, line.kind
            new.value, new.default, new.temp, new.near = line.value, line.default, line.temp, line.near
            new.unsigned, new.aside, new.kept, new.late = line.unsigned, line.aside, line.kept, line.late
            new.number, new.data, new.struct, new.valued = line.number, line.data, line.struct, line.valued
            new.real, new.wait, new.whole, new.ended = line.real, line.wait, line.whole, line.ended
            out[-1].append(new)
    return out


def split_tests(blocks):
    """a comparison without its jump: that went to the next instruction and was taken out (jumpopt.c:184).  It is put
    back; (the blocks, those that end in such a jump)"""
    out, hidden, moved = [], set(), {}
    for n, block in enumerate(blocks):
        moved[n] = len(out)
        out.append([])
        for line, after in zip(block, [*block[1:], None]):
            out[-1].append(line)
            same = line.name == "or" and shown(line.operands[:1]) == shown(line.operands[1:]) == [AX]
            if (line.name in ("cmp", "test", "fcomp", "fcompp") or same) and not (after and after.jump and after.name != "jmp"):
                out[-1].append(Line("je", [None]))
                hidden.add(len(out) - 1)
                out.append([])
    for n, block in enumerate(out):
        if block and block[-1].jump:
            block[-1].operands = [n + 1 if n in hidden else moved[block[-1].operands[0]]]
    return out, hidden


def out_of_loops(blocks):
    """A loop ends, and what comes after it is only a jump: the tests that leave the loop went there, and OPTIMIZE_JUMPS
    led them on to where that jump goes (jumpopt.c:148).  They get the end of the loop back: it leads them on again.
    Gives those ends"""
    ends = set()

    def test(b):
        return blocks[b] and 1 < JUMPS.get(blocks[b][-1].name, 0) < CASE and blocks[b][-1]

    for last in range(len(blocks) - 1):
        back, after = test(last), blocks[last + 1]
        if not back or back.operands[0] > last or len(after) != 1 or after[0].name != "jmp" or after[0].default:
            continue
        for b in range(back.operands[0], last):
            if test(b) and test(b).operands[0] == after[0].operands[0] != last + 1:
                test(b).operands = [last + 1]
                ends.add(last + 1)
    return ends


def mark(blocks):
    """a block nobody jumps to, after one without a jump: a jump came to it and was taken out (loads.py).  `goto L; L:`"""
    targets = {block[-1].operands[0] for block in blocks if block and block[-1].jump}
    out = {n for n in range(1, len(blocks)) if n not in targets and not (blocks[n - 1] and blocks[n - 1][-1].jump)}
    for n in out:
        blocks[n - 1].append(Line("jmp", [n]))
    return out


def put_back(blocks, frame):
    """a ?: with code of another place between its two arms: the end of an if whose else leaves was moved to the
    jump of the first part (MOVE_TARGET_AFTER_JUMP, jumpopt.c:64), with all up to the first jmp.  The code goes
    back to before that end: `goto K; ... K:`.  True when one was"""
    webs, count = Webs(blocks, frame["ends"]), len(blocks)
    kind = [JUMPS[block[-1].name] if block and block[-1].jump else 0 for block in blocks]
    target = [block[-1].operands[0] if block and block[-1].jump else None for block in blocks]
    for arm in range(1, count):
        join = target[arm]
        test = arm - 1
        while test >= 0 and kind[test] < 2 and kind[test] != 1:
            test -= 1
        if kind[arm] != 1 or test < 0 or kind[test] < 2 or blocks[arm][-1].moved:
            continue
        other = target[test]
        if not arm + 1 < other < join or kind[other - 1] != 1:
            continue
        if not any(use[2] == AX and use[0] >= join and any(d[0] == arm for d in defs)
                   and any(other <= d[0] < join for d in defs) for use, defs in webs.use.items()):
            continue
        whole = {*range(arm + 1), *range(other, join)}
        place = boundary(blocks, webs, kind, target, test, whole)
        if place is None:
            continue
        b, i = place
        blocks[arm][-1].moved = True
        head = [*range(b), "goto", *range(arm + 1, other), "end", *range(b + 1, arm + 1), *range(other, count)]
        new = {old: n for n, old in enumerate(head)}
        new[b] = new["goto"]                    # who jumped to block b goes on doing it
        parts = {"goto": blocks[b][:i] + [Line("jmp", [None])], "end": blocks[b][i:]}
        parts["goto"][-1].moved = True
        out = [parts.get(old) if isinstance(old, str) else blocks[old] for old in head]
        for block in out:
            if block and block[-1].jump:
                to = block[-1].operands[0]
                block[-1].operands = [new["end"] if to is None else new[to]]
        hidden = {new["end"] if n == b else new[n] for n in frame["hidden"]}
        frame["back"] = {new["end"] if n == b else new[n] for n in frame["back"]} | {new["end"]}
        frame["hidden"], blocks[:] = hidden, out
        return True
    return False


def boundary(blocks, webs, kind, target, test, whole):
    """the last place before the jump of block test where a statement can start: no value waits there, and no jump
    passes over it to another block of the ?: (whole)"""
    first = test                                # back to where another jump comes to
    while first > 0 and kind[first - 1] != 1 and first not in target:
        first -= 1
    depth, waits = 0, {}
    for b in range(first, test + 1):
        for i, line in enumerate(blocks[b]):
            waits[b, i] = depth
            if line.name in ("push", "pop"):
                depth += 1 if line.name == "push" else -1
            elif line.name == "add" and isinstance(line.operands[0], Reg) and line.operands[0].number == 11:
                depth -= line.operands[1] // 2
    for b in range(test, first - 1, -1):
        for i in range(len(blocks[b]) - 1 - (kind[b] > 0), -1, -1):
            crossed = any(use[2] in (AX, DX, BX, CX) and (b, i) <= use[:2] and any((first, 0) <= d[:2] < (b, i) for d in defs)
                          for use, defs in webs.use.items())
            inside = any(kind[n] > 1 and target[n] > b and target[n] in whole for n in range(first, b))
            if not crossed and not inside and not waits[b, i]:
                return b, i
    return None


def join_repeats(block):
    """a shift by 2 or 3 is that many shifts by 1 (emitinsn.c), and adding 2 to a word register two INCs"""
    out = []
    for line in block:
        last = out[-1] if out else None
        limit = {"shl": 3, "shr": 3, "sar": 3, "inc": 2, "dec": 2}.get(line.name, 0) if line.size != "l" else 0
        if limit and line.name in ("inc", "dec") and not (isinstance(line.operands[0], Reg) and line.size == "w"):
            limit = 0
        if line.name in ("shl", "shr", "sar") and line.operands[1] != 1:
            limit = 0
        if (limit and last and last.name == line.name and last.size == line.size and last.repeat < limit
                and shown(last.operands) == shown(line.operands)):
            last.repeat += 1
        else:
            out.append(line)
    return out


def shown_in(line):
    """the names of the registers of a line"""
    for operand in line.operands:
        if isinstance(operand, Reg):
            yield NAME.get(operand.home)
        elif isinstance(operand, Mem):
            yield from operand.registers
    yield from (NAME.get(home) for home in line.extra or ())    # the high word of a long


def shown(operands):
    return [o.number if isinstance(o, Reg) else o.key() if isinstance(o, Mem) else (o,) for o in operands]


# ---------------------------------------------------------------- which definitions reach which uses
def effects(line, returns):
    """the registers a line reads, writes and destroys"""
    name, operands = line.name, line.operands
    uses, defs, lost = set(), set(), set(line.extra)
    for n, operand in enumerate(operands):
        if isinstance(operand, Mem):
            uses |= {WORD[r] for r in operand.registers if r != "bp"}
            if operand.registers == ("bp",):
                if n == 0 and name not in ("cmp", "test", "push", "switch", "imul", "idiv", "div", "call", "callf", "rint", *reals.READS):
                    defs.add(FRAME + operand.place)
                if n or name not in ("mov", *reals.WRITES):
                    uses.add(FRAME + operand.place)
    regs = [operand.home if isinstance(operand, Reg) and operand.number < 10 else None for operand in operands]
    same = len(operands) == 2 and isinstance(operands[0], Reg) and isinstance(operands[1], Reg) \
        and operands[0].number == operands[1].number
    if name == "mov" and isinstance(operands[0], Reg) and operands[0].size == "b" and operands[0].number & 1:
        uses.add(regs[0])                       # the high byte cleared: the low one stays
        defs.add(regs[0])
    elif name in ("mov", "lea"):
        if regs[0] is not None:
            defs.add(regs[0])
        if len(regs) > 1 and regs[1] is not None:
            uses.add(regs[1])
    elif name == "xor" and same:
        defs.add(regs[0])
    elif name in ("cmp", "test", "push", "null", "switch", "unused", "rint"):
        uses |= {r for r in regs if r is not None}
    elif name == "pop":
        defs.add(regs[0])
    elif name == "xchg":
        uses |= set(regs)
        defs |= set(regs)
    elif name == "cbw":
        uses.add(AX), defs.add(AX)
    elif name == "cwd" and line.size == "l":
        uses.add(AX), defs.add(AX), lost.add(DX)
    elif name == "cwd":
        uses.add(AX), defs.add(DX)
    elif name == "copy":
        lost.add(CX)
    elif name == "helper":
        uses |= set(regs)
        defs.add(AX)
        lost |= {DX, BX, CX}
    elif name in ("upper", "long"):
        uses.add(regs[1]), defs.add(regs[0])
    elif name in ("idiv", "div", "imul"):
        uses |= {r for r in regs if r is not None} | {AX}
        defs.add(AX)
        if line.size == "w":
            if name != "imul":
                uses.add(DX), defs.add(DX)
            else:
                lost.add(DX)
    elif name in ("call", "callf"):
        uses |= {r for r in regs if r is not None}      # through a pointer
        (lost if line.real else defs).add(AX)
        lost |= {DX, BX, CX}
    elif line.jump:
        if returns:                             # a return: AX goes out
            uses.add(AX)
    else:
        uses |= {r for r in regs if r is not None}
        if regs and regs[0] is not None:
            defs.add(regs[0])
    return uses, defs, lost


class Highs(dict):
    """the op with the low word of a pair -> that with the high one"""
    def __init__(self, writer):
        super().__init__()
        self.writer = writer

    def __missing__(self, op):
        name = next((name for name, code in self.writer.code.items() if code == self.writer.ops[op].code), "?") if op else "nothing"
        raise Unread(f"one word where a pair goes: {name}, op {op} of the state, was made alone, and what takes it expected a high word too")


class Webs:
    """definitions of a register that share a use, joined: what could be one variable"""
    def __init__(self, blocks, ends=False, moved=True, void=(), calls=False):
        self.void, self.calls = void, calls     # returns without a value; are the calls before a return statements? or only the "last" one
        self.blocks, self.ends, self.moved = blocks, ends, moved
        self.parent = {}
        points = [(b, i) for b, block in enumerate(blocks) for i in range(len(block))]
        following = {}
        for b, block in enumerate(blocks):
            last = block[-1] if block else None
            following[b] = [last.operands[0]] if last and last.jump else []
            if not (last and last.name == "jmp") and b + 1 < len(blocks):
                following[b].append(b + 1)
        self.following = following
        self.made = self.always_made()
        self.effects = {(b, i): effects(blocks[b][i], self.returns(b, i)) for b, i in points}
        into = {b: {} for b in range(len(blocks))}
        work = list(range(len(blocks)))
        self.use, self.out = {}, {}         # (block, line, register) -> definitions; block -> the same at its end
        while work:
            b = work.pop(0)
            now = {r: set(d) for r, d in into[b].items()}
            for i in range(len(blocks[b])):
                uses, defs, lost = self.effects[b, i]
                for r in uses:
                    self.use[b, i, r] = set(now.get(r, ()))
                for r in lost:
                    now[r] = set()
                for r in defs:
                    now[r] = {(b, i, r)}
            self.out[b] = now
            for c in following[b]:
                for r, d in now.items():
                    if not d <= into[c].setdefault(r, set()):
                        into[c][r] |= d
                        if c not in work:
                            work.append(c)
        self.into = into
        for (b, i, r), reaching in self.use.items():
            for d in reaching:
                self.join((b, i, r, "use"), d)
        for (b, i), (uses, defs, lost) in self.effects.items():
            line = blocks[b][i]
            if line.name in ("mov", "cbw", "cwd", "xchg", "call", "callf", "pop", "idiv", "div", "imul", "lea", "long", "upper", "helper"):
                continue                        # a new value, not the old one changed
            for r in uses & defs:
                first = line.operands[0]
                if isinstance(first, Reg) and first.home == r or r > NO_REGISTER:
                    self.join((b, i, r, "use"), (b, i, r))
        uses_of = {}
        for (b, i, r), reaching in self.use.items():
            for d in reaching:
                uses_of.setdefault(d, []).append((b, i))
        self.uses_of = uses_of
        self.living = self.odd = None

        self.starts = [0, *itertools.accumulate(map(len, blocks))]      # the lines before each block
        self.firsts = {}

    def first_block(self, web):
        """the first block where a web is"""
        if not self.firsts:
            for (b, i), (uses, defs, _) in self.effects.items():
                for one in [self.of_use(b, i, r) for r in uses] + [self.of_def(b, i, r) for r in defs]:
                    self.firsts[one] = min(b, self.firsts.get(one, b))
        return self.firsts.get(web, 0)

    def alive(self):
        """(block, web): the web has a value there that is still to be read"""
        if self.living is None:
            self.living = list(self.alive_now())
        return self.living

    def alive_now(self):
        reads, live = {}, {b: set() for b in range(len(self.blocks))}
        for b, block in enumerate(self.blocks):
            reads[b], gone = set(), set()
            for i in range(len(block)):
                uses, defs, lost = self.effects[b, i]
                reads[b] |= uses - gone
                gone |= defs | lost
            live[b] = set(reads[b])
        writes = {b: {r for i in range(len(block)) for r in self.effects[b, i][1] | self.effects[b, i][2]}
                  for b, block in enumerate(self.blocks)}
        changed = True
        while changed:
            changed = False
            for b in reversed(range(len(self.blocks))):
                new = {r for c in self.following[b] for r in live[c]} - writes[b] - live[b]
                if new:
                    live[b] |= new
                    changed = True
        for b in live:
            for r in live[b]:
                for d in self.into[b].get(r, ()):
                    yield b, self.find(d)

    def always_made(self):
        """the blocks at whose end AX has been given a value, whatever way the function took to them"""
        gives = [any(AX in effects(line, False)[1] for line in block) for block in self.blocks]
        before = {b: [] for b in self.following}
        for b, targets in self.following.items():
            for c in targets:
                before[c].append(b)
        switch = {b for b, block in enumerate(self.blocks) if block and (block[-1].name == "case" or block[-1].default)}
        made, changed = set(before), True       # after a switch AX has nothing
        while changed:
            gone = {b for b in made if not gives[b] and (b == 0 or not all(c in made - switch for c in before[b]))}
            made, changed = made - gone, bool(gone)
        return made

    def returns(self, b, i):
        """a return, that may have a value: not if some way to it gives AX none, and it is then the jump over an
        else.  The end of the function (ends) has a value only if that block makes one"""
        block, last = self.blocks[b], len(self.blocks) - 1
        if block[i].real:                       # the 8087 has it
            return False
        calls = self.calls and (self.calls != "last" or b == last - 1)
        if b not in self.made or b in self.void:
            return False
        if self.ends and b == last - 1 and i and not any(AX in effects(line, False)[1] for line in block[:i]):
            return False
        if block[i].name != "jmp" or block[i].default or block[i].operands[0] != last:
            return False
        if any(AX in effects(line, False)[1] for line in block[:i]):
            return not self.left_there(block[:i]) and not (calls and self.called(block[:i]))
        if self.moved:                          # -O joins the returns: what is before the jump says nothing
            return not (calls and i) and not any(
                line.name in ("mov", "and", "or", "add", "sub", "xor") and line.size in "wb" and isinstance(line.operands[0], Mem)
                and AX not in effects(line, False)[0] for line in block[:i])      # but `x = 5;` is a statement after it
        if i:                                   # a statement was made after AX: this is the jump over an else
            return False
        before = [c for c, targets in self.following.items() if b in targets]
        if any(self.blocks[c] and JUMPS.get(self.blocks[c][-1].name, 0) > 1 for c in before):
            return False                        # no arm of a ?: ends in a test
        return not before or not all(map(self.spent, before))

    def ways_out(self):
        """what AX has at each way to the end of the function: a "value", that of a "call", or None, nothing"""
        out, last = set(), len(self.blocks) - 1
        for b, targets in self.following.items():
            if last in targets:
                block = self.blocks[b]
                here = any(AX in effects(line, False)[1] for line in block)
                out.add(None if b not in self.made or (self.left_there(block) if here else len(block) > 1) else
                        "call" if here and self.called(block) else "value" if here else "")
        return out

    @staticmethod
    def called(lines):
        """AX has what a call gave"""
        return next((line.name for line in reversed(lines) if AX in effects(line, False)[1]), None) in ("call", "callf")

    @staticmethod
    def left_there(lines):
        """after AX got its last value a statement was made that has nothing to do with it"""
        for n in range(len(lines) - 1, -1, -1):
            if AX in effects(lines[n], False)[1]:
                own = shown(lines[n].operands[1:])
                return any(isinstance(line.operands[0], Mem) and shown(line.operands[:1]) != own and AX not in effects(line, False)[0]
                           for line in lines[n + 1:] if line.name in ("mov", "inc", "dec", "add", "sub", "and", "or", "xor") and line.size in "wb")
        return False

    def spent(self, b):
        """what AX has at the end of the block was read there: it was for a statement"""
        read = False
        for line in self.blocks[b]:
            uses, defs, _ = effects(line, False)
            read = AX not in defs and (read or AX in uses)
        return read

    def use_count(self, web):
        return sum(self.find((b, i, r, "use")) == web for b, i, r in self.use)

    def find(self, x):
        while self.parent.get(x, x) != x:
            self.parent[x] = self.parent.get(self.parent[x], self.parent[x])
            x = self.parent[x]
        return x

    def join(self, a, b):
        a, b = self.find(a), self.find(b)
        if a != b:
            self.parent[a] = b

    def of_use(self, b, i, r):
        return self.find((b, i, r, "use"))

    def of_def(self, b, i, r):
        return self.find((b, i, r))


# ---------------------------------------------------------------- trees
class Held:
    """what a register holds"""
    def __init__(self, node, web, time, key=None):
        self.node, self.web, self.time, self.key = node, web, time, key
        self.taken = 0
        self.loaded = False         # by a mov, into the register that is taken first
        self.again = False          # the value of an assignment may be read once more
        self.source = None          # the web a move brought it from
        self.moved_from = None      # and its register, until that is needed
        self.gone_to = None         # the web a move took it to
        self.source_home = None
        self.aside = None           # the register it had before it waited on the stack, for x *= e
        self.changed = False        # an instruction has worked on it since that move
        self.chained = False        # and it was the value of an assignment to memory: x = (g = e) takes it to AX

    def blame(self, home):
        """a move nobody needed: into a variable, or out of one whose copy an instruction changes"""
        if self.source is not None and (home == AX or self.changed and self.source_home != AX):
            return self.source
        return self.web


# of longs: made of two others, of one, and of an int
LONG = {"LADD", "LSUB", "LAND", "LOR", "LXOR", "LSHL", "LSHR", "LSAR", "LNEG", "LNOT_", "LMUL", "LDIV", "LUDIV", "LMOD", "LUMOD",
        "LCMP", "CWD", "ZL", "UP"}
PUSHED = {"ADD", "SUB", "AND", "OR", "XOR", "SHL", "NEG", "NOT", "CBW", "ZX"}


# ---------------------------------------------------------------- reading
class Reader(reals.Reals):
    ax = staticmethod(lambda: Reg(AX, "w"))

    def __init__(self, frame, blocks, way=None, webs=None):
        """way: what of the reading could be otherwise (repair.py)"""
        self.way = way or repair.Way(9)
        self.frame, self.blocks, self.limit = frame, blocks, self.way.count
        self.now = Line("", [])             # the instruction in hand
        self.used = False                   # there was a comma
        self.b = self.i = 0
        self.turns = []                     # a Turn each time that a register had to be a variable's
        self.webs = webs or Webs(blocks, frame.get("ends"), frame["point"] == "O", frame.get("void", ()), frame.get("calls"))
        self.variables = set()
        self.sure = None            # the variables that are seen before any reading
        self.lines = 0              # how many it has read
        self.marks = []             # (block, the items before it, what is the same): where a value was in no register
        self.names = {}             # (register, size) of a variable -> its name
        self.parameters = {}        # name -> bp
        self.find_parameters()

    def here(self, which, *blocks):
        """this block is one of those of the way, or all are"""
        which = getattr(self.way, which)
        return self.b in which or True in which or any(b in which for b in blocks)

    # ---- which registers are variables, before reading
    def find_parameters(self):
        """the prologue loads register parameters (EMIT_REGISTER_PARAM_MOVES): the first instructions,
        from places of the frame nobody else uses"""
        used = {}
        for block in self.blocks:
            for line in block:
                for operand in line.operands:
                    if isinstance(operand, Mem) and operand.registers == ("bp",):
                        used[operand.place] = used.get(operand.place, 0) + 1
        self.loads, self.copies = {}, []
        taken = set()
        for i, line in enumerate(self.blocks[0]):
            if not (line.name == "mov" and line.size != "d" and isinstance(line.operands[0], Reg)
                    and isinstance(line.operands[1], Mem)):
                break
            register, place = line.operands
            if place.registers != ("bp",) or place.place < self.frame["first"] or used[place.place] != 1 or register.home in taken:
                break
            if len(self.loads) >= self.limit:
                self.copies.append((i, register.home))
                taken.add(register.home)
                continue
            if self.loads and place.place < max(at for _, at in self.loads.values()):
                break                           # they come in the order of the table (frame.c:406)
            taken.add(register.home)
            self.loads[i] = (register, place.place)

    def is_variable(self, web):
        return web in self.variables

    def origin(self, web):
        """of BX = CX or DX, for an address, where the value was: that is the one that can be a variable's"""
        b, i, r = web or (0, 0, AX)
        line = self.blocks[b][i] if i < len(self.blocks[b]) else None
        if r != BX or not line or line.name != "mov" or not isinstance(line.operands[1], Reg) or line.operands[1].home not in (CX, DX):
            return None
        source = self.webs.of_use(b, i, line.operands[1].home)
        return source if source not in self.variables else None

    def assignments(self):
        """the variables in CX that get a value by a move no allocator does, where no variable is near in DX"""
        if self.webs.odd is None:
            kept = {c for (b, i, r), uses in self.webs.uses_of.items() if r == DX and (len(uses) > 1 or any(c != b for c, *_ in uses))
                    for one in [b, *(c for c, *_ in uses)] for c in range(one - 3, one + 4)}
            self.webs.odd = frozenset(
                self.webs.of_def(b, i, CX) for b, block in enumerate(self.blocks) if b not in kept for i, line in enumerate(block)
                if line.name == "mov" and line.size in "wb" and isinstance(line.operands[0], Reg) and line.operands[0].home == CX
                and not self.is_param_load(b, i) and self.odd(b, i))
        return self.webs.odd

    def follow(self, other):
        """to go on from another reading, up to where this one differs"""
        ways = self.way, other.way
        first = [b for name in ("valued", "commas", "loose") for b in getattr(ways[0], name) ^ getattr(ways[1], name)]
        first += [key[0] for key in ways[0].plan.keys() | ways[1].plan.keys() if ways[0].plan.get(key, 0) != ways[1].plan.get(key, 0)]
        first += [b for b, _ in ways[0].pulled ^ ways[1].pulled]
        first += [self.webs.first_block(web) for web in ways[0].forced ^ ways[1].forced]
        first = min((0 if b is True else b for b in first), default=0)
        while True:                             # what was decided from there on is open again
            gone = [turn for turn in other.turns if turn.block >= first]
            least = min([first, *(self.webs.first_block(turn.web) for turn in gone), *(turn.block for turn in gone)])
            if least == first:
                break
            first = least
        self.loads, self.copies, self.sure = dict(other.loads), other.copies, other.sure
        self.turns = [turn for turn in other.turns if turn.block < first]
        self.variables = {*self.sure, *(self.way.forced ^ self.assignments()), *(turn.web for turn in self.turns)}
        self.marks = [mark for mark in other.marks if mark[0] <= first]

    def run(self, write):
        """write(statements), as soon as every register that has to be a variable's is known"""
        if self.sure is None:
            self.before()
        for _ in range(4 * sum(map(len, self.blocks)) + 8):
            try:
                return write(self.read())
            except IsVariable as found:
                here = [line.name for line in self.blocks[self.b]] if self.b < len(self.blocks) else []
                if here == ["jmp"] and found.web is not None and found.web[2] == AX and self.webs.returns(self.b, 0):
                    self.frame.setdefault("void", set()).add(self.b)
                    raise NoValue from None
                webs = [web for web in dict.fromkeys([found.web, *found.others, *self.near()])
                        if web is not None and web not in self.variables]
                key = self.b, self.i, found.web
                if not webs or found.web is None or found.web in self.variables and key not in self.way.plan:
                    raise Unread("a register is used in a way not known")
                web = webs[min(self.way.plan.get(key, 0), len(webs) - 1)]
                if web[2] == AX:                # that is no variable's: at a jump to the end nobody needs it
                    away = {b for b, block in enumerate(self.blocks) if [line.name for line in block] == ["jmp"]
                            and self.webs.returns(b, 0) and (b, 0, AX) in self.webs.use and self.webs.of_use(b, 0, AX) == web}
                    if away:
                        self.frame.setdefault("void", set()).update(away)
                        raise NoValue from None
                self.turns.append(Turn(key, webs, web, found.order))
                self.variables.add(web)
                self.back_to(self.webs.first_block(web))
        raise Unread("no reading")

    def before(self):
        """the variables that are seen before any reading"""
        for b, block in enumerate(self.blocks):
            for i in range(len(block)):
                uses, defs, _ = self.webs.effects[b, i]
                for r in (SI, DI):
                    if r in uses and block[i].name != "mov" and self.webs.use.get((b, i, r)):
                        continue                        # what gave it the value says it
                    if r in defs and not self.of_long(b, i, r) and not self.may_be_index(b, i, r):
                        self.variables.add(self.webs.of_def(b, i, r))
                if block[i].name in ("mov", "inc", "dec", "neg", "not"):       # a value nobody reads is an assignment's
                    for r in defs & ({AX, BX, CX, DX, SI, DI} if block[i].name == "mov" else {BX, CX, DX}) - {AX}:
                        if not self.webs.uses_of.get((b, i, r)) and not (r == BX and self.address_lost(block, i)):
                            self.variables.add(self.webs.of_def(b, i, r))
        for i, (register, _) in list(self.loads.items()):
            if register.home not in (SI, DI) and not self.kept(i, register.home):
                for later in [n for n in self.loads if n >= i]:
                    del self.loads[later]
                break
            self.variables.add(self.webs.of_def(0, i, register.home))
        self.sure = frozenset(self.variables)
        self.variables |= self.way.forced ^ self.assignments()
        for i, home in self.copies:             # x = p goes through AX when x was in memory yet
            if home not in (SI, DI) and self.kept(i, home):
                raise Unread("a parameter loaded where no variable is")

    @staticmethod
    def address_lost(block, i):
        """BX gets a word, or the low one of a far pointer, that may be the address of `*p;`; of a char it is made in AX, and so
        is what is worked out with it"""
        line = block[i]
        if line.name != "mov" or line.size == "b" or isinstance(line.operands[1], int):
            return False
        if not isinstance(line.operands[1], Reg):
            return True
        while i > 1 and block[i - 1].name in ("shl", "add", "sub", "and", "or", "xor") and getattr(block[i - 1].operands[0], "number", None) == AX:
            i -= 1
        return i > 0 and (block[i - 1].name == "cbw" or shown(block[i - 1].operands) == [AX + 1, (0,)] and block[i - 1].size == "b")

    def back_to(self, block):
        """what was read of the blocks before this one stays"""
        while self.marks and self.marks[-1][0] > block:
            self.marks.pop()

    def near(self):
        """the other webs that the instruction in hand could blame"""
        if self.b >= len(self.blocks) or self.i >= len(self.blocks[self.b]):
            return
        uses, defs, _ = self.webs.effects[self.b, self.i]
        for r in sorted(uses):
            held = self.held.get(r)
            if held is not None and r < NO_REGISTER:
                yield held.source
                yield held.web
        for r in sorted(defs):
            if r < NO_REGISTER:
                yield self.webs.of_def(self.b, self.i, r)

    def moved(self):
        """the webs that are taken for a value on its way and may be a variable's: x = y, and then z = x; and where"""
        for b, block in enumerate(self.blocks):
            for i, line in enumerate(block):
                if line.name == "mov" and line.size == "w" or line.name == "mov" and line.operands[1] != 0:
                    target = line.operands[0]
                    if isinstance(target, Reg) and target.home not in (AX, SI, DI):
                        web = self.webs.of_def(b, i, target.home)
                        if web not in self.variables:
                            yield web, (b, i)

    def odd(self, b, i):
        """no move of the allocator's: it takes the lowest register that is free (PICK_FREE_REGISTER, regalloc.c:664).  What
        is not known is if a variable has the lower one in all of that block of the C"""
        line = self.blocks[b][i]
        home = line.operands[0].home
        self.b, self.i = b, i
        if home not in (BX, CX) or not isinstance(line.operands[1], Reg) or self.busy(DX) or home == CX and self.busy(BX) and self.busy(DX):
            return False
        uses = [(self.blocks[c][n], n) for c, n, *_ in self.webs.uses_of.get((b, i, home), ())]
        return not any(line.size == "l" or line.name in ("shl", "shr", "sar", "helper", "loop") and home == CX or home == BX and any(    # (a pair)
            isinstance(operand, Mem) and "bx" in operand.registers for operand in line.operands) for line, _ in uses)

    @staticmethod
    def steps(block, i):
        """*p++; as a statement: p is read and stepped, and what it points to is not read"""
        if i + 1 == len(block) or block[i + 1].name not in ("inc", "dec", "add", "sub"):
            return False
        source = block[i].operands[1:]
        return not isinstance(source[0], int) and shown(source) == shown(block[i + 1].operands[:1])

    def kept(self, i, r):
        """a parameter loaded by the prologue, and not an expression's first operand: that one would be in the
        lowest register its use allows (PICK_FREE_REGISTER, regalloc.c:664), and be used once"""
        uses = self.webs.uses_of.get((0, i, r), [])
        if r == AX and len(uses) > 1:           # what is in AX at the end may be nothing that it gives
            uses = [(b, n) for b, n in uses if self.blocks[b][n].name != "jmp"]
        if r != AX and len(uses) == 1 and self.blocks[uses[0][0]][uses[0][1]].name == "mov" and \
                all(isinstance(o, Reg) for o in self.blocks[uses[0][0]][uses[0][1]].operands):
            return True                         # it would have gone to the other register at once
        if r != SI and r != DI and any(self.blocks[b][n].name == "long" for b, n in uses):
            return False                        # it goes on as a word of a long, that no variable's register is
        if len(uses) != 1 or uses[0][0] != 0 or r == DX or r == CX and self.blocks[0][i].size == "w":
            return True                         # the count of a shift is a byte, in CL
        if r == CX and not any(line.name in ("shl", "shr", "sar") or line.name == "helper" and line.operands
                               and getattr(line.operands[-1], "home", None) == CX for line in self.blocks[0]):
            return True
        if any(d in (SI, DI) and self.is_variable(self.webs.of_def(0, n, d)) and not self.is_param_load(0, n)
               for n in range(i + 1, uses[0][1]) for d in self.webs.effects[0, n][1]):
            return True                         # a statement ends before it is used
        while len(uses) == 1 and r != AX:       # what an op leaves in its first operand is read once too
            (b, n), = uses
            line = self.blocks[b][n]
            if r == BX and line.name == "switch" and line.extra:
                return False                    # a table's index (switch.c:328)
            if b or line.name in ("mov", "cmp", "test", "push", "switch") or not (
                    isinstance(line.operands[0], Reg) and line.operands[0].home == r):
                break
            uses = self.webs.uses_of.get((0, n, r), [])
            if uses and line.name == "or" and isinstance(line.operands[1], Reg) and line.operands[1].home == r:
                return True                     # it was tested, and is read again
        return len(uses) != 1 and r != AX

    def of_long(self, b, i, r):
        """it is the low word of a long, that no register variable is"""
        line = self.blocks[b][i]
        return line.size in "dl" or bool(line.extra) and any(self.blocks[n][m].size == "l" and isinstance(
            self.blocks[n][m].operands[0], Reg) and self.blocks[n][m].operands[0].home == r for n, m in self.webs.uses_of.get((b, i, r), ()))

    def may_be_index(self, b, i, r, first=None):
        """SI or DI hold an expression only as an index while BX is taken: PICK_FREE_REGISTER takes the
        lowest free register of the class (regalloc.c:664).  Beside BP the index is a variable's: only one that is in
        SI or DI already is added there (codeop.c:46)"""
        uses = [use for use in self.webs.uses_of.get((b, i, r), []) if not self.blocks[use[0]][use[1]].aside]
        if len(uses) == 2 and uses[0][0] == uses[1][0] == b:        # t[i] *= e: the address serves twice (cgoper.c:258)
            uses.sort()
            one, two = (self.blocks[b][n] for _, n in uses)
            if one.name == two.name == "mov" and shown(one.operands[1:]) == shown(two.operands[:1]) and any(
                    line.name in ("imul", "idiv", "div") for line in self.blocks[b][uses[0][1]:uses[1][1]]):
                del uses[1]
        if len(uses) != 1 or uses[0][0] != b or uses[0][1] <= i:
            return False
        line = self.blocks[b][uses[0][1]]
        inside = any(isinstance(o, Mem) and NAME[r] in o.registers and not isinstance(o.symbol, tuple) for o in line.operands)
        if line.name in ("shl", "shr", "sar", "add", "inc", "dec", "sub", "and", "or", "xor", "neg", "not") \
                and isinstance(line.operands[0], Reg) and line.operands[0].home == r and not self.is_param_load(b, i):
            return self.may_be_index(b, uses[0][1], r, i if first is None else first)
        if not inside:
            return False
        if any(BX in other.extra for other in self.blocks[b][:uses[0][1] + 1]) or BX in self.blocks[b][i].kept:
            return True                         # the high word of a long is
        i = i if first is None else first
        for (b2, j, r2), reaching in self.webs.use.items():        # is a value of BX alive when it is loaded
            if r2 == BX and b2 == b and j > i and any(d[0] == b and d[1] < i for d in reaching):
                return True
        return False

    def is_param_load(self, b, i):
        return b == 0 and i in self.loads

    def as_it_is(self, *webs):
        """the order of these operands is as it is"""
        which = self.way.loose
        return bool(which) and (True in which or any(web and web[0] in which for web in webs))

    # ---- the walk
    def read(self):
        """the statements.  It goes on from the last mark; what came before that is read already"""
        start, items, same, self.used = self.marks.pop() if self.marks else (0, [], [], False)
        self.items, self.held, self.stack, self.arms, self.i = items, {}, [], {}, 0
        for item in items:
            if isinstance(item, Jump):
                item.label = None
        self.reals, self.saved = [], {}         # reals.py
        self.pushed_at, self.asides = {}, {}    # asides: the address that a push puts aside -> its register
        self.dropped = None
        self.same = same            # what is one variable and the flow does not say
        self.time = self.webs.starts[start]
        self.pending = []           # (web, from, to, tree) of every value read
        for b, block in enumerate(self.blocks[start:], start):
            self.b = b
            if not self.arms and not self.stack and not self.dropped and not self.reals and not self.saved:
                self.marks.append((b, self.items[:], self.same[:], self.used))
            self.lines += len(block)
            self.enter(b)
            self.start = len(self.items)
            self.skip = 0
            for i, line in enumerate(block):
                self.i = i
                self.time += 1
                if self.dropped and line.name == "mov" and shown(line.operands) == [AX, (0,)] and \
                        self.dropped.time == self.time - 1:     # the high byte of an unsigned one, that has no register
                    self.dropped.node = Node("ZX", "w", self.dropped.node)
                    continue
                if self.skip:
                    self.skip -= 1
                    continue
                if line.jump:
                    self.leave(b, line)
                elif not self.is_param_load(b, i):
                    self.line(line, block, i)
            if not (block and block[-1].jump):
                self.leave(b, None)
            self.check_order()
        if self.stack:
            raise Unread("a push nobody takes")
        if self.reals or self.saved:
            raise Unread("a value that stays on the stack of the 8087")
        return self.items

    def check_order(self):
        """a value that waits while a statement is made is no part of an expression"""
        times = [item.time_made for item in self.items[self.start:] if isinstance(item, Node)]
        for web, start, end, node in self.pending:
            if any(start < t < end for t in times) and web is not None:
                raise IsVariable(web)
        self.pending = []

    def enter(self, b):
        incoming = self.arms.pop(b, None)
        kept = self.held if incoming else {}
        self.held = {}
        if not incoming:
            self.items.append(("block", b, self.time))
            return
        register = incoming[-1][0]
        if register == REAL:
            return self.enter_real(incoming, b)
        second = kept.get(register)
        if second is None or second.taken and not second.again:
            raise IsVariable(incoming[-1][1].web)
        value = second
        while incoming:
            register, first, place = incoming.pop()
            node = self.joined(first, value, place, b)
            value = Held(node, first.web, self.time)
            node.time = self.time + 0.5
        self.held[register] = value

    def enter_real(self, incoming, b):
        value = Held(self.taken_real(), None, self.time)
        try:
            while incoming:
                _, first, place = incoming.pop()
                node = self.joined(first, value, place, b)
                node.size, node.time = "r", self.time + 0.5
                value = Held(node, None, self.time)
        except IsVariable:
            raise Unread(f"block {b + 1}: a floating value that two ways give, and no ?: of C does") from None
        self.reals.append(value.node)

    def joined(self, first, second, place, b):
        """a value made in two arms (cgexpr.c:299-357).  place: the item number after the first arm's
        jump; before it the arm, and before that the condition, whose jumps go to the second arm"""
        for held in (first, second):
            held.taken += 1
        items = self.items
        other = place               # the second arm's ("block", n)
        if not (other < len(items) and isinstance(items[other], tuple)):
            raise IsVariable(first.web)
        target = items[other][1]
        arm = other - 2             # the first arm's jump is at other - 1
        while arm >= 0 and not (isinstance(items[arm], tuple)):
            arm -= 1
        # the condition: jumps to the second arm, or inside itself
        start = None
        inner = {target, items[arm][1]}
        at = arm
        depth_arm = at
        while at > 0:
            jump = items[at - 1]
            if start is not None and isinstance(jump, Jump) and jump.kind == 1 and jump.target in inner - {items[at][1]} and not jump.label:
                start = at - 1                  # 1 || x: it is always taken, and x is there all the same
                if at < 2 or not isinstance(items[at - 2], tuple):
                    break
                inner.add(items[at - 2][1])
                at -= 2
                continue
            if not (isinstance(jump, Jump) and 1 < jump.kind < CASE and jump.target in inner and not jump.label):
                break
            root = at - 2
            if root < 0 or not isinstance(items[root], Node):
                break
            start = root
            before = root - 1
            if self.here("commas", items[at][1]):       # x && (y = 5, z): the statements before the second test
                while before > 0 and isinstance(items[before], Node):
                    before -= 1
                if not (before > 0 and isinstance(items[before], tuple) and isinstance(items[before - 1], Jump)
                        and items[before - 1].target in inner | {items[before][1]}):
                    before = root - 1
                self.used |= before < root - 1
            if before >= 0 and isinstance(items[before], tuple):
                inner.add(items[before][1])
                at = before
            else:
                break
        if start is None:                       # no condition before it: an if and else that set a register
            raise IsVariable(first.web)
        condition = items[start:depth_arm + 1]
        one = items[depth_arm + 1:other - 1]
        two = items[other + 1:]
        if any(isinstance(item, Jump) for item in two):     # an if: no expression has one
            raise IsVariable(first.web)
        self.assigned(first, one)
        self.assigned(second, two)
        for held, items_ in (first, one), (second, two):
            when = held.node.when() or (self.time,)
            loose = [x for x in self.loose(items_) if not x.inside]
            if any(not (self.here("commas", *(item[1] for item in items_ if isinstance(item, tuple))) and x.time_made < when[0]) for x in loose):
                raise IsVariable(first.web)
            self.used |= bool(loose)
        gone = {item[1] for item in items[start:] if isinstance(item, tuple)}
        if any(isinstance(item, Jump) and item.target in gone for item in items[:start]):
            raise IsVariable(first.web)         # its condition starts before
        del items[start:]
        if "d" in (first.node.size, second.node.size):
            self.far(first.node), self.far(second.node)
        node = Node("JOIN", first.node.size, first.node, second.node)
        node.condition, node.one, node.two, node.target, node.join = condition, one, two, target, b
        node.time_made = self.time
        return node

    @staticmethod
    def loose(items):
        """the statements of an arm; an arm has none, it is an expression"""
        out = []
        for n, item in enumerate(items):
            if isinstance(item, Node):
                item.inside = n + 1 < len(items) and isinstance(items[n + 1], Jump)
                out.append(item)
        return out

    def leave(self, b, jump):
        self.wasted()
        last = len(self.blocks) - 1
        block = self.blocks[b]
        target = jump.operands[0] if jump else b + 1
        kind = DEFAULT if jump and jump.default else JUMPS[jump.name] if jump else 0
        if kind >= CASE:
            for h in self.held.values():
                if not h.taken and not h.again:
                    raise IsVariable(h.web)
            self.jump(kind, target)
            self.items[-1].value = jump.value
            return
        if b == last:
            return
        ends = target == last and kind <= 1
        if self.reals and kind == 1 and not any(not h.taken and not h.again for h in self.held.values()):
            node = self.reals.pop()
            if ends:
                self.items.append(("return", node, self.time))
                return
            if target <= b:
                raise Unread(f"block {b + 1}: a floating value goes back")
            self.jump(1, target)
            self.arms.setdefault(target, []).append((REAL, Held(node, None, self.time), len(self.items)))
            return
        ax = self.held.get(AX)
        if ends and kind == 1 and ax and ax.again and ax.node.kind == "SET" and ax.node.kids[1].kind == "CONST":
            ax.again, ax.taken = False, 0       # return x = 5: else 5 would go straight to x
            self.made_part(ax.node)
        waiting = {r: h for r, h in self.held.items() if not h.taken and not h.again}
        ax = self.held.get(AX)                  # an assignment as the value of an arm
        if ax and ax.again and not ends and (kind == 1 or not kind and target in self.arms) and self.crosses(AX, b) is not None:
            waiting[AX] = ax
            ax.again, ax.taken = False, 0
            self.made_part(ax.node)
        if ends:
            value = self.held.get(AX)
            node = None
            if value and kind == 1 and not (len(block) > 1 and block[-2].name == "long"):
                value.node = self.low(value.node)       # a long, and the function gives an int
            stated = self.webs.calls and value and value.node.kind == "CALL"
            if value and not stated and not value.taken and (not value.again or value.node.kind == "CALL" and
                                              self.items and self.items[-1] is value.node):
                if kind == 1:
                    node = value.node
                    value.taken += 1
                    self.made_part(node)
                    waiting.pop(AX, None)
            for r, h in waiting.items():
                raise IsVariable(h.web)
            if kind == 1:
                self.items.append(("return", node, self.time))
            return
        if kind > 1 and waiting:
            # flags of a value nobody keeps (RESULT_SETS_FLAGS, cgexpr.c:117)
            r, h = max(waiting.items(), key=lambda x: x[1].time)
            if h.node.kind in ("ADD", "SUB", "OR", "XOR", "AND") and self.crosses(r, b) is None:
                self.root(h.node)
                h.taken += 1
                waiting.pop(r)
        for r, h in waiting.items():
            crosses = self.crosses(r, b)
            if crosses is None or kind > 1:
                raise IsVariable(h.web)
            first = self.arms.get(target, [(None,)])[-1][0]     # the join is where the first arm left its value
            if r not in (AX, BX, CX) and not (r == DX and (h.node.size == "d" or h.node.kind in ("IDIV", "DIV", "JOIN") or first == DX)):
                raise IsVariable(h.web)         # (regalloc.c:474)
            if kind == 1:
                if target <= b:
                    raise IsVariable(h.web)
                self.jump(1, target)
                self.arms.setdefault(target, []).append((r, h, len(self.items)))
                if len(waiting) > 1:
                    raise IsVariable(h.web)
                return
        if not waiting and kind == 0 and target in self.arms and self.arms[target][-1][0] != REAL:
            raise IsVariable(self.arms[target][-1][1].web)
        if kind:
            self.jump(kind, target)

    def jump(self, kind, target):
        self.items.append(Jump(kind, target, self.b))
        self.items[-1].time_made = self.time

    def crosses(self, register, b):
        """another block that uses what the register has at the end of b"""
        out = self.webs.out[b].get(register, set())
        for (b2, i, r), reaching in self.webs.use.items():
            if r == register and b2 != b and reaching & out:
                return b2
        return None

    # ---- values
    def far(self, node, how=None):
        """the tree is the low word of a far pointer, or of a long, and here it is all of it.  how (longs.py): what is
        known of the other word"""
        if how == "up":
            return Node("UP", "d", node)
        if node.size == "d":                    # l += (unsigned)(p - q): a high word that is 0, and not that of p - q
            return Node("ZL", "d", Node("LOW", "w", node)) if how == 0 and node.kind in ("LADD", "LSUB") else node
        if how is not None:
            if node.kind == "CONST":
                node.size, node.value = "d", how << 16 | node.value & 0xFFFF
                return node
            if how:
                if self.frame["point"] == "O" and node.kind in ("OR", "XOR"):       # 65536L ^ u, 1 ^ 0
                    for n, kid in enumerate(node.kids):
                        if kid.kind == "CONST":
                            kid.size, kid.value, node.kids[1 - n] = "d", how << 16 | kid.value & 0xFFFF, Node("ZL", "d", node.kids[1 - n])
                            node.kind, node.size = "L" + node.kind, "d"
                            return node
                raise Unread("a high word that is a number")
            if self.frame["point"] == "O" and any(kid.kind == "LOW" or kid.size == "d" for kid in node.kids):
                node = self.masked(node)
            return node if node.size == "d" else Node("ZL", "d", node)      # a word with no sign made a long
        if not self.frame["large"]:
            raise Unread(f"one word where a long goes: {self.where(node)}")
        if node.kind in ("VAR", "IND") or node.size == "b":
            raise Unread(f"one word where a far pointer goes: {self.where(node)}")
        if node.kind in ("ADD", "SUB"):
            for kid in node.kids:
                if kid.kind == "CALL" and not any(one.kind == "ADDR" for one in nodes_of(node)):
                    self.far(kid)
        if node.kind == "JOIN" and self.now.near and all(near_address(kid) for kid in node.kids):
            node.near = True                    # c ? a : b of two arrays is near, and made far after it
        elif node.kind == "JOIN":
            for kid in node.kids:
                self.far(kid)
        node.size = "d"
        return node

    def where(self, node):
        """for a message: the instruction, as it is read here with its words put together, and what it has instead of a pair"""
        has = (f"{NAMES.get(node.place[1], 'a register')}, read as a variable of one word" if node.kind == "VAR" and node.place[0] == "register" else
               "a byte" if node.size == "b" else "one word from memory" if node.kind in ("VAR", "IND") else "a value of one word")
        return f"`{as_text(self.now)}` in block {self.b + 1} expected two words, and has {has}"

    def low(self, node):
        """a long where a word goes"""
        if node.size == "d" and (node.kind in LONG or not self.frame["large"]):
            return Node("LOW", "w", node)
        return node

    def variable(self, register, define=False):
        """the variable that lives in a register; what is read as a byte is never in SI or DI (varuses.c:42)"""
        return Node("VAR", "w" if register.home in (SI, DI) else register.size, place=("register", register.home), unit=self.unit(register.home, define),
                    set=define)

    def unit(self, home, define=False):
        return (self.b, self.i, home) if define else (self.b, self.i, home, "use")

    def value_of(self, register, required=False, keep=False, carried=False):
        """what a register gives to an instruction; required: the instruction can take no other"""
        home = register.home
        web = self.webs.of_use(self.b, self.i, home)
        if self.is_variable(web):
            return self.variable(register)
        held = self.held.get(home)
        if held is None:
            raise IsVariable(web)
        if held.taken and not held.again:       # it went on in another register: that move was an assignment
            line = self.blocks[self.b][self.i]
            changed = line.name in ("inc", "dec", "add", "sub") and isinstance(line.operands[0], Reg)
            both = (web, held.gone_to) if changed and line.operands[0].home == web[2] != AX else (held.gone_to, web)
            raise IsVariable(*(x for x in both if x))   # and x += 2 is of the variable
        if held.moved_from is not None and not required and not (held.chained and home == AX):
            raise IsVariable(held.blame(home))
        if not required and held.key and held.key[0] == "r":
            self.assigned(held, self.items)     # the variable's register could have been used
        if not keep:
            if held.again:
                held.again = False
            held.taken += 1
            self.made_part(held.node)
            self.pending.append((held.web, held.time, self.time, held.node))
        node = held.node
        if self.now.size in "wb" and self.now.name != "push" and not carried:
            node = self.low(node)
        if register.size == "b" and node.size == "w" and node.kind in PUSHED and not (
                node.kind == "SUB" and node.kids[1].kind != "CONST"):       # of two pointers it stays a word's
            raise IsVariable(held.blame(home))
        return node

    def made_part(self, node):
        """a call or an assignment whose value is used is no statement"""
        for n in range(len(self.items) - 1, -1, -1):
            if self.items[n] is node:
                del self.items[n]
                return

    def said(self, start):
        """the last statements made, those after this time, that are no longer statements"""
        n = len(self.items)
        while n > self.start and isinstance(self.items[n - 1], Node) and self.items[n - 1].time_made > start:
            n -= 1
        out = self.items[n:]
        del self.items[n:]
        return out

    def comma(self, first, second):
        """two operands, and what was said after one was made goes before the other: x + (y = 5, z)"""
        a, b = first.when(), second.when()
        if not self.here("commas") or not a and not b:
            return
        early, late = (first, second) if not b or a and a[0] < b[0] else (second, first)
        said, done = self.said(early.when()[0]), late.when()
        if said and done and done[0] < said[-1].time_made:
            self.items += said                  # after both: it is no comma's
        else:
            late.before = said + late.before
            self.used |= bool(said)

    def wasted(self):
        """a value that nobody reads and that no `0 &` took: the statement `x + 1;`, or a switch where all goes to one place"""
        held, self.dropped = self.dropped, None
        if held is not None:
            held.node.time_made = held.time
            self.items.append(held.node)

    def root(self, node):
        self.wasted()
        node.time_made = self.time
        self.items.append(node)

    def freed(self, home):
        """register home gets a new value: whoever was moved out of it had to be"""
        for held in self.held.values():
            if held.moved_from == home:
                held.moved_from = None

    def put(self, register, node, key=None, taken=False):
        home = register.home
        old = self.held.get(home)
        if old and not old.taken and not old.again:
            self.unread(old)
        self.freed(home)
        if (self.b, self.i) in self.way.pulled and len(self.items) > self.start and isinstance(self.items[-1], Node):
            node.before = [self.items.pop(), *node.before]      # (x = 5, y)
        node.time = self.time
        web = node.web = self.webs.of_def(self.b, self.i, home)
        held = self.held[home] = Held(node, web, self.time, key)
        after = self.blocks[self.b][self.i + 1:self.i + 2]
        if home == BX and self.lost():          # what is there is not read, but its address was made: `*p;`
            self.wasted()
            held.node = Node("IND", "w", node, key=None, far=node.size == "d")
            held.node.time, held.taken, self.dropped = self.time, 1, held
            return held
        if (home == AX or home == DX and node.kind in PUSHED) and not (after and after[0].jump and after[0].name != "jmp") \
                and node.kind not in ("CALL", "CONST", "ADDR") and (self.frame["point"] == "O" or node.kind not in ("VAR", "IND") or self.goes_to_end()) \
                and not self.webs.uses_of.get((self.b, self.i, home)):
            self.wasted()
            self.dropped, held.taken = held, 1      # nobody reads it: it is the x of `0 & x`, still worked out; or see wasted
        return held

    def goes_to_end(self):
        """after this comes the jump of a switch without cases"""
        after = self.blocks[self.b][self.i + 1:]
        if after and after[0].name == "mov" and shown(after[0].operands) == [AX, (0,)]:
            after = after[1:]
        return bool(after) and after[0].name == "jmp"

    def lost(self):
        """nobody reads what BX gets now"""
        return not self.webs.uses_of.get((self.b, self.i, BX)) and not self.steps(self.blocks[self.b], self.i)

    def unread(self, held):
        raise IsVariable(held.web)

    def address(self, mem):
        """the tree of an address; the parts of one operand do not say how they were added
        (regalloc.c, MARK_ADDRESS_REGISTERS)"""
        parts = []
        for name in mem.registers:
            if name != "bp":
                parts.append(self.value_of(Reg(WORD[name], "w"), required=True, carried=bool(mem.segment)))
        if not parts:
            return Node("CONST", "w", value=mem.place & 0xFFFF)
        if len(parts) == 2:
            first, second = parts
            moved = self.held.get(BX)
            if second.kind == "VAR" and (first.kind in ("SHL", "CBW", "ZX") or first.kind == "VAR"
                                         and moved and moved.key not in (("r", DX), ("r", CX), ("r", BX))):
                first, second = second, first           # the pointer, then the index: the one moved to BX
            tree = Node("ADD", wider(first, second), first, second)
        else:
            tree = parts[0]
        if mem.symbol:
            tree = Node("ADD", wider(tree), tree, self.address_of(mem.symbol, mem.place))
        elif mem.place:
            tree = Node("ADD", wider(tree), tree, Node("CONST", "w", value=mem.place & 0xFFFF))
        return tree

    @staticmethod
    def place_of(symbol):
        """a symbol of the listing, or an object of the frame"""
        return symbol if isinstance(symbol, tuple) else ("global", symbol)

    def address_of(self, symbol, offset):
        return Node("ADDR", "w", place=self.place_of(symbol), offset=offset)

    def operand(self, operand, size, required=False, define=False):
        how = next((how for n, how in self.now.how.items() if self.now.operands[n] is operand), None)
        if size == "d" and (how is not None or not isinstance(operand, Mem)):
            return self.far(self.operand(operand, "w", required, define), how)
        if isinstance(operand, Reg):
            return self.value_of(Reg(operand.number, size if operand.number < 8 else "w") if size == "b"
                                 else operand, required)
        if isinstance(operand, int):
            return self.with_dropped(Node("CONST", size, value=operand))
        if isinstance(operand, tuple):
            return self.address_of(*operand[1:])
        if operand.registers == ("bp",):
            return Node("VAR", size, place=("frame", operand.place), unit=self.unit(FRAME + operand.place, define),
                        set=define, upper=operand.upper)
        if not operand.registers and operand.symbol:
            return Node("VAR", size, place=self.place_of(operand.symbol), offset=operand.place)
        if "bp" in operand.registers:
            raise Unread("an address in the frame that is no object's")
        if operand.segment or self.frame["large"] and isinstance(operand.symbol, tuple):    # an array of the frame is far (REG_W, SS)
            return Node("IND", size, self.far(self.address(operand), operand.above), key=operand.key(), far=True)
        return Node("IND", size, self.address(operand), key=operand.key())

    def is_var_register(self, operand, define=False):
        if not isinstance(operand, Reg):
            return False
        web = (self.webs.of_def if define else self.webs.of_use)(self.b, self.i, operand.home)
        return self.is_variable(web)

    # ---- one instruction
    def line(self, line, block, i):
        name, size, operands = line.name, line.size, line.operands
        self.now = line
        if size == "l":
            return self.long(line)
        method = getattr(self, "do_" + name, None)
        if method:
            return method(line, size, *operands)
        if name in ("add", "sub", "and", "or", "xor", "shl", "shr", "sar", "inc", "dec", "sbb"):
            return self.binary(line, name, size, operands, block, i)
        raise Unread(name)

    def long(self, line):
        """an op of longs (longs.py)"""
        name, operands = line.name, line.operands
        first, second = (*operands, None, None)[:2]
        if name == "helper":
            return self.helper(line)
        if name in ("or", "xor", "and") and self.frame["point"] == "O":     # x | 0 is only x (codepass.c:640): that 0 is 0 & x
            for n, operand in enumerate(operands):
                if isinstance(operand, Reg) and line.how.get(n) == 0 and operand.home in self.held:
                    self.held[operand.home].node = self.masked(self.held[operand.home].node)
        if name == "cwd":
            node = Node("CWD", "d", self.value_of(Reg(AX, "w"), required=True))
            self.taken(AX)
            self.freed(DX)
            self.put(Reg(AX, "w"), node)
        elif name == "long":
            if not isinstance(first, Reg):
                raise Unread("a long goes to no register")
            self.put(first, self.operand(second, "d", required=True))
        elif name == "upper":
            self.put(first, Node("UPPER", "w", self.operand(second, "d", required=True)))
        elif name == "cmp":
            left, right = self.operand(first, "d"), self.operand(second, "d")
            self.comma(left, right)
            self.root(Node("LCMP", "d", left, right))
        elif second is None:
            old = self.held.get(first.home)
            self.again(first, Node("LNEG" if name == "neg" else "LNOT_", "d", self.value_of(first, required=True)), old)
        else:
            shift = name in ("shl", "shr", "sar")
            source = Node("CONST", "b", value=1) if shift else self.operand(second, "d")
            kind = "L" + name.upper()
            if isinstance(first, Mem):
                if self.after_reading(first, kind, "d", source):
                    return None
                return self.root(Node("OPSET", "d", self.operand(first, "d", define=True), source, op=kind, key=first.key()))
            old = self.held.get(first.home)
            value = self.operand(first, "d", required=True)
            self.comma(value, source)
            node = Node(kind, "d", value, source)
            node.apart = line.kind == "apart" and value.kind == source.kind == "ZL"
            self.again(first, node, old)

    def helper(self, line):
        """a multiplication, a division or a shift of longs (cgoper.c:182-250)"""
        if line.operands:
            one = self.operand(line.operands[0], "d", required=True)
            two = self.operand(line.operands[1], "d" if line.kind == "LMUL" else "b", required=True)
            self.comma(one, two)
        else:
            if len(self.stack) < 2:
                raise Unread("a division of nothing")
            (two, _, _), (one, _, time) = self.stack[-2:]
            del self.stack[-2:]
            one.before = self.said(self.pushed_at.get(id(two), time)) + one.before
        for r in (DX, BX, CX):
            old = self.held.pop(r, None)
            if old and not old.taken and not old.again:
                self.unread(old)
            self.freed(r)
        self.put(Reg(AX, "w"), Node(line.kind, "d", one, two))

    def do_switch(self, line, size, selector):
        node = Node("SWITCH", size, self.operand(selector, size, required=True))
        node.temp, node.unsigned = line.temp, line.unsigned
        for r in line.extra:
            self.freed(r)
        self.root(node)

    def do_mov(self, line, size, target, source):
        if isinstance(target, Reg) and target.size == "b" and target.number & 1:
            return self.clear_high(target, source)
        if isinstance(source, Reg) and source.number in (1, 3) and source.size == "b":
            return self.high_byte(target)
        if self.is_var_register(target, define=True) or not isinstance(target, Reg):
            return self.store(size, target, source)
        if isinstance(source, Reg) and not self.is_var_register(source):
            return self.carry(target, source)
        set_there = self.just_set(source, size)
        node = set_there or self.operand(source, size)
        if isinstance(source, (int, tuple)):
            self.wants_register(target, source)
        self.put(target, node, key=source.key() if isinstance(source, Mem) else ("r", source.home)
                 if isinstance(source, Reg) else None)
        if set_there:
            self.assigned(self.held[target.home], self.items)
        self.held[target.home].loaded = not isinstance(source, (int, tuple)) and (target.home == AX or self.busy(AX))
        if line.valued or self.here("valued") or target.home == BX and isinstance(source, Reg) and source.home in (SI, DI) and self.only_address():
            self.assigned(self.held[target.home], self.items)

    def just_set(self, source, size):
        """--p->x as a value: x is read again with the address that BX has from the op (cgoper.c:258).  What is there to read,
        or None"""
        last = self.items[-1] if self.items else None
        if not isinstance(source, Mem) or not isinstance(last, Node) or last.kind != "OPSET" or last.key != source.key() \
                or last.time_made != self.time - 1 or last.kids[0].size != size:
            return None
        homes = [WORD[name] for name in source.registers if name != "bp" and not self.is_var_register(Reg(WORD[name], "w"))]
        if not homes or not all(self.held.get(home) and self.held[home].taken for home in homes):
            return None
        return Node(last.kids[0].kind, size, *last.kids[0].kids, key=last.key)

    def only_address(self):
        """BX is only the address of something: of *p that is SI or DI itself, and of *++p it is BX"""
        uses = self.webs.uses_of.get((self.b, self.i, BX), [])
        return bool(uses) and all(any(isinstance(operand, Mem) and operand.registers == ("bx",)
                                      for operand in self.blocks[b][i].operands) for b, i, *_ in uses)

    def through(self, value, source, only=None):
        """value, which came in register source to an instruction that could have had it without: with -O it is
        `0 ^ x`, a copy (codepass.c:643), and without it `x << 256`, whose count is a char, 0, and which is that many
        shifts (emitinsn.c).  only "r": it could if x is in a register"""
        if not isinstance(source, Reg) or self.is_var_register(source):
            return value
        held = self.held.get(source.home)
        if held is None or held.node is not value or not held.loaded or value.kind not in ("VAR", "IND") \
                or value.size != "w" or only and held.key[0] != only:
            return value
        if held.key[0] == "r" and sum(not self.blocks[b][i].jump for b, i in self.webs.uses_of.get(held.web, ())) > 1:      # p->n = q->n = x: the register goes on to the other
            return value
        if self.frame["point"] != "O":          # a variable in BX, CX or DX was in memory then (regvars.c:220)
            seen = value.kind == "VAR" and value.place[0] == "register" and value.place[1] not in (SI, DI)
            return value if seen else Node("SHL", "w", value, Node("CONST", "b", value=0))
        return Node("XOR", "w", Node("CONST", "w", value=0), value)

    def with_dropped(self, node):
        """the constant 0 is `0 & x` (codepass.c:622) if an x has been worked out for nothing"""
        held = self.dropped
        if held is None or node.kind != "CONST" or node.value or self.frame["point"] != "O":
            return node
        self.dropped = None
        value = held.node
        if value.size == "b" and node.size == "w":
            value = Node("CBW", "w", value)
        return Node("AND", node.size, node, value)

    def nought(self, node):
        """the constant 0 in a register, where the front end leaves none: with -O it is `0 & x`, for an x that has
        nothing to do with what is seen (codepass.c:622)"""
        if self.frame["point"] != "O" or node.kind != "CONST" or node.value:
            return node
        for block in self.blocks:
            for line in block:
                for place in line.operands:
                    if isinstance(place, Mem) and place.symbol and not place.registers and line.size in ("w", node.size):
                        return Node("AND", node.size, node, Node("VAR", node.size, place=self.place_of(place.symbol),
                                                                 offset=place.place))
        return node

    def assigned(self, held, items):
        """x += e as a value: x is read again after it, where it could have been used in its place"""
        last = items[-1] if items else None
        if (isinstance(last, Node) and last.kind == "OPSET" and last.key == held.key and held.key is not None
                and last.time_made == held.time - 1 and held.node.kind in ("VAR", "IND")):
            items.pop()
            last.time, last.web = held.node.time, held.node.web
            last.size = held.node.size if held.node.size == "d" else last.size
            held.node = last

    def wants_register(self, target, source):
        """a constant in a register that is not the lowest free one (regalloc.c:664) is a variable's"""
        if target.home == AX or self.now.extra:         # or its high word took the lowest
            return
        if self.busy(AX):
            return
        following = self.blocks[self.b][self.i + 1:]
        if target.home == BX and self.for_table(self.webs.of_def(self.b, self.i, BX)):
            return
        if source and target.home == BX and self.ends_as_address() or target.home in (SI, DI) and self.may_be_index(self.b, self.i, target.home):
            return                              # t[10 - i]
        if target.home == CX and following and following[0].name in ("shl", "shr", "sar"):
            return
        if target.home == CX and any(l.name in ("shl", "shr", "sar") and isinstance(l.operands[1], Reg)
                                     for l in following):
            return
        if target.home == CX and any(l.name == "helper" and l.operands and isinstance(l.operands[-1], Reg)
                                     and l.operands[-1].home == CX for l in following):
            return
        if target.home == DX and any(l.name == "div" for l in following):
            return
        if any(self.blocks[b][j].name in ("idiv", "imul", "div", "helper", "switch")      # AX and DX are the instruction's
               for b, j in self.webs.uses_of.get((self.b, self.i, target.home), ())):
            return
        raise IsVariable(self.webs.of_def(self.b, self.i, target.home))

    def ends_as_address(self):
        """what BX gets now is worked on, and is then an address"""
        b, at = self.b, self.i
        while True:
            uses = self.webs.uses_of.get((b, at, BX), ())
            if len(uses) != 1 or uses[0][0] != b:
                return False
            at = uses[0][1]
            line = self.blocks[b][at]
            if any(isinstance(operand, Mem) and "bx" in operand.registers for operand in line.operands):
                return True
            if line.name == "push":             # it waits there while another address is in BX
                depth = 1
                while depth:
                    at += 1
                    if at == len(self.blocks[b]) or self.blocks[b][at].name in ("call", "callf"):
                        return False
                    depth += {"push": 1, "pop": -1}.get(self.blocks[b][at].name, 0)
                line = self.blocks[b][at]
                if getattr(line.operands[0], "home", None) != BX:
                    return False
                continue
            if line.name not in ("sub", "add", "shl", "and", "or", "xor", "neg", "not") or getattr(line.operands[0], "home", None) != BX:
                return False

    def for_table(self, web):
        """it ends as the index of a switch's table, in BX (switch.c:328)"""
        return any(line.name == "switch" and line.extra and isinstance(line.operands[0], Reg) and line.operands[0].number == BX
                   and self.webs.of_use(b, i, BX) == web for b, block in enumerate(self.blocks) for i, line in enumerate(block))

    def busy(self, home):
        """the register's value is still to be read in this block.  It may be of one before, as that of ?: is"""
        if home in self.now.kept:
            return True
        for j in range(self.i + 1, len(self.blocks[self.b])):
            for d in self.webs.use.get((self.b, j, home), ()):
                if d[0] != self.b or d[1] <= self.i:
                    return True
        return False

    def carry(self, target, source):
        """a move of the allocator's: the value goes on in another register"""
        old = self.held.get(source.home)
        if old and old.moved_from is not None and not self.comes_back(source.home):
            raise IsVariable(old.blame(source.home))    # moved once already: the first move was an assignment
        chained = old is not None and old.again
        node = self.value_of(source, required=True, carried=True)
        made = node.time
        old.gone_to = self.webs.of_def(self.b, self.i, target.home)
        held = self.put(target, node)
        node.time = made
        held.source, held.chained = old.web, chained
        held.key = old.key
        held.moved_from = held.source_home = source.home

    def comes_back(self, home):
        """a value that waited on the stack comes back to this register right after the instruction: what was in it had to go to another
        (regalloc.c:140), once for each word of a long"""
        after = self.blocks[self.b][self.i + 1:self.i + 2]
        return bool(after) and after[0].name == "pop" and isinstance(after[0].operands[0], Reg) and after[0].operands[0].home == home

    def clear_high(self, target, source):
        if source != 0:
            raise Unread("a high byte")
        low = Reg(target.home, "b")
        if self.is_var_register(low):
            raise Unread("a variable's high byte")
        node = self.value_of(low, required=True)
        self.held[target.home].taken = 1
        self.put(low, Node("ZX", "w", node))

    def high_byte(self, target):
        held = self.held.get(AX)
        if held is None or held.node.kind not in ("IDIV", "DIV") or held.node.size != "b":
            raise Unread("a high byte")
        held.node.rest = True
        self.store("b", target, Reg(AX, "b"))

    def store(self, size, target, source):
        if isinstance(source, Reg) and size == "b" and source.number < 8:
            source = Reg(source.home, "b")
        # x *= e with x in memory: the address serves twice (cgoper.c:258-290)
        if isinstance(target, Mem) and isinstance(source, Reg) and not self.is_var_register(source):
            held = self.held.get(source.home)
            tree = held.node if held and not held.taken else None
            if tree is not None and (tree.kind == "IMUL" or tree.kind in ("IDIV", "DIV") and tree.size == "b") \
                    and any(r != "bp" for r in target.registers):
                left = tree.kids[0]
                while left.kind in ("CBW", "ZX") and tree.size == "b":
                    left = left.kids[0]
                bases = [self.held.get(WORD[r]) for r in target.registers
                         if r != "bp" and not self.is_var_register(Reg(WORD[r], "w"))]
                key = target.key()
                for h in bases:
                    if h and h.aside is not None:
                        key = tuple(NAME[h.aside] if WORD[r] == h.web[2] else r for r in key[0]), *key[1:]
                if left.kind == "IND" and all(h and h.taken for h in bases) and left.key == key:
                    value = self.value_of(source)
                    return self.finish(Node("MULSET", size, left, tree.kids[1], op=value.kind,
                                            rest=getattr(value, "rest", False)), source)
        value = self.operand(source, size)
        if value.kind in ("IMUL", "IDIV", "DIV") and value.size == "b":
            left = value.kids[0]
            while left.kind in ("CBW", "ZX"):
                left = left.kids[0]
            if left.kind == "VAR" and left.place[0] in ("register", "frame"):
                home = target.home if isinstance(target, Reg) else FRAME + target.place
                self.same.append((left.unit, self.unit(home, define=True)))
                left.set = True
            return self.finish(Node("MULSET", size, left, value.kids[1], op=value.kind,
                                    rest=getattr(value, "rest", False)), source)
        if isinstance(target, Reg):
            place = self.variable(Reg(target.home, size if target.number < 8 else "w"), define=True)
            self.freed(target.home)
        else:
            place = self.operand(target, size, define=True)
            self.comma(place, value)
        if size == "w" and (self.frame["point"] == "O" or not isinstance(target, Reg) or target.home in (SI, DI)):
            value = self.through(value, source, None if isinstance(target, Reg) else "r")
        if value.kind == "IMUL" and size == "w" and place.kind == value.kids[0].kind == "VAR" and value.kids[0].place == place.place \
                and getattr(value.kids[0], "offset", 0) == getattr(place, "offset", 0):
            left, right = (kid.when() for kid in value.kids)
            # x *= e: e first, as in any assignment (cgoper.c:258).  Of x = x * e a word at an address is made in AX,
            # for it needs more than x (LABEL_REGISTER_NEED, flowblk.c:537)
            if left and (right and right[0] < left[0] or not right and value.kids[1].kind == "IND"):
                if place.place[0] in ("register", "frame"):
                    self.same.append((value.kids[0].unit, place.unit))
                    value.kids[0].set = True
                return self.finish(Node("MULSET", size, *value.kids, op="IMUL", rest=False), source)
        self.finish(Node("SET", size, place, value), source)

    def finish(self, node, source):
        self.root(node)
        if isinstance(source, Reg) and not self.is_var_register(source):
            held = self.held[source.home]           # the value of the assignment is still there
            node.time = self.time
            again = self.held[source.home] = Held(node, held.web, self.time)
            again.again, again.taken = True, 1

    def do_lea(self, line, size, target, source):
        """the address of an object of the frame (emitblk.c:317); any other is made with additions"""
        if not isinstance(source, tuple):
            raise Unread("a lea that is no object's address")
        if self.is_var_register(target, define=True):
            raise Unread("an address into a variable")
        self.wants_register(target, source)
        self.put(target, self.operand(source, "w"))

    def do_push(self, line, size, operand):
        if line.aside and operand.home in self.held:
            held = self.held[operand.home]
            self.pushed_at[id(held.node)] = self.time
            self.asides[id(held.node)] = operand.home
            return self.stack.append((held.node, held.web, self.time))
        node = self.operand(operand, "d" if size == "d" else "w")
        node.copy = self.through(node, operand)     # what it is if a call takes it
        node.half = size == "w" and self.low(node) is not node      # only its low word, if a call takes it
        node.late = line.late
        self.pushed_at[id(node)] = self.time
        web = None
        if isinstance(operand, Reg) and not self.is_var_register(operand):
            web = self.held[operand.home]
        if line.data or line.struct:
            node = getattr(node, "copy", node)
            if line.data and node.kind == "ADDR":
                node.size = "d"
            elif line.data:
                node = Node("FAR", "d", node)
            if line.struct:
                node = Node("STRUCT", "w", node, value=line.struct)
            self.pushed_at[id(node)] = self.time
        self.stack.append((node, web, self.time))

    def do_copy(self, line, size, count):
        """x = y of two structs: both addresses were pushed (cgexpr.c:876)"""
        if len(self.stack) < 2:
            raise Unread("a copy of nothing")
        (to, _, time), (from_, _, _) = self.stack[-2:]
        del self.stack[-2:]
        if to.size != "d" or from_.size != "d":
            raise Unread("a copy that takes half a far pointer")
        from_.before = self.said(time) + from_.before
        self.root(Node("COPY", "w", to, from_, value=count))

    def do_pop(self, line, size, target):
        if not self.stack:
            raise Unread("a pop of nothing")
        if not isinstance(target, Reg):
            raise Unread("a pop to memory")
        node, held, time = self.stack.pop()
        if held is None:
            raise Unread("a pop of something not saved")
        if id(node) in self.asides:             # the address of *p in *p *= e, in another register now
            keep = node.time, node.web
            back = self.put(target, node)
            back.taken, back.aside = 1, self.asides.pop(id(node))
            node.time, node.web = keep
            return None
        keep = node.time
        if node.kind == "VAR":                  # it would not be read before it is needed: a copy
            node = getattr(node, "copy", node)
        new = self.put(target, node)
        node.time, new.time = keep, held.time

    def do_call(self, line, size, target):
        through = None
        if reals.converts(line):
            return self.to_long(line, size)
        if not isinstance(target, tuple):       # a pointer: it is worked out after the arguments (cgcall.c:211)
            through = self.operand(target, "d" if line.name == "callf" else "w")
        block, count = self.blocks[self.b], 0
        there = sum(self.words(node) for node, _, _ in self.stack)
        for n in range(self.i + 1, len(block)):
            after = block[n]
            if off_the_stack(after) and n < self.i + 3 and count < there:
                if self.webs.uses_of.get((self.b, n, CX)) or self.is_variable(self.webs.of_def(self.b, n, CX)):
                    break
                count += 1
                self.skip += 1
                continue
            if after.name == "add" and isinstance(after.operands[0], Reg) and after.operands[0].number == 11 \
                    and not count:
                count = after.operands[1] // 2
                self.skip = 1
            break
        if count > there:
            raise Unread("a call that takes more than was pushed")
        words, count = count, 0
        while words > 0:
            count += 1
            words -= self.words(self.stack[-count][0])
        if words:
            raise Unread("a call that takes half a far pointer")
        taken = self.stack[len(self.stack) - count:]
        del self.stack[len(self.stack) - count:]
        for value, _, _ in taken:
            if getattr(value, "half", False):
                value.copy = self.low(getattr(value, "copy", value))
        for before, (value, _, _) in reversed(list(zip(taken, taken[1:]))):     # f((x = 5, y), z): after z was pushed
            value = getattr(value, "copy", value)
            value.before = self.said(before[2]) + value.before
        node = Node("CALL", "r" if line.real else "d" if size == "d" else "w", *[getattr(value, "copy", value) for value, _, _ in reversed(taken)],
                    symbol=None if through else target[1], through=through is not None)
        if through:
            node.kids.append(through)
        for r in (DX, BX, CX):
            old = self.held.pop(r, None)
            if old and not old.taken and not old.again:
                self.unread(old)
            self.freed(r)
        if line.real:
            self.lose(AX)
            if line.real == "unused":
                return self.root(node)
            node.time_made = self.time
            self.real(node)
            return None
        web = self.webs.of_def(self.b, self.i, AX)
        self.root(node)
        if self.is_variable(web):
            raise Unread("a call into a variable")
        self.put(Reg(AX, "w"), node)
        self.held[AX].again = True

    @staticmethod
    def words(node):
        return (node.value + 1) // 2 if node.kind == "STRUCT" else reals.BYTES[node.size] // 2 if node.kind == "RARG" else 1 + (node.size == "d" and not getattr(node, "half", False))

    do_callf = do_call

    def do_unused(self, line, size, operand):
        """the end of a ?: that is a statement (unused.py)"""
        self.root(self.value_of(operand, required=True))

    def do_nothing(self, line, size, operand):
        """a statement without code: `0;` (tails.py)"""
        self.root(Node("CONST", "w", value=0))

    def do_null(self, line, size, operand):
        """if (p): the two words with OR"""
        self.root(Node("NULL", "d", self.operand(operand, "d")))

    def taken(self, home):
        """the value of the register is read; a variable's is not on its way"""
        if home in self.held:
            self.held[home].taken = 1

    def do_cbw(self, line, size):
        node = self.value_of(Reg(AX, "b"), required=True)
        self.taken(AX)
        self.put(Reg(AX, "w"), Node("CBW", "w", node))

    def do_cwd(self, line, size):
        if self.frame["point"] == "O" and not self.webs.uses_of.get((self.b, self.i, DX)):
            self.now = line                     # a long of which only the low word goes on: the other was in 0 & x
            node = Node("CWD", "d", self.value_of(Reg(AX, "w"), required=True))
            self.taken(AX)
            self.put(Reg(AX, "w"), node)
            return
        node = self.value_of(Reg(AX, "w"), required=True, keep=True)
        self.held[DX] = Held(Node("HIGH", "w"), None, self.time)
        self.held[DX].taken = 1
        self.divide = True

    def do_imul(self, line, size, operand):
        left = self.value_of(Reg(AX, size), required=True)
        right = self.operand(operand, size)
        self.taken(AX)
        self.comma(left, right)
        self.put(Reg(AX, size), Node("IMUL", size, self.nought(left), right))
        self.freed(DX)

    def do_idiv(self, line, size, operand):
        self.division("IDIV", size, operand)

    def do_div(self, line, size, operand):
        self.division("DIV", size, operand)

    def division(self, kind, size, operand):
        left = self.value_of(Reg(AX, "w"), required=True)       # AX whole, also when it divides by a byte
        right = self.operand(operand, size)
        self.comma(left, right)
        if kind == "DIV" and size == "w":
            high = self.held.get(DX)
            if not high or high.node.kind != "CONST" or high.node.value:
                raise Unread("a division of 32 bits")
            high.taken = 1
        self.taken(AX)
        if size == "b":
            self.put(Reg(AX, "b"), Node(kind, "b", left, right))
            return
        rest = any(d[2] == DX for d in [(self.b, self.i, DX)] if self.webs.uses_of.get(d))
        node = Node(kind, "w", left, right, rest=rest)
        self.held.pop(DX, None)
        if rest:
            self.freed(AX)
            self.held.pop(AX, None)
            self.put(Reg(DX, "w"), node)
        else:
            self.freed(DX)
            self.put(Reg(AX, "w"), node)

    def do_xchg(self, line, size, first, second):
        a, b = self.held.get(first.home), self.held.get(second.home)
        if not a or not b or self.is_var_register(first) or self.is_var_register(second):
            raise Unread("an exchange with a variable")
        self.held[first.home], self.held[second.home] = b, a
        a.web, b.web = self.webs.of_def(self.b, self.i, second.home), self.webs.of_def(self.b, self.i, first.home)
        a.moved_from = b.moved_from = None

    def just_loaded(self, operand):
        """the instruction before took a variable to this register"""
        if not isinstance(operand, Reg) or self.is_var_register(operand):
            return False
        held = self.held.get(operand.home)
        return held is not None and held.loaded and held.time == self.time - 1 and held.key is not None and held.node.kind in ("VAR", "IND")

    def of_zero(self, first):
        """if (l & 1): the high word is `0 & x`, and OR with the low one has made that 0 (codepass.c:622)"""
        held = self.held.get(first.home) if self.frame["point"] == "O" and isinstance(first, Reg) else None
        if not held or held.node.kind != "AND" or not any(
                kid.kind == "IND" or kid.kind == "VAR" and kid.place[0] == "global" for kid in held.node.kids):
            return False
        long = self.masked(held.node)
        if long.size == "d":
            held.taken = 1
            self.root(Node("NULL", "d", long))
        return long.size == "d"

    def last_before_jump(self, block, i):
        return i + 2 == len(block) and block[i + 1].jump and block[i + 1].name != "jmp"

    def compare(self, kind, size, first, second):
        late = kind == "TEST" and isinstance(second, Mem) and self.just_loaded(first)
        left = self.operand(first, size)
        if isinstance(first, Reg) and not isinstance(second, tuple):
            left = self.nought(left)
        if size == "w":
            left = self.through(left, first, "r" if isinstance(second, Mem) else None)
        right = self.operand(second, size)
        self.comma(left, right)
        if late and left.kind in ("VAR", "IND"):    # of two in memory it is the second that TEST takes to a register
            left, right = right, left
        elif kind == "TEST" and self.is_var_register(first) and first.home not in (SI, DI):
            return self.root(Node(kind, size, left, right))     # a variable that was in memory then too (regvars.c:220)
        self.root(Node(kind, size, left, self.through(right, second) if size == "w" else right))

    def do_cmp(self, line, size, first, second):
        if isinstance(first, Reg) and not isinstance(second, Mem) and not self.is_var_register(first) \
                and self.held.get(first.home):
            self.assigned(self.held[first.home], self.items)
        self.compare("CMP", size, first, second)

    def do_test(self, line, size, first, second):
        self.compare("TEST", size, first, second)

    def do_neg(self, line, size, operand):
        self.unary("NEG", size, operand)

    def do_not(self, line, size, operand):
        self.unary("NOT", size, operand)

    def unary(self, kind, size, operand):
        if not isinstance(operand, Reg) or self.is_var_register(operand):
            raise Unread(kind + " in place")
        old = self.held.get(operand.home)
        self.again(operand, Node(kind, size, self.value_of(Reg(operand.home, size), required=True)), old)

    def again(self, operand, node, old):
        """the instruction left its result where its first operand was: if that came from another register, it
        may be for what is done with the result"""
        if old is None:
            raise Unread("a variable that is a long, in a register")
        old.taken = 1
        held = self.put(Reg(operand.home, node.size), node)
        held.moved_from, held.source, held.source_home, held.changed = \
            old.moved_from, old.source, old.source_home, True

    def binary(self, line, name, size, operands, block, i):
        first = operands[0]
        second = operands[1] if len(operands) > 1 else None
        same = isinstance(first, Reg) and isinstance(second, Reg) and first.number == second.number
        if same and name == "or" and self.last_before_jump(block, i):
            if not self.is_var_register(first) and self.held.get(first.home):
                self.assigned(self.held[first.home], self.items)
            node = self.operand(first, size)
            return self.root(Node("CMP", size, node, Node("CONST", size, value=0)))
        if name == "or" and size == "w" and second == 0 and self.last_before_jump(block, i) and self.of_zero(first):
            return None
        if same and name == "xor":
            if self.is_var_register(first, define=True):
                return self.store(size, first, 0)
            self.wants_register(first, 0)
            return self.put(first, self.with_dropped(Node("CONST", size, value=0)))
        if name == "sbb":
            held = self.held.get(first.home)
            following = block[i + 1:i + 2]
            if not same or not held or held.taken or held.node.kind != "NEG" or not following \
                    or following[0].name != "inc":
                raise Unread("sbb")
            node = held.node.kids[0]
            held.taken = 1
            self.skip = 1
            return self.put(first, Node("LNOT", "w", node))
        bits = 0xFF if size == "b" else 0xFFFF
        in_place = not isinstance(first, Reg) or self.is_var_register(first)
        kind = {"inc": "ADD", "dec": "SUB"}.get(name, name.upper())
        if name in ("inc", "dec"):
            value = line.repeat if in_place or name == "inc" or line.repeat == 2 else -line.repeat & 0xFFFF
            if not in_place and line.repeat < 2:
                kind = "ADD"                    # x - c is x + -c (simplify.c:512); x + -2 is an ADD (emitinsn.c:228)
            source = Node("CONST", size, value=value)
        elif name in ("shl", "shr", "sar"):
            source = Node("CONST", "b", value=line.repeat) if isinstance(second, int) else None
        elif name in ("add", "sub") and isinstance(second, int) and in_place and size == "w":
            source = Node("CONST", "w", value=second)   # p++, of whatever has that size
        else:
            source = None
        if in_place:
            if source is not None and kind in ("ADD", "SUB") and self.after_reading(first, kind, size, source):
                return None
            if source is None:
                source = self.operand(second, "b" if name in ("shl", "shr", "sar") else size,
                                      required=name in ("shl", "shr", "sar"))
                if name not in ("shl", "shr", "sar") and size == "w":
                    source = self.through(source, second, None if isinstance(first, Reg) else "r")
            elif isinstance(second, int) and name not in ("inc", "dec", "shl", "shr", "sar"):
                source = Node("CONST", size, value=second)
            target = self.operand(first, "d" if line.wide and self.is_far(first) else size, define=True) if not isinstance(first, Reg) else \
                self.variable(Reg(first.home, size if first.number < 8 else "w"), define=True)
            if name in ("inc", "dec") and target.kind == "VAR" and self.items and isinstance(self.items[-1], Node):
                for node in nodes_of(self.items[-1]):   # it may be the x-- of what was said before: x counts a register
                    if node.kind == "VAR" and node.place == target.place and not getattr(node, "set", False):      # (HOIST_SIDE_EFFECTS)
                        node.stepped = True
            return self.root(Node("OPSET", size, target, source, op=kind,
                                  key=first.key() if isinstance(first, Mem) else ("r", first.home)))
        if source is None:
            if name in ("shl", "shr", "sar"):
                source = self.operand(second, "b", required=True)
            else:
                source = self.operand(second, size)
                size = "w" if size == "d" else size     # an int and then a far pointer (pairs.py)
                if name in ("and", "or", "xor"):
                    source = self.nought(source)
                if size == "w":
                    source = self.through(source, second)
        old = self.held.get(first.home)
        value = self.value_of(Reg(first.home, size), required=True)
        if value.size == "d" and (name in ("shl", "shr", "sar") or name in ("and", "or", "xor") and not self.goes_on(first.home)):
            # no far pointer has such an op: it is the low word of a long
            value = Node("LOW", "w", value)
        self.comma(value, source)
        if value.kind == "LOW" or value.size == "d":
            whole = value.kids[0] if value.kind == "LOW" else value
        else:
            whole = None
        if whole and self.frame["point"] == "O" and name in ("and", "or", "xor") and self.goes_on(first.home):
            source = Node("ZL", "d", source) if kind == "AND" and source.kind != "CONST" and self.goes_on(first.home, True) else self.whole(source, kind)
            if source.kind == "CONST" and self.goes_on(first.home, True):
                source.value &= 0xFFFF
            return self.again(first, Node("L" + kind, "d", whole, source), old)
        if kind in ("ADD", "AND") or kind in ("OR", "XOR") and (
                size == "w" or value.time is not None and (source.when() or (0,))[0] > value.time):
            value = self.nought(value)          # 0 ^ x stays when they are bytes (codepass.c:643)
        return self.again(first, Node(kind, wider(value, source) if size == "w" else size, value, source), old)

    @staticmethod
    def masked(node):
        """n & l of a word n and a long l, whose high word is a 0 that comes from there (codepass.c:617)"""
        if node.kind != "AND" or node.size != "w":
            return node
        for n in (1, 0):
            value, mask = node.kids[n], node.kids[1 - n]
            if value.kind == "LOW":
                value = value.kids[0]
            elif value.size == "d":
                pass
            elif value.kind in ("VAR", "IND") and value.size == "w":
                value.size = "d"
            else:
                continue
            if mask.kind == "CONST":
                mask.size, mask.value = "d", mask.value & 0xFFFF
            else:
                mask = Node("ZL", "d", mask)
            whole = Node("LAND", "d", *([mask, value] if n else [value, mask]))
            whole.time, whole.web, whole.before = node.time, node.web, node.before
            return whole
        return node

    def goes_on(self, home, alone=False):
        """the register, that has the low word of a pair, is still one after this instruction; alone: with a 0"""
        if alone:
            return any(isinstance(operand, Reg) and operand.home == home and self.blocks[b][i].how.get(n) == 0 for b, i, *_ in
                       self.webs.uses_of.get((self.b, self.i, home), ()) for n, operand in enumerate(self.blocks[b][i].operands))
        return any(self.blocks[b][i].size in "dl" for b, i, *_ in self.webs.uses_of.get((self.b, self.i, home), ()))

    def whole(self, node, kind):
        """the long that changes only the low word of another: with -O the other op, of `x | 0` or `x & -1`, is not made
        (codepass.c:622-660)"""
        if node.kind == "CONST":
            node.size, node.value = "d", node.value & 0xFFFF | (0xFFFF0000 if kind == "AND" else 0)
            return node
        if kind == "AND":
            raise Unread("and of the low word of a long")
        return Node("ZL", "d", node)

    def is_far(self, mem):
        """what is in this place now is a far pointer: the same place can be an int's in another block of the C"""
        if mem.registers != ("bp",):
            return True
        home, webs = FRAME + mem.place, self.webs
        if not hasattr(self, "wide"):
            self.wide, self.narrow = set(), set()
            for (b, i, r), _ in webs.use.items():
                line = self.blocks[b][i]
                if r > NO_REGISTER and not line.wide:
                    (self.wide if line.size == "d" else self.narrow).add((r, webs.of_use(b, i, r)))
            for (b, i), (_, defs, _) in webs.effects.items():
                line = self.blocks[b][i]
                for r in defs:
                    if r is not None and r > NO_REGISTER and not line.wide:
                        (self.wide if line.size == "d" else self.narrow).add((r, webs.of_def(b, i, r)))
        return (home, webs.of_use(self.b, self.i, home)) in self.wide or all(place != home for place, _ in self.narrow)

    def after_reading(self, target, kind, size, step):
        """x++ whose old value is wanted: it was read, and still waits (cgexpr.c:1023-1048)"""
        key = target.key() if isinstance(target, Mem) else ("r", target.home)
        for held in self.held.values():
            node = held.node
            if held.taken or held.key != key or node.kind not in ("VAR", "IND") or held.time != self.time - 1:
                continue
            if isinstance(target, Mem) and target.registers and target.registers != ("bp",):
                if not all(self.is_var_register(Reg(WORD[r], "w")) or self.held.get(WORD[r]) and self.held[WORD[r]].taken
                           for r in target.registers):
                    continue
            node_time = node.time
            size = "d" if node.size == "d" else size
            place = Node(node.kind, size, *node.kids)
            place.__dict__.update({k: v for k, v in node.__dict__.items() if k not in ("kids", "time", "size")})
            node.__dict__.clear()
            node.__dict__.update(Node("POST", size, place, step, op=kind).__dict__)
            node.time = node_time
            if place.kind == "VAR" and place.place[0] in ("register", "frame"):
                self.same.append((place.unit, self.unit(place.unit[2], define=True)))
                place.set = True
            if held.web is not None and not self.webs.uses_of.get(held.web) and held.web[2:] == (BX,):
                held.taken = 1
                self.root(Node("IND", {2: "w", 4: "d"}.get(step.value, "b"), node, key=None, far=size == "d"))
            return True
        return False


def of_address(node):
    """an int added to the address of something, that has DS or SS as its segment"""
    kinds = [kid.kind for kid in node.kids]
    return node.kind in ("ADD", "SUB") and ("ADDR" in kinds or any(map(of_address, node.kids))) and not any(
        kid.size == "d" and kid.kind != "ADDR" and not of_address(kid) for kid in node.kids)


def wider(*nodes):
    """what is added to a far pointer gives one"""
    return "d" if any(node.size == "d" for node in nodes) else "w"


# ---------------------------------------------------------------- the front end again

class Op:
    __slots__ = ("code", "flags", "fields")

    def __init__(self, code, flags, **fields):
        self.code, self.flags, self.fields = code, flags, fields


class Block:
    def __init__(self, kind, first, flags=0, scope=None):
        self.kind, self.first, self.count, self.jump, self.target, self.flags = kind, first, 0, 0, None, flags
        self.scope = scope          # of a scope's start, the one it is in; of its end, its start
        self.cases = []             # of a switch: (value, label)


# OPERATOR_CLASS_TABLE and REGISTER_NEED_TABLE (flowblk.c:514): 0 for a leaf, 1 or 2 for an operator, 5 for a call
def table_need(node, leaf=None):
    own = own_need(node)
    return own if leaf is None else max(own, 1) if leaf else min(own, 1)


def own_need(node):
    kind, word = node.kind, node.size != "b"
    if kind in ("VAR", "CONST", "ADDR", "RCONST", "RDUP"):
        return int(in_frame(node))
    if kind in ("CALL", "COPY", "STRUCT", "FTOL"):
        return 5
    if kind == "OPSET" and node.op in ("SHL", "SHR", "SAR") or kind == "MULSET" \
            or kind in ("IMUL", "IDIV", "DIV", "SHL", "SHR", "SAR"):
        return 2 if word else 1
    if kind == "JOIN":
        return 1 if truth(node) else 0
    if kind in ("LMUL", "LDIV", "LUDIV", "LMOD", "LUMOD", "LSHL", "LSHR", "LSAR"):
        return 5
    if kind in ("NULL", "LCMP"):                # the kind of the table is that of the result, an int
        return 1
    return 2 if node.size == "d" else 1


def in_frame(node):
    """the address of a local or a parameter needs a register (LABEL_REGISTER_NEED, flowblk.c:566)"""
    return node.kind == "ADDR" and node.place[0] == "object"


def truth(node):
    """a comparison used as a value is ?1:0 (cgexpr.c:500)"""
    return [kid.kind == "CONST" and kid.value for kid in node.kids] == [1, 0]


def need(node, leaf=0):
    """LABEL_REGISTER_NEED (flowblk.c:528), without the sign: the least, or with leaf=1 the most.  Under a
    conversion that makes no op a node counts as 1 in its parent, whatever it is"""
    kids, own = node.kids, own_need(node)
    if node.before:
        return max(need_of_value(node, kids, own, leaf), *(need(said, leaf) for said in node.before))
    return need_of_value(node, kids, own, leaf)


def need_of_value(node, kids, own, leaf):
    if node.kind in ("VAR", "CONST", "RCONST", "RDUP"):
        return int(leaf and getattr(node, "stepped", False))
    if node.kind == "ADDR":
        return leaf or own
    if node.kind == "SHL" and not leaf:
        own = 1                                 # the index of a pointer has a pointer's kind
    if node.kind == "JOIN":
        return max([own, 1] + [need(kid, leaf) for kid in kids]
                   + [need(x, leaf) for x in node.condition if isinstance(x, Node)])
    if node.kind == "CALL":
        return max([own] + [need(kid, leaf) for kid in kids])
    if len(kids) == 1:
        return max(own, need(kids[0], leaf))
    if node.kind == "COPY":
        return 5
    left, right = (need(kid, leaf) for kid in kids)
    if node.kind == "POST":
        left += own
    return max(right, left, own, min(right + table_need(kids[0], leaf), left + table_need(kids[1], leaf)))


def plain_need(node):
    """the same with no conversion"""
    kids, own = node.kids, own_need(node)
    if len(kids) != 2 or node.kind in ("JOIN", "CALL"):
        return max([own] + [plain_need(kid) for kid in kids])
    left, right = plain_need(kids[0]), plain_need(kids[1])
    return max(right, left, own, min(right + own_need(kids[0]), left + own_need(kids[1])))


def empty(name, types):
    """a definition of a function for the sake of those that call it: with far code TCC makes `push cs` and a near call to what it has
    already in the file"""
    return f"{name}({', '.join(one if one == '...' else f'{one} p{n}' for n, one in enumerate(types))}) {{ }}"


class About:
    """what the C says and the state does not hold: sizes, of each array in the frame, by its number in the table;
    prototypes, the types of the arguments of a function, when one is a char, by its number too; returns, the type;
    loops, with -G, what each is (weights.py), by the number of its label"""
    def __init__(self, sizes=(), prototypes=(), returns="int"):
        self.sizes, self.prototypes, self.returns, self.loops = dict(sizes), dict(prototypes), returns, {}
        self.defined = set()                    # the names of the functions that have to be defined before this one
        self.nothing = "void"                   # what stands for the parameters when none is seen


class Writer(reals.Ops):
    def __init__(self, reader, codes, variables=None):
        """variables: piece -> its variable; without them each piece is one"""
        self.reader, self.code, self.owners = reader, codes, variables
        self.ops, self.blocks = [None], []
        self.names = {number: name for name, number in codes.items()}
        self.literals, self.outer, self.statement = [], None, None          # reals.py
        self.floating_arguments = self.gives_real = False
        self.vars, self.order = {}, []
        self.scope = None           # the block of the C that is open
        self.char = False           # the function returns a char
        self.calls = {}             # symbol -> the pushes of each call, the first argument first
        self.high = Highs(self)         # the op of a low word -> the one of its high word
        self.after = None           # the end of p != q, where the high words jump out of p == q
        self.below = None           # the jump after the low words of two longs
        self.large, self.far_code = reader.frame["large"], reader.frame["code"]
        self.about = About()
        self.functions = reader.frame.get("functions", "").split(",")       # those whose address is taken
        self.defined = reader.frame.get("defined", "").split(",")           # those defined before in the same file

    # ---- ops (codenode.c)
    def new(self, name, flags=0, left=0, right=0):
        """NEW_CODE_NODE: what an op does to its operands' flags"""
        if left and name in ("MOV_W", "MOV_B"):
            self.ops[left].flags |= 4
        if left and flags & 2:
            self.ops[left].flags |= 1
        for operand in (left, right):
            if operand:
                self.ops[operand].flags |= 8
        self.ops.append(Op(self.code[name], flags, left=left, right=right))
        return len(self.ops) - 1

    def owner(self, node):
        if node.place[0] == "global" or not self.owners and node.place[0] == "object":
            return node.place
        return self.owners[node.piece] if self.owners else ("piece", node.piece)

    def leaf(self, name, var, offset):
        self.ops.append(Op(self.code[name], 0, var=self.entry(var), offset=offset & 0xFFFF))
        return len(self.ops) - 1

    def constant(self, name, low, high=0):
        self.ops.append(Op(self.code[name], 0, low=low, high=high))
        return len(self.ops) - 1

    def entry(self, place):
        """FIND_OR_ADD_VARIABLE (regvars.c:105): the entry is made at the first use"""
        if place not in self.vars:
            self.vars[place] = {"access": 0, "sizes": set(), "offset": False, "zx": False, "scope": self.scope}
            self.order.append(place)
        return place

    # ---- expressions (cgexpr.c, cgoper.c, cgcall.c)
    def pair(self, left, right, assignment=False, copied=False, byte=False, back=False):
        """both operands, in the order of LABEL_REGISTER_NEED (cgoper.c:67-75).  byte: of an op of bytes, for which an
        int is made a char without an op.  back: of x /= y, that is made in the order of an assignment"""
        a, b = left.when(), right.when()
        if copied and left.kind == "IND":       # its address is made here, and it is read later
            a = left.kids[0].when()
        if a is not None and b is not None and a[0] != b[0]:
            first = a[0] < b[0]                 # the instructions show it
            most = [max(need(kid, 1), byte and kid.kind == "VAR" and kid.size == "w") for kid in (left, right)]
            early, late = (a[1], b[1]) if first else (b[1], a[1])
            other = most[0] + (not assignment) <= need(right) if first else most[1] + (assignment or back) <= need(left)
            if other and not self.reader.as_it_is(early, late):
                from_ = [self.reader.origin(web) for web in (early, late)]      # and the front end would not: they are two
                raise IsVariable(*(web for web in from_ if web), early, late, order=True)       # statements
        else:
            a, b = plain_need(left), plain_need(right)
            first = a > b or a == b and not assignment
        if first:
            x = self.gen(left)
            return x, self.gen(right)
        y = self.gen(right)
        return self.gen(left), y

    def gen(self, node):
        for said in node.before:
            self.gen(said)
        if node.size in reals.BYTES or node.kind in reals.KINDS:
            return self.gen_real(node, node is not self.statement)
        if node.kind == "SWITCH":               # stmtc.c:717, flowblk.c:438
            value = self.gen(node.kids[0])
            self.selector, self.cases = (value, self.high[value] if node.size == "d" else 0), []
            self.unsigned = node.unsigned
            return value
        if node.kind in LONG or node.kind == "OPSET" and node.op in LONG or node.kind == "POST" and node.op in LONG:
            return self.gen_long(node)
        if node.size == "d" and node.kind not in ("IND", "JOIN", "CMP"):
            return self.gen_far(node)
        kind, size = node.kind, "_W" if node.size == "d" else "_" + node.size.upper()
        if kind == "COPY":
            return self.copy_struct(node)
        if kind == "LOW":
            return self.gen(node.kids[0])
        if kind == "UPPER":
            return self.high[self.gen(node.kids[0])]
        if kind == "VAR" and getattr(node, "upper", False):
            high = self.leaf("VAR_HIGH_W", self.owner(node), 2)
            self.leaf("VAR_W", self.owner(node), 0)
            return high
        if kind == "VAR":
            return self.leaf("VAR" + size, self.owner(node), getattr(node, "offset", 0))
        if kind == "CONST":
            low = node.value & 0xFFFF           # -1 is FFFFh in a byte too: DEC, not ADD
            return self.constant("CONST" + size, low, 0xFFFF * (low > 0x7FFF))      # a long, the high word is the sign
        if kind == "NOTHING":
            return self.constant("CONST_W", 5)
        if kind == "ADDR":
            return self.leaf("ADDR_OFF", self.owner(node), node.offset)
        if kind == "IND":
            where = node.kids[0]
            if where.kind == "OPSET" and where.size == "d" and where.op in ("ADD", "SUB") and getattr(node, "far", False):
                left, right = self.pair(*where.kids, assignment=True)       # *++p: GEN_DEREF_FAR_ADD_ASSIGN, cgexpr.c:197
                self.new(where.op + "_W", 2, left, right)
                segment = self.new("COPY_W", 0, self.high[left])
                place = self.both(self.new("COPY_ANY_W", 0, left), segment)
            else:
                place = self.gen(where)
            segment = self.high[place] if getattr(node, "far", False) else 0
            high = self.new("IND_W_NEXT", 0, place, segment) if node.size == "d" else 0
            value = self.new("IND" + size, 0, place, segment)
            return self.both(value, high) if high else value
        if kind in ("NEG", "NOT"):
            return self.new(kind + size, 0, self.gen(node.kids[0]))
        if kind == "CBW":
            return self.new("CBW", 0, self.gen(node.kids[0]))
        if kind == "ZX":
            return self.new("MOV_W_B", 0, self.gen(node.kids[0]))
        if kind == "LNOT":                      # cgoper.c:332
            value = self.gen(node.kids[0])
            if node.kids[0].size == "b":
                self.new("CBW", 0, value)
            value = self.new("NEG_W", 0x10, value)
            value = self.new("SBB_W", 0x20, value, value)
            return self.new("INC_W", 0, value)
        if kind == "CALL":
            return self.call(node)
        if kind == "JOIN":
            return self.join(node)
        if kind == "SET":
            place, value = node.kids
            if value.kind in ("IDIV", "DIV") and value.kids[0].kind == place.kind and (
                    place.kind != "VAR" or place.place == value.kids[0].place):
                value.back = True
            left, right = self.pair(*node.kids, assignment=True, byte=node.size == "b")
            return self.new("MOV" + size, 2, left, right)
        if kind == "OPSET":
            left, right = self.pair(*node.kids, assignment=True, byte=node.size == "b")
            return self.new(node.op + size, 2, left, right)
        if kind == "MULSET":
            return self.multiply_assign(node)
        if kind == "POST":                      # cgexpr.c:1023
            left = self.gen(node.kids[0])
            right = self.gen(node.kids[1])
            value = self.new("COPY" + size, 0, left)
            self.new(node.op + size, 2, left, right)
            return value
        if kind in ("CMP", "TEST"):             # the left one first (cgexpr.c:651-664)
            left = self.gen(node.kids[0])
            if node.size == "d":                # the high words first, in a block of their own (cgexpr.c:670)
                right = self.gen(node.kids[1])
                self.new("CMP_W", 0, self.high[left], self.high[right])
                if self.comes and self.comes.kind == 11:
                    label = self.comes.label or self.label_of(self.comes)
                else:
                    label = self.after = Block(3, len(self.ops))
                self.jump(11, label)
                self.blocks[-1].flags = 8       # CNF_PENDING
                return self.new("CMP_W", 0, left, right)
            return self.new(kind + size, 0, left, self.gen(node.kids[1]))
        if kind == "IMUL":                      # the first made is the left one (cgoper.c:172)
            left = self.gen(node.kids[0])
            return self.new("IMUL_W", 0, left, self.gen(node.kids[1]))
        if kind == "IDIV":                      # cgoper.c:191
            left, right = self.pair(*node.kids, back=hasattr(node, "back"))
            self.new("CWD", 0x10, left)
            return self.new("IDIV_REM_W" if node.rest else "IDIV_W", 0x20, left, right)
        if kind == "DIV":                       # cgoper.c:195
            left, right = self.pair(*node.kids, back=hasattr(node, "back"))
            self.new("TO_AX_DX", 0x10, 0, self.constant("CONST_W", 0))
            return self.new("DIV_REM_W" if node.rest else "DIV_W", 0x20, left, right)
        left, right = self.pair(*node.kids, byte=node.size == "b")
        return self.new(kind + size, 0, left, right)

    def gen_long(self, node):
        """GENERATE_OPERATOR (cgoper.c:54) of two words"""
        kind, kids = node.kind, node.kids
        if kind in ("ZL", "UP"):                # one of the words is 0 (CONVERT_VALUE, cgexpr.c; generate_long_shift)
            value = self.gen(kids[0])
            zero = self.constant("CONST_W", 0)
            return self.both(value, zero) if kind == "ZL" else self.both(zero, value)
        if kind == "CWD":
            low = self.new("CWD", 0x10, self.gen(kids[0]))
            return self.both(low, self.new("FROM_DX"))
        if kind == "LNEG":
            low = self.gen(kids[0])
            high, low = self.new("NEG_W", 0, self.high[low]), self.new("NEG_W", 0x10, low)
            return self.both(low, self.new("SBB_W", 0x20, high, self.constant("CONST_W", 0)))
        if kind == "LNOT_":
            value = self.gen(kids[0])
            low = self.new("NOT_W", 0, value)
            return self.both(low, self.new("NOT_W", 0, self.high[value]))
        if kind == "LCMP":
            return self.compare_long(node)
        if kind == "POST":                      # cgexpr.c:1023
            if kids[1].kind == "CONST":         # the number is made before the copies
                left, right = self.gen(kids[0]), self.gen(kids[1])
            else:
                left, right = self.pair(*kids)
            value = self.new("COPY_W", 0, left)
            high = self.new("COPY_ANY_W", 0, self.high[left])
            self.two(node.op, 2, left, right)
            return self.both(value, high)
        if kind == "OPSET":
            left, right = self.pair(*kids, assignment=True)
            low = self.two(node.op, 2, left, right)
            self.high[low] = self.high[left]
            return low
        if kind in ("LSHL", "LSAR", "LSHR") and kids[1].kind == "CONST" and kids[1].value == 1:
            value = self.gen(kids[0])
            count = self.constant("CONST_B", 1)
            if kind == "LSHL":
                low = self.new("SHL_W", 0x10, value, count)
                return self.both(low, self.new("RCL", 0x20, self.high[value], count))
            high = self.new(kind[1:] + "_W", 0x10, self.high[value], count)
            return self.both(self.new("RCR", 0x20, value, count), high)
        if kind == "LSUB" and getattr(node, "apart", False):        # p - q (cgoper.c:383)
            left, right = self.pair(*(kid.kids[0] for kid in kids))
            above = self.constant("CONST_W", 0), self.constant("CONST_W", 0)
            return self.both(self.new("SUB_LOW_W", 0x10, left, right), self.new("SBB_W", 0x20, *above))
        if kind in ("LADD", "LSUB", "LAND", "LOR", "LXOR"):
            return self.two(kind, 0, *self.pair(*kids))
        if kind == "LMUL":                      # what is made first goes to BX:CX
            other = self.gen(kids[1])
            value = self.gen(kids[0])
            self.new("TO_AX_DX", 0, value, self.high[value])
            self.new("TO_BX_CX", 0, other, self.high[other])
        elif kind in ("LSHL", "LSAR", "LSHR"):
            left, right = self.pair(*kids, back=hasattr(node, "back"))
            for name, low in (("TO_AX_DX", left), ("TO_CL", right))[::1 if left < right else -1]:
                self.new(name, 0, low, self.high[low] if name == "TO_AX_DX" else 0)
        else:
            self.constant("LOST_REGS", 0x55)
            for kid in (kids[1], kids[0]):
                value = self.gen(kid)
                self.new("PUSH_W", 0, self.high[value])
                self.new("PUSH_W", 0, value)
        name = {"LMUL": "lxmul", "LSHL": "lxlsh", "LSAR": "lxrsh", "LSHR": "lxursh"}.get(kind, kind.lower())
        place = ("global", ("F_" if self.far_code else "N_") + name + "@")
        self.leaf("CALL_FAR" if self.far_code else "CALL_NEAR", place, 0x55)
        self.vars[place]["call"] = True
        if kind in ("LDIV", "LUDIV", "LMOD", "LUMOD"):
            self.constant("CALLEE_POPPED", 8)
        low = self.new("FROM_AX")
        return self.both(low, self.new("FROM_DX"))

    def two(self, kind, flags, left, right):
        """the same op of the low words and of the high ones, with the carry"""
        names = {"LADD": ("ADD_LOW_W", "ADC_W"), "LSUB": ("SUB_LOW_W", "SBB_W")}.get(kind, (kind[1:] + "_W",) * 2)
        carry = (0x10, 0x20) if kind in ("LADD", "LSUB") else (0, 0)
        low = self.new(names[0], flags | carry[0], left, right)
        return self.both(low, self.new(names[1], flags | carry[1], self.high[left], self.high[right]))

    def compare_long(self, node):
        """the high words first, and the low ones, that have no sign, in another block (cgexpr.c:671-710)"""
        left = self.gen(node.kids[0])
        right = self.gen(node.kids[1])
        self.new("CMP_W", 0, self.high[left], self.high[right])
        jump = self.comes
        if not jump or jump.kind < 2:
            raise Unread("a comparison that nobody reads")
        target, after = jump.label or self.label_of(jump), Block(3, len(self.ops))
        first, second = {10: (11, 0), 11: (11, 0), 2: (2, 11), 4: (4, 11), 3: (3, 11), 5: (5, 11),
                         6: (2, 3), 8: (4, 5), 7: (3, 2), 9: (5, 4)}[jump.kind]
        self.jump(first, after if jump.kind == 10 else target)
        self.blocks[-1].flags = 8               # CNF_PENDING
        if second:
            block = Block(0, len(self.ops))
            block.jump, block.target = second, after
            self.blocks.append(block)
        self.after, self.below = after, {2: 4, 3: 5, 6: 8, 7: 9}.get(jump.kind, jump.kind)
        return self.new("CMP_W", 0, left, right)

    def both(self, low, high):
        self.high[low] = high
        return low

    def segment(self, node):
        """the register that has the segment of an address: SS of what is in the frame"""
        inside = any(in_frame(one) for one in nodes_of(node))
        self.ops.append(Op(self.code["REG_W"], 0, word1=pairs.SS if inside else pairs.DS, word2=0))
        return len(self.ops) - 1

    def gen_far(self, node):
        """a far pointer: the op of its low word, and self.high has that of the other (cgoper.c)"""
        kind, kids = node.kind, node.kids
        if kind == "VAR":
            high = self.leaf("VAR_HIGH_W", self.owner(node), getattr(node, "offset", 0) + 2)
            return self.both(self.leaf("VAR_W", self.owner(node), getattr(node, "offset", 0)), high)
        if kind == "CONST":
            high = self.constant("CONST_W", node.value >> 16 & 0xFFFF)
            return self.both(self.constant("CONST_W", node.value & 0xFFFF, node.value >> 16 & 0xFFFF), high)
        if kind == "ADDR":
            high = self.segment(node) if in_frame(node) else self.leaf("ADDR_SEG", self.owner(node), 0)
            return self.both(self.leaf("ADDR_OFF", self.owner(node), node.offset), high)
        if kind == "CALL":
            return self.call(node)
        if kind == "FAR":                       # a near address made far: DS or SS comes after it
            low = self.gen(kids[0])
            return self.both(low, self.segment(kids[0]))
        if kind == "NULL":
            low = self.gen(kids[0])
            return self.new("OR_W", 0, low, self.high[low])
        if kind == "SET":
            place, value = kids                 # x >>= y too has the order of an assignment (EXPAND_COMPOUND_ASSIGN, exprmake.c:195)
            if value.kind in ("LSHL", "LSAR", "LSHR") and value.kids[0].kind == place.kind and (
                    place.kind != "VAR" or place.place == value.kids[0].place):
                value.back = True
            left, right = self.pair(*kids, assignment=True)
            low = self.new("MOV_W", 2, left, right)
            return self.both(low, self.new("MOV_W", 2, self.high[left], self.high[right]))
        if kind == "OPSET":
            left, right = self.pair(*kids, assignment=True)
            return self.both(self.new(node.op + "_W", 2, left, right), self.high[left])
        if kind == "POST":
            left, right = self.gen(kids[0]), self.gen(kids[1])
            value = self.new("COPY_W", 0, left)
            self.new(node.op + "_W", 2, left, right)
            return self.both(value, self.high[left])
        if kind in ("ADD", "SUB"):
            left, right = self.pair(*kids)
            low = self.new(kind + "_W", 0, left, right)
            return self.both(low, self.high.get(left) or self.high.get(right) or self.segment(node))
        raise Unread(f"{kind} of a far pointer")

    def multiply_assign(self, node):
        """*=, and /= and %= of bytes, done in a register (cgoper.c:258-290)"""
        size = "_" + node.size.upper()
        left, right = self.pair(*node.kids, assignment=True, copied=True)
        copy = self.new("COPY" + size, 0, left)
        if node.op == "IMUL":
            value = self.new("IMUL" + size, 0, copy, right)
        elif node.op == "IDIV":
            self.new("CBW", 0x10, copy)
            value = self.new("IDIV_REM_B" if node.rest else "IDIV_B", 0x30 if node.rest else 0x20, copy, right)
        else:
            value = self.new("DIV_B", 0, self.new("MOV_W_B", 0, copy), right)
        if node.op != "IMUL" and node.rest:
            self.ops.append(Op(self.code["REG_B"], 0, word1=AH, word2=0))
            value = len(self.ops) - 1
        result = self.new("MOV" + size, 2, left, value)
        self.ops[left].flags &= ~4
        return result

    def register_word(self, number):
        self.ops.append(Op(self.code["REG_W"], 0, word1=number, word2=0))
        return len(self.ops) - 1

    def library(self, name, lost):
        place = ("global", ("F_" if self.far_code else "N_") + name + "@")
        self.leaf("CALL_FAR" if self.far_code else "CALL_NEAR", place, lost)
        self.vars[place]["call"] = True

    def copy_struct(self, node):
        """GENERATE_STRUCT_ASSIGN (cgexpr.c:876)"""
        self.constant("LOST_REGS", LOST)
        for kid in node.kids:
            value = self.place_of_struct(kid)
            self.new("PUSH_W", 0, self.high[value])
            self.new("PUSH_W", 0, value)
        self.new("TO_BX_CX", 0, 0, self.constant("CONST_W", node.value))
        self.library("scopy", 0x1040)
        return self.constant("CALLEE_POPPED", 8)

    def place_of_struct(self, node):
        """a far pointer to it: of an address the offset is the first op"""
        if node.kind != "ADDR":
            return self.gen(node)
        for said in node.before:
            self.gen(said)
        low = self.leaf("ADDR_OFF", self.owner(node), node.offset)
        return self.both(low, self.segment(node) if in_frame(node) else self.leaf("ADDR_SEG", self.owner(node), 0))

    def push_struct(self, node):
        """PUSH_STRUCT_VALUE (cgexpr.c:856)"""
        value = self.place_of_struct(node.kids[0])
        self.new("TO_AX_DX", 0, value, self.high[value])
        self.new("TO_BX_CX", 0, 0, self.constant("CONST_W", node.value))
        self.library("spush", 0x1050)
        return self.constant("CALLEE_POPPED", -node.value & 0xFFFF)

    def call(self, node):
        """cgcall.c:343-412: the last argument first, and then the pointer of a call through one (cgcall.c:209)"""
        self.constant("LOST_REGS", LOST)
        pushes, arguments = [], node.kids[:-1] if node.through else node.kids
        for argument in reversed(arguments):
            if argument.kind == "STRUCT":
                for said in argument.before:
                    self.gen(said)
                pushes.insert(0, self.push_struct(argument))
                continue
            if argument.kind == "RARG":
                for said in argument.before:
                    self.gen(said)
                pushes.insert(0, self.push_real(argument))
                continue
            if argument.size == "d" and argument.kind == "ADDR":        # an address goes at once (cgcall.c:81)
                self.new("PUSH_W", 0, self.segment(argument) if in_frame(argument) else self.leaf("ADDR_SEG", self.owner(argument), 0))
                self.new("PUSH_W", 0, self.leaf("ADDR_OFF", self.owner(argument), argument.offset))
                self.high[self.ops[-1].fields["left"]] = len(self.ops) - 3
                pushes.insert(0, len(self.ops) - 1)
                continue
            near = argument.size == "d" and of_address(argument) and not getattr(argument, "late", False)
            if near:                            # and its segment, when more is added to it
                self.new("PUSH_W", 0, self.segment(argument))
                pushed = len(self.ops) - 2
            value = self.gen(argument)
            if near and self.high.get(value) == len(self.ops) - 1 == value + 1:     # it is made once
                self.ops.pop()
                self.high[value] = pushed
            if argument.size == "d" and not near:
                self.new("PUSH_W", 0, self.high[value])
            self.new("PUSH_B" if argument.size == "b" else "PUSH_W", 0, value)
            pushes.insert(0, len(self.ops) - 1)
        if node.through:
            self.constant("CALL_REGS", LOST)
            result = self.gen(node.kids[-1])
            result = self.new("CALL_IND_FAR", 0, result, self.high[result]) if self.far_code else self.new("CALL_IND_NEAR", 0, result)
        else:
            self.calls.setdefault(node.symbol, []).append(pushes)
            result = self.leaf("CALL_FAR" if self.far_code else "CALL_NEAR", ("global", node.symbol), LOST)
            self.vars[("global", node.symbol)]["call"] = True
        if node.size == "d":
            self.both(result, self.new("FROM_DX"))
        if node.size == "r":
            result = self.new("FPU_RESULT")
        if arguments:
            self.constant("ADD_SP", 2 * sum(map(self.reader.words, arguments)))
        return result

    def join(self, node):
        """?: (cgexpr.c:307-357)"""
        join, other = Block(3, len(self.ops)), Block(3, len(self.ops))
        self.constant("LOST_REGS", LOST)
        for item in node.condition:
            if isinstance(item, Jump) and item.target == node.target:
                item.label = other
        self.items(node.condition)
        self.items(node.one)
        value = self.gen(node.kids[0])
        first, wide = self.new("ARM_VALUE", 0, value), node.size == "d" and not getattr(node, "near", False)
        if wide:
            above = self.new("ARM_VALUE", 0, self.high[value])
        self.jump(1, join)
        self.append(other)
        self.items(node.two)
        value = self.gen(node.kids[1])
        second = self.new("ARM_VALUE", 0, value, first)
        if wide:
            other = self.new("ARM_VALUE", 0, self.high[value], above)
        self.append(join)
        value = self.new("JOINED_VALUE", 0, first, second)
        if node.size == "d" and not wide:
            return self.both(value, self.segment(node.kids[0]))
        return self.both(value, self.new("JOINED_VALUE", 0, above, other)) if wide else value

    # ---- blocks (flowblk.c, stmtblk.c)
    def append(self, block):
        self.close()
        self.blocks.append(block)

    def close(self):
        """the ops made since the last block, as a code block (NEW_BLOCK, JOIN_BLOCK_CHAINS)"""
        made = sum(block.count for block in self.blocks)
        if made < len(self.ops) - 1:
            block = Block(0, made + 1)
            block.count = len(self.ops) - 1 - made
            self.blocks.append(block)

    def jump(self, kind, label):
        self.close()
        last = self.blocks[-1]
        if last.kind != 0 or last.jump:
            last = Block(0, len(self.ops))
            self.blocks.append(last)
        last.jump, last.target = kind, label

    def items(self, items):
        items, comes = list(items), self.next
        for n, item in enumerate(items):
            self.next = items[n + 1] if n + 1 < len(items) else comes
            if isinstance(item, Node):
                self.comes = self.next if isinstance(self.next, Jump) else None
                self.started, self.statement = len(self.ops), item
                self.gen(item)
            elif isinstance(item, Jump) and item.kind >= CASE:
                label = self.end if item.target == len(self.reader.blocks) - 1 else self.label_of(item)
                if item.kind == CASE:
                    self.cases.append((item.value, label))
                else:
                    self.jump(1, label)
                    self.blocks[-1].kind, self.blocks[-1].cases = 4, self.cases
                    self.blocks[-1].selector, self.blocks[-1].flags = self.selector, 4 * bool(self.selector[1]) + 0x200 * self.unsigned
            elif isinstance(item, Jump):
                self.jump(self.below or item.kind, item.label or self.label_of(item))
                self.below = None
                if self.after:
                    self.append(self.after)
                    self.after = None
            elif item[0] == "return":
                if item[1] is not None and (item[1].size in reals.BYTES or item[1].size == "r"):
                    self.gives_real = True
                    self.new("FPU_ARG", 0, self.gen(item[1]))
                elif item[1] is not None:
                    self.char |= item[1].size == "b"
                    value = self.gen(item[1])
                    self.new("TO_AX_DX", 0, value, self.high.get(value, 0) if item[1].size == "d" else 0)
                self.jump(1, self.end)
            elif item[0] == "label":
                self.place_label(item[1])
            elif item[0] == "open":
                self.open(item[1])
            elif item[0] == "close":
                self.append(Block(2, len(self.ops), scope=self.scope))
                self.scope = self.scope.scope
            else:
                for key in labels_at(item[1], self.jumps, len(self.reader.blocks) - 1):
                    self.place_label(key)

    def label_of(self, jump):
        """conditional jumps have a label each: the end of an if, the top of a do; the others share a goto's"""
        if jump.kind == 1 or jump.kind >= CASE:
            key = ("goto", jump.target)
        elif jump.target > jump.at:
            key = ("if", jump.target, jump.at)
            self.started = self.begun.get(self.begin.get(key), self.started)
        else:
            key = ("do", jump.target, jump.at)
        if key not in self.labels:
            self.labels[key] = Block(3, len(self.ops) if key[0] == "goto" else self.started)
        return self.labels[key]

    def place_label(self, key):
        if key[0] == "do":                      # its three labels are made here (stmtc.c:608); the top one is
            for part in ("do", "go", "out"):    # marked when nobody has put a label inside
                self.labels[part, *key[1:]] = Block(3, len(self.ops), flags=int(part == "do" and key not in self.labelled))
        else:
            self.labels.setdefault(key, Block(3, len(self.ops)))
        self.append(self.labels[key])

    def open(self, scope):
        """a block of the C with its variables (APPEND_SCOPE_ENTER_BLOCK, stmtblk.c:65)"""
        self.scope = Block(1, len(self.ops), scope=self.scope)
        self.append(self.scope)
        self.outer = self.outer or self.scope
        for variable in scope.variables:
            if variable.temp:                   # LOWER_SWITCH makes it
                continue
            self.entry(variable.key)
            self.vars[variable.key]["variable"] = variable

    def function(self, flat, jumps, scopes=None, labelled=(), begin=()):
        """scopes: item -> what opens before it, and what closes after it; labelled: the loops with a label inside;
        begin: the end of an if -> the item its condition starts with"""
        self.begin, self.begun = dict(begin), {}
        self.labels, self.started, self.jumps, self.labelled = {}, 1, jumps, labelled
        self.end = Block(3, 0)
        if not self.blocks:
            self.blocks = [Block(1, 1)]
        opens, closes = scopes or ({}, {})
        for number, item in enumerate(flat):
            self.next = flat[number + 1] if number + 1 < len(flat) else None
            self.items(opens.get(number, ()))
            self.begun[number] = len(self.ops)
            self.items([item, *closes.get(number, ())])

    def finish(self, opened):
        self.append(Block(2, len(self.ops), scope=opened))
        self.append(self.end)

    def tally(self):
        """TALLY_WEIGHTED_USES (varuses.c:27): (the item, the piece, what it counts for: 0, a use; 1, an address; 2, the
        count of a shift)"""
        reverse = {number: name for name, number in self.code.items()}
        names = [None] + [reverse[op.code] for op in self.ops[1:]]
        out, item = [], 0

        def add(n, which):
            if names[n] in ("VAR_W", "VAR_B") and self.ops[n].fields["var"][0] == "piece":
                out.append((item, self.ops[n].fields["var"][1], which))

        for n, op in enumerate(self.ops[1:], 1):
            while self.begun.get(item + 1, n + 1) <= n:
                item += 1
            left, right = op.fields.get("left"), op.fields.get("right")
            add(n, 0)
            if names[n] in ("IND_W", "IND_B"):
                if names[left] == "ADD_W" and names[self.ops[left].fields["right"]] in ("CONST_W", "CONST_B", "ADDR_OFF"):
                    left = self.ops[left].fields["left"]
                add(left, 1)
            elif names[n][:3] in ("SHL", "SHR", "SAR"):
                add(right, 2)
            elif op.flags & 2 and not self.ops[left].flags & 4:
                add(left, 0)
        return out

    # ---- variables and the C around them
    def variables(self):
        """the table: the parameters (funcdef.c:366), the locals of each block of the C where it starts
        (extdecl.c:708), the globals as they are first used"""
        reverse = {number: name for name, number in self.code.items()}
        for op in self.ops[1:]:
            if "var" not in op.fields:
                continue
            entry, name = self.vars[op.fields["var"]], reverse[op.code]
            if name == "ADDR_OFF":
                entry["access"] |= 0x34
                entry["offset"] = True
            elif name in ("CALL_NEAR", "CALL_FAR", "ADDR_SEG"):
                entry["access"] |= 0x34
            elif name == "VAR_HIGH_W":
                entry["access"] |= 0x20 if op.flags & 4 else 0x40
                entry["far"] = True
                entry["offset"] |= op.fields["offset"] != 2
            else:
                entry["access"] |= 0x20 if op.flags & 4 else 0x40       # MARK_VARIABLE_ACCESS (codenode.c:105)
                size = name.rpartition("_")[2]
                entry["sizes"].add(size)
                entry["offset"] |= bool(op.fields["offset"])
        for op in self.ops[1:]:                 # an address, or something that long is
            name = reverse[op.code]
            if name[:4] in ("IND_", "CALL") or name in ("ADD_W", "SUB_W"):
                for side in ("left", "right"):
                    read = op.fields.get(side) and self.ops[op.fields[side]]
                    if read and "var" in read.fields and op.fields[side] in self.high:
                        self.vars[read.fields["var"]]["address"] = True
        extended = {self.code["MOV_W_B"]: "zx", self.code["CBW"]: "cbw", self.code["SHR_B"]: "zx", self.code["SHR_W"]: "zx",
                    self.code["SAR_B"]: "cbw"}
        for op in self.ops[1:]:                 # x >>= n too: the type of x says which shift it is
            if op.code in extended and "var" in self.ops[op.fields["left"]].fields and (
                    op.flags & 2 or op.code in (self.code["MOV_W_B"], self.code["CBW"])):
                self.vars[self.ops[op.fields["left"]].fields["var"]][extended[op.code]] = True
        for block in self.blocks:               # bytes compared without a sign: unsigned char
            last = self.ops[block.first + block.count - 1] if not block.kind and block.count else None
            if last and block.jump in (4, 5, 8, 9) and last.code == self.code["CMP_B"]:
                both = [self.ops[last.fields[side]] for side in ("left", "right")]      # one of the two is enough
                entries = [self.vars[op.fields["var"]] for op in both if reverse[op.code] == "VAR_B"]
                if all(reverse[op.code] in ("VAR_B", "CONST_B") for op in both) and not any(e["zx"] for e in entries):
                    min(entries, key=lambda e: "cbw" in e)["zx"] = True
        self.table, names = [], set()
        for place in self.order:
            entry = self.vars[place]
            variable = entry.get("variable")
            if place in (("scratch",), ("strings",)):
                size = self.reader.frame["scratch"][1] if place[0] == "scratch" else 2
                self.table.append(("-", "scratch", {2: 3, 4: 7, 8: 10}[size], 100 if "MOV_W" in {self.names[op.code] for op in self.ops[1:]
                                   if "left" in op.fields and self.ops[op.fields["left"]] and self.ops[op.fields["left"]].fields.get("var") == place} else 68,
                                   False, entry["scope"]) if place[0] == "scratch" else ("s@", "strings", 5, 100, False, entry["scope"]))
                continue
            if variable and variable.real():
                byte, what = False, "param" if variable.parameter else "local"
                number, kind = variable.place[1], reals.KIND[variable.real()]
                name = ("p%d" if number > 0 else "m%d") % abs(number)
                if name in names:
                    name += "_%d" % len(names)
                names.add(name)
            elif variable:
                byte = variable.byte
                if variable.memory and not variable.parameter:
                    byte = variable.size == 1
                kind = (2 if entry["zx"] else 1) if byte else 6 if entry["zx"] else 5
                if variable.parameter and variable.memory and variable.pieces[0].least > 4:
                    kind, variable.size = ARRAY, variable.pieces[0].least       # a struct
                elif variable.memory and not variable.parameter and variable.size > 4:
                    kind = ARRAY                # or a struct
                elif entry.get("far") and not entry["offset"] or any(piece.alone == "d" and piece.bp > 0 for piece in variable.pieces):
                    kind = FAR if entry.get("address") else LONG_KIND
                elif variable.memory and not variable.parameter and not variable.plain():
                    kind = ARRAY
                what = "param" if variable.parameter else "local"
                number = variable.place[1]
                name = "r" + NAME[number] if variable.place[0] == "register" else \
                    ("p%d" if number > 0 else "m%d") % abs(number)
                if name in names:
                    name += "_%d" % len(names)
                names.add(name)
            else:
                what, byte, real = "global", entry["sizes"] == {"B"}, entry["sizes"] & {"FLT", "DBL", "LDBL"}
                kind = (2 if entry["zx"] else 1) if byte else 6 if entry["zx"] else 5
                name = "g" + place[1][1:] if place[1][-1] != "@" else place[1]
                if place[1] == "self":          # the function's own name
                    what, name, kind = "own", "f", 18
                elif entry.get("call") or place[1] in self.functions:
                    kind = 18
                elif entry["offset"] or entry.get("far") and entry["access"] & 0x10 or real and len(entry["sizes"]) > 1:
                    kind = 17
                elif real and not entry["access"] & 0x10:
                    kind, = (reals.KIND[size.lower()] for size in real)
                elif entry.get("far"):
                    kind = FAR if entry.get("address") else LONG_KIND
            flags = entry["access"] | {"param": 0x20, "local": 0, "global": 0x24, "own": 0x24}[what]
            if variable and variable.declared:
                flags |= 8
            self.table.append((name, what, kind, flags, byte, entry["scope"]))
            if variable and kind == ARRAY:
                self.about.sizes[len(self.table)] = variable.size
        for op in self.ops[1:]:                 # 234 into a signed char is -22
            if op.code == self.code["MOV_B"] and "low" in self.ops[op.fields["right"]].fields:
                value, left = self.ops[op.fields["right"]].fields, self.ops[op.fields["left"]].fields
                if 127 < value["low"] < 256 and "var" in left and self.table[self.order.index(left["var"])][2] == 1:
                    value["low"], value["high"] = value["low"] | 0xFF00, 0xFFFF
        self.number = {place: n for n, place in enumerate(self.order, 1)}
        self.helpers = [name for name, *_ in self.table if name[-1] == "@"]
        self.prototypes = {symbol: self.prototype(symbol, calls, reverse) for symbol, calls in self.calls.items()}
        for symbol, known in self.prototypes.items():
            if known:
                self.about.prototypes[self.number["global", symbol]] = known
        self.about.returns = "double" if self.gives_real else "char" if self.char else "int"
        return self.source()

    def prototype(self, symbol, calls, names):
        """a function has one prototype, and what it says char is pushed as one in every call (cgcall.c:153)"""
        least, most = min(map(len, calls)), max(map(len, calls))
        chars = {n for pushes in calls for n, op in enumerate(pushes) if self.ops[op].code == self.code["PUSH_B"]}
        if symbol == "self":
            own = {n for n, entry in enumerate(e for e in self.table if e[1] == "param") if entry[4]}
            if least != most or not chars <= own or most != sum(e[1] == "param" for e in self.table):
                raise Unread("it calls itself with other arguments")
            chars = own
        kinds = {n: reals.NAMES[reals.KIND[names[self.ops[op].code][5:].lower()]] for pushes in calls for n, op in enumerate(pushes)
                 if names[self.ops[op].code][:5] == "FSTP_"}
        if symbol != "self" and any(n < len(pushes) and names[self.ops[pushes[n]].code] != "FSTP_" + size for n, one in kinds.items()
                                    for size in [next(size.upper() for size, k in reals.KIND.items() if reals.NAMES[k] == one)] for pushes in calls):
            if chars or "float" in kinds.values():
                raise Unread("the calls of a function do not agree")
            return None
        if not chars and "float" not in kinds.values():
            return None
        if max([*chars, *(n for n, kind in kinds.items() if kind == "float")]) >= least:
            raise Unread("the calls of a function do not agree")
        for pushes in calls:
            for n in chars:
                push = self.ops[pushes[n]]
                if push.code == self.code["PUSH_W"]:
                    value = names[self.ops[push.fields["left"]].code]
                    if value[:-2] in PUSHED or value in ("CBW", "MOV_W_B", "ADDR_OFF", "CONST_W", "VAR_W", "IND_W"):
                        raise Unread("the calls of a function do not agree")
                    push.code = self.code["PUSH_B"]
        whole = {n: -self.ops[op].fields["low"] & 0xFFFF for pushes in calls for n, op in enumerate(pushes) if "low" in self.ops[op].fields}
        far = {n for pushes in calls for n, op in enumerate(pushes) if n not in whole and self.ops[op].fields["left"] in self.high}
        pair = "char far *" if self.large else "long"
        return [f"struct s{whole[n]}" if n in whole else "char" if n in chars else kinds[n] if n in kinds else pair if n in far else "int" for n in range(least)] + ["..."] * (least != most)

    def source(self):
        types = {1: "char", 2: "unsigned char", 5: "int", 6: "unsigned", LONG_KIND: "long", FAR: "char far *", **reals.NAMES}
        lines, body, parameters, inside = [], [], [], {}
        sizes = {-op.fields["low"] & 0xFFFF for op in self.ops[1:] if op.code == self.code["CALLEE_POPPED"] and op.fields["low"] != 8}
        sizes |= {self.about.sizes[n] for n, entry in enumerate(self.table, 1) if entry[1] == "param" and n in self.about.sizes}
        lines += [f"struct s{size} {{ char c[{size}]; }};" for size in sorted(sizes)]
        for n, (name, what, kind, flags, byte, scope) in enumerate(self.table, 1):
            declared = ("register " if flags & 8 else "") + f"{types.get(kind)} {name}"
            if n in self.about.sizes:
                declared = f"struct s{self.about.sizes[n]} {name}" if what == "param" else f"char {name}[{self.about.sizes[n]}]"
            if what == "param":
                parameters.append(declared)
            elif what == "local":
                inside.setdefault(id(scope), []).append(declared + ";")
            elif what == "own":
                body.append(f"    f({', '.join('0' for entry in self.table if entry[1] == 'param')});")
            elif what == "scratch":
                continue
            elif what == "strings":             # a constant that no instruction has, for the front end to make the strings
                lines += ["extern double DC;"]
                body.append("    DC = 0.1;")
            elif name[2:] == "ftol@":
                lines += ["extern double DD;", "extern long LL;"]
                body.append("    LL = DD;")
            elif name[2:] == "scopy@":          # the front end knows it once it has been used
                lines += ["extern struct S { char c[3]; } SC;"]
                body.append("    SC = SC;")
            elif name[2:] == "spush@":
                lines += ["extern struct P { char c[3]; } SP;", "extern int SF();"]
                body.append("    SF(SP);")
            elif name[-1] == "@":
                sign, signed = HELPED[name[2:-1]]
                lines += [f"extern {signed}long L{name[2:-1]};"]
                body.append(f"    L{name[2:-1]} {sign}= L{name[2:-1]};")
            elif kind == 18:
                known = self.prototypes.get("s" + name[1:]) or []
                if "s" + name[1:] in self.defined:
                    self.about.defined.add(name)
                lines.append(empty(f"int {name}", known) if name in self.about.defined else f"extern int {name}({', '.join(known)});")
                body.append(f"    {name}({', '.join('0' for kind in known if kind != '...')});")
            elif kind == 17:
                lines.append(f"extern {'char' if byte else 'int'} {name}[];")
                body.append(f"    {name}[0] = 0;")
            else:
                lines.append(f"extern {types[kind]} {name};")
                body.append(f"    {name} = 0;")

        def block(scope, depth):
            space = "    " * depth
            yield from (space + line for line in inside.get(id(scope), ()))
            for inner in self.blocks:
                if inner.kind == 1 and inner.scope is scope:
                    yield space + "{"
                    yield from block(inner, depth + 1)
                    yield space + "}"

        self.about.nothing = "int p" if self.reader.frame.get("made") and not int(self.reader.frame["locals"]) else "void"
        head = f"{self.about.returns} f({', '.join(parameters) or self.about.nothing})"
        return "\n".join([*lines, head, "{", *block(self.blocks[0], 1), *body, "}"]) + "\n"

    def text(self, weights=None):
        """weights: what each item weighs, if it is not 1"""
        number, item = {id(block): n for n, block in enumerate(self.blocks, 1)}, 0
        lowered = any(block.kind == 4 for block in self.blocks)
        out = [f"state {'O' if lowered else self.reader.frame['point']} version=1", "function f",
               f"global ops={len(self.ops) - 1} return_label={len(self.blocks)} outer_scope=1 used_regs=0 "
               "claimed_regs=0 params_address=0" + " float_args=1" * self.floating_arguments]
        inner, entries = {}, 0
        for block in self.blocks:
            if block.kind == 1:
                inner.setdefault(id(block.scope), []).append(number[id(block)])
        weights = [1] if weights is None else weights
        for n, block in enumerate(self.blocks, 1):
            if block.kind == 1:
                sisters = inner[id(block.scope)]
                before = sisters.index(n)
                line = (f"kind=1 refs=0 tree_regs=0 count=0 jump=0 parent={number.get(id(block.scope), 0)} "
                        f"info={10 + 8 * entries} own_regs=0 child={inner.get(id(block), [0])[-1]} "
                        f"sibling={sisters[before - 1] if before else 0}")
                entries += 1
            elif block.kind == 2:
                line = f"kind=2 refs=0 first={block.first} count=0 jump=0 entry={number[id(block.scope)]}"
            else:
                if block.target and id(block.target) not in number:
                    raise Unread("a jump to a block that went into another")
                target = number[id(block.target)] if block.target else 0
                line = f"kind={block.kind} refs=0 first={block.first} count={block.count} jump={block.jump} target={target}"
                if block.kind == 4:
                    line += " selector=%d selector_high=%d" % block.selector
            while self.begun.get(item + 1, block.first + 1) <= block.first:
                item += 1
            out.append(f"block {n} {line} flags={block.flags} weight={weights[min(item, len(weights) - 1)]}")
        cases = [(number[id(block)], value, number[id(label)]) for block in self.blocks for value, label in block.cases]
        out += [f"case {n} block={b} value={value & 0xFFFF} high={value >> 16 & 0xFFFF} target={target}" for n, (b, value, target) in enumerate(cases, 1)]
        for n, (name, what, kind, flags, byte, scope) in enumerate(self.table, 1):
            out.append(f"var {n} name={name} scope={number[id(scope)]} type_kind={kind} register=0 preferred=255 "
                       f"symbol_kind={ {'param': 6, 'local': 5, 'global': 2, 'own': 1, 'scratch': 5, 'strings': 3}[what]} flags={flags} offset=0 uses={int(what == 'scratch')} "
                       "es_weight=0 index_weight=0 shift_uses=0 stamp=0 excluded=0")
        at = 0
        for n, value in enumerate(self.literals, 1):
            out.append(f"const {n} offset={at} bytes=" + ":".join(value[k:k + 2] for k in range(0, len(value), 2)))
            at += len(value) // 2
        for n, op in enumerate(self.ops[1:], 1):
            fields = dict(op.fields)
            if "var" in fields:
                fields["var"] = self.number[fields["var"]]
            out.append(f"op {n} code={op.code} flags={op.flags} register=0 class=0 "
                       + " ".join(f"{name}={value}" for name, value in fields.items()))
        return "\n".join([*out, "end"]) + "\n"


# ---------------------------------------------------------------- the choice of variables
def all_jumps(items, managed=()):
    """the keys of the labels that these items jump to"""
    for item in items:
        if isinstance(item, Jump):
            if item.target not in managed:
                yield key_of(item)
        elif isinstance(item, tuple):
            if item[0] == "return" and item[1] is not None:
                yield from in_tree(item[1])
        else:
            yield from in_tree(item)


def key_of(jump):
    if jump.kind == 1 or jump.kind >= CASE:
        return "goto", jump.target
    return "if" if jump.target > jump.at else "do", jump.target, jump.at


def in_tree(node):
    for said in node.before:
        yield from in_tree(said)
    if node.kind == "JOIN":
        yield from all_jumps(node.condition, (node.target,))
        yield from all_jumps(node.one)
        yield from all_jumps(node.two)
    for kid in node.kids:
        yield from in_tree(kid)


def labels_at(b, jumps, last):
    """the ends of ifs, the inner one first; what a goto needs; the tops of loops, the outer one first"""
    here = [key for key in jumps if key[1] == b]
    return (sorted((k for k in here if k[0] == "if"), key=lambda k: -k[2])
            + [k for k in here if k[0] == "goto" and b != last]
            + sorted((k for k in here if k[0] == "do"), key=lambda k: -k[2]))


def nodes_of(thing):
    if isinstance(thing, tuple):
        thing = thing[1]
    if not isinstance(thing, Node):
        return
    yield thing
    for said in thing.before:
        yield from nodes_of(said)
    for kid in thing.kids:
        yield from nodes_of(kid)
    if thing.kind == "JOIN":
        for item in [*thing.condition, *thing.one, *thing.two]:
            yield from nodes_of(item)


class Function:
    """what was read, and the pieces of variables in it (choose.py)"""
    def __init__(self, reader, items, codes):
        self.reader, self.codes = reader, codes
        blocks = {item[1] for item in items if jumps.is_block(item)}
        if any(isinstance(item, Jump) and item.target not in blocks for item in items):
            raise Unread("a jump into the middle of a statement")
        if reader.frame["point"] == "O":
            items = jumps.straight(items, reader.blocks, JUMPS, INVERSE, reader.frame)
        self.jumps = sorted(set(all_jumps(items)))
        last = len(reader.blocks) - 1
        self.flat, self.block, self.times = [], {}, []
        for item in items:
            if isinstance(item, tuple) and item[0] == "block":
                labels = labels_at(item[1], self.jumps, last)
                if not labels and item[1] and any(line.ended for line in reader.blocks[item[1] - 1][-1:]):
                    labels = [("end", item[1])]     # nobody comes to it: it is where the v++ of a for is, or what is after a loop
                between = None
                if len(item) > 3:               # something without code, that the ifs or a loop go to
                    kind = "do" if any(key[0] == "do" for key in labels) else "if"
                    labels.sort(key=lambda key: key[0] != kind)
                    between = sum(key[0] == kind for key in labels)
                for number in range(len(labels) + 1):
                    if number == between:
                        self.flat.append(jumps.nothing())
                        self.times.append(item[2])
                    if number < len(labels):
                        self.block[item[1]] = len(self.flat)
                        self.flat.append(("label", labels[number]))
                        self.times.append(item[2])
            else:
                self.flat.append(item)
                self.times.append(item[2] if isinstance(item, tuple) else item.time_made)
        self.loops()
        self.numbers = []                       # (the node of a variable, the number of its piece)
        self.pieces = self.find_pieces()
        self.number()
        plain = Writer(reader, codes)
        plain.function(self.flat, self.jumps, None, self.labelled, self.begin)
        self.tally = plain.tally()
        self.back = self.loops_back() if reader.frame.get("fast") else []
        self.problem = choose.Problem(self.pieces, self.regions(), self.claims(), int(reader.frame["locals"]))
        self.weigh()

    def loops_back(self):
        """the loops, that with -G make their uses count more"""
        def places(item, write):
            return {node.place for node in nodes_of(item) if node.kind == "VAR" and (getattr(node, "set", None) or not write)}

        back = [(n, item.kind == 1) for n, item in enumerate(self.flat) if isinstance(item, Jump) and item.kind < CASE
                and item.target <= item.at and not getattr(item, "dead", False)]
        return weights.loops_of(self.flat, back, key_of, lambda item: places(item, True), lambda item: places(item, False))

    def weigh(self, way=None):
        """count the uses of the pieces; way: what the loops are"""
        weight = weights.weights(len(self.flat), self.back, way) if way else [1] * max(len(self.flat), 1)
        counts = {n: [0, 0, 0] for _, n, _ in self.tally}
        for item, n, which in self.tally:
            counts[n][which] += weight[item] if which < 2 else 1
        for n, piece in enumerate(self.pieces):
            piece.uses, piece.index, piece.shifts = counts.get(n, (3 * weight[piece.temp - 1] if 0 < piece.temp <= len(weight) else int(piece.memory), 0, 0))
        return tuple((piece.uses, piece.index) for piece in self.pieces)

    def number(self):
        """a node may be of several readings, that go on from the same statements"""
        for node, piece in self.numbers:
            node.piece = piece

    def print(self):
        """what tells one reading from another"""
        def of(item):
            if isinstance(item, Node):
                return (item.kind, item.size, getattr(item, "place", None), getattr(item, "value", None), getattr(item, "op", None),
                        getattr(item, "piece", None), *map(of, item.kids), *map(of, item.before))
            return (item.kind, item.target) if isinstance(item, Jump) else item if not isinstance(item, tuple) else tuple(map(of, item))
        return hash((*map(of, self.flat), *((piece.place, piece.lo, piece.hi) for piece in self.pieces)))

    def places_of(self, choice):
        """the blocks where the variables are that a choice leaves in another place, the shortest first"""
        starts, out = sorted((n, b) for b, n in self.block.items()), []

        def block(n):
            return max((b for start, b in starts if start <= n), default=0)

        wrong = [v for v in choice.variables if choice.given.get(v) != v.want] + choice.misplaced
        pieces = sorted((piece.hi - piece.lo, piece.lo, piece.hi) for v in wrong for piece in v.pieces)
        for _, lo, hi in pieces:
            first, last = block(lo), block(hi)
            out += [first, last, *range(first + 1, last)][:repair.MOST]
        return list(dict.fromkeys(out))

    def loops(self):
        """a do has a label more before its condition, where continue goes, and another after it, for break"""
        flat, new = self.flat, {}
        at = {item[1]: n for n, item in enumerate(flat) if isinstance(item, tuple) and item[0] == "label"}

        def is_label(n):
            return n < len(flat) and isinstance(flat[n], tuple) and flat[n][0] == "label" and flat[n][1][0] == "if"

        def before(n):                          # the test that ends just before n, as its first item
            while n and is_label(n - 1):
                n -= 1
            test = n > 1 and isinstance(flat[n - 1], Jump) and 1 < flat[n - 1].kind < CASE and isinstance(flat[n - 2], Node)
            return n - 2 if test else None

        begin = {}
        for n, item in enumerate(flat):
            if not isinstance(item, Jump) or not 1 < item.kind < CASE:
                continue
            start = n - 1 if isinstance(flat[n - 1], Node) else n
            end = n + 1
            while is_label(end):
                end += 1
            low, last = before(start), n        # && and ||: the tests before that jump into the condition or out of it
            beyond = flat[end] if end < len(flat) and item.target <= item.at else None      # and where the jump after a loop goes
            beyond = beyond.target if isinstance(beyond, Jump) and beyond.kind == 1 else None
            while low is not None and flat[low + 1].target > flat[low + 1].at:
                where = at.get(key_of(flat[low + 1]), 0)
                if start < where < end:
                    start, last = low, max(last, where)
                elif beyond is not None and flat[low + 1].target == beyond:
                    start = low
                elif where >= end or where <= start:
                    break
                low = before(low)
            if item.target > item.at:
                begin[key_of(item)] = start     # the end of an if is made before its condition
                continue
            new.setdefault(start, []).append(("label", ("go", *key_of(item)[1:])))
            new.setdefault(last + 1, []).insert(0, ("label", ("out", *key_of(item)[1:])))
        gotos = [n for key, n in at.items() if key[0] == "goto"]
        self.labelled = {key_of(item) for n, item in enumerate(flat) if isinstance(item, Jump) and 1 < item.kind < CASE
                         and item.target <= item.at and any(at[key_of(item)] < goto < n for goto in gotos)}
        times, moved = self.times, {}
        self.flat, self.times = [], []
        for n, item in enumerate([*flat, None]):
            for label in new.get(n, ()):
                self.flat.append(label)
                self.times.append(times[n - 1])
            moved[n] = len(self.flat)
            if item is not None:
                self.flat.append(item)
                self.times.append(times[n])
        self.block = {b: moved[n] for b, n in self.block.items()}
        self.begin = {key: moved[n] for key, n in begin.items()}

    def find_pieces(self):
        webs, parent = self.reader.webs, {}

        def find(x):
            x = webs.find(x)
            while x in parent:
                x = parent[x]
            return x

        for a, b in self.reader.same:
            a, b = find(a), find(b)
            if a != b:
                parent[a] = b
        found = {}
        for n, item in enumerate(self.flat):
            for node in nodes_of(item):
                if node.kind == "VAR" and node.place[0] in ("register", "frame"):
                    found.setdefault((node.place, find(node.unit)), []).append((n, node))
        if any(place[0] == "register" and place[1] not in choose.LAST_FIRST for place, _ in found):
            raise Unread("a value stays in ES")
        of_unit = {}
        for (place, unit), uses in found.items():
            of_unit.setdefault(unit, []).append(uses)
        for b, web in webs.alive():
            if b in self.block:
                for uses in of_unit.get(find(web), ()):
                    uses.append((self.block[b], None))
        given = [node.kids for item in self.flat for node in nodes_of(item)
                 if node.kind == "CALL" and node.symbol == "self"]      # what a call to itself says of the parameters
        start = self.reader.frame["first"]
        passed = {}
        for kids in given:
            bp = start
            for kid in kids:
                passed.setdefault(bp, set()).add(kid.size)
                bp += 2 * self.reader.words(kid)
        chars = {bp for bp, sizes in passed.items() if "b" in sizes}
        loads = {find((0, i, register.home)): (register, bp) for i, (register, bp) in self.reader.loads.items()}
        groups = {}
        for (place, unit), uses in found.items():
            register, bp = loads.pop(unit, (None, place[1] if place[0] == "frame" and place[1] >= self.reader.frame["first"] else 0))
            nodes = [node for _, node in uses if node]
            if place[0] == "register" and place[1] in (SI, DI):
                byte = False
            elif register:
                byte = register.size == "b"
            elif any(node.set and node.size == "b" for node in nodes):
                byte = True
            elif any(node.size in reals.BYTES for node in nodes):
                byte = False
            else:                               # a word may be read as a byte: it does not say
                byte = False if any(node.size in "wd" for node in nodes) else True if bp in chars else None
            groups.setdefault(place, []).append([min(n for n, _ in uses), max(n for n, _ in uses), byte, bp, nodes])
        for register, bp in loads.values():     # loaded and never read
            groups.setdefault(("register", register.home), []).append([0, 0, register.size == "b", bp, []])
        for name in self.reader.frame["saved"].split(","):      # `register int x;` and no more; `x = x;` makes no code (emitinsn.c)
            if name in WORD and ("register", WORD[name]) not in groups and not any(
                    name in shown_in(line) or line.temp == ("register", WORD[name]) for block in self.reader.blocks for line in block):
                groups["register", WORD[name]] = [[0, 0, False, 0, []]]
        pieces = []
        for place, webs_ in sorted(groups.items()):
            webs_.sort(key=lambda web: web[0])
            joined = []
            for web in webs_:
                into = next((other for other in joined if other[1] >= web[0]
                             or (other[3] or web[3]) and None in (other[2], web[2], None if other[2] == web[2] else 0)), None)
                if into:
                    into[:] = [min(into[0], web[0]), max(into[1], web[1]), into[2] if web[2] is None else web[2],
                               into[3] or web[3], into[4] + web[4]]
                else:
                    joined.append(web)
            for lo, hi, byte, bp, nodes in joined:
                for node in nodes:
                    self.numbers.append((node, len(pieces)))
                pieces.append(choose.Piece(place, lo, hi, byte, bp))
                if any(node.size == "d" for node in nodes) or place[0] == "frame" and passed.get(place[1]) == {"d"}:
                    pieces[-1].memory, pieces[-1].exact, pieces[-1].least, pieces[-1].alone = True, 4, 4, "d"
                whole = {node.size for node in nodes} & set(reals.BYTES) or place[0] == "frame" and passed.get(place[1], set()) & set(reals.BYTES)
                if whole:
                    size = max(whole, key=reals.BYTES.get)
                    pieces[-1].memory, pieces[-1].alone = True, size if len({node.size for node in nodes}) < 2 else None
                    pieces[-1].exact = pieces[-1].least = reals.BYTES[size]
                pieces[-1].narrow = any(node.size == "b" for node in nodes)
                pieces[-1].word = not pieces[-1].exact and any(node.set for node in nodes)
        for n, item in enumerate(self.flat):    # the variable that a switch looks for in a table (switch.c:136)
            if isinstance(item, Node) and item.kind == "SWITCH" and item.temp:
                pieces.append(choose.Piece(item.temp, 0, len(self.flat) - 1, False, 0))
                pieces[-1].temp = n + 1
                if item.size == "d":
                    pieces[-1].memory, pieces[-1].exact, pieces[-1].least, pieces[-1].alone = True, 4, 4, "d"
        for number, (place, count) in enumerate(reals_temps(self.reader.frame)):        # the 8087's: after all the others of the function's block
            pieces.append(choose.Piece(("frame", place), 0, len(self.flat) - 1, False, 0))
            pieces[-1].temp, pieces[-1].memory, pieces[-1].exact, pieces[-1].least = 30000 + number, True, count, count
        objects = {}
        for n, item in enumerate(self.flat):
            for node in nodes_of(item):
                if node.kind in ("VAR", "ADDR") and node.place[0] == "object":
                    objects.setdefault(node.place[1], []).append((n, node))
        for base, uses in sorted(objects.items()):
            parts = {(node.offset, node.size) for _, node in uses if node.kind == "VAR"}
            sizes = {size for _, size in parts}
            alone = len(sizes) < 2 and not any(node.offset for _, node in uses)
            pieces.append(choose.Piece(("frame", base), uses[0][0], uses[-1][0], sizes == {"b"}, max(base, 0)))
            pieces[-1].memory = True
            pieces[-1].alone = "".join(sizes) if alone else None
            whole = getattr(self.reader.blocks, "extent", {}).get(base, 1)      # a struct that starts with a far pointer has more
            pieces[-1].exact = self.reader.frame["known"].get(base, 0) if whole <= 4 else 0
            most = max((offset + reals.bytes_of(size) for offset, size in parts), default=1)
            most = max(most, whole if whole > 4 else 0)
            pieces[-1].least = min(most, -base) if base < 0 else most       # beyond BP is a[2] of int a[2]
            self.numbers += [(node, len(pieces) - 1) for _, node in uses]
        self.parameters = {bp for piece in pieces if piece.bp for bp in range(piece.bp, piece.bp + max(piece.exact, piece.least, 2), 2)}
        bp, end = start, max([*self.parameters, *(bp + 1 for bp in passed)], default=2)
        while bp < end:
            if bp not in self.parameters:
                pieces.append(choose.Piece(("frame", bp), 0, 0, bp in chars, bp))
                if passed.get(bp) == {"d"} and bp + 2 not in self.parameters:
                    pieces[-1].memory, pieces[-1].exact, pieces[-1].least, pieces[-1].alone = True, 4, 4, "d"
                    bp += 2
            bp += 2
        return pieces

    def regions(self):
        """the ifs and the loops, as places in flat"""
        at = {item[1]: n for n, item in enumerate(self.flat) if isinstance(item, tuple) and item[0] == "label"}
        forward, back, elses, labels = [], [], [], []
        for n, item in enumerate(self.flat):
            if not isinstance(item, Jump):
                continue
            label = at.get(key_of(item))
            if item.kind >= CASE:               # all of the switch; its body is in parts, one after each case
                labels.append(len(self.flat) - 1 if label is None else label)
                if item.kind == DEFAULT:
                    start = max(k for k in range(n) if isinstance(self.flat[k], Node))
                    forward.append((start, n, max(labels)))
                    ends = sorted({n, *labels})
                    elses += [(a + 1, b - 1) for a, b in zip(ends, ends[1:]) if a + 1 < b]
                    labels = []
                continue
            if label is None:                   # out of the function
                continue
            if item.kind > 1:
                compare = n - 1 if n and isinstance(self.flat[n - 1], Node) else n
                if label > n:
                    forward.append((compare, n, label))
                else:
                    key = key_of(item)[1:]      # the condition is out of the braces
                    back.append((label, at["go", *key], at["out", *key]))
            elif label > n + 1:
                end = n + 1
                while isinstance(self.flat[end], tuple) and self.flat[end][0] == "label" and self.flat[end][1][0] == "if":
                    end += 1
                if n + 1 < end < label:
                    elses.append((end, label - 1))
        back += [(loop.label, loop.jump, loop.jump) for loop in self.back if loop.kinds[0] == "ever"]
        return choose.Regions(len(self.flat), forward, back, elses, set(at.values()))

    def claims(self):
        """the registers that expressions take in each item (CLAIM_REGISTERS, regalloc.c:81)"""
        reader, out, item, time = self.reader, [0] * max(len(self.flat), 1), 0, 0
        for b, block in enumerate(reader.blocks):
            for i in range(len(block)):
                time += 1
                while item < len(self.flat) - 1 and self.times[item] < time:
                    item += 1
                _, defs, lost = reader.webs.effects[b, i]
                if block[i].name in ("div", "idiv"):
                    lost = lost | {DX}          # that of bytes too
                for r in defs | lost:
                    if (r < SI or r in defs) and not (r in defs and reader.is_variable(reader.webs.of_def(b, i, r))):
                        out[item] |= 1 << r
        return out

    def write(self, choice):
        """the C and the state of an answer, and what decomp.py needs besides"""
        self.number()
        names, scopes = {}, ({}, {})
        for number, variable in enumerate(choice.variables):
            variable.key = ("variable", number)
        for number, piece in enumerate(self.pieces):
            names[number] = next(v.key for v in choice.variables if piece in v.pieces)
        order = sorted(choice.scopes.values(), key=lambda scope: (scope.span[0], -scope.span[1]))
        for scope in order:
            if scope.parent:
                scopes[0].setdefault(scope.span[0], []).append(("open", scope))
                scopes[1].setdefault(scope.span[1], []).insert(0, ("close", scope))
        writer = Writer(self.reader, self.codes, names)
        writer.open(choice.scopes[self.problem.root])
        opened = writer.scope
        writer.function(self.flat, self.jumps, scopes, self.labelled, self.begin)
        writer.finish(opened)
        source = writer.variables()
        if not self.back:
            return source, writer.text(), writer.about
        number = {id(block): n for n, block in enumerate(writer.blocks, 1)}
        writer.about.loops = {number[id(writer.labels[loop.key])]: kind for loop, kind in zip(self.back, choice.loops)}
        return source, writer.text(weights.weights(len(self.flat), self.back, choice.loops)), writer.about


class Readings:
    """the ways to read one division of the frame, the plainest first.  First as many parameters in registers as the
    prologue may load, then fewer; then what repair.py finds; then what is changed for all of the function, or once"""
    def __init__(self, frame, blocks, codes, work, left):
        """work: what may be done yet, one for each line that is read and piece that is placed;
        left: the same for this division alone"""
        frame.pop("void", None)                 # another division may have left it
        self.frame, self.blocks, self.codes, self.work, self.left = frame, blocks, codes, work, left
        self.fresh = Reader(frame, blocks)
        self.failure, self.seen, self.hard, self.plain = None, set(), [], []
        self.lines = {line.number: (b, i) for b, block in enumerate(blocks) for i, line in enumerate(block) if line.number is not None}

    def spend(self, amount):
        for one in [self.work] if self.left is self.work else [self.work, self.left]:
            one[0] -= amount

    def over(self):
        return self.work[0] < 0 or self.left[0] < 0

    def read(self, way, parent=None):
        """a Reading, or None when it comes to one that was seen"""
        reader = Reader(self.frame, self.blocks, way, self.fresh.webs)
        if parent and parent.reader.webs is reader.webs and parent.reader.sure is not None and parent.way.count == way.count:
            reader.follow(parent.reader)
        try:
            function = reader.run(lambda items: Function(reader, items, self.codes))
        except NoValue:
            self.fresh = Reader(self.frame, self.blocks)
            return self.read(way)
        except Unread as error:
            self.failure = self.failure or error
            return repair.Reading(self, way, reader, stopped=reader.b)
        finally:
            self.spend(reader.lines)
        self.spend(PIECING * len(function.flat) + sum(map(len, self.blocks)))     # all of it is written, whatever was read
        known = way.count, function.print()
        if known in self.seen:
            return None
        self.seen.add(known)
        return repair.Reading(self, way, reader, function)

    def choose(self, reading, registers=(False, True), most=None):
        """its variables; nothing more is done when it has them"""
        for which in registers:
            given = min(self.left[0], self.work[0], most or FEW)
            if reading.choice or given < 0:
                return
            function, cut, seen = reading.function, False, set()
            problem = function.problem
            for way in weights.ways(function.back):
                if reading.choice or self.over():
                    break
                counts = function.weigh(way)
                if counts in seen:              # it comes to the same
                    continue
                seen.add(counts)
                here = [given]
                reading.choice = choose.search(problem, which, here)
                self.spend(given - here[0])
                if reading.choice:
                    reading.choice.loops = way
                if problem.near and (reading.near is None or problem.near.wrong < reading.near.wrong):
                    reading.near = problem.near
                cut |= here[0] < 0
            if cut and not reading.choice and not most:
                self.hard.append((reading, which))

    def first(self):
        """the plain readings with a choice, to ask TCC about: who takes one leaves in it, `got`, what TCC made of it.  And
        None now and then, for another text to have its turn"""
        self.plain = plain = []
        for count in range(len(self.fresh.loads), -1, -1):
            reading = self.read(repair.Way(count))
            if reading:
                plain.append(reading)
        for which in (False, True):
            for reading in plain:
                if reading.function and not reading.choice:
                    self.choose(reading, (which,))
                    yield reading if reading.choice else None

    def then(self):
        """after what repair.py finds"""
        for number, way in enumerate(self.others(self.plain)):
            if self.over() or number == READINGS:
                break
            reading = self.read(way)
            if reading and reading.function:
                self.choose(reading)
                yield reading if reading.choice else None

    def others(self, plain):
        """what is changed for all of the function, and then in one place"""
        counts = [reading.way.count for reading in plain]
        everywhere = {True}
        for more in ({"valued": everywhere}, {"commas": everywhere}, {"valued": everywhere, "commas": everywhere}, {"loose": everywhere}):
            for count in counts:
                yield repair.Way(count, **more)
        for reading in plain:
            yield from (way for _, way in repair.moves(reading, range(len(self.blocks))))

    def last(self):
        """those whose search was cut short, to the end"""
        for reading, which in self.hard:
            if not reading.choice:
                self.choose(reading, (which,), WORK)
                yield reading if reading.choice else None


def before_the_passes(text, fast=False, known=False, tries=tails.TRIES):
    """a listing of the code -> what it may have been before the two passes after B (after.md).  fast: with -G; known: with -Z"""
    text = switches.spread(text)
    ready, seen = (loads.restored(split, known) for split in crossing.kept(tails.split(text, fast, tries), text, fast)), set()
    while ready:                                # the likeliest of each first
        again = []
        for texts in ready:
            out = next(texts, None)
            if out is not None:
                again.append(texts)
            if out is not None and out not in seen:
                seen.add(out)
                out = switches.gathered(out)
                if out:
                    yield out
        ready = again


LIKE = 8                                        # texts of what TCC gave, to find the one that is most like the text
TRIES = 5000                                    # lines that are made to settle the tails of it
SHORT = 250                                     # the lines of a listing for which so many are made; of a longer one, fewer
UNDOING = 15                                    # what a line of each counts, and more in a very long one
READINGS, RUNS = 60, 12                         # how many are looked at, and how often TCC is asked
LATER = 6                                       # and readings that are seldom right wait as long as one text and a half
FIRST, LOOKS = 2, 2                             # the texts start one after another; after two looks each, the likeliest goes on alone
OTHERS = 180000                                 # until this is what is left,
ALONE = 6                                       # or TCC was asked so often
OTHER_WAYS = 4                                  # the texts that are read in all ways
ASKING = 4                                      # what it counts to ask it, when several texts take turns
WORK = 500000                                   # lines read and pieces placed in all, some 25 s
MAKING = 3                                      # what a line of each text counts, to make it and to look at it first
LINES = 5000                                    # of all the texts: the last ones are the least likely, and each takes a while
PIECING = 6                                     # what an item of the function counts, to find the pieces of variables
OBJECTS = 20000                                 # how many of them for a way to divide the frame that is not the only one
FEW = 4000                                      # and for a first look at each reading


def asked_for(listing, options):
    """With -k- a function that has no use for BP has none, unless it has locals or parameters (frame.c:180).  So one that sets it up
    and shows neither has a parameter that it does not use: `made` in the frame says it"""
    return listing.replace("frame bp=1 ", "frame bp=1 made=1 ", 1) if "-k-" in options else listing


def far_data(options):
    """are the pointers to data far, with these options?"""
    return bool({"-mc", "-ml"} & set(options))


def undo(text, codes, matches=None, optimized=False, data=None, check=None, fast=False, known=False):
    """(the C, the state) of the answer; see answer"""
    source, state, _ = answer(text, codes, matches, optimized, data, check, fast=fast, known=known)
    return source, stackcheck.put_in(state, check, codes) if check else state


def answer(text, codes, matches=None, optimized=False, data=None, check=None, serves=None, fast=False, known=False):
    """the answer that supposes least: the plain readings, without `register` and then with it; then the others.
    text: the visible file, or several that could be it, the likeliest first.  matches(source, state) asks TCC, and
    without it the first answer is given.  check: what stackcheck.py took out of the text; the state is without it too.
    serves(answer): is one that TCC says is right any good, or do we go on?  fast, known: with -G, with -Z"""
    texts, lines = [], 0
    for one in [text] if isinstance(text, str) else text:
        if lines > LINES:
            break
        texts.append(one)
        lines += len(one.splitlines())
    # for all the texts together
    work = [WORK - min(MAKING * sum(len(one.splitlines()) for one in texts), WORK // 2)]
    first, runs, asked = None, 0, set()
    failures = []                               # (which reading, the plainest is 0; why it is none)
    seen = {}                                   # what the plain reading of each text says of it

    def says(text, what):
        if text not in seen:
            try:
                seen[text] = read(text, optimized, data=data, fast=fast)[0]
            except Unread:
                seen[text] = {"single": True}
        return seen[text].get(what)

    def answers():
        waiting = [[number * FIRST, answers_of(text), number] for number, text in enumerate(texts)]
        waiting += [[number * FIRST + 0.5, answers_of(text, True), number] for number, text in enumerate(texts[:OTHER_WAYS])]
        waiting += [[number * FIRST + LATER + 0.6, answers_of(text, least=2), number] for number, text in enumerate(texts[:OTHER_WAYS])]
        waiting_for_long = [[number * FIRST + 0.55, answers_of(text, gives=True), number] for number, text in enumerate(texts[:OTHER_WAYS])]
        for plain, other in zip(waiting, waiting[-OTHER_WAYS:] if len(texts) >= OTHER_WAYS else waiting[-len(texts):]):
            if says(texts[plain[2]], "doubt"):      # a test of a value with a far jump: seldom a switch of one case
                plain[0], other[0] = other[0], plain[0]
        waiting += [[number * FIRST + LATER + 0.7, answers_of(text, other=True), number] for number, text in enumerate(texts[:OTHER_WAYS])]
        waiting += waiting_for_long
        waiting += [[number * FIRST + LATER + 0.75, answers_of(text, other="last"), number] for number, text in enumerate(texts[:OTHER_WAYS])]
        looked = {}                             # how many turns each has had
        order = {id(turn[1]): place for place, turn in enumerate(waiting)}
        while waiting:                          # by turns, for a wrong text can have many answers.  Each goes on until it
            ready = [one for one in waiting if not one[2] or looked.get(id(one[1]), 0) < LOOKS] if work[0] > OTHERS and runs < ALONE else []
            turn = min(ready or waiting, key=lambda one: one[0])         # has asked TCC, or looked at as many as that is worth
            before = runs
            try:
                yield next(turn[1])
                turn[0] += (ASKING if turn[2] else ASKING // 2) if runs > before else 1
                looked[id(turn[1])] = looked.get(id(turn[1]), 0) + 1
            except StopIteration:
                waiting.remove(turn)
            except Unread as error:
                failures.append((order[id(turn[1])], error))
                waiting.remove(turn)

    def answers_of(text, words=False, least=1, other=False, gives=False):
        # two words that are together may be two ints, and a switch of one case may be an if
        if gives and not says(text, "gives") or other and not says(text, "part") or least > 1 and not says(text, "single") or words and not says(text, "either"):
            return
        frame, blocks = read(text, optimized, words, data, least=least, other=other, fast=fast, gives=gives)
        frame["fast"] = fast
        if not words and least == 1 and not other and not gives:
            seen[text] = frame
        addressed, _, beyond = seen_in(blocks, frame)
        ways = list(layouts(blocks, int(frame["locals"]), frame))
        whole = [[]] if not addressed and not beyond else []
        ways = whole + [way for way in ways if way]
        why, all_, repairs = None, [], repair.Repairs(text)
        for number, way in enumerate(ways):
            left = work if way == [] or number + 1 == len(ways) and not whole else [OBJECTS]
            try:
                found = Readings(frame, divided(blocks, way, int(frame["locals"])), codes, work, left)
                found.text = text
                all_.append(found)
                for reading in found.first():
                    yield reading
                    if reading and reading.got:
                        yield from repairs.ask(reading, 3)
            except Unread as error:
                why = why or error
        yield from repairs.run([reading for found in all_ for reading in found.plain])
        for found in all_:
            yield from found.then()
            why = why or found.failure
        for found in all_:
            yield from found.last()
        if why:
            raise why

    for reading in answers():
        if not reading:
            continue
        try:
            answer = reading.function.write(reading.choice)
        except Unread as error:
            failures.append((len(texts) * 4, error))
            continue
        if matches is None:
            return answer
        if answer[:2] in asked:                 # another reading that comes to the same
            continue
        asked.add(answer[:2])
        first = first or answer
        runs += 1
        if matches(answer[0], stackcheck.put_in(answer[1], check, codes) if check else answer[1]):
            if serves is None or serves(answer):
                undo.runs = runs
                return answer
            continue
        reading.got = getattr(matches, "got", None)
        if optimized and reading.got:           # compared as the text is, before the passes
            lines = len(reading.got.splitlines())
            several = min(LIKE, max(2, LIKE * SHORT // lines))
            work[0] -= UNDOING * lines * several * (1 + lines // SHORT)
            reading.got = min(itertools.islice(before_the_passes(reading.got, fast, known, TRIES), several), default=None,
                              key=lambda one: len(repair.differ(reading.source.text, one)))
        if runs == RUNS:
            break
    undo.runs = runs
    if not first:
        raise min(failures, key=lambda one: one[0])[1] if failures else Unread("no choice of variables gives these registers")
    return first


class Asked:
    """TCC started from an answer gives the visible file again"""
    def __init__(self, text, options, library=None):
        import states
        import visible
        self.text, self.options, self.visible = text, options, visible
        self.library = library or states.Stages()

    def __call__(self, source, state):
        run = self.library.compile(source.encode("latin1"), self.options, start=state)
        if not run.obj:
            return False
        try:
            return self.visible.visible(run.states["B"], run.states["F"]) == self.text
        except self.visible.Uncovered:
            return False


class AskedForCode(Asked):
    """TCC started from an answer gives the same code with the same fixups"""
    def __call__(self, source, state):
        run, self.got = self.library.compile(source.encode("latin1"), self.options, start=state, dump=False), None
        try:
            code = run.obj and fromcode.write(run.obj)
        except fromcode.Unread:
            return False
        if code and code != self.text:
            self.got = fromcode.listing(code, "-O" in self.options)
        return code == self.text


def op_codes():
    import states
    return {name: number for number, name in states.op_names().items()}


if __name__ == "__main__":
    options = [option for option in sys.argv[1:] if option != "--code"]
    if any(not option.startswith("-") for option in options):
        sys.exit(__doc__)
    others = [option for option in options if option not in ("-ms", "-mm", "-mc", "-ml", "-c", "-O", "-N", "-G", "-Z", "-k-", "-f87", "-f287")]
    fast, known = "-G" in options, "-Z" in options
    if others:
        sys.exit(f"undo.py: not known with {' '.join(others)} (registers.md)")
    try:
        text = sys.stdin.read()
        asked = (Asked if options == sys.argv[1:] else AskedForCode)(text, options)
        if isinstance(asked, AskedForCode):
            text, check = fromcode.listing(text), None
            if "-N" in options:
                text, check = stackcheck.taken_out(text)
            text = asked_for(text, options)
            if "-O" in options:
                text = before_the_passes(text, fast, known)
        else:
            text, check = stackcheck.taken_out(text) if "-N" in options else (text, None)
        source, state = undo(text, op_codes(), asked, "-O" in options, far_data(options), check, fast, known)
    except (Unread, fromcode.Unread) as error:
        sys.exit(f"undo.py: {error}")
    sys.stdout.write(source + "=== A\n" + state)
