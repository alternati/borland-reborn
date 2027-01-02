"""From an object file with several functions and their data to one C file that TCC compiles into the same object.

    python3 wholefile.py -ms [-O] [-N] [-G] [-Z] [-k-] [-f87] T.OBJ      (or -mm, -mc, -ml, and -f287) the C goes to stdout

It ends with 0 only when TCC makes the same object of that C: the code, the data, the publics, the externals and the fixups.
An external that the object names and no fixup uses can be missing, and stderr names it: -O leaves it behind with no code.  Not so
__turboFloat, which has printf and scanf linked with their floating point.  No file takes more than five minutes.
If not, stderr says why, and the C is what there is of it.

How: decomp.py does each function by itself, from the text that fromcode.py writes for a function of several, and the C it gives is
taken to pieces here, with the names of the file.  A function that it does not do is asked of tools/decompile.py.  tools/whole.py
puts them together: one type for each variable, one prototype for each function, the data with its values, the strings in their
order.  If that is not the same object there are other ways (WholeFile).  stderr says which of the two did each function.
tools/ needs iced-x86; when this python has none, the one of the repository's .venv runs it."""
import contextlib
import os
import re
import signal
import sys
import threading
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent / "tools")]
import decomp
import fromcode
import states
import undo

WORDS = {"auto", "break", "case", "char", "continue", "default", "do", "else", "far", "for", "goto", "if", "int", "long", "near",
         "register", "return", "signed", "sizeof", "static", "struct", "switch", "unsigned", "void", "while"}
NAME = re.compile(r"(?<![\w.'])(?<!->)[A-Za-z_]\w*")


class NoType(Exception):
    """a declaration of decomp.py that is not known here"""


class Result:
    """what tools/whole.py wants of a function, as its decompile.py gives it"""
    def __init__(self, verdict, text="", parts=None, why=()):
        self.verdict, self.text, self.parts, self.why = verdict, text, parts, list(why)
        self.score, self.names, self.compiles = 0, {}, 0


# ---- the symbols of a function


class Places:
    """what the addresses in the code are of: an external, a function, a string, or a place of the data"""
    def __init__(self, ob):
        self.ob, self.segments = ob, list(ob.obj.segments)
        self.data = bytes(ob.obj.segments.get(ob.home, b""))
        # {the place of a number that the 8087 reads: its size}: TCC puts its constants among the strings, as it reads them
        self.numbers = self.numbers_of(ob.home)
        self.users = {}                         # {an offset of the data: the functions that name it, by their order}
        order = list(ob.funcs.values())
        for segment, fixups in ob.obj.fixups.items():
            for fix in fixups:
                if fix.target[0] in "SG" and fix.target[1] == ob.home and fix.loc != "s" and fix.target[2] < len(self.data):
                    self.users.setdefault(fix.target[2], []).extend(
                        n for n, function in enumerate(order) if function.seg == segment and function.start <= fix.off < function.end)
        self.strings_at(self.pools()[0])

    def numbers_of(self, segment):
        return {place: max(sizes) for place, how in self.ob.refs(segment).items() for sizes in [[one for one in how if isinstance(one, int)]] if sizes}

    def pools(self):
        """the places where the strings may begin, the likely one first.  TCC leaves them behind all the variables, one after another
        as it reads them: a text with more zeros behind it is an array, and so is one that a later function uses"""
        begin = self.ob.pool(self.ob.home) if self.data else 0
        places = [place for place in sorted(self.users) if place >= begin]
        for place, after in zip(places, [*places[1:], len(self.data)]):
            if b"\0\0" in self.data[place + self.numbers.get(place, 0):after]:
                begin = after
        for place, after in zip(places, places[1:]):
            if self.users[place] and self.users[after] and min(self.users[place]) > max(self.users[after]):
                begin = max(begin, after)
        pools, low = [begin, *[place for place in places if place > begin], *([len(self.data)] if begin < len(self.data) else [])], self.lowest()
        if low < begin:                         # the likely one when there are constants there, and if not the second
            pools.insert(0 if any(low <= place for place in self.numbers) else 1, low)
        return pools

    def constants(self, begin):
        """{place: size} of the numbers that can be constants when the strings begin there"""
        return {place: size for place, size in sorted(self.numbers.items()) if place >= begin and not self.ob._no_constant(place, size)}

    def lowest(self):
        """the first place from which on there are only strings and constants, those of the code that -O took away too: nothing names them, and
        a string ends with a 0, which a constant does not"""
        low = len(self.data)
        for place in sorted(self.users, reverse=True):
            size = self.numbers.get(place, 0)
            texts = self.data[place + size:low].split(b"\0")
            if size and low - place - size in (4, 8, 12, 16) and texts[-1]:     # constants that nothing names
                texts = [b""]
            if size and self.ob._no_constant(place, size) or place < self.ob.floor(self.ob.home) or place + size > low or not size and not self.ob.given(self.ob.refs(self.ob.home).get(place, ["r"])) or \
                    texts.pop() or not (size or texts) or not all(text and self.ob.text(text) for text in texts):
                break
            low = place
        return low

    def strings_at(self, begin):
        """the strings begin there"""
        ob, self.begin = self.ob, begin
        ob._pools[ob.home], ob.constants = begin, self.constants(begin)
        places = [place for place in sorted(self.users) if place >= begin]
        # those that no address is of: -O takes the code away and leaves the string.  {the one before: what they say}
        self.left = {place: self.data[place + self.numbers.get(place, 0):after].split(b"\0")[place not in self.numbers:-1]
                     if self.data[after - 1] == 0 else [] for place, after in zip(places, [*places[1:], len(self.data)])}
        self.leading = {}                       # {a function: those to put before all it has}, when the one before is of the data
        for n, place in enumerate(places):
            if not self.users[place] and ob.funcs:
                user = next((min(self.users[after]) for after in places[n:] if self.users[after]), len(ob.funcs) - 1)
                self.leading.setdefault(list(ob.funcs)[user], []).extend(self.left[place])
        # {the place of the high word of a long, is it indexed: that of its low word}: one of a table has another that it alone names
        self.high = {}
        self.indexed = {(function.seg, line.start + at) for function in ob.funcs.values() for line in function.ins for at, _, kind, _ in line.parts
                        if kind == "fix" and (line.ins.memory_base or line.ins.memory_index)}
        seen, pairs = {}, {}
        for segment, fixups in ob.obj.fixups.items():
            latest = []                         # the last two: in `p = &x` the address of x is between the two words
            for fix in sorted(fixups, key=lambda fix: fix.off):
                here = (*fix.target[1:], (segment, fix.off) in self.indexed) if fix.target[0] in "SG" and not self.named(*fix.target[1:]) else None
                if here:
                    seen.setdefault(here, set()).add((segment, fix.off))
                    for other, place in latest if not segment.startswith(("_DATA", "_BSS")) else ():
                        if other and here[::2] == other[::2] and abs(here[1] - other[1]) == 2:
                            pairs.setdefault(max(here, other), set()).update(((segment, fix.off), (segment, place)))
                latest = [*latest[-1:], (here, fix.off)]
        for high, places in sorted(pairs.items()):  # nobody uses the high word without the low one, next to it in the code
            low = high[0], high[1] - 2
            if seen[high] <= places and (*low, high[2]) not in self.high and not self.string(*low):
                self.high[high] = low
        for function in ob.funcs.values():      # LES takes the two words with one address
            for line in function.ins:
                les = next(byte for byte in line.raw if byte not in (0x26, 0x2E, 0x36)) == 0xC4
                for at, _, kind, what in line.parts if les else ():
                    if kind == "fix" and what[0][0] in "SG" and not self.named(*what[0][1:]):
                        segment, word = what[0][1:]
                        self.high[segment, word + 2, (function.seg, line.start + at) in self.indexed] = segment, word
        self.places = {}                        # {segment: the places that the code names}
        for segment, word, _ in seen:
            self.places.setdefault(segment, set()).add(word)

    def behind(self, name):
        """the strings that nothing uses of a function, by where they go: [before all it has], {a string: behind it}.  What is behind a
        constant goes with the string before that"""
        waiting, behind, last = list(self.leading.get(name, ())), dict(self.left), None
        rank = list(self.ob.funcs).index(name)
        for place in sorted(place for place in self.left if self.users[place] and min(self.users[place]) == rank):
            if place not in self.numbers:
                last = place
            elif last is None:
                waiting += self.left[place]
            else:
                behind[last] = behind[last] + self.left[place]
        return waiting, behind

    def named(self, segment, word):
        """(the public, how far) or None.  Behind a float or a double it is not of that one: with its address taken, TCC would have the
        object name __turboFloat (objsyms.c:454)"""
        symbol, more = self.ob.locate(("S", segment, word))
        return None if symbol.startswith("@") or more >= self.numbers_of(segment).get(word - more, 1 << 16) else (symbol, more)

    def string(self, segment, word):
        return segment == self.ob.home and self.begin <= word < len(self.ob.obj.segments[segment])

    def __call__(self, number, word, at):
        segment = self.segments[number - 1]
        if word > len(self.ob.obj.segments[segment]):       # t[i - 1], and nothing before t
            key, more = self(number, 0, at)
            return key, more + word - 0x10000
        named = self.named(segment, word)
        if named:
            return ("E", named[0]), named[1]
        if self.string(segment, word):
            return ("string", word), 0
        indexed = (next(iter(self.ob.funcs.values())).seg, at) in self.indexed
        if indexed and (segment, word, True) not in self.high and (segment, word, False) in self.high:      # t[i - 1], and a long before t
            after = [place for place in self.places[segment] if place > word]
            if after:                           # if not, t is public: what goes before it is named from the long
                return ("data", segment, min(after)), word - min(after)
        base = self.high.get((segment, word, indexed), (segment, word))
        return ("data", *base), word - base[1]


# ---- a C of decomp.py, in pieces


def split(text):
    """the parts of a list, by the commas outside the brackets"""
    return [one.strip() for one in re.split(r",(?![^(]*\))", text) if one.strip()]


class Pieces:
    """the C of one function as Result.parts: its first line, its body, and the type that every name has in it"""
    def __init__(self, source, name, told, cgen, ob, shown, others, places):
        self.cgen, self.ob, self.shown, self.structs, self.read = cgen, ob, shown, {}, {}
        waiting, self.left = places.behind(name)
        lines = source.rstrip("\n").split("\n")
        start = lines.index("{")
        self.says = {int(key[1:]): what for key, what in told.items()}
        body = lines[start + 1:-1]
        count = next((n for n, line in enumerate(body) if not self.declares(line)), len(body))
        own = {word for line in lines[start - 1:] for word in NAME.findall(line)} - WORDS
        self.swap = {word: word + "_" * (1 + max(len(one) for one in others)) if word + "_" in others else word + "_"
                     for word in own if word in others and not re.fullmatch(r"g\d+", word)}
        self.swap["f"] = shown.cname(name)
        head = lines[start - 1]
        kind, parameters = re.fullmatch(r"(.*?) ?\bf\((.*)\)", head).groups()
        variables, calls = [], []
        for line in lines[:start - 1]:
            if line.startswith("struct"):
                size = int(re.match(r"struct s(\d+) ", line)[1])
                made = self.structs[f"s{size}"] = cgen.Struct(f"s{size}")
                made.size, made.fields = size, [(0, "c", cgen.T("arr", to=cgen.CHAR, n=size))]
                continue
            self.outside(line, body, variables, calls)
        arguments = [] if parameters == "void" else [self.declared(one)[1] for one in split(parameters)]
        self.parts = {
            "structs": list(self.structs.values()), "dos": [], "fp": False, "mk_fp": False, "old": [], "padded": False, "inits": [],
            "unsaid": [], "mods": "", "heads": [], "capitals": [], "lib": {}, "vars": variables, "calls": calls,
            "sig": self.renamed(head), "ret": self.type(kind), "args": arguments,
            "body": [self.renamed(line) for line in body[:count]], "lines": self.with_strings(body[count:], waiting, places.where)}

    @staticmethod
    def declares(line):
        return re.match(r"    (register |struct s\d+ |(unsigned )?(char|int|long)\b|unsigned |float |double )", line) is not None

    def symbol(self, number):
        """(the name in the file, the object's name for it, how far)"""
        what = self.says[number]
        if what[0] == "E":
            return self.shown.cname(what[1]), what[1], 0
        if what[0] == "string":
            return None
        _, segment, word = what
        return f"{segment.strip('_').lower()}_{word:x}", "@" + segment, word

    def quoted(self, word):
        data = self.ob.obj.segments[self.ob.home]
        return self.cgen.Gen.quoted(bytes(data[word:data.find(b"\0", word)]))

    def with_strings(self, lines, waiting, where):
        """the lines, and among them, each as a statement, the strings that nothing uses: behind the line with the one before them, and
        there where: behind the next jump, where the code was that -O took away; before the next string; or at once"""
        out, due = [], [self.cgen.Gen.quoted(text) + ";" + TEXT for text in waiting]
        for line in lines:
            strings = [what[1] for what in (self.says[int(word[1:])] for word in re.findall(r"\bg\d+\b", line)) if what[0] == "string"]
            margin = re.match(" *", line)[0]
            if due and strings:
                out += [margin + "    " * line.lstrip().startswith("}") + text for text in due]
                due = []
            out.append(self.renamed(line))
            due += [self.cgen.Gen.quoted(text) + ";" + TEXT for string in strings for text in self.left[string]]
            if due and (where == "now" or where == "jump" and line.split()[0].rstrip(";") in ("goto", "return", "break", "continue")):
                out += [margin + "    " * line.endswith("{") + text for text in due]
                due = []
        return out + ["    " + text for text in due]

    def renamed(self, line):
        def one(found):
            word = found[0]
            if re.fullmatch(r"g\d+", word):
                number = int(word[1:])
                symbol = self.symbol(number)
                return symbol[0] if symbol else self.read.get(number, "{}").format(self.quoted(self.says[number][1]))
            return self.swap.get(word, word)
        return "".join(part if k % 2 else NAME.sub(one, part) for k, part in enumerate(re.split(r"""("(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*')""", line)))

    def type(self, text):
        """the type a cast or a prototype names"""
        return self.declared(text + " ?")[1]

    def declared(self, text):
        """(name, type) of a declaration without its `;`"""
        T, cgen = self.cgen.T, self.cgen
        found = re.fullmatch(r"(?:register )?(struct s\d+|unsigned char|unsigned long|unsigned|char|int|long double|long|float|double)\b ?(.*)", text)
        if not found:
            raise NoType(text)
        kind, rest = found.groups()
        t = T("struct", st=self.structs[kind[7:]]) if kind[:6] == "struct" else {
            "char": cgen.CHAR, "unsigned char": cgen.UCHAR, "int": cgen.INT, "unsigned": cgen.UINT, "long": cgen.LONG, "unsigned long": cgen.ULONG,
            "float": cgen.FLOATS[4], "double": cgen.FLOATS[8], "long double": cgen.FLOATS[10]}[kind]
        pointer = re.fullmatch(r"(?:\((far |near )?\*(\S+?)\)\[(\d+)\]|(far |near )?\* ?(\S+))", rest)
        if pointer:
            far = (pointer[1] or pointer[4] or "") == "far "
            if pointer[3]:
                t = T("arr", to=t, n=int(pointer[3]))
            return pointer[2] or pointer[5], T("ptr", 4 if far else 2, to=t, far=far)
        array = re.fullmatch(r"(\S+?)\[(\d*)\]", rest)
        if array:
            return array[1], T("arr", to=t, n=int(array[2] or 0))
        if not re.fullmatch(r"\S*", rest):
            raise NoType(text)
        return rest, t

    def outside(self, line, body, variables, calls):
        """a variable or a function that is not of this function"""
        line = re.sub(r"^extern |;$| \{ \}$", "", line)
        function = re.fullmatch(r"(.*?) ?\b(g\d+)\((.*)\)", line)
        if function:
            kind, name, arguments = function.groups()
            symbol = self.symbol(int(name[1:]))
            if not symbol or symbol[1].startswith("@"):
                raise NoType("a call to a place of the data")
            used = any(re.search(rf"[^\s;{{}}].*\b{name}\(", one) or re.search(rf"\b{name}\b(?!\()", one) for one in body)
            known = split(re.sub(r" p\d+\b", "", arguments))
            loose = known[-1:] == ["..."]
            # of what nobody uses, and of what was called without a prototype, nothing is known
            calls.append((symbol[0], symbol[1], self.type(kind) if used or kind != "int" else None,
                          [self.type(one) for one in known[:len(known) - loose]] if known else None, loose, bool(known), set()))
            return
        name, t = self.declared(line)
        symbol = self.symbol(int(name[1:]))
        if symbol:
            variables.append((*symbol, t, False))
        elif t.k != "arr":                      # the C reads what is in the string, "-"[0]
            self.read[int(name[1:])] = "{}[0]" if t == self.cgen.CHAR else f"(*({line[:line.index(name)].strip()} *){{}})"


# ---- the file


TRIES = 4                                       # places where the strings may begin, at most
CONSTANTS = 8                                   # of code that -O dropped, in one file
SECONDS = 270                                   # for all the functions, whatever they need
# what is behind a statement that nobody wrote and that is there for the object to be the same.  While the file is put together it is a
# number, which no name of the C can be taken for
NOTES = {"  /*1*/": "  /* reconstructed: TCC dropped this code, and only its constant is left */",
         "  /*2*/": "  /* reconstructed: TCC names __turboFloat for the address of a floating value; of which variable is not known */",
         "  /*3*/": "  /* reconstructed: TCC dropped this code, and only its text is left */"}
CONSTANT, ADDRESS, TEXT = NOTES
TURBO = "__turboFloat"                          # TCC names it in a file that takes the address of a float (objsyms.c:454)
HANDS = "decomp.py", "tools/decompile.py"


class Late(TimeoutError):
    """a function has had its time (the tools let this one through)"""


@contextlib.contextmanager
def clock(seconds):
    """Late in what runs inside after these seconds.  Where no such clock can be set, or the caller has one, it runs to its end"""
    compiling = states.Stages.compile.__code__, states.tcclib.Library.compile.__code__

    def ring(_, frame):
        while frame:                            # not in a compile, which the library would be left in the middle of: it rings again
            if frame.f_code in compiling:
                return
            frame = frame.f_back
        signal.setitimer(signal.ITIMER_REAL, 0)
        raise Late

    if not hasattr(signal, "setitimer") or threading.current_thread() is not threading.main_thread() or \
            signal.getitimer(signal.ITIMER_REAL)[0]:
        yield
        return
    before = signal.signal(signal.SIGALRM, ring)
    signal.setitimer(signal.ITIMER_REAL, max(seconds, .01), .02)
    try:
        yield
    finally:
        signal.setitimer(signal.ITIMER_REAL, 0)
        signal.signal(signal.SIGALRM, before)


class Way:
    """a C of the file and what there is to say of it: text; why, what is not the same, empty when nothing; unused, the externals that
    nothing uses and the C has not; good, is the object the same; by {function: which of HANDS did it, or None}; done {function: None, or why it has no C};
    odd, the functions that are right by themselves and not in the file"""


class WholeFile:
    """the best Way, its parts here too; exact, is the object the same

    The ways, until one gives the same object:
    1 each function from decomp.py, and from tools/decompile.py if the first does not do it, with the strings from each place of pools();
    2 the other one first: when it does them all, this is tools/whole.py alone;
    3 the better of the two again, with the functions that are not right in it from the other hand.
    When neither does a function no way can be the same, and there are no more."""
    def __init__(self, data, options, library=None):
        import cgen
        import objview
        import whole
        self.data, self.options, self.library, self.known = data, options, library or states.Stages(), {}
        self.cgen, self.whole, self.tools, self.compile = cgen, whole.whole, whole.decompile, whole.compile_as
        self.ob, self.asked, self.others = objview.Object(data, options), {}, {None: self.another()}     # {where the strings begin: the object}
        self.ob.headers = self.ob.barred = None
        self.shown = whole.Shown(self.ob)
        self.names = {self.shown.cname(one) for one in [*self.ob.obj.publics, *self.ob.obj.externals, *self.ob.funcs]}
        places = self.places = Places(self.ob)
        self.until, self.ways, self.sources = time.monotonic() + SECONDS, [], {}       # sources: the last C of decomp.py for each function
        self.begun, self.cut, self.last = set(), set(), 0       # the functions asked of a hand, those whose time was over in
        # the last try, and how many of them are waiting for the time that is left
        self.look(places)
        best = min(self.ways, key=lambda way: (len(way.why) if TURBO in "".join(way.why[:1]) else 2 * bool(way.why), sum(map(bool, way.done.values())), len(way.odd)))
        self.__dict__.update(best.__dict__, exact=not best.why)
        self.text = with_notes(best.text)
        if self.exact and self.text != best.text and self.compared(self.text) != (best.why, best.unused):
            self.text = with_notes(best.text, dict.fromkeys(NOTES, ""))     # a comment changes nothing; if it did, the C goes without

    def look(self, places):
        """the ways, one after another, until there is no more to look for"""
        first, second = ({name: hand for name in self.ob.funcs} for hand in HANDS)
        pools, missing = places.pools()[:TRIES], []
        for begin in pools:
            places.strings_at(begin)
            if any(all(self.one(name, hand, places)[1] for hand in HANDS) for name in missing):
                continue                        # one that nobody does, wherever the strings begin
            for places.where in ("jump", "next", "now") if any(places.left.values()) else ("now",):
                way = self.attempt(places, first)
                missing = [name for name, why in way.done.items() if why]
                if way.good:
                    return
                if missing:
                    break
        if all(self.older(name).verdict == "EXACT" for name in sorted(self.ob.funcs, key=lambda name: name not in missing)) and self.attempt(None, second).good:
            return
        whole = [way for way in self.ways if not any(way.done.values())]
        if not whole:
            return
        places.strings_at(pools[0])
        whole.append(self.attempt(places, second))
        for way in sorted((whole[0], whole[-1]), key=lambda way: len(way.odd)):
            if way.why and way.odd and not any(way.done.values()):
                if self.attempt(places, {name: hand if name not in way.odd else HANDS[hand == HANDS[0]] for name, hand in way.by.items()}).good:
                    return

    def seconds(self):
        """how long the next function may take.  While there are some that nobody has looked at, a quarter of what is left: a slow
        one is cut, and the others have theirs.  Those cut are asked again behind all, with what is left"""
        left = self.until - time.monotonic()
        if self.last:
            return max(left * .9 / self.last, 0)
        return left / (4 if len(self.begun) < len(self.ob.funcs) else 2)

    def older(self, name, begin=None):
        """what tools/decompile.py gives for a function, when the strings begin there, or where it finds itself"""
        rank = list(self.ob.funcs).index(name)  # it is the same for all that the function names the same strings with
        key = name, begin if begin is None else frozenset(place for place, users in self.places.users.items() if rank in users and place >= begin)
        if key not in self.asked:
            if time.monotonic() > self.until:
                return Result("INCOMPLETE", why=["there was no time left for it"])
            if begin not in self.others:
                self.others[begin] = self.another(begin)
            try:
                with clock(self.seconds()):
                    self.asked[key] = self.tools.decompile(self.others[begin], name, self.options)
            except Late:                        # what it was doing with the object is half done
                self.others[begin] = self.another(begin)
                self.cut.add(name)
                return Result("INCOMPLETE", why=["its time was over"])
        return self.asked[key]

    def another(self, begin=None):
        """the object for tools/: with no begin as tools/whole.py has it, and if not with no headers: the C of decomp.py has not their types"""
        import objview
        ob = objview.Object(self.data, self.options, constants=None if begin is None else self.places.constants(begin).items())
        if begin is None:
            self.tools.with_headers(ob)
        else:
            ob.headers = ob.barred = None
            ob._pools[ob.home] = begin
        return ob

    def with_strings(self, given, name, places):
        """the same with the strings that nothing uses, as Pieces.with_strings: each before the next string of the function, or at the end"""
        lines, waiting = list(given.parts["lines"]), [(0, text) for text in places.leading.get(name, ())]
        rank, mine = list(self.ob.funcs).index(name), sorted(place for place in places.left if places.users[place])
        mine = [place for place in mine if min(places.users[place]) == rank]
        quoted = self.cgen.Gen.quoted
        for place, after in zip(mine, [*mine[1:], None]):
            at = len(lines)
            if after is not None and after not in places.numbers:
                text = quoted(bytes(places.data[after:places.data.find(b"\0", after)]))
                at = next((n for n, line in enumerate(lines) if text in line), at)
                while 0 < at < len(lines) and not lines[at - 1].rstrip().endswith(("{", "}", ";", ":")):
                    at -= 1                     # not between an if and what it does
            waiting += [(at, text) for text in places.left[place]]
        for at, text in reversed(waiting):
            margin = re.match(" *", lines[at])[0] if at < len(lines) else "    "
            lines.insert(at, margin + quoted(text) + ";" + TEXT)
        if not waiting:
            return given
        same = Result("EXACT", given.text, {**given.parts, "lines": lines})
        same.names = given.names
        return same

    def function(self, name, places):
        """the C of a function, in pieces"""
        told, function = {}, self.ob.funcs[name]
        text = fromcode.write(self.data, (function.start, function.end), places, told)
        asked = decomp.Asked(text, self.options, self.library)
        asked.literals = tuple(key for key, what in told.items() if what[0] == "string")
        new = set(asked.literals)
        # with other strings it is the same, if no reading was passed over for them; what fails, fails with more of them too
        found = next((found for strings, dropped, found in self.known.get(text, ()) if
                      new == strings or new < strings and not dropped or new > strings and isinstance(found, Exception)), None)
        if found is None:
            if time.monotonic() > self.until:
                raise decomp.Unread("there was no time left for it")
            try:
                with clock(self.seconds()):
                    found = decomp.decompile(text, self.options, asked)
            except Late:
                self.cut.add(name)
                raise decomp.Unread("its time was over") from None
            except (decomp.Unread, undo.Unread, fromcode.Unread) as error:
                found = error
            self.known.setdefault(text, []).append((new, asked.dropped, found))
        if isinstance(found, Exception):
            raise found
        self.sources[name] = found
        return Pieces(found, name, told, self.cgen, self.ob, self.shown, self.names, places).parts

    def made(self, text):
        """the object of a C, which in -mm and -ml names its segment after the file"""
        name = next((one[:-5] for one in self.ob.obj.segments if one.endswith("_TEXT") and one[:-5]), "T")
        return self.compile(text, self.options, name)[0]

    def compared(self, text):
        """what is not the same in the object of a C"""
        return different(self.data, self.made(text))

    def one(self, name, hand, places):
        """(the Result that a hand gives for a function, None or why it gives none)"""
        if hand == HANDS[1]:
            given = self.older(name, places and places.begin)
            if given.verdict != "EXACT" or not given.parts:
                return given, f"{given.verdict} {'; '.join(map(str, given.why)) or given.score}"
            return self.with_strings(given, name, places) if places else given, None
        try:
            return Result("EXACT", "", self.function(name, places)), None
        except (decomp.Unread, undo.Unread, fromcode.Unread, NoType) as error:
            why = str(error)
        except Exception as error:              # a form nobody wrote a rule for
            why = f"not known here: {type(error).__name__} {error}"
        return Result("INCOMPLETE", "", None, [why]), why

    def with_address(self, way, results):
        """the object names __turboFloat, and nothing in the C has TCC do so"""
        for name in results:
            other = addressed(results[name])
            if other:
                text = self.whole(self.ob, self.options, results={**results, name: other}).text
                why, unused = self.compared(text)
                if not why and TURBO not in unused:
                    way.text, way.unused = text, unused
                    return

    def with_constants(self, way, results, places):
        """-O drops the code behind a jump that nothing reaches (jumpopt.c:152), but TCC wrote its constants when it read it (EMIT_FLOAT_CONSTANT,
        saveregs.c:264).  One that nothing else uses is missing, and one that a later function uses too comes too late.  Each goes in a
        statement behind the end of a function, where it gives no code.  (what whole.py gives, the results) if that makes the object the same"""
        text, found = way.text, unnamed(places)
        for _ in range(CONSTANTS):
            if not found:
                made = self.made(text)
                found = made and time.monotonic() < self.until and early(places, Places(type(self.ob)(made, self.options)))
            if not found:
                return None
            for name, constant in found:
                results = {**results, name: behind_the_end(results[name], constant)}
            file, found = self.whole(self.ob, self.options, results=results), []
            text = file.text
            why, file.unused = self.compared(text)
            if not why:
                return file, results
        return None

    def attempt(self, places, hands):
        """a Way; hands {function: which of HANDS is asked first}; no places: it is tools/whole.py alone"""
        way, results = Way(), {}
        way.by, way.done = {}, {}
        names = list(hands)
        while names:
            for name in names:
                hand, whys = hands[name], []
                self.begun.add(name)
                self.cut.discard(name)
                for who in (hand, HANDS[hand == HANDS[0]]) if places else (hand,):
                    results[name], why = self.one(name, who, places)
                    if not why:
                        break
                    whys.append(f"{who}: {why}")
                way.by[name], way.done[name] = (None, "; ".join(whys)) if why else (who, None)
                self.last = max(self.last - 1, 0)
            names = [name for name in hands if name in self.cut and way.done[name]] if names == list(hands) else []
            self.last = len(names)
        way.why, way.unused, way.odd, way.text, way.good = [f"FUNCTION {name}: {what}" for name, what in way.done.items() if what], [], [], "", False
        self.ways.append(way)
        try:
            file = self.whole(self.ob if places else self.others[None], self.options, results=results)
        except Exception as error:              # a form nobody wrote a rule for; another way may not have it
            way.why.append(f"tools/whole.py: not known here: {type(error).__name__} {error}")
            texts = {name: self.sources[name] if who == HANDS[0] else results[name].text for name, who in way.by.items() if who}
            way.text = "".join(f"/* FUNCTION {name}, by itself */\n{text.rstrip()}\n\n" for name, text in texts.items())
            return way
        way.text = file.text
        if not way.why:                         # what whole.py says of it is not enough
            way.why, way.unused = self.compared(way.text)
            if way.why and not self.compared(without_prototypes(way.text))[0]:
                way.text = without_prototypes(way.text)
                way.why, way.unused = self.compared(way.text)
            better = self.with_constants(way, results, places) if way.why and places and "-O" in self.options else None
            if better:
                file, results = better
                way.text, way.why, way.unused = file.text, [], file.unused
            if not way.why and TURBO in way.unused:
                self.with_address(way, results)
        way.odd = [name for name, how in file.funcs.items() if how[0] != "EXACT" and not way.done[name]] if way.why else []
        if way.why:
            way.why += [f"{name}: {file.funcs[name][1]}" for name in way.odd] + file.diffs
        elif TURBO in way.unused:               # no fixup uses it, but it has printf and scanf linked with their floating point
            way.why = [f"only {TURBO} is missing: TCC does not name it for this C, and the program would be linked another way"]
        way.good = not way.why
        return way


def with_notes(text, notes=NOTES):
    """the C with its notes in words.  They are at the end of a line, and a string cannot be there"""
    return "\n".join(next((line[:-len(mark)] + note for mark, note in notes.items() if line.endswith(mark)), line) for line in text.split("\n"))


def unnamed(places):
    """[(a function, a constant)] of those that nothing of the code names, each in the last function before the one that uses the next"""
    names, out = list(places.ob.funcs), []
    begins = sorted(place for place in places.users if place >= places.begin)
    for place, after in zip(begins, [*begins[1:], len(places.data)]):
        gap = places.data[place + places.numbers.get(place, 0):after] if place in places.numbers else b""
        rank = min((min(places.users[one]) for one in begins if one >= after and places.users[one]), default=len(names))
        while rank and gap and gap[-1] and len(gap) in (4, 8, 12, 16):
            size = 8 if len(gap) >= 8 and places.ob.formed(gap[:8]) else 4      # two floats are as good as one double: the same bytes
            out.append((names[rank - 1], decomp.real_text(gap[:size].hex())))
            gap = gap[size:]
    return out


def early(places, made):
    """[(a function, a constant)] when the data of the file and those of a C differ for a constant that the C has later: what has to be behind
    the end of that function.  Empty if it is another thing, or if it would be in the middle of a function"""
    data, other = places.data, made.data
    at = next((n for n, (one, two) in enumerate(zip(data, other)) if one != two), min(len(data), len(other)))
    begins = sorted(place for place in places.users if place >= places.begin)
    place = max((one for one in begins if one <= at), default=None)
    if at >= len(data) or place not in places.numbers or at >= place + places.numbers[place]:
        return []
    first = {one: min(users) for one, users in made.users.items() if users and one >= places.begin}
    after = min((rank for one, rank in first.items() if one >= place), default=len(places.ob.funcs))
    before = max((rank for one, rank in first.items() if one < place), default=0)
    return [(list(places.ob.funcs)[after - 1], decomp.real_text(data[place:place + places.numbers[place]].hex()))] if before < after else []


def behind_the_end(result, constant):
    """the function with a statement that nothing reaches, and that has this constant"""
    lines = result.parts["lines"]
    jump = [] if lines and lines[-1].split()[0].rstrip(";") in ("return", "goto") else ["    return;"]
    more = Result(result.verdict, result.text, {**result.parts, "lines": [*lines, *jump, f"    *(double *)0 = {constant};" + CONSTANT]})
    more.names = result.names
    return more


def addressed(result):
    """the function with `&x;`, x as if it were a float: no code, and TCC names __turboFloat (cgexpr.c:463).  The code does not say whose
    address it was.  None if it has no variable of the file"""
    name = next((one[0] for one in result.parts["vars"] if one[0]), None) if result.parts else None
    if not name:
        return None
    more = Result(result.verdict, result.text, {**result.parts, "lines": [f"    &*(float *)&{name};" + ADDRESS, *result.parts["lines"]]})
    more.names = result.names
    return more


def without_prototypes(text):
    """the C without the prototypes of the functions that nothing names before they are defined: with -mm and -ml TCC takes the segment of
    such a one, in its address, from CS, and that of one with a prototype from a fixup"""
    lines = text.split("\n")
    for line in list(lines):
        found = re.fullmatch(r"(?!extern)[\w *]*?(\w+)\(.*\);", line)
        if found:
            first = next((other for other in lines if other is not line and not other.startswith("/*") and re.search(rf"\b{found[1]}\b", other)), "")
            if re.match(rf"[a-z][\w *]*\b{found[1]}\(.*\)$", first):
                lines.remove(line)
    return "\n".join(lines)


def different(one, other):
    """what is not the same in two objects, a list, empty when nothing; and the externals of the first that no fixup of it uses and
    the second has not.  -O takes away the code that nothing reaches, and what it called stays in the object"""
    import dictlib
    if not other:
        return ["the C does not compile"], []
    a, b = dictlib.ObjFix(one), dictlib.ObjFix(other)
    fixups = [{name: [tuple(fix) if isinstance(fix, tuple) else tuple(getattr(fix, slot) for slot in fix.__slots__) for fix in of]
               for name, of in ob.fixups.items()} for ob in (a, b)]
    used = {fix.target[1] for of in a.fixups.values() for fix in of if fix.target[0] == "E"}
    missing, more = set(a.externals) - set(b.externals), set(b.externals) - set(a.externals)
    return [what for what, same in (
        ("the code or the data", a.segments == b.segments), ("the fixups", fixups[0] == fixups[1]), ("the publics", a.publics == b.publics),
        ("the externals", not more and not missing & used), ("the static functions", a.locals == b.locals)) if not same], sorted(missing)


def with_tools(words, code):
    """this program again with the python that has what tools/ needs, if this one has it not; with no such python, these words and the end"""
    try:
        import iced_x86  # noqa: F401
    except ImportError:
        python = HERE.parents[2] / ".venv" / "bin" / "python3"
        if python.exists() and not os.environ.get("WHOLEFILE_AGAIN"):
            os.environ["WHOLEFILE_AGAIN"] = "1"
            os.execv(python, [str(python), *sys.argv])
        print(words, file=sys.stderr)
        sys.exit(code)


def main():
    *options, path = sys.argv[1:] or [""]
    if len(options) != len(set(options)) or path.startswith("-") or not path or \
            [o for o in options if o not in ("-O", "-N", "-G", "-Z", "-k-", "-f87", "-f287")] not in (["-ms"], ["-mm"], ["-mc"], ["-ml"]):
        sys.exit(__doc__)
    with_tools("wholefile.py: tools/ needs iced-x86", 1)
    try:
        done = WholeFile(Path(path).read_bytes(), options)
    except Exception as error:                  # a file that tools/ cannot read, or a form nobody wrote a rule for
        print(f"wholefile.py: not known here: {type(error).__name__} {error}", file=sys.stderr)
        return 1
    sys.stdout.write(done.text)
    for hand in HANDS:
        names = [name for name, who in done.by.items() if who == hand]
        if names:
            print(f"wholefile.py: from {hand}:", *names, file=sys.stderr)
    if done.exact and done.unused:
        print("wholefile.py: the same but for externals that nothing uses:", *done.unused, file=sys.stderr)
    for why in done.why:
        print("wholefile.py:", " ".join(why.split()), file=sys.stderr)
    return 0 if done.exact else 1


if __name__ == "__main__":
    sys.exit(main())
