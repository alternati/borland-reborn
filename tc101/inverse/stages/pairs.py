"""Values of two registers: far pointers.  TCC makes the two words apart (cgexpr.c, cgoper.c), and the instructions
of the high one say nothing more: here they are taken out, and those of the low one get the size "d".

    mov ax, [m+2]; mov dx, [m]          mov_d dx, [m]           (also les bx, [m])
    mov [n], dx; mov [n+2], ax          mov_d [n], dx           (the high word may be ds or ss)
    push ax; push dx                    push_d dx
    mov dx, [m]; or dx, [m+2]; je       mov_d dx, [m]; null dx; je
    mov es, [m+2]; add bx, [m]      add_d bx, [m]           i + p: the int was made first (REASSOCIATE_OPERANDS, constfld.c:663)
    cmp ax, [n+2]; jne X | cmp dx, [n]; jcc Y       cmp_d dx, [n]; jcc Y

What is seen this way once is a far pointer everywhere, and what is only passed on may be two ints as well."""

AX, DX, BX, ES, DS, SS = 0, 2, 4, 12, 13, 15
SEGMENTS = {"es": ES, "ds": DS, "ss": SS}


def is_reg(operand, *numbers):
    return hasattr(operand, "home") and (not numbers or operand.number in numbers)


def is_mem(operand):
    return hasattr(operand, "registers")


def is_segment(operand, low=None):
    """the segment of a function; low: its offset, that has to be of the same"""
    return isinstance(operand, tuple) and operand[0] == "seg" and (low is None or isinstance(low, tuple) and low[:2] == ("offset", operand[1]))


def above(high, low):
    """the word after that one"""
    return is_mem(high) and is_mem(low) and (high.registers, high.symbol, high.segment, high.place) == \
        (low.registers, low.symbol, low.segment, low.place + 2)


def fixed(mem):
    return is_mem(mem) and mem.registers in ((), ("bp",)) and not mem.segment


class Pairs:
    def __init__(self, blocks, make):
        self.blocks, self.make = blocks, make
        self.known = set()                      # the places in memory that hold a pair
        self.targets = {block[-1].operands[0] for block in blocks if block and block[-1].jump}

    def step(self, b, i, by):
        """the next line that is not out, or None"""
        i += by
        while 0 <= i < len(self.blocks[b]) and self.blocks[b][i].out:
            i += by
        return i if 0 <= i < len(self.blocks[b]) else None

    def seen(self, mem):
        if fixed(mem):
            self.known.add(mem.key())

    # ---- where the two words come from
    def loaded(self, b, i, high, do=True, depth=0):
        """before line i of block b the register high has the high word of a pair, and who gave it is not needed"""
        while i > 0:
            i -= 1
            line = self.blocks[b][i]
            first = line.operands[0] if line.operands else None
            if line.name == "upper" and first.home == high:         # of an int: CWD (longs.py)
                line.out = line.out or do
                return True
            if line.name == "callf":
                if high == DX and do:
                    line.size = "d"
                return high == DX
            if line.name == "mov" and line.size == "d" and is_reg(first) and is_mem(line.operands[1]) and high in line.extra:
                return True                     # longs.py had joined them already: *(p = q) = 0, where q is stored first
            if line.name in ("mov", "les", "xor", "pop", "lea") and is_reg(first) and first.home == high:
                if line.name == "xor" and depth and is_reg(line.operands[1], first.number) and self.step(b, i, 1) is not None:
                    low = self.blocks[b][self.step(b, i, 1)]    # c ? f : 0, and the 0 is far too: an arm of it
                    if low.name == "xor" and low.size == "w" and is_reg(low.operands[1], low.operands[0].number):
                        if do:
                            line.out = line.high = True
                            low.name, low.size, low.operands, low.extra = "mov", "d", [low.operands[0], 0], {high}
                        return True
                if line.name != "mov":
                    return False
                if line.high:
                    return True
                source = line.operands[1]
                after = self.step(b, i, 1)
                whole = is_reg(source, DS, SS) or is_segment(source)
                if after is None or whole:
                    if do and whole:
                        line.out = line.high = True
                    return whole
                low = self.blocks[b][after]
                for other in self.blocks[b][after:]:            # p->q[i - 8]: the int is made between the two
                    if other.name == "add" and is_reg(other.operands[0]) and above(source, other.operands[1]):
                        low = other
                        break
                    if other.out or other.name not in ("mov", "shl", "inc", "dec", "add") or not is_reg(other.operands[0]) or other.operands[0].home in (high, *(
                            {"bx": BX, "si": 8, "di": 9}.get(r) for r in getattr(source, "registers", ()))):
                        break
                if low.name not in ("mov", "add") or low.size != "w" or not is_reg(low.operands[0]) or not above(source, low.operands[1]):
                    return False
                if do:
                    line.out = line.high = True
                    low.size, low.extra = "d", {high}
                    self.seen(low.operands[1])
                return True
            if line.name in ("cwd", "idiv", "div", "imul") and high in (AX, DX):
                return False
            if is_reg(first) and first.home == high and line.name not in ("cmp", "test", "push"):
                return False
        before = [n for n, block in enumerate(self.blocks) if block and block[-1].jump and block[-1].operands[0] == b
                  or n == b - 1 and not (block and block[-1].name == "jmp")]
        if do and not (depth < 4 and bool(before) and all(self.loaded(n, len(self.blocks[n]), high, False, depth + 1) for n in before)):
            return False
        return depth < 4 and bool(before) and all(self.loaded(n, len(self.blocks[n]), high, do, depth + 1) for n in before)

    def high_word(self, b, i, operand, low, do=True):
        """operand is the high word of what has low as the other one"""
        if is_mem(operand):
            if above(operand, low):
                if do:
                    self.seen(low)
                return True
            return False
        if is_segment(operand):
            return is_segment(operand, low)
        if is_reg(operand, DS, SS, ES):
            return is_reg(low) or isinstance(low, (int, tuple)) or operand.number == ES
        return is_reg(operand) and (is_reg(low) or isinstance(low, tuple)) and self.loaded(b, i, operand.home, do)

    # ---- the instructions
    def segments(self, b):
        """what ES, DS and SS do"""
        block = self.blocks[b]
        for i, line in enumerate(block):
            if line.out or not line.operands:
                continue
            first, second = (*line.operands, None)[:2]
            if line.name == "callf" and is_mem(first):          # through a pointer
                self.seen(first)
            if line.name == "les":
                line.name, line.size = "mov", "d"
                self.seen(second)
            elif line.name == "mov" and is_reg(first, ES):
                self.into_es(b, i, second)
            elif line.name == "push" and is_reg(first, ES):
                back = self.popped(b, i)
                if back is not None:            # ES was wanted for something else for a while (regalloc.c)
                    line.out = back.out = True
                else:
                    self.argument(b, i)
            elif line.name == "push" and is_reg(first, DS, SS):
                self.argument(b, i)
            elif line.name == "push" and is_reg(first):         # a segment that waits on the stack: AX was wanted
                back = self.popped(b, i)
                if back is not None:
                    line.out = back.out = True
                    line.out = back.out = self.loaded(b, i, first.home)
            elif line.name == "mov" and is_segment(second) and is_reg(first) and i + 1 < len(block) \
                    and block[i + 1].name == "push" and is_reg(block[i + 1].operands[0], first.number):
                line.out = True
                self.argument(b, i + 1)
            elif line.name == "mov" and is_reg(second, ES) and is_reg(first):
                self.spilled(b, i, first)
            elif line.name == "mov" and is_mem(first) and is_reg(second, DS, SS, ES):
                before = self.step(b, i, -1)
                if before is not None and block[before].name == "mov" and above(first, block[before].operands[0]):
                    line.out, block[before].size = True, "d"
                    block[before].near = second.number != ES        # the offset alone was in a register
                    self.seen(block[before].operands[0])

    def into_es(self, b, i, source):
        block = self.blocks[b]
        if is_mem(source):
            for low in block[i + 1:]:           # les, with something between its two halves; or p[i - 8], where the int is made first
                if low.name in ("mov", "add") and low.size == "w" and above(source, low.operands[1]) and is_reg(low.operands[0]):
                    low.size, block[i].out = "d", True
                    self.seen(low.operands[1])
                    return
        elif is_reg(source) and self.loaded(b, i, source.home):
            block[i].out = True
            for line in reversed(block[:i]):    # the register is not free from the one to the other
                if line.out and line.operands and is_reg(line.operands[0]) and line.operands[0].home == source.home:
                    break
                line.kept = line.kept | {source.home}
        elif is_reg(source):                    # an int with no sign, or a number: its high word is made in the register
            for zero in reversed(block[:i]):
                if zero.out or not zero.operands or not any(is_reg(operand, source.number) for operand in zero.operands):
                    continue
                value = None
                if zero.name == "xor" and is_reg(zero.operands[1], source.number):
                    value = 0
                elif zero.name == "mov" and is_reg(zero.operands[0]):
                    value = zero.operands[1]
                if not isinstance(value, int):
                    return
                reads = []
                for line in block[i + 1:]:
                    if line.name in ("mov", "pop", "les") and is_reg(line.operands[0], ES):
                        break
                    reads += [operand for operand in line.operands if is_mem(operand) and operand.segment == "es"]
                if reads and not any("bx" in operand.registers for operand in reads):       # *(char far *)100
                    zero.out = block[i].out = True
                    block[i + 1].extra = block[i + 1].extra | {source.home}
                    for operand in reads:
                        operand.above = value
                elif not value:
                    zero.out = block[i].out = True
                    new = self.make("long", [type(source)(BX, "w"), type(source)(BX, "w")])
                    new.size, new.how, new.extra = "l", {1: 0}, {source.home}
                    block.insert(i, new)
                return

    def spilled(self, b, i, copy):
        """*p *= *q: the address of *p waits on the stack, its offset and a copy of ES (regalloc.c, cgoper.c:258)"""
        block = self.blocks[b]
        for n in range(i + 1, len(block)):
            if block[n].name == "push" and is_reg(block[n].operands[0], copy.number):
                back = self.popped(b, n)
                if back is None:
                    return
                block[i].out = block[n].out = back.out = True       # ES alone waits, or
                after = next((block[k + 1] for k in range(n, len(block) - 1) if block[k] is back), None)
                if after is not None and after.name == "pop" and block[n - 1].name == "push" and is_reg(block[n - 1].operands[0]):
                    block[n - 1].size, block[n - 1].extra = "d", block[n - 1].extra | {copy.home}
                    block[n - 1].aside = True
                return
            if any(is_reg(operand, copy.number) for operand in block[n].operands):
                return

    def popped(self, b, i):
        depth = 0
        for line in [*self.blocks[b][i + 1:], *(line for block in self.blocks[b + 1:] for line in block)]:
            if line.name == "push":
                depth += 1
            elif line.name == "pop":
                if is_reg(line.operands[0], ES) and not depth:
                    return line
                depth -= 1
                if depth < 0:
                    return None
            elif line.name == "add" and is_reg(line.operands[0], 11):
                depth -= line.operands[1] // 2
        return None

    def argument(self, b, i):
        """push ds, and then the low word"""
        block = self.blocks[b]
        if 0 < i < len(block) - 1:
            made, low = block[i - 1], block[i + 1]
            if low.name == "push" and is_reg(low.operands[0], AX) and not made.out and made.name in ("add", "sub", "inc", "dec") and is_reg(made.operands[0], AX):
                low.late = True                 # the whole pointer was made before (cgcall.c:145)
        for line in self.blocks[b][i + 1:] if not self.settled(self.blocks[b][i + 1:]) else ():
            if line.name == "push" and not line.out:
                line.size, self.blocks[b][i].out = "d", True
                return
        if is_reg(self.blocks[b][i].operands[0], DS, SS):   # f(c ? "a" : "b"): a near value, whose segment goes before the whole of it (cgcall.c:145)
            for c in range(b + 1, len(self.blocks)):
                for line in self.blocks[c]:
                    if line.name == "push" and is_reg(line.operands[0], AX) and any(other[-1].jump and other[-1].operands[0] == c for other in self.blocks[b:c] if other):
                        line.size, line.near, self.blocks[b][i].out = "d", True, True
                        return
                    if line.name in ("push", "pop", "call", "callf"):
                        return

    @staticmethod
    def settled(lines):
        """the block ends in a test, and every push in these lines was for a call that is over: f(g(x) ? "a" : "b")"""
        words, any_ = 0, False
        for line in lines:
            if line.name == "push" and not line.out:
                words, any_ = words + (2 if line.size in "dl" else 1), True
            elif line.name == "pop" and not line.out or line.name == "add" and is_reg(line.operands[0], 11):
                words -= 1 if line.name == "pop" else line.operands[1] // 2
                if words < 0:
                    return False
        return any_ and not words and bool(lines) and lines[-1].jump and lines[-1].name != "jmp"

    def moved_on(self, b, i, home, high):
        """the line that loaded the low word of high, when before line i only an int was added to it"""
        added = False
        for line in reversed(self.blocks[b][:i]):
            first, second = (*line.operands, None, None)[:2]
            if line.name in ("call", "callf"):
                return None
            if line.out or not is_reg(first) or first.home != home:
                continue
            if line.name in ("inc", "dec", "add", "sub") and line.size == "w":
                added = True
            elif line.name == "mov" and is_reg(second):
                home = second.home
            else:
                return line if added and line.name == "mov" and line.size == "w" and above(high, second) else None
        return None

    def half_loaded(self, b, i, low, high):
        """before line i the low word alone was loaded again: its register had got something else, and the other had not (peephole.c:167)"""
        for line in reversed(self.blocks[b][:i]) if is_reg(low) and is_reg(high) else ():
            if line.operands and is_reg(line.operands[0], low.number) and not line.out:
                if line.name == "mov" and line.size == "w" and is_mem(line.operands[1]) and line.operands[1].key() in self.known:
                    line.size, line.extra = "d", line.extra | {high.home}
                return

    def waited(self, b, i, high):
        """the address that line i reads the high word with waited on the stack while the low one was worked on (regalloc.c:706)"""
        block = self.blocks[b]
        back = next((n for n in range(i - 1, -1, -1) if not block[n].out), None)
        if back is not None and block[back].name == "pop" and block[back].operands[0].home in ({"bx": BX, "si": 8, "di": 9}[r] for r in high.registers):
            depth = 0
            for n in range(back - 1, -1, -1):
                line = block[n]
                if line.out or line.name not in ("push", "pop"):
                    continue
                if line.name == "push" and not depth:
                    line.out = block[back].out = is_reg(line.operands[0]) and line.operands[0].home == block[back].operands[0].home
                    return
                depth += 1 if line.name == "pop" else -1

    def together(self, b):
        """two words that go the same way"""
        block = self.blocks[b]
        if len(block) > 3 and block[-1].name in ("je", "jne") and block[-2].name == "or" and block[-3].name in ("inc", "dec", "add", "sub"):
            load, up, test = block[-4:-1]       # while (p--)
            if load.name == "mov" and load.size == "w" and is_mem(up.operands[0]) and above(test.operands[1], load.operands[1]) \
                    and is_reg(load.operands[0]) and is_reg(test.operands[0], load.operands[0].number) \
                    and up.operands[0].key() == load.operands[1].key():
                load.size, test.name, test.operands = "d", "null", test.operands[:1]
                self.seen(load.operands[1])
        for i, line in enumerate(block):
            after = self.step(b, i, 1)
            if line.out or after is None or not line.operands or line.size != "w":
                continue
            if line.name == "mov" and is_mem(line.operands[0]) and is_reg(line.operands[1]):    # *(p = q): each word of the value
                while block[after].name == "mov" and is_reg(block[after].operands[0]) and is_reg(block[after].operands[1], line.operands[1].number) \
                        and self.step(b, after, 1) is not None:         # goes to its register as soon as it is stored (regalloc.c:504)
                    after = self.step(b, after, 1)
            other = block[after]
            if line.name == "mov" and other.name == "mov" and is_mem(line.operands[0]) and other.size == "w" \
                    and above(other.operands[0], line.operands[0]):
                low, high = line.operands[1], other.operands[1]
                if is_reg(high) and is_reg(low) and self.loaded(b, i, high.home) or is_segment(high, low) or \
                        isinstance(high, int) and isinstance(low, int) and line.operands[0].key() in self.known:
                    line.size, other.out = "d", True
                    if "bx" in line.operands[0].registers:
                        for copy in block[i + 1:after]:     # the address is taken until the other word is stored
                            copy.kept = copy.kept | {BX}
                    self.seen(line.operands[0])
                    self.half_loaded(b, i, low, high)
            elif line.name == "push" and other.name == "push" and other.size == "w":
                high, low = line.operands[0], other.operands[0]
                if is_mem(high) and above(high, low) and low.key() in self.known or \
                        is_reg(high) and is_reg(low) and high.home != low.home and self.loaded(b, i, high.home):
                    line.out, other.size = True, "d"
                    continue
                load = self.moved_on(b, i, low.home, high) if is_mem(high) and is_reg(low) else None
                if load:                        # p + 1: an int's PUSH would come before the next one is worked out
                    self.waited(b, i, high)
                    line.out, other.size, load.size = True, "d", "d"
                    self.seen(load.operands[1])
            elif other.name == "or" and after == len(block) - 2 and block[-1].name in ("je", "jne") and line.name == "mov" \
                    and is_reg(line.operands[0]) and is_reg(other.operands[0], line.operands[0].number) and above(other.operands[1], line.operands[1]):
                line.size = "d"                 # if (p) (cgexpr.c:585)
                self.seen(line.operands[1])
                other.name, other.operands = "null", other.operands[:1]
        if len(block) > 1 and block[-1].name in ("je", "jne") and block[-2].name == "or" and len(block[-2].operands) == 2:
            low, high = block[-2].operands
            if is_reg(low) and is_reg(high) and low.home != high.home and self.loaded(b, len(block) - 2, high.home):
                block[-2].name, block[-2].operands = "null", [low]

    def compared(self, b):
        """the high words, and the low ones in the next block (EMIT_COMPARE, cgexpr.c:647)"""
        block, following = self.blocks[b], self.blocks[b + 1] if b + 1 < len(self.blocks) else []
        if len(block) < 2 or b + 1 in self.targets or [line.name for line in following[:1]] != ["cmp"] or len(following) != 2:
            return False
        high, low = block[-2], following[0]
        if high.name != "cmp" or block[-1].name != "jne" or following[1].name not in ("je", "jne") or high.size != "w":
            return False
        pairs = list(zip(high.operands, low.operands))
        ends = len(block) - 2
        if not all(self.high_word(b, ends, one, two, False) for one, two in pairs):
            return False
        for one, two in pairs:
            self.high_word(b, ends, one, two)
        high.out = block[-1].out = True
        low.size = "d"
        return True

    def returned(self, b):
        """a far pointer in DX:AX"""
        block = self.blocks[b]
        if len(block) > 2 and block[-1].name == "jmp" and block[-1].operands[0] == len(self.blocks) - 1 and block[-2].name == "mov":
            low, high = block[-2], block[-3]
            if high.name == low.name == "mov" and is_reg(low.operands[0], AX) and is_reg(high.operands[0], DX) \
                    and above(high.operands[1], low.operands[1]):
                self.loaded(b, len(block) - 1, DX)

    def run(self):
        joined = [self.compared(b) for b in range(len(self.blocks))]
        for b in range(len(self.blocks)):
            self.segments(b)
        count = -1
        while count != len(self.known):         # a place that is a pair here makes others pairs there
            count = len(self.known)
            for b in range(len(self.blocks)):
                self.together(b)
        for b in range(len(self.blocks)):
            self.returned(b)
        for block in self.blocks:
            for line in block:                  # p += 2 changes the low word alone
                if line.name in ("inc", "dec", "add", "sub") and is_mem(line.operands[0]) and line.operands[0].key() in self.known:
                    line.wide = True
        out, moved = [], {}
        for b, block in enumerate(self.blocks):
            moved[b] = len(out)
            if b and joined[b - 1]:
                moved[b] -= 1
                out[-1] += block
            else:
                out.append([])
                out[-1] += block
        for block in out:
            block[:] = [line for line in block if not line.out]
            if block and block[-1].jump:
                block[-1].operands = [moved[block[-1].operands[0]]]
        return out
