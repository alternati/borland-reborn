"""Undoes ELIMINATE_REDUNDANT_LOADS (peephole.c:135), the last thing -O does: from the listing of the code
(fromcode.py) to listings as they were before it, the likeliest first.  after.md says why in this order.

    python3 loads.py < listing.txt            the first of them

    for text in restored(listing): ...

The pass drops a load of what the register holds already.  So a load put back at a place where the register holds that
value changes nothing in the end: TCC drops it again.  This program does the pass's own sums on the listing to know what
each register holds, and puts a load back where a value is read that was used up.

A load that is there although the register holds that value says that the pass forgot it: a jump came to a place before the
load, and was taken out (jumpopt.c:273 marks the block, and the mark stays).  The block is divided there: in the listings
given, a block nobody jumps to, after one without a jump, is a marked one."""
import itertools
import re
import sys
from collections import Counter

HOMES = {"al": "ax", "ah": "ax", "bl": "bx", "bh": "bx", "cl": "cx", "ch": "cx", "dl": "dx", "dh": "dx"}
WORDS = ("ax", "bx", "cx", "dx")
VARIABLES = ("si", "di")
JUMPS = {"loop", "jmp", "jl", "jg", "jb", "ja", "jle", "jge", "jbe", "jae", "je", "jne"}
READERS = ("fld", "fild", "fadd", "fsub", "fsubr", "fmul", "fdiv", "fdivr", "fcomp")      # of the 8087: they only read memory
# what became of a value: nobody has read it; only stored, x = e; stored, and then came another statement; used
FRESH, STORED, OLD, SPENT = range(4)


class Line:
    def __init__(self, text):
        self.text = text
        self.name, _, rest = text.strip().partition(" ")
        self.operands = rest.split(", ") if rest and self.name != ";" and rest[0] != ";" else []
        self.kind, _, self.size = self.name.replace("callf", "call").partition("_")
        self.given = True           # it was in the code
        self.half = False           # LES of which only the MOV of the low word was in the code
        self.jump = self.name in JUMPS or "table:" in self.name     # an entry of a table (switches.py)


def home(operand):
    """the word register an operand is or is part of, or None"""
    word = HOMES.get(operand, operand)
    return word if word in WORDS + VARIABLES else None


def inside(operand):
    """the registers of an address"""
    return re.findall(r"\b(bx|si|di)\b", operand) if operand.startswith("[") else []


def variable(place):
    """the variable a place is part of: a store to it is one to all of it (VAR_STORE_STAMP)"""
    found = re.match(r"\[(s\d+)", place)
    return found.group(1) if found else home(place) or place


def compares(line):
    """changes nothing: `or ax, ax` is a comparison with 0"""
    return line.kind in ("cmp", "test", "push", "unused", *READERS) or line.kind == "or" and line.operands[0] == line.operands[1]


def once(what):
    """what a line reads and writes is asked a great many times, and never changes"""
    said = {}

    def answer(line):
        known = said.get(line.text)
        if known is None:
            known = said[line.text] = what(line)
        return known
    answer.__doc__ = what.__doc__
    return answer


@once
def reads(line):
    """the registers whose value an instruction needs"""
    kind, operands = line.kind, line.operands
    out = [r for operand in operands for r in inside(operand)]
    if kind == "call" and operands[0][2:4] == "LX":         # a multiplication or a shift of longs (cgoper.c:182-250)
        return ["ax", "dx", "cx"] + ["bx"] * (operands[0][4:7] == "MUL")
    if line.name.startswith("jumptable"):
        return ["bx"]
    if line.jump or kind in ("pop", "call") or kind == "xor" and operands[0] == operands[1]:
        return out
    if kind == "mov" and operands[0][1] == "h":
        return [home(operands[0])]                          # the byte below becomes a word
    if kind in ("cbw", "cwd", "sahf"):
        return ["ax"]
    if kind == "fstsw":
        return out
    if kind in ("imul", "idiv", "div"):
        out.append("ax")
        if line.size == "w" and kind != "imul":
            out.append("dx")
    return out + [home(operand) for operand in operands[1 if kind in ("mov", "lea", "les") else 0:] if home(operand)]


@once
def writes(line):
    """the registers that get a value, a new one or the old one changed"""
    kind, operands = line.kind, line.operands
    if kind == "cbw":
        return ["ax"]
    if kind == "call":
        return ["ax", "dx"]
    if kind == "cwd":
        return ["dx"]
    if kind in ("imul", "idiv", "div"):
        return ["ax", "dx"] if line.size == "w" else ["ax"]
    if line.jump or compares(line):
        return []
    return [home(operand) for operand in operands[:2 if kind == "xchg" else 1] if home(operand)]


class Webs:
    """for each instruction and each register it reads or writes, the web: definitions that share a read"""
    def __init__(self, blocks):
        self.parent = {}
        count, follow = len(blocks), []
        for n, block in enumerate(blocks):
            last = block[-1] if block and block[-1].jump else None
            follow.append([int(last.operands[0]) - 1] if last else [])
            if n + 1 < count and not (last and last.name == "jmp"):
                follow[-1].append(n + 1)
        into, work = [{} for _ in blocks], list(range(count))
        given, calls = [], [any(line.kind == "call" for line in block) for block in blocks]
        for b, block in enumerate(blocks):                  # what it gives to the next ones
            given.append({})
            for i, line in enumerate(block):
                if line.kind == "call":
                    given[b] = {r: d for r, d in given[b].items() if r in VARIABLES}
                given[b].update((r, {(b, i, r, "new")}) for r in writes(line))
        while work:
            b = work.pop(0)
            now = {**{r: d for r, d in into[b].items() if not calls[b] or r in VARIABLES}, **given[b]}
            for c in follow[b]:
                for r, d in now.items():
                    if not d <= into[c].setdefault(r, set()):
                        into[c][r] |= d
                        if c not in work:
                            work.append(c)
        self.out = []                                       # what each block leaves to the next one
        for b in range(count):
            now = dict(into[b])
            for i, line in enumerate(blocks[b]):
                needs = reads(line)
                for r in needs:
                    for d in now.get(r, ()):
                        self.join((b, i, r), d)
                if line.kind == "call":
                    now = {r: d for r, d in now.items() if r in VARIABLES}
                for r in writes(line):
                    now[r] = {(b, i, r, "new")}
                    if r in needs and line.kind not in ("mov", "lea", "imul", "idiv", "div", "xchg", "cbw", "cwd"):
                        self.join((b, i, r), (b, i, r, "new"))          # the old value changed
            self.out.append(now)

        self.into, self.blocks, self.unread = into, blocks, None
        for b in range(count):                              # who reads what came with the block
            for r in self.awaited(b):
                for d in into[b].get(r, ()):
                    self.join((b, r), d)

    def awaited(self, b):
        """the registers that block b reads before it gives them a value"""
        gone, out = set(VARIABLES), []
        for line in self.blocks[b]:
            out += [r for r in reads(line) if r not in gone and r not in out]
            gone |= set(WORDS) if line.kind == "call" else set(writes(line))
        return out

    def lasting(self, targets):
        """the webs of variables in BX, CX and DX: they are alive where a jump arrives, or nobody reads them"""
        if self.unread is None:                             # the same for all the targets
            read = {self.find((b, i, r)) for b, block in enumerate(self.blocks) for i, line in enumerate(block)
                    for r in reads(line)}
            made = {self.find((b, i, home(line.operands[0]), "new"))
                    for b, block in enumerate(self.blocks) for i, line in enumerate(block)
                    if line.kind in ("mov", "lea") and home(line.operands[0]) not in ("ax", *VARIABLES)}
            self.unread = made - read
            self.arriving = [[self.find((b, r)) for r in self.awaited(b) if r != "ax"] for b in range(len(self.blocks))]
        return self.unread.union(*(webs for b, webs in enumerate(self.arriving) if b + 1 in targets))

    def find(self, x):
        while x in self.parent:
            x = self.parent[x]
        return x

    def join(self, a, b):
        a, b = self.find(a), self.find(b)
        if a != b:
            self.parent[a] = b


class Registers:
    """what each register holds, as the pass knows it: (size, place); and what became of the value"""
    def __init__(self, known=False):
        """known: with -Z a store through a pointer changes no variable, for the pass (peephole.c:213)"""
        self.known_all = known
        self.holds, self.use, self.time = {}, {}, 0
        self.address = {}           # the instruction where it was read as an address, once
        self.made = {}              # when it got it
        self.known = {}             # where it was that the pass knew it: (block, line)
        self.plain = {}             # the value is a variable or a number as it was loaded: its place
        self.maybe = {}             # it is a copy of another register, or has one: that register's web
        self.points = set()         # it was read as an address since then
        self.word = None            # where the instruction before stored
        self.spare = {}             # SI or DI with a far pointer for a moment, while BX has another: its place
        self.through = set()        # the last store of this one went where a pointer points
        self.stepped = {}           # x++ after the register held x: (what it held, where the instruction is)

    def stored(self, place, at=None):
        """a variable gets another value; through a pointer (place None) those that live in memory may.  LES loads two
        words: ES has a slot of its own, with the pointer it came from"""
        if place is None and self.known_all:
            return
        self.spare = {r: held for r, held in self.spare.items() if (held[:2] != "[s" if place is None else variable(held) != variable(place))}
        for r, (size, held) in list(self.holds.items()):
            if place is None and held.startswith("[s") or place is not None and variable(held) == variable(place):
                if at is not None and held == place:
                    self.stepped[r] = (size, held), at
                del self.holds[r]

    def forget(self):
        """a jump comes here: what is there may be read, but the pass does not know what it is"""
        self.holds, self.plain, self.stepped, self.spare = {}, {}, {}, {}

    def statement(self, but=None):
        for r, use in self.use.items():
            if use == STORED and r != but:
                self.use[r] = OLD

    def right_first(self, line, register):
        """the second operand got its value before the first one was loaded: it is more than a variable"""
        if len(line.operands) < 2 or line.kind in ("mov", "shl", "shr", "sar") or home(line.operands[1]) != register:
            return False
        first = home(line.operands[0])
        return first in WORDS and first != register and self.made.get(first, 0) > self.made.get(register, 0)

    def makes(self, register, held=None):
        self.use[register] = FRESH
        self.through.discard(register)
        self.address.pop(register, None)
        self.points.discard(register)
        self.made[register] = self.time
        for known in (self.holds, self.plain, self.stepped, self.maybe):
            known.pop(register, None)
        for copy, (other, _) in list(self.maybe.items()):
            if other == register:
                del self.maybe[copy]
        if held:
            self.holds[register], self.plain[register] = held, held[1]

    def step(self, line, before, after, at, pair=False):
        """before, after: the registers that are a variable's, of those the instruction reads and of those it writes;
        at: where it is"""
        self.time += 1
        kind, operands = line.kind, line.operands
        if kind != "mov" or home(operands[0]):
            self.word = None
        target = operands[0] if operands else None
        register = home(target) if target else None
        lent = kind == "les" and register in VARIABLES          # a far pointer there is no variable: BX was taken (regalloc.c:140)
        store = target and not lent and not compares(line) and kind not in ("pop", "xchg", "imul", "idiv", "div", "call") and (
            register is None or register in after or register in VARIABLES)
        value = home(operands[1]) if kind == "mov" else None
        self.points |= {r for operand in operands for r in inside(operand)}
        if (kind == "les" or target == "es") and kind != "push":
            self.holds.pop("es", None)
        for r in writes(line):
            self.spare.pop(r, None)
        if kind == "les" and register in VARIABLES and not inside(operands[1]):
            self.spare[register] = operands[1]
        for r in reads(line):
            if any(r in inside(operand) for operand in operands) and self.use.get(r, FRESH) == FRESH:
                self.address[r] = line
            if r not in before:
                self.use[r] = STORED if store and value == r and r not in inside(target) else SPENT
        if kind == "call":
            self.__init__(self.known_all)
            self.use = dict.fromkeys(WORDS, SPENT)
            self.use["ax"] = self.use["dx"] = FRESH
        elif kind in ("cbw", "cwd", "imul", "idiv", "div"):
            self.makes("ax")
            if kind == "cwd" or kind != "cbw" and line.size == "w":
                self.makes("dx")
                if kind == "imul":
                    self.use["dx"] = SPENT
        elif store:                                         # a variable, or what a pointer points to
            self.known[value] = at
            word, self.word = self.word, target
            if pair and word and (follows(target, word) or follows(word, target)):
                for r in [r for r, (_, held) in self.holds.items() if held == word]:
                    del self.holds[r]                       # the second word of a long is a store to all of it
            self.stored(None if inside(target) else target, at if kind in ("inc", "dec", "add", "sub") else None)
            self.statement(value)
            (self.through.add if inside(target) else self.through.discard)(value)
            if value in WORDS and value not in before and not inside(target) and target != "es":
                plain = self.plain.pop(value, None)
                if plain and (is_number(plain) or register in VARIABLES):
                    self.use[value] = FRESH                 # x = 5; needs no register: it is (x = 5) as a value
                self.holds[value] = line.size, target
        elif kind == "xchg":
            for operand in operands:
                if home(operand) in WORDS:
                    self.makes(home(operand))
        elif kind == "pop":
            self.makes(register)
        elif (register in WORDS or lent) and not compares(line):
            self.known[register] = at
            source = operands[1] if len(operands) > 1 else None
            if kind == "xor" and source == target:
                self.makes(register, (line.size, "0"))
            elif kind in ("lea", "les") and not inside(source) or kind == "mov" and target[1] != "h" and not inside(source) and (
                    home(source) is None or home(source) in before or home(source) in VARIABLES):
                self.makes(register, (line.size or kind, source))
            else:
                self.makes(register)
            if kind == "les" and register in self.holds:
                self.holds["es"] = self.holds[register]


def is_number(held):
    """a constant or an address"""
    return held[0] != "[" and home(held) is None


def loaded(line, register, size, held, late):
    """would the front end load it for this instruction, and not let the instruction have the variable or the number?
    A variable in BX, CX or DX was still in memory when that was decided: they are given out last (regvars.c:220);
    late: the first operand is one"""
    kind, operands = line.kind, line.operands
    if line.jump or size in ("lea", "les") or any(register in inside(operand) for operand in operands):
        return True                                         # an address of the frame is no operand (emitblk.c:317)
    if kind == "call" and register == "cx" and size == "b":
        return True                                         # the count of a shift of a long (cgoper.c:237)
    number = is_number(held)
    if size == "w" and line.size == "b" and home(held) in VARIABLES and kind not in ("imul", "idiv", "div"):
        return True                                         # an int made a char
    if home(held) in VARIABLES and (compares(line) or kind == "mov" and operands[0][1:] != "h"
                       or len(operands) == 2 and home(operands[0]) != register and kind not in ("shl", "shr", "sar")):
        return False
    if kind == "push":
        return number or size == "b"
    if kind == "mov":
        return operands[0][1] == "h" or home(operands[0]) not in VARIABLES and not number
    if kind in ("imul", "idiv", "div"):
        return number or home(operands[0]) != register
    second = len(operands) == 2 and home(operands[1]) == register and home(operands[0]) != register
    if kind in ("shl", "shr", "sar") and second:
        return True
    if second:
        return (home(operands[0]) is None or late and home(operands[0]) in WORDS) and not number
    if compares(line) and home(operands[0]) == register and len(operands) == 2:
        return not number and home(operands[1]) != register and (operands[1][0] == "[" or home(operands[1]) is not None)
    return not number or kind in ("sub", "and", "or", "xor") and home(operands[0]) == register  # 7 - x (simplify.c:431)


def selects(line, before):
    """the first comparison of a switch: `x == 5` alone has no need of a register (cgexpr.c:647)"""
    before = [one for one in before if one and one.kind != ";"]
    if [one.name for one in before] in (["jg"], ["ja"]):        # the lower half of a tree of compares, with -G (switch.c:248)
        return False
    return bool(line) and line.name == "cmp_w" and is_number(line.operands[1]) and not (
        len(before) > 1 and before[-1].name in ("je", "jne") and compares(before[-2]) and before[-2].operands[0] == "ax"
        and (is_number(before[-2].operands[1]) or before[-2].kind == "or"))


def chain(blocks, b, i):
    """do more compares of AX follow this one, or the jump to the default?  Otherwise it may be `(x = e) == 10`"""
    after = [line for line in blocks[b + 1] if line.kind != ";"] if b + 1 < len(blocks) else []
    return blocks[b][-1].name in ("jg", "ja") or bool(after) and (
        after[0].name == "jmp" or len(after) == 2 and after[1].jump and after[0].operands[0] == "ax" and compares(after[0]))


DROPPED = "  ; dropped"                                    # the load after it is not in the code
LED = "  ; led"                                            # the block after this one is a jump alone: who went there was led on


def parse(text):
    """(the first lines, the blocks as lists of Line)"""
    head, blocks = [], []
    for line in text.splitlines():
        if line.startswith("block"):
            blocks.append([])
        elif line.startswith("  "):
            blocks[-1].append(Line(line))
        elif line.strip():
            head.append(line)
    return head, blocks


def segments(blocks):
    """p[i - 8] of a far p: the int is made first, and then come `mov es, [p+2]` and `add bx, [p]` (REASSOCIATE_OPERANDS, constfld.c:663).  If
    ES had the segment already the first of them was dropped.  It goes back where the last segment in ES is of the same pointer"""
    last, wait = None, False                    # the pointer whose segment ES has; its other half is still to come
    for block in blocks:
        i = 0
        while i < len(block):
            line = block[i]
            if line.kind == "call":
                last = None
            elif line.kind == "les":
                last = line.operands[1]
            elif line.name == "mov_w" and line.operands[0] == "es":
                last = next((other.operands[1] for other in block[i + 1:] if other.name in ("mov_w", "add_w") and len(other.operands) > 1
                             and line.operands[1][0] == "[" and follows(line.operands[1], other.operands[1])), None)
                wait = last is not None
            elif wait and line.name in ("mov_w", "add_w") and len(line.operands) > 1 and line.operands[1] == last:
                wait = False
            elif line.name == "add_w" and last and line.operands[1] == last and at_segment(block, i):
                before, offset = place_of(last)
                block.insert(i, Line(f"  mov_w es, {before}{offset + 2:+d}]" if offset != -2 or "bp" in before else f"  mov_w es, {before}]"))
                block[i].given = False
                i += 1
            i += 1


def at_segment(block, i):
    """does the sum of line i become an address with ES?"""
    register = block[i].operands[0]
    for line in block[i + 1:]:
        if any(operand.startswith("[es:" + register) for operand in line.operands):
            return True
        if line.name == "mov_w" and line.operands[1] == register:
            register = line.operands[0]
        elif line.kind == "call" or line.jump or register in writes(line) and register not in reads(line):
            return False
    return False


def added(line, rest):
    """is this `mov es, [p+2]` of an `add bx, [p]`?"""
    return any(other.name == "add_w" and follows(line.operands[1], other.operands[1]) for other in rest[:3])


def whole(blocks):
    """the MOV that were LES"""
    for block in blocks:
        for i, line in enumerate(block):
            if line.name == "mov_w" and line.operands[0] in ("bx", *VARIABLES) and line.operands[1][0] == "[" and segment(
                    block[i + 1:], line.operands[0]) and not by_halves(block[:i]):
                block[i] = Line(f"  les {', '.join(line.operands)}")
                block[i].half = True
            elif line.name == "mov_w" and line.operands[0] == "es" and line.operands[1][0] == "[":
                register = None if added(line, block[i + 1:]) else kept(block[i + 1:])
                if register:
                    before, offset = place_of(line.operands[1])
                    block[i] = Line(f"  les {register}, {before}{offset - 2:+d}]" if offset != 2 or "bp" in before else f"  les {register}, {before}]")
                    block[i].half = True


def by_halves(before):
    """registers are saved between the load of ES and this one: it is no LES"""
    while before and before[-1].kind == "push":
        before = before[:-1]
    return bool(before) and before[-1].text.startswith("  mov_w es,")


def kept(rest):
    """the register that has the offset already where only the segment is loaded, or None if it is loaded too"""
    for line in rest:
        if line.jump or line.kind in ("call", "push", "pop"):
            return None
        for register in ("bx", *VARIABLES):
            if register in writes(line) and register not in reads(line):
                return None
            if any(operand.startswith("[es:" + register) for operand in line.operands) or register in writes(line):
                return register
    return None


def segment(rest, register):
    """is what the register gets the offset of a far pointer?  Its segment was in ES already, and LES was made a MOV"""
    for line in rest:
        for operand in line.operands:
            if register in inside(operand):
                return operand.startswith("[es:" + register)
        if line.kind == "les" or line.operands[:1] == ["es"]:           # another one comes first
            return False
        if line.kind == "call" or register in writes(line) and register not in reads(line):
            return False
    return False


def jumped(blocks):
    """the blocks a jump goes to"""
    return {int(line.operands[0]) for block in blocks for line in block if line.jump}


def put(register, size, held):
    """a load that was dropped"""
    name = size if size in ("lea", "les") else "mov_" + size
    load = Line(f"  {name} {register[0] + 'l' if size == 'b' else register}, {held}"
                if (size, held) != ("w", "0") else f"  xor_w {register}, {register}")
    load.given = False
    return load


def first_reads(block, start):
    """(register, line) for each that is read from there on before it gets a value"""
    gone = set(VARIABLES)
    for n in range(start, len(block)):
        for r in reads(block[n]):
            if r not in gone:
                yield r, n
        gone |= set(reads(block[n])) | (set(WORDS) if block[n].kind == "call" else set(writes(block[n])))


def put_back(blocks, webs, variables, often, once, marks, pair=False, known=False):
    """(the blocks with the loads put back, None, None), or (None, the web of a register that has to be a variable's,
    because no load explains what it is read for, None), or (None, None, (block, line)): there is a mark before that line.
    marks: those known; often: also where a value that was only stored is read once more; once: x *= e has the address
    of x only once; pair: two words that are together have one address"""
    read = {webs.find((b, i, "ax")) for b, block in enumerate(blocks) for i, line in enumerate(block) if line.kind != "unused" and "ax" in reads(line)}
    targets, returns = jumped(blocks), gives(blocks)
    now, out, temporary = Registers(known), [], {}
    uses = Counter(webs.find((b, i, r)) for b, block in enumerate(blocks) for i, line in enumerate(block) for r in reads(line))

    def read_once(b, i):
        return any(uses[webs.find((b, i, r, "new"))] == 1 for r in writes(blocks[b][i]))

    for number, block in enumerate(blocks):
        if number + 1 in targets:                           # CNF_REGS_UNKNOWN
            now = Registers(known)
        out.append([])
        new = out[-1]
        for i, line in enumerate(block if block and block[-1].jump else [*block, None]):
            if (number, i) in marks:
                now = Registers(known)
                new.append(None)
            if line and line.kind == ";":                   # a tail starts: what comes with it is ready before
                for r, j in first_reads(block, i + 1):
                    if webs.find((number, j, r)) in variables or r not in now.holds or converted(now.holds[r][1], block[j]):
                        continue
                    if now.use.get(r) == SPENT or now.use.get(r) == STORED and often:
                        load = put(r, *now.holds[r])
                        temporary[id(load)] = {r} if home(now.holds[r][1]) in WORDS else set(), {r}
                        new.append(load)
                        now.use[r] = FRESH
                now.forget()
                temporary[id(line)] = set(), set()
                new.append(line)
                continue
            if pair and line and line.name == "mov_w" and line.operands[0] == "dx" and now.use.get("ax") in (STORED, OLD) and "ax" in now.holds \
                    and follows(now.holds["ax"][1], line.operands[1]) and stores(block[i + 1:i + 3]):
                new.append(put("ax", *now.holds["ax"]))     # `*p = l`, and only the lower word had to be loaded
                temporary[id(new[-1])] = set(), {"ax"}
                now.use["ax"] = FRESH
            if pair and line and now.use.get("ax") in (STORED, OLD, SPENT) and now.holds.get("ax", ("", ""))[1][:1] == "[" \
                    and ahead(block, i, next((one for one in blocks[number + 1:] if len(one) > 1), [])):
                new.append(put("ax", *now.holds["ax"]))     # u != *n: the lower word was loaded before the upper one
                temporary[id(new[-1])] = set(), {"ax"}
                now.use["ax"] = FRESH
                for r in inside(line.operands[1]):
                    now.address.pop(r, None)                # and the address is not that of a pair that AX is half of
            wanted = reads(line) if line else []
            if line and i + 1 < len(block) and block[i + 1].name.startswith("jumptable"):
                wanted = []                                 # the selector is compared and goes on in BX (switch.c:328)
            if line and i and line.kind in ("shl", "shr", "sar") and line.operands[1] == "1" and line.text == block[i - 1].text:
                wanted = []                                 # a shift by 2 or 3, one op (emitinsn.c)
            spare = next((r for operand in line.operands for r in inside(operand) if r in VARIABLES), None) if line else None
            if spare in now.spare and new and new[-1] and new[-1].text == "  push es":
                new.append(put(spare, "les", now.spare[spare]))     # BX was taken, and this one has a second address
                temporary[id(new[-1])] = set(), set()
                now.use[spare] = FRESH
            before = {r for r in wanted if webs.find((number, i, r)) in variables}
            after = {r for r in writes(line) if webs.find((number, i, r, "new")) in variables} if line else set()
            first = line.operands[0] if line and line.operands else ""
            goes = number + 2 if line is None else int(line.operands[0]) if line.name == "jmp" else 0
            if goes == len(blocks) and not blocks[-1] and line and not returns:
                wanted = []
            elif goes == len(blocks) and not blocks[-1] and line:
                wanted = ["ax"]                             # a return, of a long too
                if pair and ("ax" in now.holds and "dx" in now.holds and follows(now.holds["dx"][1], now.holds["ax"][1])):
                    wanted = ["dx", "ax"]
            elif goes in targets:                           # an arm of ?: leaves a value for who goes on there
                wanted = [r for r in webs.awaited(goes - 1) if r == "ax"]
            for r in dict.fromkeys(wanted):
                use = now.use.get(r, FRESH)
                if line and pair and r in now.address and (moved(now.address[r], line, block[i + 1:]) or upper_first(now.address[r], line) or put_aside(now.address[r], r, block[i:])):
                    continue
                if line and r in now.address and (pair and halves(now.address[r], line) and (line.kind != "push" or now.address[r] is block[i - 1]) or stepped(now.address[r], line, now)
                                                   or i and as_address(block[i - 1], line, read_once(number, i - 1))):
                    del now.address[r]
                    step = block[i + 1] if i + 1 < len(block) else line
                    steps = step.kind in ("inc", "dec", "add", "sub") and step.operands[1:] != line.operands[:1]
                    if line.kind == "mov" and steps and step.operands[0] == line.operands[1]:
                        now.address[r] = line               # *p->q++ of a far pointer: one address, for three
                    continue
                if r in VARIABLES and (r not in now.spare or r not in now.holds) or r in before or use == FRESH or line and i and tested(block[i - 1], line, block[i + 1:]):
                    continue
                k = i - (line is not None and line.kind == "mov")
                if line and k >= 0 and [one.kind for one in block[k:k + 4]] == ["push", "mov", "mov", "pop"] and all(home(one) == r for one in (
                        block[k].operands[0], block[k + 1].operands[0], block[k + 2].operands[1], block[k + 3].operands[0])):
                    continue                                # the allocator put it aside (regalloc.c:140), and that is no use of it
                if pair and r in VARIABLES and line and line.kind == "push" and r in now.spare and saved(block[i + 1:]):
                    continue                                # *q *= *p: the address waits on the stack (regalloc.c:706)
                (size, held), at = (now.holds.get(r) or (None, None)), None
                if held and size != "lea" and home(held) not in VARIABLES and into_another(line, r, after):
                    continue                                # a load into another register is no operand (peephole.c:216)
                if held and line and converted(held, line):
                    continue
                if r == "ax" and line and line.operands[:1] == ["ah"] and i and block[i - 1].name == "mov_b" \
                        and block[i - 1].operands[1] == "al" and webs.find((number, i, "ax", "new")) not in read:
                    continue                                # (unsigned char)(*p = c), and nobody wants it: a statement would not make it again
                if line and goes == len(blocks) and wanted == ["ax"] and "dx" in now.holds and held and follows(held, now.holds["dx"][1]):
                    continue                                # the high word of a long that was compared: nothing is returned
                if held is None and r in now.stepped and now.stepped[r][1][0] == number:
                    (size, held), (_, at) = now.stepped[r]
                can = held is not None and (line is None or at is not None or (size == "lea" or not now.right_first(line, r))
                                            and loaded(line, r, size, held, home(first) in after))
                if r == "ax" and held and held[0] == "[" and size == "w" and selects(line, new or (out[-2] if number else [])) and chain(blocks, number, i):
                    can = True
                if can and r in inside(first) and twice(block, i) and (once or backwards(block, i)):
                    continue
                if use == STORED and (not (often and can) or held.isdigit() or r == "ax" and kept_busy(new)):     # x = 7; has no use for a register: it was
                    if r in now.through:
                        now.holds.pop(r, None)              # a store that is a value is what the register has (peephole.c:183)
                    continue                                                    # y = (x = 7), and here is what reads it
                if r != "ax" and held and home(now.plain.get(r, "")) and r not in now.points and line and not any(
                        r in inside(q) for q in line.operands):
                    return None, webs.find((number, i, r)), None    # x = y in registers: it is x that is read
                if can and r == "ax" and pair and line and line.name == "mov_w" and i and block[i - 1].name == "mov_w" and block[i - 1].operands[1] == "dx" \
                        and follows(first, block[i - 1].operands[0]) and use in (STORED, OLD) and new and new[-1] is block[i - 1]:
                    low = new[-2] if len(new) > 1 else None     # the upper word of a long that is stored
                    if low is not None and low.name == "mov_w" and low.operands[0] == "dx" and follows(held, low.operands[1]):
                        new.insert(len(new) - 2, put(r, size, held))    # it was loaded again, both words
                        temporary[id(new[-3])] = set(), {r}
                        now.use[r] = FRESH
                    continue
                if can:
                    load = put(r, size, held)
                    place = (len(new) - worked_out(new, line, r) if size == "les" else len(new)) if at is None else at
                    while line and at is None and place and new[place - 1]:
                        if not goes_after(new[place - 1], line, r, block[i:]) and not (is_number(held) and is_upper(new[place - 1], line, block[i + 1:])):
                            break
                        place -= 1
                    new.insert(place, load)
                    upper = now.holds.get("ax")
                    if r == "dx" and pair and line and line.kind == "mov" and at is None and block[i + 1:] and upper and upper[0] == size == "w" \
                            and now.use.get("ax") in (STORED, OLD) and follows(upper[1], held) and block[i + 1].kind == "mov" \
                            and block[i + 1].operands[1] == "ax" and follows(block[i + 1].operands[0], first):
                        new.insert(place, put("ax", *upper))    # a long once more: both words, the upper one first
                        temporary[id(new[place])] = set(), {"ax"}
                        now.use["ax"] = FRESH
                    now.use[r] = FRESH
                    now.address.pop(r, None)
                    temporary[id(load)] = {r} if home(held) in WORDS else set(), {r}
                    if at is not None:                      # x++ as a value: x is read before
                        now.stepped = {}
                elif r in now.maybe and now.maybe[r][1] not in variables:
                    return None, now.maybe[r][1], None
                elif r != "ax" and goes != len(blocks):
                    return None, webs.find((goes - 1, r) if goes else (number, i, r)), None
            if line is None:
                break
            if line.kind == "mov" and line.operands[1] in ("ax", "al") and "ax" in now.plain:
                r = home(line.operands[0])                  # a temporary would have been loaded without AX
                if r in WORDS and r not in after:
                    return None, webs.find((number, i, r, "new")), None
            mark = marked(line, block[i + 1:], number, new, now, temporary,
                          lambda later, r: webs.find((number, i + 1 + later, r)) in variables) if line else None
            if mark is not None:
                return None, None, (number, i - mark)
            temporary[id(line)] = set(wanted) - before, set(writes(line)) - after
            new.append(line)
            if line.jump:
                now.statement()
            else:
                now.step(line, before, after, (number, len(new) - 1), pair)
                copied(line, before, after, now, lambda *place: webs.find((number, i, *place)))
    return out, None, None


def kept_busy(new):
    """something was worked out in DX since a value was stored from AX, and it went on without AX: the lowest register that is free is taken
    (PICK_FREE_REGISTER, regalloc.c:664), so AX was not free, and the value of the assignment still waited in it"""
    worked = False
    for line in reversed(new):
        if line is None or line.jump or "ax" in (*reads(line), *writes(line)):
            return False                            # at last, where it was stored
        if line.kind in IN_AX and home(line.operands[0]) == "dx" == line.operands[0]:
            worked = True
        elif line.name == "mov_w" and line.operands[0] == "dx" and worked and line.operands[1][0] == "[":
            return True
    return False


def converted(held, line):
    """a char made an int: a number would be one already (constfld.c), so this is the value of `*p = 7`"""
    return is_number(held) and (line.name == "cbw" or line.kind == "mov" and line.operands[0][1:] == "h")


def gives(blocks):
    """does the function return something?  Somewhere a value is left in AX that only a return can want.  Where none is, the value that
    AX happens to have at an end was of a statement: as `return x;` or not, the code is the same"""
    last = len(blocks)
    for b, block in enumerate(blocks):
        lines = [line for line in block if line.kind != ";"]
        if lines and lines[-1].name == "jmp" and int(lines[-1].operands[0]) == last:
            lines = lines[:-1]
        elif b + 2 != last:
            continue
        if lines and not lines[-1].jump and lines[-1].kind not in ("call", "pop", "imul", "idiv", "div") and "ax" in writes(lines[-1]):
            return True
    return False


def into_another(line, r, after):
    """a register copied into another that is no variable's: it is the value of an assignment, `x = (*p = e)`"""
    if line is None or line.kind != "mov" or home(line.operands[1]) != r:
        return False
    return home(line.operands[0]) in WORDS and home(line.operands[0]) != r and home(line.operands[0]) not in after


def marked(line, rest, number, new, now, temporary, is_variable):
    """how many lines before this one the pass forgot what the registers held, or None if it did not.  The mark is where a
    statement starts: no value waits there in a register or in the stack"""
    if line.kind not in ("mov", "xor", "les") or line.half or home(line.operands[0]) not in WORDS or line.operands[0][1] == "h":
        return None
    register, source = home(line.operands[0]), line.operands[1]
    if line.kind == "xor":
        source = "0" if source == line.operands[0] else None
    if line.kind == "les":
        if ("les", source) not in (now.holds.get(register), now.holds.get("es")):
            return None
    elif now.holds.get(register) != (line.size, source):
        return None
    waits, gone = set(), {register}
    for n, later in enumerate(rest):                        # what is ready now and is read without another load
        waits |= {r for r in reads(later) if r in WORDS and r not in gone and now.use.get(r) == FRESH
                  and not is_variable(n, r)}
        gone |= set(WORDS) if later.kind == "call" else set(writes(later))
    depth = sum((earlier.kind == "push") - (earlier.kind == "pop") for earlier in new if earlier)
    first = now.known[register]
    back = 0
    for k in range(len(new), -1, -1):
        if not waits and depth <= 0:
            return back
        if k == 0 or new[k - 1] is None or first == (number, k - 1):
            return None
        earlier = new[k - 1]
        needs, makes = temporary[id(earlier)]
        waits = waits - makes | needs
        depth -= (earlier.kind == "push") - (earlier.kind == "pop")
        back += earlier.given


def copied(line, before, after, now, web):
    """mov r, q: if the value is wanted once more in the same register, the other one was a variable"""
    if line.kind == "mov" and line.operands[0][1] != "h":
        target, source = (home(operand) if operand in HOMES or operand in WORDS else None for operand in line.operands)
        if target and source and target != source:
            whole = target == "cx" and line.size == "w"     # a temporary is there only to shift by it, and in CL
            if target not in after and (source == "ax" or whole and source not in before):
                now.maybe[source] = target, web(target, "new")
            elif source not in before and source != "ax" and not whole:
                now.maybe[target] = source, web(source)


def stepped(earlier, line, now):
    """*p++ as a value: what was read there has not been used when it is changed, and p was loaded once.  In *p -= *p it was
    loaded twice"""
    if line.kind in ("add", "sub") and home(line.operands[1]) == home(earlier.operands[0]):
        return False
    return earlier.kind == "mov" and line.kind in ("inc", "dec", "add", "sub") and earlier.operands[1] == line.operands[0] \
        and now.use.get(home(earlier.operands[0])) == FRESH


def tested(earlier, line, rest):
    """if (--p->n >= 0) of an unsigned one: the value of the step is read again where it was stored, by the same address (cgoper.c:258),
    and tested in its register.  `if (p->n)` would compare it where it is"""
    return (line.kind == "mov" and earlier.kind in ("inc", "dec", "add", "sub") and earlier.operands[0] == line.operands[1]
            and any(one.kind == "or" and one.operands == [line.operands[0]] * 2 for one in rest[:1]))


def as_address(earlier, line, once):
    """the same with *p->next++, whose old value goes to SI or DI and is only an address, once"""
    step = line.kind in ("inc", "dec", "add", "sub") and earlier.kind == "mov" and earlier.operands[1] == line.operands[0]
    return once and step and earlier.operands[0] in VARIABLES


def twice(block, i):
    """x *= e with x an element: its address serves for reading and for writing (cgoper.c:258)"""
    line, n = block[i], i - 1
    if line.kind != "mov" or home(line.operands[1]) not in ("ax", "dx"):
        return False
    while n >= 0 and block[n].kind not in ("imul", "idiv", "div"):
        n -= 1
    before = block[max(0, n - 6):max(0, n)]
    return any(earlier.kind == "mov" and earlier.operands[1] == line.operands[0] for earlier in before)


def backwards(block, i):
    """x *= 20 has the 20 in DX before x is in AX; in x * 20 it is the other way.  So has x *= e the e, for
    x has to be in AX (cgoper.c:258); in x * e it would be x that comes second, to DX"""
    n = next((n for n in range(i - 1, 1, -1) if block[n].kind == "imul"), 0)
    if n > 2 and block[n].text == "  imul_w dx":
        before = [line.text for line in block[n - 3:n]]
        x = f"  mov_w ax, {block[i].operands[0]}"
        if before == ["  push ax", x, "  pop dx"] or before[2] == x and "dx" in writes(block[n - 2]):
            return True
    return n > 1 and block[n - 1].name == "mov_w" and block[n - 1].operands == ["ax", block[i].operands[0]] \
        and block[n - 2].name == "mov_w" and block[n - 2].operands[0] == block[n].operands[0] and is_number(block[n - 2].operands[1])


def saved(rest):
    """what was pushed is taken back; or else it is an argument"""
    depth = 0
    for line in rest:
        if line.kind == "push":
            depth += 1
        elif line.kind == "add" and line.operands[0] == "sp":
            return False
        elif line.kind == "pop":
            if not depth:
                return line.operands[0] != "cx"
            depth -= 1
    return False


IN_AX = "xor", "and", "or", "add", "sub", "not", "neg", "inc", "dec", "shl", "sar", "shr"


def worked_out(new, line, register):
    """p[2] = x + 3, with p far: the sum in the address needs more registers than the value, and is made first
    (LABEL_REGISTER_NEED, flowblk.c:537).  How many lines back the value starts; 0 if the value is not such a one"""
    first, last = line.operands[0], line.operands[-1]
    if register != "bx" or line.kind != "mov" or not first.startswith("[es:bx+") or home(last) != "ax":
        return 0
    for n in range(len(new) - 1, -1, -1):
        earlier = new[n]
        if earlier is None or not earlier.operands and earlier.name != "cbw":
            return 0
        if earlier.text == "  pop es":          # ES was the address's before
            starts = [m for m in range(n) if new[m] is not None and new[m].text == "  push es"]
            inner = new[starts[-1]:n] if starts else [None]
            return 0 if any(other is None or "bx" in writes(other) or other.kind == "call" for other in inner) else len(new) - starts[-1]
        if "bx" in reads(earlier) or earlier.name != "cbw" and home(earlier.operands[0]) != "ax":
            return 0
        if earlier.kind == "mov" and earlier.operands[0] != "ah" or earlier.kind == "xor" and earlier.operands[0] == earlier.operands[1]:
            return 0 if inside(earlier.operands[1]) or home(earlier.operands[1]) in WORDS else len(new) - n
        if earlier.name != "cbw" and earlier.kind not in (*IN_AX, "mov"):
            return 0
    return 0


def goes_after(earlier, line, register, rest):
    """earlier loads the other operand of the instruction: the first one was loaded before"""
    if register != "bx" and "bx" in inside(line.operands[-1] if line.operands else "") and line.kind != "mov":
        if earlier.text == "  mov_w bx, ax" or line.kind == "cmp" and "bx" in writes(earlier) and earlier.kind != "pop":
            return register not in reads(earlier)           # x < a[i]: x, and then BX
    if register == "bx" and len(line.operands) == 2 and any("bx" in inside(operand) for operand in line.operands):
        if earlier.text == "  push ax" and line.kind == "mov" and "bx" in inside(line.operands[1]):
            return saved(rest)                              # AX is pushed when it is needed for what BX points to
        other = line.operands[0 if "bx" in inside(line.operands[1]) else 1]
        if earlier.kind == "mov" and earlier.operands[0] == other and home(other) in WORDS and not inside(earlier.operands[1]):
            return True                                     # *p = x and x + *p: p, and then x
    if line.kind in ("idiv", "div") and register not in ("ax", "dx") and earlier.text in ("  cwd", "  xor_w dx, dx"):
        return True                                         # the divisor is ready before DX
    if earlier.kind not in ("mov", "xor") or home(earlier.operands[0]) in (None, register, *VARIABLES):
        return False
    source = earlier.operands[1]
    other = home(earlier.operands[0])
    if register in inside(source) or home(source) == register or line.kind in ("shl", "shr", "sar") and inside(source):
        return False
    if line.kind in ("shl", "shr", "sar"):
        return other == "cx" and home(line.operands[1]) == "cx"
    return line.kind in ("cwd", "imul", "idiv", "div") and (is_number(source) or earlier.kind == "xor")


def is_upper(earlier, line, rest):
    """a constant of two words that is an argument: both are made, the upper one first, and then pushed (PUSH_ARGUMENT, cgcall.c:149)"""
    if earlier.text == "  push ax" and line.text == "  push dx":
        return True
    if line.kind != "push" or not rest or rest[0].kind != "push" or earlier.kind not in ("mov", "xor"):
        return False
    low = earlier.operands[0]
    return rest[0].operands[0] == low and home(low) == low and (is_number(earlier.operands[1]) if earlier.kind == "mov" else earlier.operands[1] == low)


def parameters(blocks, webs):
    """the registers the prologue loads with parameters that nothing else reads (EMIT_REGISTER_PARAM_MOVES)"""
    places = [operand for block in blocks for line in block for operand in line.operands]
    for i, line in enumerate(blocks[0]):
        if not (line.kind == "mov" and home(line.operands[0]) in ("bx", "cx", "dx", *VARIABLES)
                and line.operands[1].startswith("[bp+")):
            return
        if places.count(line.operands[1]) == 1:
            yield webs.find((0, i, home(line.operands[0]), "new"))


def written(head, blocks):
    lines = list(head)
    first, count = [], 0                                    # the number of each block, once the marked ones are divided
    for block in blocks:
        count += 1
        first.append(count)
        count += block.count(None)
    count = 0
    for block in blocks:
        count += 1
        lines.append(f"block {count}")
        for line in block:
            if line is None:
                count += 1
                lines.append(f"block {count}")
            else:
                if not line.given and line.operands[1][:3] == "[bp" and line.size in ("b", "w"):
                    lines.append(DROPPED)
                lines.append(f"  {line.name} {first[int(line.operands[0]) - 1]}" if line.jump else line.text)
    return "\n".join(lines) + "\n"


def halves(earlier, line):
    """the two instructions are one of the front end's, with a long or a far pointer: the words of a pair, whose address is
    made once (IND_W and IND_W_NEXT)"""
    if earlier.kind != line.kind and (earlier.kind, line.kind) not in PARTNERS or "b" in (earlier.size, line.size):
        return False
    places = [[operand for operand in one.operands if inside(operand)] for one in (earlier, line)]
    if [len(place) for place in places] != [1, 1]:
        return False
    (one, first), (two, second) = (place_of(place[0]) for place in places)
    if one != two or abs(first - second) != 2:
        return False
    if earlier.kind == "mov" == line.kind and first < second and home(earlier.operands[0]) and home(line.operands[0]):
        return False                                        # a pair is loaded with the upper word first (cgoper.c:93)
    others = [[operand for operand in one.operands if not inside(operand)] for one in (earlier, line)]
    same = bool(others[0]) and others[0] == others[1] and home(others[0][0]) is not None
    return (first < second) == (line.kind in ("adc", "sbb", "or")) if (earlier.kind, line.kind) in PARTNERS else not same


def ahead(block, i, later):
    """the upper word of an unsigned made a long, and the next one to read AX is its lower word.  It was loaded before, even where the other
    upper word is looked at first, in a comparison (EMIT_COMPARE, cgexpr.c:647), or is all that is left of `xor dx, dx; or dx, m`"""
    line, rest = block[i], block[i + 1:]
    if line.text == "  xor_w dx, dx":
        rest = [one for one in rest if one.kind not in ("les", "mov")]
        return (len(rest) == 2 and rest[0].name == "cmp_w" and rest[0].operands[0] == "dx" and rest[1].jump and bool(later)
                and later[0].name == "cmp_w" and later[0].operands[0] == "ax" and next_word(later[0].operands[1], rest[0].operands[1]))
    return upper_first(line, rest[0] if rest else None)


def upper_first(line, after):
    """0 | the upper word of *n is only a load, and the lower words come after it"""
    return (after is not None and line.name == "mov_w" and line.operands[0] == "dx" and after.name in ("or_w", "xor_w") and after.operands[0] == "ax"
            and next_word(after.operands[1], line.operands[1]))


def moved(earlier, line, rest):
    """p->q + i, an argument: the low word in AX, where i was added to it, and the high one pushed from where it is (PUSH_ARGUMENT, cgcall.c:149)"""
    return (line.kind == "push" and bool(line.operands) and bool(rest) and rest[0].text == "  push ax" and earlier.name == "mov_w" and earlier.operands[0] == "ax"
            and next_word(earlier.operands[1], line.operands[0]))


def put_aside(earlier, register, rest):
    """the address of both words waits on the stack while i is added to the first one (SPILL_REGISTER, regalloc.c:706): no use of it"""
    if [line.text for line in rest[:2]] != [f"  push {register}", "  push es"]:
        return False
    depth = 0
    for n, line in enumerate(rest):
        depth += (line.kind == "push") - (line.kind == "pop")
        if not depth:
            return line.text == f"  pop {register}" and n + 1 < len(rest) and moved(earlier, rest[n + 1], rest[n + 2:])
    return False


def next_word(first, second):
    """two operands that are the words of one pair"""
    return inside(first) and inside(second) and place_of(second) == (place_of(first)[0], place_of(first)[1] + 2)


PARTNERS = ("add", "adc"), ("sub", "sbb"), ("mov", "or")            # the last one asks if a long is 0


def place_of(operand):
    """an address and what is added to it: ("[es:bx+s1", 2)"""
    found = re.fullmatch(r"(.*?)([+-][0-9]+)?]", operand)
    return found[1], int(found[2] or 0)


def follows(high, low):
    """the word after that one"""
    if low[:1] != "[" or high[:1] != "[":
        return False
    (one, first), (two, second) = place_of(high), place_of(low)
    return one == two and first == second + 2


def stores(lines):
    """they put DX:AX somewhere"""
    return len(lines) == 2 and lines[0].name == lines[1].name == "mov_w" and [line.operands[1] for line in lines] == ["dx", "ax"] \
        and follows(lines[1].operands[0], lines[0].operands[0])


def has_pairs(blocks):
    """something says that there are longs or far pointers"""
    lines = [line for block in blocks for line in block]
    for block, after in zip(blocks, blocks[1:]):        # two longs compared: the upper words, and then the lower ones (cgexpr.c:671-710)
        ends, starts = ([line for line in one if line.kind != ";"] for one in (block, after))
        if len(ends) > 1 and ends[-1].jump and starts and [(one.name, one.operands[0]) for one in (ends[-2], starts[0]) if one.operands] == [
                ("cmp_w", "ax"), ("cmp_w", "dx")]:
            return True
        if len(ends) > 2 and ends[-1].jump and ends[-3].kind == "mov" and ends[-2].kind == "or" and halves(ends[-3], ends[-2]):
            return True                                 # and is a long 0 (cgexpr.c:585)
    return any(line.kind in ("adc", "sbb", "rcl", "rcr", "les") or line.kind[:4] == "call" and line.operands[0][-1] == "@"
               for line in lines) or any(
        stores(both) for both in zip(lines, lines[1:])) or any(line.kind == "cwd" and after.kind not in ("idiv", "mov") for line, after in zip(lines, lines[1:]))


def restored(text, known=False):
    """the listings, the likeliest first.  known: with -Z"""
    head, blocks = parse(text)
    segments(blocks)
    whole(blocks)
    pairs = has_pairs(blocks)
    webs, seen = Webs(blocks), set()
    given, others = set(parameters(blocks, webs)), set(webs.lasting(jumped(blocks)))
    ways = ((True, given, False), (False, given, False), (True, given, True), (True, set(), False), (False, set(), False))
    for (often, first, once), pair in itertools.product(ways, (pairs, not pairs)):
        variables, marks, out = others | first, set(), None
        while out is None:
            out, web, mark = put_back(blocks, webs, variables, often, once, marks, pair, known)
            if out is None and (web in variables or mark in marks):
                break
            if web:
                variables.add(web)
            if mark:
                marks.add(mark)
        if out is None:
            continue
        out = written(head, out)
        if out not in seen:
            seen.add(out)
            yield out
    if text not in seen:                                    # and none went
        yield text


if __name__ == "__main__":
    if len(sys.argv) != 1:
        sys.exit(__doc__)
    sys.stdout.write(next(restored(sys.stdin.read())))
