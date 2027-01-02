"""Undoes CROSS_JUMP_PASS (crossjmp.c:208): from the listing of the code (fromcode.py) to listings as they were before
equal ends of blocks were joined, the likeliest first.  after.md says why in this order.

    python3 tails.py < listing.txt            the first of them

    for text in split(listing): ...

The pass keeps one of several equal tails and makes the other blocks jump to it.  So the tail is copied into the blocks
that jump to it, and TCC joins the copies again.  It is not copied whole: only as far as the first place where nothing is
half done (no value waits in a register, no argument in the stack), and from there everybody goes on together, as after an
if with its else.  A line `; tail` stays where a copy starts: loads.py, which goes after this, has to know that what the
registers held was forgotten there (crossjmp.c:174)."""
import itertools
import sys

import crossing
from crossing import INVERSE, left_over
from loads import LED, VARIABLES, WORDS, Line, Webs, home, inside, is_number, jumped, parse, reads, saved, writes, written
from longs import THREE

TAIL = "  ; tail"
AFTER = ("fwait", "fstsw", "sahf")                  # of the 8087: these end what the one before them started
POPPING = ("faddp", "fsubp", "fsubrp", "fmulp", "fdivp", "fdivrp", "fcompp")
TAKING = ("fst", "fstp", "fistp", "fcomp", "fchs", "fadd", "fsub", "fsubr", "fmul", "fdiv", "fdivr")
JOINED = "  ; joined"                               # here the arms of a ?: came together
COPIES = 200
# the answers of Tail.chosen that are taken for two statements: all that may be, fewer, only the sure ones
STATEMENTS = (False, None, 0), (False, 0), (False,)
ALL, BACK = 2, 3                                    # see emptied
# with (char) before it these are done in a byte (RETYPE_EXPR_TREE, exprmake.c:268)
NARROWED = ("mov", "add", "sub", "and", "or", "xor", "neg", "not", "inc", "dec", "shl")


def conditional(block):
    return bool(block) and block[-1].jump and block[-1].name != "jmp"


def loops_to(blocks, t):
    """the places over block t where the test that starts with it goes back to: the start of the body of its loop.  The test may be several, x && y"""
    out = set()
    for b in range(t, len(blocks)):
        if not conditional(blocks[b]):
            break
        goes = int(blocks[b][-1].operands[0]) - 1
        if goes < t:
            out.add(goes)
    return out


def leaves(block):
    """the block it jumps to always, or None"""
    return int(block[-1].operands[0]) - 1 if block and block[-1].name == "jmp" else None


TAKES = ("LDIV", "LUDIV", "LMOD", "LUMOD", "SCOPY")      # helpers that take their 8 bytes away (cgexpr.c:876, and those of the library)


def moved(line):
    """how many words more there are in the stack after the instruction"""
    if line.kind == "add" and line.operands[0] == "sp":
        return -(int(line.operands[1]) // 2)
    if line.kind == "call" and line.operands and line.operands[0].rpartition("_")[2].rstrip("@") in TAKES:
        return -4
    return (line.kind == "push") - (line.kind == "pop")


def stacks(blocks):
    """for each block, the stacks it may start with and those it may end with: the places of the pushes that nobody has
    taken back"""
    into, out = [set() for _ in blocks], [set() for _ in blocks]
    for first in range(len(blocks)):
        if into[first]:
            continue
        into[first].add(())                     # where the function starts, or code that nobody comes to
        work = [first]
        while work:
            b = work.pop()
            for stack in list(into[b]):
                for i, line in enumerate(blocks[b]):
                    more = moved(line)
                    stack = (*stack, *[(b, i)] * more) if more > 0 else stack[:max(0, len(stack) + more)]
                out[b].add(stack)
                after = [int(blocks[b][-1].operands[0]) - 1] if blocks[b] and blocks[b][-1].jump else []
                if b + 1 < len(blocks) and leaves(blocks[b]) is None:
                    after.append(b + 1)
                for c in after:
                    if stack not in into[c] and len(into[c]) < 8:
                        into[c].add(stack)
                        work.append(c)
    return into, out


def needs(load, line, rest):
    """does the line that uses AX need the load, or would TCC have used the variable or the number itself?"""
    source = "0" if load.kind == "xor" and load.operands[0] == load.operands[1] else load.operands[1]
    if is_number(source) and (line.kind == "imul" or line.kind == "add" and line.operands[0] == "ax"):
        return False                                # the number goes on the right (simplify.c:431)
    if load.size == "b" and is_number(source) and line.name == "mov_b" and line.operands[0][0] == "[":
        return False                                # *p = 3 has the number in the instruction
    if load.size == "b" or load.kind == "xor" and source != "0" or load.operands[0][1] == "h":
        return True
    if line.kind == "push":                         # there is no push of a number; but nor has one to be kept apart
        return is_number(source) and not saved(rest)
    if len(line.operands) < 2 or line.size == "b" or home(line.operands[1]) != "ax":
        return True
    return source[0] == "[" and home(line.operands[0]) is None  # add y, x: only if both are in memory


def as_variables(blocks, webs):
    """the variables that AX is copied to in CX.  Another value goes there to shift by it, or when DX is taken, as in a division: the lowest
    register that is free is the one (regalloc.c:664).  And those in CX or DX that are read before AX was wanted for something else: a value
    that is no variable's is only moved to make room in AX (ACQUIRE_VALUE_REGISTER, regalloc.c:121)"""
    def stays(lines, r):
        """is r read while AX is as it was?"""
        for line in lines:
            if "ax" in reads(line):
                return False
            if r in reads(line):
                return line.kind not in ("shl", "shr", "sar", "rcl", "rcr", "push")
            if "ax" in writes(line):
                return False
        return False

    if not hasattr(webs, "as_variables"):
        lines = [(b, i, line) for b, block in enumerate(blocks) for i, line in enumerate(block)]
        others = {webs.find((b, i, "cx")) for b, i, line in lines if line.kind in ("shl", "shr", "sar", "rcl", "rcr", "idiv", "div", "imul", "push", "xchg")
                  and "cx" in reads(line)}
        webs.as_variables = {webs.find((b, i, "cx", "new")) for b, i, line in lines if line.kind == "mov" and line.operands in (["cl", "al"], ["cx", "ax"])
                      and not any("dx" in reads(one) for one in blocks[b][i + 1:])} - others
        webs.as_variables |= {webs.find((b, i, r, "new")) for b, i, line in lines for r in ("cx", "dx") if line.kind == "mov" and home(line.operands[0]) == r
                       and line.operands[1] in ("ax", "al") and line.operands[0][1] != "h" and stays(blocks[b][i + 1:], r)}
    return webs.as_variables


def for_fild(line, after):
    """a word goes to the temporary for FILD, which comes next (cgoper.c:391)"""
    return after.kind == "fild" and line.kind == "mov" and line.operands[0].split("-")[0] == after.operands[0].split("-")[0] == "[bp"


def floating(lines):
    """Of these lines, how many values they want that were on the stack of the 8087 before them, and for each line how many are there then.
    What a call gives there is its own"""
    wanted, now, out = 0, 0, []
    for line in lines:
        kind = line.kind
        takes = 2 if kind in POPPING else 1 if kind in TAKING else 0
        if kind == "call" and not now and not wanted:
            now = None
        if now is None and takes:
            now = takes
        if takes:
            wanted, now = wanted + max(0, takes - now), max(0, now - takes)
        if takes and kind not in ("fstp", "fistp", "fcomp", "fcompp") or kind in ("fld", "fild", "fldz", "fld1"):
            now = (now or 0) + 1
        out.append(now or 0)
    return wanted, out


class Tail:
    """a block that others jump to, and what comes to it half done"""
    def __init__(self, blocks, webs, into, lasting, t, users):
        self.blocks, self.webs, self.t, self.users = blocks, webs, t, users
        self.stacks, self.ends, self.stepped = into[t], False, False
        self.falls = t > 0 and leaves(blocks[t - 1]) is None
        self.real = floating(blocks[t])[0]          # the values that wait for it in the 8087
        self.asked = any(conditional(block) and int(block[-1].operands[0]) - 1 == t for block in blocks)
        # the registers with a value from several places; the variables are no matter of this pass.  What is half done was
        # made at the end of the blocks that come here; if it is older it is a variable
        near = {*users, t - 1}
        old = {webs.find((t, r)) for r in webs.awaited(t)
               if r != "ax" and any(d[0] not in near for d in webs.into[t].get(r, ()))}
        self.lasting = lasting | old | as_variables(blocks, webs)
        self.values = [r for r in webs.awaited(t) if len(webs.into[t].get(r, ())) > 1
                       and webs.find((t, r)) not in self.lasting]

    def end(self):
        """how far the tail has to be copied: to the first place where nothing is half done; or None if there is none and
        it cannot be copied whole (crossjmp.c:229)"""
        block = self.blocks[self.t]
        least = next((n + 1 for n, line in enumerate(block) if line.kind != ";" and not line.jump), len(block) + 1)
        depth = max(map(len, self.stacks), default=0)
        reals = [self.real, *floating(block)[1]]
        whole = len(block) - bool(block and block[-1].jump)
        for k in range(whole + 1):
            if k:
                depth = max(0, depth + moved(block[k - 1]))
            if k < least or depth or reals[k] or k < len(block) and (block[k].name in AFTER or k and for_fild(block[k - 1], block[k])) or k > 1 and block[k - 2].name == "fstsw" or k == whole and conditional(block):
                continue
            if not any(self.waits(r, n) for r, n in self.later(k)):
                self.ends = True                    # a statement does
                return k
        return None if conditional(block) or whole < least else whole

    def later(self, k):
        """(register, line) for each value that is read after the first k lines and was there before; line None: by others"""
        block, gone = self.blocks[self.t], set(VARIABLES)
        for n in range(k, len(block)):
            for r in reads(block[n]):
                if r not in gone:
                    yield r, n
            gone |= set(WORDS) if block[n].kind == "call" else set(writes(block[n]))
        goes = leaves(block)
        for c in [goes] if goes is not None else [self.t + 1]:
            for r in self.webs.awaited(c) if c < len(self.blocks) else ():
                if r not in gone:
                    yield r, None

    def waits(self, r, n):
        if n is None:
            goes = leaves(self.blocks[self.t])
            return self.webs.find((goes if goes is not None else self.t + 1, r)) not in self.lasting
        return self.webs.find((self.t, n, r)) not in self.lasting

    def is_arm(self):
        """it makes the value of an arm of ?:, and nobody jumps into the middle of an expression"""
        goes = leaves(self.blocks[self.t])
        goes = goes if goes is not None else self.t + 1
        lines = [line for line in self.blocks[self.t] if not line.jump and line.kind != ";"]
        if not lines or "ax" not in writes(lines[-1]) or conditional(self.blocks[self.t]):
            return False
        if self.end() != len(self.blocks[self.t]) - (leaves(self.blocks[self.t]) is not None):
            return False                            # it has more than one statement
        return len(self.webs.into[goes].get("ax", ())) > 1 and "ax" in self.webs.awaited(goes)

    def of_return(self):
        """it ends with the value of a return"""
        block, last = self.blocks[self.t], len(self.blocks) - 1
        lines = [line for line in block if not line.jump and line.kind != ";"]
        return (leaves(block) == last or self.t + 1 == last and not conditional(block)) and bool(lines) and "ax" in writes(lines[-1])

    def had_it(self, user):
        """the block that jumps here had all of this at its own end, for sure: it jumps to the next one, and OPTIMIZE_JUMPS
        leaves no such jump; or it jumps back to a return; or into another case of its switch, where no break goes"""
        if user == self.t - 1:
            return True
        if len(self.blocks[user]) == 1 and not emptied(self.blocks, user, True):
            return False
        t, low, high = self.t, min(user, self.t), max(user, self.t)
        if self.of_return() and any(min(labels) <= user < labels[0] != t and labels[0] == max(labels)
                                    for labels in defaults(self.blocks)):
            return True                             # out of a switch, and not where it ends
        return user > t and self.of_return() or any(
            (user > t or max(labels) > t) and any(low < label <= high for label in labels) and not (user > t and self.goes_to(labels))
            for labels in switched(self.blocks))

    def only_loads(self, b):
        """is the value that block b leaves in AX a place in memory, or a number?"""
        lines = [line for line in self.blocks[b] if not line.jump and line.kind != ";"]
        while lines and (lines[-1].name == "cbw" or lines[-1].text == "  mov_b ah, 0"):
            lines.pop()
        return bool(lines) and lines[-1].kind == "mov" and lines[-1].operands[0] in ("ax", "al") and home(lines[-1].operands[1]) is None

    def before_loop(self, user):
        """the start of a loop, from where the tail is its test, and the test has a statement before it: one that was at the end of the body and before
        the loop too is likelier than `while (x = y, x > 0)`.  ++x is no statement there"""
        block, n = self.blocks[self.t], self.end()
        if user > self.t or user + 1 not in loops_to(self.blocks, self.t) or n is None:
            return False
        lines = [line for line in block[:n] if line.kind != ";"]
        return bool(lines) and n < len(block) - 1 and not crossing.changed(lines, len(lines) - 1)

    def goes_to(self, labels):
        """the code goes on from the tail to the compares of this switch: it may be the head of a loop with the switch in it, and a break, whose
        jump goes to the one at the end of the loop, is led on to here (jumpopt.c:148)"""
        for block in self.blocks[self.t:max(self.t, min(labels))]:
            if leaves(block) is not None:
                return False
            if conditional(block) and int(block[-1].operands[0]) - 1 in labels:
                return True
        return False

    def expression(self, user):
        """from the arm that jumps to the tail, is all there is until the tail the other arm of a ?:, and no statements?
        None: something is stored there, but as x++ or x += e as a value would do it"""
        blocks, t, sure = self.blocks, self.t, True
        if user > t or not any(conditional(block) and int(block[-1].operands[0]) - 1 == user + 1
                               for block in blocks[:user + 1]):
            return False                            # nobody chooses between this and what follows
        if user and blocks[user - 1] and leaves(blocks[user - 1]) is None and not conditional(blocks[user - 1]) and "ax" not in self.webs.awaited(user):
            return False                            # a statement goes on into it: that is no arm
        for b in range(user, t):
            for line in blocks[b]:
                if line.jump and b > user and not user < int(line.operands[0]) - 1 <= t:
                    return False
                if line.operands and not line.jump and line.kind not in (
                        "push", "cmp", "test", "pop", "imul", "idiv", "div") and not (
                        line.kind == "or" and line.operands[0] == line.operands[1]):    # that is a compare with 0
                    at = blocks[b].index(line)
                    if line.kind in ("inc", "dec", "add", "sub") and at and blocks[b][at - 1].name == "mov_w" and blocks[b][at - 1].operands[1] == line.operands[0] \
                            and any(blocks[b][at - 1].operands[0] in inside(operand) for other in blocks[b][at + 1:] for operand in other.operands):
                        self.stepped = True         # what p->next++ was is used: it is no statement, but mostly a getc
                        continue
                    saved = [other.kind for other in blocks[b][max(0, at - 4):at]] == ["push", "mov", "mov", "pop"] and blocks[b][at - 3].operands[1] == line.operands[0]
                    if line.kind in ("inc", "dec", "add", "sub") and saved:     # BX had to be free for it (regalloc.c:140)
                        self.stepped = True
                        continue
                    if line.operands[0][0] == "[" or line.operands[0] in VARIABLES:
                        left = [other for other in blocks[b][blocks[b].index(line) + 1:] if not other.jump]
                        after = left[0] if left else None       # p->next++ as an address: SI has what it was
                        steps = line.operands[0] in VARIABLES and after is not None and after.operands[:1] == line.operands[1:]
                        steps = steps and after.kind in ("inc", "dec", "add", "sub")
                        if steps:
                            continue
                        if line.kind in ("mov", "xor") and (
                                home(line.operands[1]) not in (reads(left[0]) if left else ("ax",))):
                            return False            # it stores, and goes on with something else
                        sure = None
        return sure

    def chosen(self):
        """does the value that comes in AX come from the arms of a ?:?  True, for no two statements would have this code;
        False, for there are statements in the arms; None, it could be both; 0, it could, but the arms store something"""
        pair = sorted(self.values) == ["ax", "dx"]  # a long
        if self.values != ["ax"] and not pair:      # ready in DX, as a remainder is, and moved there in the other arm
            return self.values == ["dx"] and any(
                [line.text for line in block if not line.jump][-1:] == ["  mov_w dx, ax"]
                for block in [self.blocks[b] for b in self.users + [self.t - 1] * self.falls])
        if any(self.stacks) or self.asked:
            return True                             # something from before the arms waits as well
        block = self.blocks[self.t]
        if block and (block[0].kind == "unused" or block[0].text == JOINED):
            return True
        at = next((n for n, line in enumerate(block) if "ax" in reads(line)), len(block))
        first, rest = (block[at], block[at + 1:]) if at < len(block) else (None, [])
        ways = [self.t - 1] * self.falls + self.users
        ends = [crossing.last_op(self.blocks[b]) for b in ways]
        if ends[0] and ends[0] == ends[1 if self.falls else -1]:    # (these two were compared first, crossjmp.c:245)
            return True                             # equal ends of two statements would be in the tail
        if any(line.text == JOINED for b in ways for line in self.blocks[b]):
            return False                            # it is of another statement than what comes with the others
        stores = [self.expression(user) for user in self.users]
        if False in stores:
            return False
        for b in ways:
            if len(self.webs.into[b].get("ax", ())) < 2 and not any("ax" in writes(line) for line in self.blocks[b]):
                return True                         # it had a load that was dropped
        for b in ways:                              # a + b as a statement is made where the a comes back to, and only an arm wants it in AX (cgexpr.c:324)
            lines = [line.text for line in self.blocks[b] if not line.jump][-3:]
            if lines[:2] == ["  mov_w dx, ax", "  pop ax"] and lines[2:] in (["  add_w ax, dx"], ["  and_w ax, dx"], ["  or_w ax, dx"], ["  xor_w ax, dx"]):
                return True
        start = [line for line in block if line.kind != ";"]
        if start and start[0].text == "  push ax" and saved(start[1:]) and any(map(self.only_loads, ways)):
            return True                             # of a statement the address that needs more registers would be made first (flowblk.c:537)
        made = []                                   # (the instruction that makes the value, is it the last of the arm)
        for place in self.webs.into[self.t]["ax"]:
            lines = [line for line in self.blocks[place[0]][place[1]:] if not line.jump and line.kind != ";"]
            made.append((lines[0], len(lines) == 1))
        if sorted(line.text for line, _ in made) == ["  mov_w ax, 1", "  xor_w ax, ax"]:
            return True                             # x < y as a value
        self.end()
        if not self.ends:
            return True                             # two statements would not go on with one value
        for line, last in made:
            if first and first.size == "b" and (
                    line.size == "w" and line.kind in NARROWED or line.kind == "cbw" or line.operands[:1] == ["ah"]):
                return True                         # made in a word, and stored in a byte
            if first and last and line.kind in ("mov", "xor") and (not needs(line, first, rest) or line.kind == "mov" and not inside(line.operands[1])
                                                                   and first.kind == "mov" and "bx" in inside(first.operands[0])
                                                                   and any("bx" in writes(one) for one in block[:at])):
                return True                         # (*p = x has the address made before x is in a register)
        return 0 if None in stores else 1 if self.stepped else None


def apart(blocks, t, users, falls, nested):
    """The ways to a place where a value in AX is wanted, by the ?: they belong to: the arms of one are beside each other, with the test
    before them that goes to the second one.  nested: an arm can be a ?: again; otherwise it is the else of an if.  Less than two lists
    if they are all of one or it is not seen"""
    ways = sorted(b for b in {*users, *([t - 1] if falls else [])} if len(blocks[b]) > 1 or leaves(blocks[b]) is None or conditional(blocks[b - 1]))
    tests = {}
    for b, block in enumerate(blocks):
        if conditional(block):
            tests.setdefault(int(block[-1].operands[0]) - 1, []).append(b)
    groups = []                                     # from the last one back: a way goes with the group after it if a test after the way before comes to that
    for n in range(len(ways) - 1, -1, -1):
        before = ways[n - 1] if n else -1
        if groups and (nested or len(groups[0]) < 2) and ways[n] + 1 < t and any(before < b <= ways[n] for b in tests.get(ways[n] + 1, ())):
            groups[0].insert(0, ways[n])
        else:
            groups.insert(0, [ways[n]])
    return groups if len(groups) > 1 and any(len(group) > 1 for group in groups) else []


def facts(blocks, t, webs):
    return webs, stacks(blocks)[0], set(webs.lasting(jumped(blocks) - {t + 1}))


def switched(blocks):
    """for each switch, the blocks its cases go to, and where it goes with none"""
    out, last = [], None
    for b, block in enumerate(blocks):
        name, now = block[-1].name if conditional(block) else "", None
        if "table:" in name:
            now = name.partition(":")[0]
        elif name == "je" and len(block) > 1 and block[-2].name[:3] == "cmp" and (last is None or len(block) == 2):
            now = block[-2].operands[0]
        if now:
            if now != last:
                out.append([int(blocks[b - 1][-1].operands[0]) - 1] if "table" in now and b and blocks[b - 1] and blocks[b - 1][-1].jump else [])
            out[-1].append(int(block[-1].operands[0]) - 1)
        elif last and "table" not in last and len(block) == 1 and leaves(block) is not None:
            out[-1].append(leaves(block))
        last = now
    return [labels for labels in out if len(set(labels)) > 1]


def defaults(blocks):
    """as switched, and only those that say where it goes with none, which is the first"""
    out = []
    for b, block in enumerate(blocks):
        if conditional(block) and "table:" in block[-1].name:
            if not out or out[-1][0] != b - 1:
                out.append([b, [int(blocks[b - 1][-1].operands[0]) - 1]] if b and blocks[b - 1] and blocks[b - 1][-1].jump else [b, []])
            out[-1][0] = b
            out[-1][1].append(int(block[-1].operands[0]) - 1)
        elif no_case(blocks, b) and leaves(block) is not None:
            labels, n = [leaves(block)], b - 1
            while n >= 0 and conditional(blocks[n]) and blocks[n][-1].name == "je":
                labels.append(int(blocks[n][-1].operands[0]) - 1)
                n -= 1
            out.append([b, labels])
    return [labels for _, labels in out if len(labels) > 1]


def led(blocks, b):
    """a jump that was one with the comparison before it, see after_longs"""
    return b > 0 and len(blocks[b]) == 1 and any(line.text == LED for line in blocks[b - 1])


def emptied(blocks, b, empty):
    """a block that only jumps had something in it.  But the compares of a switch end so, in the jump to the default: there
    the test before goes somewhere else than over it, or it is one of several.  Then either can be (empty == ALL: it had),
    for a default of which all was joined leaves the same; empty == BACK: a test that goes back, to the head of a loop, is
    one over it as well, for a jump that goes to a jump is led on"""
    if len(blocks[b]) > 1:
        return False
    if empty == ALL or not b or not conditional(blocks[b - 1]):
        return True
    goes = int(blocks[b - 1][-1].operands[0]) - 1
    return (goes == b + 1 or goes < b and empty == BACK) and not no_case(blocks, b)


def to_default(blocks, b):
    """the jump between the loop that looks for the case in a table and the jump to it (switch.c:111): it is of the switch"""
    return len(blocks[b]) == 1 and b + 1 < len(blocks) and bool(blocks[b + 1]) and "scantable" in blocks[b + 1][0].name


def no_case(blocks, b):
    """the jump after the compares of a switch, to the default or over it: there is no statement there"""
    if len(blocks[b]) > 1 or b < 2:
        return False
    test, before = blocks[b - 1], blocks[b - 2]
    if test and test[-1].name == "loop":                # its table is looked through (switch.c:166)
        return True
    if len(before) == 1 and before[0].name in ("jg", "ja") and b > 2 and conditional(blocks[b - 3]):    # with -G (switch.c:248)
        before = blocks[b - 3]
    return ([line.name[:3] for line in test] == ["cmp", "je"] and len(before) > 1 and before[-1].name == "je"
            and before[-2].operands[0] == test[0].operands[0])


def paired(blocks, t, users, webs):
    """the groups of blocks that get one copy: each alone, but the two arms of a ?: whose value nobody uses go on together"""
    crossing.look(webs, blocks)
    for one in sorted(users, reverse=True):
        e = second_arm(blocks, one[0], t)
        other = next((group for group in users if e is not None and group[-1] == e), None)
        kinds = left_over(blocks[one[0]], webs, one[0]), e is not None and left_over(blocks[e], webs, e)
        if all(kinds) and 2 in kinds and any(conditional(blocks[b]) and int(blocks[b][-1].operands[0]) - 1 == one[0] + 1 for b in range(one[0] + 1)):
            if other:
                users = [group for group in users if group is not one and group is not other] + [sorted(one + other)]
            elif e == t - 1 and leaves(blocks[e]) is None:      # the second arm goes on to the tail, and so does the first
                users = [group for group in users if group is not one]
    return users


WHOLE = 3                                           # how sure it is that a block is the tail of somebody: this is asked last


class Turns:
    """What is decided of each place on its own.  other: the places where the answer is to be the other one; log: those that there were,
    with how sure the answer is"""
    def __init__(self, other=()):
        self.other, self.log = frozenset(other), {}

    def ask(self, place, answer, sure):
        self.log.setdefault(place, sure)
        return (not answer) if place in self.other else answer


def wanted(blocks, arms, empty, webs, turns, names):
    """(the block, how far it is copied, the groups of blocks that get one copy each, does it stay), or None if there is no
    tail left.  arms: when a value in AX is of two statements, see STATEMENTS; empty: a block that only jumps had
    something in it"""
    jumpers = {}
    for b, block in enumerate(blocks):
        if leaves(block) is not None and not to_default(blocks, b):
            jumpers.setdefault(leaves(block), []).append(b)
    into, out = stacks(blocks)
    for t in sorted(jumpers):
        if not blocks[t] or leaves(blocks[t]) is not None and len(blocks[t]) == 1:
            continue
        lasting = set(webs.lasting(jumped(blocks) - {t + 1}))
        tail = Tail(blocks, webs, into, lasting, t, jumpers[t])
        end, users = tail.end(), [[b] for b in tail.users]
        if len(into[t]) > 1:                        # one copy for each stack: in it there may be a ?:
            groups = {}
            for b in tail.users:
                groups.setdefault(frozenset(out[b]), []).append(b)
            here = frozenset(out[t - 1]) if tail.falls else frozenset(out[tail.users[0]])
            if len(groups) > (here in groups):
                groups.pop(here, None)
            stays = here in {frozenset(out[b]) for b in tail.users}
            users = list(groups.values())
        elif next((line.kind for line in blocks[t] if line.kind != ";"), None) in ("adc", "sbb", "rcl", "rcr"):
            users, stays = [[b] for b in tail.users], tail.falls    # the high word of a long: what its low word left waits in the carry
            users = users[not stays:]
        elif blocks[t][0].name in AFTER or any(for_fild(line, blocks[t][0]) for b in (*tail.users, t - 1) for line in
                                                [line for line in blocks[b] if not line.jump][-1:]):
            stays = True                            # it is of the statement before it, in each of those who come here
        elif tail.real and turns.ask(("value", names[t]), None in STATEMENTS[arms], 0):
            stays = not tail.falls                  # x = a; in one arm and x = b; in the other, or a ?:
            users = users[stays and not tail.asked:]
        elif tail.real:
            continue
        elif tail.values and len(of_each := apart(blocks, t, tail.users, tail.falls, arms == 1)) > 1 and turns.ask(("apart", names[t]), True, 1):
            here = of_each.pop() if tail.falls else []  # several ?: that meet: each of them has its own place, and those who come there
            users, stays = of_each, True
            if not here:
                users = users[:-1]
                end = end if users else None
        elif tail.values and (answer := tail.chosen(), turns.ask(("value", names[t]), any(answer is one for one in STATEMENTS[arms]),
                                                                 2 if answer is True or answer is False else 0))[1]:
            stays = not tail.falls
            users = users[stays and not tail.asked:]    # somebody has to come to it
            if empty != ALL and any(no_case(blocks, b) for b in tail.users):
                users, stays = [[b] for b in tail.users if not no_case(blocks, b)], True
        elif empty and not tail.values and not turns.ask(("tail", names[t]), True, WHOLE):
            continue                                # all who jump here did so before the pass, as to the start of a loop
        elif empty and not tail.values:
            users = [[b] for b in tail.users if turns.ask(
                ("end", names[t], names[b]), emptied(blocks, b, empty) and (tail.of_return() or not led(blocks, b)) or tail.had_it(b) or tail.is_arm() and not no_case(blocks, b)
                or tail.before_loop(b),
                1 if len(blocks[b]) == 1 else 2)]
            users = paired(blocks, t, users, webs)
            stays = True
            if any(tail.had_it(b) for b in tail.users) and not conditional(blocks[t]):
                end = len(blocks[t]) - (leaves(blocks[t]) is not None)
        else:
            continue
        if end is not None and any(line.text.startswith("  mov_w bx, offset self") for line in blocks[t][:end]):
            continue                                # a switch is not there twice: it starts to look through its table here
        if users and end is not None:
            return t, end, users, stays or tail.asked or conditional(blocks[t - 1])
    return None


def copied(blocks, arms, empty, whole, turns):
    """the blocks with the tails copied"""
    # each block has a name, so that the jumps stay right while blocks come and go
    names = list(range(len(blocks)))
    table = {n: list(block) for n, block in enumerate(blocks)}

    def new(lines):
        table[len(table)] = lines
        return len(table) - 1

    def jump(goes):
        line = Line("  jmp 0")
        line.to = goes
        return line

    given = set()
    if whole:
        everywhere(names, table, jump)
    for _ in range(COPIES):
        merged(names, table)
        place = {name: n for n, name in enumerate(names)}
        now = [[Line(f"  {line.name} {place[line.to] + 1}") if line.jump else line for line in table[name]]
               for name in names]
        webs = Webs(now)
        if empty and refilled(now, names, table, jump, webs):
            continue
        found = wanted(now, arms, empty, webs, turns, names)
        if not found:
            joined(names, table)
            merged(names, table)
            entries(names, table, given, turns)
            place = {name: n for n, name in enumerate(names)}
            return [[Line(f"  {line.name} {place[line.to] + 1}") if line.jump else line for line in table[name]]
                    for name in names]
        t, end, users, stays = found
        name = names[t]
        for d in [d - 1 for d in loops_to(now, t) if [d - 1] in users and len(now[d - 1]) == 1]:
            for b in range(d):                      # the start of a loop, and something was there before its test.  Nobody jumps into a loop: they came there
                if now[b] and now[b][-1].jump and int(now[b][-1].operands[0]) - 1 == t:
                    line = Line(now[b][-1].text)
                    line.to = names[d]
                    table[names[b]][-1:] = [line] if b != d - 1 or conditional(now[b]) else []
                    users = [group for group in users if group != [b]]
        body, rest = [line for line in table[name][:end] if line.kind != ";"], table[name][end:]
        users = [[names[b] for b in group] for group in users]
        if rest and rest[0].name == "jmp" and rest[0].to != name:
            goes = rest[0].to
        elif not rest:
            goes = names[t + 1]
        else:
            goes = new(rest)
            table[name] = table[name][:end]
            names.insert(t + 1, goes)
            users = [[goes if user == name else user for user in group] for group in users]
        given.update(user for group in users for user in group)
        for group in users:
            copy = [Line(TAIL), *body, jump(goes)]
            if len(group) == 1:
                table[group[0]][-1:] = copy
                continue
            one = new(copy)                         # after the last of them, that goes on into it
            last = max(group, key=names.index)
            for user in group:
                table[user][-1:] = [jump(one)] if user != last else []
            at = names.index(last) + 1
            names.insert(at, one)
            left = table[names[at + 1]] if at + 1 < len(names) else []
            if len(left) == 1 and left[0].name == "jmp" and left[0].to == name and not any(
                    line.jump and line.to == names[at + 1] for other in names for line in table[other]):
                del names[at + 1]               # what the pass left of it
        if stays or any(line.jump and line.to == name for other in names for line in table[other]):
            table[name] = [Line(TAIL), *(line for line in table[name] if line.kind != ";")]
        else:
            table[names[t - 1]] += [Line(TAIL), *table[name]]
            names.remove(name)
    return None


def entries(names, table, given, turns):
    """Several blocks jump to the test of a loop, the last of them from just before its body.  The pass leads who jumps to
    a jump on to the end (continuation, crossjmp.c:182), so they may have met before it.  They did if the tail stayed in
    the last one: that one fell, and of two that jump the first keeps it.  But if something else falls to the test, or jumps there first, it is
    before them all in the list of the pass, and then the last is the first after it (crossjmp.c:219-251).  given: the blocks that got a copy"""
    for n in range(len(names) - 2, 0, -1):
        block = table[names[n]]
        if TAIL not in (line.text for line in block) or names[n] in given or block[-1].name != "jmp":
            continue
        goes, test = block[-1].to, table[block[-1].to]
        if goes not in names[n + 2:]:
            continue
        first = next(name for name in names if len(table[name]) > 1 and table[name][-1].name == "jmp" and table[name][-1].to == goes)
        users = [name for name in names[:n + 1]
                 if table[name] and table[name][-1].name == "jmp" and table[name][-1].to == goes]
        if len(users) > 1 and conditional(test) and test[-1].to == names[n + 1] and turns.ask(
                ("entry", names[n]), first in given or first == names[n], 0):
            table[len(table)] = [block[-1]]
            names.insert(n + 1, len(table) - 1)
            for name in users[:-1]:
                line = Line("  jmp 0")
                line.to = len(table) - 1
                table[name] = [*table[name][:-1], line]
            block.pop()


def everywhere(names, table, jump):
    """every block that could be a tail is copied whole to all who jump to it"""
    blocks = [[Line(f"  {line.name} {names.index(line.to) + 1}") if line.jump else line for line in table[name]]
              for name in names]
    (into, _), bodies = stacks(blocks), {}
    for t, block in enumerate(blocks):
        if len(block) > (leaves(block) is not None) and not conditional(block) and leaves(block) != t and len(into[t]) == 1:
            goes = table[names[t]][-1].to if leaves(block) is not None else names[t + 1]
            bodies[names[t]] = [line for line in table[names[t]] if not line.jump], goes
    for name in names:
        if table[name] and table[name][-1].name == "jmp" and table[name][-1].to in bodies and not to_default(blocks, names.index(name)):
            body, goes = bodies[table[name][-1].to]
            table[name] = [*table[name][:-1], Line(TAIL), *body, jump(goes)]


def merged(names, table):
    """A block that nobody jumps to is no block of its own: it goes on from the one before.  It matters, for if the pass
    empties a block it starts again (crossjmp.c:175), and then it joins more"""
    targets = {line.to for name in names for line in table[name] if line.jump}
    for n in range(len(names) - 2, 0, -1):
        before = table[names[n - 1]]
        if names[n] not in targets and not (before and before[-1].jump):
            before += table[names[n]]
            del names[n]


def refilled(now, names, table, jump, webs):
    """A block that only jumps, and nobody comes to it: there several ways met, and the pass took all of it for an equal
    one.  The ways are the blocks before it that end up in the equal one: they meet in the copy again"""
    targets = jumped(now)

    def way(b, goal):
        """the instructions a block goes through after its own until the goal, or None"""
        lines, goes = [], leaves(now[b])
        while goes != goal:
            block = now[goes]
            if conditional(block) or len(lines) > 40 or goes == len(now) - 1:
                return None
            lines += [line for line in block if not line.jump and line.kind != ";"]
            goes = leaves(block) if leaves(block) is not None else goes + 1
        return lines

    dead = [d for d in range(1, len(now)) if len(now[d]) == 1 and leaves(now[d]) not in (None, d, d - 1)
            and d + 1 not in targets and leaves(now[d - 1]) is not None]
    found, split, back = [], {}, False
    for d in dead:
        t, ways = leaves(now[d]), {}
        for b in range(d - 1, -1, -1):
            if conditional(now[b]):
                continue
            lines = way(b, t) if leaves(now[b]) is not None and b not in dead and not no_case(now, b) else None
            if lines is None:
                break
            ways[b] = lines
        default = [b for b in range(d) if no_case(now, b) and leaves(now[b]) == t]
        if default and not ways:                    # the jump after the compares of a switch came here, to the default, and was led on
            table[names[default[-1]]][-1:], back = [jump(names[d])], True
        elif ways and t not in dead:
            end = Tail(now, *facts(now, t, webs), t, [b for b in range(len(now)) if leaves(now[b]) == t]).end()
            if end is not None:
                found.append((d, t, end, ways))
    read = {webs.find((b, i, "ax")) for b, block in enumerate(now) for i, line in enumerate(block) if "ax" in reads(line)}

    def lost(t, ways):
        """each way has a value in AX that nobody reads: the ways are the arms of a ?:, and it is its JOINED_VALUE that was
        taken for that of another"""
        unread = False
        for b, lines in ways.items():
            made = [line for line in [*now[b], *lines] if "ax" in writes(line)][-1:]
            own = {(b, i, "ax", "new") for i, line in enumerate(now[b]) if made and line is made[0]}
            before = own or set() if made else webs.into[b].get("ax", set())
            if not made and not before:
                return False
            if not own and made:
                after = [*now[b], *lines]
                after = after[max(i for i, line in enumerate(after) if line is made[0]) + 1:]
                unread |= made[0].kind != "call" and not any("ax" in reads(line) for line in after)
            unread |= any(webs.find(d) not in read and now[d[0]][d[1]].kind != "call" for d in before)
        return unread and "ax" not in webs.awaited(t)

    def of_value(d, ways):
        """those of the ways that can be the arms of one ?:, for a test before each goes to the next one"""
        out = {}
        for b in sorted(ways, reverse=True):
            if b != d - 1 and not any(conditional(now[c]) and "table" not in now[c][-1].name and leaves(now[c]) is None
                                      and int(now[c][-1].operands[0]) - 1 == b + 1 for c in range(b + 1)):
                break
            out[b] = ways[b]
        return out

    if back:
        return True
    places = list(names)
    for d, t, end, ways in found:                   # who jumps into one of the ways goes to the equal one, as before
        for u, block in enumerate(now):
            b = leaves(block)
            if b in ways and u not in dead and not any(u in others for *_, others in found):
                lines = [line for line in now[b] if not line.jump and line.kind != ";"] + ways[b]
                table[places[u]][-1:] = [Line(TAIL), *lines, jump(places[t])]
    for d, t, end, ways in found:
        name = places[t]
        arms = of_value(d, ways)
        nothing = lost(t, arms)
        ways = arms if nothing else ways
        if t not in split and not nothing:
            body, rest = [line for line in table[name][:end] if line.kind != ";"], table[name][end:]
            if rest and rest[0].name == "jmp" and rest[0].to != name:
                goes = rest[0].to
            elif not rest:
                goes = places[t + 1]
            else:
                goes = len(table)
                table[goes], table[name] = rest, table[name][:end]
                names.insert(names.index(name) + 1, goes)
            split[t] = body, goes
        body, goes = ([Line("  unused_w ax")], name) if nothing else split[t]
        for b, lines in ways.items():
            more = [Line(TAIL), *lines] if lines else []
            table[places[b]][-1:] = more + ([jump(places[d])] if b != d - 1 else [])
        table[places[d]] = [Line(TAIL), *body, jump(goes)]
    return bool(found)


def joined(names, table):
    """a block that jumps to another equal to the next one had no jump: that is what the pass made of the next"""
    def whole(name):
        lines = [line for line in table[name] if line.kind != ";"]
        after = names[names.index(name) + 1:][:1]
        goes = [lines.pop().to] if lines and lines[-1].name == "jmp" else after
        return [line.to if line.jump else line.text for line in lines], goes

    for n, name in enumerate(names[:-1]):
        block = table[name]
        if len(block) > 1 and block[-1].name == "jmp" and block[-1].to != names[n + 1]:
            if TAIL in (line.text for line in table[names[n + 1]]) and whole(block[-1].to) == whole(names[n + 1]):
                block.pop()


def arms_apart(text):
    """Two blocks end the same way, both jump to the end of the function, and the pass did not make one of them.  Then one
    is the arm of a value, `return x > 5;`: its last op is an ARM_VALUE (cgexpr.c:324) and that of a `return 1;` a TO_AX_DX
    (:866), and ops of two kinds are not equal (crossjmp.c:82), though neither has code.  The arms went to one jump to the
    end, that OPTIMIZE_JUMPS took them past (jumpopt.c:148).  The listing with that jump, or None"""
    head, blocks = parse(text)
    last = len(blocks) - 1
    if last < 2 or blocks[last]:
        return None

    def value(b):
        """the last instruction before the function ends there"""
        lines = [line for line in blocks[b] if line.kind != ";"]
        if leaves(lines) == last:
            lines = lines[:-1]
        elif b != last - 1 or lines and lines[-1].jump:
            return None
        return lines[-1].text if lines and not lines[-1].jump else None

    def whole(first):
        """the last block of the value whose first arm ends with this block: the other arm, that may be a ?: too"""
        end = b = first + 1
        while b <= end < last:
            if conditional(blocks[b]):
                end = max(end, int(blocks[b][-1].operands[0]) - 1)
            b += 1
        return end if end < last and values[end] else None

    values, areas = {b: value(b) for b in range(last)}, {}
    while True:
        out = [b for b in values if values[b] and not any(first <= b <= end for first, end in areas.items())]
        texts = [values[b] for b in out]
        for b in reversed(out):
            end = whole(b) if leaves(blocks[b]) == last else None
            if end and any(texts.count(values[n]) > 1 for n in out if b <= n <= end):
                areas = {first: at for first, at in areas.items() if not b <= first <= end}
                areas[b] = end
                break
        else:
            break
    if not areas:
        return None
    place, count = {}, 0                        # where each block is, with the new ones
    for b in range(last + 1):
        place[b], count = count, count + 1 + (b in areas.values())
    out = []
    for b, block in enumerate(blocks):
        lines = [Line(f"  {line.name} {place[int(line.operands[0]) - 1] + 1}") if line.jump else line for line in block]
        for first, end in areas.items():
            if first <= b < end and leaves(block) == last:
                lines[-1] = Line(f"  jmp {place[end] + 2}")
        out.append(lines)
        if b in areas.values():
            if leaves(block) == last:
                lines.pop()
            out.append([Line(f"  jmp {place[last] + 1}")])
    return written(head, out)


def returned(blocks):
    """The end of a return is an op without code, TO_AX_DX, and a jump, so of two returns with nothing equal in their values
    one goes to the jump of the other (crossjmp.c:208): each gets its own back"""
    last = len(blocks) - 1
    for block in blocks:
        if block and block[-1].name == "jmp" and len(blocks[block[-1].to]) == 1 and leaves(blocks[block[-1].to]) == last:
            block[-1].to = last

    def starts(d):
        """the start of a loop, to its test: if jumps were not led past it there was something in it, or an op without code, `i = i`"""
        place = blocks[d][-1].to
        while conditional(blocks[place]) and blocks[place][-1].to != d + 1:
            place += 1
        return conditional(blocks[place])

    for block in blocks:                        # so it is with the ARM_VALUE of two ?:, and with any other: OPTIMIZE_JUMPS leaves no jump to a
        for _ in blocks:                        # jump (jumpopt.c:148)
            if not (block and block[-1].name == "jmp" and len(blocks[block[-1].to]) == 1 and blocks[block[-1].to][-1].name == "jmp") or starts(block[-1].to):
                break
            block[-1].to = blocks[block[-1].to][-1].to


TRIES = 40000


def split(text, fast=False, tries=TRIES):
    """the listings, the likeliest first.  fast: with -G; tries: lines of the listings that are made to settle the places of one"""
    goal = crossing.code(crossing.plain(crossing.blocks_of(text))), fast, tries, {}
    text, other = emptied_far(after_longs(text))
    text, other = emptied_arms(text), other and emptied_arms(other)
    if other is None:
        return of_one(text, goal)
    return itertools.chain(*(filter(None, both) for both in itertools.zip_longest(of_one(text, goal), of_one(other, goal))))


def two_jumps(blocks, found):
    """these blocks end with `jcc L; jmp X; L:`, and not with one conditional jump"""
    place, out = [b + sum(other < b for other in found) for b in range(len(blocks))], []
    for b, block in enumerate(blocks):
        out.append([Line(f"  {line.name} {place[int(line.operands[0]) - 1] + 1}") if line.jump else line for line in block])
        if b in found:
            jump = out[-1].pop()
            out[-1].append(Line(f"  {INVERSE[jump.name]} {place[b] + 3}"))
            out.append([Line(f"  jmp {jump.operands[0]}")])
    return out


def after_longs(text):
    """`if (a < b) X;` of two longs, where X is only a jump: `ja L; jb N; cmp; jae L; N: jmp X; L:` (cgexpr.c:671-710).  OPTIMIZE_JUMPS led
    the second one on to X, and made one of the third and the jmp (jumpopt.c:119).  No other comparison has the first of them go to what
    follows.  The listing as it was"""
    head, blocks = parse(text)
    targets, found, both, only = jumped(blocks), {}, {}, False
    back = [(b, int(block[-1].operands[0]) - 1) for b, block in enumerate(blocks) if block and block[-1].name != "loop" and block[-1].jump]

    def leaves_loop(b, goes):
        """a jump from block b to there goes out of a loop: it is of a break or a goto"""
        return any(top <= b < end < goes for end, top in back if top <= end)

    for b in range(len(blocks) - 4, -1, -1):
        jumps = [block[-1] for block in blocks[b:b + 3] if conditional(block)]
        if len(jumps) < 3 or [len([line for line in block if line.kind != ";"]) for block in blocks[b + 1:b + 3]] != [1, 2] or {b + 2, b + 3} & targets:
            continue
        first, second, third = (int(line.operands[0]) - 1 for line in jumps)
        if first == b + 3 and second == third != first and (jumps[0].name, jumps[1].name, INVERSE.get(jumps[2].name)) in THREE:
            found[b + 2] = b + 1
            blocks[b + 2] = [Line(LED), *(line for line in blocks[b + 2] if line.kind != ";")]
        elif first == third != b + 3 != second and len(blocks[b + 3]) == 1 and leaves(blocks[b + 3]) == second \
                and tuple(line.name for line in jumps) in THREE:        # `while (a < b);` and then a jump
            blocks[b + 2].insert(0, Line(LED))
            blocks[b + 1][-1] = Line(f"  {jumps[1].name} {b + 4}")
            only = True
        elif first == third > b + 3 == second and tuple(line.name for line in jumps) in THREE and leaves_loop(b, first):
            n = both.get(b + 3, b + 3 if b + 5 not in found else b + 5)      # `if (a < b || c) break;`: the jump is after the test of c
            if n in found or conditional(blocks[n]) and blocks[n][-1].name in INVERSE and int(blocks[n][-1].operands[0]) - 1 == first:
                if n not in found:
                    found[n], blocks[n] = None, [Line(LED), *(line for line in blocks[n] if line.kind != ";")]
                both[b] = both[b + 2] = n
    if not found:
        return written(head, blocks) if only else text
    out = two_jumps(blocks, found)
    for b, n in [(b, n) for n, b in found.items() if b is not None] + [*both.items()]:
        b, n = (one + sum(other < one for other in found) for one in (b, n))
        out[b][-1] = Line(f"  {out[b][-1].name} {n + 2}")
    return written(head, out)


def emptied_far(text):
    """`if (c) return x;` of which the pass took all but the jump, `jcc L; jmp T; L:`, has the bytes of one conditional jump when T is far
    (SHRINK_JUMPS_AND_EMIT); fromcode.py marks those.  (the listing without the marks, the one where each of them that goes to the end of
    a return is two, or None); the likelier of them first: no statement jumps back into a return"""
    head, blocks = parse(text)
    far = {b for b, block in enumerate(blocks) if any(line.text == "  ; far" for line in block)}
    if not far:
        return text, None
    blocks = [[line for line in block if line.text != "  ; far"] for block in blocks]
    plain, last, two = written(head, blocks), len(blocks) - 1, set()
    for b in far:
        t = int(blocks[b][-1].operands[0]) - 1
        block = blocks[t]
        if t != last and len(block) > (leaves(block) is not None) and (leaves(block) == last or t + 1 == last and not conditional(block)):
            two.add(b)
    if not two:
        return plain, None
    back = any(int(blocks[b][-1].operands[0]) - 1 <= b for b in two)
    out = written(head, two_jumps(blocks, two))
    return (out, plain) if back else (plain, out)


def emptied_arms(text):
    """`c ? 1 : 0` of which the pass took the first arm: `jne L0; jmp X; L0: xor ax,ax`, and OPTIMIZE_JUMPS made one jump of the two
    (jumpopt.c), to an arm of another ?:.  Nothing else jumps from before an arm into another one.  The listing with the two jumps"""
    head, blocks = parse(text)
    last, webs = len(blocks) - 1, Webs(blocks)

    def value(b):
        """(where the arm goes that this block is, its line), or None if it is no such one"""
        lines = [line for line in blocks[b] if line.kind != ";"]
        goes = leaves(lines)
        if len(lines) == 1 and goes not in (None, last):    # all but its jump went to another one too
            b, lines = goes, [line for line in blocks[goes] if line.kind != ";"]
            goes = leaves(lines)
        lines = lines[:-1] if goes is not None else lines
        if not lines or lines[-1].jump or lines[-1].text not in ("  xor_w ax, ax", "  mov_w ax, 1") or len(lines) > 1:
            return None
        goes = b + 1 if goes is None else goes
        for _ in range(9):
            if goes >= last or leaves(blocks[goes]) is None or len(blocks[goes]) > 1:
                break
            goes = leaves(blocks[goes])
        return (goes, lines[0].text) if goes < last else None

    found = set()
    for b in range(last - 1):
        to = int(blocks[b][-1].operands[0]) - 1 if conditional(blocks[b]) and blocks[b][-1].name in INVERSE else b
        if to < b or not all(len(block) == 1 and leaves(block) is not None for block in blocks[b + 2:to]):      # its own second arm is next
            one, two = value(to), value(b + 1)
            if one and two and one[0] == two[0] and (one[1], two[1]) == ("  mov_w ax, 1", "  xor_w ax, ax"):    # a 1 comes first
                found.add(b)
    if not found:
        return text
    return written(head, two_jumps(blocks, found))


def of_one(text, goal):
    """the listings of a listing.  goal: the code there is, and is it with -G"""
    lost, parted, said = lost_values(text, goal[1]), joins_apart(text), without_code(text, goal[1])
    for out in filter(None, itertools.chain(*itertools.zip_longest(
            divided(lost, goal) if lost else (), divided(parted, goal) if parted else (), divided(text, goal)), divided(said, goal) if said else ())):
        again = None if parted else joins_apart(out)        # it shows only when the arms have their own ends
        for one in filter(None, (again, out)):
            apart = arms_apart(one)
            if apart:
                yield apart
            yield one


def lost_values(text, fast=False):
    """Two arms go to a block that is only a jump, and OPTIMIZE_JUMPS did not take them past it (jumpopt.c:148): there is an
    op without code in it.  With a value in AX that nobody reads it is the JOINED_VALUE of a ?: (cgexpr.c:350).  The listing
    with a line that reads it, as unused.py does it for others, or None.  And two ways to a block that end alike, which the
    pass did not join, end with the ARM_VALUE of a ?: (crossjmp.c:245); with -G it looks only at the one that is over the
    block (crossjmp.c:255)"""
    head, blocks = parse(text)
    webs, found = Webs(blocks), False
    read = {webs.find((b, i, "ax")) for b, block in enumerate(blocks) for i, line in enumerate(block) if "ax" in reads(line)}
    crossing.look(webs, blocks)
    end, apart = len(blocks) - 1, {}

    def pair(t, ways):
        """the ends of the two arms of a ?: that come to block t and end alike: of an if the pass would have made them one"""
        if not t or t - 1 not in ways or "ax" in webs.awaited(t):
            return None
        for a in reversed(ways):
            if a < t - 1 and leaves(blocks[a]) == t and any(
                    conditional(block) and "table" not in block[-1].name and int(block[-1].operands[0]) - 1 == a + 1 for block in blocks[:a + 1]):
                one, two = crossing.last_op(blocks[a]), crossing.last_op(blocks[t - 1])
                return (a, t - 1) if one and one == two and second_arm(blocks, a, t) == t - 1 else None
        return None

    def given(t):
        """has AX a value that nobody reads on all the other ways to the end of the function too?  They are returns, and so is this one"""
        others = [b for b in range(end) if b != t and (leaves(blocks[b]) == end or b == end - 1 and leaves(blocks[b]) is None)]
        gives = {b: any(webs.find(d) not in read for d in webs.out[b].get("ax", ())) for b in others}
        return any(gives.values()) and all(gives[b] or len(blocks[b]) == 1 for b in others)     # a switch has a way with none

    def past(t, ways):
        """who leaves no value does not come to where the arms meet, but to the jump there"""
        goes = leaves(blocks[t])
        for b in ways:
            if goes is not None and len(blocks[t]) == 2 and leaves(blocks[b]) == t and len(blocks[b]) == 1 and no_case(blocks, b):
                blocks[b][-1] = Line(f"  jmp {goes + 1}")

    for t, block in enumerate(blocks):
        ways = [b for b in range(len(blocks)) if leaves(blocks[b]) == t or b == t - 1 and leaves(blocks[b]) is None]
        ends = [crossing.last_op(blocks[b]) for b in ways if not conditional(blocks[b])]
        if fast and t - 1 not in ways:
            ends = []
        two = pair(t, ways)
        if two and any(b not in two and block and block[-1].jump and int(block[-1].operands[0]) - 1 == t for b, block in enumerate(blocks)):
            apart[t] = two                      # others come there too: the arms have a place of their own before it
            found = True
            continue
        if t and len(ends) > 1 and ends[0] and ends[0] == ends[1] and "ax" not in webs.awaited(t):
            block.insert(0, Line("  unused_w ax"))
            found = True
            past(t, ways)
            continue
        made = webs.into[t].get("ax", ())
        if t and len(block) == 1 and leaves(block) is not None and len(made) > 1 and any(leaves(other) == t for other in blocks[:t]):
            if "ax" in webs.awaited(leaves(block)):    # x = c ? a : b; of which the pass took the end
                block.insert(0, Line(JOINED))
                found = True
            elif leaves(block) == end and given(t):
                block.insert(0, Line(JOINED))
                found = True
            elif any(webs.find(d) not in read and blocks[d[0]][d[1]].kind != "call" for d in made):
                block.insert(0, Line("  unused_w ax"))
                past(t, ways)
                found = True
            elif leaves(block) == len(blocks) - 1 and any(      # return c ? a : b; which is not the last.  A test goes to the second arm
                    conditional(other) and "table" not in other[-1].name and int(other[-1].operands[0]) - 1 in [b + 1 for b in ways if b < t - 1]
                    for other in blocks[:t]):
                block.insert(0, Line(JOINED))
                found = True
    if apart:
        blocks = with_places(blocks, apart)
    return written(head, blocks) if found else None


def without_code(text, fast=False):
    """Two ways to a block end alike, and the pass did not make them one: there is an op after one of them that gives no code, as in
    `c ? f(1) : (f(2), (void)0)` or `else { f(2); 0; }` (crossjmp.c:245).  The listing with a line for it, or None"""
    head, blocks = parse(text)
    found, webs = False, Webs(blocks)
    variables = as_variables(blocks, webs)

    def half_done(b, t):
        """does block b end in the middle of a statement?  Then there is none without code after it"""
        last = next((line for line in reversed(blocks[b]) if not line.jump and line.kind != ";"), None)
        return last is not None and (last.kind == "push" or any(
            r in writes(last) and webs.find((t, r)) not in variables for r in webs.awaited(t) if r not in VARIABLES))

    for t in range(1, len(blocks)):
        ways = [b for b in range(len(blocks)) if leaves(blocks[b]) == t or b == t - 1 and not (blocks[b] and blocks[b][-1].jump)]
        ends = {b: crossing.last_op(blocks[b]) for b in ways}
        if fast:                                # it looks only at the one over the block (crossjmp.c:255)
            ways = [b for b in ways if b == t - 1 and ends[b] and any(ends[c] == ends[b] for c in ways if c != b)]
        else:
            ways = [b for n, b in enumerate(ways) if ends[b] and any(ends[c] == ends[b] for c in ways[n + 1:])]
        for b in [b for b in ways if not half_done(b, t)]:
            blocks[b].insert(len(blocks[b]) - (leaves(blocks[b]) is not None), Line(crossing.NOTHING))
            found = True
    return written(head, blocks) if found else None


def with_places(blocks, apart):
    """apart: {block: the two arms that meet before it}.  The blocks, with one for each of those places"""
    place = [b + sum(t <= b for t in apart) for b in range(len(blocks))]
    out = []
    for b, block in enumerate(blocks):
        if b in apart:
            out.append([Line(UNUSED)])
        lines = [Line(f"  {line.name} {place[int(line.operands[0]) - 1] + 1}") if line.jump else line for line in block]
        if leaves(block) in apart and b in apart[leaves(block)]:
            lines[-1] = Line(f"  jmp {place[leaves(block)]}")
        out.append(lines)
    return out


def joins_apart(text):
    """Two ways to a block end with the JOINED_VALUE of a ?: that nobody reads, and the pass made them one: of the first there
    is only its jump left (crossjmp.c:229), where nobody comes, for its arms were led on.  The listing with a line there that
    reads the value, and with the arms that go to it; or None"""
    head, blocks = parse(text)
    targets = {int(line.operands[0]) - 1 for block in blocks for line in block if line.jump and line.operands}
    if not any(len(blocks[d]) == 1 and leaves(blocks[d]) is not None and d not in targets and leaves(blocks[d - 1]) == leaves(blocks[d])
               for d in range(2, len(blocks))):
        return None
    webs = Webs(blocks)
    read, found = {webs.find((b, i, "ax")) for b, block in enumerate(blocks) for i, line in enumerate(block) if "ax" in reads(line)}, False

    def left(first, last):
        """0: these blocks leave no value in AX; 1: that of a call; 2: one that only an arm of a ?: leaves"""
        for b in range(last, first - 1, -1):
            for i in range(len(blocks[b]) - 1, -1, -1):
                line, after = blocks[b][i], blocks[b][i + 1:]
                if line.jump or line.kind == ";" or "ax" not in writes(line):
                    continue
                number = line.text.startswith("  mov_w ax, ") and line.operands[1].isdigit() and after and after[0].text[-4:] == ", ax"
                return 1 if line.kind == "call" else 2 if number or webs.find((b, i, "ax", "new")) not in read else 0
        return 0

    for d in range(2, len(blocks)):
        goes = leaves(blocks[d]) if len(blocks[d]) == 1 else None
        if goes is None or d in targets or leaves(blocks[d - 1]) != goes:
            continue
        for a in range(d - 2, -1, -1):
            tests = [b for b in range(a) if conditional(blocks[b]) and int(blocks[b][-1].operands[0]) - 1 == a + 1]
            if leaves(blocks[a]) == goes and tests:
                values = left(tests[-1] + 1, a), left(a + 1, d - 1)
                if all(values) and 2 in values:
                    blocks[a][-1] = Line(f"  jmp {d + 1}")
                    blocks[d - 1].pop()
                    blocks[d].insert(0, Line("  unused_w ax"))
                    found = True
                break
    return written(head, blocks) if found else None


def second_arm(blocks, a, goes):
    """Block a ends one arm of an if or a ?:, with a jump there; the block where the other arm ends, which goes there too, or None"""
    e = reach = a + 1
    while e < goes:
        if e >= reach and (leaves(blocks[e]) == goes or e + 1 == goes and leaves(blocks[e]) is None):
            return None if conditional(blocks[e]) else e
        if blocks[e] and blocks[e][-1].jump:
            to = int(blocks[e][-1].operands[0]) - 1
            if to == goes or not a < to < goes:
                return None
            reach = max(reach, to)
        e += 1
    return None


def without_ends(head, blocks):
    """An end that was split off an arm, and then was taken for that of another, leaves a jump after the jump of the arm.  It is not the place
    where two arms meet, for no second one ends there.  But when it goes to where the arm after it ends, it was left there by an arm that
    is not in the code, `if (0) ... else ...`.  The blocks without those"""
    targets = jumped(blocks)
    tests = {int(block[-1].operands[0]) - 1 for b, block in enumerate(blocks) if conditional(block) and int(block[-1].operands[0]) - 1 > b}     # no loop's
    gone = {d for d in range(2, len(blocks) - 1) if len(blocks[d]) == 1 and leaves(blocks[d]) not in (None, d) and crossing.off_table(
        blocks, d) or len(blocks[d]) == 1 and leaves(blocks[d]) not in (None, d) and d + 1 not in targets and (
            blocks[d - 1] and "table:" in blocks[d - 1][-1].name and leaves(blocks[d]) < d      # or off the first case of a switch
            or leaves(blocks[d - 1]) == leaves(blocks[d]) and d + 1 in tests and not (
                d + 1 < leaves(blocks[d]) and leaves(blocks[leaves(blocks[d]) - 1]) is None and not any(
                    int(block[-1].operands[0]) - 1 <= d for block in blocks[d + 1:leaves(blocks[d])] if block and block[-1].jump)) and not any(
                a + 1 in tests and len(blocks[a]) and not conditional(blocks[a]) and leaves(blocks[a]) is not None
                and meets(blocks, a, d - 1) for a in range(d - 1)))}
    if not gone:
        return blocks
    place = [b - sum(d < b for d in gone) for b in range(len(blocks))]
    return parse(written(head, [[Line(f"  {line.name} {place[int(line.operands[0]) - 1] + 1}") if line.jump else line for line in block]
                                for b, block in enumerate(blocks) if b not in gone]))[1]


def meets(blocks, a, e):
    """do the blocks after a, up to e, hold together as a second arm does?"""
    return all(a < int(block[-1].operands[0]) - 1 <= e for block in blocks[a + 1:e] if block and block[-1].jump)


UNUSED = "  unused_w ax"


def own_joins(text, final=None, nested=False):
    """The value of a ?: that nobody uses, as that of `putc(c, f);`: its arms meet in a JOINED_VALUE of their own (cgexpr.c:353), though what
    the pass left goes on together with others.  The listing with that place, where an arm ends with a value that no statement makes.
    final: also where the function ends, where a value is more likely what it returns: JOINED, by `return c ? a : b;`, or UNUSED.
    nested: instead of those, the ones in an arm of another one that gives a value, x = c ? d ? a : b : e;"""
    head, blocks = parse(text)
    webs = Webs(blocks)
    crossing.look(webs, blocks)
    ends = [left_over(block, webs, b) for b, block in enumerate(blocks)]
    last, new, tests = len(blocks) - 1, {}, {}
    for b, block in enumerate(blocks):
        if conditional(block):
            tests.setdefault(int(block[-1].operands[0]) - 1, []).append(b)

    def ending(t):
        return t == last or len(blocks[t]) == 1 and leaves(blocks[t]) == last

    targets = jumped(blocks)
    for a in range(last - 1, -1, -1):
        goes = leaves(blocks[a])
        if goes is None or goes <= a + 1 or not (ends[a] or nested) or not any(b <= a for b in tests.get(a + 1, ())):
            continue
        if blocks[goes] and blocks[goes][0].text in (JOINED, UNUSED):           # the place is there already
            continue
        e = second_arm(blocks, a, goes)
        sure = final if ending(goes) else e is not None and 2 in (ends[a], ends[e])
        if nested:
            sure = e is not None and e + 1 < goes and "ax" in webs.awaited(goes) and any(b < a for b in tests.get(e + 1, ()))
        if e is not None and e < last and (ends[e] or nested) and e not in new and sure:
            spare = e + 1 < goes and leaves(blocks[e]) == goes and len(blocks[e + 1]) == 1 and leaves(blocks[e + 1]) == goes and e + 2 not in targets
            new[e] = a, goes, spare             # a jump where nobody comes is what the pass left of that place
    if not new:
        return text
    place = [b + sum(e < b and not new[e][2] for e in new) for b in range(len(blocks))]
    arms, out = {a: e for e, (a, *_) in new.items()}, []
    for b, block in enumerate(blocks):
        lines = [Line(f"  {line.name} {place[int(line.operands[0]) - 1] + 1}") if line.jump else line for line in block]
        if b in arms:
            lines[-1] = Line(f"  jmp {place[arms[b]] + 2}")
        if b in new and leaves(block) is not None:
            lines.pop()
        if b - 1 in new and new[b - 1][2]:
            lines.insert(0, Line(JOINED if nested else final if ending(new[b - 1][1]) else UNUSED))
        out.append(lines)
        if b in new and not new[b][2]:
            out.append([Line(JOINED if nested else final if ending(new[b][1]) else UNUSED), Line(f"  jmp {place[new[b][1]] + 1}")][:1 + (leaves(block) is not None)])
    return written(head, out)


def divided(text, goal):
    """the listings with the tails copied"""
    head, blocks = parse(text)
    if blocks[-1]:                              # the end of the function is a place too
        blocks.append([])
    blocks = without_ends(head, blocks)
    for block in blocks:
        for line in block:
            if line.jump:
                line.to = int(line.operands[0]) - 1
    returned(blocks)
    (*goal, tries, known), seen = goal, set()
    work, tried = [tries], {}

    def wrong(one):
        if one not in known:
            known[one] = crossing.wrong(one, *goal)
        return known[one]

    def made(way, other):
        """(how wrong it is, the listings, the places that were decided)"""
        if (way, other) not in tried:
            tried[way, other] = make(way, other)
        return tried[way, other]

    def make(way, other):
        turns = Turns(other)
        out = copied(blocks, *way, turns)
        out = written(head, out) if out else text
        all_ = list(dict.fromkeys((own_joins(out), own_joins(out, JOINED), own_joins(out, UNUSED), own_joins(out, nested=True))))
        work[0] -= len(out.splitlines())
        return min(map(wrong, all_)), all_, turns.log

    def settled(way):
        """each place is decided on its own: the other answer, where what the pass makes of it is more like what there is.  Then, where
        either does, those that have one other answer.  If that leads nowhere, once more, and first what is no tail at all"""
        other = frozenset()
        least, out, log = first = made(way, other)
        for order in ((0, 1, 2), (WHOLE, 0, 1, 2)):
            if not least or order[0] == WHOLE and WHOLE not in first[2].values():
                break
            (now, now_out, now_log), turned = first, frozenset()
            for sure in order:
                for place in [place for place, how in now_log.items() if how == sure]:
                    if now and work[0] > 0:
                        one = made(way, turned ^ {place})
                        if one[0] < now:
                            (now, now_out, now_log), turned = one, turned ^ {place}
            if now < least:
                least, out, log, other = now, now_out, now_log, turned
        yield out
        if not least:
            for place in [place for sure in (0, 1) for place, how in log.items() if how == sure]:
                if work[0] > 0:
                    now = made(way, other ^ {place})
                    if not now[0]:
                        yield now[1]

    ways = settled((0, True, False)), settled((2, True, False))
    for one in itertools.chain(next(ways[0]), next(ways[1]), *(one for way in ways for one in way)):      # most are of one kind in all the function
        if one not in seen:
            seen.add(one)
            yield one
    for arms, empty, whole in ((0, True, False), (0, ALL, False), (0, BACK, False), (1, True, False), (2, True, False), (1, ALL, False), (2, ALL, False),
                               (0, False, False), (2, False, False), (0, ALL, True)):
        out = copied(blocks, arms, empty, whole, Turns())
        out = written(head, out) if out else text
        for one in own_joins(out), own_joins(out, JOINED), own_joins(out, UNUSED):
            if one not in seen:
                seen.add(one)
                yield one


if __name__ == "__main__":
    if len(sys.argv) != 1:
        sys.exit(__doc__)
    sys.stdout.write(next(split(sys.stdin.read())))
