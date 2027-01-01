"""From an object file with several functions and their data to one C file that TCC compiles into the same object.

    python3 wholefile.py -ms [-O] [-N] [-G] [-Z] [-k-] T.OBJ      (or -mm, -mc, -ml) the C goes to stdout

It ends with 0 only when TCC makes the same object of that C: the code, the data, the publics, the externals and the fixups.
An external that the object names and no fixup uses can be missing, and stderr names it: -O leaves it behind with no code.
If not, stderr says why, and the C is what there is of it.

How: decomp.py does each function by itself, from the text that fromcode.py writes for a function of several.  What it gives is
taken to pieces here, with the names of the file, and tools/whole.py puts them together: one type for each variable, one
prototype for each function, the data with its values, the strings in their order.  tools/ needs iced-x86; when this python
has none, the one of the repository's .venv runs it."""
import os
import re
import sys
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
        self.users = {}                         # {an offset of the data: the functions that name it, by their order}
        order = list(ob.funcs.values())
        for segment, fixups in ob.obj.fixups.items():
            for fix in fixups:
                if fix.target[0] in "SG" and fix.target[1] == ob.home and fix.loc != "s" and fix.target[2] < len(self.data):
                    self.users.setdefault(fix.target[2], []).extend(
                        n for n, function in enumerate(order) if function.seg == segment and function.start <= fix.off < function.end)
        self.strings_at(self.pools()[0])

    def pools(self):
        """the places where the strings may begin, the likely one first.  TCC leaves them behind all the variables, one after another
        as it reads them: a text with more zeros behind it is an array, and so is one that a later function uses"""
        begin = self.ob.pool(self.ob.home) if self.data else 0
        places = [place for place in sorted(self.users) if place >= begin]
        for place, after in zip(places, [*places[1:], len(self.data)]):
            if b"\0\0" in self.data[place:after]:
                begin = after
        for place, after in zip(places, places[1:]):
            if self.users[place] and self.users[after] and min(self.users[place]) > max(self.users[after]):
                begin = max(begin, after)
        return [begin, *[place for place in places if place > begin], *([len(self.data)] if begin < len(self.data) else [])]

    def strings_at(self, begin):
        """the strings begin there"""
        ob, self.begin = self.ob, begin
        ob._pools[ob.home] = begin
        places = [place for place in sorted(self.users) if place >= begin]
        # those that no address is of: -O takes the code away and leaves the string.  {the one before: what they say}
        self.left = {place: [text for text in self.data[place:after].split(b"\0")[1:-1]] for place, after in zip(places, [*places[1:], len(self.data)])}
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

    def named(self, segment, word):
        """(the public, how far) or None"""
        symbol, more = self.ob.locate(("S", segment, word))
        return None if symbol.startswith("@") else (symbol, more)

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
        self.cgen, self.ob, self.shown, self.left, self.structs = cgen, ob, shown, places.left, {}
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
            "body": [self.renamed(line) for line in body[:count]], "lines": self.with_strings(body[count:], places.leading.get(name, ()), places.where)}

    @staticmethod
    def declares(line):
        return re.match(r"    (register |struct s\d+ |(unsigned )?(char|int|long)\b|unsigned )", line) is not None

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
        out, due = [], [self.cgen.Gen.quoted(text) + ";" for text in waiting]
        for line in lines:
            strings = [what[1] for what in (self.says[int(word[1:])] for word in re.findall(r"\bg\d+\b", line)) if what[0] == "string"]
            margin = re.match(" *", line)[0]
            if due and strings:
                out += [margin + "    " * line.lstrip().startswith("}") + text for text in due]
                due = []
            out.append(self.renamed(line))
            due += [self.cgen.Gen.quoted(text) + ";" for string in strings for text in self.left[string]]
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
                return symbol[0] if symbol else self.quoted(self.says[number][1])
            return self.swap.get(word, word)
        return "".join(part if k % 2 else NAME.sub(one, part) for k, part in enumerate(re.split(r"""("(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*')""", line)))

    def type(self, text):
        """the type a cast or a prototype names"""
        return self.declared(text + " ?")[1]

    def declared(self, text):
        """(name, type) of a declaration without its `;`"""
        T, cgen = self.cgen.T, self.cgen
        found = re.fullmatch(r"(?:register )?(struct s\d+|unsigned char|unsigned long|unsigned|char|int|long)\b ?(.*)", text)
        if not found:
            raise NoType(text)
        kind, rest = found.groups()
        t = T("struct", st=self.structs[kind[7:]]) if kind[:6] == "struct" else {
            "char": cgen.CHAR, "unsigned char": cgen.UCHAR, "int": cgen.INT, "unsigned": cgen.UINT, "long": cgen.LONG, "unsigned long": cgen.ULONG}[kind]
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


# ---- the file


TRIES = 4                                       # places where the strings may begin, at most
SECONDS = 240                                   # no function is begun after these


class WholeFile:
    """text, the C; exact, is the object the same; why, what is not; unused, the externals that nothing uses and the C has not;
    done {function: None, or why it has no C}"""
    def __init__(self, data, options, library=None):
        import cgen
        import objview
        import whole
        self.data, self.options, self.library, self.known = data, options, library or states.Stages(), {}
        self.cgen, self.whole, self.compile = cgen, joined(whole), whole.compile_as
        self.ob = objview.Object(data, options)
        self.shown = whole.Shown(self.ob)
        self.names = {self.shown.cname(one) for one in [*self.ob.obj.publics, *self.ob.obj.externals, *self.ob.funcs]}
        places = Places(self.ob)
        self.text, self.until = None, time.monotonic() + SECONDS
        for begin in places.pools()[:TRIES]:
            places.strings_at(begin)
            for places.where in ("jump", "next", "now") if any(places.left.values()) else ("now",):
                text, done, why, unused = self.attempt(places)
                if self.text is None or not why:
                    self.text, self.done, self.why, self.unused = text, done, why, unused
                if not why or any(done.values()):
                    break
            if not why:
                break
        self.exact = not self.why

    def function(self, name, places):
        """the C of a function, in pieces"""
        told, function = {}, self.ob.funcs[name]
        text = fromcode.write(self.data, (function.start, function.end), places, told)
        if text not in self.known:
            if time.monotonic() > self.until:
                raise decomp.Unread("there was no time left for it")
            try:
                self.known[text] = decomp.decompile(text, self.options, decomp.Asked(text, self.options, self.library))
            except (decomp.Unread, undo.Unread, fromcode.Unread) as error:
                self.known[text] = error
        if isinstance(self.known[text], Exception):
            raise self.known[text]
        return Pieces(self.known[text], name, told, self.cgen, self.ob, self.shown, self.names, places).parts

    def compared(self, text):
        """what is not the same in the object of a C, which in -mm and -ml names its segment after the file"""
        name = next((one[:-5] for one in self.ob.obj.segments if one.endswith("_TEXT") and one[:-5]), "T")
        return different(self.data, self.compile(text, self.options, name)[0])

    def attempt(self, places):
        """(the C of the file, done, why, unused)"""
        results, done = {}, {}
        for name in self.ob.funcs:
            try:
                results[name], done[name] = Result("EXACT", "", self.function(name, places)), None
            except (decomp.Unread, undo.Unread, fromcode.Unread, NoType) as error:
                done[name] = str(error)
            except Exception as error:          # a form nobody wrote a rule for
                done[name] = f"not known here: {type(error).__name__} {error}"
            if done[name]:
                results[name] = Result("INCOMPLETE", "", None, [done[name]])
        file = self.whole(self.ob, self.options, results=results)
        text, why, unused = file.text, [f"FUNCTION {name}: {what}" for name, what in done.items() if what], []
        if not why:                             # what whole.py says of it is not enough
            why, unused = self.compared(text)
            if why and not self.compared(without_prototypes(text))[0]:
                text = without_prototypes(text)
                why, unused = self.compared(text)
        if why:
            why += [f"{name}: {how[1]}" for name, how in file.funcs.items() if how[0] != "EXACT" and not done[name]] + file.diffs
        return text, done, why, unused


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


def joined(whole):
    class Joined(whole.Whole):
        def address(self, target, want, add=0, code=False):
            return super().address(target, want, add if want.sz == 4 else 0, code)      # dictlib.ObjFix has added those of a near one
    return Joined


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
            [o for o in options if o not in ("-O", "-N", "-G", "-Z", "-k-")] not in (["-ms"], ["-mm"], ["-mc"], ["-ml"]):
        sys.exit(__doc__)
    with_tools("wholefile.py: tools/ needs iced-x86", 1)
    try:
        done = WholeFile(Path(path).read_bytes(), options)
    except Exception as error:                  # a file that tools/ cannot read, or a form nobody wrote a rule for
        print(f"wholefile.py: not known here: {type(error).__name__} {error}", file=sys.stderr)
        return 1
    sys.stdout.write(done.text)
    if done.exact and done.unused:
        print("wholefile.py: the same but for externals that nothing uses:", *done.unused, file=sys.stderr)
    for why in done.why:
        print("wholefile.py:", " ".join(why.split()), file=sys.stderr)
    return 0 if done.exact else 1


if __name__ == "__main__":
    sys.exit(main())
