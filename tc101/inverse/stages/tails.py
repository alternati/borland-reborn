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

from loads import VARIABLES, WORDS, Line, Webs, home, is_number, jumped, parse, reads, saved, writes, written

TAIL = "  ; tail"
JOINED = "  ; joined"                               # here the arms of a ?: came together
COPIES = 200
# the answers of Tail.chosen that are taken for two statements: all that may be, fewer, only the sure ones
STATEMENTS = (False, None, 0), (False, 0), (False,)
ALL, BACK = 2, 3                                    # see emptied
# with (char) before it these are done in a byte (RETYPE_EXPR_TREE, exprmake.c:268)
NARROWED = ("mov", "add", "sub", "and", "or", "xor", "neg", "not", "inc", "dec", "shl")


def conditional(block):
    return bool(block) and block[-1].jump and block[-1].name != "jmp"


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
                    stack = (*stack, (b, i)) if more > 0 else stack[:max(0, len(stack) + more)]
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
    if load.size == "b" or load.kind == "xor" and source != "0" or load.operands[0][1] == "h":
        return True
    if line.kind == "push":                         # there is no push of a number; but nor has one to be kept apart
        return is_number(source) and not saved(rest)
    if len(line.operands) < 2 or line.size == "b" or home(line.operands[1]) != "ax":
        return True
    return source[0] == "[" and home(line.operands[0]) is None  # add y, x: only if both are in memory


class Tail:
    """a block that others jump to, and what comes to it half done"""
    def __init__(self, blocks, webs, into, lasting, t, users):
        self.blocks, self.webs, self.t, self.users = blocks, webs, t, users
        self.stacks, self.ends = into[t], False
        self.falls = t > 0 and leaves(blocks[t - 1]) is None
        self.asked = any(conditional(block) and int(block[-1].operands[0]) - 1 == t for block in blocks)
        # the registers with a value from several places; the variables are no matter of this pass.  What is half done was
        # made at the end of the blocks that come here; if it is older it is a variable
        near = {*users, t - 1}
        old = {webs.find((t, r)) for r in webs.awaited(t)
               if r != "ax" and any(d[0] not in near for d in webs.into[t].get(r, ()))}
        self.lasting = lasting | old
        self.values = [r for r in webs.awaited(t) if len(webs.into[t].get(r, ())) > 1
                       and webs.find((t, r)) not in self.lasting]

    def end(self):
        """how far the tail has to be copied: to the first place where nothing is half done; or None if there is none and
        it cannot be copied whole (crossjmp.c:229)"""
        block = self.blocks[self.t]
        least = next((n + 1 for n, line in enumerate(block) if line.kind != ";" and not line.jump), len(block) + 1)
        depth = max(map(len, self.stacks), default=0)
        whole = len(block) - bool(block and block[-1].jump)
        for k in range(whole + 1):
            if k:
                depth = max(0, depth + moved(block[k - 1]))
            if k < least or depth or k == whole and conditional(block):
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
        if len(self.blocks[user]) == 1 and not emptied(self.blocks, user, True):
            return False
        t, low, high = self.t, min(user, self.t), max(user, self.t)
        return user == t - 1 or user > t and self.of_return() or any(
            (user > t or max(labels) > t) and any(low < label <= high for label in labels)
            for labels in switched(self.blocks))

    def expression(self, user):
        """from the arm that jumps to the tail, is all there is until the tail the other arm of a ?:, and no statements?
        None: something is stored there, but as x++ or x += e as a value would do it"""
        blocks, t, sure = self.blocks, self.t, True
        if user > t or not any(conditional(block) and int(block[-1].operands[0]) - 1 == user + 1
                               for block in blocks[:user + 1]):
            return False                            # nobody chooses between this and what follows
        for b in range(user, t):
            for line in blocks[b]:
                if line.jump and b > user and not user < int(line.operands[0]) - 1 <= t:
                    return False
                if line.operands and not line.jump and line.kind not in (
                        "push", "cmp", "test", "pop", "imul", "idiv", "div") and not (
                        line.kind == "or" and line.operands[0] == line.operands[1]):    # that is a compare with 0
                    if line.operands[0][0] == "[" or line.operands[0] in VARIABLES:
                        left = [other for other in blocks[b][blocks[b].index(line) + 1:] if not other.jump]
                        after = left[0] if left else None       # p->next++ as an address: SI has what it was
                        steps = line.operands[0] in VARIABLES and after is not None and after.operands[:1] == line.operands[1:]
                        steps = steps and after.kind in ("inc", "dec", "add", "sub")
                        if line.kind in ("mov", "xor") and not steps and (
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
        ends = [[line.text for line in self.blocks[b] if not line.jump][-1:] for b in ways]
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
            if first and last and line.kind in ("mov", "xor") and not needs(line, first, rest):
                return True
        return 0 if None in stores else None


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


def no_case(blocks, b):
    """the jump after the compares of a switch, to the default or over it: there is no statement there"""
    if len(blocks[b]) > 1 or b < 2:
        return False
    test, before = blocks[b - 1], blocks[b - 2]
    if len(before) == 1 and before[0].name in ("jg", "ja") and b > 2 and conditional(blocks[b - 3]):    # with -G (switch.c:248)
        before = blocks[b - 3]
    return ([line.name[:3] for line in test] == ["cmp", "je"] and len(before) > 1 and before[-1].name == "je"
            and before[-2].operands[0] == test[0].operands[0])


def wanted(blocks, arms, empty, webs):
    """(the block, how far it is copied, the groups of blocks that get one copy each, does it stay), or None if there is no
    tail left.  arms: when a value in AX is of two statements, see STATEMENTS; empty: a block that only jumps had
    something in it"""
    jumpers = {}
    for b, block in enumerate(blocks):
        if leaves(block) is not None:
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
        elif tail.values and any(tail.chosen() is answer for answer in STATEMENTS[arms]):
            stays = not tail.falls
            users = users[stays and not tail.asked:]    # somebody has to come to it
            if empty != ALL and any(no_case(blocks, b) for b in tail.users):
                users, stays = [[b] for b in tail.users if not no_case(blocks, b)], True
        elif empty and not tail.values:
            users = [[b] for b in tail.users if emptied(blocks, b, empty) or tail.had_it(b) or tail.is_arm() and not no_case(blocks, b)]
            stays = True
            if any(tail.had_it(b) for b in tail.users) and not conditional(blocks[t]):
                end = len(blocks[t]) - (leaves(blocks[t]) is not None)
        else:
            continue
        if users and end is not None:
            return t, end, users, stays or tail.asked or conditional(blocks[t - 1])
    return None


def copied(blocks, arms, empty, whole):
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
        found = wanted(now, arms, empty, webs)
        if not found:
            joined(names, table)
            merged(names, table)
            entries(names, table, given)
            place = {name: n for n, name in enumerate(names)}
            return [[Line(f"  {line.name} {place[line.to] + 1}") if line.jump else line for line in table[name]]
                    for name in names]
        t, end, users, stays = found
        name = names[t]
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
            names.insert(names.index(last) + 1, one)
        if stays or any(line.jump and line.to == name for other in names for line in table[other]):
            table[name] = [Line(TAIL), *(line for line in table[name] if line.kind != ";")]
        else:
            table[names[t - 1]] += [Line(TAIL), *table[name]]
            names.remove(name)
    return None


def entries(names, table, given):
    """Several blocks jump to the test of a loop, the last of them from just before its body.  The pass leads who jumps to
    a jump on to the end (continuation, crossjmp.c:182), so they may have met before it.  They did if the tail stayed in
    the last one: that one fell, and of two that jump the first keeps it.  given: the blocks that got a copy"""
    for n in range(len(names) - 2, 0, -1):
        block = table[names[n]]
        if TAIL not in (line.text for line in block) or names[n] in given or block[-1].name != "jmp":
            continue
        goes, test = block[-1].to, table[block[-1].to]
        if goes not in names[n + 2:]:
            continue
        users = [name for name in names[:n + 1]
                 if table[name] and table[name][-1].name == "jmp" and table[name][-1].to == goes]
        if len(users) > 1 and conditional(test) and test[-1].to == names[n + 1]:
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
        if table[name] and table[name][-1].name == "jmp" and table[name][-1].to in bodies:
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
    found, split = [], {}
    for d in dead:
        t, ways = leaves(now[d]), {}
        for b in range(d - 1, -1, -1):
            if conditional(now[b]):
                continue
            lines = way(b, t) if leaves(now[b]) is not None and b not in dead else None
            if lines is None:
                break
            ways[b] = lines
        if ways and t not in dead:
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

    places = list(names)
    for d, t, end, ways in found:                   # who jumps into one of the ways goes to the equal one, as before
        for u, block in enumerate(now):
            b = leaves(block)
            if b in ways and u not in dead and not any(u in others for *_, others in found):
                lines = [line for line in now[b] if not line.jump and line.kind != ";"] + ways[b]
                table[places[u]][-1:] = [Line(TAIL), *lines, jump(places[t])]
    for d, t, end, ways in found:
        name = places[t]
        nothing = lost(t, ways)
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


def split(text, fast=False):
    """the listings, the likeliest first.  fast: with -G"""
    lost, parted = lost_values(text, fast), joins_apart(text)
    for out in filter(None, itertools.chain(*itertools.zip_longest(
            divided(lost) if lost else (), divided(parted) if parted else (), divided(text)))):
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
    for t, block in enumerate(blocks):
        ways = [b for b in range(len(blocks)) if leaves(blocks[b]) == t or b == t - 1 and leaves(blocks[b]) is None]
        ends = [[line.text for line in blocks[b] if not line.jump][-1:] for b in ways if not conditional(blocks[b])]
        if fast and t - 1 not in ways:
            ends = []
        if t and len(ends) > 1 and ends[0] and ends[0] == ends[1] and "ax" not in webs.awaited(t):
            block.insert(0, Line("  unused_w ax"))
            found = True
            continue
        made = webs.into[t].get("ax", ())
        if t and len(block) == 1 and leaves(block) is not None and len(made) > 1 and any(leaves(other) == t for other in blocks[:t]):
            if "ax" in webs.awaited(leaves(block)):     # x = c ? a : b; of which the pass took the end
                block.insert(0, Line(JOINED))
                found = True
            elif any(webs.find(d) not in read and blocks[d[0]][d[1]].kind != "call" for d in made):
                block.insert(0, Line("  unused_w ax"))
                found = True
            elif leaves(block) == len(blocks) - 1:      # return c ? a : b; which is not the last
                block.insert(0, Line(JOINED))
                found = True
    return written(head, blocks) if found else None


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


def divided(text):
    """the listings with the tails copied"""
    head, blocks = parse(text)
    if blocks[-1]:                              # the end of the function is a place too
        blocks.append([])
    for block in blocks:
        for line in block:
            if line.jump:
                line.to = int(line.operands[0]) - 1
    returned(blocks)
    seen = set()
    for arms, empty, whole in ((0, True, False), (0, ALL, False), (0, BACK, False), (1, True, False), (2, True, False), (1, ALL, False), (2, ALL, False),
                               (0, False, False), (2, False, False), (0, ALL, True)):
        out = copied(blocks, arms, empty, whole)
        out = written(head, out) if out else text
        if out not in seen:
            seen.add(out)
            yield out


if __name__ == "__main__":
    if len(sys.argv) != 1:
        sys.exit(__doc__)
    sys.stdout.write(next(split(sys.stdin.read())))
