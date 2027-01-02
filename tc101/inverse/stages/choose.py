"""TCC's choice of register variables as sums that can be done again, and the search for the variables
that make it come out as the code shows.  undo.py uses it; registers.md says in what order the
answers are tried.  (`path.c:n` is a line of tc101/port/src/codegen.)

A piece is a place, a register or a [bp-n], from where it gets a value to the last use of it.  What is not
visible is how the pieces are variables: which of one place are the same one, in which
block of the C each is declared, and which are declared register.  `Choice` is one answer, `outcome`
what TCC does with it, and `search` goes through the answers from the one that supposes least."""
import heapq

AX, DX, BX, CX, SI, DI = 0, 2, 4, 6, 8, 9
ALL, FIRST_ROUND, BYTES = 0x355, 0x300, 0x55        # ES is only for segments (regvars.c:220)
INDEX = 1 << BX | 1 << SI | 1 << DI                 # REG_MASK_BX_SI_DI
LAST_FIRST = {CX: 1, BX: 2, DX: 3, AX: 4, DI: 5, SI: 6}
REGISTER_COST, SCOPE_COST, VARIABLE_COST = 20, 2, 1
LIMIT = 2500                                        # answers looked at


class Piece:
    """place: ("register", number) or ("frame", bp); lo, hi: the first and the last item it lives in; bp: where a
    parameter was, else 0"""
    def __init__(self, place, lo, hi, byte, bp):
        self.place, self.lo, self.hi, self.byte, self.bp = place, lo, hi, byte, bp
        self.uses = self.index = self.shifts = 0
        self.narrow = False         # it is read as a byte: neither SI nor DI (varuses.c:42)
        self.parameter = bp > 0
        self.memory = False         # it is never in a register: its address is taken, or it is an array
        self.least, self.alone = 1, None        # its bytes, that are seen; the size, "b", "w" or "", if it has no parts
        self.big = False            # of more than 10 bytes
        self.exact = 0              # the bytes it has, when they are known: a far pointer
        self.word = False           # a word of it is written: it is no long and no far pointer
        self.temp = 0               # it is what a switch looks for in a table: the last of the function's block (switch.c:136)


class Variable:
    __slots__ = ("place", "pieces", "scope", "byte", "uses", "index", "shifts", "parameter", "declared", "want", "narrow",
                 "key", "memory", "size", "temp")

    def __init__(self, place, pieces, scope, byte, parameter, declared):
        self.place, self.pieces, self.scope, self.byte = place, pieces, scope, byte
        self.uses = sum(piece.uses for piece in pieces)
        self.index = sum(piece.index for piece in pieces)
        self.shifts = sum(piece.shifts for piece in pieces)
        self.parameter, self.declared = parameter, declared
        self.narrow = any(piece.narrow for piece in pieces)
        self.want = place[1] if place[0] == "register" else None
        self.memory = any(piece.memory for piece in pieces)
        self.temp = pieces[0].temp
        self.size = 2 - byte                    # of what is in memory, what the frame leaves for it: layout says it

    def real(self):
        """the size of the floating variable it is, or None"""
        alone = self.pieces[0].alone
        return alone if alone in ("flt", "dbl", "ldbl") and all(piece.alone == alone for piece in self.pieces) \
            and (self.parameter or self.size == {"flt": 4, "dbl": 8, "ldbl": 10}[alone]) else None

    def plain(self):
        """it can be a char or an int, and no array"""
        alone = self.pieces[0].alone
        return alone is not None and (alone != "w" if self.size == 1 else alone != "b" and self.size < 4)


# ---------------------------------------------------------------- where a block of the C can be
class Regions:
    """an `if` and a loop are whole: a block is around one, inside it, or apart.  forward: (compare, jump, label);
    back: (label, compare, jump)"""
    def __init__(self, count, forward, back, elses, labels):
        self.count, self.forward, self.back, self.elses, self.labels = count, forward, back, elses, labels
        self.grown = {}             # what grow() has given
        self.cut = {}               # from where a block starts -> the ends it cannot have, as bits

    def grow(self, lo, hi):
        """the least block that has all of lo..hi"""
        out = self.grown.get((lo, hi))
        if out is None:
            out = self.grown[lo, hi] = self.around(lo, hi)
        return out

    def around(self, lo, hi):
        while not self.whole(lo, hi):
            before = lo, hi
            for compare, jump, label in self.forward:
                if not (hi < compare or lo > label or lo > jump and hi < label):
                    lo, hi = min(lo, compare), max(hi, label)
            for label, compare, jump in self.back:
                if not (hi < label or lo > jump or lo > label and hi < compare):
                    lo, hi = min(lo, label), max(hi, jump)
            if (lo, hi) == before:              # jumps that no C has: all of it
                return 0, max(self.count - 1, 0)
        return lo, hi

    def whole(self, lo, hi):
        """lo..hi cuts nothing: it can be a block"""
        return not self.no_end(lo) >> hi & 1

    def no_end(self, lo):
        cut = self.cut.get(lo)
        if cut is None:
            cut, after = 0, 1 << self.count + 1
            for compare, jump, label in self.forward:
                if lo <= compare:
                    cut |= (1 << label) - (1 << compare)
                elif lo <= jump:
                    cut = after - 1
                elif lo <= label:
                    cut |= after - (1 << label)
            for label, compare, jump in self.back:
                if lo <= label:
                    cut |= (1 << jump) - (1 << label)
                elif lo <= jump:
                    cut |= after - (1 << compare)
            self.cut[lo] = cut
        return cut

    def insides(self, lo, hi):
        """the bodies of the ifs, elses and loops that lo..hi is in"""
        bodies = [(jump + 1, label - 1) for _, jump, label in self.forward]
        bodies += [(label + 1, compare - 1) for label, compare, _ in self.back] + self.elses
        for start, end in bodies:
            while start <= end and not self.whole(start, end):
                if start in self.labels:
                    start += 1                  # an if that ends where this starts, or a loop that starts after it
                elif end in self.labels:
                    end -= 1
                else:
                    break
            else:
                if start <= lo and hi <= end:
                    yield start, end

    def widest(self, lo, hi, taken):
        """the largest block around lo..hi without the items of taken, to the right first"""
        end = min((n for n in taken if n > hi), default=self.count) - 1
        while end > hi and not self.whole(lo, end):
            end -= 1
        hi = max(hi, end)
        start = max((n for n in taken if n < lo), default=-1) + 1
        while start < lo and not self.whole(start, hi):
            start += 1
        return min(start, lo), hi


# ---------------------------------------------------------------- what TCC does with an answer
class Scope:
    def __init__(self, span):
        self.span, self.parent, self.children, self.used, self.variables = span, None, [], 0, []

    def inside(self):
        for child in self.children:
            yield child
            yield from child.inside()


def tree_of(spans, root):
    """the scopes, or None when two cross"""
    scopes, stack = {root: Scope(root)}, []
    top = scopes[root]
    for span in sorted(spans - {root}, key=lambda s: (s[0], -s[1])):
        scope = scopes[span] = Scope(span)
        while stack and stack[-1].span[1] < span[0]:
            stack.pop()
        if stack and stack[-1].span[1] < span[1]:
            return None
        scope.parent = stack[-1] if stack else top
        scope.parent.children.append(scope)
        stack.append(scope)
    return scopes


def score(variable, mask):
    """REGISTER_VARIABLE_SCORE (regvars.c:194): (what it is worth, the register it would get)"""
    if variable.memory:
        return 0, None
    if variable.narrow:
        mask &= BYTES
    if not mask:
        return 0, None
    if variable.byte:
        if not mask & BYTES:
            return 0, None
        if variable.shifts and mask & 1 << CX:
            mask = 1 << CX
    elif variable.index and mask & INDEX:
        mask &= INDEX
    register = (mask & -mask).bit_length() - 1
    total = variable.uses + (0x8000 if variable.declared else 0)
    if 1 << register & INDEX:
        total += variable.index
    if register == CX:
        total += variable.shifts
    return max(0, total - (2 if variable.parameter else 1)), register


def in_turn(scope):
    """the variables as FIND_BEST_REGISTER_VARIABLE (regvars.c:157) sees them: the scope's own, then those of its inner
    ones from the last to the first"""
    yield from scope.variables
    for child in reversed(scope.children):
        yield from in_turn(child)


def give(choice, mask):
    """ASSIGN_REGISTER_VARIABLES (regvars.c:67)"""
    given = choice.given
    waiting = [variable for variable in in_turn(choice.scopes[choice.problem.root]) if variable not in given and not variable.memory]
    while True:
        most, variable, still = 1, None, []         # among equals the last one seen
        for one in waiting:
            worth, its = score(one, mask & ~one.scope.used)
            if its is not None:                     # else there is none for it any more
                still.append(one)
                if worth >= most:
                    most, variable, register = worth, one, its
        if variable is None:
            return
        waiting = [one for one in still if one is not variable]
        if register != variable.want and choice.first is None:
            choice.first = choice.robbed(variable, register)
        given[variable] = register
        scope = variable.scope
        for inner in scope.inside():
            inner.used |= 1 << register
        while scope:
            scope.used |= 1 << register
            scope = scope.parent


def places(scope, amount, out, big=False):
    """ASSIGN_LOCAL_OFFSETS (frame.c:68).  The size of an object is not known: it is what makes its place right"""
    for variable in scope.variables:
        if not variable.parameter and variable.uses and variable.want is None and variable.pieces[0].big == big:
            if variable.memory:
                size = down(amount, variable.place[1], variable.pieces)
                if size is None or (size > 10) != big:
                    out[variable] = None
                    continue
                variable.size = size
                amount -= size
            else:
                amount -= 1 if variable.byte else 2
                if not variable.byte:
                    amount &= ~1
            out[variable] = amount
    lowest = amount
    for child in scope.children:
        lowest = min(lowest, places(child, amount, out, big))
    return lowest


def down(amount, base, pieces):
    """the bytes of an object that goes from amount down to base; all but a char start at an even place"""
    size = amount - base
    if any(piece.exact not in (0, (amount & ~1) - base) for piece in pieces) or size < max(piece.least for piece in pieces) or base & 1 and (size > 1 or pieces[0].alone in (None, "w")):
        return None
    return size


class Choice:
    """one answer: the block of each piece, and the variables declared register: none, or those it needs"""
    def __init__(self, problem, spans, registers=False):
        self.problem, self.spans, self.rounds = problem, spans, 1
        self.scopes = tree_of(set(spans), problem.root)
        if self.scopes is None:
            self.wrong = None
            return
        self.wrong = self.build() + self.layout()
        while True:
            for scope in self.scopes.values():
                scope.used = 0
            self.given, self.first = {}, None
            give(self, FIRST_ROUND)
            self.claim()
            give(self, ALL)
            astray = sum(self.given.get(variable) != variable.want for variable in self.variables)
            if registers and not self.first:
                self.first = next((v for v in self.variables if v.want is not None and v not in self.given), None)
            if not registers or not self.first or self.first.declared or self.first.temp or self.wrong:
                break
            self.rounds += 1
            self.first.declared = True              # who should have had the first register that went astray
        # a value was in SI or DI there: no variable had it
        astray += sum(v.want >= SI and self.problem.taken(*v.scope.span) >> v.want & 1 for v in self.given if v.want is not None)
        self.wrong += astray
        self.excess = sum(min(v.uses, 20) for v in self.variables if v.want is None and v in self.given) / 4

    def build(self):
        """the variables, and how many cannot be so"""
        problem, groups = self.problem, {}
        for piece, span in zip(problem.pieces, self.spans):
            groups.setdefault((piece.place, span, piece.temp), []).append(piece)
        self.variables, wrong, taken = [], 0, {}
        for (place, span, _), pieces in groups.items():
            bytes_ = {piece.byte for piece in pieces} - {None}
            if len(bytes_) > 1:
                wrong += 1                          # two types: they are two variables
            if any(piece.word for piece in pieces) and any(piece.exact == 4 for piece in pieces):
                wrong += 1
            for other in taken.get(place, ()):      # two of one register are never in a block and one inside it
                if not (other[1] < span[0] or span[1] < other[0]):
                    wrong += 1
            taken.setdefault(place, []).append(span)
            variable = Variable(place, pieces, self.scopes[span], bytes_ != {False}, any(p.parameter for p in pieces), False)
            variable.scope.variables.append(variable)
            self.variables.append(variable)
        for scope in self.scopes.values():
            scope.variables.sort(key=in_table)
        return wrong

    def layout(self):
        """how many locals would be in another place of the frame"""
        at = {}
        lowest = places(self.scopes[self.problem.root], 0, at)
        if self.problem.big:                    # what has more than 10 bytes goes after all the rest (cgdriver.c:60)
            start = -(-lowest + 1 & ~1)
            lowest = min(start, places(self.scopes[self.problem.root], start, at, True))
        self.misplaced = [variable for variable in at if at[variable] != variable.place[1]]
        return len(self.misplaced) or int(-lowest + 1 & ~1 != self.problem.size)

    def claim(self):
        """what the expressions of each scope take (CLAIM_REGISTERS, regalloc.c:81)"""
        def walk(scope):
            used, at = 0, scope.span[0]
            for child in scope.children:
                used |= self.problem.taken(at, child.span[0] - 1) | walk(child)
                at = child.span[1] + 1
            used |= self.problem.taken(at, scope.span[1])
            scope.used |= used
            return used
        walk(self.scopes[self.problem.root])

    def robbed(self, thief, register):
        """the variable that should have that register where the thief lives"""
        a, b = thief.scope.span
        return next((v for v in self.variables if v.want == register and v not in self.given and v is not thief
                     and not (v.scope.span[1] < a or b < v.scope.span[0])), None)

    @property
    def cost(self):
        return (SCOPE_COST * (len(self.scopes) - 1) + VARIABLE_COST * len(self.variables)
                + REGISTER_COST * sum(v.declared for v in self.variables))


def in_table(variable):
    """the order that needs nothing: parameters, what is in the frame from the top down, and then the register
    ones, the first to be chosen last (among equals the last wins, regvars.c:169)"""
    kind, number = variable.place
    if variable.temp:
        return 3, variable.temp
    if variable.parameter:
        return 0, max(piece.bp for piece in variable.pieces)
    return (1, -number) if kind == "frame" else (2, LAST_FIRST[number])


class Problem:
    """pieces; regions; claims: for each item the registers its expressions take; size: of the locals"""
    def __init__(self, pieces, regions, claims, size):
        self.pieces, self.regions, self.claims, self.size = pieces, regions, claims, size
        self.root = 0, max(regions.count - 1, 0)
        self.masks = {}             # what taken() has given
        above = 0
        for piece in sorted((p for p in pieces if p.place[0] == "frame" and not p.parameter), key=lambda p: -p.place[1]):
            piece.big = piece.memory and not piece.temp and max(above - piece.place[1], piece.least) > 10
            above = piece.place[1]
        self.big = any(piece.big for piece in pieces)
        self.alone = []             # for each piece: blocks only for it, of several kinds
        self.options = [self.blocks_of(piece) for piece in pieces]
        self.kinds = max(map(len, self.alone), default=0)
        self.places = {}
        for number, piece in enumerate(pieces):
            if not piece.parameter and not piece.temp:
                self.places.setdefault(piece.place, []).append(number)

    def taken(self, lo, hi):
        out = self.masks.get((lo, hi))
        if out is None:
            out = 0
            for item in range(lo, hi + 1):
                out |= self.claims[item]
            self.masks[lo, hi] = out
        return out

    def wide(self, blocks, inner):
        """the blocks as large as they can be, one after the other, without the registers their pieces are in"""
        out = []
        for number, (lo, hi) in enumerate(blocks):
            mask = 0
            for n in inner:
                piece = self.pieces[n]
                if lo <= piece.lo and piece.hi <= hi and piece.place[0] == "register" and piece.place[1] < SI:
                    mask |= 1 << piece.place[1]
            others = {n for n, claim in enumerate(self.claims) if claim & mask}
            others |= set(range(0, out[-1][1] + 1)) if out else set()
            if number + 1 < len(blocks):
                others |= set(range(blocks[number + 1][0], self.regions.count))
            out.append(self.regions.widest(lo, hi, others))
        return out

    def enough(self, piece, least, taken):
        """the least blocks where every register before the piece's is taken: it got the first one free"""
        before = (1 << piece.place[1]) - 1 & BYTES
        if piece.index and not piece.byte:
            before &= INDEX
        out, end = [], min((n for n in taken if n >= least[1]), default=self.regions.count)
        bits, sure = [1 << n for n in range(before.bit_length()) if before >> n & 1], {}
        for lo in range(self.regions.count - 1, -1, -1):
            for bit in bits:
                if self.claims[lo] & bit:
                    sure[bit] = lo                  # where it is taken for the first time from here
            if lo > least[0]:
                continue
            if lo in taken:
                break
            if len(sure) == len(bits):
                hi = max(least[1], *sure.values()) if sure else least[1]
                free = ~self.regions.no_end(lo) >> hi
                hi += (free & -free).bit_length() - 1
                if hi < end:
                    out.append((lo, hi))
                    end = hi
        return out

    def blocks_of(self, piece):
        """the blocks a piece may be declared in"""
        if piece.parameter or piece.temp:
            self.alone.append([self.root])
            return [self.root]
        least = self.regions.grow(piece.lo, piece.hi)
        found = [self.root]
        found += self.regions.insides(*least)
        found.sort(key=lambda span: span[0] - span[1])
        others = {item for other in self.pieces if other.place == piece.place and other is not piece
                  for item in range(other.lo, other.hi + 1)}
        alone = [least, found[-1], self.regions.widest(*least, others)]
        found.append(alone[-1])
        bit = 1 << piece.place[1] if piece.place[0] == "register" else 0
        taken = {n for n, mask in enumerate(self.claims) if mask & bit}
        if bit and taken and piece.place[1] >= SI:
            alone.append(self.regions.widest(*least, others | taken))
            found.append(alone[-1])
        elif bit and piece.place[1] < SI:
            found.append(self.regions.widest(*least, others | taken))
            found += self.enough(piece, least, taken)
            lo, hi = piece.lo, piece.hi             # with others of the register, while nothing else takes it
            for other in sorted((p for p in self.pieces if p.place == piece.place), key=lambda p: abs(p.lo - piece.lo)):
                both = self.regions.grow(min(lo, other.lo), max(hi, other.hi))
                if other is not piece and not any(both[0] <= n <= both[1] for n in taken):
                    lo, hi = both
                    found += [both, self.regions.widest(*both, taken), *self.enough(piece, both, taken)]
            alone += [found[-1], alone[2]]
            alone[2] = self.regions.widest(*least, others | taken)
        self.alone.append(alone)
        for other in self.pieces:                   # with another one
            if other is not piece and not other.parameter and not other.temp:
                both = self.regions.grow(min(piece.lo, other.lo), max(piece.hi, other.hi))
                found.append(both)
        found.append(least)
        return list(dict.fromkeys(found))


KEPT = 8                                            # answers kept of each part of the frame


def layers(problem):
    """the blocks that the frame allows: each place starts where the blocks around it end (ASSIGN_LOCAL_OFFSETS,
    frame.c:68), so [bp-4] is next to the [bp-2] that is around it.  Gives {piece: block} for the frame's pieces"""
    pieces, grow, known = problem.pieces, problem.regions.grow, {}

    def some(answers):
        """the cheapest and those with most blocks"""
        answers = sorted(answers, key=lambda a: a[0])
        if len(answers) <= KEPT:
            return answers
        rest = sorted(answers[KEPT // 2:], key=lambda a: -len(set(a[1].values())))
        return answers[:KEPT // 2] + rest[:KEPT // 2]

    def temps(amount):
        """where the variables of switches end, that come after the function's own"""
        for piece in sorted((p for p in pieces if p.temp and p.place[0] == "frame"), key=lambda p: p.temp):
            amount = (amount & ~1) - max(piece.exact, 2)
            if amount != piece.place[1]:
                return None
        return amount

    def scope(numbers, block, amount, least):
        """the first places of these are the block's own, and the rest go into blocks inside it"""
        key = numbers, block, amount, least
        if key in known:
            return known[key]
        found, own = [], {}
        groups = {}
        for n in numbers:
            groups.setdefault(pieces[n].place[1], []).append(n)
        order = sorted(groups, reverse=True)
        for count in range(len(order) + 1):
            if count:
                group = groups[order[count - 1]]
                kinds = {pieces[n].byte for n in group} - {None}
                if any(pieces[n].memory for n in group):
                    if down(amount, order[count - 1], [pieces[n] for n in group]) is None:
                        break
                    amount, kinds = order[count - 1], ()
                else:
                    amount = amount - 1 if kinds != {False} else amount - 2 & ~1
                if len(kinds) > 1 or amount != order[count - 1]:
                    break
                own.update(dict.fromkeys(group, block))
            if count >= least:
                below = temps(amount) if block == problem.root else amount
                if below is None:
                    continue
                for cost, spans in inside(tuple(n for n in numbers if n not in own), below):
                    found.append((cost + VARIABLE_COST * count, {**own, **spans}))
        known[key] = some(found)
        return known[key]

    def inside(numbers, amount):
        """these pieces in blocks one after the other"""
        apart = []
        for n in sorted(numbers, key=lambda n: pieces[n].lo):
            lo, hi = grow(pieces[n].lo, pieces[n].hi)
            group = [n]
            while apart and lo <= apart[-1][1]:
                before = apart.pop()
                lo, hi = grow(min(lo, before[0]), max(hi, before[1]))
                group += before[2]
            apart.append((lo, hi, group))
        found = [[(0, {})]]
        for end in range(1, len(apart) + 1):
            here = []
            for start in range(end - 1, max(-1, end - 7), -1):
                block = grow(apart[start][0], apart[end - 1][1])
                if start and block[0] <= apart[start - 1][1] or end < len(apart) and block[1] >= apart[end][0]:
                    continue
                group = tuple(sorted(n for part in apart[start:end] for n in part[2]))
                for cost, spans in scope(group, block, amount, 1):
                    here += [(cost + before + SCOPE_COST, {**others, **spans}) for before, others in found[start]]
            found.append(some(here))
        return found[-1]

    numbers = tuple(n for n, piece in enumerate(pieces) if piece.place[0] == "frame" and not piece.parameter and not piece.big
                    and not piece.temp)
    return [{**spans, **{n: problem.root for n, piece in enumerate(pieces) if piece.big or piece.temp}}
            for _, spans in scope(numbers, problem.root, 0, 0)]


def starts(problem):
    """first what needs no thought, and then what the frame allows with the registers' pieces in every way"""
    yield from plain_starts(problem)
    root, pieces, regions = problem.root, problem.pieces, problem.regions
    rest = [n for n, piece in enumerate(pieces) if piece.place[0] == "register" and not piece.parameter and not piece.temp]
    for spans in layers(problem):
        blocks = sorted({root, *spans.values()}, key=lambda span: span[1] - span[0])
        for own in ((SI, DI), (SI,), (DI,), ()):
            for kind in range(5):
                new = [root] * len(pieces)
                for n, span in spans.items():
                    new[n] = span
                for n in rest:
                    if pieces[n].place[1] not in own:
                        around = next(b for b in blocks if b[0] <= pieces[n].lo and pieces[n].hi <= b[1])
                        alone = problem.alone[n]
                        new[n] = around if kind == 0 or kind == 4 and pieces[n].place[1] >= SI else (
                            alone[min(kind, len(alone)) - 1])
                yield tuple(new)


def plain_starts(problem):
    """where the search starts: all in the function's block; and some places its own, the first of the frame and SI or
    DI or both, and the rest in one block for all that touch each other: the least, the body it is in or the widest"""
    root, pieces, regions = problem.root, problem.pieces, problem.regions
    yield (root,) * len(pieces)
    frame = sorted({place for place in problem.places if place[0] == "frame"}, reverse=True)
    seen = set()
    for count in range(len(frame), -1, -1):
        for registers in ((SI, DI), (SI,), (DI,), ()):
            own = {*frame[:count], *(("register", number) for number in registers)} & set(problem.places)
            if own in seen:
                continue
            seen.add(frozenset(own))
            inner = [n for place, numbers in problem.places.items() if place not in own for n in numbers]
            blocks = []
            for n in sorted(inner, key=lambda n: pieces[n].lo):
                lo, hi = regions.grow(pieces[n].lo, pieces[n].hi)
                while blocks and lo <= blocks[-1][1]:
                    before = blocks.pop()
                    lo, hi = regions.grow(min(lo, before[0]), max(hi, before[1]))
                blocks.append((lo, hi))
            bodies = [min(regions.insides(*block), key=lambda s: s[1] - s[0], default=block) for block in blocks]
            for kind in (blocks, bodies, problem.wide(blocks, inner)):
                spans = [root] * len(pieces)
                for n in inner:
                    spans[n] = next(span for span in kind if span[0] <= pieces[n].lo and pieces[n].hi <= span[1])
                yield tuple(spans)


def search(problem, registers=False, left=None):
    """an answer that comes out right, made as simple as it goes; None when there is none.
    left: a list with the pieces that may be placed yet, in this search and those after it"""
    left = left or [LIMIT * len(problem.pieces)]
    problem.near = None                             # the answer with least wrong
    seen, turn, heap = set(), 0, []

    def look(options):
        nonlocal turn
        found = None
        for spans in options:
            if spans in seen:
                continue
            seen.add(spans)
            choice = Choice(problem, spans, registers)
            left[0] -= len(spans) * choice.rounds
            if left[0] < 0:
                break
            if choice.wrong is None:
                continue
            if problem.near is None or choice.wrong < problem.near.wrong:
                problem.near = choice
            if choice.wrong == 0 and (found is None or choice.cost < found.cost):
                found = choice
                if choice.cost == len(choice.variables):
                    break
            turn += 1
            heapq.heappush(heap, (choice.cost + 6 * choice.wrong + choice.excess, turn, choice))
        return found

    found = look(starts(problem))
    while not found and heap and len(seen) < LIMIT and left[0] >= 0:
        found = look(neighbours(problem, heapq.heappop(heap)[2]))
    return found and simpler(problem, found, registers)


def simpler(problem, found, registers):
    """without the blocks it can do without"""
    while True:
        better = None
        for scope in found.scopes.values():
            if scope.parent:
                spans = tuple(scope.parent.span if span == scope.span else span for span in found.spans)
                choice = Choice(problem, spans, registers)
                if choice.wrong == 0 and choice.cost < (better or found).cost:
                    better = choice
        if not better:
            return found
        found = better


def neighbours(problem, now):
    """one piece in another block, alone or with all that fits there and was with it"""
    spans = now.spans
    for number, piece in enumerate(problem.pieces):
        if piece.parameter or piece.temp:
            continue
        options = problem.options[number] + [s for s in now.scopes if s[0] <= piece.lo and piece.hi <= s[1]]
        for span in dict.fromkeys(options):
            if span != spans[number]:
                yield spans[:number] + (span,) + spans[number + 1:]
                same = {n for n, other in enumerate(problem.pieces) if spans[n] == spans[number]
                        and not other.parameter and not other.temp and span[0] <= other.lo and other.hi <= span[1]}
                if len(same) > 1:
                    yield tuple(span if n in same else s for n, s in enumerate(spans))
    for numbers in problem.places.values():         # all of a place at once, each in a block of its own
        if len(numbers) > 1:
            for kind in range(problem.kinds):
                new = list(spans)
                for n in numbers:
                    new[n] = problem.alone[n][min(kind, len(problem.alone[n]) - 1)]
                yield tuple(new)
