"""The other ways to read a function, one place at a time.

undo.py reads the instructions in the plainest way.  In a long function that is right nearly everywhere and wrong in a
place or two, and to try each other way for all of the function does not come to an end.  Where it is wrong is known:

  an instruction that fits nothing        the block where the reader stopped
  no choice of variables                  the variables that are left over in the choice that comes nearest
  TCC gives other code                    the lines that differ, the numbers of the frame apart

So only what was decided there is changed (`moves`), and what was read before that place stays.  Of all that has been
tried the reading with least wrong goes on first."""
import difflib
import heapq
import itertools
import re

MOST = 6                                            # blocks looked at around a place
PATIENCE = 60                                       # ways looked at after the last that was better


class Way:
    """what is decided and could be otherwise.  count: the parameters in registers; plan: at an instruction where some
    register had to be a variable's, which one, if not the first; forced: registers that are one's all the same, or are not
    where a move said so (Reader.assignments); and the
    blocks where x += e is a value, where a statement is the left side of a comma, where the order of two operands says
    nothing; and the instructions with a value that the statement before them belongs to"""
    __slots__ = ("count", "plan", "forced", "valued", "commas", "loose", "pulled")

    def __init__(self, count, plan=(), forced=(), valued=(), commas=(), loose=(), pulled=()):
        self.count, self.plan, self.forced = count, dict(plan), frozenset(forced)
        self.valued, self.commas, self.loose, self.pulled = map(frozenset, (valued, commas, loose, pulled))

    def key(self):
        return self.count, frozenset(self.plan.items()), self.forced, self.valued, self.commas, self.loose, self.pulled

    def but(self, **more):
        out = Way(self.count, self.plan, self.forced, self.valued, self.commas, self.loose, self.pulled)
        for name, value in more.items():
            setattr(out, name, value if name == "plan" else frozenset(value))
        return out

    def size(self):
        return len(self.plan) + sum(map(len, (self.forced, self.valued, self.commas, self.loose, self.pulled)))


class Reading:
    """a way, and what came of it"""
    def __init__(self, source, way, reader, function=None, stopped=None):
        self.source, self.way, self.reader, self.function = source, way, reader, function
        self.stopped = stopped                      # the block where the reader stopped
        self.choice = self.near = self.got = None
        self.places = []                            # the blocks that are wrong, those that say most first
        self.wrong = 0


def moves(reading, places, lines=()):
    """the ways that differ in one of these blocks: (the block, the way).  First what the code there says: a move that the
    allocator had no need of is an assignment, and so is one that TCC did not make again (lines)"""
    way, reader = reading.way, reading.reader
    turns, moved = {}, {}
    for turn in reader.turns:
        for b in {turn.block, turn.webs[0][0]}:
            turns.setdefault(b, []).append(turn)
    for web in reader.assignments():
        moved.setdefault(web[0], []).append((web, web[:2] in lines))
    for web, line in dict.fromkeys(reader.moved()):
        moved.setdefault(line[0], []).append((web, line in lines or reader.odd(*line)))
    for rank in range(3):
        if rank == 1 and len(places) > 1 and not way.commas.issuperset(places):     # a condition may have several
            yield places[0], way.but(commas=way.commas | set(places))
        for b in places:
            for web, first in moved.get(b, ()):
                if rank == (0 if first else 2):
                    yield b, way.but(forced=way.forced ^ {web})
            if rank == 0:
                for turn in turns.get(b, ()):
                    if turn.order and turn.webs[0][:2] not in way.pulled:
                        yield b, way.but(pulled=way.pulled | {turn.webs[0][:2]})
            elif rank == 1:
                for turn in turns.get(b, ()):
                    now = way.plan.get(turn.key, 0)
                    for other in range(len(turn.webs)):
                        if other != now:
                            yield b, way.but(plan={**way.plan, turn.key: other})
                if b not in way.commas:
                    yield b, way.but(commas=way.commas | {b})
            else:
                for name in ("valued", "loose"):
                    if b not in getattr(way, name):
                        yield b, way.but(**{name: getattr(way, name) | {b}})


def around(b, count):
    """a block and those beside it"""
    return [n for n in (b, b - 1, b + 1, b - 2) if 0 <= n < count]


def shape(text):
    """the lines of a listing without what changes everywhere when one variable more is in the frame"""
    out = []
    for line in text.splitlines():
        line = re.sub(r"^(  (?:j\w+|loop\w*)) \d+$", r"\1", line)
        if line.startswith("frame"):
            line = line.replace(" made=1", "")              # undo.asked_for
        out.append("block" if line.startswith("block") else re.sub(r"\[bp-\d+\]", "[bp-]", line))
    return out


def differ(wanted, got):
    """the lines of a listing that another one has not, in parts: [(first, last)]"""
    a, b = ([(n, line) for n, line in enumerate(shape(text)) if line[:3] != "  ;"] for text in (wanted, got))   # (tails.py, loads.py)
    at, a, b = [n for n, _ in a], [line for _, line in a], [line for _, line in b]
    at.append(at[-1] + 1)
    return [(at[i], max(at[j], at[i] + 1)) for kind, i, j, _, _ in difflib.SequenceMatcher(None, a, b, False).get_opcodes() if kind != "equal"]


class Repairs:
    """`run` gives the readings to ask TCC about; who asks leaves in each `got`, the listing of what TCC made of it, if that is
    known.  Each has a `source` that reads another way (undo.Readings)"""
    def __init__(self, wanted):
        self.wanted = wanted
        self.seen, self.heap, self.turn = set(), [], itertools.count()

    def lines_of(self, first, last, lines):
        """where the lines of a part are: (block, instruction)"""
        out = [lines[n] for n in range(first, last) if n in lines]
        if not out:                                 # the line that is there no longer: the one beside it
            out = [lines[n] for n in sorted(lines, key=lambda n: min(abs(n - first), abs(n - last)))[:1]]
        return out

    def look(self, way, parent):
        """a reading of the way, with what is wrong in it; None when it is another one again"""
        source = parent.source
        if (source, way.key()) in self.seen:
            return None
        self.seen.add((source, way.key()))
        reading = source.read(way, parent)
        if reading is not None:
            if reading.function:
                source.choose(reading)
            self.judge(reading)
        return reading

    def judge(self, reading):
        """how much is wrong, and where"""
        count = len(reading.source.blocks)
        if reading.stopped is not None:
            reading.wrong = 1000 + 100 * (count - reading.stopped) / count
            before = sorted({turn.block for turn in reading.reader.turns if turn.block <= reading.stopped}, reverse=True)
            reading.places = list(dict.fromkeys([*around(reading.stopped, count), *before]))[:MOST]
        elif reading.choice is None:
            near = reading.near
            reading.wrong = 100 + (near.wrong if near else 100)
            reading.places = reading.function.places_of(near)[:2 * MOST] if near else []

    def push(self, reading):
        heapq.heappush(self.heap, (reading.wrong + reading.way.size() / 2, next(self.turn), reading, moves(reading, reading.places)))

    def run(self, starts):
        """the readings with a choice, to be asked about, as they come"""
        for reading in starts:
            self.seen.add((reading.source, reading.way.key()))
            if reading.choice is None:
                self.judge(reading)
                self.push(reading)
        for reading in starts:
            if reading.choice is not None:
                yield from self.ask(reading)
        stale, least = 0, min((one[0] for one in self.heap), default=0)
        while self.heap and stale < PATIENCE:
            badness, _, reading, others = heapq.heappop(self.heap)
            _, way = next(others, (None, None))
            if way is None or reading.source.over():
                continue
            heapq.heappush(self.heap, (badness + 0.25, next(self.turn), reading, others))
            found = self.look(way, reading)
            stale += 1
            yield None
            if found is None:
                continue
            if found.wrong < least:
                stale, least = 0, found.wrong
            if found.choice is not None:
                yield from self.ask(found)
            elif found.wrong < reading.wrong + 2:
                self.push(found)

    def ask(self, reading, most=12):
        """TCC is asked; where its code differs the reading is changed, in all those places at once, and TCC asked again.
        most: how often, when other readings are waiting"""
        start, tried, on = reading.way, {}, {}      # the place -> the changes that are left, and the one that is made
        while not reading.source.over():
            if reading.got is None:
                if not most:
                    return
                most -= 1
                yield reading
            if reading.got is None:
                return
            parts = differ(self.wanted, reading.got)
            parts = [part for part in parts if part[0] > 1] or parts        # the first line is the frame's
            if not parts:
                return
            wrong = {}                              # the first block of a part -> its lines
            for part in parts:
                lines = self.lines_of(*part, reading.source.lines)
                if lines:
                    wrong.setdefault(lines[0][0], []).extend(lines)
            if len(wrong) > MOST:
                return
            now, changed = reading, False
            for first in wrong:                     # it was of no use there
                on.pop(first, None)
            for first, lines in wrong.items():
                if first not in tried:
                    blocks = [b for b, _ in lines]
                    places = list(dict.fromkeys([*blocks, *(n for b in blocks for n in around(b, len(reading.source.blocks)))]))
                    ways = itertools.islice(moves(reading, places, lines), 40)
                    tried[first] = [one for one in (change(reading.way, way) for _, way in ways) if one]
                while tried[first] and not reading.source.over():
                    one, way = tried[first].pop(0), start
                    for other in [*on.values(), one]:
                        way = with_change(way, other)
                    found = self.look(way, now)
                    if found is not None and found.choice is not None:
                        on[first] = one
                        now, changed = found, True
                        break
            if not changed:
                return
            reading = now


def change(base, way):
    """what is in one way and not in the other: (name, value)"""
    if way.plan != base.plan:
        return "plan", next((key, value) for key, value in way.plan.items() if base.plan.get(key, 0) != value)
    for name in ("forced", "valued", "commas", "loose", "pulled"):
        more = getattr(way, name) ^ getattr(base, name)
        if more:
            return name, more
    return None


def with_change(way, one):
    name, value = one
    if name == "plan":
        return way.but(plan={**way.plan, value[0]: value[1]})
    return way.but(**{name: getattr(way, name) ^ value})
