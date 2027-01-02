"""The code of a `switch`, that LOWER_SWITCH (switch.c:70) makes of one block of the front end, put together again.
undo.py uses it.  Four shapes:

    compares    up to three cases: cmp R,v / je for each, and a jump to the default (switch.c:212)
    jumps       four or more, close together: a table with a jump for each value (switch.c:300)
    values      four or more, far apart, or a long: the value goes into a variable without a name, and a loop
                looks for it in a table (switch.c:123).  With -G only for a long
    tree        with -G, four or more, far apart: cmp R,v / je for the one in the middle, jg or ja to those that are more,
                and then those that are less; each half is again any of these but the third (switch.c:227)

After it, the block ends with a line `switch X`, X the selector, and a jump `case` for each value, each in a block
of its own after the first; the last one ends with a jmp to the default.  So a block has one jump, as all the others."""
import re


def number_of(operand):
    return getattr(operand, "number", None)


def is_place(operand, registers, segment=None):
    return getattr(operand, "registers", None) == registers and getattr(operand, "segment", 0) == segment


def same(one, two):
    """are they the same place?"""
    if hasattr(one, "key") or hasattr(two, "key"):
        return hasattr(one, "key") and hasattr(two, "key") and one.key() == two.key()
    return number_of(one) is not None and number_of(one) == number_of(two)


def signed(value):
    return (value & 0xFFFF) - ((value & 0x8000) << 1)


def spread(text):
    """a listing with a jump `table:N V` for each entry of a table, in blocks that go on one into the other: tails.py and loads.py
    know what a jump is.  They only undo passes, and give it to gathered() again"""
    if "table " not in text:
        return text
    lines, moved, count, out = text.rstrip("\n").split("\n"), {}, 0, []
    for line in lines:
        if line.startswith("block "):
            count += 1
            moved[int(line.split()[1])] = count
        elif line.startswith(("  jumptable", "  scantable")):
            count += line.count(",")
    count = 0
    for line in lines:
        name, _, rest = line.strip().partition(" ")
        if name == "block":
            count += 1
            out.append(f"block {count}")
        elif name in ("jumptable", "scantable"):
            for n, entry in enumerate(rest.split(", ")):
                value, _, target = entry.partition(":")
                if n:
                    count += 1
                    out.append(f"block {count}")
                out.append(f"  {name}:{value} {moved[int(target)]}")
        elif re.match(r"(j|loop)\w* \d+$", line.strip()):
            out.append(f"  {name} {moved[int(rest)]}")
        else:
            out.append(line)
    return "\n".join(out) + "\n"


def gathered(text):
    """the listing with its tables again, or None when they are no longer whole"""
    if "table:" not in text:
        return text
    head, _, body = text.partition("block 1\n")
    blocks = [block.split("\n")[1:] if n else block.split("\n") for n, block in enumerate(re.split(r"^block (?=\d)", body, flags=re.M))]
    blocks = [[line for line in block if line] for block in blocks]
    place, out = {}, []
    for n, block in enumerate(blocks, 1):
        entry = re.match(r"  (\w+table):(\d+) (\d+)$", block[-1]) if block else None
        if entry and len(block) == 1 and out and out[-1] and isinstance(out[-1][-1], list) and out[-1][-1][0] == entry[1]:
            out[-1][-1].append((entry[2], entry[3]))
            place[n] = None
            continue
        out.append(block[:-1] + [[entry[1], (entry[2], entry[3])]] if entry else block)
        place[n] = len(out)
    lines = [head.rstrip("\n")]
    for n, block in enumerate(out, 1):
        lines.append(f"block {n}")
        for line in block:
            if isinstance(line, list):
                targets = [place[int(target)] for _, target in line[1:]]
                if None in targets:
                    return None
                line = f"  {line[0]} " + ", ".join(f"{value}:{to}" for (value, _), to in zip(line[1:], targets))
            elif re.match(r"  (j|loop)\w* \d+$", line):
                name, target = line.split()
                if place[int(target)] is None:
                    return None
                line = f"  {name} {place[int(target)]}"
            lines.append(line)
    return "\n".join(lines) + "\n"


NEAR = 127                                      # bytes: no jump over so few is far


def size_of(line):
    """the bytes of an instruction; of a jmp, those that it can have"""
    one, two = (*line.operands, None, None)[:2]
    if line.jump:
        return 3 if line.name == "jmp" else 2
    places = [operand for operand in (one, two) if hasattr(operand, "registers")]
    if line.name in ("fwait", "sahf"):
        return 2 if line.name == "fwait" else 1
    size = 2 + (line.name[0] == "f")            # one of the 8087 waits by itself (emitinsn.c:307)
    for place in places:
        size += 2 if place.symbol or not place.registers else 0 if not place.place and place.registers != ("bp",) else 1 if -128 <= signed(place.place & 0xffff) < 128 else 2
        size += bool(place.segment)
    if line.name in ("call", "callf") and not places:
        return 3 + 2 * (line.name == "callf")
    if line.name in ("cbw", "cwd", "xchg") or line.name in ("push", "pop", "inc", "dec") and number_of(one) is not None and line.size == "w":
        return 1
    if isinstance(two, (int, tuple)):
        size += 1 if line.size == "b" or line.name != "mov" and isinstance(two, int) and -128 <= signed(two & 0xffff) < 128 else 2
    return size


class Switches:
    def __init__(self, blocks, line, names, optimized=False, least=1):
        """line: the class of a line; names: the numbers of AX, CX and BX; least: the cases that one with compares has"""
        self.least, self.doubt = least, False       # doubt: an if is as good for a switch there is
        self.blocks, self.line, self.optimized = blocks, line, optimized
        self.ax, self.bx, self.cx = names
        self.coming = {}                        # block -> the blocks that jump there
        for b, block in enumerate(blocks):
            for line_ in block:
                for target in line_.targets():
                    self.coming.setdefault(target, set()).add(b)

    # ---- the pieces of a shape
    def only(self, b, *who):
        """nobody jumps to block b but these"""
        return self.coming.get(b, set()) <= set(who)

    def alone(self, b, name):
        """the target of the one jump that block b is"""
        block = self.blocks[b] if b < len(self.blocks) else []
        return block[0].operands[0] if len(block) == 1 and block[0].name == name else None

    def compare(self, b, register):
        """(value, target, R, the other way) of a block that ends with cmp R,value / je.  Before a far jump the target is
        next and `jne` has the other way"""
        block = self.blocks[b] if b < len(self.blocks) else []
        if len(block) < 2 or block[-1].name not in ("je", "jne") or block[-2].size != "w":
            return None
        to = block[-1].operands[0]
        if block[-1].name == "jne" and sum(size_of(line) for other in self.blocks[b + 1:to] + self.blocks[to:b + 1] for line in other) <= NEAR:
            return None                         # it would show as a je and a jmp
        to = (to, None) if block[-1].name == "je" else (b + 1, to)
        line = block[-2]
        number = number_of(line.operands[0]) if line.operands else None
        if number is None or number >= 8 or register not in (None, number):
            return None
        if line.name == "or" and number_of(line.operands[1]) == number:
            return 0, to[0], number, to[1]
        if line.name == "cmp" and isinstance(line.operands[1], int):
            return signed(line.operands[1]), to[0], number, to[1]
        return None

    # ---- the shapes: (lines before, the line of the selector, cases, default, the next block)
    def tree(self, b):
        found = self.compare(b, None)
        if not found or not self.over(b + 1):
            return None
        register, block = found[2], self.blocks[b]
        self.extra, self.signs = set(), set()
        half = self.half(b, register, True)
        if not half:
            return None
        cases, default, n = half
        for k in range(1, len(cases)):
            value, target = cases[k]
            cases[k] = value + 0x10000 * (value <= cases[k - 1][0]), target
        if len(self.signs) > 1 or not all(one[0] < two[0] for one, two in zip(cases, cases[1:])):
            return None
        line = self.selector(block[-2].operands[0])
        line.extra, line.unsigned = self.extra, self.signs == {"ja"}
        return block[:-2], line, cases, default, n

    def over(self, b):
        """the jump over the half of those that are less"""
        return self.only(b) and (self.alone(b, "jg") or self.alone(b, "ja"))

    def half(self, b, register, first=False):
        """(cases, default, the next block) of the compares or the table that starts at block b"""
        if b >= len(self.blocks):
            return None
        table = None if first else self.jumps(b)
        if table:
            lines, line, cases, default, n = table
            copied = [(one.name, *map(number_of, one.operands)) for one in lines] == [("mov", self.bx, register)]   # its index is in BX
            if not copied and (lines or number_of(line.operands[0]) != register):
                return None
            self.extra |= line.extra
            return cases, default, n
        cases, n = [], b
        while len(cases) < 3:
            found = self.compare(n, register)
            if not found or not first and len(self.blocks[n]) != 2:
                break
            over = not cases and found[3] is None and self.over(n + 1)
            if over:
                self.signs.add(self.blocks[n + 1][0].name)
                less = self.half(n + 2, register)
                more = less and less[2] == over and self.half(over, register)
                return (less[0] + [found[:2]] + more[0], less[1], more[2]) if more and more[1] == less[1] else None
            cases.append(found[:2])
            n += 1
            if found[3] is not None:
                return cases, found[3], n
        default = self.alone(n, "jmp")
        return (cases, default, n + 1) if cases and default is not None else None

    def compares(self, b):
        found = self.compare(b, None)
        if not found:
            return None
        register, cases, n, default = found[2], [found[:2]], b + 1, found[3]
        while default is None and len(cases) < 3 and len(self.blocks[n]) == 2 and self.only(n):
            more = self.compare(n, register)
            if not more or not cases[-1][0] < more[0] + 0x10000 * (more[0] <= cases[-1][0]) < 0x10000:
                break
            cases.append((more[0] + 0x10000 * (more[0] <= cases[-1][0]), more[1]))      # 40000, of an unsigned
            default = more[3]
            n += 1
        if default is None and self.only(n):
            default = self.alone(n, "jmp")
            n += 1
        if len(cases) < self.least:
            return None
        if default is None:
            return None
        body = min(default, *(target for _, target in cases))
        if not self.optimized and body != n and not (body == n + 1 and self.only(n)):   # its body comes next, or what nobody reaches: switch (x) { break; case 1:
            return None
        lines = self.blocks[b][:-2]
        self.doubt |= len(cases) == 1 and found[3] is not None
        if len(cases) == 1 and (cases[0][1] == n and self.made(lines, register, cases[0][0])
                                or register != self.ax and self.read(register, [n, default, cases[0][1]])):
            return None
        if not any(number_of(line.operands[0]) == register for line in lines if line.operands) and not (
                register in (self.ax, 2) and any(line.name in ("call", "callf", "cbw", "cwd", "idiv", "div", "imul", "helper") for line in lines)):
            return None                         # a variable is copied first: this was compared where it is
        return lines, self.selector(self.blocks[b][-2].operands[0]), cases, default, n

    def read(self, register, blocks):
        """is what the register has still wanted in one of these blocks or after them?  Of a selector it is not"""
        seen = set()
        while blocks:
            b = blocks.pop()
            if b in seen or b >= len(self.blocks):
                continue
            seen.add(b)
            for line in self.blocks[b]:
                for n, operand in enumerate(line.operands):
                    number = number_of(operand)
                    if (number is not None and (number == register or number < 8 and number & ~1 == register)
                            and (n or line.name not in ("mov", "lea", "pop"))
                            or register == self.bx and "bx" in (getattr(operand, "registers", None) or ())):
                        return True
                if line.name in ("call", "callf", "helper") or line.operands and number_of(line.operands[0]) == register:
                    break
            else:
                last = self.blocks[b][-1] if self.blocks[b] else None
                blocks += last.targets() if last else []
                if not last or last.name != "jmp":
                    blocks.append(b + 1)
        return False

    @staticmethod
    def made(lines, register, value):
        """`if (e != 5) goto L;` of an e that is worked out has the same code, and is no switch.  What is only read is
        compared where it is, and an op that leaves the flags is not compared with 0 (RESULT_SETS_FLAGS, cgexpr.c:117)"""
        last = next((line for line in reversed(lines) if line.operands and (number_of(line.operands[0]) or 0) & ~1 == register
                     and number_of(line.operands[0]) is not None or line.name in ("cbw", "call", "callf", "idiv", "div", "imul")), None)
        if last is None:
            return False
        if last.name == "mov" and any(line.operands and same(line.operands[0], last.operands[1])
                                      for line in lines[lines.index(last) + 1:]):
            return True                         # x--
        before = lines[lines.index(last) - 1] if last is not lines[0] else last
        if last.name in ("and", "or", "xor") and before.name == "cbw" and -128 <= value < 128 and not any(number_of(o) is not None for o in last.operands[1:]):
            return False                        # of a char and a number, all of it would be done with bytes
        if last.name == "cbw" or last.name == "mov" and last.size == "b":       # a char is compared as one, if the number is
            return not -128 <= value < (128 if last.name == "cbw" else 256)
        return last.name != "mov" and not (value == 0 and last.name in ("add", "sub", "and", "or", "xor"))

    def jumps(self, b):
        block = self.blocks[b]
        table = self.blocks[b + 1] if b + 1 < len(self.blocks) and self.only(b + 1) else []
        if len(table) != 2 or table[1].name != "jumptable" or len(block) < 2 or block[-1].name != "ja" \
                or block[-2].name != "cmp" or number_of(block[-2].operands[0]) != self.bx:
            return None
        targets, default = [target for _, target in table[1].operands], block[-1].operands[0]
        lines, copy, first = block[:-2], None, 0
        if len(lines) > 1 and lines[-1].name == "mov" and number_of(lines[-1].operands[0]) == self.bx \
                and (number_of(lines[-1].operands[1]) or 0) < 8 and number_of(lines[-1].operands[1]) is not None \
                and self.first(lines[-2], lines[-1].operands[1].number) is not None:
            copy = lines.pop()                  # sub ax,3 / mov bx,ax
        register = copy.operands[1] if copy else block[-2].operands[0]
        name = lines[-1].name if lines else ""
        while lines and lines[-1].name == name and self.first(lines[-1], register.number) is not None and (
                first in (0, 1) if name == "dec" else not first):       # SUB_W of 2 is two (emitinsn.c)
            first += self.first(lines.pop(), register.number)
        real = [target != default or n in (0, len(targets) - 1) for n, target in enumerate(targets)]    # the ends are cases
        cases = [(first + n, target) for n, target in enumerate(targets) if real[n]]
        gaps = [(first + n, target) for n, target in enumerate(targets) if not real[n]]
        while gaps and (len(cases) < 4 or len(cases) * 3 < len(targets) - 1):   # a value that says default
            cases.append(gaps.pop(0))
        line = self.selector(register)
        line.extra = {self.bx}
        return lines, line, sorted(cases), default, b + 2

    @staticmethod
    def first(line, register):
        """what the line takes from the register: the first value of a table"""
        if not line.operands or number_of(line.operands[0]) != register:
            return None
        if line.name in ("dec", "inc"):
            return 1 if line.name == "dec" else -1
        if line.name == "sub" and isinstance(line.operands[1], int):
            return signed(line.operands[1])
        return None

    def values(self, b):
        """mov T,X / mov cx,n / mov bx,table; the loop; jmp default; the jump"""
        blocks = self.blocks
        block, step = blocks[b], b + 1
        if len(block) < 3 or block[-1].name != "mov" or number_of(block[-1].operands[0]) != self.bx \
                or block[-2].name != "mov" or number_of(block[-2].operands[0]) != self.cx or b + 4 >= len(blocks):
            return None
        while step < len(blocks) and not (blocks[step] and blocks[step][-1].name == "loop"):
            step += 1
            if step > b + 3:
                return None
        table = blocks[step + 2] if step + 2 < len(blocks) else []
        default = self.alone(step + 1, "jmp")
        if default is None or len(table) != 1 or table[0].name != "scantable":
            return None
        lines, place = block[:-2], blocks[b + 1][-2].operands[1]
        long = step == b + 3
        store = lines[-1 - long]
        if store.name != "mov" or not same(store.operands[0], place):
            store = lines[-1]                   # the high word went first
        cases = []
        for value, target in table[0].operands:     # they are in order (stmtc.c:383)
            value = value if long else signed(value)
            cases.append((value + 0x10000 * (not long and bool(cases) and value <= cases[-1][0]), target))
        if long:
            line = self.line("switch_d", [])
            line.store = place
        else:
            line = self.selector(store.operands[1])
            lines = lines[:-1]
        line.temp = ("register", place.number) if hasattr(place, "number") else ("frame", place.place)
        line.extra = {self.bx, self.cx} | ({self.ax} if not hasattr(place, "number") else set())
        return lines, line, cases, default, step + 3

    def selector(self, operand):
        return self.line("switch_w", [operand])

    # ---- all of them
    def run(self):
        """the blocks with the switches together again, and whether there was one"""
        out, moved, b, found = [], {}, 0, False
        while b < len(self.blocks):
            moved[b] = len(out)
            shape = self.values(b) or self.jumps(b) or self.tree(b) or self.compares(b)
            if not shape:
                if any(line.name in ("jumptable", "scantable", "loop") for line in self.blocks[b]):
                    return None
                out.append(self.blocks[b])
                b += 1
                continue
            lines, line, cases, default, b = shape
            found = True
            out.append([*lines, line])
            for n, (value, target) in enumerate(cases):
                jump = self.line("case", [target])
                jump.value = value
                out += [[]] * (n > 0)
                out[-1] = [*out[-1], jump]
            jump = self.line("jmp", [default])
            jump.default = True
            out.append([jump])
        if any(line.jump and line.operands[0] not in moved for block in out for line in block):
            return None                         # a jump into the compares
        for block in out:
            for line in block:
                if line.jump:
                    line.operands = [moved[line.operands[0]]]
        return out, found


def long_selectors(blocks):
    """the store of a long selector, one line now (longs.py), goes into its switch"""
    for block in blocks:
        for line in [line for line in block if line.name == "switch" and line.size == "d"]:
            at = block.index(line)
            store = block[at - 1] if at else None
            if store is not None and store.name == "mov" and store.size in "ld" and getattr(store.operands[0], "place", None) == line.store.place:
                line.operands, line.how = [store.operands[1]], {n - 1: how for n, how in store.how.items() if n == 1}
                line.extra |= store.extra
                block.remove(store)
