"""What the headers of Turbo C++ 1.01 say of its library: prototypes, the names of the parameters,
variables and structs (docs/DECOMPILER.md, "The library's headers").

    h = headers.get(model)             # Headers, or one with nothing where they are not installed
    h.funcs["strcpy"]                  # Func: ret, args, loose, names, files
    h.vars["errno"]                    # (type, files)

They are read from INCLUDE of the installed compiler (tcclib.default_root), as the preprocessor of
that model sees them.  Only C is read: a header that wants C++ is left out."""
import re
from pathlib import Path

import tcclib
from cgen import CHAR, INT, LONG, UCHAR, UINT, ULONG, VOID, FLOATS, Struct, T

# where a name that several headers declare is taken from, if none of them is there already
FIRST = ["stdio.h", "string.h", "stdlib.h", "io.h", "conio.h", "ctype.h", "dos.h", "dir.h",
         "alloc.h", "math.h", "process.h", "time.h", "bios.h", "fcntl.h", "mem.h"]
MODEL = {"t": "TINY", "s": "SMALL", "m": "MEDIUM", "c": "COMPACT", "l": "LARGE", "h": "HUGE"}
TOKEN = re.compile(r"\w+|\.\.\.|[^\s\w]")
_GOT = {}


class Func:
    """a prototype: ret, args, names of the parameters without their __ (None: none is given),
    loose (...), files: the headers that have it"""

    def __init__(self, ret, args, names, loose):
        self.ret, self.args, self.names, self.loose, self.files = ret, args, names, loose, []


class Headers:
    def __init__(self, folder, model):
        self.far_data, self.far_code = model in "clh", model in "mlh"
        self.funcs, self.vars, self.structs = {}, {}, {}
        self.words = {}                      # {header: all the names that it takes}
        self.odd, self.macros = {}, {}       # {header: macros without arguments, those with them}
        self.model = MODEL[model]
        self.folder = folder
        files = {str(p.relative_to(folder)).replace("\\", "/").lower(): p for p in
                 sorted(folder.rglob("*.[hH]"))} if folder else {}
        self.files = files
        for name in [n for n in FIRST if n in files] + sorted(set(files) - set(FIRST)):
            try:
                self.read(name)
            except (ValueError, IndexError, KeyError):       # C++, or no C that is read here
                self.words.pop(name, None)
                for d in (self.funcs, self.vars):
                    for k in [k for k, v in d.items() if v and (
                            v.files if d is self.funcs else v[1]) == [name]]:
                        del d[k]

    # -- the preprocessor, as far as these files go

    def lines(self, name, macros, params):
        text = self.files[name].read_text("latin1").replace("\r", "").replace("\x1a", "")
        text = re.sub(r"(?s)/\*.*?\*/", " ", text).replace("\\\n", " ")
        on = [True]
        for line in text.split("\n"):
            m = re.match(r"\s*#\s*(\w+)\s*(.*)", line)
            if not m:
                if all(on):
                    yield line
                continue
            word, rest = m[1], m[2].strip()
            if word in ("if", "ifdef", "ifndef"):
                on.append(self.true(word, rest, macros) if all(on) else None)
            elif word == "else":
                on[-1] = None if on[-1] is None else not on[-1]
            elif word == "endif":
                on.pop()
            elif not all(on):
                continue
            elif word == "error":
                raise ValueError(rest)
            elif word == "undef":
                macros.pop(rest, None)
                params.discard(rest)
            elif word == "define":
                k = re.match(r"(\w+)(\()?\s*(.*)", rest)
                macros[k[1]] = None if k[2] else k[3]
                (params.add if k[2] else params.discard)(k[1])
            elif word == "include":
                yield from self.lines(rest.strip('<>"').lower(), macros, params)

    @staticmethod
    def true(word, rest, macros):
        if word != "if":
            return (rest.split()[0] in macros) == (word == "ifdef")
        rest = re.sub(r"defined\s*\(?\s*(\w+)\s*\)?", lambda m: str(int(m[1] in macros)), rest)
        rest = re.sub(r"[A-Za-z_]\w*", lambda m: macros.get(m[0]) or "0", rest)
        rest = re.sub(r"!(?!=)", " not ", rest).replace("||", " or ").replace("&&", " and ")
        if not re.fullmatch(r"(?:[\d()\s<>=!]|0x[\da-fA-F]+|not|or|and)*", rest):
            raise ValueError(rest)
        return bool(eval(rest, {"__builtins__": {}}))       # numbers and signs, no name

    def read(self, name):
        macros, params = {f"__{self.model}__": "1", "__MSDOS__": "1", "__TURBOC__": "0x296",
                          "__CDECL__": "1"}, set()
        given = set(macros)
        text = "\n".join(self.lines(name, macros, params))
        toks = []
        for t in TOKEN.findall(text):
            for _ in range(4):
                if t in macros and macros[t] is not None and re.fullmatch(r"\w*", macros[t]):
                    t = macros[t]
            toks += [t] if t else []
        self.types, self.toks, self.k, self.me, self.seen = {}, toks, 0, name, set()
        while self.k < len(toks):
            self.outer()
        self.words[name] = self.seen | set(macros) - given
        self.odd[name], self.macros[name] = set(macros) - params - given, set(params)

    # -- declarations

    def peek(self):
        return self.toks[self.k] if self.k < len(self.toks) else ""

    def next(self):
        self.k += 1
        return self.toks[self.k - 1]

    def want(self, t):
        got = self.next()
        if got != t:
            raise ValueError(f"{self.me}: {got}, not {t}")

    def outer(self):
        if self.peek() == ";":
            self.k += 1
            return
        words, base = self.base()
        while self.peek() != ";":
            t, name, names = self.declarator(base)
            if name is None:                 # struct s {...};
                if self.peek() != ";" or words - {"extern"} or base.k not in ("struct", "int"):
                    raise ValueError(f"{self.me}: {self.peek()}")
                break
            if self.peek() not in (",", ";"):
                raise ValueError(f"{self.me}: {self.peek()} after {name}")
            self.seen.add(name)
            if "typedef" in words:
                self.types[name] = t
                if t.k == "struct" and t.st.said is None:
                    t.st.said = name
            elif t.k == "fn":
                f = self.funcs.get(name)
                if f is None:
                    f = self.funcs[name] = Func(t.to, None if t.n is None else list(t.n), names,
                                                bool(t.u))
                    f.odd = "interrupt" in words or any(self.strange(a) for a in t.n or ())
                f.files.append(self.me)
            elif name in self.vars:
                self.vars[name][1].append(self.me)
            else:
                self.vars[name] = t, [self.me]
            if self.peek() == ",":
                self.k += 1
        self.want(";")

    @staticmethod
    def strange(t):
        """a pointer to an interrupt function: no type of cgen is that"""
        return t.k == "ptr" and t.to.k == "fn" and t.to.sz == 1

    def base(self):
        """({words}, type) of what a declaration begins with"""
        words, got, named = set(), None, False
        while True:
            t = self.peek()
            if t in ("struct", "union", "enum"):
                self.k += 1
                got, named = self.record(t), True
            elif t in ("extern", "static", "typedef", "const", "volatile", "register", "inline",
                       "unsigned", "signed", "short", "long", "int", "char", "float", "double",
                       "void", "interrupt"):
                self.k += 1
                words.add(t)
                if t in ("float", "double", "void"):
                    got, named = {"float": FLOATS[4], "double": FLOATS[8], "void": VOID}[t], True
            elif t in self.types and not named and not words & {"unsigned", "signed", "short",
                                                                "long", "int", "char"}:
                self.k += 1
                got, named = self.types[t], True
            else:
                break
        if got is FLOATS[8] and "long" in words:
            got = FLOATS[10]
        if got is None:
            u = "unsigned" in words
            got = (UCHAR if u else CHAR) if "char" in words else (ULONG if u else LONG) \
                if "long" in words else UINT if u else INT
        return words, got

    def record(self, kind):
        tag = self.next() if self.peek() != "{" else None
        key = kind, tag
        if kind == "enum":
            if self.peek() == "{":
                while self.next() != "}":
                    self.seen.add(self.toks[self.k - 1])
            return INT
        st = self.structs.get(key) if tag else None
        if st is None:
            st = Struct(tag or "")
            st.said, st.lib = f"{kind} {tag}" if tag else None, self.me
            if tag:
                self.structs[key] = st
        if self.peek() != "{":
            return T("struct", st=st)
        self.k += 1
        fresh, at, bits = not st.fields, 0, []
        while self.peek() != "}":
            _, base = self.base()
            while self.peek() != ";":
                if self.peek() == ":":
                    raise ValueError("a field without a name")
                t, name, _ = self.declarator(base)
                if name is None:
                    raise ValueError(f"{self.me}: a field without a name")
                if self.peek() == ":":
                    self.k += 1
                    bits.append((name, int(self.next())))
                elif fresh:
                    st.fields.append((0 if kind == "union" else at, name, t))
                at = max(at, t.size()) if kind == "union" else at + t.size()
                if self.peek() == ",":
                    self.k += 1
            self.k += 1
        self.k += 1
        if fresh:
            if bits:                         # as bytes: no function here asks for their names
                st.fields, at = [], (sum(n for _, n in bits) + 7) // 8
            st.size, st.union = at, kind == "union"
        return T("struct", st=st)

    def declarator(self, base):
        """(type, name or None, names of its parameters)"""
        far = None
        intr = False
        while self.peek() in ("*", "far", "near", "huge", "const", "volatile", "cdecl", "pascal",
                              "interrupt", "_seg"):
            t = self.next()
            if t in ("far", "huge", "near"):
                far = t != "near"
            elif t == "interrupt":
                intr = True
            elif t == "*":
                if base.k == "fn":
                    raise ValueError("a function without its parentheses")
                f = self.far_data if far is None else far
                base, far = T("ptr", 4 if f else 2, to=base, far=f), None
        name, inner, names = None, None, None
        if self.peek() == "(" and self.toks[self.k + 1] in ("*", "far", "near", "cdecl", "pascal",
                                                            "interrupt", "huge", "("):
            self.k += 1
            inner, deep = self.k, 1          # read again, when what is after it is known
            while deep:
                deep += {"(": 1, ")": -1}.get(self.next(), 0)
        elif re.fullmatch(r"[A-Za-z_]\w*", self.peek()):
            name = self.next()
        dims = []
        while self.peek() in ("[", "("):
            if self.next() == "[":
                n = ""
                while self.peek() != "]":
                    n += self.next()
                self.k += 1
                dims.append(eval(n, {"__builtins__": {}}) if re.fullmatch(r"[\d+*() -]+", n)
                            else None)
            else:
                args, names, loose = self.parameters()
                base = T("fn", to=base, n=None if args is None else tuple(args), u=loose,
                         sz=int(intr))
        for n in reversed(dims):
            base = T("arr", to=base, n=n)
        if inner is not None:
            end, self.k = self.k, inner
            stars, far = [], None
            while self.peek() in ("*", "far", "near", "cdecl", "pascal", "interrupt", "huge",
                                  "const"):
                t = self.next()
                if t in ("far", "near", "huge"):
                    far = t != "near"
                elif t == "interrupt":
                    base = T("fn", to=base.to, n=base.n, u=base.u, sz=1)
                elif t == "*":
                    f = far if far is not None else self.far_code if base.k == "fn" else \
                        self.far_data
                    base, far = T("ptr", 4 if f else 2, to=base, far=f), None
                    stars.append(1)
            t, name, more = self.declarator(base)
            self.want(")")
            self.k = end
            return t, name, more if t.k == "fn" else names
        return base, name, names

    def parameters(self):
        """([types] or None, [names], ...?), after the ("""
        if self.peek() == ")":
            self.k += 1
            return None, None, False
        args, names, loose = [], [], False
        while True:
            if self.peek() == "...":
                self.k += 1
                loose = True
            else:
                _, base = self.base()
                t, name, _ = self.declarator(base)
                if t.k == "arr":
                    t = T("ptr", 4 if self.far_data else 2, to=t.to, far=self.far_data)
                elif t.k == "fn":
                    t = T("ptr", 4 if self.far_code else 2, to=t, far=self.far_code)
                if t.k != "void":
                    args.append(t)
                    names.append(name and name.lstrip("_"))
            if self.next() == ")":
                return args, names, loose

    def cover(self, names, more=(), barred=()):
        """the headers to include, in order.  names: of each name, the headers that have it; more:
        headers needed anyway, or NULL"""
        out = set(more) - {"NULL"}
        rank = {f: k for k, f in enumerate(FIRST)}
        for files in sorted((sorted(set(f) - set(barred)) for f in names), key=len):
            if not out & set(files):
                out.add(min(files, key=lambda f: (rank.get(f, 99), f)))
        if "NULL" in more and not any("NULL" in self.words[f] for f in out):
            out.add("stddef.h")
        return sorted(out, key=lambda f: (rank.get(f, 99), f))


def get(model, root=None):
    """the Headers of a model, read once"""
    root = root or tcclib.default_root()
    key = str(root), model
    if key not in _GOT:
        folder = Path(root) / "INCLUDE"
        _GOT[key] = Headers(folder if folder.is_dir() else None, model)
    return _GOT[key]
