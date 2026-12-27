"""Generate the inverse dictionary (docs/DICTIONARY.md): C fragments drawn from
tools/grammar.toml, each compiled in a function of its own between calls that mark where it
starts and ends, many functions to a file, in parallel; the fragment's bytes cut out between
the marks, normalised (tools/dictlib.py) and stored in SQLite.

    python3 tools/gendict.py [--limit 220000] [--seed 1] [--depth 2] [--optset bumpyz,uw2]
                             [--db build/dict.sqlite] [--batch 200] [--jobs N]

Needs iced-x86 (the .venv of borland-reborn has it)."""
import argparse
import array
import itertools
import json
import math
import multiprocessing as mp
import os
import random
import re
import resource
import sqlite3
import sys
import time
import tomllib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import tcclib  # noqa: E402

GRAMMAR = HERE / "grammar.toml"
BUILD = HERE.parent / "build"
LETTERS = "abcdefgh"

# what a fragment is.  Whole statements or conditions stand alone; the others are a part of
# a statement, joined by tools/fit.py: an argument's push, a call after its pushes, a value
# left in AX (or DX:AX).  leg: a condition after the && of another (chars are compared
# another way there).
KINDS = ("stmt", "head", "back", "leg", "legback", "ret", "switch", "arg", "argc", "call",
         "callend")
ALONE = {"stmt", "head", "back", "leg", "legback", "switch"}
# how it starts: from nothing, with a value in AX ($), with a pointer in ES:BX or BX, both
STARTS = ("plain", "hold", "live", "both")


def kind_bit(kind, start):
    return 1 << (KINDS.index(kind) * len(STARTS) + STARTS.index(start))


def load_grammar(path=GRAMMAR):
    g = tomllib.loads(Path(path).read_text())
    g["members"] = {}
    g["structsize"] = {}
    for tag, mem in g["structs"].items():
        off, out = 0, {}
        for m, t in mem.items():
            out[m] = (t, off)
            off += g["types"][t]["size"]
        g["members"][tag], g["structsize"][tag] = out, off
    return g


# ---- typing ----

class Types:
    def __init__(self, g):
        self.t = g["types"] if g else {}

    def cls(self, t):
        return self.t[t]["cls"]

    def elem(self, t):
        return self.t[t].get("elem")

    @staticmethod
    def promote(t):
        return {"c": "i", "uc": "i"}.get(t, t)

    def usual(self, a, b):
        a, b = self.promote(a), self.promote(b)
        for t in ("ul", "l", "u"):
            if t in (a, b):
                return t
        return "i"

    def arith(self, t):
        return self.cls(t) in ("i", "l")

    def binary(self, op, a, b):
        """the type of a op b (operands: Op), None when it is not C or changes nothing"""
        ta, tb = a.type, b.type
        k = b.text.rstrip("L") if b.const else None
        if k == "0" or k == "1" and op in "*/%" or k == "-1" and op in "&|*/%" or \
                a.const and a.text.rstrip("L") == "0":
            return None
        if self.arith(ta) and self.arith(tb):
            if op in ("<<", ">>"):
                return self.promote(ta) if self.cls(tb) == "i" and b.text not in \
                    ("-1", "300", "100000L") else None
            return self.usual(ta, tb)
        if op == "+" and self.cls(ta) == "p" and self.cls(tb) == "i":
            return ta
        if op == "+" and self.cls(ta) == "i" and self.cls(tb) == "p":
            return tb
        if op == "-" and self.cls(ta) == "p" and self.cls(tb) == "i":
            return ta
        if op == "-" and ta == tb and self.cls(ta) == "p":
            return "i"
        return None

    def compare(self, a, b):
        if self.arith(a.type) and self.arith(b.type):
            return not a.const
        return self.cls(a.type) in ("p", "sp") and (a.type == b.type or b.text == "0")

    def assign(self, lt, e):
        if self.arith(lt) and self.arith(e.type):
            return True
        return self.cls(lt) in ("p", "sp") and (lt == e.type or e.text == "0")

    def opassign(self, op, lt, e):
        if self.arith(lt) and self.arith(e.type):
            if op in "*/%" and {lt, e.type} == {"c", "uc"}:
                return False                 # TCC: "Irreducible expression tree" (a bug)
            return self.binary(op, Op("", (), lt), e) is not None
        return self.cls(lt) == "p" and op in ("+", "-") and self.cls(e.type) == "i"


class Op:
    """an operand or expression: text with {0}, {1}... for its variables, their (type,
    storage), its type, constant?, composite?, and the type of $ when it has one"""
    __slots__ = ("text", "slots", "type", "const", "comp", "hold")

    def __init__(self, text, slots, type_, const=False, comp=False, hold=None):
        self.text, self.slots, self.type = text, tuple(slots), type_
        self.const, self.comp, self.hold = const, comp, hold

    def par(self):
        """for use as an operand of an operator"""
        return Op(f"({self.text})", self.slots, self.type, self.const, False, self.hold) \
            if self.comp else self


class Reject(Exception):
    pass


def join(fmt, ops, type_=None, comp=False, const=False):
    """fmt with %s for each operand (%% for the operator %), their variables renumbered"""
    texts, slots, hold = [], [], None
    for o in ops:
        n = len(slots)
        texts.append(re.sub(r"\{(\d+)\}", lambda m: "{%d}" % (int(m[1]) + n), o.text)
                     if n else o.text)
        slots += o.slots
        if o.hold:
            if hold:
                raise Reject
            hold = o.hold
    return Op(fmt % tuple(texts), slots, type_, const, comp, hold)


def infix(op, a, b, type_):
    return join("%s " + op.replace("%", "%%") + " %s", [a.par(), b.par()], type_, comp=True)


# ---- places: what a C operand can be ----

class Places:
    """the simple operands: variables, and what one pointer, member or index away from them
    is (lists of Op)"""
    def __init__(self, g):
        T = self.T = Types(g)
        self.g = g
        regs = g["registers"]["types"]

        def variables(classes):
            return [Op("{0}", [(t, s)], t) for t in g["types"]
                    for s, cl in g["storages"].items()
                    if T.cls(t) in cl and T.cls(t) in classes and (s != "r" or t in regs)]
        self.vars = variables(("i", "l", "p"))
        ptr = variables(("p", "sp"))
        idx = [Op("{0}", [x], x[0]) for x in (("i", "g"), ("i", "a"), ("i", "r"), ("uc", "g"),
                                              ("uc", "a"), ("c", "a"))]
        self.deref = [self.at(p) for p in ptr if T.cls(p.type) == "p"]
        self.member = [self.arrow(p, m) for p in ptr if T.cls(p.type) == "sp"
                       for m in g["members"][T.elem(p.type)]]
        arr = variables(("ar",))
        self.index = [x for a in arr for i in idx for x in self.element(a, i)]
        # tables: a->t[b][c], a[b][c]
        two = [Op("{0}", [x], x[0]) for x in (("i", "a"), ("i", "r"), ("uc", "a"), ("uc", "g"))]
        self.grid = [join("%s" + m + "[%s][%s]", [t, x, y], e)
                     for t, m, e in [(w, "->" + k, T.elem(kt)) for w in variables(("wp",))
                                     for k, (kt, _) in g["members"]["W"].items()] +
                     [(w, "", T.elem(w.type)) for w in variables(("m",))]
                     for x in two for y in two]
        self.structs = variables(("st",))
        self.pindex = [x for p in ptr if T.cls(p.type) == "p" for i in idx
                       for x in self.element(p, i)]
        self.pindex += [x for p in ptr if T.cls(p.type) == "sp" and p.slots[0][1] != "r"
                        for i in idx for x in self.element(p, i)]
        # through a value in AX: an index, a pointer
        hi = Op("$", (), "i", hold="i")
        self.held = [x for a in arr for x in self.element(a, hi) if a.slots[0][1] == "g"]
        self.held += [x for p in ptr if p.slots[0][1] != "r"
                      for x in self.element(p, hi)]
        for t in g["types"]:
            if T.cls(t) == "p":
                self.held.append(self.at(Op("$", (), t, hold=t)))
            elif T.cls(t) == "sp":
                self.held += [self.arrow(Op("$", (), t, hold=t), m)
                              for m in g["members"][T.elem(t)]]
        self.hold = [Op("$", (), t, hold=t) for t in g["types"] if T.cls(t) in ("i", "l", "p")]
        self.addr = [Op("&{0}", [(t, s)], p, comp=True) for t, p in
                     (("uc", "up"), ("i", "fp"), ("l", "lp")) for s in "ga"]
        # &p->m and &x[i], as far pointers; not of what a near pointer or a register reaches
        self.addr += [join("&%s", [x], {"uc": "up", "c": "cp", "i": "fp"}[x.type], comp=True)
                      for x in self.member + self.index + self.pindex
                      if x.type in ("uc", "c", "i") and x.slots[0][0][0] != "n"]
        self.simple = self.vars + self.deref + self.member + self.index + self.pindex
        self.consts = [Op(k, (), c, const=True) for c in ("i", "l") for k in g["constants"][c]]
        self.iconst = [k for k in self.consts if k.type == "i"]

    def at(self, p):
        return join("%s[0]", [p], self.T.elem(p.type))

    def arrow(self, p, m):
        return join("%s->" + m, [p], self.g["members"][self.T.elem(p.type)][m][0])

    def element(self, a, i):
        e = self.T.elem(a.type)
        if e in self.g["members"]:
            return [join("%s[%s]." + m, [a, i], t) for m, (t, _) in self.g["members"][e].items()]
        return [join("%s[%s]", [a, i], e)]


# ---- fragments ----

def make_fragment(form, kind, op, live=None, layout=None):
    """a fragment from an Op whose text is the whole piece.  ctx lists what the piece needs
    declared: `k:kind`, `$:type` (a value of that type is in AX), `live:a` (the pointer a is
    in ES:BX or BX), the variables name:type:storage, and `ret:type` of a value or argument"""
    slots = [(LETTERS[n], t, s) for n, (t, s) in enumerate(op.slots)] \
        if len(op.slots) <= len(LETTERS) else None
    if slots is None or sum(s[2] == "r" for s in slots) > 2:
        return None
    c = re.sub(r"\{(\d+)\}", lambda m: LETTERS[int(m[1])], op.text)
    ctx = [f"k:{kind}"] + ([f"$:{op.hold}"] if op.hold else []) + \
        ([f"live:{live}"] if live else []) + [":".join(s) for s in slots]
    typed = kind in ("ret", "arg", "argc")
    if typed:
        ctx.append(f"ret:{op.type}")
    return {"form": form, "kind": kind, "c": c, "ctx": " ".join(ctx), "slots": slots,
            "hold": op.hold, "live": live, "ret": op.type if typed else None,
            "free": None, "via": None, "layout": layout or {}}


def twin(f):
    """the same piece in the other surroundings that change its code, or None:
    - free:1, SI and DI hold no register variable, for a piece that uses two addresses or
      more at once: TCC then takes them for scratch (RULES.md, R-038);
    - via:1, $ is a variable the statement before assigned and AX still has, and not a value
      the statement itself computes first: a pointer may then be loaded before it is used"""
    if f["hold"] in ("i", "u", "c", "uc") and f["kind"] in ("stmt", "head"):
        flag = "via:1"
    elif len(re.findall(r"\[|->", f["c"])) < 2 or f["kind"].startswith("call"):
        return None
    else:
        flag = "free:1"
    return from_c(f["c"], f"{f['ctx']} {flag}") | {"form": f["form"]}


def start_of(f):
    return ("both" if f["live"] else "hold") if f["hold"] else "live" if f["live"] else "plain"


def from_c(c, ctx, layout=None):
    """a fragment from its C (variables a, b, ...) and context string"""
    f = {"form": "given", "kind": "stmt", "c": c, "ctx": ctx, "slots": [], "hold": None,
         "live": None, "ret": None, "free": None, "via": None, "layout": layout or {}}
    for item in ctx.split():
        k, v = item.split(":", 1)
        if ":" in v:
            f["slots"].append((k,) + tuple(v.split(":")))
        else:
            f[{"k": "kind", "$": "hold"}.get(k, k)] = v
    return f


def core_fragments(g, seed, cap=None):
    """every fragment of the core forms (grammar.toml [core]), each form capped"""
    P = Places(g)
    T = P.T
    rng = random.Random(seed)
    BIN, REL = g["ops"]["binary"], g["ops"]["compare"]
    svars = [v for v in P.vars if T.cls(v.type) in ("i", "l")]
    cvars = [v for v in svars if T.cls(v.type) == "i"]
    near = [x for x in P.index + P.pindex if x.type in ("uc", "i") and "." not in x.text and
            all(t in ("uc", "i", "uca", "ia", "up", "fp") for t, _ in x.slots) and
            x.slots[0][1] + x.slots[1][1] not in ("ag", "gg")]
    near += [x for x in P.deref + P.member if x.type in ("uc", "i") and
             x.slots[0][0] in ("up", "fp", "fsp")]
    ptrs = [v for v in P.vars + P.member + P.deref if T.cls(v.type) == "p"]
    places = P.simple + P.held

    def basic(x):
        if isinstance(x, tuple):
            return all(map(basic, x))
        return not isinstance(x, Op) or x.const or x.text in ("{0}", "$", "&{0}")

    def binop(op, a, b):
        t = T.binary(op, a, b)
        if t is None or a.const and b.const:
            raise Reject
        return infix(op, a, b, t)

    def cond(op, a, b):
        if not T.compare(a, b):
            raise Reject
        if b.text == "0" and op in ("==", "!="):       # if (a), if (!a): the same code
            return a if op == "!=" else join("!%s", [a.par()], "i")
        return infix(op, a, b, "i")

    def rel(op, a, b):
        if not T.compare(a, b):
            raise Reject
        return infix(op, a, b, "i")

    def assign(a, b):
        if not T.assign(a.type, b):
            raise Reject
        return join("%s = %s;", [a, b])

    def opassign(op, a, b):
        if not T.opassign(op, a.type, b):
            raise Reject
        return join("%s " + op.replace("%", "%%") + "= %s;", [a, b])

    def head(x):
        return join("if (%s) {", [x])

    def back(x):
        return join("do ... while (%s);", [x])

    def ret(x, t=None):
        if T.cls(x.type) == "sp":
            raise Reject
        return join("return %s;", [x], t or x.type)

    def chain(a, b, c):
        if not T.assign(b.type, c) or not T.assign(a.type, b):
            raise Reject
        return join("%s = %s = %s;", [a, b, c])

    def test(a, b, opc):                     # if ((a = b) rel c)
        op, c = opc
        if not T.assign(a.type, b) or not T.compare(a, c):
            raise Reject
        x = join("(%s = %s)", [a, b], a.type)
        return head(x if op == "!=" and c.text == "0" else infix(op, x, c, "i"))

    def same(a, op, b, how):                 # a = a op b
        t = T.binary(op, a, b)
        if t is None or not T.assign(a.type, Op("x", (), t)):
            raise Reject
        x = Op(a.text, (), a.type)           # the same variables: numbered from 0
        y = join("%s", [b])
        y = Op(re.sub(r"\{(\d+)\}", lambda m: "{%d}" % (int(m[1]) + len(a.slots)), y.text),
               (), b.type, b.const, hold=b.hold)
        return Op(join("%s = %s;", [x, infix(op, x, y, t)]).text, a.slots + b.slots, None,
                  hold=b.hold)

    def pairs(lst):
        return [(a, b) for a in lst for b in lst if a.type == b.type and T.cls(a.type) == "p"]

    def rop(kind, op, k, x):
        e = binop(op, k, x)
        if kind not in ("arg", "ret", "head"):
            return "stmt", assign(kind, e)
        return kind, {"arg": arg, "ret": ret}[kind](e) if kind != "head" else head(e)

    def grid(how, a, v, k, op):
        if how in ("to", "from"):
            return "stmt", assign(a, v) if how == "to" else assign(v, a)
        if how == "const":
            return "stmt", assign(a, k)
        if how == "op":
            return "stmt", opassign("+", a, k)
        if how == "head":
            return "head", head(cond(op, a, k))
        if how.startswith("arg"):
            return how, arg(a)
        return "ret", ret(a, "i" if how == "wide" else None)

    def select(kind, a, op, b, x, y):
        c = cond(op, a, b)
        if x.type != y.type or x.text == y.text:
            raise Reject
        e = join("%s ? %s : %s", [c, x, y], x.type, comp=True)
        return arg(e) if kind.startswith("arg") else ret(e) if kind == "ret" else \
            assign(Op("{0}", [("uc" if x.type in ("c", "uc") else "i", "a")], "i"), e)

    def arg(x):
        return join("arg(%s)", [x], x.type)

    def shift(kind, op, x):                  # by 3: the most that is done one by one
        k = Op("3", (), "i", const=True)
        if kind == "stmt":
            if x.text == "$":
                return kind, assign(Op("{0}", [("i", "g")], "i"), binop(op, x, k))
            return kind, opassign(op, x, k)
        return kind, (arg if kind == "arg" else ret)(binop(op, x, k))

    spec = {
        "copy": ("stmt", None, assign),
        "const": ("stmt", [places, P.consts], assign),
        "hold": ("stmt", [P.simple, P.hold], assign),
        "opassign_k": ("stmt", [BIN, places, P.consts], opassign),
        "opassign": ("stmt", [BIN, P.simple, svars + P.hold], opassign),
        "incdec": ("stmt", [["%s++;", "%s--;"], places], lambda f, a: join(f, [a])),
        "head_k": ("head", [REL, P.simple, [k for k in P.consts if k.text.rstrip("L") in
                                            ("0", "5", "300", "100000")]],
                   lambda o, a, b: head(cond(o, a, b))),
        "head": ("head", [REL, P.simple, P.vars], lambda o, a, b: head(cond(o, a, b))),
        "head_hold": ("head", [REL, P.hold + P.held, P.consts + P.simple],
                      lambda o, a, b: head(cond(o, a, b))),
        "back": ("back", [REL, P.simple + P.hold + P.held, P.iconst + cvars],
                 lambda o, a, b: back(cond(o, a, b))),
        "arg": ("arg", [P.simple + P.held + P.hold + P.consts + P.addr +
                        [Op("fw", (), "fn", const=True)]], arg),
        "arg_op": ("arg", [BIN, P.simple + P.hold, P.iconst + cvars],
                   lambda o, a, b: arg(binop(o, a, b))),
        "ret": ("ret", [P.simple + P.held + P.consts + P.addr], ret),
        "ret_op_k": ("ret", [BIN, P.simple, P.consts], lambda o, a, b: ret(binop(o, a, b))),
        "ret_op": ("ret", [BIN, P.simple, svars], lambda o, a, b: ret(binop(o, a, b))),
        "ret_hold_k": ("ret", [BIN, P.hold, P.consts], lambda o, a, b: ret(binop(o, a, b))),
        "ret_hold": ("ret", [BIN, P.hold, P.simple],
                     lambda o, a, b: ret(binop(o, a, b))),
        "ret_rel": ("ret", [REL, P.simple + P.hold, P.consts + P.vars],
                    lambda o, a, b: ret(rel(o, a, b))),
        "ret_wide": ("ret", [[x for x in P.simple + P.held if x.type in ("c", "uc")]],
                     lambda x: ret(x, "i")),
        "ret_byte": ("ret", [P.iconst, ["c", "uc"]], ret),
        "chain": ("stmt", [cvars + P.member + P.deref, cvars + P.member + P.deref,
                           P.iconst + P.hold + cvars + P.member + P.deref + P.index], chain),
        "copyp": ("stmt", [[p for p in pairs(P.simple + P.held) if basic(p[0]) or basic(p[1])]],
                  lambda p: assign(*p)),
        "copyx": ("stmt", [near, near], assign),
        "hold_op": ("stmt", [svars + [x for x in P.member + P.deref if T.cls(x.type) == "i"],
                             ["+", "-", "&", "|", "<<", ">>"],
                             [h for h in P.hold if T.cls(h.type) == "i"],
                             [k for k in P.iconst if k.text in ("1", "2", "5", "300")] +
                             [v for v in cvars if v.type in ("i", "uc") and
                              v.slots[0][1] != "r"]],
                    lambda a, o, b, c: assign(a, binop(o, b, c))),
        "padd": ("stmt", [pairs(ptrs), ["+", "-"], P.iconst + svars],
                 lambda p, o, c: assign(p[0], binop(o, p[1], c))),
        "stcopy": ("stmt", [P.structs, P.structs], lambda a, b: join("%s = %s;", [a, b])),
        "rop": (None, [["arg", "ret", "head"] + [x for x in cvars + P.member if x.type in
                                                 ("i", "uc") and x.slots[0][1] != "r"],
                       ["-", "/", "%", "<<"], P.iconst,
                       P.simple + P.hold], rop),
        "shift": (None, [["ret", "arg", "stmt"], ["<<", ">>"], P.simple + P.hold], shift),
        "grid": (None, [["to", "from", "const", "head", "arg", "argc", "ret", "wide", "op"],
                        P.grid, svars + P.hold, P.iconst, REL], grid),
        "test": ("head", [cvars, P.simple + P.hold + P.held,
                          [(o, k) for o, x in (("!=", "0"), ("==", "0"), ("==", "5"),
                                               ("!=", "5"), ("<", "5"), (">=", "5"),
                                               (">", "5"), ("<=", "5"), ("==", "300"))
                           for k in P.iconst if k.text == x]], test),
        "arg2": ("arg", [P.consts, P.consts],
                 lambda a, b: join("arg(%s, %s)", [a, b], f"{a.type}+{b.type}")),
        "same": ("stmt", [P.simple, BIN, P.iconst + svars, [None]], same),
        "mask": ("head", [P.simple + P.hold, P.iconst, ["%s", "!(%s)"]],
                 lambda a, b, f: head(join(f, [binop("&", a, b)]))),
        "point": ("stmt", [[(a, b) for a in P.vars + P.deref + P.member for b in P.addr
                            if a.type == b.type]], lambda p: assign(*p)),
        "leg": ("leg", [REL, [x for x in P.simple + P.hold if x.type in ("c", "uc")],
                        P.iconst + P.vars], lambda o, a, b: head(cond(o, a, b))),
        "legback": ("legback", [REL, [x for x in P.simple if x.type in ("c", "uc")],
                                P.iconst + P.vars], lambda o, a, b: back(cond(o, a, b))),
    }
    out = []

    wt = g["weights"]["types"]

    def weight(x):
        if isinstance(x, tuple):
            return math.prod(map(weight, x))
        w = 1
        for t, _ in x.slots if isinstance(x, Op) else ():
            w *= wt.get(t, 1)
        return w * wt.get(x.hold, 1) if isinstance(x, Op) and x.hold else w

    def take(doms, k):
        out = []
        for d in reversed(doms):
            out.append(d[k % len(d)])
            k //= len(d)
        return out[::-1]

    def sample(doms, n):
        """every combination, or n of them: first those of plain variables, constants and $
        alone, then others drawn with the types' weights, half of them with one operand that
        is not plain"""
        total = 1
        for d in doms:
            total *= len(d)
        if total <= n:
            return [take(doms, k) for k in range(total)]
        plain = [[k for k, x in enumerate(d) if basic(x)] for d in doms]
        size, got = 1, {}
        for d in plain:
            size *= len(d)
        if size <= 0.8 * n:
            for ks in itertools.product(*plain):
                k = 0
                for d, x in zip(doms, ks):
                    k = k * len(d) + x
                got[k] = None
        cum = [list(itertools.accumulate(weight(x) for x in d)) for d in doms]
        for _ in range(3 * n):
            if len(got) >= n:
                break
            k, one = 0, rng.randrange(2 * len(doms))
            for m, (d, c, p) in enumerate(zip(doms, cum, plain)):
                k = k * len(d) + (rng.choice(p) if p and one < len(doms) and m != one else
                                  rng.choices(range(len(d)), cum_weights=c)[0])
            got[k] = None
        return [take(doms, k) for k in sorted(got)]

    def add(form, kind, op, live=None):
        f = make_fragment(form, kind, op, live)
        if f:
            out.append(f)

    def limit(form):
        return cap or g["core"][form]

    for form, (kind, doms, build) in spec.items():
        if doms is None:
            picks = itertools.chain(sample([P.vars, places], limit(form) // 2),
                                    sample([places, P.vars], limit(form) // 2))
        else:
            picks = sample(doms, limit(form))
        for pick in picks:
            try:
                op = build(*pick)
            except Reject:
                continue
            if kind is None:
                add(form, *op)
                continue
            add(form, kind, op)
            if form in ("arg", "arg_op") and T.cls(op.type) == "i":
                add(form, "argc", op)        # to a function declared f(char)

    ints = [v for v in P.vars + P.hold if T.cls(v.type) == "i"]
    sel = [ints * 3 + P.member + P.deref, REL, P.iconst + svars, P.iconst * 5 + svars,
           P.iconst * 5 + svars]
    for kind, *pick in sample([["arg", "argc", "ret", "stmt"]] + sel, limit("select")):
        try:
            add("select", kind, select(kind, *pick))
        except Reject:
            pass

    # the pointer a already in ES:BX or BX: the same forms on what it points to
    first, rest = [], []
    for x in P.deref + P.member:
        for b in P.consts + P.vars:
            first.append(("stmt", assign, (x, b)))
            if not b.const:
                first.append(("stmt", assign, (b, x)))
            rest += [("head", lambda o, a, b: head(cond(o, a, b)), (o, x, b)) for o in REL]
            rest += [("stmt", opassign, (o, x, b)) for o in BIN]
        first += [("arg", arg, (x,)), ("ret", ret, (x,)),
                  ("stmt", lambda a: join("%s++;", [a]), (x,)),
                  ("stmt", lambda a: join("%s--;", [a]), (x,))]
        first += [("stmt", assign, (x, h)) for h in P.hold]
        if T.cls(x.type) == "i":
            first.append(("argc", arg, (x,)))
    n = limit("live")
    keep = first if len(first) <= n // 2 else rng.sample(first, n // 2)
    keep += rest if len(rest) <= n - len(keep) else rng.sample(rest, n - len(keep))
    for kind, build, args in keep:
        try:
            op = build(*args)
        except Reject:
            continue
        at = next(j for j, s in enumerate(op.slots)
                  if re.search(r"\{%d\}(\[0\]|->)" % j, op.text))
        add("live", kind, op, LETTERS[at])

    callee = [Op("fv", (), None)] + \
        [Op("(*{0})", [(t, s)], None) for t, s in (("fn", "g"), ("fn", "a"))] + \
        [Op("(*{0}[{1}])", [("fa", "g"), x], None) for x in (("i", "g"), ("i", "a"), ("i", "r"),
                                                             ("uc", "g"), ("uc", "a"))] + \
        [Op("(*{0}[$])", [("fa", "g")], None, hold="i")]
    for f, n, kind in itertools.islice(itertools.product(callee, range(0, 17),
                                                         ("call", "callend")), limit("call")):
        if not (f.hold and n):
            add("call", kind, join("%%s(#%d);" % n, [f]))
    sw = [x for x in P.simple + P.hold + P.held if T.cls(x.type) == "i"]
    for x, b in sample([sw, ["0", "1", "2", "5"]], limit("switch")):
        add("switch", "switch", join("switch (%%s) { case %s..%d:" % (b, int(b) + 5), [x]))
    return out


# ---- random fragments ----

class Gen:
    def __init__(self, g, rng, depth):
        self.g, self.rng, self.depth = g, rng, depth
        self.P = Places(g)
        self.T = self.P.T
        self.forms = list(g["forms"].items())
        wt, ws = g["weights"]["types"], g["weights"]["storages"]
        self.vars = self.P.vars
        self.varw = [wt.get(v.type, 0) * ws[v.slots[0][1]] for v in self.vars]
        self.other = [self.P.deref, self.P.member, self.P.index, self.P.pindex]

    def variable(self):
        return self.rng.choices(self.vars, self.varw)[0]

    def place(self):
        r = self.rng.random()
        if r < 0.6:
            return self.variable()
        if r < 0.63:
            p = self.variable()
            if self.T.cls(p.type) != "p":
                raise Reject
            return join(self.rng.choice(["*%s++", "*++%s"]), [p], self.T.elem(p.type))
        return self.rng.choice(self.rng.choice(self.other))

    def leaf(self):
        r = self.rng.random()
        if r < 0.3:
            return self.rng.choice(self.P.consts if r < 0.06 else self.P.iconst)
        if r < 0.38 and self.canhold:
            self.canhold = False
            return self.rng.choice(self.P.hold + self.P.held)
        return self.place()

    def expr(self, depth):
        if depth <= 0:
            return self.leaf()
        r = self.rng.random()
        T = self.T
        if r < 0.2:
            return self.leaf()
        if r < 0.32:
            x = self.expr(depth - 1)
            if x.const or not T.arith(x.type):
                raise Reject
            if self.rng.random() < 0.35:
                op = self.rng.choice(self.g["ops"]["unary"])
                return join(op + "%s", [x.par()], T.promote(x.type), comp=True)
            t = self.rng.choice(["c", "uc", "i", "u", "l"])
            if t == x.type:
                raise Reject
            return join("(" + (self.g["types"][t]["decl"] % "").strip() + ")%s", [x.par()], t,
                        comp=True)
        if r < 0.36 and depth == self.depth:
            c = self.cond(0)
            a, b = self.leaf(), self.leaf()
            if a.type != b.type and not (T.arith(a.type) and T.arith(b.type)):
                raise Reject
            return join("%s ? %s : %s", [c, a, b],
                        T.usual(a.type, b.type) if T.arith(a.type) else a.type, comp=True)
        op = self.rng.choices(self.g["ops"]["binary"], [8, 5, 2, 1, 1, 3, 2, 1, 3, 2])[0]
        a, b = self.expr(depth - 1), self.leaf()
        if self.rng.random() < 0.4:
            a, b = b, a
        if a.const and b.const:
            raise Reject
        t = T.binary(op, a, b)
        if t is None:
            raise Reject
        return infix(op, a, b, t)

    def rel(self, depth):
        op = self.rng.choice(self.g["ops"]["compare"])
        a, b = self.expr(depth), self.leaf()
        if not self.T.compare(a, b):
            raise Reject
        if b.text == "0" and op in ("==", "!="):
            return a if op == "!=" else join("!%s", [a.par()], "i")
        return infix(op, a, b, "i")

    def cond(self, depth):
        if self.rng.random() < 0.25:
            return infix(self.rng.choice(["&&", "||"]), self.rel(depth), self.rel(0), "i")
        return self.rel(depth)

    def simple(self, form):
        lv = self.place()
        if form == "assign":
            e = self.expr(self.depth)
            if e.text == lv.text and e.slots == lv.slots or not self.T.assign(lv.type, e):
                raise Reject
            return join("%s = %s;", [lv, e])
        op = self.rng.choice(self.g["ops"]["binary"])
        e = self.expr(self.depth - 1)
        if not self.T.opassign(op, lv.type, e):
            raise Reject
        return join("%s " + op.replace("%", "%%") + "= %s;", [lv, e])

    def share(self, op):
        """let two variables of one type and storage be the same one, sometimes"""
        n = len(op.slots)
        if n < 2 or self.rng.random() > 0.35:
            return op
        i, j = sorted(self.rng.sample(range(n), 2))
        if op.slots[i] != op.slots[j]:
            return op

        def ren(m):
            k = int(m[1])
            return "{%d}" % (i if k == j else k - (k > j))
        return Op(re.sub(r"\{(\d+)\}", ren, op.text), op.slots[:j] + op.slots[j + 1:],
                  op.type, op.const, op.comp, op.hold)

    def fragment(self):
        names, weights = zip(*self.forms)
        form = self.rng.choices(names, weights)[0]
        self.canhold = True
        try:
            if form in ("assign", "opassign"):
                return make_fragment(form, "stmt", self.share(self.simple(form)))
            if form == "head":
                return make_fragment(form, "head", self.share(join(
                    "if (%s) {", [self.cond(self.depth - 1)])))
            if form == "back":
                return make_fragment(form, "back", self.share(join(
                    "do ... while (%s);", [self.cond(self.depth - 1)])))
            if form == "arg":
                e = self.share(self.expr(self.depth))
                return make_fragment(form, "arg", join("arg(%s)", [e], e.type))
            if form == "ret":
                e = self.share(self.expr(self.depth))
                return make_fragment(form, "ret", join("return %s;", [e], e.type))
            raise ValueError(form)
        except Reject:
            return None


# ---- C source of a batch ----

DOLLAR = "mk_%s"          # a call that leaves a value of a type in AX (DX:AX)


def heads(g):
    """what every file declares: the structs, the marks and the callees"""
    T = g["types"]
    out = ["struct %s { %s };" % (tag, " ".join(T[t]["decl"] % m + ";" for m, t in mem.items()))
           for tag, mem in g["structs"].items()]
    out += ["void mk0(); void mk1(); void mk2(); int mkx(); void mkf(); void mkfc(char);",
            "void fv(); void fw(); extern int mkg;"]
    out += [T[t]["decl"] % (DOLLAR % t + "()") + "; extern " + T[t]["decl"] % f"gv_{t}" + ";"
            for t in T if T[t]["cls"] in ("i", "l", "p", "sp")]
    return out


def own_struct(g, tag, layout, newtag):
    """a struct with the members of tag at other offsets: layout {member: offset, '#': size}"""
    T, mem = g["types"], g["members"][tag]
    at, out = 0, []
    base = {m: m.split("_")[0] for m in layout}   # i_20: a member like i, at 20
    for off, m in sorted((o, m) for m, o in layout.items() if m != "#"):
        if off < at:
            raise Reject
        if off > at:
            out.append(f"char _{at}[{off - at}];")
        t = T[mem[base[m]][0]]
        out.append(t["decl"] % m + ";")
        at = off + t["size"]
    size = layout.get("#", max(at, 1))
    if size < at:
        raise Reject
    if size > at:
        out.append(f"char _{at}[{size - at}];")
    return "struct %s { %s };" % (newtag, " ".join(out))


def body_text(frag):
    """the statements of the fragment's function, from the mark before it to the end"""
    c, kind = frag["c"], frag["kind"]
    pre = ""
    if frag["via"]:                      # the value was just stored in a variable
        pre = f"gv_{frag['hold']} = {DOLLAR % frag['hold']}(); "
        c = c.replace("$", f"gv_{frag['hold']}", 1)
    elif frag["hold"]:
        c = c.replace("$", DOLLAR % frag["hold"] + "()", 1)
    if frag["live"] and not frag["hold"]:
        near = "near" if re.search(rf"\b{frag['live']}:n", frag["ctx"]) else "far"
        pre = f"*(unsigned char {near} *){frag['live']} = 77; "
    if kind in ("stmt", "head"):             # an if of the context is closed after the mark
        return f"mk0(); {pre}{c} mk1(); {'}' * (c.count('{') - c.count('}'))} mk2();"
    if kind == "back":
        m = re.match(r"(.*)do \.\.\. while \((.*)\);$", c)
        return f"mk0(); L: mk1(); {pre}{m[1]}if ({m[2]}) goto L; mk2();"
    if kind == "leg":
        return f"mk0(); if (mkg && ({c[4:-3]})) {{ mk1(); }} mk2();"
    if kind == "legback":
        return f"mk0(); L: mk1(); if (mkg && ({c[len('do ... while ('):-2]})) goto L; mk2();"
    if kind == "arg":
        return f"mk0(); {pre}mkf{c[3:]};"
    if kind == "argc":
        return f"mk0(); {pre}mkfc{c[3:]};"
    if kind in ("ret", "end"):               # end: tools/fit.py, the function's last statement
        return f"mk0(); {pre}{c}"
    if kind in ("call", "callend"):
        c = re.sub(r"#(\d+)", lambda m: ", ".join(str(k + 1) for k in range(int(m[1]))), c)
        return f"mk0(); {c}" + (" mk1();" if kind == "call" else "")
    if kind == "switch":
        m = re.match(r"(.*\) \{) case (-?\d+)\.\.(-?\d+):$", c)
        cases = " ".join(f"case {k}: mkx({k}); break;" for k in range(int(m[2]), int(m[3]) + 1))
        return f"mk0(); {m[1]} {cases} }}"
    raise ValueError(kind)


def render(frag, fid, g):
    """(function text, file-level declarations) for one fragment"""
    T = g["types"]
    glob, decls, ren = list(frag.get("extern", ())), [], {}
    regs = 0
    for n, t, st in frag["slots"]:
        d = T[t]["decl"]
        lay = frag["layout"].get(n)
        if lay:
            tag = T[t]["elem"]
            new = f"{tag}{lay['#']}_" if T[t]["cls"] == "st" else f"{tag}{fid}{n}"
            glob.append(own_struct(g, tag, lay, new))
            d = d.replace(f"struct {tag} ", f"struct {new} ")
        if st == "g":
            ren[n] = f"g{n}_{t}" + (f"_{fid}" if lay else "")
            glob.append("extern " + d % ren[n] + ";")
        else:
            decls.append(("register " if st == "r" else "") + d % n + ";")
            regs += st == "r"
    text = body_text(frag)
    if frag.get("extern"):                   # its own callees: a prototype is the file's
        glob, text = [[re.sub(r"\b(f\d+_\w+)", rf"\1_{fid}", t) for t in ts]
                      for ts in (glob, [text])]
        text = text[0]
    if ren:
        text = re.sub(r"(?<![\w.>])([a-h])\b(?!\()", lambda m: ren.get(m[1], m[1]), text)
    pre = []
    if frag["free"]:                         # an address taken keeps an auto in the frame
        pre = [f"mkf(&{n});" for n, t, st in frag["slots"]
               if st == "a" and t in g["registers"]["types"]]
    else:                                    # keep SI and DI busy: autos stay in the frame
        for k in range(2 - regs):
            decls.append(f"register int R{k};")
            pre.append(f"R{k} = mkx();")
    ret = T[frag["ret"]]["decl"] if frag["kind"] == "ret" else "void %s"
    return f"{ret % f'F{fid}(void)'}\n{{ {' '.join(decls + pre)} {text} }}\n", glob


def source(frags, g):
    """frags: [(fid, frag)] -> T.C text"""
    funcs, glob = [], {}
    for fid, f in frags:
        text, gl = render(f, fid, g)
        funcs.append(text)
        glob.update(dict.fromkeys(gl))
    return "\n".join(heads(g) + list(glob)) + "\n" + "".join(funcs)


# ---- compiling, in worker processes ----

_W = {}


def _init(grammar_path):
    _W["lib"] = tcclib.Library()
    _W["root"] = tcclib.default_root()
    _W["g"] = load_grammar(grammar_path)


def region(obj, name, frag):
    """the fragment's instructions, cut between the marks: [Ins] or a reason (str)"""
    import dictlib
    seg, a, b = obj.functions()[name]
    b = dictlib.code_end(obj, seg, a, b)
    ins = dictlib.decode(obj.segments[seg][a:b], a, obj.fixups[seg])
    kind = frag["kind"]

    def call(sym, k=0):
        while k < len(ins):
            x = ins[k]
            if x.raw[0] in (0xE8, 0x9A) and any(p[2] == "fix" and p[3][0][1] == sym
                                                for p in x.parts):
                return k
            k += 1
        return None
    lo = call("_mk1" if kind in ("back", "legback") else "_mk0")
    if lo is None:
        return "nomark"
    lo += 1
    if kind in ("leg", "legback"):           # past the test of the first condition
        lo += 2
    if frag["hold"]:
        k = call("_" + DOLLAR % frag["hold"], lo)
        if k != lo:                          # something is evaluated before $
            return "late"
        lo += 1
        if frag["via"]:
            def stored(x):
                return any(p[2] == "fix" and str(p[3][0][1]).startswith("_gv_") for p in x.parts)
            while lo < len(ins) and stored(ins[lo]):
                lo += 1
            if any(map(stored, ins[lo:])):   # and is read again from there
                return "late"
    if frag["live"] and frag["hold"]:        # past the pointer's load
        if ins[lo].raw[0] != 0xC4 and ins[lo].raw[:2] not in (b"\x8b\x1e", b"\x8b\x5e"):
            return "noload"
        lo += 1
    elif frag["live"]:
        k = lo
        while k < len(ins) and not (ins[k].raw[-1] == 77 and 0xC6 in ins[k].raw[:2]):
            k += 1
        lo = k + 1
    if kind in ("call", "callend"):
        for _ in range(int(re.search(r"#(\d+)", frag["c"])[1])):
            while ins[lo].raw[0] not in (0x50, 0x6A, 0x68):
                lo += 1
            lo += 1
    if kind in ("ret", "callend", "end"):
        cut = dictlib.split_frame(ins)
        if cut is None:
            return "noframe"
        hi = cut[1]
    elif kind == "switch":
        hi = next((k + 1 for k in range(lo, len(ins)) if ins[k].raw[:2] == b"\x2e\xff"), None)
    else:
        hi = call({"stmt": "_mk1", "head": "_mk1", "back": "_mk2", "call": "_mk1",
                   "leg": "_mk1", "legback": "_mk2",
                   "arg": "_mkf", "argc": "_mkfc"}[kind], lo)
    if hi is None:
        return "nomark"
    if hi <= lo:
        return "empty"
    return dictlib.fuse(ins[lo:hi])


def compile_regions(opts, frags, lib=None, root=None, g=None):
    """[(fid, frag)] -> [(fid, [Ins] or a reason)]; a batch that fails is split in halves"""
    import dictlib
    lib, root, g = lib or _W["lib"], root or _W["root"], g or _W["g"]
    src = source(frags, g)
    r = lib.compile(["-c", "-w-"] + list(opts) + ["T.C"], {"T.C": src.encode("latin1")}, root=root)
    objname = next((k for k in r.outputs if k.upper().endswith(".OBJ")), None)
    if r.status != 0 or objname is None:
        if len(frags) == 1:
            msg = [x for x in r.console.splitlines() if x.startswith(("Error", "Fatal"))]
            return [(frags[0][0], "error: " + " | ".join(msg)[:200])]
        # the messages name the functions with errors: leave those out and try again
        bad = {int(m) for m in re.findall(r"in function F(\d+)", "\n".join(
            x for x in r.console.splitlines() if x.startswith(("Error", "Fatal"))))}
        if bad & {f[0] for f in frags} and len(frags) > len(bad):
            return compile_regions(opts, [f for f in frags if f[0] not in bad], lib, root, g) + \
                [x for f in frags if f[0] in bad for x in compile_regions(opts, [f], lib, root, g)]
        h = len(frags) // 2
        return compile_regions(opts, frags[:h], lib, root, g) + \
            compile_regions(opts, frags[h:], lib, root, g)
    obj = dictlib.ObjFix(r.outputs[objname])
    out = [(fid, region(obj, f"_F{fid}", f)) for fid, f in frags]
    return out


def hex_of(body):
    hexs = []
    for x in body:
        b = bytearray(x.raw.hex(), "ascii")
        for o, s, kind, _ in x.parts:
            if kind == "fix":
                b[2 * o:2 * (o + s)] = b"??" * s
        hexs.append(b.decode())
    return " ".join(hexs)


def compile_frags(opts, frags, lib=None, root=None, g=None):
    """[(fid, frag)] -> [(fid, status, row dict)]: the keys as text, the bytes"""
    import dictlib
    out = []
    for fid, body in compile_regions(opts, frags, lib, root, g):
        if isinstance(body, str):
            out.append((fid, body.split(":")[0], {"msg": body}))
            continue
        row = dictlib.all_keys(body)
        row.update(nbytes=sum(len(x.raw) for x in body), ninstr=len(body), hex=hex_of(body))
        out.append((fid, "ok", row))
    return out


def _job(args):
    """a batch -> rows with hashed keys, and the hashed prefixes of its shapes"""
    import dictlib
    opts, frags = args
    out, pre, seen = [], set(), {}
    for fid, body in compile_regions(opts, frags):
        if fid & 1:                          # the twin of fid - 1: only if it differs
            if isinstance(body, str) or seen.get(fid - 1) == [x.raw for x in body]:
                continue
        elif not isinstance(body, str):
            seen[fid] = [x.raw for x in body]
        if isinstance(body, str):
            out.append((fid, body.split(":")[0], None, body))
            continue
        t = dictlib.Tokens()
        for x in body:
            t.add(x)
            pre.add(dictlib.hash_key(t.prefix()))
        out.append((fid, "ok", tuple(dictlib.hash_key(k) for k in t.keys()),
                    (sum(len(x.raw) for x in body), len(body), hex_of(body))))
    return out, pre


# ---- the database ----

SCHEMA = """
CREATE TABLE frag (optset TEXT, id INTEGER, form TEXT, kinds INT, c TEXT, ctx TEXT,
  strict INT, loose INT, canon INT, shape INT, nbytes INT, ninstr INT, hex TEXT);
CREATE TABLE prefix (optset TEXT PRIMARY KEY, maxins INT, hashes BLOB);
CREATE TABLE keys (optset TEXT, level TEXT, hashes BLOB, kinds BLOB);
CREATE TABLE meta (k TEXT PRIMARY KEY, v TEXT);
"""
LEVELS = ("strict", "loose", "canon", "shape")


def generate(g, limit, seed, depth, core=True, cap=None):
    """the core (unless core=False), then random fragments to depth until limit in all"""
    rng = random.Random(seed)
    seen, frags = set(), []

    def add(f):
        if f and (f["c"], f["ctx"]) not in seen and len(frags) < limit:
            seen.add((f["c"], f["ctx"]))
            frags.append(f)
    for f in core_fragments(g, seed, cap) if core else []:
        add(f)
    gen = Gen(g, rng, depth)
    tries = 0
    while len(frags) < limit and tries < limit * 50:
        tries += 1
        add(gen.fragment())
    return frags


def build(db, optsets, limit, seed, depth, batch, jobs, grammar=GRAMMAR, quiet=False,
          core=True, cap=None):
    g = load_grammar(grammar)
    t0 = time.time()
    frags = generate(g, limit, seed, depth, core, cap)
    tgen = time.time() - t0
    db = Path(db)
    db.parent.mkdir(parents=True, exist_ok=True)
    if db.exists():
        db.unlink()
    con = sqlite3.connect(db)
    con.executescript(SCHEMA)
    forms = {}
    for f in frags:
        forms[f["form"]] = forms.get(f["form"], 0) + 1
    stats = {"fragments": len(frags), "forms": forms, "seed": seed, "depth": depth,
             "limit": limit, "generate_s": round(tgen, 2), "optsets": {}}
    for name in optsets:
        opts = g["optsets"][name]
        work = ((opts, [(2 * i + n, f) for i in range(k, min(k + batch, len(frags)))
                        for n, f in enumerate((frags[i], twin(frags[i]))) if f])
                for k in range(0, len(frags), batch))
        t1 = time.time()
        counts, prefixes, errors = {}, set(), {}
        with mp.Pool(jobs, initializer=_init, initargs=(str(grammar),)) as pool:
            for res, pre in pool.imap(_job, work):
                prefixes |= pre
                rows = []
                for fid, status, keys, data in sorted(res, key=lambda r: r[0]):
                    counts[status] = counts.get(status, 0) + 1
                    f = frags[fid // 2] if not fid & 1 else twin(frags[fid // 2])
                    counts["twins"] = counts.get("twins", 0) + (fid & 1)
                    if status == "ok":
                        rows.append((name, fid, f["form"], kind_bit(f["kind"], start_of(f)),
                                     f["c"], f["ctx"]) + keys + data)
                    else:
                        e = errors.setdefault(re.sub(r"\d+|'\w+'", "", data), [0, []])
                        e[0] += 1
                        e[1] += [f"{f['c']}  {f['ctx']}"] if len(e[1]) < 3 else []
                con.executemany("INSERT INTO frag VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)", rows)
        con.execute("INSERT INTO prefix VALUES (?,(SELECT MAX(ninstr) FROM frag WHERE optset=?),"
                    "?)", (name, name, array.array("q", sorted(prefixes)).tobytes()))
        for lv in LEVELS:                    # the distinct keys, sorted, and what has them
            ks, ms = array.array("q"), array.array("l")
            for k, m in con.execute(f"SELECT {lv}, kinds FROM frag WHERE optset=? ORDER BY {lv}",
                                    (name,)):
                if ks and ks[-1] == k:
                    ms[-1] |= m
                else:
                    ks.append(k)
                    ms.append(m)
            con.execute("INSERT INTO keys VALUES (?,?,?,?)",
                        (name, lv, ks.tobytes(), ms.tobytes()))
        con.commit()
        tc = time.time() - t1

        def q(s):
            return con.execute(s, (name,)).fetchone()[0]
        st = {"compile_s": round(tc, 2), "per_s": round(len(frags) / tc), "status": counts}
        for lv in LEVELS:
            st[lv + "_keys"] = q(f"SELECT COUNT(DISTINCT {lv}) FROM frag WHERE optset=?")
        st["shared_classes"] = q("SELECT COUNT(*) FROM (SELECT strict FROM frag WHERE optset=? "
                                 "GROUP BY strict HAVING COUNT(*) > 1)")
        st["in_shared"] = q("SELECT COALESCE(SUM(n),0) FROM (SELECT COUNT(*) n FROM frag WHERE "
                            "optset=? GROUP BY strict HAVING n > 1)")
        st["left_out"] = errors
        stats["optsets"][name] = st
        if not quiet:
            print(name, json.dumps(st, indent=1), flush=True)
    for lv in LEVELS:
        con.execute(f"CREATE INDEX frag_{lv} ON frag (optset, {lv})")
    stats["total_s"] = round(time.time() - t0, 2)
    con.execute("INSERT INTO meta VALUES ('grammar', ?)", (Path(grammar).read_text(),))
    con.commit()
    con.close()
    stats["db_bytes"] = db.stat().st_size
    stats["peak_mb"] = {"main": resource.getrusage(resource.RUSAGE_SELF).ru_maxrss // 1024,
                        "largest worker":
                        resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss // 1024,
                        "workers": jobs}
    return stats


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--limit", type=int, default=220000)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--depth", type=int, default=2)
    ap.add_argument("--optset", default="bumpyz,uw2")
    ap.add_argument("--db", default=str(BUILD / "dict.sqlite"))
    ap.add_argument("--batch", type=int, default=200)
    ap.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 2))
    ap.add_argument("--grammar", default=str(GRAMMAR))
    ap.add_argument("--cap", type=int, help="one cap for every core form (grammar.toml)")
    ap.add_argument("--no-core", action="store_true", help="random fragments only")
    a = ap.parse_args(argv)
    stats = build(a.db, a.optset.split(","), a.limit, a.seed, a.depth, a.batch, a.jobs,
                  a.grammar, core=not a.no_core, cap=a.cap)
    Path(a.db).with_suffix(".stats.json").write_text(json.dumps(stats, indent=1) + "\n")
    print(json.dumps({k: v for k, v in stats.items() if k != "optsets"}))


if __name__ == "__main__":
    main()
