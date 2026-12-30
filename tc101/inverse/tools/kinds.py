"""Which `int` and `unsigned` of a C text TCC cannot tell apart.

The search writes each two-byte value as `int` and as `unsigned` (cgen.Gen.scalar, the choice
"ty"), and most of those tries give the object they started from.  This reads the C that cgen
wrote the way TCC's C front end types it, with the sign of every `int` or `unsigned` of a
declaration left open, and finds the ones whose sign reaches no place where TCC reads it:
`same(text, opts)` is the text with those written `int`.  Two texts with one `same` give one
object, so the second need not be compiled (decompile.Decompiler.attempt).

It errs to one side only.  What it does not know (a type it cannot follow, a form it does not
parse) it takes for a place that reads the sign, and a text it cannot read whole has no `same`.

Where TCC reads the sign of an int (tc101/port/src; the kind numbers are int 5, unsigned 6):

  S1  / % >> and their assignments: OPERATOR_RULES gives the two kinds other rows only there
      (codegen/cgoper.c:78), and the folder turns unsigned / and % by a power of two into a
      shift and a mask (expr/constfld.c:284, :298)
  S2  < > <= >=: the jump is picked by the kind of the left operand (codegen/cgexpr.c:786-793)
  S3  widening to long, to a far or huge pointer or to floating: CONVERSION_RULES by the kind
      it comes from (codegen/cgoper.c:384)
  S4  a test against zero of + - | ^ += -= &= |= ^= ++x --x: the flags of the instruction
      serve only for signed kinds (codegen/cgexpr.c:117-143, used at :607)
  S5  x - K becomes x + -K only where x is not unsigned (expr/constfld.c:384-387)
  S6  an index that is not a name: it is converted to int (expr/exprpars.c:897), and a
      conversion between the two kinds of anything but what names memory or a constant leaves
      a cast (expr/exprmake.c:538-578) at which the folder stops (expr/constfld.c:231)
  S7  x op= y with y of the greater kind is rewritten x = x op y (expr/exprpars.c:1356-1366)
  S8  switch: the selector's sign picks the compares (codegen/flowblk.c:443-446, switch.c:96)
  S9  a constant converted to the kind: its value is cut to it (expr/exprmake.c:552-562), so
      one outside 0..32767 is another number as int and as unsigned, for the folder
      (expr/constfld.c:263-272) and for what -O shares by value
  S10 a bit-field (codegen/bitfield.c:64, :190)

and the cast of S6 wherever the two kinds meet: it is let through only on the right of `=` to
a name and at `return`, over an expression the folder leaves as it finds it at a second pass
(CONVERT_EXPRESSION_TYPE folds once more, expr/exprmake.c:491) and that is not a comma or ?:
(their register need is 0 and a cast's is 1, codegen/flowblk.c:519-523, :571-581); and, over
an expression whose need is the cast's own, 1 (plain()), on the right of `=` to anything and
as an operand of + - & | ^ over another of those.

Everything else reads the size alone: frame offsets (codegen/frame.c:79-90), the register
classes (codegen/regvars.c:201-210), arguments pushed (codegen/cgcall.c:108-160), and the
operator and conversion rules of the other operators, whose int and unsigned rows are equal.

Two types that must be one for TCC (types/typerec.c:388-460) are not touched: those of a name
declared twice, of a function called before it is declared, of a function whose address goes
to a pointer to functions, and of pointers that are compared, subtracted or the two arms of
?:, where a text with the two apart does not compile, or warns.
Not with -A (expr/exprmake.c:538, :549 retype only outside ANSI), -P (the C++ front end is
other code) or -v (the debug records name the type).
"""
import re

TOKEN = re.compile(r"""
    (?P<ws>\s+|/\*.*?\*/)
  | (?P<num>0[xX][0-9a-fA-F]+[uUlL]*|\d+[uUlL]*(?![\w.]))
  | (?P<flt>\d+\.\d*(?:[eE][-+]?\d+)?[fFlL]?|\.\d+(?:[eE][-+]?\d+)?[fFlL]?|\d+[eE][-+]?\d+[fFlL]?)
  | (?P<id>[A-Za-z_]\w*)
  | (?P<str>"(?:[^"\\\n]|\\.)*")
  | (?P<chr>'(?:[^'\\\n]|\\.)+')
  | (?P<op><<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=
          |[-+*/%&|^~!<>=?:;,.()\[\]{}])
""", re.X | re.S)

MKFP = "#define MK_FP(seg, off) ((void _seg *)(seg) + (void near *)(off))"
WORDS = {"void", "char", "int", "short", "long", "unsigned", "signed", "float", "double"}
STORAGE = {"extern", "static", "register", "auto"}
QUALS = {"const", "volatile"}
MODS = {"near", "far", "huge", "_seg", "cdecl", "pascal", "interrupt", "_cs", "_ds", "_es", "_ss"}
TYPEISH = WORDS | QUALS | MODS | {"struct", "union", "enum"}
OPTS_OUT = ("-A", "-P", "-v")

NONE = frozenset()
INT = ("i", 2, False, NONE)
UINT = ("i", 2, True, NONE)
LONG = ("i", 4, False, NONE)
ULONG = ("i", 4, True, NONE)
CHAR = ("i", 1, False, NONE)
VOID = ("v",)
HOLE = ("hole",)

BINARY = [("||",), ("&&",), ("|",), ("^",), ("&",), ("==", "!="), ("<", ">", "<=", ">="),
          ("<<", ">>"), ("+", "-"), ("*", "/", "%")]
ASSIGN = {"=", "+=", "-=", "*=", "/=", "%=", "<<=", ">>=", "&=", "|=", "^="}
FAMILY = {"+": "+", "-": "+", "*": "*", "<<": "*", "&": "&", "|": "|", "^": "^"}

class Bail(Exception):
    """the text is not read: nothing is said of it"""


def deps(t):
    """the open types the sign of a value of type t follows"""
    return t[3] if t and t[0] == "i" else NONE


def within(t):
    """the open types anywhere in t: of what a pointer points to, of what a function returns"""
    if not t:
        return NONE
    if t[0] == "i":
        return t[3]
    if t[0] == "p":
        return within(t[2])
    if t[0] == "a":
        return within(t[1])
    if t[0] == "f":
        d = within(t[1])
        for q in t[2] or ():
            d = d | within(q)
        return d
    return NONE


def to_function(t):
    return t[0] == "f" or t[0] in "pa" and bool(t[-1]) and to_function(t[-1])


def names_memory(e):
    """is e one of the nodes a conversion retypes in place (exprmake.c:120, :538-545)?"""
    return e[0] in ("id", "idx", "dot", "arrow") or e[0] == "un" and e[1] == "*"


def constant(e):
    return e[0] in ("num", "sizeof")


def plain(e):
    """is e one of the operators whose register need is a cast's, 1 (flowblk.c:519-523:
    + - & | ^, the comparisons, = and the assignments of those, ++ --, unary - ~ ! and *)?"""
    k = e[0]
    if k == "bin":
        return e[1] not in ("*", "/", "%", "<<", ">>")
    if k == "asg":
        return e[1] not in ("*=", "/=", "%=", "<<=", ">>=")
    return k in ("post", "pre") or k == "un"


def small(e):
    """a constant that reads the same in both kinds"""
    return e[0] == "num" and e[1] is not None and 0 <= e[1] <= 0x7FFF


class Reader:
    """the text parsed and typed; spans: where each open type is written; bad: the ones whose
    sign is read somewhere"""

    def __init__(self, text):
        self.text = text
        self.toks = []
        for line in text.split("\n"):
            if line.startswith("#") and line.strip() != MKFP:
                raise Bail("preprocessor")
        pos, n = 0, len(text)
        if MKFP in text:
            text = text.replace(MKFP, " " * len(MKFP))
        match, toks = TOKEN.match, self.toks
        while pos < n:
            m = match(text, pos)
            if not m:
                raise Bail(f"token at {pos}")
            pos = m.end()
            k = m.lastgroup
            if k != "ws":
                toks.append((k, m.group(), m.start(), pos))
        toks.append(("end", "", n, n))
        self.i = 0
        self.structs = {}
        self.scopes = [{}]
        self.spans = []
        self.bad = set()
        self.once = {}                       # {(what, id of an expression): (it, answer)}
        self.ret = None
        self.opening = True                  # do the declarations read now open their types?
        self.implicit = set()                # the functions a call declared

    # ---- tokens
    def peek(self, k=0):
        return self.toks[self.i + k][1]

    def kind(self, k=0):
        return self.toks[self.i + k][0]

    def next(self):
        t = self.toks[self.i]
        if t[0] == "end":
            raise Bail("the end")
        self.i += 1
        return t[1]

    def eat(self, s):
        t = self.toks[self.i]
        if t[1] != s or t[0] in ("str", "chr"):
            raise Bail(f"{s!r} expected at {t[2]}, {t[1]!r} found")
        self.i += 1

    def at(self, s):
        t = self.toks[self.i]
        return t[1] == s and t[0] in ("op", "id")

    def took(self, s):
        t = self.toks[self.i]
        if t[1] == s and t[0] in ("op", "id"):
            self.i += 1
            return True
        return False

    # ---- names
    def lookup(self, name):
        for s in reversed(self.scopes):
            if name in s:
                return s[name]
        return None

    def fail(self, *types):
        for t in types:
            self.bad |= deps(t)

    def unknown(self, *types):
        self.fail(*types)
        return None

    def apart(self, *types):
        """types that must agree in what they point to, as they do under some signs only"""
        for t in types:
            d = within(t)
            if d:
                self.fail(("i", 2, False, d))

    # ---- declarations
    def specs(self):
        """the words of a declaration -> (type, storage).  An int or unsigned of a declaration
        is an open type, a cast's is not"""
        storage, words, quals, base = None, [], False, None
        start = end = None
        while True:
            k, s, a, b = self.toks[self.i]
            if k != "id":
                break
            if s in STORAGE:
                storage = s
            elif s in QUALS:
                quals = True
            elif s in WORDS:
                words.append(s)
                start = a if start is None else start
                end = b
            elif s in ("struct", "union"):
                self.i += 1
                if self.kind() != "id":
                    raise Bail("struct without a name")
                tag = self.next()
                if self.at("{"):
                    self.members(tag)
                base = ("s", tag)
                continue
            elif s in ("enum", "typedef"):
                raise Bail(s)
            else:
                break
            self.i += 1
        if base is not None:
            if words:
                raise Bail("struct and words")
            return base, storage
        if not words:
            raise Bail(f"type expected at {self.toks[self.i][2]}")
        w = sorted(words)
        if w in (["int"], ["unsigned"], ["int", "unsigned"]):
            t = UINT if "unsigned" in w else INT
            if self.opening and not quals:
                self.spans.append((start, end))
                t = ("i", 2, False, frozenset([len(self.spans) - 1]))
        elif "char" in w:
            t = ("i", 1, "unsigned" in w, NONE)
        elif "long" in w and "double" not in w:
            t = ULONG if "unsigned" in w else LONG
        elif "float" in w or "double" in w:
            t = ("d",)
        elif "void" in w:
            t = VOID
        elif set(w) <= {"short", "int", "signed", "unsigned"}:
            t = UINT if "unsigned" in w else INT
        else:
            raise Bail("type words")
        return t, storage

    def members(self, tag):
        self.eat("{")
        ms = {}
        while not self.took("}"):
            base = self.specs()[0]
            while True:
                name, t = self.declarator(base)
                if self.took(":"):
                    self.conditional()
                    self.apart(t)            # S10
                    t = None
                if name:
                    ms[name] = t
                if not self.took(","):
                    break
            self.eat(";")
        if tag in self.structs:
            raise Bail("struct twice")
        self.structs[tag] = ms

    def declarator(self, base):
        """-> (name or None, type)"""
        dist = "def"
        while self.kind() == "id" and (self.peek() in MODS or self.peek() in QUALS):
            s = self.next()
            if s in ("near", "far", "huge", "_seg"):
                dist = s
        if self.took("*"):
            return self.declarator(("p", dist, base))
        name, inner = None, None
        if self.kind() == "id" and self.peek() not in TYPEISH:
            name = self.next()
        elif self.at("(") and (self.peek(1) == "*" or self.peek(1) in MODS) and \
                self.kind(1) in ("op", "id"):
            self.i += 1
            name, inner = self.declarator(HOLE)
            self.eat(")")
        suffix = []
        while True:
            if self.took("["):
                if not self.at("]"):
                    self.conditional()
                self.eat("]")
                suffix.append(None)
            elif self.at("("):
                self.i += 1
                suffix.append(self.parameters())
            else:
                break
        t = base
        for s in reversed(suffix):
            t = ("a", t) if s is None else ("f", t) + s
        if inner is not None:
            t = self.fill(inner, t)
        return name, t

    def fill(self, t, into):
        if t == HOLE:
            return into
        if t[0] == "p":
            return ("p", t[1], self.fill(t[2], into))
        if t[0] == "a":
            return ("a", self.fill(t[1], into))
        if t[0] == "f":
            return ("f", self.fill(t[1], into)) + t[2:]
        raise Bail("declarator")

    def parameters(self):
        """after the (: -> (types or None for (), is it open-ended, [(name, type)])"""
        if self.took(")"):
            return None, False, []
        if self.at("void") and self.peek(1) == ")":
            self.i += 2
            return [], False, []
        types, named, dots = [], [], False
        while True:
            if self.took("..."):
                dots = True
                break
            base = self.specs()[0]
            name, t = self.declarator(base)
            if t and t[0] == "a":
                t = ("p", "def", t[1])
            types.append(t)
            named.append((name, t))
            if not self.took(","):
                break
        self.eat(")")
        return types, dots, named

    def typename(self):
        self.opening = False
        base = self.specs()[0]
        name, t = self.declarator(base)
        self.opening = True
        if name:
            raise Bail("name in a type")
        return t

    def declare(self, name, t):
        """a name of the file.  Declared twice, or after a call declared it, its types must
        agree"""
        old = self.scopes[0].get(name)
        if old is not None or name in self.implicit:
            self.apart(t, old)
        self.scopes[0][name] = t

    def external(self):
        base, storage = self.specs()
        if self.took(";"):
            return
        first = True
        while True:
            name, t = self.declarator(base)
            if name is None:
                raise Bail("declaration without a name")
            if first and t and t[0] == "f" and self.at("{"):
                self.declare(name, t)
                self.scopes.append({n: q for n, q in t[4] if n})
                self.ret = t[1]
                self.block()
                self.scopes.pop()
                return
            first = False
            self.declare(name, t)
            if self.took("="):
                self.initial()
            if not self.took(","):
                break
        self.eat(";")

    def initial(self):
        """an initializer of data: read past, no code comes of it"""
        if self.took("{"):
            depth = 1
            while depth:
                k, s = self.kind(), self.next()
                if k == "op":
                    depth += (s == "{") - (s == "}")
        else:
            self.assignment()

    # ---- statements
    def block(self):
        self.eat("{")
        self.scopes.append({})
        while self.kind() == "id" and (self.peek() in TYPEISH or self.peek() in STORAGE):
            base, storage = self.specs()
            while True:
                name, t = self.declarator(base)
                if name is None:
                    raise Bail("local without a name")
                if name in self.scopes[-1]:
                    self.apart(t, self.scopes[-1][name])
                self.scopes[-1][name] = t
                if self.took("="):
                    if storage == "static" or self.at("{"):
                        self.initial()
                    else:
                        e = self.assignment()
                        self.convert(e, self.value(e), t, "name")
                if not self.took(","):
                    break
            self.eat(";")
        while not self.took("}"):
            self.statement()
        self.scopes.pop()

    def statement(self):
        k, s = self.kind(), self.peek()
        if k == "op":
            if s == "{":
                return self.block()
            if s == ";":
                self.i += 1
                return
        if k == "id":
            if self.peek(1) == ":" and s != "default" and self.kind(1) == "op":
                self.i += 2
                if self.at("}"):
                    return
                return self.statement()
            if s == "if":
                self.i += 1
                self.eat("(")
                self.zero(self.expression())
                self.eat(")")
                self.statement()
                if self.took("else"):
                    self.statement()
                return
            if s == "while":
                self.i += 1
                self.eat("(")
                self.zero(self.expression())
                self.eat(")")
                return self.statement()
            if s == "do":
                self.i += 1
                self.statement()
                self.eat("while")
                self.eat("(")
                self.zero(self.expression())
                self.eat(")")
                self.eat(";")
                return
            if s == "for":
                self.i += 1
                self.eat("(")
                if not self.at(";"):
                    self.value(self.expression())
                self.eat(";")
                if not self.at(";"):
                    self.zero(self.expression())
                self.eat(";")
                if not self.at(")"):
                    self.value(self.expression())
                self.eat(")")
                return self.statement()
            if s == "switch":
                self.i += 1
                self.eat("(")
                self.fail(self.value(self.expression()))         # S8
                self.eat(")")
                return self.statement()
            if s == "case":
                self.i += 1
                self.conditional()
                self.eat(":")
                if self.at("}"):
                    return
                return self.statement()
            if s == "default":
                self.i += 1
                self.eat(":")
                if self.at("}"):
                    return
                return self.statement()
            if s == "return":
                self.i += 1
                if not self.at(";"):
                    e = self.expression()
                    t = self.value(e)
                    if self.ret != VOID:
                        self.convert(e, t, self.ret, "return")
                self.eat(";")
                return
            if s == "goto":
                self.i += 1
                self.next()
                self.eat(";")
                return
            if s in ("break", "continue"):
                self.i += 1
                self.eat(";")
                return
            if s in ("asm", "typedef", "enum", "struct", "union"):
                raise Bail(s)
        self.value(self.expression())
        self.eat(";")

    # ---- expressions: the tree
    def expression(self):
        e = self.assignment()
        while self.took(","):
            e = ("comma", e, self.assignment())
        return e

    def assignment(self):
        e = self.conditional()
        if self.kind() == "op" and self.peek() in ASSIGN:
            op = self.next()
            return ("asg", op, e, self.assignment())
        return e

    def conditional(self):
        e = self.binary(0)
        if self.took("?"):
            a = self.expression()
            self.eat(":")
            return ("cond", e, a, self.conditional())
        return e

    def binary(self, level):
        if level == len(BINARY):
            return self.unary()
        e = self.binary(level + 1)
        ops = BINARY[level]
        while self.kind() == "op" and self.peek() in ops:
            op = self.next()
            e = ("bin", op, e, self.binary(level + 1))
        return e

    def unary(self):
        k, s = self.kind(), self.peek()
        if k == "op":
            if s in ("-", "+", "~", "!", "*", "&"):
                self.i += 1
                e = self.unary()
                if s == "-" and e[0] == "num" and e[1] is not None:
                    return ("num", -e[1], e[2])
                return ("un", s, e)
            if s in ("++", "--"):
                self.i += 1
                return ("pre", s, self.unary())
            if s == "(" and self.kind(1) == "id" and self.peek(1) in TYPEISH:
                self.i += 1
                t = self.typename()
                self.eat(")")
                return ("cast", t, self.unary())
        elif k == "id" and s == "sizeof":
            self.i += 1
            if self.at("(") and self.kind(1) == "id" and self.peek(1) in TYPEISH:
                self.i += 1
                self.typename()
                self.eat(")")
            else:
                self.unary()
            return ("sizeof",)
        return self.postfix()

    def postfix(self):
        k, s = self.kind(), self.next()
        if k == "id":
            if s == "MK_FP" and self.at("("):
                self.i += 1
                a = self.assignment()
                self.eat(",")
                b = self.assignment()
                self.eat(")")
                e = ("mkfp", a, b)
            elif s in TYPEISH or s in STORAGE:
                raise Bail(f"{s} in an expression")
            else:
                e = ("id", s)
        elif k == "num":
            e = self.number(s)
        elif k == "chr":
            e = ("num", None, INT)
        elif k == "flt":
            e = ("flt",)
        elif k == "str":
            while self.kind() == "str":
                self.i += 1
            e = ("str",)
        elif k == "op" and s == "(":
            e = self.expression()
            self.eat(")")
        else:
            raise Bail(f"expression expected at {self.toks[self.i - 1][2]}")
        while True:
            if self.took("("):
                args = []
                if not self.at(")"):
                    while True:
                        args.append(self.assignment())
                        if not self.took(","):
                            break
                self.eat(")")
                e = ("call", e, args)
            elif self.took("["):
                i = self.expression()
                self.eat("]")
                e = ("idx", e, i)
            elif self.at(".") or self.at("->"):
                op = self.next()
                if self.kind() != "id":
                    raise Bail("member")
                e = ("dot" if op == "." else "arrow", e, self.next())
            elif self.at("++") or self.at("--"):
                e = ("post", self.next(), e)
            else:
                return e

    @staticmethod
    def number(s):
        """a constant as TCC's scanner types it: int, then unsigned for an octal or
        hexadecimal one, then long"""
        body = s.rstrip("uUlL")
        suffix = s[len(body):].lower()
        v = int(body, 16) if body[:2].lower() == "0x" else int(body, 8) if \
            body[0] == "0" and len(body) > 1 else int(body)
        decimal = body[0] != "0" or body == "0"
        if "l" in suffix or v > 0xFFFF:
            t = ULONG if "u" in suffix or v > 0x7FFFFFFF else LONG
        elif "u" in suffix:
            t = UINT
        elif v > 0x7FFF:
            t = LONG if decimal else UINT
        else:
            t = INT
        return ("num", v, t)

    # ---- expressions: the types
    def value(self, e):
        """the type of e as a value (an array is its address), its sites checked"""
        t = self.type(e)
        if t and t[0] == "a":
            return ("p", "def", t[1])
        if t and t[0] == "f":
            return ("p", "def", t)
        return t

    def convert(self, e, t, to, where=None):
        """e of type t converted as an assignment does it; where: "name" on the right of = to a
        name, "=" to something else, "return", one of + - & | ^ as its operand, or None"""
        if t is None or to is None:
            return self.fail(t, to)
        if t[0] != "i" or to[0] != "i":
            if t[0] != "i" and to[0] != "i":
                if to_function(t) or to_function(to):
                    self.apart(t, to)        # pointers to functions of two types: an error
                return                       # to data: a warning at most (exprpars.c:911)
            return self.fail(t, to)          # S3, and what is not followed
        if to[1] > t[1]:
            if t[1] == 2:
                self.fail(t)                 # S3
            return
        if to[1] < t[1] or to[1] != 2:
            return
        if not t[3] and not to[3]:
            return
        if t[2] and to[2]:
            return
        if not t[2] and not to[2] and t[3] == to[3]:
            return
        # the two kinds differ under some signs and not under others
        if names_memory(e) or small(e):
            return
        if constant(e):
            return self.fail(t, to)          # S9: -1 is 65535 as unsigned, another constant
        if where and e[0] not in ("comma", "cond") and self.settled(e):
            if where in ("name", "return") or plain(e) and (
                    where == "=" or FAMILY.get(e[1], 0) != FAMILY.get(where, 1)):
                return
        self.fail(t, to)

    def usual(self, a, ta, b, tb, promote, op=None):
        """the type two integer operands meet in (exprpars.c:1101: the one of the greater kind,
        after the promotion of chars where the operator has it), each converted to it"""
        if ta is None or tb is None or ta[0] != "i" or tb[0] != "i":
            if ta and tb and ta[0] in "id" and tb[0] in "id" and not deps(ta) and not deps(tb):
                return ("d",)
            return self.unknown(ta, tb)
        if promote:
            if ta[1] == 1:
                ta = INT
            if tb[1] == 1:
                tb = INT
        if ta[1] == 4 or tb[1] == 4:
            self.fail(ta, tb)                # S3: the other one is widened
            return ULONG if (ta[1] == 4 and ta[2]) or (tb[1] == 4 and tb[2]) else LONG
        if ta[1] == 1 and tb[1] == 1:
            return ("i", 1, ta[2] or tb[2], NONE)
        if (ta[1] == 2 and ta[2]) or (tb[1] == 2 and tb[2]):
            r = UINT
        else:
            r = ("i", 2, False, (ta[3] if ta[1] == 2 else NONE) | (tb[3] if tb[1] == 2 else NONE))
        self.convert(a, ta, r, op)
        self.convert(b, tb, r, op)
        return r

    def index(self, e, t, p):
        """e of type t added to the pointer p or indexing it (S6)"""
        if t is None or t[0] != "i":
            return self.fail(t)
        if t[3] and (not names_memory(e) or p[1] == "huge"):
            self.fail(t)

    def zero(self, e, t=False):
        """e tested against zero (S4)"""
        if t is False:
            t = self.value(e)
        if deps(t):
            if e[0] in ("pre", "comma", "cond") or \
                    e[0] == "bin" and e[1] in ("+", "-", "|", "^") or \
                    e[0] == "asg" and e[1] in ("+=", "-=", "&=", "|=", "^="):
                self.fail(t)
        return t

    def type(self, e):
        k = e[0]
        if k == "id":
            return self.lookup(e[1])
        if k == "num":
            return e[2]
        if k == "str":
            return ("a", CHAR)
        if k == "flt":
            return ("d",)
        if k == "sizeof":
            return UINT
        if k == "call":
            return self.call(e)
        if k == "idx":
            ta, ti = self.value(e[1]), self.value(e[2])
            if ta and ta[0] == "p":
                self.index(e[2], ti, ta)
                return ta[2]
            if ti and ti[0] == "p":
                self.index(e[1], ta, ti)
                return ti[2]
            return self.unknown(ta, ti)
        if k in ("dot", "arrow"):
            t = self.type(e[1]) if k == "dot" else self.value(e[1])
            if k == "arrow":
                if not t or t[0] != "p":
                    return self.unknown(t)
                t = t[2]
            if not t or t[0] != "s" or t[1] not in self.structs:
                return self.unknown(t)
            return self.structs[t[1]].get(e[2])
        if k in ("post", "pre"):
            return self.type(e[2])
        if k == "un":
            op = e[1]
            if op == "!":
                self.zero(e[2])
                return INT
            if op == "&":
                return ("p", "def", self.type(e[2]))
            t = self.value(e[2])
            if op == "*":
                if not t or t[0] != "p":
                    return self.unknown(t)
                return t[2]
            if t and t[0] == "i" and t[1] == 1:
                return INT
            if t and t[0] not in "id":
                return self.unknown(t)
            return t
        if k == "cast":
            to, t = e[1], self.value(e[2])
            if deps(t):
                if to[0] == "i":
                    if to[1] == 4 or to[1] == 2 and not names_memory(e[2]):
                        self.fail(t)
                elif not (to[0] == "p" and to[1] in ("near", "_seg")):
                    self.fail(t)
            return to
        if k == "mkfp":
            self.value(e[1])
            self.value(e[2])
            return ("p", "far", VOID)
        if k == "comma":
            self.value(e[1])
            return self.value(e[2])
        if k == "cond":
            self.zero(e[1])
            ta, tb = self.value(e[2]), self.value(e[3])
            if ta and tb and ta[0] == "i" and tb[0] == "i":
                return self.usual(e[2], ta, e[3], tb, False)
            if ta is None or tb is None:
                return self.unknown(ta, tb)
            self.fail(ta, tb)
            self.apart(ta, tb)
            return ta if ta[0] != "i" else tb
        if k == "bin":
            return self.binary_type(e)
        if k == "asg":
            return self.assign_type(e)
        raise Bail(k)

    def call(self, e):
        f = e[1]
        if f[0] == "id" and self.lookup(f[1]) is None:
            t = ("f", INT, None, False, None)        # not declared: int f()
            self.implicit.add(f[1])
        else:
            t = self.value(f)
            if t and t[0] == "p" and t[2] and t[2][0] == "f":
                t = t[2]
        if not t or t[0] != "f":
            for a in e[2]:
                self.fail(self.value(a))
            return None
        params = t[2]
        for n, a in enumerate(e[2]):
            ta = self.value(a)
            if params is not None and n < len(params):
                self.convert(a, ta, params[n])
            elif params is not None and not t[3]:
                self.fail(ta)
        return t[1]

    def binary_type(self, e):
        op, a, b = e[1], e[2], e[3]
        if op in ("&&", "||"):
            self.zero(a)
            self.zero(b)
            return INT
        ta, tb = self.value(a), self.value(b)
        pa, pb = bool(ta) and ta[0] == "p", bool(tb) and tb[0] == "p"
        if op in ("==", "!=", "<", ">", "<=", ">="):
            if op in ("==", "!="):
                if b[0] == "num" and b[1] == 0:
                    self.zero(a, ta)
                if a[0] == "num" and a[1] == 0:
                    self.zero(b, tb)
            if pa or pb:
                self.fail(ta, tb)
                self.apart(ta, tb)
                return INT
            self.usual(a, ta, b, tb, False)
            if op not in ("==", "!="):
                self.fail(ta, tb)            # S2
            return INT
        if op in ("+", "-"):
            if pa and pb:
                self.apart(ta, tb)
                return INT if op == "-" and ta[1] != "huge" else None
            if pa:
                self.index(b, tb, ta)
                return ta
            if pb:
                self.index(a, ta, tb)
                return tb if op == "+" else None
            r = self.usual(a, ta, b, tb, True, op)
            if op == "-" and constant(b):
                self.fail(r)                 # S5
            return r
        if pa or pb:
            return self.unknown(ta, tb)
        if op in ("<<", ">>"):
            if ta is None or tb is None or ta[0] != "i" or tb[0] != "i":
                return self.unknown(ta, tb)
            if tb[3] and not names_memory(b):
                self.fail(tb)
            if op == ">>":
                self.fail(ta)                # S1
            return INT if ta[1] == 1 else ta
        r = self.usual(a, ta, b, tb, op in ("*", "/", "%"), op if op in "&|^" else None)
        if op in ("/", "%"):
            self.fail(ta, tb, r)             # S1
        elif op == "*":
            if deps(ta) and constant(b) and not small(b):
                self.fail(ta)                # S9
            if deps(tb) and constant(a) and not small(a):
                self.fail(tb)
        return r

    def assign_type(self, e):
        op, a, b = e[1], e[2], e[3]
        ta, tb = self.type(a), self.value(b)
        if ta and ta[0] in "af":
            return self.unknown(ta, tb)
        if op == "=":
            self.convert(b, tb, ta, "name" if a[0] == "id" else "=")
            return ta
        if ta is None or tb is None:
            return self.unknown(ta, tb)
        if ta[0] == "p":
            if op in ("+=", "-="):
                self.index(b, tb, ta)
            else:
                self.fail(tb)
            return ta
        if ta[0] != "i" or tb[0] != "i":
            self.fail(ta, tb)
            return ta
        if op in ("<<=", ">>="):
            if tb[3] and not names_memory(b):
                self.fail(tb)
            if op == ">>=":
                self.fail(ta)                # S1
            return ta
        if op in ("/=", "%="):
            self.fail(ta, tb)                # S1
            return ta
        da, db = ta[3], tb[3]
        if ta[1] == 4:
            self.fail(tb)                    # S3
        elif ta[1] == 1:
            if db and not names_memory(b):
                self.fail(tb)
        elif tb[1] == 4:
            self.fail(ta)                    # S7: always rewritten, and x widened
        elif tb[1] == 2:
            # rewritten where y is unsigned and x is not (S7)
            never = ta[2] or (not tb[2] and db <= da)
            always = tb[2] and not ta[2] and not da
            if not never and not always:
                self.fail(ta, tb)
            elif never and (da or db):
                if constant(b):
                    if not small(b):
                        self.fail(ta)        # S9, and the forms of += 1
                elif not names_memory(b) and not (ta[2] and tb[2]) and \
                        not (not ta[2] and not tb[2] and da == db):
                    self.fail(ta, tb)
        return ta

    # ---- the folder
    def settled(self, e):
        """does the folder leave e as it finds it at a second pass?  It does not look again at
        what a regrouping gives (constfld.c:663-), so: no operator over one of its own family,
        index and member counted as the sums they are, no scaling of a sum or product, nothing
        of constants alone, none of the cases that return an operand.  Asked once for each
        expression: it asks for the types of its operands, and they ask this of theirs"""
        got = self.once.get(("settled", id(e)))
        if got is None:
            got = self.once["settled", id(e)] = e, self._settled(e)
        return got[1]

    def _settled(self, e):
        k = e[0]
        if k in ("id", "num", "str", "sizeof", "flt"):
            return True
        if k == "cast":
            return True                      # the folder stops there in both (constfld.c:231)
        if k in ("comma", "mkfp"):
            return False
        if k == "cond":
            return not constant(e[1]) and all(self.settled(x) for x in e[1:])
        if k == "call":
            return self.settled(e[1]) and all(self.settled(x) for x in e[2])
        if k in ("post", "pre"):
            return e[2][0] == "id"
        if k == "un":
            x = e[2]
            if e[1] == "&":
                return x[0] == "id"
            if e[1] == "*":
                return x[0] not in ("un", "num") and self.settled(x)
            if e[1] == "!":
                return x[0] == "id"
            return x[0] not in ("un", "num", "sizeof") and self.settled(x)
        if k == "idx":
            a, i = e[1], e[2]
            if a[0] not in ("id", "arrow", "call") or not self.settled(a):
                return False
            return i[0] in ("id", "num", "arrow", "call") and self.settled(i)
        if k == "dot":
            return e[1][0] == "id"
        if k == "arrow":
            return e[1][0] in ("id", "arrow", "call", "idx") and self.settled(e[1])
        if k == "asg":
            return self.settled(e[2]) and self.settled(e[3])
        if k == "bin":
            op, a, b = e[1], e[2], e[3]
            ca, cb = constant(a), constant(b)
            if ca and cb:
                return False
            if op in ("+", "-", "*", "/", "%"):          # x + 0, x * 1: an operand comes back
                for x in (a, b):
                    if x[0] == "num" and x[1] in ((0, None) if op in "+-" else (0, 1, None)):
                        return False
            if op in ("==", "!=") and (ca and b[0] != "id" or cb and a[0] != "id"):
                return False
            fam = FAMILY.get(op)
            for x in (a, b):
                if fam and x[0] == "bin" and FAMILY.get(x[1]) == fam:
                    return False
                if fam == "+" and (x[0] in ("asg", "cond") or x[0] == "un" and x[1] != "*"):
                    return False
                if fam == "*" and x[0] == "bin" and FAMILY.get(x[1]) in ("+", "*"):
                    return False
                if not self.settled(x):
                    return False
            if fam == "+":
                # p + i is p + i * size: only names and constants are scaled without a sum
                ta, tb = self.quiet(a), self.quiet(b)
                if ta is None or tb is None or ta[0] != "i" or tb[0] != "i":
                    for x, t in ((a, ta), (b, tb)):
                        if (t is None or t[0] == "i") and x[0] not in ("id", "num"):
                            return False
            return True
        return False

    def quiet(self, e):
        """the type of e, nothing noted"""
        got = self.once.get(("type", id(e)))
        if got is None:
            bad = set(self.bad)
            try:
                got = self.once["type", id(e)] = e, self.value(e)
            finally:
                self.bad = bad
        return got[1]

    def run(self):
        while self.kind() != "end":
            self.external()
        return self


def read(text):
    """-> (where the open types are written, the numbers of those whose sign is read) or None"""
    try:
        r = Reader(text).run()
    except (Bail, RecursionError):
        return None
    return r.spans, r.bad


def same(text, opts=()):
    """the text with `int` for each int or unsigned of a declaration whose sign TCC reads
    nowhere, or None where nothing can be said"""
    if any(o in OPTS_OUT or o.startswith("-v") for o in opts):
        return None
    got = read(text)
    if got is None:
        return None
    spans, bad = got
    out, at = [], 0
    for n, (a, b) in sorted(enumerate(spans), key=lambda x: x[1]):
        if n in bad:
            continue
        out.append(text[at:a])
        out.append("int")
        at = b
    out.append(text[at:])
    return "".join(out)
