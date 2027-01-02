"""Longs in registers.  TCC works out the two words of a long apart, each in a register of its own (cgoper.c:54-420), and
the registers do not say which belong together.  Some instructions do: ADC and SBB go on from an ADD or a SUB, RCL and
RCR from a shift, CWD that no division reads makes one, and the helpers take and give pairs.  From those every high word
is followed back to where it was made, through moves, PUSH and POP; its lines are taken out, and those of the low word
stand for both:

    size "l"    add, sub, and, or, xor, shl, shr, sar, neg, not, cmp of longs; cwd; helper; upper; long
    size "d"    mov, push, pop, call: of two words, whatever they are

Line.how says what the high word of an operand is, when it is not a pair: a number, or "up", the operand is the high word
and the low one is 0."""

AX, DX, BX, CX = 0, 2, 4, 6
CARRY = {"adc": ("add",), "sbb": ("sub", "neg"), "rcl": ("shl",), "rcr": ("sar", "shr")}
HELPERS = {"LXMUL": "LMUL", "LXLSH": "LSHL", "LXRSH": "LSAR", "LXURSH": "LSHR",         # cgoper.c:182-250
           "LDIV": "LDIV", "LUDIV": "LUDIV", "LMOD": "LMOD", "LUMOD": "LUMOD"}
PASSING = ("mov", "pop", "push", "les", "xchg")                         # what the allocator puts between two ops
SAME = ("and", "or", "xor", "not")                                      # one op for each word, and nothing between them
# the jumps of a comparison: after the high words, after them again, after the low words -> the comparison (cgexpr.c:671-710)
THREE = {("jg", "jne", "ja"): "jg", ("ja", "jne", "ja"): "ja", ("jl", "jne", "jb"): "jl", ("jb", "jne", "jb"): "jb",
         ("jl", "jg", "jbe"): "jle", ("jb", "ja", "jbe"): "jbe", ("jg", "jl", "jae"): "jge", ("ja", "jb", "jae"): "jae"}


def is_reg(operand, *numbers):
    return hasattr(operand, "home") and operand.number != 11 and (not numbers or operand.number in numbers)


def is_mem(operand):
    return hasattr(operand, "registers")


def above(high, low):
    """the word after that one"""
    return is_mem(high) and is_mem(low) and (high.registers, high.symbol, high.segment, high.place) == \
        (low.registers, low.symbol, low.segment, low.place + 2)


def helper(operand):
    """what a call multiplies, divides or shifts: the name TCC gives it, N_LXMUL@ or F_LXMUL@"""
    return HELPERS.get(operand[1][2:-1]) if isinstance(operand, tuple) and operand[1][-1] == "@" else None


class Longs:
    def __init__(self, blocks, make, register):
        self.blocks, self.make, self.register = blocks, make, register
        self.known, self.done, self.dropped = set(), {}, set()
        self.pairs = {}                         # (line, operand) -> its other word is known
        self.last = len(blocks) - 1
        self.gives = False              # it is known that the function gives a long or a far pointer
        self.maybe = False              # it can be, from the last thing it does
        self.going = set()              # the lines whose pair is being looked for

    # ---- the flow of the words
    def effects(self, b, i):
        """the registers that a line reads, and those it gives a value or destroys"""
        line = self.blocks[b][i]
        name, operands = line.name, line.operands
        uses, defs = set(), set()
        for operand in operands:
            if is_mem(operand):
                uses |= {{"ax": 0, "dx": 2, "bx": 4, "cx": 6, "si": 8, "di": 9}[r] for r in operand.registers if r != "bp"}
                if operand.segment == "es":
                    uses.add(12)
        homes = [operand.home if is_reg(operand) else None for operand in operands]
        if name in ("cwd", "cbw"):
            return {AX}, {AX, DX} if name == "cwd" else {AX}
        if name in ("idiv", "div", "imul"):
            uses |= {home for home in homes if home is not None} | {AX} | ({DX} if name != "imul" and line.size == "w" else set())
            return uses, {AX, DX} if line.size == "w" else {AX}
        if name in ("call", "callf"):
            kind = helper(operands[0])
            uses |= {home for home in homes if home is not None}
            if kind in ("LMUL", "LSHL", "LSAR", "LSHR"):
                uses |= {AX, DX, CX} | ({BX} if kind == "LMUL" else set())
            return uses, {AX, DX, BX, CX}
        if name in ("fcomp", "fcompp"):
            return uses, {AX}
        if line.jump:
            return uses, defs
        if name == "les":
            return uses, {homes[0], 12}
        if name in ("mov", "lea", "pop") or name in ("xor", "sbb") and len(homes) == 2 and homes[0] == homes[1] is not None \
                and operands[0].number == operands[1].number:
            if name == "mov" and is_reg(operands[0]) and operands[0].size == "b" and operands[0].number & 1:
                uses.add(homes[0])
            if name == "sbb":
                uses.add(homes[0])
            if name == "mov" and homes[1] is not None:
                uses.add(homes[1])
            if homes[0] is not None:
                defs.add(homes[0])
            return uses, defs
        uses |= {home for home in homes if home is not None}
        if name == "xchg":
            defs |= set(homes)
        elif name not in ("cmp", "test", "push", "rint") and homes and homes[0] is not None:
            defs.add(homes[0])
        return uses, defs

    def flow(self):
        """(block, line, register) -> the lines that gave the register what is read there; and the other way"""
        following = {}
        for b, block in enumerate(self.blocks):
            last = block[-1] if block else None
            following[b] = [last.operands[0]] if last and last.jump else []
            if not (last and last.name == "jmp") and b < self.last:
                following[b].append(b + 1)
        into, work = {b: {} for b in following}, list(following)
        self.use, self.end = {}, {}
        made = {(b, i): self.effects(b, i) for b, block in enumerate(self.blocks) for i in range(len(block))}
        while work:
            b = work.pop(0)
            now = {r: set(d) for r, d in into[b].items()}
            for i in range(len(self.blocks[b])):
                uses, defs = made[b, i]
                for r in uses:
                    self.use[b, i, r] = set(now.get(r, ()))
                for r in defs:
                    now[r] = {(b, i)}
            self.end[b] = now
            for c in following[b]:
                for r, d in now.items():
                    if not d <= into[c].setdefault(r, set()):
                        into[c][r] |= d
                        if c not in work:
                            work.append(c)
        self.used = {}
        for (b, i, r), d in self.use.items():
            for at in d:
                self.used.setdefault((*at, r), set()).add((b, i))
        self.stack()

    def stack(self):
        """each POP and the PUSH it takes, and what each helper that divides takes"""
        self.pushed, self.taken, waiting, cleaned = {}, {}, [], set()
        for b, block in enumerate(self.blocks):
            for i, line in enumerate(block):
                if line.name == "push":
                    waiting.append((b, i))
                elif line.name == "rpush":
                    waiting += [(b, i)] * {"flt": 2, "dbl": 4, "ldbl": 5}[line.size]
                elif line.name == "pop" and waiting and (b, i) not in cleaned:
                    self.pushed[b, i] = waiting.pop()
                elif line.name == "add" and getattr(line.operands[0], "number", None) == 11:
                    del waiting[len(waiting) - line.operands[1] // 2:]
                elif line.name in ("call", "callf") and helper(line.operands[0]) in ("LDIV", "LUDIV", "LMOD", "LUMOD"):
                    self.taken[b, i] = waiting[-4:]
                    del waiting[-4:]
                elif line.name in ("call", "callf"):        # POP CX is as short as ADD SP, 2
                    for n in range(i + 1, min(i + 3, len(block))):
                        if block[n].name != "pop" or getattr(block[n].operands[0], "home", None) != CX or (b, n, CX) in self.used or not waiting:
                            break
                        waiting.pop()
                        cleaned.add((b, n))

    # ---- where a high word was made
    def drop(self, b, i):
        """the line is of a high word: what it does to its register goes to the line after it"""
        if (b, i) not in self.dropped:
            self.dropped.add((b, i))
            self.blocks[b][i].out = True

    def below(self, b, i, mem):
        """the line that reads the low word, whose high one is read here: the next one, or the one before in a copy"""
        block = self.blocks[b]
        for j in range(i + 1, min(i + 9, len(block))):
            if any(above(mem, operand) for operand in block[j].operands) and block[j].name == "mov" and is_reg(block[j].operands[0]):
                return j
            if block[j].name not in PASSING and (b, j) not in self.dropped:
                break
        for j in range(i - 1, max(-1, i - 5), -1):
            if block[j].name == "mov" and is_reg(block[j].operands[0]) and above(mem, block[j].operands[1]):
                return j
        return None

    def beside(self, b, i):
        """the op of the low words, before the one of the high words here"""
        block, line = self.blocks[b], self.blocks[b][i]
        for j in range(i - 1, -1, -1):
            other = block[j]
            if other.name == line.name and not other.out and other.size in "wl":
                own = [operand.home for operand in (other.operands[0], line.operands[0]) if is_reg(operand)]
                return j if len(own) == 2 and own[0] != own[1] or above(line.operands[0], other.operands[0]) else None
            if other.name not in PASSING:
                return None
        return None

    def claim(self, at, r, do):
        """what line at gives register r is a high word; -> "pair", when that is all it can be; a number; "plain"; None"""
        b, i = at
        if (at, r) in self.done:
            if do:
                self.asked.add((at, r))
            return self.done[at, r]
        line = self.blocks[b][i]
        name, operands = line.name, line.operands
        found = "plain"
        if name == "mov" and line.size == "w" and is_reg(operands[0]):
            source = operands[1]
            if is_reg(source) and source.number > 11:
                found = "segment"
            elif is_reg(source):
                found = self.claims(b, i, source.home, do)
            elif isinstance(source, int):
                found = source & 0xFFFF
            elif is_mem(source):
                j = self.below(b, i, source)
                if j is not None:
                    found = "pair"
                    if do:
                        self.blocks[b][j].size = "d"
                        self.know(self.blocks[b][j].operands[1])
            if do and found != "plain":
                self.drop(b, i)
        elif name == "xor" and len(operands) == 2 and is_reg(operands[1]) and operands[0].number == operands[1].number:
            found = 0
            if do:
                self.drop(b, i)
        elif name == "pop" and at in self.pushed:
            pb, pi = self.pushed[at]
            source = self.blocks[pb][pi].operands[0]
            if is_reg(source):
                found = self.claims(pb, pi, source.home, do)
                if do and found != "plain":
                    self.drop(b, i)
                    self.drop(pb, pi)
        elif name == "xchg":
            mine, other = operands if operands[0].home == r else operands[::-1]
            found = self.claims(b, i, other.home, do)
            if do and found != "plain":         # the other value alone goes on
                line.name, line.operands = "mov", [other, mine]
        elif name == "cwd" and r == DX:
            found = "pair"
            if do:
                line.size = "l"
        elif name in ("call", "callf", "helper") and r == DX:
            found = "pair"
            if do and name != "helper" and not helper(operands[0]):
                line.size = "d"
        elif name in CARRY and not self.borrow(line):
            found = "pair"
        elif name in ("sar", "shr") and any(other.name == "rcr" for other in self.blocks[b][i + 1:i + 6]):
            found = "pair"
        elif name in SAME:
            j = self.beside(b, i)
            if j is not None and (b, i) not in self.going:      # in a loop its own value can come round
                self.going.add((b, i))
                if self.word(b, j, i, do):
                    found = "pair"
                self.going.discard((b, i))
        if do and found != "plain":
            self.done[at, r] = found
            self.asked.add((at, r))
        return found

    def claims(self, b, i, r, do):
        """the same of whoever gave the register that line i of block b reads"""
        found = {at: self.claim(at, r, False) for at in self.use.get((b, i, r), ())}
        if not found:
            return "plain"
        if len(found) == 1:
            (at, one), = found.items()
            return self.claim(at, r, do) if do else one
        if "plain" in found.values():
            return "plain"
        if do:                                  # the arms of a ?:, one a number
            for at, one in found.items():
                self.claim(at, r, True)
                if isinstance(one, int):
                    self.arms.append((at, one))
        return "pair" if "pair" in found.values() else "segment" if "segment" in found.values() else "arms"

    def know(self, mem):
        if is_mem(mem) and mem.registers in ((), ("bp",)) and not mem.segment:
            self.known.add(mem.key())

    # ---- an op of two pairs
    @staticmethod
    def borrow(line):
        """sbb x, x of !x (cgoper.c:332)"""
        return line.name == "sbb" and is_reg(line.operands[0]) and is_reg(line.operands[1], line.operands[0].number)

    def word(self, b, i, j, do=True):
        """line i has the low words of what line j has the high ones"""
        low, high = self.blocks[b][i], self.blocks[b][j]
        if len(low.operands) != len(high.operands):
            return False
        places = [k for k in range(len(low.operands)) if not (k and low.name in ("shl", "shr", "sar", "rcr"))]
        if not all(self.link(b, i, k, j, k, False) for k in places):
            return False
        if do:
            low.size = "l"
            for k in places:
                self.link(b, i, k, j, k)
            self.drop(b, j)
            if is_reg(high.operands[0]):
                self.done[(b, j), high.operands[0].home] = "pair"
        return True

    def link(self, b, i, k, j, m, do=True, sure=False):
        """operand k of line i is the low word of what has operand m of line j as the high one.  sure: only if that is
        all they can be"""
        line = self.blocks[b][i]
        low, high = line.operands[k], self.blocks[b][j].operands[m]
        return self.joined(b, line, k, low, i, high, j, do, sure)

    def joined(self, b, line, k, low, i, high, j, do=True, sure=False):
        if is_mem(high):
            if above(high, low):
                if do:
                    self.know(low)
                return not sure or low.key() in self.known or not is_mem(low)
            made = self.use.get((b, i, low.home), ()) if is_reg(low) else ()
            if len(made) == 1 and low.home <= CX:       # the low word was loaded before, for the other block
                (n, m), = made
                load = self.blocks[n][m]
                if load.name == "mov" and load.size in "wd" and is_reg(load.operands[0]) and above(high, load.operands[1]):
                    if do:
                        load.size = "d"
                        self.know(load.operands[1])
                    return True
            if sure or not self.nothing(b, i, low, do):
                return False
            if do:
                line.how[k], line.operands[k] = "up", high
            return True
        if isinstance(high, int):
            if do:
                line.how[k] = high & 0xFFFF
            return not sure
        if not is_reg(high):
            return False
        if high.number > 11:
            line.near = line.near or do and high.number != 12       # DS or SS: the offset alone was in a register
            return True
        if is_reg(low):                         # each loaded from memory: from two words that are together
            one, two = self.loaded(b, i, low.home), self.loaded(b, j, high.home)
            if one and two and not above(two, one):
                return False
        found = self.claims(b, j, high.home, False)
        if found == "plain":
            if sure or not self.nothing(b, i, low, do):
                return False
            made = self.use.get((b, j, high.home), ())
            if do and len(made) == 1 and max(made) in self.pushed and i < max(made)[1] and max(made)[0] == b:
                pop = max(made)                 # it waited on the stack until the low words were done
                pb, pi = self.pushed[pop]
                new = self.make("long", [low, self.blocks[pb][pi].operands[0]])
                new.size, new.how = "l", {1: "up"}
                self.blocks[pb][pi].before.append(new)
                self.drop(pb, pi)
                self.drop(*pop)
            elif do and k == 0 and line.name in ("add", "sub", "and", "or", "xor", "shl", "shr", "sar", "neg", "not"):
                new = self.make("long", [low, high])        # what works on it leaves it where the low word is
                new.size, new.how = "l", {1: "up"}
                zeros = self.use.get((b, i, low.home), ())      # it is made where the 0 is, before the address of the other operand
                there = max(zeros)[1] if len(zeros) == 1 and max(zeros)[0] == b else i
                ready = all(other == b and at < there for other, at in self.use.get((b, j, high.home), ()))
                (self.blocks[b][there] if ready else line).before.append(new)
            elif do:
                line.how[k], line.operands[k] = "up", high
            return True
        if found == "pair" and is_mem(low):     # its low word would be in a register too
            return False
        if do:
            self.claims(b, j, high.home, True)
            if isinstance(found, int):
                line.how[k] = found
        return not sure or not isinstance(found, int)

    def loaded(self, b, i, r):
        """the place that the register read there was loaded from, when that is all that was done to it"""
        made = self.use.get((b, i, r), ())
        line = self.blocks[max(made)[0]][max(made)[1]] if len(made) == 1 else None
        return line.operands[1] if line and line.name == "mov" and line.size in "wd" and is_mem(line.operands[1]) else None

    def nothing(self, b, i, low, do):
        """the low word is 0: the high one was a low word (<< 16)"""
        if low == 0 and isinstance(low, int):
            return True
        if not is_reg(low):
            return False
        found = self.use.get((b, i, low.home), ())
        for n, at in enumerate(found):
            line = self.blocks[at[0]][at[1]]
            if line.name == "pop" and at in self.pushed and len(found) == 1:     # it waited on the stack
                pb, pi = self.pushed[at]
                source = self.blocks[pb][pi].operands[0]
                if not is_reg(source) or not self.nothing(pb, pi, source, do):
                    return False
                if do:
                    self.drop(*at)
                    self.drop(pb, pi)
                    self.asked.add((at, low.home))
                return True
            if len(found) > 1 or line.size != "w" or not (line.name == "xor" and is_reg(line.operands[1]) or line.name == "mov" and line.operands[1] == 0
                                      and isinstance(line.operands[1], int)):
                return False
            if do:
                self.drop(*at)
                self.asked.add((at, low.home))
        return bool(found)

    # ---- who shows that there are pairs
    def carried(self):
        for b, block in enumerate(self.blocks):
            for j, line in enumerate(block):
                if line.name not in CARRY or line.out or self.borrow(line):
                    continue
                i = j - 1
                while i >= 0 and block[i].name not in CARRY[line.name]:
                    i -= 1
                if i < 0:
                    continue
                if line.name == "rcr":          # the high word goes first
                    line.name = block[i].name
                    if not self.word(b, j, i):
                        line.name = "rcr"
                elif block[i].name == "neg":    # neg high; neg low; sbb high, 0
                    h = next((n for n in range(i - 1, -1, -1) if block[n].name == "neg"), None)
                    if h is not None and self.word(b, i, h):
                        self.drop(b, j)
                        self.done[(b, j), line.operands[0].home] = "pair"
                else:
                    apart = self.apart(b, i, j)
                    if self.word(b, i, j) and apart:
                        block[i].kind = "apart"

    def apart(self, b, i, j):
        """p - q of two far pointers: the 0 of each upper word is made after the two operands (cgoper.c:383), and not when the first is a long"""
        low, high = self.blocks[b][i], self.blocks[b][j]
        if low.name != "sub" or len(low.operands) != 2 or not all(is_reg(line.operands[0]) for line in (low, high)) or high.operands[1:] != [0]:
            return False
        zero, made = (self.use.get((b, n, line.operands[0].home), ()) for n, line in ((j, high), (i, low)))
        if len(zero) != 1 or len(made) != 1 or not is_mem(low.operands[1]) or max(zero)[0] != b or max(made)[0] != b or self.blocks[b][max(zero)[1]].name != "xor":
            return False
        return any(self.blocks[b][at].name in ("mov", "les", "lea") and is_reg(self.blocks[b][at].operands[0], BX, 8, 9) for at in range(max(made)[1] + 1, max(zero)[1]))

    def helped(self):
        for b, block in enumerate(self.blocks):
            for i, line in enumerate(block):
                kind = helper(line.operands[0]) if line.name in ("call", "callf") else None
                if not kind:
                    continue
                new = self.make("helper", [])
                new.kind, new.size = kind, "l"
                reg = self.register
                if (b, i) in self.taken:
                    good = len(self.taken[b, i]) == 4
                    for (hb, hi), (lb, li) in zip(self.taken[b, i][::2], self.taken[b, i][1::2]):
                        if hb != lb or not self.link(lb, li, 0, hi, 0, False):
                            good = False
                    if good:
                        for (hb, hi), (lb, li) in zip(self.taken[b, i][::2], self.taken[b, i][1::2]):
                            self.link(lb, li, 0, hi, 0)
                            self.blocks[lb][li].size = "d"
                            self.drop(hb, hi)
                else:
                    pairs = [(AX, DX), (BX, CX)] if kind == "LMUL" else [(AX, DX)]
                    new.operands = [reg(low, "w") for low, _ in pairs] + ([] if kind == "LMUL" else [reg(CX, "b")])
                    good = all(self.joined(b, new, k, new.operands[k], i, reg(high, "w"), i, False) for k, (_, high) in enumerate(pairs))
                    if good:
                        for k, (_, high) in enumerate(pairs):
                            self.joined(b, new, k, new.operands[k], i, reg(high, "w"), i)
                if good:
                    new.old = line
                    block[i] = new

    def twice(self):
        """AND, OR and XOR have no carry: two of them are of longs when what one works on is a high word"""
        for b, block in enumerate(self.blocks):
            for j, line in enumerate(block):
                if line.name not in ("and", "or", "xor") or line.out or line.size != "w" or not is_reg(line.operands[0]):
                    continue
                i = self.beside(b, j)
                if i is None or not is_reg(block[i].operands[0]):
                    continue
                if line.operands[1] == 0 and isinstance(line.operands[1], int):
                    self.word(b, i, j)              # x ^ 0 of an int is not made (simplify.c)
                    continue
                for operand in line.operands:
                    made = self.use.get((b, j, operand.home), ()) if is_reg(operand) else ()
                    if made and all(at[0] == b and at[1] < i for at in made) and self.claims(b, j, operand.home, False) == "pair":
                        self.word(b, i, j)
                        break

    def stored(self):
        """two words that go to memory or on the stack one after the other"""
        for b, block in enumerate(self.blocks):
            for i, line in enumerate(block):
                if line.out or line.size != "w" or line.name not in ("mov", "push", "and", "or", "xor") or line.jump:
                    continue
                j = i + 1
                while j < len(block) and (block[j].out or block[j].name in ("mov", "pop") and is_reg(block[j].operands[0])):
                    j += 1
                if j >= len(block) or block[j].name != line.name or block[j].size != "w" or block[j].out:
                    continue
                other = block[j]
                if line.name == "push":
                    if j == i + 1 and self.argument(b, i, j):
                        self.link(b, j, 0, i, 0)
                        other.size = "d"
                        self.drop(b, i)
                    continue
                if not above(other.operands[0], line.operands[0]):
                    continue
                if any(not block[n].out and block[n].name == "mov" and not is_reg(other.operands[1], block[n].operands[0].number)
                       and not (is_reg(line.operands[1]) and is_reg(block[n].operands[1], line.operands[1].number)) for n in range(i + 1, j)):
                    continue                    # another statement, and no copy of what is stored
                one, two = line.operands[1], other.operands[1]
                if is_reg(one) and is_reg(two, one.number) and not self.number(b, j, two) and self.use.get((b, i, one.home)) != self.use.get((b, j, one.home)) \
                        and not any(at in self.pushed for at in self.use.get((b, j, one.home), ())):
                    continue                    # the register had one and then the other: two members of a struct
                sure = line.operands[0].key() not in self.known and "bx" not in line.operands[0].registers  # an int's is made again
                if line.operands[1] == 0 and isinstance(line.operands[1], int) and is_reg(other.operands[1]):
                    made = self.use.get((b, j, other.operands[1].home), ())     # x = 0 is said before y is worked out
                    sure = sure and not (made and all(at[0] == b and at[1] < i for at in made)
                                         and other.operands[1].home in (AX, DX, BX, CX))
                if self.number(b, i, line.operands[1]) and self.number(b, j, other.operands[1]) \
                        and line.operands[1].home != other.operands[1].home:        # x = y = 0: ints would have the number in one register
                    sure = False
                made = self.use.get((b, j, DX), ()) if is_reg(other.operands[1], DX) and is_reg(line.operands[1], AX) else ()
                if len(made) == 1 and max(made)[0] == b and max(made)[1] < i and self.number(b, j, other.operands[1]) and (
                        not self.number(b, i, line.operands[1]) or any(self.blocks[n][m].size == "b" for n, m in self.use.get((b, i, AX), ()))):
                    sure = False                # x = y of a y with no sign, and x is used again: else 0 would go straight to the high word
                    self.noughts |= set(made)
                if self.link(b, i, 1, j, 1, False, sure):
                    self.know(line.operands[0])
                    self.link(b, i, 1, j, 1)
                    line.size = "d" if line.name == "mov" else "l"
                    self.drop(b, j)

    def number(self, b, i, operand):
        """what this register has there is a number"""
        made = self.use.get((b, i, operand.home), ()) if is_reg(operand) and operand.home <= CX else ()
        lines = [self.blocks[n][m] for n, m in made if n == b]
        return len(lines) == len(made) == 1 and (lines[0].name == "mov" and isinstance(lines[0].operands[1], int)
                                                 or lines[0].name == "xor" and is_reg(lines[0].operands[1], lines[0].operands[0].number))

    def argument(self, b, i, j):
        """two PUSH are of a long: both words were made before the first of them (cgcall.c:127)"""
        high, low = self.blocks[b][i].operands[0], self.blocks[b][j].operands[0]
        if (b, i) in self.pushed.values() or (b, j) in self.pushed.values():
            return False
        if is_mem(high) or is_mem(low):
            return is_mem(high) and above(high, low) and (low.key() in self.known or "bx" in low.registers)
        if not is_reg(high) or not is_reg(low) or high.home > CX or low.home > CX or high.home == low.home:
            return False
        lows, highs = self.use.get((b, j, low.home), ()), self.use.get((b, i, high.home), ())
        if self.link(b, j, 0, i, 0, False, True):
            return True
        return self.link(b, j, 0, i, 0, False) and all(len(self.used.get((*at, r), ())) == 1 and at[0] == b
                                                       for found, r in ((lows, low.home), (highs, high.home)) for at in found)

    def compared(self):
        """the high words, and the low ones in another block (EMIT_COMPARE, cgexpr.c:647)"""
        targets = [block[-1].operands[0] for block in self.blocks if block and block[-1].jump]
        for b, block in enumerate(self.blocks):
            if b in self.merged or len(block) < 2 or not block[-1].jump or block[-1].name == "jmp":
                continue
            middle = self.blocks[b + 1] if b + 1 < self.last else []
            three = len(middle) == 1 and middle[0].jump and middle[0].name != "jmp"
            c = b + 1 + three
            lower = self.blocks[c] if c < self.last else []
            # if (l != m) {}: with -O its jump to the next block is gone
            alone = len(lower) in (1, 2) and lower[0].name in ("cmp", "or") and (len(lower) == 1 or lower[1].name == "jmp")
            if not alone and (len(lower) != 2 or not lower[1].jump or lower[1].name == "jmp") or any(n in targets for n in range(b + 1, c + 1)):
                continue
            e = len(block) - 2                  # the comparison; the low word may have waited on the stack until after it (SPILL_REGISTER, regalloc.c:706)
            if block[e].name == "pop" and e and (b, e) in self.pushed and is_reg(block[e].operands[0], *(one.number for one in lower[0].operands if is_reg(one))):
                e -= 1
            high, low = self.zero(block[e]), self.zero(lower[0])
            if not high or not low:
                continue
            # with -O the jumps were led past a block with only a jump (jumpopt.c:148)
            to, after, first = alone or self.led(lower[1].operands[0]), self.led(lower[1].operands[0] if alone and len(lower) > 1 else c + 1), block[-1]
            went = self.led(first.operands[0])
            if alone and three:
                if len(lower) > 1 or went != after or self.led(middle[0].operands[0]) != after:
                    continue
                name = next((name for names, name in THREE.items() if names[:2] == (first.name, middle[0].name)), None)
            elif alone:
                name = first.name in ("je", "jne") and went == after
            elif three:
                name = THREE.get((first.name, middle[0].name, lower[1].name))
                if went != to or self.led(middle[0].operands[0]) != after:
                    continue
            else:
                name = lower[1].name if first.name == "jne" and (lower[1].name, went) in (("je", after), ("jne", to)) else None
            if not name:
                continue
            new = self.make("cmp", list(low))
            new.size = "l"
            ends = (e, 0)          # where each word is read
            words = [(k, low[k], high[k]) for k in (0, 1)]
            made = is_mem(high[1]) and above(high[1], low[1]) and is_reg(high[0]) and self.use.get((b, e, high[0].home))
            widened = made and len(made) == 1 and max(made)[0] == b and block[max(made)[1]].name == "xor" and all(
                line.name in ("mov", "les") and is_reg(line.operands[0], 4, 8, 9, 12) for line in block[max(made)[1] + 1:e])     # the address of the other one
            if widened:
                self.know(low[1])               # a word with no sign and its 0, made for this
            if not three and not widened and not any(self.halves(b, new, k, one, c, two, ends, False, True) for k, one, two in words) \
                    and not (is_mem(high[0]) and above(high[0], low[0])    # an int's test makes its own BX
                             and ({"bx", "si", "di"} & set(low[0].registers) or self.always(low[0]))):
                continue
            if all(self.halves(b, new, k, one, c, two, ends, False) for k, one, two in words):
                for k, one, two in words:
                    self.halves(b, new, k, one, c, two, ends)
                block[e].out = first.out = True
                self.dropped |= {(b, e)}
                if three:
                    middle[0].out = True
                lower[0] = new
                if alone and three:
                    lower.append(self.make(name, [c + 1]))
                elif not alone:
                    lower[1].name = name
                self.merged |= {b, b + 1} if three else {b}

    def led(self, b):
        """where a jump to this block comes out"""
        seen = set()
        while b < self.last and len(self.blocks[b]) == 1 and self.blocks[b][0].name == "jmp" and b not in seen:
            seen.add(b)
            b = self.blocks[b][0].operands[0]
        return b

    def halves(self, b, new, k, low, c, high, ends, do=True, sure=False):
        if is_reg(low):                         # it is read in the other block, and what gave it is before this one's end
            self.use.setdefault((b, ends[0], low.home), self.use.get((c, 0, low.home), set()))
        return self.joined(b, new, k, low, ends[0], high, ends[0], do, sure)

    @staticmethod
    def zero(line):
        """the operands of a comparison; OR of a register with itself is one with 0"""
        if line.name == "or" and is_reg(line.operands[0]) and is_reg(line.operands[1], line.operands[0].number):
            return [line.operands[0], 0]
        return line.operands if line.name == "cmp" and line.size == "w" else None

    def always(self, mem):
        """nobody reads or writes one of the two words alone"""
        if mem.key() in self.known:
            return True
        near = {-1: 0, 0: 0, 2: 0}
        for block in self.blocks:
            for line in block:
                for operand in line.operands:
                    if is_mem(operand) and (operand.registers, operand.symbol) == (mem.registers, mem.symbol) \
                            and operand.place - mem.place in (0, 2):
                        near[operand.place - mem.place if line.size == "w" else -1] += 1
        return near[0] == near[2] and not near[-1]

    def tested(self):
        """if (x): the two words with OR (cgexpr.c:585)"""
        for b, block in enumerate(self.blocks):
            if len(block) < 2 or block[-1].name not in ("je", "jne") or block[-2].name != "or" or block[-2].size != "w":
                continue
            low, high = block[-2].operands
            i = len(block) - 2
            if is_reg(low) and is_mem(high):
                at = self.use.get((b, i, low.home), ())
                for lb, li in at:
                    line = self.blocks[lb][li]
                    if len(at) == 1 and line.name == "mov" and is_mem(line.operands[1]) and above(high, line.operands[1]):
                        line.size = "d"
                        self.know(line.operands[1])
                        block[-2].name, block[-2].size, block[-2].operands = "null", "d", [low]
            elif is_reg(low) and is_reg(high) and low.home != high.home and self.joined(
                    b, block[-2], 0, low, i, high, i, False, not self.of_zero(b, i, high.home)):
                self.joined(b, block[-2], 0, low, i, high, i)
                block[-2].name, block[-2].size, block[-2].operands = "null", "d", [low]

    def of_zero(self, b, i, r):
        """the register read there has the 0 above a word with no sign, which went to memory as a long (stored)"""
        made = self.use.get((b, i, r), ())
        return bool(made) and set(made) <= self.noughts

    def returned(self):
        """DX:AX at the end: DX was given something that nobody reads"""
        ends, sure = [], self.gives
        for b, block in enumerate(self.blocks):
            if not block or block[-1].name != "jmp" or block[-1].operands[0] != self.last:
                continue
            i = len(block) - 1
            low, high = self.end[b].get(AX), self.end[b].get(DX)
            if not low or not high:
                continue
            self.use[b, i, AX], self.use[b, i, DX] = low, high
            reg = self.register
            new = self.make("long", [reg(AX, "w"), reg(AX, "w")])
            new.size = "l"
            ends.append((b, new, i, reg(DX, "w")))
            read = {self.blocks[n][m].name for at in low for n, m in self.used.get((*at, AX), ())}
            if read & {"add", "adc", "sub", "sbb", "and", "or", "xor", "cmp"}:
                ends.pop()                      # a statement took it, and this is no return
                continue
            if not any(self.used.get((*at, DX)) for at in high) and any(line.name == "mov" and is_mem(line.operands[0]) for line in (
                    self.blocks[n][m] for at in low for n, m in self.used.get((*at, AX), ()))):
                ends.pop()                      # g = (int)l, or g = p - q, whose high word nobody asks for (cgoper.c:310)
                continue
            own = [self.blocks[at[0]][at[1]] for at in high]
            if len(high) == 1 and own[0].name in ("adc", "sbb") and high <= self.dropped and not any(self.used.get((*at, DX)) for at in high):
                n, m = max(high)
                if low != {(n, next((k for k in range(m - 1, -1, -1) if self.blocks[n][k].size == "l"), None))}:
                    ends.pop()                  # a = (int)(p - q) + a; and AX got another value since then
                    continue
            if len(high) == 1 and own[0].name == "cwd" and (self.used.get((*max(high), AX), set()) - {(b, i)} if low == high else low != self.use.get((*max(high), AX))):
                ends.pop()                      # (int)(z >> 16), and then AX got what is returned
                continue
            free = not any(self.used.get((*at, DX)) for at in high)
            if [line.kind for line in own] in (["LMUL"], ["LSHL"]) and high == low:
                if not free:
                    ends.pop()                      # z *= e; is a statement, and says nothing of a return
                    continue
                sure = True                     # an int's would be done with ints
            elif (free or set(high) <= self.noughts and all(self.blocks[n][m].name == "mov" for at in high for n, m in self.used[(*at, DX)])
                  ) and self.joined(b, new, 1, new.operands[1], i, ends[-1][3], i, False):
                claimed = self.claims(b, i, DX, False)
                sure = sure or set(high) <= self.noughts
                if any(line.name in ("call", "callf", "idiv", "div", "imul", "helper") for line in own) or any(at[0] != b for at in high):
                    sure = sure or claimed == "pair" and any(line.name in ("mov", "xor") for line in own)    # the arms of a ?:
                    continue
                sure = sure or claimed == "pair" or max(low)[0] == b and all(
                    line.name in ("mov", "xor", "pop") for line in self.blocks[b][min(min(high)[1], min(low)[1]) + 1:i])
        if not sure:                            # return l / 10; or return (int)(l / 10);
            self.maybe = any(line.kind in ("LDIV", "LUDIV", "LMOD", "LUMOD") for b, _, i, _ in ends
                             for line in (self.blocks[n][m] for n, m in self.use[b, i, DX]) if self.use[b, i, AX] == self.use[b, i, DX])
            return
        for b, new, i, high in ends:
            if self.joined(b, new, 1, new.operands[1], i, high, i, False):
                self.joined(b, new, 1, new.operands[1], i, high, i)
                self.blocks[b][i].before = [new]

    def constants(self):
        """a local that only gets numbers: its two words are always written together"""
        for block in self.blocks:
            for line, other in zip(block, block[1:]):
                if line.name == other.name == "mov" and line.size == other.size == "w" and not line.out and not other.out \
                        and is_mem(line.operands[0]) and line.operands[0].registers == ("bp",) and above(other.operands[0], line.operands[0]) \
                        and isinstance(line.operands[1], int) and isinstance(other.operands[1], int) and self.always(line.operands[0]):
                    self.know(line.operands[0])

    def uppers(self):
        """a high word that is read as an int: a long >> 16; and a CWD that no division reads"""
        for b, block in enumerate(self.blocks):
            for i, line in enumerate(block):
                if line.name == "cwd" and not any(self.blocks[n][m].name in ("idiv", "div") for n, m in self.used.get((b, i, DX), ())):
                    line.size = "l"
        for (b, i, r), found in list(self.use.items()):
            if (b, i) in self.dropped or len(found) != 1:
                continue
            (at, ), line = found, self.blocks[b][i]
            made = self.blocks[at[0]][at[1]]
            if line.jump and at[0] == b and any(other.name in ("mov", "add", "sub", "and", "or", "xor") and is_mem(other.operands[0]) for other in self.blocks[b][at[1] + 1:i]):
                continue                        # what a statement left there, and no value of a return
            if at in self.dropped and (at, r) not in self.asked and not made.before:
                reg = next(o for o in made.operands if is_reg(o))
                j = next((j for j in range(at[1] - 1, -1, -1) if self.blocks[at[0]][j].size == "l"), None)
                if line.jump and j is not None and any(self.used.get((at[0], j, low)) for low in (AX, DX, BX, CX) if low != r) and (b, i) not in self.used.get((at[0], j, AX), ()):
                    continue                    # cp - p->q > 5: the low word was used there, and this is no return of both
                if j is not None and self.blocks[at[0]][j].operands and is_reg(self.blocks[at[0]][j].operands[0]):
                    new = self.make("upper", [reg, self.blocks[at[0]][j].operands[0]])
                    new.size = "l"
                    made.before = [new]
            elif r == DX and (at, r) not in self.asked and not made.before and made.name in ("call", "callf", "cwd", "helper") \
                    and not line.jump and line.name not in ("idiv", "div") and not getattr(line, "kind", None):
                reg = self.register
                new = self.make("upper", [reg(DX, "w"), reg(AX, "w")])
                new.size, last = "l", made
                if made.name in ("call", "callf"):      # after what cleans the stack
                    for other in self.blocks[at[0]][at[1] + 1:]:
                        if other.name != "pop" or not is_reg(other.operands[0], CX):
                            break
                        last = other
                last.then = [new]
                if made.name != "helper":
                    made.size = "l" if made.name == "cwd" else "d"

    # ---- all of it
    def run(self):
        self.noughts = set()
        self.arms, self.merged, self.asked = [], set(), set()      # asked: the high words that somebody takes as one
        self.flow()
        self.carried()
        self.helped()
        self.twice()
        count = -1
        while count != len(self.known) + len(self.dropped):     # a place that is a pair here makes others pairs there
            count = len(self.known) + len(self.dropped)
            self.compared()
            self.stored()
            self.tested()
        self.constants()
        self.stored()
        self.compared()
        self.returned()
        self.stored()
        self.uppers()
        for (b, i), value in self.arms:         # each arm of a ?: makes a long of its own
            low = next((j for j in range(len(self.blocks[b]) - 1, -1, -1) if not self.blocks[b][j].out and not self.blocks[b][j].jump), None)
            if low is not None and is_reg(self.blocks[b][low].operands[0]):
                new = self.make("long", [self.blocks[b][low].operands[0]] * 2)
                new.size, new.how = "l", {0: value}
                self.blocks[b][low].then = [new]
        return self.finish()

    def finish(self):
        out, moved, joined = [], {}, False
        for b, block in enumerate(self.blocks):
            moved[b] = len(out) - joined
            if not joined:
                out.append([])
            lost = set()
            for i, line in enumerate(block):
                if (b, i) in self.dropped or line.out:
                    if not line.jump and i < len(block):
                        lost |= self.effects(b, i)[1] if line.name != "helper" else set()
                    out[-1] += line.before
                    continue
                for new in (*line.before, line, *line.then):
                    new.extra = new.extra | lost
                    lost = set()
                    out[-1].append(new)
            joined = b in self.merged
        for block in out:
            if block and block[-1].jump:
                block[-1].operands = [moved[block[-1].operands[0]]]
        return out
