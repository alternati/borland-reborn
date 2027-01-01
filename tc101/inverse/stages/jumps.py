"""The jumps with -O: what was read, written with ifs, loops and gotos that the passes before state A
turn into the jumps seen (jumps.md).  undo.py uses it; nothing is tried here.

A conditional jump is an `if` or the end of a loop where it nests with the others, and otherwise
`if (c) goto L;`, which MERGE_JUMP_OVER_JUMP (jumpopt.c:107) makes one jump again."""
from items import Jump, Node

HALF = 0.5                      # the place after the goto, between block n and n + 1
TESTS = range(2, 12)            # the kinds of jump that test something; those of a switch come after them


def nothing():
    """a statement without code, `5;`: its block is not empty for IS_BLOCK_EMPTY (jumpopt.c:371)"""
    return Node("NOTHING")


def is_block(item, number=None):
    return isinstance(item, tuple) and item[0] == "block" and (number is None or item[1] == number)


def leaves(item):
    return isinstance(item, Jump) and item.kind == 1 or isinstance(item, tuple) and item[0] == "return"


class Graph:
    """the visible blocks: the jump that ends each, and how many jumps go to it"""
    def __init__(self, blocks, kinds, hidden, back=(), marked=()):
        self.back = back                        # the blocks that are to be moved
        self.marked = marked                    # those of `goto L; L:`, which leaves only its mark
        self.last = len(blocks) - 1
        self.kind = [kinds[block[-1].name] if block and block[-1].jump else 0 for block in blocks]
        self.target = [block[-1].operands[0] if block and block[-1].jump else None for block in blocks]
        for n in marked:                        # that jump is taken out at once
            self.kind[n - 1], self.target[n - 1] = 0, None
        self.alone = [len(block) == 1 and block[0].jump for block in blocks]
        # a < b of longs has three jumps, and `if (a < b) goto L;` other ones than an if or a loop (cgexpr.c:671-710)
        self.longs = {n for n, block in enumerate(blocks) if self.kind[n] in range(2, 10) and any(line.name == "cmp" and line.size == "l" for line in block)}
        self.refs = [0] * len(blocks)
        for n, target in enumerate(self.target):
            if target is not None and n not in hidden:
                self.refs[target] += 1
        self.refs[self.last] += 1               # the return label's block (jumpopt.c:348)

    def moved(self, node, kind):
        """MOVE_TARGET_AFTER_JUMP (jumpopt.c:64) would take block node away: the first jmp after it"""
        cursor = node + 1
        while cursor <= self.last and not self.refs[cursor]:
            if kind[cursor] == 1:
                return True
            cursor += 1
        return False

    def silent(self):
        """the blocks with a jmp alone that has something without code before it.  If not, who jumps there would go
        to the end of the chain (jumpopt.c:148), and a conditional jump over it would be one with it (:197)"""
        def over(n):
            return n > 0 and self.kind[n - 1] > 1 and self.target[n - 1] == n + 1
        return {n for n in range(self.last) if self.alone[n] and self.kind[n] == 1 and self.target[n] != n
                and (self.refs[n] or over(n))}

    def references(self, ends):
        """(the blocks with a reference too many, those with one that lasts a round).  ends: a return is put at
        the end, whose jump is there in the first round only"""
        kept, round_ = [], []
        for n in range(1, self.last):
            if self.kind[n - 1] == 1 and not self.refs[n]:
                self.refs[n] += 1               # nobody comes here, and it was not taken out (jumpopt.c:152)
                kept.append(n)
        first = [*self.kind]
        if ends:
            first[self.last - 1] = 1
        for n in range(1, self.last):
            if self.kind[n - 1] == 1 and self.refs[n] == 1 and n not in kept and n not in self.back:
                if not any(kind == 1 and target == n for kind, target in zip(self.kind, self.target)):
                    continue
                if self.moved(n, self.kind):
                    self.refs[n] += 1
                    kept.append(n)
                elif self.moved(n, first):
                    round_.append(n)
        return kept, round_


    def host(self, items):
        """the last item with a jump after which code can go that nobody reaches; not after a block that has one
        jump to it, which would then be moved (jumpopt.c:64)"""
        best = block = None
        for n, item in enumerate(items):
            if is_block(item):
                block = item[1]
            elif leaves(item) and not (isinstance(item, Jump) and item.at + 1 in self.marked):
                alone = self.kind[block - 1] == 1 and self.refs[block] == 1 if block else False
                if best is None or not alone:
                    best = n
        return best


def crossed(items, graph):
    """(the conditional jumps that are no `if` and no loop's end: one that goes out of another half way; and of these, those
    that are one with a jump to a jump: {jump: the block})"""
    leaving, block = [], None                   # the blocks with a jmp at their end; not one of a ?:
    for item in items:
        if is_block(item):
            block = item[1]
        elif leaves(item):
            leaving.append(block)
    at = {item[1]: n for n, item in enumerate(items) if is_block(item)}
    spans = {}

    def tests_only(n, end):
        """from item n to block end there are only more tests: they are one condition with && and ||"""
        while n < end:
            item = items[n]
            if isinstance(item, Node):
                if not (isinstance(items[n + 1], Jump) and items[n + 1].kind in TESTS):
                    return False
            elif not is_block(item) and not (isinstance(item, Jump) and item.kind in TESTS):
                return False
            n += 1
        return True

    ends = {}                                   # block -> the loop that its jump ends
    for item in items:
        if isinstance(item, Jump) and item.kind in TESTS and item.target <= item.at:
            ends[item.at] = item
    whole = set()
    for n, item in enumerate(items):
        if not isinstance(item, Jump) or item.kind not in TESTS:
            continue
        if item.target > item.at:
            spans[item] = 2 * item.at + 1, 2 * item.target
            if tests_only(n + 1, at[item.target]) and (item.target > item.at + 1):
                whole.add(item)
        else:
            spans[item] = 2 * item.target, 2 * item.at + 1
    for n, item in enumerate(items):            # while (a && b): a leaves the loop where b does not go back
        if item in spans and item.target > item.at and item.target - 1 in ends and item not in whole:
            if tests_only(n + 1, items.index(ends[item.target - 1])):
                whole.add(item)
    out, chained = [], {}

    def chain(item):
        """the block with a jmp after which `goto X;` can be the end of the if, or the start of the loop: one whose jmp goes
        to X already, or else the nearest"""
        ahead = item.target > item.at
        alone = not ahead and graph.refs[item.target] == 1 and graph.kind[item.target - 1] == 1
        places = [n for n in leaving if (item.at < n if ahead else n < item.at)]
        for n in sorted(places, key=lambda n: (graph.target[n] != item.target, abs(n - item.at))):
            if alone and n != item.target - 1:      # the goto would come first, and X be moved to it (jumpopt.c:64)
                continue
            a, b = sorted((2 * item.at + 1, 2 * n + 1.5))
            if not any(a < c < b < d or c < a < d < b for c, d in spans.values()):
                return n, (a, b)
        return None

    cross = {}

    def count(item, one):
        """those that cross this jump have one more, or one less"""
        a, b = spans[item]
        for other, (c, d) in spans.items():
            if other in cross and (a < c < b < d and item not in whole and not (other in whole and a % 2 == 0)
                                   or c < a < d < b and other not in whole and not (item in whole and c % 2 == 0)):
                cross[item] += one
                cross[other] += one

    for item in spans:
        cross[item] = 0
        count(item, 1)
    while True:
        worst = max(cross, key=lambda item: (cross[item] > 0 and item.at not in graph.longs, cross[item], item.target > item.at, item.at), default=None)
        if worst is None or not cross[worst]:
            return out, chained
        count(worst, -1)
        del spans[worst], cross[worst]
        found = chain(worst)
        if found:
            chained[worst], spans[worst] = found
            cross[worst] = 0
            count(worst, 1)
        else:
            out.append(worst)


def straight(items, blocks, kinds, inverse, frame):
    """the items as the front end would have made them"""
    last, hidden = len(blocks) - 1, frame["hidden"]
    graph = Graph(blocks, kinds, hidden, frame["back"], frame["marked"])
    silent = graph.silent() - frame["led"]
    kept, round_ = graph.references(frame["ends"])
    gotos, chained = crossed(items, graph)
    tops = {item.target for item in items if isinstance(item, Jump) and item.kind in TESTS and item.target <= item.at}
    for item in items:                          # a loop entered by a jmp to its second statement: no condition goes there
        if (isinstance(item, Jump) and item.kind in TESTS and item.at < item.target != last and item.target in tops
                and graph.kind[item.target - 1] == 1 and graph.target[item.target - 1] == item.target
                and item not in gotos and item not in chained):
            chained[item] = item.target - 1     # but to a goto before it, a jump to a jump (jumpopt.c:148)
    out, waits, block = [], [], None

    def go(target, at, time):
        if target == last:
            return "return", None, time
        jump = Jump(1, target, at)
        jump.time_made = time
        return jump

    def test(kind, item, place):
        jump = Jump(kind, place, item.at)
        jump.time_made = item.time_made
        return jump

    for n, item in enumerate(items):
        if is_block(item):
            block = item[1]
            before = item[1] - 1
            if before >= 0 and graph.target[before] == item[1] and graph.kind[before] == 1 and not (
                    item[1] == last and frame["ends"]):
                item = (*item, True)            # a jmp to the next block: something is between them
        if item in chained:
            out.append(test(item.kind, item, chained[item] + HALF))
            continue
        if item in gotos:
            time = item.time_made
            after = item.at + 1
            if after < last and graph.alone[after] and graph.kind[after] == 1 and after not in silent:
                place = item.at + 1 + HALF      # jcc X; jmp Y: if (!c) goto Y; goto X;
                out.append(test(item.kind, item, place))
                waits.append((item.at + 1, [("label", ("if", place, item.at), time), go(item.target, item.at, time)]))
            else:
                place = item.at + HALF
                out += [test(inverse[item.kind], item, place), go(item.target, item.at, time),
                        ("label", ("if", place, item.at), time)]
            continue
        if leaves(item) and isinstance(items[n - 1], tuple) and items[n - 1][1] in silent:
            out.append(nothing())
            out[-1].time_made = item[2] if isinstance(item, tuple) else item.time_made
        out.append(item)
        if isinstance(item, Jump) and item.kind > 1 and item.target == item.at + 1 and item.at not in hidden:
            out.append(nothing())
            out[-1].time_made = item.time_made
        if leaves(item):
            for wait in [wait for wait in waits if isinstance(items[n - 1], tuple) and items[n - 1][1] == wait[0]]:
                out += wait[1]
                waits.remove(wait)
            ends = [jump for jump, n in chained.items() if n == block]
            for jump in sorted(ends, key=lambda jump: (jump.target < jump.at, -jump.at)):
                kind = "if" if jump.target > jump.at else "do"      # a jump to a jump (jumpopt.c:148)
                time = item[2] if isinstance(item, tuple) else item.time_made
                out += [("label", (kind, block + HALF, jump.at), time), go(jump.target, last, time)]
    if kept or round_:
        host = graph.host(out)
        if host is not None:
            time = out[host][2] if isinstance(out[host], tuple) else out[host].time_made
            dead = []
            for n in kept:
                dead += [nothing(), go(n, last, time)]
                dead[-2].time_made = time
            dead += [go(n, last, time) for n in round_]
            for jump in (one for one in dead if isinstance(one, Jump)):
                jump.dead = True            # it is there for its reference, and is no loop (weights.py)
            out[host + 1:host + 1] = dead
    return out
