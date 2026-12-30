"""From nested statements (tools/shape.py) to C (docs/DECOMPILER.md, "Types" and "Writing C"):
the variables of the frame and of the data segments, one type for each over the whole
function, declarations for all the function uses, and the text.

    text, names = Gen(func, body, choose).run()

names: {name in the C: (symbol, offset)}, what tools/objview.py's comparison needs.
choose(key, n, at) -> 0..n-1 picks among forms that may give the same bytes; the search
(tools/decompile.py) varies them."""
import bisect
import collections
import itertools
import re
import struct
from fractions import Fraction

import lift
from lift import F, LV, N, K, isfp, walk, _K, _M
import shape
from shape import S


# ---- types ----

class T:
    """int sz signed; fp sz; ptr to far; arr of n; struct; fn ret; void"""
    __slots__ = ("k", "sz", "u", "to", "far", "n", "st")

    def __init__(self, k, sz=0, u=False, to=None, far=False, n=0, st=None):
        self.k, self.sz, self.u, self.to, self.far, self.n, self.st = k, sz, u, to, far, n, st

    def size(self):
        if self.k == "arr":
            return self.to.size() * (self.n or 0)
        if self.k == "struct":
            return self.st.size
        return self.sz


INT, UINT = T("int", 2), T("int", 2, True)
CHAR, UCHAR = T("int", 1), T("int", 1, True)
LONG, ULONG = T("int", 4), T("int", 4, True)
VOID = T("void")
ANY = T("int", 1)                            # a char: what a pointer is to where nobody shows it
FLOATS = {n: T("fp", F(n)) for n in (4, 8, 10)}
FNAMES = {4: "float", 8: "double", 10: "long double"}
NAMES = {(1, False): "char", (1, True): "unsigned char", (2, False): "int",
         (2, True): "unsigned", (4, False): "long", (4, True): "unsigned long"}


def kin(t, sz):
    """is a t what an access of sz bytes sees, a number of the 8087 or not?"""
    return not sz or t.k not in ("int", "ptr", "fp") or isfp(sz) == (t.k == "fp")


def exact(raw):
    """the value of the bytes of a number of the 8087: a Fraction, or None for no number"""
    if len(raw) == 10:
        m, e = int.from_bytes(raw[:8], "little"), int.from_bytes(raw[8:], "little")
        if e & 0x7FFF == 0x7FFF or m and not m >> 63:
            return None
        v = Fraction(m) * Fraction(2) ** ((e & 0x7FFF) - 16383 - 63)
        return -v if e >> 15 else v
    v = struct.unpack("<f" if len(raw) == 4 else "<d", raw)[0]
    return Fraction(v) if v - v == 0 else None


def decimals(raw, to):
    """[text] of the constants of C that may give the bytes of a number, the shortest first.  to:
    the size of what it is assigned to, 8 in an expression.  Compiling tells which one does"""
    sign = "-" if raw[-1] >> 7 else ""
    v = exact(raw)
    if raw == b"\0" * 7 + b"\x80\xff" + raw[-1:] and raw[-1] & 127 == 127:
        return [sign + "1e309", sign + "1e5000L"]
    if v is None:                            # too large a constant is an infinity
        return [sign + {4: "1e39" if to == 4 else "1e39f", 8: "1e309"}[len(raw)]] \
            if raw[-2:-1] in (b"\x80", b"\xf0") and not any(raw[:-2]) and len(raw) < 10 else []
    v = abs(v)
    if v == 0:
        return [sign + "0.0"]

    def short(back, top):
        """the fewest digits that read back as v, and as many as there can be"""
        out = []
        for p in range(1, top + 1):
            s = digits(v, p)
            if back(Fraction(s)) == v:
                out.append(s)
                if len(out) == 4:
                    break
        return out
    n = v.numerator
    fits = (n & -n).bit_length() + 53 > n.bit_length()       # in a double
    dbl = short(lambda q: _nearest(q, 53), 21) if fits else []
    if len(raw) == 4:
        flt = short(lambda q: _nearest(q, 24), 21)
        a, b = [tidy(s) for s in flt], [tidy(s) for s in dbl]
        out = a[:1] + b + a[1:] if to == 4 else b[:1] + [a[0] + "f"] + b[1:] if \
            len(b[0]) < len(a[0]) + 3 else [a[0] + "f"] + b
    elif len(raw) == 8:
        out = [tidy(s) for s in dbl]
    else:
        ext = [tidy(s) + "L" for s in short(lambda q: _nearest(q, 64), 24)]
        out = [tidy(s) for s in dbl] + ext
    return [sign + s for s in dict.fromkeys(out)]


def _nearest(q, bits):
    """q rounded to so many bits"""
    if q <= 0:
        return q
    e = q.numerator.bit_length() - q.denominator.bit_length() - bits
    while True:
        m = round(q / Fraction(2) ** e)
        if m.bit_length() <= bits or m == 1 << bits:
            if m.bit_length() >= bits:
                return m * Fraction(2) ** e
            e -= 1
        else:
            e += 1


def digits(v, p):
    """a positive number with p significant digits, as 1234e-5"""
    e = len(str(v.numerator)) - len(str(v.denominator)) - p
    while True:
        m = round(v / Fraction(10) ** e)
        if len(str(m)) > p and m != 10 ** p:
            e += 1
        elif len(str(m)) < p:
            e -= 1
        else:
            return f"{m}e{e}"


def tidy(s):
    """1234e-5 as somebody writes it: 0.01234"""
    m, e = s.split("e")
    e = int(e)
    while m[-1] == "0" and len(m) > 1:
        m, e = m[:-1], e + 1
    n = len(m) + e                           # where the point goes
    if 0 < n <= 17:
        return m + "0" * e + ".0" if e >= 0 else m[:n] + "." + m[n:]
    if -5 < n <= 0:
        return "0." + "0" * -n + m
    return m[0] + ("." + m[1:] if m[1:] else "") + f"e{n - 1}"


class Struct:
    def __init__(self, name):
        self.name, self.fields, self.size, self.bits = name, [], 0, None
        self.cells, self.weak = {}, set()    # {offset: its Cell, or the Area of an array}; where
        self.rec = None                      # an array is a guess.  The Record it is settled from
        self.said = self.lib = None          # one of the library's: "FILE", and its header
        self.union = False


class Area:
    """what a pointer points to, or a variable: the accesses made in it.  accs [(scales, off,
    sz, Cell)]"""
    def __init__(self, key):
        self.key, self.accs, self.up, self.elem, self.stride = key, [], None, None, None
        self.busy, self.mult = False, []
        self.member, self.votes, self.ats, self.depth = None, {}, [], 0
        self.fixed, self.share = 0, None     # its size; the Area of its elements
        self.rec = None                      # its Record, when the object has one
        self.ways, self.way = {}, 0          # two indexes: added one by one, or summed first
        self.span = 0                        # bytes copied whole of what has bit-fields
        self.post = 0                        # what p++ adds, where its old value was used
        self.whole = {}                      # {scale: is an index multiplied by it at once}

    def find(self):
        a = self
        while a.up is not None:
            a = a.up
        return a


class Cell:
    """a place read or written as one value: what its uses say of its type"""
    def __init__(self, key, sz):
        self.key, self.sz = key, sz
        self.u = self.s = 0                  # votes for unsigned and signed
        self.ptr = None                      # the Area it points to
        self.long = 0
        self.isptr = 0
        self.near = False                    # holds a near address where data is far
        self.nums = 0                        # uses that only a number has: an index, a & b
        self.fn = None                       # it is called: [arguments]
        self.fp = isfp(sz)                   # the 8087 reads or writes it
        self.ats = []
        self.up = None
        self.type = None
        self.shown = False                   # type is the one settled for the whole object
        self.bits = set()                    # bit-fields in it: (shift, width)

    def find(self):
        c = self
        while c.up is not None:
            c = c.up
        return c


class Record:
    """a struct as all the functions of the object show it.  plain {(off, sz): [functions, u, s,
    isptr, long, fp]}, kids {off: Record a member points to}, steps: what is added to go to the
    next one.  views: the members as each function sees them, Gen.describe; st: the one Struct
    that is written for all of them"""
    def __init__(self):
        self.plain, self.kids, self.steps, self.views = {}, {}, set(), []
        self.up, self.st, self.step = None, None, 0
        self.deep = False                    # an array in it is all that one function shows

    def find(self):
        r = self
        while r.up is not None:
            r = r.up
        return r

    def like(self):
        """is it a struct, by what is seen of it?"""
        top = max((o + z for o, z in self.plain), default=0)
        return any(o for o, _ in self.plain) and any(z > 1 for _, z in self.plain) or \
            bool(self.plain) and any(n > max(top, 4) for n in self.steps) or self.deep

    def join(self, other):
        todo = [(self, other)]
        while todo:
            p, q = (r.find() for r in todo.pop())
            if p is q:
                continue
            q.up = p
            for k, v in q.plain.items():
                w = p.plain.get(k)
                p.plain[k] = [x + y for x, y in zip(v, w)] if w else v
            p.steps |= q.steps
            p.views += q.views
            p.deep |= q.deep
            for o, r in q.kids.items():
                if o in p.kids:
                    todo.append((p.kids[o], r))
                else:
                    p.kids[o] = r

    def agrees(self, other):
        """no member of one lies across one of the other, and one at least is in both"""
        return bool(set(self.plain) & set(other.plain)) and not any(
            p != q and p[0] < q[0] + q[1] and q[0] < p[0] + p[1]
            for p in self.plain for q in other.plain) and \
            len({n for n in self.steps | other.steps}) < 2

    def named(self, name):
        for o, z in list(self.plain):        # half of a long
            if any(p <= o and o + z <= p + q and q > z for p, q in self.plain):
                del self.plain[o, z]
        self.st = Struct(name)
        self.st.rec = self


class Settle:
    """one definition for each struct of the object, from what each function sees of it.  What a
    function sees at an offset is one of
        ("int", size, u, s, isptr, long, nums)      the votes of its Cell
        ("fp", size)  ("fn", size, ret, args)  ("bits", size, cuts)  ("blob", size)
        ("ptr", size, Record)  ("to", size, what is there)
        ("arr", size of an element, element, a guess?)  ("struct", size, {offset: ...})"""
    def __init__(self, far, name):
        self.far, self.name = far, name      # is data far?  name(): the next name

    def struct(self, st, views, step=0):
        """fill st in"""
        at = {}

        def put(view, base):
            for o, d in view.items():
                if d[0] == "struct":
                    put(d[2], base + o)
                else:
                    at.setdefault((base + o, self.sort(d)), []).append(d)
        for v in views:
            put(v, 0)
        spans = [(o, k[1]) for o, k in at if k[0] == "one"]
        for o, k in list(at):                # half of a long
            if k == ("one", 2) and any(q == 4 and p in (o, o - 2) for p, q in spans):
                del at[o, k]
        for o, k in sorted(at, key=str):     # what an array has at a fixed index
            if k[0] != "arr" or (o, k) not in at:
                continue
            for p, j in sorted(at, key=str):
                if (p, j) == (o, k) or not o <= p < o + k[1]:
                    continue
                got = at[p, j]
                if j[0] == "one" and p + j[1] <= o + k[1] and (j[1] == k[1] or k[1] > 4):
                    at[o, k] += [("arr", k[1], ("struct", k[1], {p - o: d}) if k[1] > 4 or p > o
                                  else d, 0) for d in got]
                elif j == k and k[1] > 4:
                    at[o, k] += [("arr", k[1], ("struct", k[1], {
                        p - o + q: e for q, e in d[2][2].items()}), 0)
                        for d in got if d[2][0] == "struct"]
                else:
                    continue
                del at[p, j]
        chosen = {}
        for o, k in sorted(at, key=lambda ok: (ok[1][0] in ("guess", "blob"),
                                               -len(at[ok]), ok[0], str(ok[1]))):
            if all(o + k[1] <= p or p + q[1] <= o for p, q in chosen.items()):
                chosen[o] = k
        order = sorted(chosen)
        for n, o in enumerate(order):
            k, ds = chosen[o], at[o, chosen[o]]
            end = order[n + 1] if n + 1 < len(order) else step
            if k[0] == "one":
                t = self.one(ds)
            elif k[0] == "blob":
                t = T("struct", st=self.new(k[1]))
            elif k[0] == "bits":
                t = T("struct", st=self.new(k[1]))
                cuts = [d[2] for d in ds]
                t.st.bits = list(max(cuts, key=lambda c: (cuts.count(c), str(c))))
            else:
                parts = [d[2] for d in ds if d[2] is not None]
                if any(p[0] == "struct" for p in parts):
                    e = T("struct", st=self.new(0))
                    self.struct(e.st, [p[2] if p[0] == "struct" else {0: p} for p in parts], k[1])
                else:
                    e = self.one(parts) if k[0] == "arr" and parts else CHAR
                t = T("arr", to=e, n=max(1, (end - o) // k[1]) if end else 1)
            st.fields.append((o, Gen.fname(t, o), t))
        st.size = step or max((o + t.size() for o, _, t in st.fields), default=1)

    def new(self, size):
        st = Struct(self.name())
        st.size, st.rec = size, True
        return st

    @staticmethod
    def sort(d):
        if d[0] == "arr":
            return ("guess", 1) if d[3] else ("arr", d[1])
        return (d[0] if d[0] in ("bits", "blob") else "one", d[1])

    def one(self, ds):
        """the type of a place seen as each of ds, all of one size: the one that tells most and
        that no more functions speak against"""
        z = ds[0][1]
        kinds = {k: [d for d in ds if d[0] == k] for k in ("fp", "fn", "ptr", "to", "int", "lib")}
        said = [d[2] for d in kinds["lib"]]
        if said:
            return max(said, key=lambda t: sum(t.to.st is s.to.st for s in said))
        if kinds["fp"]:
            return FLOATS[int(z)]
        if kinds["fn"]:
            rets = [d[2] for d in kinds["fn"] if d[2]] or [("void", 0)]
            size = max((d[1] for d in rets), key=[d[1] for d in rets].count)
            args = {d[3] for d in kinds["fn"] if d[3]}
            ret = VOID if not size else self.one([d for d in rets if d[1] == size])
            return T("ptr", z, to=T("fn", to=ret, n=min(args, key=str) if len(args) == 1 else 0),
                     far=z == 4)
        nums = sum(d[6] > 0 for d in kinds["int"])
        recs = [d[2].find() for d in kinds["ptr"] if d[2].find().st is not None]
        if recs and nums <= len(recs):
            r = max(recs, key=lambda r: (recs.count(r), -int(r.st.name[1:])))
            return T("ptr", z, to=T("struct", st=r.st), far=z == 4)
        to = [d[2] for d in kinds["to"]]
        if to and nums <= len(to):
            size = [d[1] for d in to]
            best = max(size, key=lambda n: (size.count(n), -n))
            return T("ptr", z, to=self.one([d for d in to if d[1] == best]), far=z == 4)
        u, s, isptr, long = (sum(d[k] for d in kinds["int"]) for k in (2, 3, 4, 5))
        isptr += len(kinds["ptr"])
        if z == 4 and (isptr > long or self.far and not (isptr or long or u or s)) or \
                z == 2 and isptr and not nums and not self.far:
            return T("ptr", z, to=ANY, far=z == 4)
        return T("int", z, u > s)


def records(seen, far):
    """{anchor: Record}, {segment: [Record]} from what Gen.evidence gives of each function.  Two
    functions speak of one struct when a pointer goes from one to the other, as an argument or a
    result; when it comes from the same variable; or when its segment does, and what each sees
    has a member in common and none that is against it"""
    at, args, segs, every, loose = {}, [], {}, [], set()
    for nodes in seen:
        for anchors, rec in nodes:
            every.append(rec)
            for a in anchors:
                if a[0] in ("a", "r"):       # given to a function, or got from it
                    args.append((("p" if a[0] == "a" else "o",) + a[1:], a, rec))
                elif a[0] == "seg":
                    segs.setdefault(a[1:], []).append(rec)
                elif a[0] == "x":
                    loose.add(("p",) + a[1:])
                elif a in at:
                    at[a].join(rec)
                else:
                    at[a] = rec
    # one member is seen, the first: of a struct if that is all that is given to the function
    loose |= {a for a, _, rec in args if a in at and rec.plain and not rec.find().like()}
    more = True
    while more:
        more = False
        for a, _, rec in args:
            if a in at and at[a].find() is not rec.find() and (
                    at[a].find().like() or a not in loose and rec.find().like() and
                    any(z > 1 for _, z in at[a].find().plain) and
                    at[a].find().agrees(rec.find())):
                at[a].join(rec)
                more = True
    pools = {}
    for seg, recs in segs.items():
        mine = pools.setdefault(seg, [])
        for r in recs:
            r = r.find()
            got = next((p for p in mine if p.find() is r or p.find().agrees(r)), None)
            if got is None:
                mine.append(r)
            else:
                got.join(r)
    count = itertools.count(1)
    make = Settle(far, lambda: f"s{next(count)}")
    todo = []
    for r in every:
        r = r.find()
        if r.st is None and r.like() and any(r.views):
            r.named(make.name())
            todo.append(r)
    for r in todo:
        top = max((o + z for o, z in r.plain), default=1)
        r.step = min(r.steps) if len(r.steps) == 1 and min(r.steps) >= top else 0
        make.struct(r.st, r.views, r.step)
    for a, _, rec in args:
        if a in at:
            at["r" if a[0] == "o" else "a", *a[1:]] = at[a]
    return at, pools


def agree(seen, far):
    """{anchor: type}, {function: widths of its parameters}: one type for each parameter, result
    and variable, from what every function shows of it (Gen.slots).  A parameter is what is given
    for it, a result what the calls get"""
    up, at, widths = {}, {}, {}

    def find(a):
        a = ("p",) + a[1:] if a[0] == "a" else ("o",) + a[1:] if a[0] == "r" else a
        while a in up:
            a = up[a]
        return a
    for got, links, _ in seen:
        for a, b in links:
            a, b = find(a), find(b)
            if a != b:
                up[max(a, b, key=str)] = min(a, b, key=str)
    every = set()
    for got, _, _ in seen:
        for a, d in got:
            every.add(("p",) + a[1:] if a[0] == "a" else ("o",) + a[1:] if a[0] == "r" else a)
            at.setdefault(find(a), []).append(d)
    for a, ds in list(at.items()):
        said = [d[2] for d in ds if d[0] == "lib"]
        at[a] = ds = [d for d in ds if d[0] != "lib" or d[2].k == "ptr" and
                      d[2].to.k == "struct" and d[2].to.st.said]
        for t in said:                       # what else the library says: as one more that sees it
            if t.k == "ptr" and t.to.k == "int":
                ds.append(("to", t.sz, ("int", t.to.sz, int(t.to.u), int(not t.to.u), 0, 0, 0)))
            elif t.k == "ptr" and (t.to.k != "struct" or not t.to.st.said):
                ds.append(("int", t.sz, 0, 0, 3, 0, 0))
            elif t.k == "int":
                ds.append(("int", max(t.sz, 2), int(t.u), int(not t.u), 0, 2 * (t.sz == 4),
                           int(t.sz < 4)))
    make, out = Settle(far, lambda: ""), {}
    for a, ds in at.items():
        ds = [d for d in ds if d[0] in ("fp", "fn", "ptr", "to", "int", "lib")]
        sizes = [d[1] for d in ds]
        if not any(d[0] != "int" or any(d[2:]) for d in ds):
            continue                         # nobody knows
        z = max(sizes, key=lambda n: (sizes.count(n), -n))
        out[a] = make.one([d for d in ds if d[1] == z])
    ways = {}
    for _, _, ws in seen:
        for name, pat, call in ws:
            ways.setdefault(name, []).append((pat, call))
    for name, pats in ways.items():
        own = next((p for p, call in pats if not call), None)
        calls = [p for p, call in pats if call]
        n = sum(int(w) if w else 1 for w in own) if own else \
            max((sum(int(w) for w in p) for p in calls), default=0)
        calls = [p for p in calls if sum(int(w) for w in p) == n]
        best = max(calls, key=lambda p: (calls.count(p), -len(p), str(p)), default=None)
        if own and 0 not in own:
            best = own
        elif own and best:                   # words that the function does not look at
            got, k, cuts = [], 0, {}
            for w in own:
                cuts[k] = w
                k += int(w) if w else 1
            k = 0
            for w in best:
                w = w if not cuts.get(k, 1) and (w == 1 or not cuts.get(k + 1, 1)) else \
                    cuts.get(k) or 1
                got.append(w)
                k += int(w)
            best = tuple(got) if sum(int(w) for w in got) == n else None
        if best:
            widths[name] = best
    return {a: out[find(a)] for a in every if find(a) in out}, widths


def guessed(t):
    """a pointer of which only that is known (Settle.one)"""
    return t.k == "ptr" and t.to is ANY


def free(t):
    """a long, or a pointer type that has no struct of the object in it"""
    k = t.k
    if k == "int" and t.sz == 4:
        return True
    while t is not None and t.k in ("ptr", "arr"):
        t = t.to
    return k == "ptr" and t is not None and (t.k == "int" or t.k == "struct" and
                                             t.st.said is not None)


def barred(ob, cname):
    """the headers that say something else of a name of the object"""
    h = ob.headers
    if ob.barred is None:
        ob.barred = set()
        if any(x.target[:2] == ("E", "__stklen") and not x.group for fs in
               ob.obj.fixups.values() for x in fs):              # -N, and nothing declares it
            ob.barred = {n for n, words in h.words.items() if "_stklen" in words}
        for s in {*ob.obj.publics, *ob.obj.externals, *ob.funcs}:
            n, mine = cname(s), s not in ob.obj.externals or s in ob.obj.publics
            for hd, words in h.words.items():
                if n in words and (mine or not ob.opt.is_cdecl(s) or n in h.odd[hd] or
                                   n not in h.funcs and n not in h.vars):
                    ob.barred.add(hd)
    return ob.barred


class Fact:
    """what the code does with a local or a parameter"""

    def __init__(self, name, t, off, order):
        self.name, self.t, self.off, self.order = name, t, off, order
        self.sets, self.steps, self.lib = [], [], []     # values; (step, in a loop?); names
        self.first = self.limit = self.index = self.back = self.zero = 0
        self.near = []                       # numbers it is compared with


class Naming:
    """names for the locals and parameters from what is done with them, as an object keeps none:
    i for what counts a loop, p for a pointer, fp for a FILE *, the name that a header gives the
    parameter where it goes, v1 and a1 where the use says nothing.  From the tree alone, and in
    the order of the code, so that a function gets the same ones each time"""
    ROW = {"i": "ijk", "p": "pqr", "s": "st", "n": "nm", "x": "xyz"}
    # the names of the headers that say what a thing is, and what is written for each
    SAID = {"handle": "fd", "path": "path", "filename": "path", "pathname": "path", "buf": "buf",
            "buffer": "buf", "len": "len", "nbyte": "len", "nbytes": "len", "maxlen": "len",
            "src": "src", "dest": "dest", "format": "fmt", "mode": "mode", "c": "c", "ch": "c",
            "size": "size", "access": "access", "drive": "drive", "dir": "dir", "s": "s",
            "delim": "delim", "status": "status", "offset": "offset", "whence": "whence"}
    GIVEN = {"strlen": "len", "open": "fd", "_open": "fd", "creat": "fd", "_creat": "fd",
             "dup": "fd", "fileno": "fd", "getc": "c", "fgetc": "c", "getchar": "c",
             "getch": "c", "getche": "c", "toupper": "c", "tolower": "c", "read": "n",
             "_read": "n", "write": "n", "_write": "n", "fread": "n", "fwrite": "n"}

    def __init__(self, gen):
        self.g, self.facts, self.n = gen, {}, 0
        for a in sorted(gen.args):
            self.fact(a[1], a[2], a[0])
        for a in sorted(gen.locals, reverse=True) + [
                a for g in sorted(gen.flocals) for a in sorted(gen.flocals[g], reverse=True)]:
            self.fact(a[1], a[2], a[0])
        for key, c in sorted((k, c) for k, c in gen.cells.items() if k[0] == "r"):
            self.fact(gen.regname(key[1]), gen.scalar(c), None)
        self.calls = {}                      # {id of a call: its prototype in a header}
        for key, f in gen.lib.items():
            for x in gen.protos.get(key, ()) if hasattr(f, "names") else ():
                self.calls[id(x)] = key, f
        self.pairs = []                      # what is compared in a loop
        self.visit(gen.body, 0)
        for a, b in self.pairs:
            a.limit += bool(b.steps or b.index)
            b.limit += bool(a.steps or a.index)

    def fact(self, name, t, off):
        if name not in self.facts:
            self.facts[name] = Fact(name, t, off, len(self.facts))

    def at(self, lv):
        """the Fact of a place, if it is one of a variable of its own"""
        if not isinstance(lv, LV) or not isinstance(lv.base, tuple):
            return None
        name = None
        if lv.base[0] == "r":
            name = self.g.regname(lv.base[1])
        elif lv.base == ("f",):
            v = self.g.var_at(("f",), lv.off)
            name = v[2] if v is not None else None
        return self.facts.get(name)

    def of(self, v):
        """the Fact of a value that is a variable's, or the address of one"""
        while isinstance(v, N) and v.op in ("z", "s", "lo", "pa", "t", "fa", "old"):
            v = v.a[1] if v.op in ("fa", "old") else v.a[0]
        return self.at(v.a[0]) if isinstance(v, N) and v.op in ("ld", "ref", "lea", "pre") and \
            v.a else None

    def visit(self, lst, deep):
        for s in lst:
            loop = deep + (s.kind in ("while", "do", "loop"))
            for x in [s.x] + (list(s.other[0]) if s.kind == "while" and s.other else []):
                if isinstance(x, N):
                    self.look(x, loop)
            if s.kind == "ret" and isinstance(s.x, N) and self.of(s.x):
                self.of(s.x).back += 1
            if s.body:
                self.visit(s.body, loop)
            if s.kind == "if" and s.other:
                self.visit(s.other, loop)
            for _, b in s.other if s.kind == "sw" else ():
                self.visit(b, loop)

    def look(self, x, loop):
        for y in walk(x):
            for lv in y.a if isinstance(y.a, tuple) else ():
                f = self.at(lv)
                if f is not None and not f.first:
                    self.n += 1
                    f.first = self.n
                for _, z in lv.terms if isinstance(lv, LV) else ():
                    if self.of(z):
                        self.of(z).index += 1
            f = self.at(y.a[0]) if y.op in ("=", "pre", "o=") else None
            if f is not None and not y.a[0].terms:
                if y.op == "=":
                    f.sets.append(y.a[1])
                elif y.op == "pre":
                    f.steps.append((y.f, loop > 0))
                elif y.a[1].op == "k" and y.f[0] in "+-":
                    k = y.a[1].a[0]
                    f.steps.append((-k if y.f[0] == "-" else k, loop > 0))
                else:
                    f.sets.append(y)
            if y.op == "c":
                a, b = (self.of(z) for z in y.a)
                for f, v in ((a, y.a[1]), (b, y.a[0])):
                    if f is not None and v.op == "k":
                        f.near.append(v.a[0])
                if a is not None and b is not None and loop:
                    self.pairs.append((a, b))
            if y.op == "call" and id(y) in self.calls:
                key, p = self.calls[id(y)]
                for v, n in zip(self.g.fit(self.g.ordered(y), self.g.params[key]), p.names or ()):
                    if n and self.of(v):
                        self.of(v).lib.append(n)

    def role(self, f):
        """the name that a variable's use asks for, or None"""
        t, said = f.t, [self.SAID[n] for n in f.lib if n in self.SAID]
        said = max(said, key=lambda n: (said.count(n), -said.index(n))) if said else None
        if t.k == "arr":
            return said if said not in (None, "s", "c") else \
                "buf" if t.to.k == "int" and t.to.sz == 1 else "tab"
        if t.k == "struct":
            return t.st.name.lower() if t.st.said else "rec"
        if t.k == "fp":
            return "x"
        if t.k == "ptr":
            to = t.to
            if to is None or to.k == "fn":
                return "fn" if to else "p"
            if to.k == "struct":
                return "fp" if to.st.name == "FILE" or to.st.said and "FILE" in str(
                    self.g.decl(to, "")) else "p"
            if to.k == "int" and to.sz == 1 and not f.steps:
                return said or "s"
            return "p"
        ones = [s for s, loop in f.steps if abs(s) == 1 and loop]
        fixed = [v.a[0] for v in f.sets if v.op == "k"]
        given = set()
        for v in f.sets:
            while v.op in ("z", "s", "t", "lo"):
                v = v.a[0]
            if v.op == "?" and any(y.op == "call" and y.f.target == "__fgetc" for y in walk(v)):
                given.add("c")               # getc(fp)
                continue
            call = v.a[0] if v.op == "rv" else None
            s = self.calls.get(id(call))
            given.add(self.GIVEN.get(self.g.cname(s[0])) if s else None)
        if len(given) == 1 and None not in given:
            return given.pop()
        if f.sets and all(v.op == "rv" and v.a[0].op == "call" for v in f.sets) and \
                not f.steps and (f.off is None or f.off < 0):
            return "result"
        if ones and f.off is not None and f.off > 0 and ones[0] < 0 and not f.index:
            return "n"
        if ones and t.size() < 4 and (f.index or ones[0] > 0 and (f.near or f.limit)):
            return "i"
        if ones and ones[0] < 0:
            return "n"
        if ones and fixed:
            return "count"
        if said:
            return said
        if t.size() == 1:
            return "c"
        if f.sets and len(fixed) == len(f.sets) and set(fixed) <= {0, 1} and not f.steps and \
                len(fixed) > 1:
            return "flag"
        if f.back and (f.off is None or f.off < 0):
            return "result"
        if f.limit:
            return "n"
        if f.steps and 0 in fixed:
            return "count"
        return "i" if f.index and t.size() == 2 else None

    def names(self):
        """{the name by place: the name by use}"""
        g, h = self.g, getattr(self.g.ob, "headers", None)
        ob = g.ob.obj
        taken = KEYWORDS | {g.cname(s) for s in {*ob.publics, *ob.externals, *g.ob.funcs}} | \
            set(g.names) | set(DOS)
        if h is not None:
            taken |= {n for words in h.words.values() for n in words} | \
                {n for m in (h.odd, h.macros) for words in m.values() for n in words}
        out, args = {}, [f for f in self.facts.values() if f.off is not None and f.off > 0]
        rest = [f for f in self.facts.values() if f not in args]
        locs = 0
        args.sort(key=lambda f: [a[1] for a in g.arglist()].index(f.name))
        for f in args + sorted(rest, key=lambda f: (not f.first, f.first, f.order)):
            role = self.role(f)
            if role is None:
                locs += f not in args
                role = f"a{args.index(f) + 1}" if f in args else f"v{locs}"
                forms = itertools.chain([role], (f"{role}_{k}" for k in itertools.count(2)))
            else:
                forms = itertools.chain(self.ROW.get(role, [role]),
                                        (f"{role}{k}" for k in itertools.count(2)))
            out[f.name] = n = next(n for n in forms if n not in taken)
            taken = taken | {n}
        return out


class Free(lift.Call):
    """a call with only the words that no parameter is declared for"""
    def __init__(self, target, call, how):
        super().__init__(target, call.pascal, how, call.near)


PREC = {"*": 13, "/": 13, "%": 13, "+": 12, "-": 12, "<<": 11, ">>": 11, "<": 10, ">": 10,
        "<=": 10, ">=": 10, "==": 9, "!=": 9, "&": 8, "^": 7, "|": 6, "&&": 5, "||": 4,
        "?": 3, "=": 2, ",": 1}
SWAP = {"<": ">", ">": "<", "<=": ">=", ">=": "<="}
BY_USE = True                                # names by use, not arg_4, loc_2 and si_
KEYWORDS = set("""asm auto break case cdecl char const continue default do double else enum
extern far float for goto huge if int interrupt long near pascal register return short signed
sizeof static struct switch typedef union unsigned void volatile while _cs _ds _es _ss _AX _BX
_CX _DX _SI _DI _BP _SP class delete friend inline new operator private protected public
template this virtual _ES _DS _CS _SS _AL _AH _BL _BH _CL _CH _DL _DH _FLAGS""".split())
FP = ["#define FP_SEG(p) ((unsigned)(void _seg *)(void far *)(p))",
      "#define FP_OFF(p) ((unsigned)(p))"]
# as DOS.H has them
DOS = {"geninterrupt": ["void __int__(int);", "#define geninterrupt(n) __int__(n)"],
       "disable": ["#define disable() __emit__((char)0xFA)"],
       "enable": ["#define enable() __emit__((char)0xFB)"],
       "inportb": ["unsigned char __inportb__(int);", "#define inportb(p) __inportb__(p)"],
       "outportb": ["void __outportb__(int, unsigned char);",
                    "#define outportb(p, v) __outportb__(p, v)"]}


IN_DOS = {"void __emit__();", *(s for lines in DOS.values() for s in lines)}
ISCTYPE = {1: "isspace", 2: "isdigit", 4: "isupper", 8: "islower", 12: "isalpha", 14: "isalnum",
           18: "isxdigit", 32: "iscntrl", 64: "ispunct"}


SHIFT = 0x4000                               # see Gen.frame_blocks


def fgroup(off):
    """which block's variable a place of the frame is (Gen.frame_blocks); 0: the function's"""
    return -off // SHIFT if off < 0 else 0


class Gen:
    def __init__(self, func, body, choose=lambda key, n, at=0: 0):
        self.f, self.body, self.choose = func, body, choose
        self.body0 = body                    # as the shaper left it: for frame_blocks
        self.flat = False                    # every place of the frame the function's own
        self.fblock = 0                      # the reading: a variable for each block
        self.fscopes_, self.fopen = {}, set()        # see frame_blocks()
        self.fwin, self.fslots, self.flocals, self.flists = {}, [], {}, {}
        self.ob = func.ob
        self.far_data = func.model in "clh"
        self.far_code = func.model in "mlh"
        self.areas, self.cells = {}, {}
        self.vars = {}                       # region -> [(start, end, name, Area)]
        self.structs, self.blobs = [], {}
        self.names = {}
        self.protos, self.funcs = {}, {}
        self.unknown = []
        self.scopes_ = {}                    # see scopes()
        self.mk_fp = self.fp = False
        self.dos, self.bare = set(), set()   # names of DOS.H; those that may not be macros
        self.emits = []                      # instructions given by __emit__
        self.via = None                      # inside *p: is p far?
        self.reads = 0                       # where the place is read, if it is
        self.touched = set()                 # the object's structs the text looks into
        self.first = {}                      # what was written before a value's text
        self.memo, self.within = {}, 0       # the texts of the expression being written: written()
        self.takes = {}                      # names used
        self.used = {}
        self.segs, self.by_index = set(), set()    # reached by the segment; by DS and an index
        self.both = set()                    # reached both ways: see twice()
        self.unsaid = set()                  # functions whose address goes by push cs
        self.twins = []                      # places of one size, one copied to the other
        self.doubts = {}                    # segment -> the places that may be strings
        self.parts = {}                      # the C in pieces: tools/whole.py
        self.lib, self.heads = {}, set()     # {symbol: a prototype of the headers}; headers used
        self.saids, self.refused = {}, None  # {type of the library written: its header}
        self.inplace = False                 # is __abs__ used?
        self.called = {}                     # {arg_4, loc_2, si_: the name to write}
        self.named_ = None                   # how often each register variable is named (named_twice)
        self.ends = None                     # where each statement ends, for under_way
        self.known = {}                      # {(area's key, offset): the library's type of it}
        self.changed()
        self.spoken = {}                     # {id of a statement: (it, registers)}: see said()
        self.rinit, self.finit = {}, {}      # see begin_registers() and begin_frame()
        self.begins = set()                  # ids of the statements that finit's declarations say

    # ---- the trees, each walked once

    def changed(self):
        """the expressions of the statements are not what they were: walk them again"""
        self.walked, self.rows, self.memo = {}, None, {}

    def turned(self):
        """a tree of the graph itself was changed.  To be called wherever the arguments of an N, or
        the base or the terms of a LV, are set: the next try starts from what is left here
        (decompile.Decompiler.origin)"""
        self.f.lifter.turned += 1
        self.changed()

    def tree(self, x):
        """walk(x), kept until something changes the trees.  The list holds x, so that no other
        tree gets its id"""
        got = self.walked.get(id(x))
        if got is None:
            got = self.walked[id(x)] = walk(x)
        return got

    def exprs(self):
        """[(statement, expression in it, its nodes)] of the body, in the order of the text"""
        if self.rows is None or self.rows[0] is not self.body:
            self.rows = self.body, [
                (s, x, self.tree(x)) for s in self.stmts(self.body)
                for x in [s.x] + (list(s.other[0]) if s.kind == "while" and s.other else [])
                if isinstance(x, N)]
        return self.rows[1]

    # ---- pass 1: what the code says of each place

    def fine(self, kind, at=0):
        """is a form that reads better to be written here?  See decompile.Choices.fine"""
        fn = getattr(self.choose, "fine", None)
        return fn is not None and fn(kind, at)

    def area(self, key):
        if key not in self.areas:
            self.areas[key] = Area(key)
        return self.areas[key].find()

    def cell(self, lv):
        """the Cell of a place"""
        if isinstance(lv.base, tuple) and lv.base[0] == "p":
            c = self.cells.get(lv.base)
            if c is None:
                c = self.cells[lv.base] = Cell(lv.base, lv.sz)
                c.type = UCHAR if lv.sz == 1 else UINT
            return c
        if isinstance(lv.base, tuple) and lv.base[0] == "r":
            key = ("r", lv.base[1])
            c = self.cells.get(key)
            if c is None:
                c = self.cells[key] = Cell(key, 1 if lv.base[1][1:2] in ("l", "h") else 2)
            return c.find()
        a = self.area_of(lv)
        scales = tuple(sorted((c for c, _ in lv.terms), key=lambda c: -abs(c))) if lv.terms else ()
        key = (a.key, scales, lv.off, lv.sz)
        c = self.cells.get(key)
        if c is None:
            c = self.cells[key] = Cell(key, lv.sz)
            a.accs.append((scales, lv.off, lv.sz, c))
        if lv.seg is not None:
            self.by_segment(lv.seg, lv.base)     # mov ax,seg t; mov es,ax: extern char far t[]
        if lv.seg is None and lv.terms and isinstance(lv.base, tuple) and lv.base[0] == "g":
            self.by_index.add(lv.base[1])
        c.find().fp |= isfp(lv.sz)
        return c.find()

    def held(self, lv):
        """is a place known to hold a pointer?  cell() would make one that nothing uses"""
        c = self.cells.get((self.area_of(lv).key, tuple(sorted(
            (c for c, _ in lv.terms), key=lambda c: -abs(c))), lv.off, lv.sz))
        return c is not None and self.scalar(c.find()).k == "ptr"

    def by_segment(self, seg, base):
        """note a variable that the code reaches by its segment: far, or, in the huge model,
        declared extern (cdecl.c:1513)"""
        if isinstance(seg, tuple) and base[0] == "g" and self.ob.lies_in(seg[1], base[1]):
            self.segs.add(base[1])

    def area_of(self, lv):
        if isinstance(lv.base, N):
            c = self.pointer(lv.base)
            if c is None and lv.base.op == "j":
                return self.area(("*j",) + tuple(self.jkey(y) for y in lv.base.a))
            if c is None:
                return self.area(("expr", id(lv.base)))
            c.isptr += 4
            if c.ptr is None:
                c.ptr = self.area(("*", c.key))
            return c.ptr.find()
        if lv.base[0] == "f":
            return self.area(("f",))
        return self.area(lv.base)

    def jkey(self, y):
        """half of a pointer made of a segment and an offset: the same key where the same thing is
        pointed to"""
        while y.op == "b" and y.f in "+-" and y.a[1].op == "k":
            y = y.a[0]
        c = self.pointer(y)
        return c.key if c is not None else id(y)

    def pointer(self, x):
        """the Cell that holds the pointer x, or None"""
        while x.op in ("old", "pa", "ref", "=", "?", "rv", "lo", ","):
            if x.op == "old":
                x = x.a[1]
            elif x.op == "ref":
                return self.cell(self.all_of(x))
            elif x.op == "=":
                return self.cell(x.a[0])
            elif x.op == "?":
                x = x.a[1]
            elif x.op == "rv":
                return None if x.a[0].op == "port" else self.retcell(x.a[0], x.sz)
            elif x.op == ",":
                x = x.a[-1]
            else:
                x = x.a[0]
        if x.op == "ld":
            return self.cell(x.a[0])
        if x.op == "pre":
            return self.cell(x.a[0])
        return None

    @staticmethod
    def all_of(x):
        """the place whose value a ref has: of a far pointer the step is of the offset"""
        lv = x.a[0].a[0]
        return lv.moved(0, 4) if x.sz == 4 and lv.sz == 2 else lv

    def retcell(self, call, sz):
        t = call.f.target
        if isinstance(t, N):
            key = ("ret", id(t))
            c = self.pointer(t)
            if c is not None:
                key = ("ret", c.key)
        else:
            key = ("ret", t)
        c = self.cells.get(key)
        if c is None:
            c = self.cells[key] = Cell(key, 0)
        c.fp |= isfp(sz)
        c.sz = max(c.sz, sz)
        return c

    def vote(self, x, u, w=2):
        """x was used as unsigned (u) or signed"""
        lift.WORK[0].spend()
        if x.op in ("ld", "ref", "old", "=", "rv", "o=", "pre"):
            c = self.pointer(x)
            if c is not None and c.sz == x.sz:
                if u:
                    c.u += w
                else:
                    c.s += w
        elif x.op == "b" and x.f in ("+", "-", "&", "|", "^", "*", "<<"):
            if u:
                leaves = [y for y in x.a if y.op != "k"]
                for y in leaves:
                    self.vote(y, u, w / 2 / len(leaves))
            else:
                for y in x.a:
                    self.vote(y, u, w)
        elif x.op == "?":
            for y in x.a[1:]:
                self.vote(y, u, w)

    def counts(self, x):
        """x is used as no pointer is"""
        if x.op in ("ld", "ref", "old", "=", "o=", "pre", "rv"):
            c = self.pointer(x)
            if c is not None and c.sz == 2 and x.sz == 2:
                c.nums += 1
        elif x.op == "call" and x.sz == 2 and not x.f.fp:
            self.retcell(x, 2).nums += 1
        elif x.op == "?":                    # what either gives is one
            for y in x.a[1:]:
                self.counts(y)
        elif x.op == "b" and x.f in ("+", "-"):
            if x.f == "-" and x.a[1].op != "k" and getattr(self.choose, "plain", None) is not None:
                return                       # p - q is a number, and they are not
            for y in x.a:
                self.counts(y)

    def scales(self, lv, a):
        """note how the indexes of a place were multiplied, where they tell m[i][0] from m[i * 8]"""
        for n, t in lv.terms:
            if abs(n) > 4:
                how = self.f.scaled(t.at, self.now, abs(n))
                if how is not None:
                    a.whole[abs(n)] = how

    def look(self, x):
        """collect from one expression"""
        lift.WORK[0].spend()
        if isinstance(x, LV):
            c = self.cell(x)
            c.ats.append(self.now)
            if x.terms:
                self.scales(x, self.area_of(x))
            if not isinstance(x.base, N) and x.terms:
                self.places.append(x)
            if isinstance(x.base, N) and x.terms and x.off > 0:
                a = self.area_of(x)          # an index and an offset
                a.ats.append(self.now)
                if x.base.op == "ld" and x.base.sz == 4 and \
                        not any(t.op == "ld" and lift._isreg(t.a[0]) for _, t in x.terms):
                    a.votes[x.off] = a.votes.get(x.off, 0) + (
                        1 if self.f.is_les(x.base.at) else -1)
            if isinstance(x.base, N) and len(x.terms) > 1 and x.way:
                self.area_of(x).ways[x.off] = x.way
            if isinstance(x.base, N):
                self.look(x.base)
            for _, t in x.terms:
                self.look(t)
                self.counts(t)
            return
        if not isinstance(x, N):
            return
        if x.at:
            self.now = x.at
        op = x.op
        if op == "b" and x.f == "<<" and x.a[0].op == "z" and \
                x.a[0].a[0].at in self.f.lifter.cwds:
            x.a = (N("s", x.a[0].a, 4, None, x.a[0].at), x.a[1])     # (long)i << 16, i signed
            self.turned()
        if op == "lea" or op == "fa" and x.a[1].op == "lea":
            lv = x.a[0] if op == "lea" else x.a[1].a[0]
            a = self.area_of(lv)
            a.accs.append((tuple(sorted((c for c, _ in lv.terms), key=lambda c: -abs(c))),
                           lv.off, 0, None))
            self.scales(lv, a)
            if op == "fa" and isinstance(lv.base, tuple):
                self.by_segment(x.a[0].f, lv.base)
            if isinstance(lv.base, N):
                self.look(lv.base)
            for _, t in lv.terms:
                self.look(t)
                self.counts(t)
            return
        if op == "?" and x.a[1].op != x.a[2].op and x.a[1].sz <= 2:      # c ? f() : (i = 1);
            for y in x.a[1:]:
                if y.op == "call":
                    self.retcell(y, 2)
        if op == "b" and x.f not in ("+", "-") or op == "n" or op == "s" and x.a[0].sz == 2:
            for y in x.a:
                self.counts(y)
        elif op == "o=" and x.f not in ("+", "-"):
            self.cell(x.a[0]).nums += 1
            self.counts(x.a[1])
        elif op == "c" and x.a[1].op == "k" and 0 < x.a[1].a[0] < 0xFFFF:
            self.counts(x.a[0])
        for y in x.a:
            self.look(y)
        if x.at:
            self.now = x.at
        if op == "ref" and x.sz == 4 and x.a[0].a[0].sz == 2:
            self.cell(self.all_of(x)).isptr += 4
        if op == "i2f":                      # a word is signed: an unsigned goes by a long
            self.vote(x.a[0], x.f == "u", 4)
            return
        if isfp(x.sz) and op != "=" or op == "=" and isfp(x.a[0].sz):
            return
        if op in ("bf", "bf="):
            self.cell(x.a[0]).bits.add(x.f)
        if op == "c" or op == "b" and x.f == "-":
            c, d = (self.pointer(y) if y.op in ("ld", "ref", "rv", "=") else None for y in x.a)
            if c is not None and d is not None and c is not d and c.sz == d.sz == 2 and \
                    "p" not in (c.key[0], d.key[0]) and not self.far_data:
                (self.likes if op == "c" else self.froms).append((c, d) if op == "c" else (d, c))
        if op == "b" and x.f in ("/s", ">>s") and x.a[1].op == "k" and not self.far_data and \
                x.a[0].op == "b" and x.a[0].f == "-" and x.a[0].sz == 2 and x.a[0].a[1].op != "k":
            self.quotients.append(x.a[0].a)
        if op == "c" and self.far_data and x.sz == 2 and x.f[1] == "u" and x.f[0] in SWAP and all(
                y.op == "ld" and not lift._isreg(y.a[0]) for y in x.a):
            self.orders.append([y.a[0] for y in x.a])
        if op in ("=", "o=") and x.a[0].sz == 1:
            u = self.minus1(x.a[1])          # --c: dec al to a signed place, add al,-1 if not
            if u is not None:
                self.cell(x.a[0]).u += 5 * u
                self.cell(x.a[0]).s += 5 * (not u)
        if op == "lo" and self.far_data and x.a[0].op == "b" and x.a[0].f == "-" and \
                all(y.op == "z" and y.a[0].sz == 2 for y in x.a[0].a):
            for y in x.a[0].a:               # xor dx,dx; sub ax,[q]; sbb dx,0 and only AX used
                for z in y.a[0].a[1:] if y.a[0].op == "?" else (y.a[0],):
                    z = self.offset_in(z)
                    if z is not None:
                        self.cell(z.a[0].moved(0, 4)).isptr += 2
        if op == "b" and x.f == "-" and x.sz == 4 and self.far_data and \
                all(y.op == "z" and y.a[0].sz == 2 for y in x.a):
            # both halves used: (long)u - v of two unsigned leaves the same
            z = [self.offset_in(y.a[0]) for y in x.a]
            if None not in z and self.choose(("offsets", x.at), 2, x.at):
                for y in z:
                    self.cell(y.a[0].moved(0, 4)).isptr += 4
        if op in ("z", "s"):
            self.vote(x.a[0], op == "z", 4 if x.a[0].sz == 1 else 2)
        elif op == "b":
            f = x.f
            if f in (">>u", "/u", "%u"):
                self.vote(x.a[0], True, 4)
            elif f in (">>s", "/s", "%s"):
                self.vote(x.a[0], False, 4)
            elif f == "*u":
                self.vote(x, True, 2)
            elif x.sz == 2 and f == "+" and x.a[1].op == "b" and x.a[1].f == "+" and \
                    x.a[1].a[1].op == "k" and x.a[0].op == "ld":
                self.vote(x.a[0], True, 3)   # u + (i + 4): the same
                self.vote(x.a[1], False, 3)
            elif x.sz == 2 and f in ("*", "&", "|", "^") and x.a[1].op != "k" and any(
                    y.op == "b" and y.f == f and y.a[1].op == "k" for y in x.a):
                for y in x.a:                # i * 3 * u: TCC moves the 3 to the end unless i * 3
                    apart = y.op == "b" and y.f == f and y.a[1].op == "k"    # is converted
                    self.vote(y, not apart, 3)       # (constfld.c:340-343, :714-741)
            elif x.sz == 2 and f in ("+", "*", "&", "|", "^") and x.a[1].op == "b" and \
                    x.a[1].f == f and all(y.op != "k" for y in x.a[1].a):
                self.vote(x.a[0], True, 3)   # u + (i + j): TCC makes one sum of them unless i + j
                self.vote(x.a[1], False, 3)  # is converted (constfld.c:340-345, :663-685)
            elif f == "-" and x.a[1].op == "k":
                if x.a[1].f == "sub":
                    self.vote(x.a[0], True, 3)
                elif x.a[1].f == "add":
                    self.vote(x.a[0], False, 1)
            if self.ahead(x):                # s + (p - q): p and q are both pointers, or neither
                p, q = (self.pointer(y) for y in x.a[1].a)
                if p is not None and q is not None and p is not q and p.sz == q.sz == 2:
                    self.copies.append((p, q))
            if x.sz == 4:
                for y in x.a:
                    c = self.pointer(y) if y.op in ("ld", "ref", "old", "rv") else None
                    if c is not None and c.sz == 4:
                        c.long += 3
        elif op == "n" and x.sz == 4:
            c = self.pointer(x.a[0])
            if c is not None and c.sz == 4:
                c.long += 3
        elif op == "c":
            sign = x.f[1]
            for y in x.a if sign else ():
                other = x.a[1] if y is x.a[0] else x.a[0]
                if sign == "u":
                    self.vote(y, True, 4 if other.op == "k" or x.sz == 1 else 2)
                    if other.op != "k" and x.sz == 2:
                        self.either.append((y, other))
                else:
                    self.vote(y, False, 4)
            for p, q in ((x.a[0], x.a[1]), (x.a[1], x.a[0])):
                if q.op == "k" and q.sz == 1 and q.a[0] > 0x7F:
                    self.vote(p, True, 1)
        elif op == "=":
            lv, v = x.a
            if v.op == "ld" and v.sz == lv.sz > 1 and not lift._isreg(lv) and \
                    not lift._isreg(v.a[0]):
                self.twins.append((self.cell(lv), self.cell(v.a[0])))
            if v.op == "hi" and lv.base in (("p", "ds"), ("p", "es")):
                c = self.pointer(v.a[0])     # _DS = FP_SEG(p)
                if c is not None and c.sz == 4:
                    c.isptr += 2
            if v.op == "k" and lv.sz == 1 and v.a[0] > 0x7F or x.at in self.f.lifter.surely:
                self.cell(lv).u += 1
            if lv.sz == 4:
                self.link(self.cell(lv), v)
                if v.op in ("n", "b", "s", "z", "f2i"):
                    self.cell(lv).long += 3
            elif lv.sz == 2 and (not self.far_data or v.op == "lea" and isinstance(
                    v.a[0].base, tuple) and v.a[0].base not in self.code_offsets()):
                self.link(self.cell(lv), v)
                if self.far_data:            # a near pointer
                    self.cell(lv).near = True
                    self.cell(lv).isptr += 1
                if v.op == "b" and v.f in "+-" and v.a[0].op == "ld" and \
                        lift.same_place(v.a[0].a[0], lv):
                    self.steps.append((lv, v.a[1]))
        elif op == "o=":
            if x.f in ("+", "-") and x.sz == 2:
                self.steps.append(x.a)
            if x.f in (">>u", "/u"):
                self.cell(x.a[0]).u += 4
            elif x.f in (">>s", "/s"):
                self.cell(x.a[0]).s += 4
            if x.sz == 2 and x.f in ("+", "-", "&", "|", "^") and not isinstance(x.a[1], LV):
                d = self.pointer(x.a[1]) if x.a[1].op in ("ld", "ref", "rv") else None
                if d is not None and d.sz == 2:
                    self.adds.append((d, self.cell(x.a[0])))
            if x.sz == 4:
                for c in (self.cell(x.a[0]), self.pointer(x.a[1])):
                    if c is not None and c.sz == 4:
                        c.long += 3
        elif op == "pre" and x.a[0].sz == 2:
            self.steps.append((x.a[0], K(abs(x.f))))
        elif op == "pa":
            c = self.pointer(x.a[0])
            if c is not None:
                c.isptr += 2
                if c.ptr is None:
                    c.ptr = self.area(("*", c.key))
                self._mult(c.ptr.find(), x.a[1])
        elif op == "old" and x.a[0].op == "o=" and x.a[0].f in "+-" and x.a[1].op == "ld" and \
                x.a[0].a[1].op == "k" and x.a[0].a[1].a[0] not in (1, 0xFFFF):    # f(p++): an
            # int only steps by 1, and p by the size of what it points to
            # And only ++ and -- load the old value and then step (cgexpr.c:977-1015), so what is
            # added is the size of one element, also of two or four bytes
            c = self.pointer(x.a[1])
            if c is not None:
                if c.ptr is None:
                    c.isptr += 2
                    c.ptr = self.area(("*", c.key))
                c.ptr.find().post = abs(lift._s16(x.a[0].a[1].a[0]))
        elif op == "call":
            self.call_seen(x)
        elif op == "rv" and x.sz == 2 and x.a[0].op == "call" and not x.a[0].f.fp:
            # AX as it came: a char's would have been made an int first (cbw, cgoper.c:405-407),
            # whoever takes it.  So the function gives an int, also where another call's result is
            # used as a char
            self.retcell(x.a[0], 2)

    def summands(self, z):
        """(the loads of places in memory among what a word z adds, the terms, the constant): if
        z is the offset of a far pointer, p + i + 5, one of them is the pointer's"""
        base, terms, off = None, ((1, z),), 0
        if z.op == "b" and z.sz == 2:
            base, terms, off = self.f.lifter.lin(z)
        return [t for c, t in terms if base is None and c == 1 and t.op == "ld" and t.sz == 2 and
                not lift._isreg(t.a[0])], terms, off

    def offset_in(self, z):
        """the load of the pointer whose offset z is, by itself or with something added"""
        return next(iter(self.summands(z)[0]), None)

    @staticmethod
    def minus1(v):
        """x - 1 in a byte: True if it was made for an unsigned one, False signed, None: other"""
        while v.op == "bw":
            v = v.a[0]
        if v.op == "b" and v.sz == 1 and v.a[1].op == "k":
            if v.f == "+" and v.a[1].a[0] == 0xFF or v.f == "-" and v.a[1].f == "add" and \
                    v.a[1].a[0] == 1:
                return True
            if v.f == "-" and v.a[1].a[0] == 1:
                return False
        return None

    def _mult(self, a, x):
        b, t, c = self.f.lifter.lin(x)
        a.mult += [abs(k) for k, _ in t] + ([abs(c)] if c else [])

    @staticmethod
    def ahead(x):
        """is x a + (b - c), b - c made first and added to an a that was loaded after it?  Then
        b - c is a number: of an int and a pointer the pointer is what TCC adds to"""
        if x.op != "b" or x.f != "+" or x.sz != 2:
            return False
        a, b = x.a
        return a.op == "ld" and b.op == "b" and b.f == "-" and b.a[1].op != "k" and \
            a.at > b.at and all(y.op in ("ld", "ref") for y in b.a)

    def link(self, c, v):
        """a pointer copied from another points to the same things"""
        while v.op in ("?", ","):
            if v.op == "?":
                self.link(c, v.a[1])
                v = v.a[2]
            else:
                v = v.a[-1]
        if v.op == "fa" or v.op == "lea":
            c.isptr += 1
            lv = v.a[1].a[0] if v.op == "fa" and v.a[1].op == "lea" else \
                v.a[0] if v.op == "lea" else None
            if lv is not None and c.sz == (4 if v.op == "fa" else 2) and \
                    not isinstance(lv.base, N) and lv.base[0] == "g" and lv.off == 0 and \
                    not lv.base[1].startswith("@") and lv.base[1] not in self.ob.funcs:
                self.points.append((c, lv))
            return
        if v.op in ("ld", "ref", "=", "rv", "old"):
            d = self.pointer(v)
            if d is not None and d.sz == c.sz and d is not c and "p" not in (c.key[0], d.key[0]):
                self.copies.append((c, d))
        elif v.op == "pa":
            d = self.pointer(v.a[0])
            c.isptr += 1
            if d is not None and d is not c:
                self.copies.append((c, d))
                if v.a[1].op == "k":
                    self.sums.add((id(c), id(d)))

    def join_copies(self):
        """pointers copied to each other share what they point to, when one is a pointer"""
        for _ in self.twins:                 # s = t: with bit-fields in one, both have them
            for c, d in self.twins:
                c.bits = d.bits = c.bits | d.bits
        change = True
        while change:
            change = False
            for c, d in self.copies:
                if (id(c), id(d)) in self.sums and self.unlike(c, d):
                    continue
                if c.ptr is None and d.ptr is None:
                    if (c.isptr > 0) != (d.isptr > 0) and c.sz == 4:
                        c.isptr, d.isptr = max(c.isptr, 1), max(d.isptr, 1)
                        change = True
                    continue
                a = c.ptr.find() if c.ptr else None
                b = d.ptr.find() if d.ptr else None
                if a is b:
                    continue
                if (c if a is None else d).nums and (a is None or b is None):
                    continue                 # a union, or one register for two variables
                if a is None:
                    c.ptr, c.isptr = b, max(c.isptr, 1)
                elif b is None:
                    d.ptr, d.isptr = a, max(d.isptr, 1)
                else:
                    b.up = a
                    a.accs += b.accs
                    a.votes.update(b.votes)
                    a.whole.update(b.whole)
                    a.ways.update(b.ways)
                    a.mult += b.mult
                    a.post = a.post or b.post
                change = True
        self.join_longs()

    def join_longs(self):
        """what is copied from or to a long is a long too, when nothing says that it is a
        pointer.  Between a long and a far pointer TCC only warns, but it refuses a far pointer
        for an int, i = p = l (exprpars.c:936-941, :974-978)"""
        pairs = [(c, d) for p in self.copies for c, d in (p, p[::-1])]
        more = True
        while more:
            more = False
            for c, d in pairs:
                c, d = c.find(), d.find()
                if c.sz == d.sz == 4 and (c.long or c.u or c.s) and \
                        not (d.long or d.u or d.s) and \
                        not any(x.isptr or x.ptr or x.fn or x.fp or x.type for x in (c, d)):
                    d.long, more = 1, True

    def unlike(self, c, d):
        """p = q + 14, and p steps by less than something that q points to is wide: p does not
        point to what q does.  A pointer steps by the size of its element, and q + n has q's
        type (exprchk.c:288-300, exprpars.c:897-902): the sum was the address of a member,
        r = q->items, or was cast"""
        far = 4 if self.far_data else 2
        b = d.ptr.find() if d.ptr is not None else None
        if b is None:
            return False
        step = 0
        for lv, v in self.steps:
            if v.op != "k":
                continue
            if isinstance(lv.base, tuple) and lv.base[0] == "r":
                e = self.cells.get(("r", lv.base[1]))
            else:
                scales = tuple(sorted((k for k, _ in lv.terms), key=lambda k: -abs(k)))
                e = self.cells.get((self.area_of(lv).key, scales, lv.off, far))
            if e is not None and e.find() is c.find():
                n = v.a[0] if v.a[0] < 0x8000 else 0x10000 - v.a[0]
                step = n if not step else min(step, n)
        return bool(step) and any(not sc and not isfp(z) and z in (2, 4) and z > step
                                  for sc, _, z, _ in b.accs)

    def share(self):
        """p += 20: the size of what p points to; p = table: the table's elements are that"""
        far = 4 if self.far_data else 2
        for lv, v in self.steps:
            if isinstance(lv.base, tuple) and lv.base[0] == "r":
                c = self.cells.get(("r", lv.base[1]))
            else:
                a = self.area_of(lv)
                scales = tuple(sorted((c for c, _ in lv.terms), key=lambda c: -abs(c)))
                c = self.cells.get((a.key, scales, lv.off, far))
            if c is not None and c.find().ptr is not None:
                self._mult(c.find().ptr.find(), v)
        for c, lv in self.points:
            c = c.find()
            g = self.area(lv.base)
            if c.ptr is None or g.share is not None:
                continue
            p = c.ptr.find()
            tops = [abs(s[0]) for s, _, _, _ in g.accs if s]
            n = max(tops) if tops else min(p.mult, default=0)
            if p is g or p.fixed or n < 2 or \
                    any(s and abs(s[0]) >= n or o < 0 or o + max(z, 1) > n
                        for s, o, z, _ in p.accs) or \
                    any(s and abs(s[0]) != n or o < 0 or o % n + z > n for s, o, z, _ in g.accs):
                continue
            p.accs += [(s[1:], o % n, z, d) for s, o, z, d in g.accs]
            p.fixed, g.share = n, p

    # -- calls

    def call_seen(self, x):
        call = x.f
        if isinstance(call.target, N):
            c = self.pointer(call.target)
            if c is not None:
                c.fn = c.fn or []
        key = self.fkey(call, x)
        self.protos.setdefault(key, []).append(x)
        self.retcell(x, F(8) if call.fp else 0)

    def fkey(self, call, x):
        if isinstance(call.target, N):
            c = self.pointer(call.target)
            return ("*", c.key if c is not None else id(x))
        return call.target

    def apart(self, lv):
        """are the two halves of a 4-byte place set one by one?"""
        if isinstance(lv.base, N) or lv.terms:
            return False
        return {(lv.base, lv.off, 2), (lv.base, lv.off + 2, 2)} <= self.sets and not (
            any(lift.same_place(lv, w) for w in self.wide) and self.fine("whole", lv.off))

    def too_used(self, lv):
        """would a half of this parameter, as an int of its own, be in a register?  An int
        that is used gets SI or DI while one is free: its score is its uses less 2 for a
        parameter (regvars.c:155-180, :240-246; each use counts once or more, and once more
        where it is changed in place, varuses.c:39-41, :58-63).  So a word of a parameter
        used three times in the frame of a function that left a register free is no variable
        by itself, unless its address is taken (regvars.c:142).  Parameters only: a local
        long set by two constants is the same code, and its words in a call of printf are
        told apart by the other calls (unpaired)"""
        f, ice = self.f, lift.iced_x86
        if lv.base != ("f",) or lv.off <= 0 or not f.opt.regs or len(f.saved) > 1:
            return False
        BP, uses, taken = ice.Register.BP, {}, set()
        plain = (ice.Mnemonic.MOV, ice.Mnemonic.CMP, ice.Mnemonic.TEST, ice.Mnemonic.PUSH,
                 ice.Mnemonic.POP)
        for x in f.body:
            i = x.ins
            if i.memory_base != BP or i.memory_index != lift.iced_x86.Register.NONE:
                continue
            off = (i.memory_displacement & 0xFFFF ^ 0x8000) - 0x8000
            if i.mnemonic == lift.iced_x86.Mnemonic.LEA or i.memory_size not in (
                    lift.iced_x86.MemorySize.UINT16, lift.iced_x86.MemorySize.INT16):
                taken.add(off)
            else:
                uses[off] = uses.get(off, 0) + 1 + (
                    i.op0_kind == ice.OpKind.MEMORY and i.mnemonic not in plain)
        return any(o not in taken and uses.get(o, 0) >= 3 for o in (lv.off, lv.off + 2))

    def halved(self, j):
        """is j, which two words of a call would be, a place whose halves are used alone and which
        is never used as one?"""
        if j is None or j.op != "ld" or isinstance(j.a[0].base, N) or j.a[0].terms:
            return False
        lv = j.a[0]
        return not any(lift.same_place(lv, w) for w in self.wide) and any(
            lift.same_place(lv.moved(k, 2), w)
            for k in ((2,) if self.far_data else (0, 2)) for w in self.narrow + self.lone)

    def pair(self, vals, how, k):
        """the value that words k and k + 1 of a call are the halves of, or None"""
        if k + 1 >= len(vals) or vals[k].sz == 4 or vals[k + 1].sz == 4 or \
                isfp(vals[k].sz) or isfp(vals[k + 1].sz):
            return None
        j = lift.join(vals[k], vals[k + 1])
        lo, hi = sorted(vals[k:k + 2], key=lambda y: -y.at)
        if lo.op == "k" and lo.at in self.f.lifter.ahead:    # f(l << 16)
            return N("b", (N("z", (hi,), 4, None, hi.at), K(16, 1, lo.at)), 4, "<<", lo.at)
        if j.op == "ld" and self.apart(j.a[0]) and not (self.too_used(j.a[0])):
            return None
        if lift.related(j) or j.op in ("k", "z") and how[k] != how[k + 1] and \
                {how[k].lower(), how[k + 1].lower()} <= {"ax", "dx", "bx", "cx"} or \
                j.op == "j" and how[k + 1] in ("AX", "DX", "BX", "CX"):
            return j
        if j.op == "j" and j.a[1].op == "b" and j.a[0].op != "k" and \
                self.f.pushed(j.a[0].at) and self.added(*j.a) and j.a[1].at < j.a[0].at:
            return j                         # push [seg] after the offset's sum: before it, the
            #                                  two are f(x + 1, x)
        return None

    def unpaired(self, calls):
        """{function: words that sit side by side in memory in one call of it, and are two
        values with nothing in common in another}: two ints, f(a, b), not a long"""
        out, groups = {}, {}
        for x in calls:
            if not isinstance(x.f.target, N):
                groups.setdefault((x.f.target, len(x.a)), []).append(x)
        for (name, n), xs in groups.items():
            for k in range(n - 1):
                got = [self.pair(x.a, x.f.how, k) for x in xs]
                if any((id(v), id(w)) in self.once for x in xs for v, w in [x.a[k:k + 2]]):
                    continue
                if any(got) and all(j is None or j.op == "ld" and not j.a[0].terms and any(
                        lift.same_place(j.a[0], w) for w in self.wide) for j in got) and \
                        self.fine("whole", xs[0].at):
                    continue                 # printf("%d %ld", ...): each is used as one elsewhere
                if None in got and all(j is None or j.op == "ld" for j in got) and any(got) and \
                        self.choose(("pair", name, k), 2, xs[0].at) == 0:
                    out.setdefault(name, set()).add(k)
                elif all(j is None or j.op == "ld" for j in got) and \
                        any(self.halved(j) for j in got) and self.fine("two", xs[0].at):
                    out.setdefault(name, set()).add(k)
        return out

    def split(self, x, apart, sure=False):
        """{k: value}: the words k and k + 1 of a call that are the halves of one value.  Three
        words in a row in memory can be a pointer and an int, or an int and a pointer: runs() says
        which.
        sure: None if it has to"""
        vals, how = x.a[isinstance(x.f.target, N):], x.f.how
        pairs = [self.pair(vals, how, k) if k not in apart else None for k in range(len(vals))]
        out, k = {}, 0
        while k < len(vals):
            e = k
            while pairs[e] is not None and pairs[e].op == "ld":
                e += 1
            if e > k + 1 or e > k and self.reloaded(vals, k):
                if sure:
                    return None
                out.update({p: pairs[p] for p in self.runs(x, vals, k, e)})
                k = e + 1
            elif pairs[k] is not None and pairs[k].op in "kz" and k + 1 < len(pairs) and \
                    pairs[k + 1] is not None and lift.related(pairs[k + 1]):
                k += 1                       # f(c ? p : q, 0): the 0 goes with neither half
            elif pairs[k] is not None:
                out[k] = pairs[k]
                k += 2
            else:
                k += 1
        return out

    @staticmethod
    def reloaded(vals, k):
        """was the pointer loaded again between the words k and k + 1?  Not within one value"""
        v, w = (y.a[0] for y in vals[k:k + 2])
        p, q = v.base, w.base
        if v.by and w.by:
            return v.by != w.by
        return isinstance(p, N) and isinstance(q, N) and p.at != q.at

    def runs(self, x, vals, k, e):
        """which of the words k..e of a call, neighbours in memory, are paired: the k of each pair.
        In favour of a pair: its place is used as one value, another call of the function takes one
        there; against: a half is used alone, or the pointer was loaded again in between.  When
        nothing tells, the pairs are counted from the lowest place on"""
        def ways(a):
            if a >= e:
                return [()]
            return [(a,) + w for w in ways(a + 2)] + ways(a + 1)

        def score(way):
            s = 0
            for p in way:
                lv = vals[p + 1].a[0]
                s -= 100 * self.reloaded(vals, p)
                s += 5 * any(lift.same_place(lv, w) for w in self.wide)
                s -= 3 * sum(any(lift.same_place(y.a[0], w) for w in self.narrow)
                             for y in vals[p:p + 2])
            for w in self.shown.get((x.f.target, len(vals)), ()) \
                    if not isinstance(x.f.target, N) else ():
                s += 4 * sum((p in way) == (p in w) for p in range(k, e))
            return s, len(way), way
        got = sorted(ways(k), key=score, reverse=True) if e - k < 9 else [tuple(range(k, e, 2))]
        return got[self.choose(("split", x.at, k), min(len(got), 4), x.at)]

    def pair_words(self, x, apart=()):
        """write a call's words that are the halves of one value as that value"""
        first = isinstance(x.f.target, N)
        vals, how = x.a[first:], x.f.how
        pairs = self.told(x)
        if pairs is None:
            pairs = self.split(x, apart)
        out, hows, k = [], [], 0
        while k < len(vals):
            v, h = vals[k], how[k]
            j = pairs.get(k)
            if j is not None:
                v = N(j.op, j.a, 4, j.f, j.at)
                k += 1
            out.append(v)
            hows.append(h)
            k += 1
        if len(out) != len(vals):
            self.f.lifter.words.setdefault(id(x), (x, x.a, x.f))
            x.a = x.a[:first] + tuple(out)
            x.f = lift.Call(x.f.target, x.f.pascal, hows, x.f.near, x.f.loose, x.f.fp)
            self.turned()

    @staticmethod
    def widths(vals):
        """how many words each takes; an F for a number of the 8087"""
        return tuple(F(v.sz // 2) if isfp(v.sz) else 2 if v.sz == 4 else 1 for v in vals)

    def fit(self, vals, pat):
        """the values, in parameter order, cut into parameters of pat's widths"""
        out, k = [], 0
        for w in pat:
            if k >= len(vals):
                out.append(N("text", ("a call with fewer arguments",), 2))
            elif isfp(w) or isfp(vals[k].sz):
                out.append(vals[k] if isfp(w) and isfp(vals[k].sz) and vals[k].sz == 2 * w else
                           N("text", ("a number for an integer in another call",), 2))
            elif (vals[k].sz == 4) == (w == 2):
                out.append(vals[k])
            elif w == 2 and k + 1 < len(vals) and vals[k + 1].sz != 4:
                p, q = vals[k], vals[k + 1]
                out.append(lift.join(p, q) if self.hilo else lift.join(q, p))
                k += 1
            else:
                out.append(N("text", ("arguments that do not agree between calls",), 2))
            k += 1
        return out

    def ordered(self, x):
        """a call's values in parameter order"""
        vals = x.a[1:] if isinstance(x.f.target, N) else x.a
        self.hilo = x.f.pascal
        return vals if x.f.pascal else vals[::-1]

    @staticmethod
    def undeclared(v):
        """push ds after the offset of &t[i] is worked out, not before: an argument that no
        parameter is declared for, f() or f(char *, ...)"""
        if v.op == "?" and any(y.op == "fa" for y in v.a[1:]):
            return True                      # each arm loads its segment
        if v.op != "fa" or v.a[1].op != "lea" or not v.a[1].a[0].terms:
            return False
        return 0 < max(y.at for y in walk(v.a[1])) < v.a[0].at

    def settle_calls(self):
        """one parameter list for each function"""
        self.params, self.loose = {}, {}     # loose: those that end with ..., their fixed words
        for key, calls in self.protos.items():
            if any(v.op == "ld" and v.sz > 4 and not isfp(v.sz) for x in calls
                   for v in self.ordered(x)):
                self.params[key] = None      # a struct by value: no prototype asks for it
                continue
            pats = [self.widths(self.ordered(x)) for x in calls]
            if any(x.f.loose for x in calls):
                best = max(pats, key=sum)
                fixed = min(max(sum(p) - x.f.loose, 1) for p, x in zip(pats, calls))
                while best and sum(best) > fixed:
                    best = best[:-1]
                self.params[key], self.loose[key] = best, fixed
                continue
            if len({sum(p) for p in pats}) > 1 or len({tuple(
                    (sum(p[:k]), w) for k, w in enumerate(p) if isfp(w)) for p in pats}) > 1:
                best = None                  # variable arguments: no prototype
            else:
                best = max(pats, key=lambda p: (sum(w == 2 for w in p), p))
                if any(self.undeclared(v) for x in calls for v in x.a) and not any(
                        isfp(w) and w == 2 for w in best) and \
                        self.choose(("dots", key), 2, calls[0].at) == 0:
                    self.params[key] = None
                    continue
                n = len(best)
                flat = []
                for k in range(n - 1):
                    if best[k] == best[k + 1] == 1 and all(
                            all(v.op == "k" for v in self.fit(self.ordered(x), best)[k:k + 2])
                            for x in calls):
                        flat.append(k)
                if flat:                     # 0, 5 pushed: two ints, or one long
                    c = self.choose(("long", key), len(flat) + 1, calls[0].at)
                    if c:
                        k = flat[c - 1]
                        best = best[:k] + (2,) + best[k + 2:]
            self.params[key] = best

    # ---- what the headers of the compiler's library say

    def barred(self):
        return barred(self.ob, self.cname)


    def library(self):
        """a call of a library function that agrees with the prototype of its header takes it: the
        types of what is given to it and got from it, and the header's name in the text"""
        h = getattr(self.ob, "headers", None)
        if h is None or getattr(self.choose, "plain", None) is None:
            return
        lent, barred = [], self.barred()
        for key, pat in list(self.params.items()):
            f = h.funcs.get(self.cname(key)) if isinstance(key, str) and \
                key not in self.ob.funcs and self.f.is_cdecl(key) else None
            if f is None or f.args is None or f.odd or not set(f.files) - barred or \
                    any(x.f.near not in (None, not self.far_code) or x.f.pascal
                        for x in self.protos[key]) or not self.fine(("lib", key)):
                continue
            want = tuple(F(t.sz // 2) if t.k == "fp" else max(1, t.size() // 2) for t in f.args)
            calls, ok = [], True
            for x in self.protos[key]:
                vals = self.ordered(x)
                n = sum(self.widths(vals))
                if n < sum(want) or n > sum(want) and not f.loose:
                    ok = False
                    break
                got = self.fit(vals, want)
                ok &= all(v.op != "text" for v in got)
                calls.append(got)
            c = self.cells.get(("ret", key))
            if not ok or c is not None and c.sz and (f.ret.size() if f.ret.k == "fp" else max(
                    f.ret.size(), 2 * (f.ret.k != "void"))) != c.sz:
                continue
            self.params[key], self.funcs[key] = want, list(f.args)
            self.loose.pop(key, None)
            if f.loose:
                self.loose[key] = sum(want)
            self.lib[key] = f
            if c is not None and c.sz:
                c.type = f.ret
                lent.append((c, f.ret))
            for got in calls:
                for v, t in zip(got, f.args):
                    self.given(v, t, lent)
        for s in self.ob.obj.externals:
            n = self.cname(s)
            if ("g", s) in self.areas and n in h.vars and self.f.is_cdecl(s) and \
                    (s in self.segs) == (self.f.model == "h") and \
                    set(h.vars[n][1]) - barred and self.fine(("lib", s)):
                self.lib[s] = h.vars[n]
                self.known[("g", s), 0] = h.vars[n][0]
        done = set()
        while lent:
            c, t = lent.pop()
            c = c.find()
            if id(c) in done or t.k != "ptr" or t.to.k != "struct" or not t.to.st.said:
                continue
            done.add(id(c))
            self.lend(c, t)
            lent += [(e, t) for p in self.copies for d, e in (p, p[::-1])
                     if d.find() is c and e.find() is not c]

    def given(self, v, t, lent):
        """a value goes to a parameter of the library that is a t"""
        if t.k != "ptr":
            return
        lv = v.a[1].a[0] if v.op == "fa" and v.a[1].op == "lea" else \
            v.a[0] if v.op == "lea" else None
        if lv is not None and t.to.k == "struct" and t.to.st.said and t.to.st.size and \
                not lv.terms and isinstance(lv.base, tuple) and lv.base[0] in "fg" and (
                    lv.base[0] == "f" or lv.off == 0 or lv.base[1][0] == "@"):
            key, n = lv.base if lv.base[0] == "g" else ("f",), t.to.st.size
            if self.fits(t.to, [(s, o - lv.off, z, c) for s, o, z, c in self.area(key).accs
                                if lv.off <= o < lv.off + n]) and (key, lv.off) not in self.known:
                self.known[key, lv.off] = t.to
                self.area(key).accs.append(((), lv.off, n, Cell(("known", lv.off), n)))
        c = self.pointer(v) if lv is None else None
        if c is None:
            return
        c = c.find()
        if c.sz == t.sz and c.type is None:
            c.isptr += 2
            if t.to.k == "fn" and not c.nums and c.fn is None and c.ptr is None:
                c.type = t
            if t.to.k == "struct" and t.to.st.said:
                lent.append((c, t))

    def fits(self, t, accs):
        """are these places those of a t?"""
        return all(o >= 0 and (not z or self.settled(t, s, o, z) is not None or z == t.size())
                   for s, o, z, _ in accs)

    def lend(self, c, t):
        """a pointer is one to a struct of the library"""
        a = c.ptr.find() if c.ptr is not None else None
        if c.type is not None or c.sz != t.sz or c.fn is not None or a is not None and (
                a.elem is not None or a.fixed or a.share is not None or
                not self.fits(t.to, a.accs) or a.mult and min(a.mult) % t.to.size()):
            return
        c.type = t
        if a is not None:
            a.elem, a.stride = t.to, None

    def including(self):
        """the headers that the text needs, in order"""
        h = self.ob.headers
        return h.cover([f.files if hasattr(f, "files") else f[1] for f in self.lib.values()],
                       self.heads, self.barred()) if self.lib or self.heads else []

    def longs(self):
        """x & 0xFFFFL is and ax,-1 on a half of x: so a parameter of which only that shows is a
        long, not two ints, and so are the two words that are set to it and to 0"""
        half, both, last = set(), {}, None
        for s, x, ys in self.exprs():
            for y in ys if x is s.x else ():
                lv = y.a[0].a[0] if self.masked(y) and y.a[0].op == "ld" else None
                if y.op == "=" and self.masked(y.a[1]):
                    last = y.a[0]
                elif y.op == "=" and last is not None and y.a[1].op == "k" and \
                        y.a[1].a[0] == 0 and lift.same_place(last.moved(2, 2), y.a[0]):
                    both[last.off, str(last.base)] = last.moved(0, 4)
                if lv is not None and lv.base == ("f",) and not lv.terms and lv.off > 0:
                    half.add(lv.off)
        if not half and not both or not self.fine("longs"):
            return
        used = {o: z for scales, o, z, _ in self.area(("f",)).accs if z}
        first = 6 if self.f.far else 4
        for off in sorted(half):
            low = off if off + 2 in half or off + 2 not in used else \
                off - 2 if off - 2 not in used and off - 2 >= first else None
            if used.get(off - 2) == 4:
                low = off - 2
            if low is not None:
                used[low] = 4
                both[low, ""] = LV(("f",), (), low, 4)
        for lv in both.values():
            c = self.cell(lv)
            c.long, c.u = c.long + 6, c.u + 6

    @staticmethod
    def masked(v):
        """is it x & -1, a half of x & 0xFFFFL?"""
        return v.op == "b" and v.f == "&" and v.sz == 2 and v.a[1].op == "k" and \
            v.a[1].a[0] == 0xFFFF

    # ---- the object's structs

    def evidence(self):
        """[(Cell of a pointer or None, Area or None, anchors)]: what each pointer of the function
        is to the others of the object"""
        f, got = self.f, []
        first = 6 if f.far else 4

        def word(off, sz):
            k = (off - first) // 2
            return f.params - k - sz // 2 if f.left_first else k

        def anchor(c):
            k = c.key
            if k[0] == "ret" and isinstance(k[1], str):
                return ("r", k[1]) if k[1] != "self" else None
            if k[0] == "r" and k[1] in f.regparams:
                return "p", f.name, word(f.regparams[k[1]], 2)
            if isinstance(k[0], tuple) and k[0] == ("f",) and not k[1] and k[2] >= first:
                return "p", f.name, word(k[2], k[3])
            if isinstance(k[0], tuple) and k[0][0] == "g":
                return "*g", k[0][1], k[2], bool(k[1])
            return None
        for c in list(self.cells.values()):
            a = anchor(c)
            c = c.find()
            if a is not None and c.sz in (2, 4) and not c.fp and (c.ptr is not None or
                                                                  a[0] in ("p", "*g")):
                got.append((c, c.ptr.find() if c.ptr else None, a))
            elif c.ptr is not None:
                got.append((c, c.ptr.find(), None))
        for key, a in list(self.areas.items()):
            if key[0] == "*j" and isinstance(key[1], tuple) and isinstance(key[1][0], tuple) and \
                    key[1][0][0] == "g":
                got.append((None, a.find(), ("seg", key[1][0][1], key[1][2])))
            elif key[0] == "g" and key[1][0] != "@" and key[1] not in self.ob.funcs:
                got.append((None, a.find(), ("g", key[1])))
        for key, calls in self.protos.items():
            pat = self.params.get(key) if isinstance(key, str) else None
            for x in calls if pat else ():
                k = 0
                for w, v in zip(pat, self.fit(self.ordered(x), pat)):
                    k, n = k + int(w), k
                    lv = v.a[1].a[0] if v.op == "fa" and v.a[1].op == "lea" else \
                        v.a[0] if v.op == "lea" else None
                    if lv is not None and lv.base[0:1] == ("g",) and not lv.terms and \
                            lv.off == 0 and lv.base in self.areas:
                        got.append((None, self.area(lv.base), ("a", key, n)))
                    c = self.pointer(v) if v.op in ("ld", "ref", "rv", "=") else None
                    if c is not None and c.sz == 2 * w and "p" != c.key[0]:
                        got.append((c, c.ptr.find() if c.ptr else None, ("a", key, n)))
                    elif lv is not None and lv.base not in self.areas:
                        got.append((Cell(("x", key, n, id(v)), 2), None, ("x", key, n)))
        for x in self.rets:
            c = self.pointer(x) if x.op in ("ld", "ref", "rv", "=") else None
            if c is not None and c.sz == f.returns and "p" != c.key[0]:
                got.append((c, c.ptr.find() if c.ptr else None, ("o", f.name)))
        return got

    @staticmethod
    def indexed(a):
        """the size of the elements when an area is an array of structs, not a struct with one"""
        tops = [abs(s[0]) for s, _, _, _ in a.accs if s]
        n = max(tops, default=0)
        return n if n > 1 and all(0 <= o and (o < n or n > 4) and (o % n if s else o) +
                                  max(z, 1) <= n for s, o, z, _ in a.accs) else 0

    def seen(self, a):
        """an Area as a Record"""
        r, n = Record(), self.indexed(a)
        for s, o, z, c in a.accs:
            if o < 0 or not z:
                continue
            deep = len(s) > 1 if n else bool(s)
            o = o % n if n else o
            if deep or c.bits or z not in (1, 2, 4) and not isfp(z):
                continue
            c = c.find()
            r.plain[o, z] = [1, c.u, c.s, c.isptr, c.long, int(c.fp)]
        for o, z in list(r.plain):           # half of a long
            if any(p <= o and o + z <= p + q and q > z for p, q in r.plain):
                del r.plain[o, z]
        if n:
            r.steps.add(n)
        elif a.mult and min(a.mult) >= max((o + z for o, z in r.plain), default=1):
            r.steps.add(min(a.mult))
        return r

    def nodes(self):
        """[(anchors, Record)], the records linked by their members that are pointers"""
        by, order = {}, []
        for c, a, k in self.evidence():
            i = id(a) if a is not None else id(c)
            if i not in by:
                by[i] = [], self.seen(a) if a is not None else Record(), a
                order.append(i)
            if k is not None:
                by[i][0].append(k)
        # what one function outside gives, malloc(), can be of any type each time
        loose = {id(c.find().ptr.find()) for k, c in self.cells.items() if k[0] == "ret" and
                 k[1] not in self.ob.funcs and k[1] != "self" and c.find().ptr is not None}
        whose = {}                           # {the Struct made here: its Record}
        for i in order:
            _, r, a = by[i]
            e = self.elem(a) if a is not None else None
            if e is not None and e.k == "struct":
                whose[id(e.st)] = r
                r.find().deep |= any(t.k == "arr" and o not in e.st.weak and
                                     o >= t.to.size() > 0 for o, _, t in e.st.fields)
        self.whose = whose
        for i in order:
            _, r, a = by[i]
            if a is not None and any(z for _, _, z, _ in a.accs):
                r.find().views.append(self.view(a, whose, loose))
            n = self.indexed(a) if a is not None else 0
            for s, o, z, c in a.accs if a is not None else ():
                p = c.find().ptr if c is not None else None
                if p is not None and id(p.find()) in by and o >= 0 and \
                        len(s) <= (1 if n else 0) and id(p.find()) not in loose:
                    q, o = by[id(p.find())][1], o % n if n else o
                    if o in r.kids:
                        r.kids[o].join(q)
                    else:
                        r.kids[o] = q
        return [(by[i][0], by[i][1].find()) for i in order]

    def slots(self):
        """([(anchor, what is seen there)], [anchors of one value], {function: widths of its
        words, as a call or its own code shows them}): what this function says of the parameters,
        results and variables that others see too.  Anchors as in evidence(); what is seen, as
        Settle has it, or ("lib", size, type)"""
        f, got, links, widths = self.f, [], [], []
        whose = self.whose
        loose = {id(c.find().ptr.find()) for k, c in self.cells.items() if k[0] == "ret" and
                 k[1] not in self.ob.funcs and k[1] != "self" and c.find().ptr is not None}
        both, seen = {}, set()

        def tell(anchor, c):
            both.setdefault(id(c), []).append(anchor)
            if (anchor, id(c)) in seen:
                return
            seen.add((anchor, id(c)))
            t = self.scalar(c)
            got.append((anchor, ("lib", t.size(), t) if t.k == "ptr" and t.to.k == "struct" and
                        t.to.st.said else self.describe(t, c, whose, loose)))
        for c, _, a in self.evidence():
            if a is not None and a[0] in ("p", "*g", "r", "o"):
                tell(a, c.find())
        for key, c in list(self.cells.items()):
            if key[0] == "ret" and isinstance(key[1], str) and key[1] != "self" and c.find().sz:
                tell(("r", key[1]), c.find())
        for x in self.rets:
            c = self.pointer(x) if x.op in ("ld", "ref", "rv", "=") else None
            if c is not None and c.sz == f.returns and c.key[0] != "p":
                tell(("o", f.name), c.find())
            else:
                got.append((("o", f.name), self.guess(x)))
        for key, calls in self.protos.items():
            pat = self.params.get(key) if isinstance(key, str) else None
            if pat is None:
                continue
            widths.append((key, tuple(int(w) if not isfp(w) else w for w in pat), 1))
            for x in calls:
                k = 0
                for n, (w, v) in enumerate(zip(pat, self.fit(self.ordered(x), pat))):
                    k, at = k + int(w), ("a", key, k)
                    c = self.pointer(v) if v.op in ("ld", "ref", "rv", "=") else None
                    if key in self.lib:
                        got.append((at, ("lib", 2 * w, self.lib[key].args[n])))
                    elif c is not None and c.sz == 2 * w and c.key[0] != "p":
                        got.append((at, self.describe(self.scalar(c), c, whose, loose)))
                    elif v.op == "bw" or not isfp(w):
                        got.append((at, self.guess(v)))
                    to = self.lib[key].args[n].to if key in self.lib else None
                    if c is not None and c.sz == 2 * w and c.key[0] != "p" and (
                            to is None or to.k != "void"):       # free(p), free(q): of any type
                        both.setdefault(id(c.find()), []).append(at)
        for anchors in both.values():
            if any(a[0] in ("p", "*g") for a in anchors):
                links += [(anchors[0], a) for a in anchors[1:]]
        if f.params:
            first = 6 if f.far else 4
            used = {(o - first) // 2: z for s, o, z, _ in self.area(("f",)).accs
                    if o >= first and z and not s}
            own = [used.get(k, 0) for k in range(f.params)]
            for off in f.regparams.values():
                own[(off - first) // 2] = 2
            own = [2 if z == 4 else F(z // 2) if isfp(z) else 0 if not z else 1 for z in own]
            for k, w in enumerate(own):
                if w is not None and w >= 2:
                    own[k + 1:k + int(w)] = [None] * (int(w) - 1)
            own = own[:f.params]
            widths.append((f.name, tuple(w for w in own if w is not None)
                           if not f.left_first else None, 0))
        return got, links, [w for w in widths if w[1]]

    def guess(self, v):
        """what a value that is no variable says of its type"""
        if v.op == "bw":
            return "int", 1, 0, 0, 0, 0, 0
        if v.op in ("fa", "lea", "pa"):
            return "int", v.sz, 0, 0, 3, 0, 0
        if v.op == "k":                      # 99L, no address: that would have a segment
            return "int", v.sz, 0, 0, 0, 2 * (v.sz == 4 and 0 < v.a[0] < 1 << 20), \
                int(0 < v.a[0] and v.sz == 2)
        q = self.quick(v)
        return "int", v.sz, 0, 0, 2 * (q == "ptr"), int(v.sz == 4 and v.op in "nbsz"), 0

    def turn(self):
        """[bx+si] does not say which of the two is the pointer: the one that is given to the
        library as a pointer, if only that one is"""
        h = getattr(self.ob, "headers", None)
        if h is None or self.far_data:
            return
        nodes = [y for _, _, ys in self.exprs() for y in ys]
        given = []
        for x in nodes:
            t = x.f.target if x.op == "call" else None
            f = h.funcs.get(self.cname(t)) if isinstance(t, str) and t not in self.ob.funcs and \
                self.f.is_cdecl(t) else None
            if f is None or f.args is None or f.odd or x.f.pascal:
                continue
            want = [max(1, (p.size() + 1) // 2) for p in f.args]
            if len(x.a) < sum(want) or len(x.a) > sum(want) and not f.loose:
                continue
            k = len(x.a)
            for p, w in zip(f.args, want):
                k -= w
                if p.k == "ptr" and x.a[k].op == "ld":
                    given.append(x.a[k].a[0])

        def known(y):
            return any(lift.same_place(y.a[0], lv) for lv in given)
        for y in nodes if given else ():
            for lv in y.a:
                if isinstance(lv, LV) and isinstance(lv.base, N) and len(lv.terms) == 1:
                    (n, t), b = lv.terms[0], lv.base
                    if n == 1 and b.op == t.op == "ld" and b.sz == t.sz == 2 and known(t) and \
                            not known(b):
                        lv.base, lv.terms = t, ((1, b),)
                        self.turned()

    def told(self, x):
        """{k: value}, as split() gives it, where the widths of the parameters are known: from the
        library's header, or from what the function itself does with them.  Or None"""
        t = x.f.target
        if not isinstance(t, str) or x.f.pascal or getattr(self.choose, "plain", None) is None:
            return None
        h = getattr(self.ob, "headers", None)
        f = h.funcs.get(self.cname(t)) if h is not None and t not in self.ob.funcs and \
            self.f.is_cdecl(t) else None
        if f is not None and f.args is not None and not f.odd:
            want, loose = [F(p.sz // 2) if p.k == "fp" else max(1, p.size() // 2)
                           for p in f.args], f.loose
        else:
            want, loose = self.ob.widths.get(t) if self.ob.widths else None, False
        if not want or any(isfp(w) for w in want) or any(v.sz not in (1, 2) for v in x.a) or \
                len(x.a) < sum(want) or len(x.a) > sum(want) and not loose or \
                not self.fine(("words", t), x.at):
            return None
        rest, out, vals = len(x.a) - sum(want), {}, x.a
        if rest:
            free = N(x.op, x.a[:rest], x.sz, Free(t, x.f, x.f.how[:rest]), x.at)
            out = dict(self.split(free, ()))
        k = rest
        for w in reversed(want):
            if w == 2:
                out[k] = lift.join(vals[k], vals[k + 1])
                if f is None and out[k].op == "j" and self.pair(vals, x.f.how, k) is None:
                    return None
            k += w
        return out

    def agree(self):
        """each of the things that others see too takes the type agreed for the object, where this
        function has nothing against it"""
        if not getattr(self.ob, "agreed", None) or getattr(self.choose, "plain", None) is None:
            return
        for c, _, a in self.evidence():
            if a is not None and a[0] in ("p", "*g", "r", "o"):
                self.take(c, a)
        todo = []                            # what is given to a function is what it takes
        for key, calls in self.protos.items():
            pat = self.params.get(key) if isinstance(key, str) else None
            for x in calls if pat else ():
                for n, v in enumerate(self.fit(self.ordered(x), pat)):
                    t = self.ob.agreed.get(("p", key, sum(int(w) for w in pat[:n]))) \
                        if key not in self.lib else self.lib[key].args[n]
                    todo += [(c, t) for c in self.bases(v)] if t is not None else []
        for x in self.rets:
            t = self.ob.agreed.get(("o", self.f.name))
            todo += [(c, t) for c in self.bases(x)] if t is not None else []
        for c, t in todo:
            c = c.find()
            if t is None or c is None or c.type is not None and (
                    not guessed(c.type) or t.k != "ptr" or t.to.k == "void" or guessed(t)) or \
                    c.sz != t.size() or c.fp or \
                    c.fn is not None or c.key[0] == "x" or not self.fine(("agree", "to")):
                continue
            if t.k == "ptr" and not c.nums:
                c.isptr += 1
                if c.ptr is None and free(t):
                    c.type = t
            elif t.k == "int" and t.sz == 4 and c.ptr is None:
                c.long += 3
        for key, c in list(self.cells.items()):
            if key[0] == "ret" and isinstance(key[1], str) and key[1] != "self":
                self.take(c, ("o", key[1]))
        first = 6 if self.f.far else 4
        for k in range(self.f.params if not self.f.left_first else 0):   # nobody looks at it
            t, off = self.ob.agreed.get(("p", self.f.name, k)), first + 2 * k
            if t is not None and t.size() in (2, 4) and off not in self.f.regparams.values() and \
                    k + t.size() // 2 <= self.f.params and not any(
                        o < off + t.size() and off < o + max(z, 2) for _, o, z, _ in
                        self.area(("f",)).accs) and self.fine(("agree", "p"), off):
                c = self.cell(LV(("f",), (), off, t.size()))
                c.type = t

    def bases(self, v):
        """the cells that a value which is a pointer is made from: c ? p : q + 1"""
        if v.op == "?":
            return self.bases(v.a[1]) + self.bases(v.a[2])
        if v.op in ("ld", "ref", "rv", "=", "old"):
            c = self.pointer(v)
            return [c] if c is not None and c.sz == v.sz and c.key[0] != "p" else []
        if v.op == "pa":
            return self.bases(v.a[0])
        if v.op == "b" and v.f in "+-" and v.sz == 2:
            got = [self.bases(y) for y in (v.a if v.f == "+" else v.a[:1]) if y.op != "k"]
            got = [g for g in got if g and not any(c.find().nums for c in g)]
            return got[0] if len(got) == 1 else []
        return []

    def spread(self):
        """what is copied from or to a pointer is one, of its type"""
        if getattr(self.choose, "plain", None) is None:
            return
        for d, c in self.adds:               # an int would get i += u in a register
            d, c = d.find(), c.find()
            if (d.u > d.s or d.type is not None and d.type.k == "int" and d.type.u) and \
                    not c.s and not c.u and c.type is None and c.ptr is None:
                c.u += 1
        todo = [p for c, d in self.copies + self.likes for p in ((c, d), (d, c))] + self.froms
        more = True
        while more:
            more = False
            for c, d in todo:
                c, d = c.find(), d.find()
                if d.type is not None and (     # a guess gives way to what c shows
                        not guessed(d.type) or c.type is not None and (
                            c.type.k != "ptr" or c.type.to.k == "void" or guessed(c.type))) or \
                        d.nums or d.fn is not None or d.ptr is not None or \
                        c.sz != d.sz or d.fp or c.type is None and c.fn is None and (
                            c.ptr is None or c.sz == 2 and self.far_data) or \
                        c.type is not None and c.type.k != "ptr" or \
                        not self.fine("spread", d.ats[0] if d.ats else 0):
                    continue
                if c.type is None and c.fn is None:
                    d.isptr, d.ptr, d.type, more = d.isptr + 1, c.ptr, None, True    # to the same
                    continue
                d.type, more = self.scalar(c), True
                d.isptr += 1

    def take(self, c, anchor):
        c, t = c.find(), self.ob.agreed.get(("o", *anchor[1:]) if anchor[0] == "r" else anchor)
        if t is None or c.type is not None or c.sz != t.size() or c.fn is not None or c.fp or \
                t.k not in ("int", "ptr") or t.k == "ptr" and c.nums or \
                t.k == "int" and (c.s > c.u if t.u else c.u > c.s) or \
                not self.fine(("agree",) + anchor):
            return
        a = c.ptr.find() if c.ptr is not None else None
        if a is None:
            if t.k == "ptr" or not c.isptr:
                c.type = t
                c.isptr += t.k == "ptr"      # as others will see it
                if t.k == "int":
                    c.long, c.u, c.s = c.long + 3 * (t.sz == 4), c.u + t.u, c.s + (not t.u)
        elif t.k == "ptr" and t.to.k in ("int", "ptr") and a.elem is None:
            self.wear(c, t)
            if a.elem is None:
                c.type, c.shown = None, False

    def view(self, a, whose, loose):
        """what the function sees in an area: {offset: a description, as Settle has them}"""
        t = a.elem
        if t is None or a.stride and a.stride != self.indexed(a):
            return {}                        # nothing, or an array somewhere in it
        if t.k == "struct" and not t.st.bits:
            return self.members(t.st, whose, loose)
        return {} if a.stride else {0: self.describe(t, a, whose, loose)}

    def members(self, st, whose, loose):
        return {o: ("arr", 1, None, 1) if o in st.weak else
                self.describe(t, st.cells.get(o), whose, loose) for o, _, t in st.fields if o >= 0}

    def describe(self, t, c, whose, loose, deep=0):
        if isinstance(c, Area):              # the cell of its first element
            c = next((x[3] for x in c.find().accs if x[2] and x[3] is not None), None)
        c = c.find() if c is not None else Cell(None, 0)
        if t.k == "fp":
            return "fp", t.sz
        if t.k == "arr":
            return "arr", max(t.to.size(), 1), self.describe(t.to, c, whose, loose, deep), 0
        if t.k == "struct":
            if t.st.bits:
                return "bits", t.st.size, tuple(t.st.bits)
            if not t.st.fields:
                return "blob", t.st.size
            return "struct", t.st.size, self.members(t.st, whose, loose) if deep < 4 else {}
        to = t.to if t.k == "ptr" else None
        if to is not None and to.k == "fn":
            r = self.cells.get(("ret", c.key))
            known = ("*", c.key) in self.params or ("*", c.key) in self.funcs    # is it called here?
            args = self.ptypes(("*", c.key)) if known and self.fnargs(to) else ()
            return "fn", t.sz, self.describe(self.scalar(r), r, whose, loose, deep + 1) \
                if r is not None and r.sz and deep < 4 else None, \
                tuple(args) if all(p.k == "int" for p in args) else ()
        a = c.ptr.find() if c.ptr is not None else None
        if to is not None and a is not None and id(a) not in loose and deep < 4:
            if to.k == "struct" and id(to.st) in whose:
                return "ptr", t.sz, whose[id(to.st)]
            if to.k in ("int", "ptr", "fp") and any(x[2] for x in a.accs):
                return "to", t.sz, self.describe(to, a, whose, loose, deep + 1)
        return "int", t.sz, c.u, c.s, c.isptr + (a is not None), c.long, c.nums

    @staticmethod
    def settled(t, scales, off, sz):
        """the type of the sz bytes at scales and off in a t, None if it has them in pieces"""
        scales = list(scales)
        for _ in range(8):
            if t.k == "struct" and t.st.union:
                return next((s for _, _, f in t.st.fields
                             for s in [Gen.settled(f, scales, off, sz)] if s), None)
            if t.k == "struct" and not t.st.bits:
                f = [x for x in t.st.fields if x[0] <= off < x[0] + max(x[2].size(), 1) or
                     x[2].k == "arr" and x is t.st.fields[-1] and x[0] <= off]
                if not f:
                    return None
                off, t = off - f[0][0], f[0][2]
            elif t.k == "arr":
                w = max(t.to.size(), 1)
                scales = [s for s in scales if abs(s) < w or s % w]
                off, t = off % w, t.to
            else:
                return t if not scales and not off and t.size() == sz and kin(t, sz) else None
        return None

    def wear(self, c, t):
        """a member's cell takes the type settled for it"""
        if c.type is not None or c.fn is not None and (t.k != "ptr" or t.to.k != "fn"):
            return
        c.type, c.shown = t, True
        a = c.ptr.find() if c.ptr is not None else None
        if t.k == "ptr" and t.to.k in ("int", "ptr") and a is not None and a.elem is None:
            w = t.to.size()
            accs = [x for x in a.accs if x[2]]
            cells = [x[3].find() for x in accs if x[3] is not None]
            u, s = sum(d.u for d in cells), sum(d.s for d in cells)
            if a.fixed or a.share is not None or t.to.k == "ptr" and t.to.to.k == "fn" or any(
                    x[2] != w or x[1] % w or x[0] and ([abs(k) for k in x[0]] != [w] or x[1])
                    for x in accs) or (u or s) and (u > s) != t.to.u or \
                    any(d.ptr is not None or d.fn is not None or d.bits or d.fp for d in cells):
                return
            a.elem, a.stride = t.to, w if any(x[0] for x in a.accs) else None

    def share_records(self):
        """give the structs of this function the members that the others show"""
        at, pools = self.ob.records
        mine, todo, done = {}, [], set()
        for c, a, k in self.evidence():
            r = None
            if k is not None and k[0] == "seg":
                own = self.seen(a)
                r = next((p.find() for p in pools.get(k[1:], ())
                          if set(own.plain) <= set(p.find().plain)), None)
            elif k is not None:
                r = at.get(k)
            if r is not None:
                todo.append((c, a, r.find()))
        while todo:
            c, a, r = todo.pop(0)
            i = id(a) if a is not None else id(c)
            if i in done or r.st is None:
                continue
            done.add(i)
            if not self.fine(("share", r.st.name)):
                continue
            if a is None:                    # only handed on
                if c.nums or c.ptr is not None or c.sz == 2 and self.far_data:
                    continue
                c.ptr = a = self.area(("*", c.key))
                c.isptr += 1
            a = a.find()
            old, n, top = mine.get(r.st.name), self.indexed(a), r.st.size
            if a.share is not None or a.fixed or a.elem is not None or n and n != r.step or \
                    a.mult and min(a.mult) % top or \
                    not n and any(s and s[0] < top and o == 0 for s, o, _, _ in a.accs):
                continue
            if old is not None and old is not a:
                a.up = old
                old.accs += a.accs
                old.votes.update(a.votes)
                old.whole.update(a.whole)
                old.ways.update(a.ways)
                old.mult += a.mult
                old.post = old.post or a.post
            else:
                mine[r.st.name] = a
                a.rec = r
            for s, o, z, d in a.accs:        # what its members point to
                t = self.settled(T("struct", st=r.st), s[1:] if n else s, o % n if n else o, z) \
                    if z in (2, 4) and o >= 0 and d is not None else None
                if t is not None and t.k == "ptr" and t.to.k == "struct" and t.to.st.rec:
                    d = d.find()
                    todo.append((d, d.ptr.find() if d.ptr else None, t.to.st.rec))
        for a in mine.values():
            a.elem = T("struct", st=a.rec.st)
            a.stride = self.indexed(a) or None
        for a in mine.values():
            for s, o, z, c in a.accs:
                if c is None or o < 0 or not z:
                    continue
                n = a.stride
                t = self.settled(a.elem, s[1:] if n else s, o % n if n else o, z)
                if t is not None:
                    self.wear(c.find(), t)

    # ---- letters

    def find_letters(self):
        """the ids of the constants that are letters, and of the switches whose cases are.  The
        values of a char, and of the ints it is copied to or from, are letters when all that they
        meet in the function are ones that can be written so, or 0, -1, a line's end and the like;
        when nothing counts with them (++, *, <<, & and so on); and when what they meet looks like
        text: two of A to Z and a to z that are no round numbers (not 70, 80, 90, 96, 100, 110,
        112, 120), or '0' and '9'; one is enough, or a sign as '.', for what a pointer to chars
        points to; one too for a string: what a function of the library takes as one.  Else they
        stay numbers: a kind, a count and a size are kept in a char too"""
        up, info = {}, {}

        def find(k):
            while up.get(k, k) != k:
                k = up[k]
            info.setdefault(k, [set(), [], False, False, False])   # values, ids, a char, reached
            return k                                               # by a char *, a number

        def join(p, q):
            p, q = find(p), find(q)
            if p != q:
                a, b = info[p], info.pop(q)
                up[q] = p
                info[p] = [a[0] | b[0], a[1] + b[1]] + [x or y for x, y in zip(a[2:], b[2:])]

        def bare(y):
            while y.op in ("z", "s", "t", "bw", "lo", "old", ",") and y.a:
                y = y.a[1] if y.op == "old" else y.a[-1]
            return y

        def key(y):
            y = bare(y)
            if y.op == "rv" and y.a[0].op != "call":
                return None
            c = self.pointer(y) if y.op in ("ld", "ref", "rv", "=") else None
            if c is None or c.sz not in (1, 2) or c.key[0] == "p":
                return None
            i = info[find(c.key)]
            i[2] |= c.sz == 1
            i[3] |= isinstance(c.key[0], tuple) and c.key[0][0] == "*" and all(
                z < 2 for _, _, z, _ in self.area(c.key[0]).accs)
            return c.key

        def meet(k, y):
            """the value y meets, or goes to, what k is"""
            y = bare(y)
            if y.op == "?":
                meet(k, y.a[1])
                meet(k, y.a[2])
            elif y.op == "k":
                v = y.a[0] - (1 << 8 * y.sz) if y.a[0] >> 8 * y.sz - 1 else y.a[0]
                i = info[find(k)]
                i[0].add(v)
                i[1].append((id(y), v))
            else:
                j = key(y)
                if j is not None:
                    join(k, j)
                elif y.op not in ("call", "rv", "in"):
                    info[find(k)][4] |= y.op != "b" or y.f not in "+-"

        def number(y):
            j = key(y)
            if j is not None:
                info[find(j)][4] = True
        for s in self.stmts(self.body):
            for y in [s.x] + (list(s.other[0]) if s.kind == "while" and s.other else []):
                for x in walk(y) if isinstance(y, N) else ():
                    if x.op == "c":
                        p, q = x.a if bare(x.a[0]).op != "k" else x.a[::-1]
                        j = key(p)
                        if j is not None:
                            meet(j, q)
                    elif x.op == "=":
                        j = key(N("ld", (x.a[0],), x.a[0].sz, None, x.at))
                        if j is not None:
                            meet(j, x.a[1])
                    elif x.op == "pre":
                        number(N("ld", (x.a[0],), x.a[0].sz, None, x.at))
                    elif x.op == "o=":
                        k = x.a[1]
                        if x.f not in "+-" or k.op != "k" or k.a[0] not in (32, 0xE0, 0xFFE0):
                            number(N("ld", (x.a[0],), x.a[0].sz, None, x.at))
                    elif x.op == "b" and x.f in ("+", "-") and x.a[1].op == "k":
                        j = key(x.a[0])      # c - '0'; + 32 makes it small, or a capital
                        v = x.a[1].a[0]
                        if j is not None and v in (48, 55, 65, 87, 97) and x.f == "-":
                            info[find(j)][1].append((id(x.a[1]), v))
                        elif j is not None and v not in (32, 0xE0, 0xFFE0):
                            number(x.a[0])
                    elif x.op == "b":
                        for z in x.a:
                            number(z)
                    elif x.op == "call" and self.params.get(self.fkey(x.f, x)):
                        k = self.fkey(x.f, x)
                        for n, v in enumerate(self.fit(self.ordered(x), self.params[k])):
                            if v.op == "bw":
                                info[find(("arg", k, n))][2] = True
                                meet(("arg", k, n), v)
            if s.kind == "sw":
                j = key(s.x)
                if j is not None:
                    vals = [v for vs, _ in s.other for v in vs if v != "default"]
                    i = info[find(j)]
                    i[0] |= set(vals)
                    i[1] += [((id(s), v), v) for v in vals]
        out, text = set(), {find(k) for k in self.strings()}
        for k, (vals, ids, char, elem, num) in info.items():
            seen = {v for v in vals if v > 0 and v not in (7, 8, 9, 10, 13, 26, 27)}
            alpha = sum(chr(v).isalpha() and v % 10 > 0 and v % 16 > 0 for v in seen if v < 127)
            sign = any(31 < v < 127 and not chr(v).isalnum() for v in seen)
            if char and not num and all(31 < v < 127 for v in seen) and (
                    alpha > 1 or {48, 57} <= seen or (elem or k in text) and (alpha or sign) or
                    k in text and not seen):
                out |= {k for k, v in ids if v in seen or v in (0, 9, 10, 13) or v == 48}
        return out

    def strings(self):
        """the keys of the chars of what is given to the library as a string, char *"""
        got = set()
        for key, f in self.lib.items():
            for x in self.protos.get(key, ()) if hasattr(f, "args") else ():
                for v, t in zip(self.fit(self.ordered(x), self.params[key]), f.args):
                    if t.k != "ptr" or t.to.k != "int" or t.to.sz != 1:
                        continue
                    lv = v.a[1].a[0] if v.op == "fa" and v.a[1].op == "lea" else \
                        v.a[0] if v.op == "lea" else None
                    c = self.pointer(v) if lv is None else None
                    if c is not None and c.find().ptr is not None:
                        got |= {d.key for _, _, z, d in c.find().ptr.find().accs if z == 1}
                    elif lv is not None and isinstance(lv.base, tuple) and not lv.terms:
                        got |= {d.key for s, o, z, d in self.area(lv.base).accs
                                if z == 1 and (o == lv.off or s and o == lv.off - 1)}
        return got

    @staticmethod
    def letter(v):
        return {0: "'\\0'", 9: "'\\t'", 10: "'\\n'", 13: "'\\r'", 39: "'\\''",
                92: "'\\\\'"}.get(v) or f"'{chr(v)}'"

    def constant(self, k, t, key=None):
        """the text and type of a constant that meets a t"""
        if id(k) in self.letters and self.fine("letter", k.at):
            return self.letter(k.a[0]), INT
        return self.number(k.a[0], k.sz, t, k.at, key)

    def mask(self, k, op, t, key=None):
        """the same for one of & | ^: in hexadecimal, and x & ~8 for all the bits but one"""
        v, top = k.a[0], (1 << 8 * k.sz) - 1
        if v < 10 or v == top and op != "&" or not self.fine("mask", k.at):
            return self.number(v, k.sz, t, k.at, key)
        long = "L" if k.sz == 4 else ""
        ty = LONG if long else INT if v < 0x8000 else UINT
        if long and t is not None and t.k == "int" and t.u:
            long, ty = "UL", ULONG
        if op == "&" and v != top and v > top >> 1 and bin(top - v).count("1") < 5:
            return f"~{top - v if top - v < 10 else hex(top - v).upper().replace('X', 'x')}" \
                f"{long}", ty if long else INT
        return f"0x{v:X}{long}", ULONG if long and v >> 31 else ty

    # ---- pass 2: variables

    def stmts(self, lst):
        for s in lst:
            yield s
            for b in ([s.body] if s.body else []) + \
                    ([s.other] if s.kind == "if" and s.other else []) + \
                    ([b for _, b in s.other] if s.kind == "sw" else []):
                yield from self.stmts(b)

    def whole_stores(self, lst):
        """x = 0 for a long of another segment is two stores with the segment loaded once, the low
        word first (cgoper.c:223-226); each of two ints would load its own.  So such a pair is one
        value, whatever else is known; x |= 0x10001L is two too"""
        k = 0
        while k + 1 < len(lst):
            s, nxt = lst[k:k + 2]
            if s.kind == nxt.kind == "e" and s.x.op == nxt.x.op and s.x.sz == nxt.x.sz == 2 and (
                    s.x.op == "=" or s.x.op == "o=" and s.x.f == nxt.x.f and s.x.f in "&|^"):
                (p, v), (q, w) = s.x.a[:2], nxt.x.a[:2]
                if w.op == "k" and self.loaded_once(p, q) and (
                        v.op == "k" or w.a[0] == 0 and s.x.op == "="):
                    v = lift.join(w, v) if v.op == "k" else N("z", (v,), 4, None, v.at)
                    s.x = N(s.x.op, (p.moved(0, 4), v), 4, s.x.f, s.x.at)
                    del lst[k + 1]
            k += 1
        for s in lst:
            for b in ([s.body] if s.body else []) + \
                    ([s.other] if s.kind == "if" and s.other else []) + \
                    ([b for _, b in s.other] if s.kind == "sw" else []):
                self.whole_stores(b)

    def loaded_once(self, p, q):
        """are these two words of a named place, one after the other, reached with one load of ES?
        TCC loads it for each value that it reads or writes, under -Z too, so they are one"""
        return bool(p.by) and p.by == q.by and lift.same_place(p.moved(2, 2), q)

    def collect(self):
        self.whole_stores(self.body)
        self.initial()
        self.changed()
        for off, (n, _) in self.inits.items():       # its size is known
            self.area(("f",)).accs.append(((), off, n, Cell(("init", off), n)))
        self.copies, self.points, self.steps, self.sums = [], [], [], set()
        self.adds = []                       # (u, i) of i += u in memory
        self.either, self.places = [], []   # (i, u) of i < u without sign; places t[i + k]
        self.likes, self.froms = [], []      # p == q; (q, p) of p - q: a pointer if q is
        self.orders = []                     # p < q in words
        self.quotients = []                   # (p, q) of (p - q) / n
        self.now = self.f.start
        rets, self.sets = [], set()
        for x in self.early.values():
            self.look(x)
        for s, x, ys in self.exprs():
            for y in ys if x is s.x else ():
                if y.op in ("=", "o=", "pre") and not isinstance(y.a[0].base, N):
                    self.sets.add((y.a[0].base, y.a[0].off, y.a[0].sz))
        calls = [y for _, _, ys in self.exprs() for y in ys if y.op == "call"]
        self.wide, self.narrow, self.lone, self.shown, self.once = [], [], [], {}, set()
        args = {id(v) for y in calls for v in y.a}
        for _, _, ys in self.exprs():
            for y in ys:
                if y.op in ("ld", "=", "o=", "pre") and id(y) not in args and \
                        y.sz in (2, 4) and not lift._isreg(y.a[0]):
                    (self.wide if y.sz == 4 else self.narrow).append(y.a[0])
        for y in calls:
            for v, w in zip(y.a, y.a[1:]):   # the high word is pushed first
                if v.op == w.op == "ld" and v.sz == w.sz == 2 and \
                        self.loaded_once(w.a[0], v.a[0]):
                    self.wide.append(w.a[0].moved(0, 4))
                    self.once.add((id(v), id(w)))
        for y in calls:                      # f(x), one word that goes with no other
            pairs = [None] + [self.pair(y.a, y.f.how, k) for k in range(len(y.a))] \
                if not isinstance(y.f.target, N) else [0] * (len(y.a) + 1)
            self.lone += [v.a[0] for p, q, v in zip(pairs, pairs[1:], y.a)
                          if p is None and q is None and v.op == "ld" and v.sz == 2]
        apart = self.unpaired(calls)
        for y in calls:
            got = self.split(y, apart.get(y.f.target, ()), True) \
                if not isinstance(y.f.target, N) else None
            if got is not None:
                self.shown.setdefault((y.f.target, len(y.a)), []).append(set(got))
        for y in calls:
            self.pair_words(y, () if isinstance(y.f.target, N) else apart.get(y.f.target, ()))
        for s in self.stmts(self.body):
            if s.x is not None and isinstance(s.x, N):
                self.look(s.x)
                if s.kind == "ret":
                    rets.append(s.x)
                got = self.f.lifter.cases.get(s.x.at, ()) if s.kind == "sw" else ()
                up = [v & 0xFFFF for v in got]
                if s.x.sz == 2 and (sorted(up) == up) != (sorted(got) == list(got)):
                    self.vote(s.x, sorted(up) == up, 4)      # TCC sorts them
                c = s.kind == "sw" and s.x.sz == 4 and s.x.op == "ld" and self.cell(s.x.a[0])
                if c:
                    c.long += 5              # no pointer goes there
                c = s.kind == "sw" and s.x.sz == 4 and s.x.op == "ld" and self.cell(s.x.a[0])
                if c:
                    c.long += 5              # no pointer goes there
            if s.kind == "while" and s.other and s.other[0]:
                for x in s.other[0]:
                    self.look(x)
        self.rets = rets
        w = 4 if self.far_data else 2
        for off, (n, (seg, at)) in self.inits.items():       # what begins as an address
            for scales, o, z, c in self.area(("f",)).accs:
                if z == w and off <= o < off + n and at + o - off in self.ob.fixat[seg]:
                    c.find().isptr += 4
        if any(x.sz == 4 and x.op in ("n", "b", "s", "z") for x in rets):    # it returns a long
            for x in rets:
                c = self.pointer(x) if x.op in ("ld", "ref", "old", "rv") else None
                if c is not None and c.sz == 4:
                    c.long += 3
        self.longs()
        self.ordered_far()
        self.join_copies()
        self.divided()
        self.share()
        self.settle_calls()
        self.library()
        self.one_side()
        if self.ob.records is not None and getattr(self.choose, "plain", None) is not None:
            self.share_records()             # before any type is worked out
        self.agree()
        self.spread()
        self.letters = self.find_letters() if self.fine("letters") else set()

    def one_side(self):
        """i <= m is without sign if one of the two is (PICK_WIDER_TYPE, exprpool.c:739).
        Where m is the index of t[m + 1] too, t with a name, it is the other one: that 1 is in the
        address, and an unsigned m would take it first (constfld.c:340-343; see sub)"""
        def whose(x):
            c = self.pointer(x) if x.op in ("ld", "ref", "old") else None
            return c.find() if c is not None and c.sz == x.sz == 2 else None
        sides = [(whose(x), whose(y)) for x, y in self.either]
        plain = {(lv.base, lv.off, lv.terms[0][0]) for lv in self.places if len(lv.terms) == 1}
        kept = set()                         # what makes a comparison unsigned
        for lv in self.places:
            c, m = lv.terms[0]
            first = lv.base[0] == "g" and not lv.base[1].startswith("@")     # t begins at 0
            if len(lv.terms) > 1 or c < 2 or c != lv.sz or not (
                    lv.off if first else (lv.base, lv.off - c, c) in plain):
                continue
            m = whose(m)
            others = [d for x, d in sides if x is m]
            if m is None or not others or m in kept or m.type is not None or m.s or \
                    m.u != 2 * len(others) or any(
                        d is None or d is m or d.type is None and d.u <= d.s for d in others):
                continue                     # something else says that it is unsigned
            m.u = 0
            kept.update(others)

    def ordered_far(self):
        """p < q of far pointers compares their offsets (cgexpr.c:647-757), and C compares a
        pointer with nothing else: next to the offset of one stands the offset of another"""
        for lvs in self.orders:
            cells = []
            for lv in lvs:
                a = self.area_of(lv)
                scales = tuple(sorted((c for c, _ in lv.terms), key=lambda c: -abs(c)))
                c = self.cells.get((a.key, scales, lv.off, 4))
                cells.append(c.find() if c is not None else None)
            for lv, c, d in zip(lvs, cells, cells[::-1]):
                if c is None and d is not None and (d.ptr is not None or d.isptr > d.long):
                    self.cell(lv.moved(0, 4)).isptr += 2

    def divided(self):
        """p - q of near pointers is divided by the size of what they point to (exprpars.c:
        1281-1297): what is taken from a pointer, or a pointer from it, and then divided, is a
        pointer to the same, for p - n is a pointer and those are not divided (:1125, :504-515)"""
        more = True
        while more:
            more = False
            for sides in self.quotients:
                got = []
                for y in sides:
                    base = self.f.lifter.lin(y)[0]
                    got.append((base, [] if isinstance(base, tuple) else [
                        c.find() for c in self.bases(y if base is None else base)]))
                for (_, p), (base, q) in (got, got[::-1]):
                    for d in p:
                        if d.sz != 2 or d.nums or d.fn is not None or d.type is not None or \
                                d.ptr is not None:
                            continue
                        if isinstance(base, tuple) and base[0] in ("g", "f"):    # t + n - d
                            d.isptr, d.ptr, more = d.isptr + 1, self.area(("*", d.key)), True
                            if base[0] == "g" and base[1] not in self.ob.funcs and \
                                    not base[1].startswith("@"):
                                self.points.append((d, LV(base, (), 0, 1)))
                        for c in q:
                            if c.fn is None and d.ptr is None and (
                                    c.ptr is not None or c.isptr and not d.isptr):
                                d.isptr, d.ptr, more = d.isptr + 1, c.ptr, True

    def several(self, spans, tops, live, slots):
        """an array that is indexed has more than one element: x[1] and &x[2] right after x[0], all
        that there would be of it, are its own.  A byte whose address is taken, right before
        another address, may be the first of a text: a choice"""
        k = 0
        while k < len(spans) - 1:
            s, size = spans[k], tops.get(spans[k][0])
            more = size is not None and s[1] - s[0] > size
            while k < len(spans) - 1:
                n = spans[k + 1]
                far = n[0] - s[0]
                if n[0] in slots or s[0] in slots or n[0] >= 0:
                    break
                if size is None:
                    if far != 1 or more or s[0] not in live or n[0] not in live or \
                            self.choose(("first", s[0]), 2) != 1:
                        break
                elif far > size and not (more and n[0] == s[1] and n[0] in live and
                                         n[0] not in tops) or far < size:
                    break
                elif not more and self.choose(("several", s[0]), 2):
                    break
                s[1], s[2], s[3] = max(s[1], n[1]), True, True
                del spans[k + 1]
                more = True
            k += 1

    def half_used(self, direct, taken, named=()):
        """{an address taken: the last place after it, before the next address, that is only set
        or only read}.  Who reads the one, or sets the other, has it by a pointer or an index: it
        belongs to the object whose address that is, and so does all that lies between"""
        got, put, iget, iput = set(), set(), {}, {}
        for _, _, ys in self.exprs():
            for y in ys:
                lv = y.a[0] if y.a else None
                if isinstance(lv, LV) and lv.base == ("f",) and lv.terms and y.op != "lea":
                    (iput if y.op == "=" else iget).setdefault(
                        lv.off, max(abs(c) for c, _ in lv.terms))
                if isinstance(lv, LV) and lv.base == ("f",) and not lv.terms:
                    at = range(lv.off, lv.off + int(lv.sz))
                    if y.op in ("=", "o=", "pre", "bf="):
                        put.update(at)
                    if y.op not in ("=", "lea"):
                        got.update(at)
        out = {}
        for off, sz in direct.items():
            low = max((o for o in taken if o < off), default=None)
            if off < 0 and off not in taken and low is not None and \
                    (off in got) != (off in put):
                out[low] = max(off + sz, out.get(low, 0) or low)
        for off, w in (*iget.items(), *iput.items()):
            low = max((o for o in named if o < off), default=None)
            if off < 0 and (off in iget) != (off in iput) and off not in named and \
                    off not in got and off not in put and low is not None and \
                    (off - low == w or off in iget):
                out[low] = max(off + w, out.get(low, 0) or low)      # v[i + 1], v filled by f(v)
        return out

    def region(self, key):
        """cut the frame, or a segment of unnamed data, into variables.  The frame: the
        function's own, and those of each block that has some (frame_blocks)"""
        a = self.areas.get(key)
        if a is None:
            return []
        a = a.find()
        if key != ("f",) or not self.fwin:
            return self.spans(key, a.accs)
        out = self.spans(key, [x for x in a.accs if not fgroup(x[1])])
        for g in sorted(self.fwin):
            accs = [x for x in a.accs if fgroup(x[1]) == g]
            if accs:
                out += self.spans(key, accs, g)
        return out

    def works(self):
        """(the lowest place of the frame a variable of the function can have, the places that
        are TCC's own).  A switch that searches a table keeps its value in a temporary
        (switch.c:121), which is the outer scope's (regvars.c:117) and made after every
        variable was declared: below the function's variables of ten bytes or less and above
        those of its blocks and the larger ones (frame.c:71-94, :96-100, cgdriver.c:59-60).
        With neither of those it is the frame's bottom, which is how it was read before"""
        f = self.f
        temps = sorted(getattr(f, "temps", {}).items())
        above = bool(temps) and not (min(o for o, _ in temps) == -f.locals and all(
            o + sz == p for (o, sz), (p, _) in zip(temps, temps[1:])))
        if self.fwin or above:
            return -f.locals, sorted([list(s) for s in f.slots] + [list(s) for s in self.fslots] +
                                     [[o, o + sz] for o, sz in temps])
        return f.temp - f.locals, [list(s) for s in f.slots]

    def spans(self, key, accs, g=0):
        """region() for the places accs: all of them, or those of the block g"""
        frame = key == ("f",)
        top = 0                              # where the variables end
        if frame:
            low, works = self.works()
        if g:
            (top, low), works = self.fwin[g], []
        direct, objs = {}, set()
        wrote, live, big = self.wrote, set(self.wroteobj) | set(self.inits), {}
        for scales, off, sz, c in accs:
            if scales or not isfp(sz) and (sz == 0 or sz > 4 or sz == 3):
                objs.add(off)
                if not scales and sz:
                    big[off] = max(big.get(off, 0), sz)
                if not sz:
                    live.add(off)            # its address is taken: anything may fill it
            else:
                direct[off] = max(direct.get(off, 0), sz)
        spans = []                           # [start, end, is an object]
        tops = {}                            # {offset: how its index is multiplied}
        for scales, off, _, _ in accs:
            if scales:
                tops.setdefault(off, abs(scales[0]))
        upto = -1 << 16
        whole = self.half_used(direct, {o for s, o, z, _ in accs if s or not z},
                               {o for s, o, z, _ in accs if not s and not z}) if frame else {}
        # an object with an initialiser is copied whole (cdecl.c:417-434): it ends where the
        # copy ends, and what lies after that is not a part of it
        whole = {o: e for o, e in whole.items()
                 if not (o in self.inits and e > o + self.inits[o][0])}
        for off in sorted(set(direct) | objs):
            sz = max(direct.get(off, 0), big.get(off, 0))
            obj = off in objs
            if off < 0 and not frame and any(o >= 0 for o in objs):      # t[i - 1]
                self.moved[key, off] = min(o for o in objs if o >= 0)
                continue
            over = next((o for o in sorted(objs) if o >= max(low, off)), None) \
                if frame and off < 0 and off in tops and off not in direct and (
                    off < low or off + tops[off] in objs and
                    any(p < off < p + n for p, n in direct.items())) else None
            if over is not None and over > off:
                self.moved[key, off] = over  # t[i - 1] with t the first, or after an int: below
                continue                     # the frame, or in half of it, no variable begins
            if frame and spans and off < upto:
                spans[-1][1], spans[-1][3] = max(spans[-1][1], off + sz), True
                continue
            if off in whole and self.choose(("part", off), 2) == 0:
                upto = whole[off]
                if spans and off in tops and tops.get(spans[-1][0]) == off - spans[-1][0]:
                    spans[-1][1], spans[-1][3] = upto, True          # t[i + 1] after t[i]
                else:
                    spans.append([off, upto, True, True])
                continue
            if spans and off < spans[-1][1]:
                spans[-1][1] = max(spans[-1][1], off + sz)
                spans[-1][2] |= obj and off == spans[-1][0]
                if obj and off != spans[-1][0]:
                    spans[-1][3] = True
                continue
            if frame and off < 0 and (not spans or spans[-1][2] and spans[-1][0] < 0) and \
                    off not in live and (off, sz) not in wrote and \
                    off in tops and tops.get(off + tops[off]) == tops[off] and \
                    self.choose(("prev", off), 2) == 0:
                self.moved[key, off] = off + tops[off]
                continue                     # t[i - 1], t the next object
            spans.append([off, off + sz, obj, False])
        if frame:
            first = 6 if self.f.far else 4
            k = 1
            while k < len(spans):
                p, s = spans[k - 1], spans[k]
                gap, near = s[0] - p[1], p[0] % 2 == 0 and (s[0] < 0) == (p[0] < 0)
                # only a member is a word at an odd place: a variable is at an even one, but for a
                # byte (frame.c:88-91), and the parameters are words.  A byte is right below what
                # is above it, so with -a one with a hole after it is a member too
                if near and gap <= 1 and s[0] % 2 and (s[0] > 0 or direct.get(s[0], 0) > 1) or \
                        near and gap == 1 and s[0] < 0 and self.f.opt.align and \
                        p[1] - p[0] == 1 and s[0] not in live and \
                        self.choose(("hole", p[0]), 2) == 0:
                    p[1], p[2], p[3] = max(s[1], p[1]), True, True
                    del spans[k]
                else:
                    k += 1
            neg = [s for s in spans if s[0] < 0]
            pos = [s for s in spans if s[0] >= 0]
            slots = {a for a, _ in works}                    # where TCC works: no variables
            neg = sorted(neg + [[a, b, False, False] for a, b in works])
            if neg and neg[0][0] > low and neg[0][0] in slots:
                neg.insert(0, [low, neg[0][0], True, True])
            elif neg and neg[0][0] > low:
                if neg[0][0] - low > 1 or neg[0][2]:
                    neg[0] = [low, neg[0][1], True, True]
            elif not neg and low < 0:
                neg = [[low, low + 1, True, True]] if low < 0 else []
            self.several(neg, tops, live, slots)
            k = len(neg) - 1                 # x[3] = 1 beside x[i]: not a variable by itself
            while k > 0:
                s, nxt, j = neg[k], neg[k + 1][0] if k + 1 < len(neg) else top, k
                while j > 1 and not neg[j - 1][2] and neg[j - 1][1] == neg[j][0] and \
                        neg[j - 1][1] - neg[j - 1][0] == s[1] - s[0]:
                    j -= 1                   # x[0] = 1; x[1] = 2; x[2] = 3
                if not s[2] and nxt - s[1] > 1 and neg[j - 1][2] and \
                        not any(t[0] in slots for t in neg[j:k + 1]) and \
                        self.choose(("hole", s[0]), 2) == 0:
                    neg[j - 1][1], neg[j - 1][3] = max(s[1], neg[j - 1][1]), True
                    del neg[j:k + 1]
                    k = j
                k -= 1
            for k, s in enumerate(neg):
                nxt = neg[k + 1][0] if k + 1 < len(neg) else top
                gap = nxt - s[1]
                if s[0] in slots:
                    continue
                if gap > 1 and not s[2] and k + 1 < len(neg) and nxt in live and \
                        s[1] - s[0] in (2, 4):
                    neg[k + 1][0], neg[k + 1][3] = s[1], True        # &a[7]: a starts lower
                    neg[k + 1][2] = True
                    continue
                if gap == 1 and s[1] - s[0] == 1 and s[0] % 2 == 0 and s[0] in live and \
                        self.choose(("hole", s[0]), 2) == 0:
                    s[1], s[3] = nxt, True   # a char would be right below nxt: char c[2]
                    continue
                if gap == 1 and (s[1] - s[0]) % 2 == 0 and s[0] % 2 == 0 and \
                        (self.f.opt.align or self.f.padded):
                    continue                 # -a: a word below a char
                if gap > (1 if (s[1] - s[0]) % 2 == 1 or nxt % 2 == 0 else 0) or \
                        s[2] and gap > 0 and s[1] - s[0] != 1:
                    s[1], s[2], s[3] = nxt, s[2], True
            for s in neg:                    # over ten bytes, a size is rounded up to even
                if (s[1] - s[0]) % 2 and s[1] - s[0] > 10:
                    s[1] -= 1
            for s in pos:
                if s[0] in self.old_style:   # float f; in f(f) float f; {: a double is passed
                    s[1] = s[0] + 8
            neg = [s for s in neg if s[0] not in slots]
            # the parameters: words from the first on
            for r, off in self.f.regparams.items() if not g else ():
                pos.append([off, off + 2, False, False])
            pos.sort()
            full, at = [], first
            for s in pos:
                while at < s[0]:
                    full.append([at, at + 2, False, False])
                    at += 2
                full.append(s)
                at = max(at, s[0] + max(2, (s[1] - s[0] + 1) // 2 * 2))
            if self.f.params and not g:
                while at < first + 2 * self.f.params:
                    full.append([at, at + 2, False, False])
                    at += 2
            spans = neg + full
        out = []
        for s in spans:
            sub = Area((key, s[0]))
            nxt = s[1] if frame else 1 << 30
            for scales, off, sz, c in accs:
                if self.moved.get((key, off)) == s[0]:
                    sub.accs.append((scales, off - s[0], sz, c))
                    continue
                if (key, off) in self.moved:
                    continue
                if s[0] <= off < max(nxt, s[0] + 1) and (frame or off < s[1] or
                                                         off == s[0] or s[2]):
                    later = [t[0] for t in spans if s[0] < t[0] <= off]
                    if later:
                        continue
                    sub.accs.append((scales, off - s[0], sz, c))
            if frame:
                name = f"arg_{s[0]:x}" if s[0] >= 0 else f"loc_{-s[0]:x}" if not g else \
                    f"loc_{-s[0] - SHIFT * g:x}_{g}"
                name = self.called.get(name, name)
            else:
                name = f"{key[1][1:].lstrip('_').lower()}_{s[0]:x}"
            out.append((s[0], s[1], name, sub))
        return out

    # -- types of places

    def scalar(self, c, sz=None):
        """the type of a place used as a whole"""
        c = c.find() if c is not None else None
        if c is None:
            return {1: CHAR, 2: INT, 4: LONG}.get(sz, INT)
        if c.type is not None:
            return c.type
        sz = c.sz or 2
        at = c.ats[0] if c.ats else 0
        if c.fp and sz in FNAMES:
            c.type = FLOATS[int(sz)]
            return c.type
        if c.bits:
            c.type = self.fielded(c)
            return c.type
        far = sz == 4
        if c.fn is not None:
            c.type = T("ptr", sz, to=T("fn", st=c), far=far)
        elif c.ptr is not None and sz in (2, 4):
            c.type = t = T("ptr", sz, far=far)
            t.to = self.elem(c.ptr.find())
        elif sz == 4:
            ptr = c.isptr > 0 or self.far_data and not c.long and not c.u and not c.s
            opts = [LONG, ULONG, T("ptr", 4, to=CHAR, far=True)]
            if ptr:
                opts = opts[::-1]
            elif c.u > c.s:
                opts = [ULONG, LONG, opts[2]]
            c.type = opts[self.choose(("ty", c.key), 3, tuple(c.ats[:12]) or at)]
        elif sz == 2 and c.isptr and (c.near or not self.far_data):
            c.type = T("ptr", 2, to=CHAR)
        elif sz in (1, 2):
            opts = [T("int", sz, True), T("int", sz)]
            if not c.u > c.s:
                opts = opts[::-1]
            c.type = opts[self.choose(("ty", c.key), 2, tuple(c.ats[:12]) or at)]
        else:
            c.type = self.blob(sz)
        return c.type

    def blob(self, n):
        """a struct nothing is known of but its size"""
        if n not in self.blobs:
            self.blobs[n] = st = self.new_struct()
            st.size = n
        return T("struct", st=self.blobs[n])

    def fielded(self, c):
        """bytes with bit-fields: a struct of its own.  What is between them in pieces that end
        with a byte, as one of over 16 bits, or over a word's end with -a, would begin a new
        place (cdecl.c:958-961)"""
        for p in self.twins:
            if c in p and any(d.type is not None for d in p if d.bits):
                return next(d.type for d in p if d.type is not None)
        cut = sorted({p for s, w, _ in c.bits for p in (s, s + w)} | {0} | {
            p for p in range(8, 8 * c.sz, 8) if not any(s < p < s + w for s, w, _ in c.bits)
            and any(s >= p for s, _, _ in c.bits)})
        st = self.new_struct()
        used = [(s, w) for s, w, _ in c.bits]
        st.bits = [(a, b - a, "" if not any(s <= a < s + w for s, w in used) else
                    "s" if (a, b - a, True) in c.bits else "u") for a, b in zip(cut, cut[1:])]
        st.size = c.sz
        return T("struct", st=st)

    def elem(self, a):
        """the type of the elements of an area (a pointer's), with a.stride set"""
        a = a.find()
        if a.elem is not None:
            return a.elem
        if a.busy:
            a.st = getattr(a, "st", None) or self.new_struct()
            return T("struct", st=a.st)
        a.busy = True
        t = self.layout(a)
        a.busy = False
        st = getattr(a, "st", None)
        if st is not None and not (t.k == "struct" and t.st is st):
            # something points back to it: it has to be that struct
            if t.k == "struct":
                st.fields, st.size = t.st.fields, t.st.size
                st.cells, st.weak = t.st.cells, t.st.weak
                self.structs.remove(t.st)
            else:
                st.fields, st.size = [(0, self.fname(t, 0), t)], t.size()
            t = T("struct", st=st)
        a.elem = t
        return t

    def new_struct(self):
        st = Struct(f"t{len(self.structs) + 1}")     # s1, s2... are those of the whole object
        self.structs.append(st)
        return st

    @staticmethod
    def fname(t, off):
        p = {"ptr": "p", "arr": "a", "struct": "s"}.get(t.k) or \
            t.k == "fp" and {4: "f", 8: "d", 10: "e"}[t.sz] or \
            {1: "c", 2: "i", 4: "l"}.get(t.sz, "x")
        return f"{p}_{off:x}"

    def layout(self, a):
        """the type the accesses of an area fit in; sets a.stride when it is indexed"""
        accs = a.accs
        if a.share is not None:
            a.stride = a.share.find().fixed
            return self.elem(a.share)
        if a.fixed:
            return self.fields(self.group(accs, a), a.fixed)
        plain = [x for x in accs if x[2]]
        tops = [abs(s[0]) for s, _, _, _ in accs if s]
        if not accs and a.post in (2, 4) and all(m % a.post == 0 for m in a.mult):
            return INT if a.post == 2 else LONG
        if not accs and a.mult and min(a.mult) not in (1, 2, 4):
            return self.blob(min(a.mult))    # only its size is known
        if not tops:
            n = max((x[2] for x in plain), default=0)
            if n and a.mult and all(o % n == 0 for _, o, _, _ in plain) and (
                    min(a.mult) == n or all(o == 0 for _, o, _, _ in plain)):
                step = min(a.mult)
                if step % n == 0 and len({x[2] for x in plain}) == 1:
                    return self.fields([(0, n, [x[3] for x in plain], None)], 0)
            elif a.mult and accs and min(a.mult) >= max(o + z for _, o, z, _ in accs) and \
                    min(o for _, o, _, _ in accs) >= 0:
                return self.fields(self.group(accs, a), min(a.mult))
            got = self.group(accs, a)
            return self.fields(got, a.span)
        if a.depth > 3:                      # indexes that make no sense together
            return CHAR
        S = max(tops)
        sizes = {x[2] for x in plain}
        if len(sizes) == 1 and a.way < 2 and all(a.whole.get(n) is False for n in tops):
            tops.append(max(sizes))          # t[i * 8], and nothing else
        if a.way < 2 and len(sizes) == 1 and min(tops) in sizes and S > min(tops) and \
                not a.whole.get(S) and \
                all(t % min(tops) == 0 for t in tops) and all(o % min(tops) == 0 for _, o, _, _ in
                                                              plain) and \
                not any(len(s) > 1 for s, _, _, _ in accs):
            # an index is multiplied whole by the element's size (exprpars.c:897-902): two
            # scales in one access are two indexes, t[i][j], not t[i * 9 + j]
            S = min(tops)                    # t[i * 2 + 1]
            a.stride = S
            return self.scalar(self.unite([x[3] for x in plain]))
        if a.member is None:                 # p->a[i], or p[i + k]?
            deep = any(v > 0 and o >= S for o, v in a.votes.items())
            low = min(o for s, o, _, _ in accs if s)
            only = [x for x in plain if not x[0]]
            if not a.votes and low > 0 and S <= 4 and any(o < low for _, o, _, _ in only) and \
                    len({o for _, o, _, _ in only}) > 1:
                deep = True                  # members, and an array after them
                a.votes[low] = 1
            elif not a.votes and low >= S > 1 and a.key[0] == "*":
                deep = True                  # p->a[i], or (p + k)[i]: the constant past a loaded
                                             # pointer is not the index's (constfld.c:712-720)
            if a.way:                        # t[i][j], or t[i * 8 + j]
                deep = a.way == 1
            if a.key[0] == "*" and S in a.mult and all(m % S == 0 for m in a.mult):
                deep = False                 # p++ of S bytes: what p points to has no more
            a.member = self.choose(("member", a.key), 2, tuple(a.ats[:8])) == (0 if deep else 1)
        idx = [x for x in accs if x[0] and abs(x[0][0]) == S]
        sizes = {x[2] for x in plain}
        if not a.member and sizes == {S} and all(o % S == 0 for _, o, _, _ in plain) and \
                all(len(s) <= 1 for s, _, _, _ in accs):
            a.stride = S                     # an array of S-byte values
            c = self.unite([x[3] for x in plain])
            return self.scalar(c)
        if a.member:                         # where the member arrays start
            starts = []
            for o in sorted(o for o, v in a.votes.items() if v > 0 and o >= S):
                if not starts or o - starts[-1] > 8:
                    starts.append(o)
            if starts:
                moved = []
                for s, o, z, c in accs:
                    b = max([p for p in starts if p <= o] or [0]) if s else o
                    moved.append((s, b if s else o, z, c))
                accs = moved
            return self.fields(self.group(accs, a), 0)
        fits = all((o % S) + max(z, 1) <= S for _, o, z, _ in accs)
        if fits and (S > 1 or not sizes or sizes == {1}) and \
                not (S <= 2 and len({o for _, o, _, _ in accs}) > 6):
            a.stride = S
            inner = []
            for s, o, z, c in accs:
                # (p + i)[j]: both step over things of S bytes, and neither is inside one
                rest = tuple(k for k in s if abs(k) != S)
                inner.append((rest, o % S, z, c))
            return self.fields(self.group(inner, a), S)
        return self.fields(self.group(accs, a), 0)

    def group(self, accs, a):
        """[(off, size, cells, inner Area or None)] of the members"""
        arrays, whole, tops = {}, {}, {}
        for s, o, _, _ in accs:
            if s and o >= 0:
                tops[o] = max(tops.get(o, 0), abs(s[0]))
        rest = [o for s, o, z, c in accs if s or z in (1, 2, 4)]
        accs = [x for x in accs if x[3] is None or x[3].key[0] != "init"]
        for s, o, z, c in accs:
            if o < 0:                        # before the start: written with a cast
                continue
            if z not in (0, 1, 2, 4) and not isfp(z) and any(o <= p < o + z for p in rest):
                continue                     # copied whole, but its members are known
            if z in (2, 4) and not s and any(
                    not s2 and c2 is not None and z2 < z and o <= o2 and o2 + z2 <= o + z and
                    c2.find().bits for s2, o2, z2, c2 in accs):
                a.span = max(a.span, o + z)  # bit-fields in it: a struct, copied whole
                continue
            if s:
                first = next((p for p in sorted(tops) if p < o < p + tops[p] and
                              tops[p] == tops[o]), o)
                arrays.setdefault(first, Area((a.key, "in", first))).accs.append(
                    (s, o - first, z, c))
            elif z:
                whole.setdefault(o, {}).setdefault(z, []).append(c)
        out = []
        for o in sorted(set(arrays) | set(whole)):
            if out and o < out[-1][0] + out[-1][1] and out[-1][3] is None:
                continue                     # inside the member before (a long's half)
            if o in arrays:
                arrays[o].depth = a.depth + 1
                arrays[o].way = a.ways.get(o) or max(a.way - 1, 0)
                for z, cs in whole.get(o, {}).items():
                    arrays[o].accs += [((), 0, z, c) for c in cs]
                out.append((o, 0, [], arrays[o]))
            else:
                z = max(whole[o])
                out.append((o, z, whole[o][z], None))
        return out

    def unite(self, cells):
        cells = [c.find() for c in cells if c is not None]
        if not cells:
            return None
        c = cells[0]
        for d in cells[1:]:
            if d is c or d.find() is c:
                continue
            c.u += d.u
            c.s += d.s
            c.fp |= d.fp
            c.long += d.long
            c.isptr += d.isptr
            c.nums += d.nums
            c.near = c.near or d.near
            c.ats += d.ats
            c.bits |= d.bits
            c.fn = c.fn if c.fn is not None else d.fn
            if d.ptr is not None:
                if c.ptr is None:
                    c.ptr = d.ptr
                elif c.ptr.find() is not d.ptr.find():
                    p, q = c.ptr.find(), d.ptr.find()
                    if q.elem is None and p.elem is None and not q.busy and not p.busy:
                        q.up = p
                        p.accs += q.accs
                        p.votes.update(q.votes)
                        p.whole.update(q.whole)
                        p.mult += q.mult
                        p.post = p.post or q.post
            d.up = c
        return c

    def fields(self, members, size):
        """a struct with these members, or the one member's type when that is all there is"""
        if len(members) == 1 and members[0][0] == 0:
            o, z, cs, inner = members[0]
            if inner is None and (not size or z == size):
                return self.scalar(self.unite(cs))
        if not members:
            if size > 1:
                return T("struct", st=self._made([], size))
            return CHAR
        got, cells, weak = [], {}, set()
        for k, (o, z, cs, inner) in enumerate(members):
            end = members[k + 1][0] if k + 1 < len(members) else size or None
            if inner is None:
                cells[o] = self.unite(cs)
                t = self.scalar(cells[o])
            else:
                e, cells[o] = self.elem(inner), inner
                w = inner.stride or max(e.size(), 1)
                n = max(1, (end - o) // w) if end else 0
                if not inner.stride:         # an array nothing tells the size of
                    weak.add(o)
                    t = T("arr", to=CHAR, n=(end - o) if end else 1)
                else:
                    t = T("arr", to=e, n=n or 1)
            got.append((o, self.fname(t, o), t))
        st = self._made(got, size)
        st.cells, st.weak = cells, weak
        return T("struct", st=st)

    def _made(self, got, size):
        st = self.new_struct()
        st.fields = got
        st.size = size or max((o + t.size() for o, _, t in got), default=1)
        return st

    def var_type(self, a, sz):
        """the type of a variable whose accesses are a's, sz bytes long (None: not known)"""
        if not a.accs and sz == 2:           # a parameter nothing looks at
            return INT
        e = self.elem(a)
        if a.stride:
            n = None if sz is None else max(1, sz // a.stride)
            if n is not None and e.size() * n < sz and sz - e.size() * n >= e.size():
                n = sz // e.size()
            t = T("arr", to=e, n=n)
            if sz is not None and t.size() < sz and e.size() == 1:
                t.n = sz
            return t
        if a.rec is not None and sz is None:
            return e
        if sz is not None and e.size() != sz:
            accs = [x for x in a.accs if x[2]]
            if not accs:
                return T("arr", to=CHAR, n=sz)
            if e.k == "struct" and e.st.size <= sz and e.st in self.structs:
                e.st.size = sz
                return e
            if e.size() < sz:
                st = self._made([(0, self.fname(e, 0), e)], sz)
                return T("struct", st=st)
        if not a.accs:
            return INT if sz == 2 else T("arr", to=CHAR, n=sz or 1)
        if all(z == 0 for _, _, z, _ in a.accs) and sz is None:
            return T("arr", to=CHAR, n=None)
        return e

    def initial(self):
        """the struct copies from data the function begins with: local arrays and structs with
        an initialiser.  {frame offset: (size, source place)}.  What is set before them has to
        have one too: early {frame offset: assignment}"""
        self.inits, self.early, self.filled, self.ran = {}, {}, set(), []
        early, start = {}, 0
        while self.body:
            k = next((k for k, s in enumerate(self.body) if s.kind != "label" and k >= start),
                     None)
            x = self.body[k].x if k is not None and self.body[k].kind == "e" else None
            key = self.own_place(x.a[0]) if x is not None and x.op == "=" else None
            if key is None or key in self.inits or key in early:
                break
            if x.f != "copy":
                early[key] = k, x
                start = k + 1
                continue
            if x.a[1].op != "ld":
                break
            src = x.a[1].a[0]
            if not isinstance(src.base, tuple) or src.base[0] != "g" or src.terms or \
                    self.ob.absolute(src.base[1], src.off) is None or \
                    self.choose(("init", x.at), 2, x.at):
                break
            self.inits[x.a[0].off] = x.sz, self.ob.absolute(src.base[1], src.off)
            self.ran += [*early, x.a[0].off]     # in the order in which they are set
            if x.at in self.f.lifter.arrays:
                self.filled.add(x.a[0].off)
            self.f.copies.add((*self.ob.absolute(src.base[1], src.off), x.sz))
            self.early.update((o, y) for o, (_, y) in early.items())
            gone = {k} | {q for q, _ in early.values()}
            self.body = [s for q, s in enumerate(self.body) if q not in gone]
            early, start = {}, 0
        self.stepping()

    def own_place(self, lv):
        """the frame's offset, or the register, of a whole local; else None"""
        if isinstance(lv.base, N) or lv.terms:
            return None
        if lv.base == ("f",):                # a block's variable is not set where the function
            return lv.off if -SHIFT < lv.off < 0 else None      # begins
        return lv.base[1] if lv.base[0] == "r" and lv.base[1] not in self.f.regparams and \
            not any(lv.base[1] == x[3] for x in self.f.lifter.regvars.scoped) else None

    def stepping(self):
        """the assignments the function begins with, up to the last in which a variable is stepped
        within the value: r = *p++; steps p last (constfld.c:41-51, HOIST_SIDE_EFFECTS), and int
        r = *p++; does not go that way"""
        seen, last, got = [], 0, set()
        for k, s in enumerate(self.body):
            x = s.x if s.kind == "e" else None
            key = self.own_place(x.a[0]) if x is not None and x.op == "=" and x.f != "copy" \
                else None
            if key is None or key in got or key in self.early or key in self.inits:
                break
            got.add(key)
            seen.append((key, x))
            if self.steps_inside(x.a[1]):
                last = k + 1
        if last and self.choose(("init", "step"), 2, seen[0][1].at) == 0:
            self.early.update(seen[:last])
            self.ran += [key for key, _ in seen[:last]]
            self.body = self.body[last:]

    def set_by_step(self, lst):
        """i += 2; n = i; as the one n = i += 2, for the initialiser of n's declaration: only there
        the step stays inside the value, which is then in AX and moved to n from it.  In a
        statement it goes in front (constfld.c:91-132, called at stmtc.c:507, :871), and n is set
        from i's own place.  Without a move from AX nothing tells the two apart but who gets a
        register, so the statements are the first choice"""
        k = 1
        while k < len(lst):
            e, x = lst[k - 1].x, lst[k].x
            k += 1
            if lst[k - 2].kind != "e" or lst[k - 1].kind != "e" or e.op not in ("pre", "o=") or \
                    x.op != "=" or x.f == "copy" or e.sz != 2 or e.a[0].terms or \
                    not isinstance(e.a[0].base, tuple) or not self.whole_local(x.a[0]):
                continue
            ys = [y for y in walk(x.a[1]) if y.op in ("ld", "ref", "old") and y.sz == 2 and (
                y.a[0] is e if y.op != "ld" else lift.same_place(y.a[0], e.a[0]))]
            if len(ys) != 1 or ys[0].op == "old" or not self.f.after(e, ys[0].at):
                continue
            y = ys[0]
            sure = x.a[1] is y and self.f.by_way_of_ax(x.at)
            if self.choose(("whole", x.at), 2, x.at) == (0 if sure else 1):
                k -= 1
                v = lift.rebuild(x.a[1], lambda z, y=y, e=e: N(
                    "ref", (e,), 2, "set", y.at) if z is y else None)
                lst[k - 1:k + 1] = [S("e", N("=", (x.a[0], v), x.sz, x.f, x.at), at=lst[k].at)]
        for s in lst:
            for sub in self.lists(s):
                self.set_by_step(sub)

    def set_wide(self, lst):
        """a.lo = u; a.hi = 0; as the one a = u of a long and an unsigned.  The value is then
        worked out before the pointer that the two halves are stored through, which is loaded once
        (cgexpr.c:367-370).  Two words may give the same bytes: they are the first choice, but
        where the place is an element's, that a second statement would work out again"""
        for k in range(len(lst) - 1, 0, -1):
            a, b = lst[k - 1].x, lst[k].x
            if lst[k - 1].kind != "e" or lst[k].kind != "e" or a.op != "=" or b.op != "=" or \
                    not a.sz == b.sz == a.a[0].sz == b.a[0].sz == 2 or a.f or b.f or \
                    lift._isreg(a.a[0]) or b.a[1].op != "k" or b.a[1].a[0] or \
                    a.a[1].op == "k" or not isinstance(a.a[0].base, tuple) and \
                    not isinstance(a.a[0].base, N) or \
                    not lift.same_place(a.a[0].moved(2, 2), b.a[0]) or \
                    not self.f.next_to(a.at, b.at):
                continue
            if self.choose(("wide", a.at), 2, a.at) == (0 if a.a[0].terms else 1):
                x = N("z", (a.a[1],), 4, None, a.a[1].at)
                lst[k - 1:k + 1] = [S("e", N("=", (a.a[0].moved(0, 4), x), 4, None, a.at),
                                      at=lst[k - 1].at)]
        for s in lst:
            for sub in self.lists(s):
                self.set_wide(sub)

    def steps_inside(self, x):
        """is a variable stepped inside the value x before the rest of it is worked out, r = *p++,
        where a statement would do it (constfld.c:91-132)?  What a ?:, && or a call has inside stays
        there in a statement too"""
        if x.op == "ref" and x.f == "set":
            return True
        if x.op in ("old", "ref") and x.a[0].op in ("pre", "o=") and \
                isinstance(x.a[0].a[0].base, tuple) and not x.a[0].a[0].terms and \
                (x.a[0].op == "pre" or x.a[0].f in "+-"):
            return x.op == "old" or lift._isreg(x.a[0].a[0])     # inc si; mov bx,si; mov al,[bx]
        if x.op in ("call", "?", "&&", "||", ",", "=", "o=", "pre", "bf="):
            return False
        return any(self.steps_inside(y) for y in x.a if isinstance(y, N)) or any(
            self.steps_inside(t) for y in x.a if isinstance(y, LV)
            for t in [z for _, z in y.terms] + [y.base] * isinstance(y.base, N))

    def begun(self):
        """the assignments that are the initialiser of a block's declaration: [(list, index of its
        first statement, index of the assignment)].  Before a statement is compiled ++x of a
        variable goes in front of all of it, and x++ after all of it (constfld.c:91-132, called
        for a statement and for the first part of a for, stmtc.c:507, :871); an initialiser
        keeps them where they are.  So c = *p++ with p stepped before the load, and
        n = t[++k] = v with v worked out before the step, are `char c = *p++;` and
        `int n = t[++k] = v;`.  Not where the next statement uses the value from the register, if
        ((c = *p++) == 0): there nothing is moved either"""
        out, self.ends = [], None

        def visit(lst, top):
            for k, s in enumerate(lst):
                for sub in self.lists(s):
                    visit(sub, False)
                x = s.x if s.kind == "e" else None
                if x is None or x.op != "=" or x.f == "copy" or not self.whole_local(x.a[0]):
                    top = False
                    continue
                nxt, i = lst[k + 1] if k + 1 < len(lst) else None, k
                if nxt is not None and nxt.kind in ("if", "sw", "ret") and nxt.x is not None and \
                        self.uses(nxt.x, x):
                    continue
                if top:                      # the function's own declarations: stepping()
                    continue
                while i and lst[i - 1].kind == "e" and self.uses(x, lst[i - 1].x):
                    i -= 1                   # n = t[++k] = v is three until they are written
                if self.steps_inside(x.a[1]) or any(
                        y.op in ("pre", "o=") and isinstance(y.a[0].base, tuple) and
                        not y.a[0].terms and (y.op == "pre" or y.f in "+-") and
                        self.under_way(x, y) for y in (q.x for q in lst[i:k])):
                    out.append((lst, i, k))
        visit(self.body, True)
        self.ends = None
        return out

    def whole_local(self, lv):
        """is it a whole variable of the function's or of a block's, no parameter?"""
        return not lv.terms and (lv.base == ("f",) and lv.off < 0 or isinstance(
            lv.base, tuple) and lv.base[0] == "r" and lv.base[1] not in self.f.regparams)

    def begin_registers(self):
        """self.rinit {id of a statement: (register variable, its assignment, the statements
        before it that are part of its value, id of the last one that names it)}: those of begun()
        in a register, where the list has all the uses of it"""
        for lst, i, k in self.begun():
            lv = lst[k].x.a[0]
            n = lv.base[-1]
            if lv.base[0] != "r" or n in {v[0] for v in self.rinit.values()}:
                continue
            at = [j for j in range(i, len(lst)) if self.named([lst[j]], {n})]
            if len(at) > 1 and self.named(lst[i:], {n}) == self.named(self.body, {n}):
                self.rinit[id(lst[i])] = n, lst[k].x, lst[i:k], id(lst[at[-1]])

    def begin(self, x, parts):
        """the text of an initialiser from its assignment, and the statements written inside it"""
        self.inline |= {id(s.x) for s in parts}
        return " = " + self.ex(x, 0, -1)[0].split(" = ", 1)[1]

    def initialiser(self, t, seg, off):
        """the C that gives a t the bytes at seg:off, or None"""
        data = self.ob.obj.segments[seg]
        fx = self.ob.fixat[seg]
        n = t.size()
        if off + n > len(data):
            return None
        if t.k == "arr" and t.n:
            w = t.to.size()
            got = [self.initialiser(t.to, seg, off + k * w) for k in range(t.n)]
            return None if None in got else "{ " + ", ".join(got) + " }"
        if t.k == "struct":
            got, at = [], 0
            if t.st.bits:
                return None
            for o, _, ft in t.st.fields + [(t.st.size, "", None)]:
                if o > at:
                    pad = self.initialiser(T("arr", to=CHAR, n=o - at), seg, off + at)
                    if pad is None:
                        return None
                    got.append(pad)
                if ft is not None and o >= at:
                    got.append(self.initialiser(ft, seg, off + o))
                    at = o + ft.size()
            return None if None in got else "{ " + ", ".join(got) + " }"
        f = fx.get(off)
        if any(off < o < off + n for o in fx) and not (t.k == "ptr" and n == 4):
            return None
        if t.k == "ptr" and f is not None and (f.size == n or n == 4 and f.loc == "o"):
            sym, o = self.ob.locate(f.target)
            if o < 0 or sym in self.ob.funcs:
                return None
            return self.addr(LV(("g", sym), (), o, 1), t.far)[0]
        v = int.from_bytes(data[off:off + n], "little")
        if t.k == "fp":
            return self.real(bytes(data[off:off + n]), n, off) if f is None else None
        if f is not None or t.k == "ptr" and v:
            return None
        return "0" if t.k == "ptr" else self.number(v, n, t)[0]

    def declare(self):
        """names and types of every variable"""
        self.wrote, self.wroteobj = set(), set()
        self.standing = None                 # see stands()
        for _, _, ys in self.exprs():
            for y in ys:
                if y.op in ("=", "o=", "pre", "bf="):
                    lv = y.a[0]
                    if isinstance(lv.base, tuple) and lv.base[0] == "f" and (
                            lv.terms or lv.sz not in (1, 2, 4) and not isfp(lv.sz)):
                        self.wroteobj.add(lv.off)
                    if isinstance(lv.base, tuple) and lv.base[0] == "f" and not lv.terms:
                        self.wrote.add((lv.off, lv.sz))
        if ("f",) not in self.areas and (self.f.regparams or self.f.params or self.f.locals):
            self.area(("f",))
        self.locals, self.args, self.globals = [], [], []
        self.moved = {}                      # (region, offset) -> the start of its variable
        for key in list(self.areas):
            if key == ("f",):
                vs = []
                for a, b, name, sub in self.region(key):
                    t = None
                    if a >= 0 and b - a <= 2 and not sub.accs:
                        r = next((r for r, o in self.f.regparams.items() if o == a), None)
                        if r:
                            t = self.scalar(self.cells.get(("r", r)) or Cell(("r", r), 2))
                    if a >= 0 and b - a == 1:
                        t = self.elem(sub)
                    if a in self.old_style:
                        t = FLOATS[4]
                    t = t or self.var_type(sub, b - a if b - a > 0 else 2)
                    if a >= 0 and t.k == "arr":      # its address is taken; an array is none
                        t = {2: INT, 4: LONG}.get(b - a if b - a > 0 else 2, t)
                    t = self.known.get((key, a), t)
                    if a in self.inits:
                        t = self.shaped(t, a)
                    vs.append((a, max(b, a + 1), name, sub, t))
                    if fgroup(a):
                        self.flocals.setdefault(fgroup(a), []).append((a, name, t))
                    else:
                        (self.args if a >= 0 else self.locals).append((a, name, t))
                self.vars[key] = vs
            elif key[0] == "g" and key[1].startswith("@"):
                vs = []
                for a, b, name, sub in self.region(key):
                    vs.append([a, max(b, a + 1), name, sub, None])
                self.vars[key] = vs
            elif key[0] == "g" and key[1] not in self.ob.funcs:
                self.vars[key] = [[0, 1 << 16, self.cname(key[1]), self.areas[key].find(), None]]

    def shaped(self, t, off):
        """the type of an initialised local: an array or a struct, by the order in which its place
        is pushed (a struct is assigned), and of the size copied"""
        t, n = self.sized(t, off), self.inits[off][0]
        if off in self.filled and t.k != "arr":
            seg, at = self.inits[off][1]
            data, fs = self.ob.obj.segments[seg][at:at + n], t.st.fields if t.k == "struct" else []
            kinds = {ft.size() for o, _, ft in fs if ft.k in ("int", "ptr") and ft.size() > 1}
            text = data[-1:] == b"\0" and all(32 <= c < 127 for c in data[:-1])
            if kinds == {4} and n % 4 == 0:
                return T("arr", to=LONG, n=n // 4)
            return T("arr", to=INT, n=n // 2) if n % 2 == 0 and not text else \
                T("arr", to=CHAR, n=n)
        if off not in self.filled and t.k == "arr":
            return T("struct", st=self._made([(0, self.fname(t, 0), t)], n))
        return t

    def sized(self, t, off):
        n, (seg, at) = self.inits[off]
        w, data = 4 if self.far_data else 2, self.ob.obj.segments[seg]
        fixed = {o - at for o in self.ob.fixat[seg] if at <= o < at + n}
        if fixed and n % w == 0 and all(o % w in (0, w - 2) for o in fixed) and all(
                k in fixed or not any(data[at + k:at + k + w]) for k in range(0, n, w)) and \
                self.choose(("names", off), 2) == 0:         # char *t[3] = { "a", "b", 0 }
            return T("arr", to=T("ptr", w, to=CHAR, far=self.far_data), n=n // w)
        if t.k == "struct" and t.size() == n:
            t.st.fields = [(o, self.fname(ft, o), ft) for o, ft in (
                (o, T("ptr", w, to=CHAR, far=self.far_data)
                 if o in fixed and ft.k == "int" and ft.sz == w else ft)
                for o, _, ft in t.st.fields)]
        if t.k == "struct" and t.st.fields and t.st.fields[0][0] == 0 and \
                t.st.fields[0][2].k == "arr" and len(t.st.fields) == 1:
            t = t.st.fields[0][2].to
        if t.k in ("arr", "struct") and t.size() == n:
            return t
        if t.k in ("int", "ptr", "fp") and n % t.size() == 0:
            return T("arr", to=t, n=n // t.size())
        if fixed:
            return T("arr", to=T("ptr", w, to=CHAR, far=self.far_data), n=n // w)
        return T("arr", to=CHAR, n=n)

    def cname(self, sym):
        """the C name of a symbol of the object, with the keyword its spelling needs"""
        return self.cname_as(sym, self.ob.named(sym))

    def cname_as(self, sym, named=True):
        """the same of a name that the object could have"""
        opt, s = self.f.opt, sym
        if named:
            if self.f.is_cdecl(sym):
                s = sym[1:] if opt.under else sym
            else:                            # any case will do: not that of a cdecl name
                taken = {n[1:] if opt.under else n for n in
                         [*self.ob.obj.publics, *self.ob.obj.externals] if self.f.is_cdecl(n)}
                forms = (sym.lower(), sym) if opt.pascal else (sym, sym.lower())
                s = next((n for n in forms + (sym.capitalize(),)
                          if n not in taken and n not in KEYWORDS), forms[0])
        s = re.sub(r"\W", "_", s) or "_"
        if s in KEYWORDS or not (s[0].isalpha() or s[0] == "_"):
            s = "n_" + s
        return s

    def convention(self, sym):
        """the keyword that gives the symbol its spelling under the options"""
        if sym.startswith("sub_") and sym in self.ob.funcs:
            left = self.ob.funcs[sym].left_first
            return "" if left == self.f.opt.pascal or not self.ob.funcs[sym].takes_args() else \
                "pascal " if left else "cdecl "
        if self.f.is_cdecl(sym):
            return "cdecl " if self.f.opt.pascal else ""
        return "" if self.f.opt.pascal else "pascal "

    # ---- places as C

    def cast(self, t, far=None):
        return f"({self.decl(t, '')})"

    def ptr_to(self, t, far):
        return T("ptr", 4 if far else 2, to=t, far=far)

    def scalar_of(self, sz, u=False):
        return T("int", sz, u)

    def lvalue(self, lv):
        """-> (text, precedence, type)"""
        if isinstance(lv.base, tuple) and lv.base[0] == "p":
            return "_" + lv.base[1].upper(), 16, UCHAR if lv.sz == 1 else UINT
        if isinstance(lv.base, tuple) and lv.base[0] == "r":
            c = self.cell(lv)
            t = self.scalar(c)
            name = self.regname(lv.base[1])
            if t.sz != lv.sz:
                return name, 16, t
            return name, 16, t
        if isinstance(lv.base, N):
            return self.deref(lv)
        key = lv.base if lv.base[0] == "g" else ("f",)
        if lv.sz == 1 and lv.terms and all(c == 1 for c, _ in lv.terms) and key != ("f",) and \
                key[1].startswith("@") and (lv.off >= self.ob.pool(key[1][1:]) or
                                            self.ob.listed(key[1][1:], lv.off)):
            s = self.literal(lv)
            if s is not None:
                return f"{s}[{self.index(lv.terms, 0)}]", 16, CHAR
        if lv.sz == 1 and not lv.terms and key[0] == "g" and key[1].startswith("@"):
            s = self.lettered(lv)
            if s is not None:
                return f"{s}[0]", 16, CHAR
        v = self.var_at(key, lv.off)
        if v is None:
            self.unknown.append("a place of no variable")
            return "unknown", 16, INT
        a, b, name, sub, t = v
        old, self.via = self.via, None
        got = self.descend(t, name, 16, lv.terms, lv.off - a, lv.sz)
        self.via = old
        if got:
            return got
        return self.forced(self.address(name, t, self.far_data), lv.terms, lv.off - a, lv.sz,
                           self.far_data or False)

    def address(self, name, t, far):
        """(text of a char pointer to a variable)"""
        amp = name if t.k == "arr" else "&" + name
        return f"({self.decl(self.ptr_to(CHAR, far), '')}){amp}"

    def forced(self, base, terms, off, sz, far, u=False):
        """*(type *)((char *)base + ...): the form that is always possible"""
        want = FLOATS[int(sz)] if isfp(sz) else self.scalar_of(sz, u) if sz in (1, 2, 4) else \
            self.blob(sz)
        cast = self.decl(self.ptr_to(want, far), "")
        text = base
        for c, x in terms:
            if c == 1 and x.op == "n" and x.f == "sub":      # p - k, not p + -k
                text += self.taken([x])
                continue
            p, _, _ = self.ex(x, 13 if c != 1 else 12.5)
            text += f" + {p}" + (f" * {c}" if c != 1 else "")
        if off:
            text += f" {'-' if off < 0 else '+'} {abs(off)}"
        if terms or off:
            text = f"({text})"
        else:                                # nothing added: one cast is enough
            text = text.replace(f"({self.decl(self.ptr_to(CHAR, far), '')})", "", 1)
        return f"*({cast}){text}", 14, want

    def var_at(self, key, off):
        vs = self.vars.get(key)
        off = self.moved.get((key, off), off)
        if not vs:
            return None
        best = None
        for v in vs:
            if v[0] <= off and (best is None or v[0] >= best[0]):
                best = v
        if best is None:
            best = vs[0]
        if best[4] is None:
            best[4] = self.known.get((key, best[0])) or self.var_type(best[3], None)
        self.used[key, best[2]] = best
        return best

    def descend(self, t, text, prec, terms, off, sz):
        """the member of a t, called text, at terms and off, sz bytes: or None"""
        terms = list(terms)
        for _ in range(8):
            if t.k == "arr":
                w = max(t.to.size(), 1)
                mine = [x for x in terms if abs(x[0]) >= w and x[0] % w == 0]
                rest = [x for x in terms if not (abs(x[0]) >= w and x[0] % w == 0)]
                if len(rest) + len(mine) and not mine and t.to.k not in ("arr", "struct"):
                    return None
                k, off = divmod(off, w)
                if t.to.k in ("int", "ptr", "fp") and off and off + sz > w:
                    return None
                if sz == 0 and not mine and not k and not off and not rest:
                    return text, prec, t
                text = self.sub(text, [(c // w, x) for c, x in mine], k, w)
                prec, t, terms = 16, t.to, rest
            elif t.k == "struct":
                self.touched.add(t.st.name)
                if sz == t.st.size and not terms and off == 0 and not isfp(sz) and (
                        sz not in (1, 2, 4) or t.st.bits):
                    return text, prec, t
                if t.st.union and (sz or terms):
                    got = [self.descend(ft, f"{text}.{name}", 16, terms, off, sz)
                           for _, name, ft in t.st.fields
                           if self.settled(ft, [c for c, _ in terms], off, sz)]
                    return got[0] if got else None
                f = None
                for o, name, ft in t.st.fields:
                    if o <= off and (off < o + max(ft.size(), 1) or
                                     ft.k == "arr" and o == t.st.fields[-1][0]):
                        f = o, name, ft
                if f is None and terms and t.st.fields and t.st.fields[0][0] == 0 and \
                        t.st.fields[0][2].k == "arr":
                    f = t.st.fields[0]
                if f is None:
                    if sz == 0 and off == 0 and not terms:
                        return text, prec, t
                    return None
                text, prec, off, t = f"{text}.{f[1]}", 16, off - f[0], f[2]
            else:
                if terms or off or sz not in (t.size(), 0) or not kin(t, sz):
                    if isfp(sz):
                        return None
                    if not terms and 0 <= off and off + sz <= t.size() and sz and \
                            (off or sz < t.size() or not kin(t, sz)):
                        want = self.scalar_of(sz, t.u)
                        if self.reads and t.k == "int" and not off and \
                                self.fine("part", self.reads):
                            return text, prec, t
                        far = self.far_data if self.via is None else self.via
                        amp = f"(({self.decl(self.ptr_to(want, far), '')})&{text})"
                        return f"{amp}[{off // sz}]", 16, want
                    return None
                return text, prec, t
        return None

    def index(self, terms, k, alone=True):
        """the text of an index; alone: in brackets, not after p +; None: after p + ("""
        out = ""
        for c, x in terms:
            if c == 1:
                plain = alone or alone is None and not out or len(terms) == 1 and not k and x.op == "b" and x.f in ("+", "-")
                p, q, _ = self.ex(x, 12 if plain else 12.5)
                if alone and len(terms) == 1 and not k and p[0] == "(" and self.fine("parens"):
                    p = self.unwrap(p)[0]
            else:
                p, q, _ = self.ex(x, 13)
                p = f"{p} * {c}"
            out = f"{out} + {p}" if out else p
        if k or not out:
            out = f"{out} {'-' if k < 0 else '+'} {abs(k)}" if out else str(k)
        return out

    def sub(self, text, terms, k, w=1, own=False):
        """text[terms + k].  Not where the index has a constant of its own: n - 1 + 2 is folded
        to n + 1 (constfld.c:343-346, REASSOCIATE_OPERANDS), so a dec in the index and a
        constant added to the address are two sums, (p + 2)[n - 1]: the product is not opened
        (constfld.c:712-720).  So for things of w bytes, more than one, terms that were each
        multiplied were added one by one, (p + i)[j]: p[i + j] multiplies the sum.  One with a
        multiplier of its own, i * 13, is more likely a row of an array of arrays.  Past a
        pointer that is loaded the constant is the pointer's, (p - 1)[i]: p[i - 1] leaves a dec
        before the product.  In a named array both are in its address, and more than 0 past a
        member is another member; own: text is the pointer"""
        whole = text
        if w > 1 and len(terms) > 1 and all(c == 1 for c, _ in terms):
            # a sum among them was multiplied whole, (p + (a - b))[i]
            whole = text + "".join(f" + {self.ex(x, 12.5)[0]}" for _, x in terms[:-1])
            text, terms = f"({whole})", terms[-1:]
        if k and terms and w > 1 and self.via is not None and (own or k < 0) or \
                k and len(terms) == 1 and terms[0][0] == 1 and terms[0][1].op == "b" and \
                terms[0][1].sz == 2 and terms[0][1].f in ("+", "-") and \
                terms[0][1].a[1].op == "k":
            return f"({whole} {'-' if k < 0 else '+'} {abs(k)})[{self.index(terms, 0)}]"
        if k and terms and w > 1 and self.via is None and any(self.unsigned(x) for _, x in terms):
            # an unsigned i is converted, and t[i - 1] takes 1 from it first (constfld.c:340-343)
            return f"({whole} {'-' if k < 0 else '+'} {abs(k)})[{self.index(terms, 0)}]"
        return f"{text}[{self.index(terms, k)}]"

    def onto(self, at):
        """is what comes after the pointer loaded at at added to its own register?  The sum of an
        int and an unsigned is made apart and then added: that is p[i + u]"""
        ins, k = self.f.ins, self.f.index.get(at)
        r = ins[k].ins.op0_register if k is not None else None
        for x in ins[k + 1:k + 12] if r else ():
            if x.ins.mnemonic == _M.ADD:
                return x.ins.op0_register == r
        return False

    def unsigned(self, x):
        if x.op == "b" and x.sz == 2 and x.f == "+":
            return any(self.unsigned(y) for y in x.a)    # g + i, with one of them
        c = self.pointer(x) if x.op in ("ld", "ref", "old", "=", "o=", "pre") else None
        t = self.scalar(c) if c is not None and c.sz == x.sz == 2 else INT
        return t.k == "int" and t.u

    def led(self, lv):
        """was p loaded before i, both in memory?  *(p + i - 1): p[i - 1] loads i first (constfld.c:
        344-345, :713-722)"""
        if len(lv.terms) != 1 or lv.terms[0][0] != 1 or \
                lv.terms[0][1].at not in self.f.lifter.apart:
            return False                     # i - 1 was made by itself: an unsigned, converted
        p, i = lv.base, lv.terms[0][1]
        return all(x.op == "ld" and x.at > 0 and isinstance(x.a[0].base, tuple) and
                   not x.a[0].terms and not lift._isreg(x.a[0]) for x in (p, i)) and p.at < i.at

    def deref(self, lv):
        """a place reached through a pointer"""
        far = lv.base.sz == 4
        if lv.base.op == "j" and (lv.off or lv.terms) and lv.sz in (1, 2, 4) and \
                self.choose(("mkin", lv.base.at, lv.off), 2, lv.base.at) == (lv.way != "in"):
            return self.at_sum(lv)
        text, prec, t = self.ex(lv.base, 15)
        if t.k != "ptr" or t.to is None or t.to.k in ("fn", "void"):
            c = self.pointer(lv.base)
            t2 = self.ptr_to(self.elem(self.area_of(lv)), far)
            text, _, _ = self.again(lv.base, 14)
            text, prec, t = f"({self.cast(t2)}{text})", 16, t2
        text, prec, t = self.own(lv, text, prec, t)
        e = t.to
        if lv.off and lv.sz == 1 and e.k == "int" and e.size() == 1 and self.led(lv):
            idx = self.index([(1, lv.terms[0][1])], lv.off, False)
            return f"*({self.paren(text, prec, 12)} + {idx})", 14, e
        if lv.sz == 1 and e.k == "int" and e.size() == 1 and len(lv.terms) > 1 and \
                0 < lv.base.at < lv.terms[-1][1].at and self.onto(lv.base.at) and \
                not any(lift.same(x, lv.base) for _, x in lv.terms):
            # (p + i)[j] takes p first; p[i + j] is the sum, and p the last (constfld.c:712-743)
            idx = self.index(lv.terms[:-1], 0, False)
            return f"({self.paren(text, prec, 12)} + {idx})[{self.index(lv.terms[-1:], lv.off)}]", \
                16, e
        old, self.via = self.via, far
        got = self.through(text, e, lv.terms, lv.off, lv.sz)
        self.via = old
        if got:
            return got
        base, _, _ = self.again(lv.base, 14)
        return self.forced(f"({self.decl(self.ptr_to(CHAR, far), '')}){base}", lv.terms, lv.off,
                           lv.sz, far)

    def own(self, lv, text, prec, t):
        """a pointer in a struct of the object that this function sees point to something else"""
        c = self.pointer(lv.base)
        if c is None or not c.find().shown or c.find().ptr is None:
            return text, prec, t
        e = self.elem(self.area_of(lv))
        if e.k == t.to.k and (e.st is t.to.st if e.k == "struct" else
                              self.decl(e, "") == self.decl(t.to, "")):
            return text, prec, t
        t = self.ptr_to(e, t.far)
        return f"({self.cast(t)}{self.paren(text, prec, 14)})", 16, t

    def at_sum(self, lv):
        """*(int far *)MK_FP(segment, p + 6), not ((struct s far *)MK_FP(segment, p))->i_6: the
        offset is worked out first, and the segment loaded after it"""
        hi, lo = lv.base.a
        c = self.cell(lv)
        want = self.scalar(c)
        if want.size() != lv.sz:
            want = self.scalar_of(lv.sz)
        for k, x in lv.terms:
            lo = N("b", (lo, x if k == 1 else N("b", (x, K(k)), 2, "*", x.at)), 2, "+", lo.at)
        if lv.off:
            lo = N("b", (lo, K(abs(lv.off))), 2, "-" if lv.off < 0 else "+", lo.at)
        text, _, _ = self.ex(N("j", (hi, lo), 4, None, lv.base.at), 14)
        return f"*({self.decl(self.ptr_to(want, True), '')}){text}", 14, want

    def through(self, text, e, terms, off, sz):
        """text a pointer to e: the member at terms and off"""
        self.touched |= {e.st.name} if e.k == "struct" else set()
        w = max(e.size(), 1)
        mine = [x for x in terms if abs(x[0]) >= w and x[0] % w == 0]
        rest = [x for x in terms if not (abs(x[0]) >= w and x[0] % w == 0)]
        if rest and e.k not in ("struct", "arr"):
            return None
        if e.k == "struct" and mine and self.inside(e, mine, off):
            mine, rest = [], list(terms)     # an array in the struct, not of structs
        if e.k == "struct" and not mine and (rest or 0 <= off < w):
            k, o = 0, off
        else:
            k, o = divmod(off, w)
        if mine or k:
            base = self.sub(text, [(c // w, x) for c, x in mine], k, w, True)
            return self.descend(e, base, 16, rest, o, sz)
        if e.k == "struct":
            got = self.descend(e, "\1", 16, rest, o, sz)
            if not got:
                return None
            if got[0] == "\1":
                return f"*{text}", 14, got[2]
            if got[0].startswith("\1."):
                return got[0].replace("\1.", text + "->", 1), got[1], got[2]
            return got[0].replace("\1.", text + "->").replace("\1", f"(*{text})"), *got[1:]
        if e.k == "arr":
            return self.descend(e, f"(*{text})", 16, rest, o, sz)
        if o or sz not in (e.size(), 0) or not kin(e, sz):
            return self.descend(e, f"(*{text})", 16, rest, o, sz)
        return f"*{text}", 14, e

    @staticmethod
    def inside(e, mine, off):
        for o, _, t in e.st.fields:
            if t.k == "arr" and o <= off < o + max(1, t.size()):
                return True
        return False

    def regname(self, r):
        name = f"arg_{self.f.regparams[r]:x}" if r in self.f.regparams else r + "_"
        return self.called.get(name, name)

    # ---- expressions as C

    @staticmethod
    def unwrap(text, prec=1):
        """(text, precedence) without the parentheses around all of it"""
        deep, quote = 0, None
        if text[:1] != "(":
            return text, prec
        for k, c in enumerate(text):
            if quote:
                if c == quote and (text[k - 1] != "\\" or text[k - 2] == "\\"):
                    quote = None
            elif c in "\"'":
                quote = c
            elif c in "()":
                deep += 1 if c == "(" else -1
                if not deep:
                    return (text[1:-1], 1) if k == len(text) - 1 else (text, prec)
        return text, prec

    def paren(self, text, prec, want):
        return f"({text})" if prec < want else text

    def ex(self, x, want=0, ctx=0):
        """(text, precedence, type); in parentheses if it binds less than want.  ctx: the size
        the value is converted to anyway (1, 2, 4), so that no cast is needed for it"""
        self.first[id(x)] = self.inline, self.done
        text, prec, t = self.written(x, ctx)
        if prec < want:
            return f"({text})", 16, t
        return text, prec, t

    def written(self, x, ctx):
        """_ex(x, ctx), worked out once within one outermost expression.  A form that is tried and
        does not do (difference, near_sum, far_minus), and one that is written again (again), ask
        for the same operands as what is written after it: twice at each level, if each time
        were a new one, and so twice as long with each term more of a - b - c.  The key has all
        that the text depends on and that changes meanwhile; the entry holds x, so that no other
        node gets its id"""
        key = id(x), ctx, self.inline, self.done, self.via, len(self.subst), len(self.shifted)
        old = self.memo.get(key)
        if old is not None:
            _, got, self.inline, self.done, lost = old
            self.unknown += lost
            return got
        lift.WORK[0].spend()
        k = len(self.unknown)
        self.within += 1
        try:
            got = self._ex(x, ctx)
        finally:
            self.within -= 1
        if self.within:
            self.memo[key] = x, got, self.inline, self.done, self.unknown[k:]
        else:
            self.memo = {}
        return got

    def number(self, v, sz, t=None, at=0, key=None):
        """a constant's text and type; t: the type of what it meets"""
        u = t is not None and t.k == "int" and t.u
        if sz == 1:
            if v < 10:
                return str(v), INT
            if v > 0x7F and t is not None and t.k == "int" and not t.u and t.sz == 1:
                return str(v - 256), INT
            return (hex(v) if v > 0x7F else str(v)), INT
        if sz == 4:
            s = v - (1 << 32) if v >> 31 else v
            if u:
                return (f"{v}UL" if v < 100000 else f"0x{v:X}UL"), ULONG
            if s == -1 << 31:
                return f"0x{v:X}L", ULONG
            return (f"{s}L" if s < 1000000 else f"0x{v:X}L"), LONG   # 0xFFFE7960L is unsigned
        if v < 0x8000:
            return str(v), INT
        neg = v >= 0xC000 if not u else False
        if key is not None and self.choose(("sign", key), 2, at):
            neg = not neg
        if neg:
            return str(v - 0x10000), INT
        return f"0x{v:X}", UINT

    def _ex(self, x, ctx=0):
        op = x.op
        fn = getattr(self, "_x_" + _METHOD.get(op, op), None)
        if fn is None:
            self.unknown.append(op)
            return "unknown", 16, INT
        old, self.reads = self.reads, 0
        got = fn(x, ctx)
        self.reads = old
        return got

    def _x_k(self, x, ctx):
        t, ty = self.constant(x, None, ("k", x.at) if x.sz == 2 else None)
        return t, 16 if t[0] != "-" else 14, ty

    def _x_abs(self, x, ctx):
        """abs(), which TCC writes in place"""
        text, _, t = self.ex(x.a[0], 2.5)
        if t.k != "int":
            text = f"(int){self.again(x.a[0], 14)[0]}"
        h = getattr(self.ob, "headers", None)
        if h is not None and "stdlib.h" in h.files and "stdlib.h" not in self.barred() and \
                self.fine("abs"):
            self.heads.add("stdlib.h")
            return f"abs({self.unwrap(text)[0]})", 16, INT
        self.inplace = True
        return f"__abs__({self.unwrap(text)[0]})", 16, INT

    def _x_in(self, x, ctx):
        self.unknown.append(f"a value in {x.a[0]} from nowhere")
        return "unknown", 16, INT

    def _x_text(self, x, ctx):
        self.unknown.append(str(x.a[0]))
        return "unknown", 16, INT

    def _x_ld(self, x, ctx):
        e = self.subst.get(id(x))
        if e is not None and id(e) not in self.done:         # once: the next statement may use
            self.done |= {id(e)}                             # the same load
            return self._ex(e, 0)
        self.reads = x.at if x.sz < 4 else 0
        text, prec, t = self.lvalue(x.a[0])
        if x.sz < t.size() and t.k == "int":
            if ctx == x.sz:
                return text, prec, T("int", x.sz, t.u)
            text = self.paren(text, prec, 14)
            nt = T("int", x.sz, t.u)
            return f"{self.cast(nt)}{text}", 14, nt
        return text, prec, t

    def _x_ref(self, x, ctx):
        e = x.a[0]
        if x.f in ("in", "set"):             # ++p, far; set_by_step()
            return self._ex(e, ctx)
        if id(e) in self.inline:
            self.inline -= {id(e)}           # once: after that its place holds the value
            return self._ex(e, ctx)
        if e.op == "bf=":
            return self._x_field(N("bf", e.a[:1], 2, e.f, x.at), ctx)
        v = e.a[1] if e.op == "=" else None  # still in a register: named by where it was read
        far = e.a[0].terms or isinstance(e.a[0].base, N)
        while v is not None and v.op == "ref" and v.a[0].op == "=":
            c = v.a[0].a[0]                  # c = x; *p = c;
            v = N("ld", (c,), c.sz, None, v.at) if far and not c.terms and \
                not isinstance(c.base, N) and c.base[0] in "rf" else v.a[0].a[1]
        if v is not None and v.op == "ld" and v.sz == x.sz and \
                not isinstance(v.a[0].base, N) and not v.a[0].terms and \
                (v.a[0].base[0] == "g" or v.a[0].base[0] in "rf" and far):
            # after *p = c the register still holds c, a variable, and never *p: only a plain
            # variable is found again in a register (peephole.c:64-88, :192-213)
            if self.choose(("src", x.at, e.at), 2, x.at) == 0:
                return self._ex(v, ctx)
        return self.lvalue(self.all_of(x))

    def clean4(self, lv, n):
        """the far pointer whose offset, lv, changes by n bytes: (text, precedence, type,
        elements), or None"""
        if lv.sz != 2 or lift._isreg(lv):
            return None
        old = self.inline, self.done
        text, p, t = self.lvalue(lv.moved(0, 4))
        w = max(t.to.size(), 1) if t.k == "ptr" and t.to is not None else 0
        if t.k != "ptr" or t.size() != 4 or not w or n % w or "(*(" in text:
            self.inline, self.done = old
            return None
        return text, p, t, int(n / w)

    def _x_old(self, x, ctx):
        e, ld = x.a
        if e.op == "bf=" and id(e) in getattr(self.f.lifter, "stepped", ()) and \
                id(e) not in self.done:      # h = s.b++ (bitfield.c:155-205)
            self.done |= {id(e)}
            text, prec, t = self._x_field(N("bf", e.a[:1], 2, e.f, x.at), ctx)
            return self.paren(text, prec, 15) + ("++" if e.a[1].f == "+" else "--"), 15, t
        if (e.op == "pre" or e.op == "o=" and not self.stands(e)) and id(e) not in self.done:
            self.done |= {id(e)}
            text, prec, t = self.lvalue(ld.a[0])
            n = self.step(e, t)
            n = -n if e.op == "o=" and e.f == "-" and n else n
            if ld.sz == 4 and t.k == "ptr" and n not in (1, -1):
                self.unknown.append("a step that is not one element")
            if n in (1, -1):
                return self.paren(text, prec, 15) + ("++" if n > 0 else "--"), 15, t
            if n and e.op == "o=" and ld.sz == 2:            # what it was before: i += 2
                op, back = "+-" if n > 0 else "-+"
                return f"({text} {op}= {abs(n)}) {back} {abs(n)}", PREC["-"], t
        return self._ex(ld, ctx)

    def stands(self, e):
        """is an effect written somewhere, not only as what a value was before it?"""
        if self.standing is None:
            self.standing, todo = set(), [s.x for s in self.stmts(self.body)] + [
                x for s in self.stmts(self.body) if s.kind == "while" and s.other
                for x in s.other[0]]
            while todo:
                x = todo.pop()
                if isinstance(x, N):
                    self.standing.add(id(x))
                    todo += x.a[1:] if x.op == "old" else x.a
                elif isinstance(x, LV):
                    todo += [x.base, *x.terms]
                elif isinstance(x, tuple):
                    todo += x
        return id(e) in self.standing

    def step(self, e, t):
        """how much ++ or += adds, in elements for a pointer"""
        n = e.f if e.op == "pre" else e.a[1].a[0] if e.a[1].op == "k" else None
        if t.k == "ptr" and n is not None:
            w = max(t.to.size(), 1) if t.to else 1
            if n % w:
                return None
            n = int(n / w)
        return n

    def dos_name(self, name):
        """a macro of DOS.H, or what it stands for when the function also calls the library's
        function of that name"""
        self.dos.add(name)
        if any(isinstance(k, str) and self.cname(k) == name for k in self.protos):
            self.bare.add(name)
            return DOS[name][-1].split(" ", 2)[2].split("(")[0] if name[-1] == "b" else \
                "__int__" if name[0] == "g" else name + "_"
        return name

    @staticmethod
    def hexa(k):
        """a constant for the machine: a port, a function's number"""
        return str(k.a[0]) if k.a[0] < 10 else f"0x{k.a[0]:X}"

    # -- numbers of the 8087.  ctx F(n): what the number is converted to anyway, n bytes, 8 when
    # it only meets another number; 0: nothing converts it

    def real(self, raw, to, at, low=False):
        """a constant with these bytes.  low: TCC took it for smaller than a float, as it does an
        integer"""
        got = decimals(raw, to)
        whole = [s[:-2] for s in got[:1] if s.endswith(".0") and len(s) < 12]
        if len(raw) == 4:
            got = whole + got if low else got[:1] + whole + got[1:]
        if not got:
            self.unknown.append("a number no decimal gives: " + raw.hex(" "))
            return "unknown"
        return got[self.choose(("real", at), len(got), at)]

    def _x_fk(self, x, ctx):
        raw = x.a[0]
        if isinstance(raw, int):
            s = f"{raw}.0" if self.choose(("real", x.at), 2, x.at) == (id(x) in self.low) else \
                str(raw)
        else:
            s = self.real(raw, ctx or 8, x.at, id(x) in self.low)
        return s, 14 if s[0] == "-" else 16, FLOATS[10 if s[-1] == "L" else 8]

    def _x_cast(self, x, ctx):
        return f"({FNAMES[int(x.sz)]}){self.ex(x.a[0], 14)[0]}", 14, FLOATS[int(x.sz)]

    def _x_arg(self, x, ctx):
        """a pushed number, for a parameter of its size or, ctx 0, for none that is declared"""
        v = x.a[0]
        if ctx:
            return self._ex(v, x.sz)
        text, prec, t = self._ex(v, 0)
        if x.sz == 4:
            self.unknown.append("a float for a parameter that is not declared")
        if t.k != "fp" or (t.sz == 10) != (x.sz == 10):
            return f"({FNAMES[int(x.sz)]}){self.paren(text, prec, 14)}", 14, FLOATS[int(x.sz)]
        return text, prec, t

    def _x_i2f(self, x, ctx):
        """the integer that fild loaded"""
        y = x.a[0]
        u = x.f == "u" or y.op == "z" and y.sz == 4
        if y.op == "z" and y.sz == 4 and y.a[0].sz == 2:
            y = y.a[0]
        if y.op == "k":
            text, t = self.number(y.a[0], y.sz, T("int", y.sz, u), y.at)
            prec = 14
        else:
            text, prec, t = self.ex(y)
            sz = y.sz if y.sz == 4 else 2
            if t.k != "int" or t.sz >= 2 and t.u != u or t.sz < 2 and u or \
                    t.sz != sz and max(t.sz, sz) == 4:
                t = T("int", sz, u)
                text, prec = f"({NAMES[sz, u]}){self.paren(text, prec, 14)}", 14
        if ctx:
            return text, prec, FLOATS[8]
        return f"(double){self.paren(text, prec, 14)}", 14, FLOATS[8]

    def _x_f2i(self, x, ctx):
        t = T("int", x.sz)
        return f"({NAMES[x.sz, False]}){self.ex(x.a[0], 14)[0]}", 14, t

    def whole_of(self, v):
        """the number an integer place is assigned: (text, precedence) without a cast, or None"""
        while v.op in ("bw", "t") and v.a[0].op == "f2i":
            v = v.a[0]
        return self.ex(v.a[0], 2, F(8) * (v.a[0].op != "i2f"))[:2] if v.op == "f2i" else None

    def real2(self, x):
        """x op y of two numbers"""
        a, b = x.a
        prec = PREC[x.f]
        if x.f in "+*" and self.choose(("swap", x.at, x.f), 2, x.at):
            a, b = b, a
        both = a.op == b.op == "i2f"
        for p, q in ((a, b), (b, a)):        # f * 2.0 loads f first, 2 * f the 2
            if p.op == "fk" and q.op == "ld" and q.sz == 4 and p.at < q.at:
                self.low.add(id(p))
        ta, _, tya = self.narrowed(x, a, b, prec) or self.ex(a, prec, 0 if both else F(8))
        tb, _, tyb = self.narrowed(x, b, a, prec + 0.5) or self.ex(b, prec + 0.5, F(8))
        return f"{ta} {x.f} {tb}", prec, FLOATS[int(max(8, tya.sz, tyb.sz))]

    def real_test(self, x):
        rel, _ = x.f
        a, b = x.a
        if b.op == "fk" and b.a[0] == 0 and rel in ("==", "!=") and \
                self.choose(("zero", x.at), 2, x.at):
            return self._zero(x, rel, *self._swap(a))
        if self.choose(("side", x.at), 2, x.at):
            rel, a, b = SWAP.get(rel, rel), b, a
        prec = PREC[rel]
        both = a.op == b.op == "i2f"
        ta = (self.narrowed(x, a, b, prec) or self.ex(a, prec, 0 if both else F(8)))[0]
        tb = (self.narrowed(x, b, a, prec) or self.ex(b, prec + 0.5, F(8)))[0]
        return f"{ta} {rel} {tb}", prec, INT

    def narrowed(self, x, a, b, prec):
        """(float)d * f, (float)d - i: TCC loads a plain variable after what is more work, and
        after one of a smaller type, whichever way they are written; not so when it is cast"""
        def plain(y):
            return y.op == "ld" and not isinstance(y.a[0].base, N) and not y.a[0].terms
        if a.sz == 10 and not plain(a) and a.op != "ld" and b.op == "ld" and b.sz < 10 and \
                a.at < b.at and not self.f.opt.casts:        # d / (double)(q * e)
            return None if self.choose(("narrow", x.at), 2, x.at) else (
                f"(double){self.paren(*self.ex(a, 2, F(8))[:2], 14)}", 14, FLOATS[8])
        if not plain(a) or b.op == "fk" or plain(b) and a.sz <= b.sz or self.f.opt.casts or \
                a.at > min(y.at for y in walk(b) if y.at) or \
                self.choose(("narrow", x.at), 2, x.at):
            return None
        sz = int(b.sz) if plain(b) else 4 if a.sz != 4 else 8
        return f"({FNAMES[sz]}){self.ex(a, 14)[0]}", 14, FLOATS[sz]

    def _swap(self, a):
        text, prec, _ = self.ex(a)
        return text, a, prec

    def real_set(self, x, ctx):
        """a number stored; also d op= e, and i op= d with i an integer"""
        lv, v = x.a
        text, prec, t = self.lvalue(lv)
        fp = isfp(lv.sz)
        y = v if fp else v.a[0]
        if y.op == "b":
            p, q = y.a
            mine = [self.is_place(z, lv, fp) for z in (p, q)]
            other = q if mine[0] else p if mine[1] and y.f in "+*" else None
            if other is not None:
                last = (p if mine[0] else q).at == y.at          # the place was read last
                if other.op == "fk" and other.at < y.at and lv.sz == 4 and last:
                    self.low.add(id(other))
                here = isinstance(lv.base, N) or bool(lv.terms) or not fp
                wait = self.f.settled(x.at) if not here else 0
                if last and other.op == "ld" and other.sz > lv.sz and other.at < y.at:
                    wait = 1                 # f = (float)d * f
                if self.choose(("op=", x.at), 2, x.at) == (
                        1 if fp and wait > 0 else 0 if last or here or wait < 0 else 1):
                    if other.op == "fk" and other.a[0] == 1 and y.f in "+-" and fp:
                        return (f"{self.paren(text, prec, 15)}{y.f * 2}" if ctx == -1 else
                                f"{y.f * 2}{self.paren(text, prec, 14)}"), 14, t
                    asis = 0 if other.op == "i2f" and not fp else F(8)
                    if last and other.sz == 10 and fp and lv.sz < 10 and other.op != "fk" and \
                            other.at < y.at and self.choose(("narrow", x.at), 2, x.at) == 0:
                        s = self.paren(*self.ex(other, 2, asis)[:2], 14)
                        return f"{text} {y.f}= ({FNAMES[int(lv.sz)]}){s}", 2, t
                    return f"{text} {y.f}= {self.ex(other, 2, asis)[0]}", 2, t
        asis = lv.sz if fp else 0 if y.op == "i2f" else F(8)     # l = (float)i
        return f"{text} = {self.ex(y, 2, asis)[0]}", 2, t

    @staticmethod
    def is_place(z, lv, fp):
        if not fp:
            if z.op != "i2f":
                return False
            z = z.a[0]
            while z.op in ("z", "s"):
                z = z.a[0]
        while z.op == "ref":
            z = N("ld", (z.a[0].a[0],), z.sz, None, z.at)
        return z.op == "ld" and z.sz == lv.sz and lift.same_place(z.a[0], lv)

    def _x_port(self, x, ctx):
        p = x.a[0]
        args = [self.hexa(p) if p.op == "k" else self.ex(p, 2.5, 2)[0]]
        if len(x.a) > 1:
            v = x.a[1]
            args.append(self.hexa(v) if v.op == "k" else
                        self.ex(v, 2.5, 1)[0])
        return f"{self.dos_name(x.f)}({', '.join(args)})", 16, UCHAR

    def _x_mach(self, x, ctx):
        kind, v, text = x.f
        if kind == "int":
            return f"{self.dos_name('geninterrupt')}({self.hexa(K(v))})", 16, VOID
        if kind != "emit":
            return self.dos_name({"cli": "disable", "sti": "enable"}[kind]) + "()", 16, VOID
        self.emits.append(text)
        return "__emit__(" + ", ".join(f"0x{c:02X}" for c in v) + ")", 16, VOID

    def _x_rv(self, x, ctx):
        if x.a[0].op == "port":
            return self._ex(x.a[0], ctx)
        text, prec, t = self._x_call(x.a[0], ctx)
        t = self.scalar(self.retcell(x.a[0], x.sz))
        if t.size() > x.sz and ctx != x.sz:
            nt = T("int", x.sz, t.u)
            return f"{self.cast(nt)}{text}", 14, nt
        return text, prec, t

    def _x_call(self, x, ctx):
        call = x.f
        key = self.fkey(call, x)
        if isinstance(call.target, N):
            fn, p, t = self.ex(call.target, 14)
            fn = f"(*{self.own_call(call.target, fn, p, t)})"
        else:
            fn = self.fname_of(call.target)
        pat = self.params.get(key)
        vals = self.ordered(x)
        if pat is None:                      # no prototype: each value by its own type
            args = [self.ex(v, 2.5, 0)[0] for v in vals]
        else:
            rest = vals[len(pat):] if key in self.loose else []
            args = [self.arg(key, n, v) for n, v in enumerate(self.fit(vals, pat))] + \
                [self.ex(v, 2.5, 0)[0] for v in rest]
        if any(s[0] == "(" for s in args) and self.fine("parens"):
            args = [s if s != t and re.search(r",|[^=!<>]=[^=]", t) else t
                    for s, t in ((s, self.unwrap(s)[0]) for s in args)]
        if key in self.lib and any(fn in w and fn not in self.ob.headers.odd[n] and
                                   fn in self.ob.headers.macros[n]
                                   for n, w in self.ob.headers.words.items()):
            fn = f"({fn})"                   # not the macro
        return f"{fn}({', '.join(args)})", 16, INT

    def own_call(self, x, text, prec, t):
        """a function reached through a struct of the object, called as this function does"""
        c = self.pointer(x)
        if c is None or not c.find().shown and t.k == "ptr":
            return text
        c = c.find()
        fn, r = T("fn", st=c), self.cells.get(("ret", c.key))
        ret = self.scalar(r) if r is not None and r.sz else None
        if t.k == "ptr" and t.to.k == "fn":
            args, to = self.fnargs(fn), t.to.to or INT
            if (not args or args == self.fnargs(t.to)) and (ret is None or (
                    ret.size() == to.size() and (ret.size() > 1 or ret.u == to.u))):
                return text
        t = T("ptr", c.sz, to=fn, far=c.sz == 4)
        return f"{self.cast(t)}{self.paren(text, prec, 14)}"

    def arg(self, key, n, v):
        t = self.ptypes(key)[n]
        if v.op == "arg":
            return self.ex(v, 2.5, v.sz)[0]
        if self.whole_of_is(v) and t.k == "int":
            return self.paren(*self.whole_of(v), 2.5)
        if v.op == "bw":
            v = v.a[0]
        if v.op == "k" and t.k == "int":
            f = self.lib.get(key) if isinstance(key, str) else None
            if f is not None and t.sz == 2 and f.names and f.names[n] == "c" and (
                    31 < v.a[0] < 127 or v.a[0] in (0, 9, 10, 13)) and self.fine("letter", v.at):
                return self.letter(v.a[0])   # strchr(s, '.')
            return self.constant(v, t, ("k", v.at))[0]
        if v.op == "k" and t.k == "ptr" and v.a[0] == 0:         # no prototype by a pointer
            if isinstance(key, str) and self.null(t, v.at):
                return "NULL"
            return "0" if isinstance(key, str) or v.sz == 2 else "0L"
        if v.op == "k" and t.k == "ptr":
            return f"({self.decl(t, '')}){self.number(v.a[0], v.sz)[0]}"
        s, p, ty = self.ex(v, 2.5, t.size())
        if ty.k in ("ptr", "int") and ty.k != t.k:
            return f"{self.cast(t)}{self.again(v, 14)[0]}"
        return s

    def null(self, t, at):
        """is a 0 that meets a pointer to be written NULL?"""
        h = getattr(self.ob, "headers", None)
        if h is None or not h.files or t.sz != (4 if self.far_data else 2) or \
                t.to is not None and t.to.k == "fn" or "stddef.h" in self.barred() or \
                not self.fine("null", at):
            return False
        self.heads.add("NULL")
        return True

    @staticmethod
    def whole_of_is(v):
        while v.op in ("bw", "t"):
            v = v.a[0]
        return v.op == "f2i"

    def ptypes(self, key):
        """the parameter types of a function"""
        got = self.funcs.get(key)
        if got is not None:
            return got
        pat = self.params[key]
        if key == self.f.name:               # the function itself
            mine = [t for _, _, t in self.arglist()]
            if len(mine) == len(pat):
                self.funcs[key] = mine
                return mine
        out = []
        for n, w in enumerate(pat):
            if isfp(w):
                out.append(FLOATS[2 * w])
                continue
            ts, byte, u = [], False, False
            for x in self.protos[key]:
                v = self.fit(self.ordered(x), pat)[n]
                if v.op == "bw":
                    byte = True
                    y = v.a[0]
                    m = self.minus1(y)
                    if m is not None:
                        u |= m
                        continue
                    if y.op == "k":
                        u |= y.a[0] > 0x7F
                    elif y.op in ("ld", "ref", "rv", "old"):
                        c = self.pointer(y)
                        if c is not None and c.sz == 1:
                            u |= self.scalar(c).u
                else:
                    ts.append(self.quick(v))
            if byte:
                out.append(UCHAR if u else CHAR)
            elif w == 2:
                if "ptr" in ts or "ptr?" in ts and "int" not in ts:
                    out.append(self.passed(key, n, pat) or T("ptr", 4, to=VOID, far=True))
                else:
                    c = self.choose(("arg4", key, n), 2, self.protos[key][0].at)
                    out.append([LONG, T("ptr", 4, to=VOID, far=True)][c])
            else:
                out.append((self.passed(key, n, pat) or T("ptr", 2, to=VOID))
                           if "ptr" in ts else INT)
            t = (getattr(self.ob, "agreed", None) or {}).get(
                ("p", key, sum(int(p) for p in pat[:n]))) if isinstance(key, str) else None
            if t is not None and out[-1].k != "fp" and t.size() == out[-1].size() and not (
                    out[-1].k == "ptr" and (t.k == "int" and w == 1 and self.far_data or
                                            guessed(t) and (out[-1].to.k != "void" or any(
                                                self.of_code(x, pat, n)
                                                for x in self.protos[key])))) and \
                    self.fine(("agree", "a", key), n):
                out[-1] = t
        self.funcs[key] = out
        return out

    def of_code(self, x, pat, n):
        """is the address of a function given for parameter n?"""
        v = self.fit(self.ordered(x), pat)[n]
        while v.op == "fa":
            v = v.a[1]
        b = v.a[0].base if v.op == "lea" else None
        return isinstance(b, tuple) and b[0] == "g" and self.ob.kind(b[1]) == "code"

    def passed(self, key, n, pat):
        """the type of the pointers that all the calls give for parameter n, if it is one"""
        if not isinstance(key, str) or not self.fine(("proto", key, n), self.protos[key][0].at):
            return None
        got = {}
        self.funcs[key] = [T("ptr", 2 * w, to=VOID, far=w == 2) if w in (1, 2) and not isfp(w)
                           else FLOATS[int(2 * w)] for w in pat]             # f(f(x))
        for x in self.protos[key]:
            v = self.fit(self.ordered(x), pat)[n]
            if v.op == "k" and v.a[0] == 0:
                continue
            old, k = (self.inline, self.done), len(self.unknown)
            _, _, t = self.ex(v, 2.5)
            self.inline, self.done = old
            del self.unknown[k:]
            if t.k != "ptr" or t.to is None or t.to.k in ("fn", "void") or t.size() != 2 * pat[n]:
                return None
            got[self.decl(t, "")] = t
        return next(iter(got.values())) if len(got) == 1 else None

    def quick(self, v):
        """'ptr', 'int' or 'ptr?' of an argument"""
        if v.op in ("fa", "pa", "lea"):
            return "ptr"
        if v.op in ("ld", "ref", "rv", "old", "="):
            c = self.pointer(v)
            if c is not None and (c.sz == 4 or c.sz == 2 and v.sz == 2):
                return "ptr" if self.scalar(c).k == "ptr" else "int"
        if v.op == "?":
            return self.quick(v.a[1])
        if v.op == "k":
            return "ptr?" if v.a[0] == 0 else "int"
        if v.op == "b" and v.f == "-" and v.sz == 2 and not self.far_data and \
                v.a[1].op != "k":
            p, q = (self.quick(y) for y in v.a)
            return "ptr" if p == "ptr" and q != "ptr" else "int"
        if v.op == "b" and v.f not in ("+", "-"):        # (unsigned)p & 7: no other operator takes
            return "int"                                 # a pointer (exprpars.c:1125, :504-515)
        if v.op == "b" and v.sz == 2 and not self.far_data:
            return "ptr" if any(self.quick(y) == "ptr" for y in v.a) else "int"
        return "int"

    def fname_of(self, sym):
        name = self.cname(sym)
        self.names[name if name else sym] = (sym, 0)
        self.takes[sym] = name
        return name

    def _x_lea(self, x, ctx):
        lv = x.a[0]
        return self.addr(lv, self.far_data)

    def _x_fa(self, x, ctx):
        seg, off = x.a
        if off.op == "lea" and seg.f in ("ds", "ss") or off.op == "lea" and \
                isinstance(seg.f, tuple):
            lv = off.a[0]
            neg = [x for c, x in lv.terms if c == 1 and x.op == "n" and x.f == "sub"]
            if neg and len(neg) < len(lv.terms) and self.far_data:           # t + n - k
                rest = tuple(q for q in lv.terms if q[1] not in neg)
                text, prec, t = self.addr(LV(lv.base, rest, lv.off, lv.sz), True)
                if t.k == "ptr" and t.to is not None and t.to.size() == 1:
                    return f"{self.paren(text, prec, 12)}{self.taken(neg)}", 12, t
            text, prec, t = self.addr(lv, True)
            if not self.far_data and t.k == "ptr" and off.a[0].base[0] == "g" and \
                    off.a[0].base[1] in self.ob.funcs:
                return text, prec, t
            if not self.far_data:
                nt = T("ptr", 4, to=t.to if t.k == "ptr" else CHAR, far=True)
                if ctx == 4 and t.k == "ptr" and self.fine("near", x.at):
                    return text, prec, nt
                return f"{self.cast(nt)}{self.paren(text, prec, 14)}", 14, nt
            return text, prec, t
        if seg.op == "seg" and seg.f == "cs" and off.op == "lea" and \
                isinstance(off.a[0].base, tuple) and off.a[0].base[0] == "g" and \
                self.far_code and not off.a[0].terms and not off.a[0].off:
            lv = off.a[0]                    # a function of this file, and no prototype before it
            self.unsaid.add(lv.base[1])
            return self.fname_of(lv.base[1]), 16, T("ptr", 4, to=T("fn"), far=True)
        if seg.f in ("ds", "ss"):            # a near pointer made far
            text, prec, t = self.ex(off, 14)
            nt = T("ptr", 4, to=t.to if t.k == "ptr" else CHAR, far=True)
            if t.k != "ptr":
                text = f"({self.decl(T('ptr', 2, to=CHAR), '')}){text}"
            return f"{self.cast(nt)}{text}", 14, nt
        self.unknown.append("a far address")
        return "unknown", 16, LONG

    def addr(self, lv, far):
        """the address of a place"""
        if isinstance(lv.base, tuple) and lv.base[0] == "g" and lv.base[1] in self.ob.funcs and \
                lv.off == 0:
            return self.fname_of(lv.base[1]), 16, T("ptr", 4 if self.far_code else 2,
                                                    to=T("fn"), far=self.far_code)
        if isinstance(lv.base, tuple) and lv.base[0] == "g" and not lv.terms:
            if lv.base in self.fnsyms and lv.off == 0:
                return self.fname_of(lv.base[1]), 16, T(
                    "ptr", 4 if self.far_code else 2, to=T("fn"), far=self.far_code)
            s = self.literal(lv)
            if s is not None:
                return s, 16, self.ptr_to(CHAR, self.far_data)
        if isinstance(lv.base, N):
            text, prec, t = self.through_addr(lv)
            return text, prec, t
        v = self.var_at(lv.base if lv.base[0] == "g" else ("f",), lv.off)
        if v is None:
            self.unknown.append("an address of no variable")
            return "unknown", 16, INT
        a, b, name, sub, t = v
        got = self.address_in(t, name, lv.terms, lv.off - a, self.far_data)
        if name == "_streams" and lv.base[1] in self.lib:
            std = {"_streams": "stdin", "&_streams[1]": "stdout", "&_streams[2]": "stderr",
                   "&_streams[3]": "stdaux", "&_streams[4]": "stdprn"}.get(got[0])
            return (std, 16, got[2]) if std else got
        return got

    def address_in(self, t, name, terms, off, far):
        """&name[...]..., from the type: the largest thing that starts there"""
        got = self.descend_addr(t, name, terms, off)
        if got:
            text, prec, ty = got
            if ty.k == "arr":
                return text, prec, self.ptr_to(ty.to, far)
            m = re.fullmatch(r"(.*)\[([^\[\]]*)\]", text)
            if m and m[2] == "0":
                return m[1], 16, self.ptr_to(ty, far)
            return "&" + self.paren(text, prec, 14), 14, self.ptr_to(ty, far)
        text, _, ty = self.forced(self.address(name, t, far), terms, off, 1, far)
        return re.sub(r"^\*\([^()]*\)", "", text), 14, self.ptr_to(CHAR, far)

    def descend_addr(self, t, text, terms, off):
        """the place at terms and off, whatever its size"""
        prec, terms = 16, list(terms)
        for _ in range(8):
            if not terms and off == 0:
                return text, prec, t
            if t.k == "arr":
                w = max(t.to.size(), 1)
                mine = [x for x in terms if abs(x[0]) >= w and x[0] % w == 0]
                rest = [x for x in terms if not (abs(x[0]) >= w and x[0] % w == 0)]
                k, off = divmod(off, w)
                text = self.sub(text, [(c // w, x) for c, x in mine], k, w)
                t, terms = t.to, rest
            elif t.k == "struct":
                f = None
                for o, name, ft in t.st.fields:
                    if o <= off and (off < o + max(ft.size(), 1) or
                                     ft.k == "arr" and o == t.st.fields[-1][0]):
                        f = o, name, ft
                if f is None:
                    return None
                text, off, t = f"{text}.{f[1]}", off - f[0], f[2]
            else:
                return None
        return None

    def through_addr(self, lv):
        """the address terms and off past a pointer"""
        far = lv.base.sz == 4
        text, prec, t = self.ex(lv.base, 15)
        if t.k != "ptr" or t.to is None or t.to.k in ("fn", "void"):
            text = f"({self.decl(self.ptr_to(CHAR, far), '')}){self.again(lv.base, 14)[0]}"
            prec, t = 14, self.ptr_to(CHAR, far)
        if not lv.terms and lv.off == 0:
            return text, prec, t
        text, prec, t = self.own(lv, text, prec, t)
        self.touched |= {t.to.st.name} if t.to.k == "struct" else set()
        w = max(t.to.size(), 1)
        if all(c % w == 0 for c, _ in lv.terms) and lv.off % w == 0:
            neg = [x for c, x in lv.terms if c == w and x.op == "n" and x.f == "sub"]
            if neg and len(neg) < len(lv.terms) and not lv.off:              # p + n - k
                idx = self.index([(c // w, x) for c, x in lv.terms if x not in neg], 0,
                                 False)
                return f"{self.paren(text, prec, 12)} + {idx}{self.taken(neg)}", 12, t
            if len(lv.terms) == 1 and lv.off and lv.terms[0][0] == w and \
                    lv.terms[0][1].op == "b" and lv.terms[0][1].f in ("+", "-") and \
                    lv.terms[0][1].a[1].op == "k":       # p + (n - 1) + 2: two sums, as in sub
                idx, k = self.index([(1, lv.terms[0][1])], 0, False), lv.off // w
                return f"{self.paren(text, prec, 12)} + ({idx}) " \
                    f"{'-' if k < 0 else '+'} {abs(k)}", 12, t
            first = (len(lv.terms) > 1 or lv.terms and lv.off) and self.summed(lv, w) and \
                all(y.at < lv.base.at for _, x in lv.terms for y in walk(x) if y.at)
            idx = self.index([(c // w, x) for c, x in lv.terms], lv.off // w,
                             None if first else False)
            if len(lv.terms) == 1 and not lv.off and lv.terms[0][0] == w and \
                    lv.terms[0][1].op == "b" and lv.terms[0][1].f in ("+", "-"):
                return f"{self.paren(text, prec, 12)} + ({idx})", 12, t      # p + (n - 1)
            if first:
                return f"{self.paren(text, prec, 12)} + ({idx})", 12, t      # n was loaded first
            if idx.startswith("-") and not (lv.terms and lv.terms[0][1].f == "-"):
                return f"{self.paren(text, prec, 12)} - {idx[1:]}", 12, t
            return f"{self.paren(text, prec, 12)} + {idx}", 12, t
        old, self.via = self.via, far
        got = self.descend_addr(T("arr", to=t.to, n=1), "\1", lv.terms, lv.off) \
            if t.to.k == "struct" else None
        self.via = old
        if got:
            s = got[0].replace("\1[0].", self.paren(text, prec, 15) + "->", 1)
            s = s.replace("\1", self.paren(text, prec, 15), 1)
            if got[2].k == "arr":
                return s, 16, self.ptr_to(got[2].to, far)
            return "&" + s, 14, self.ptr_to(got[2], far)
        s, _, _ = self.forced(f"({self.decl(self.ptr_to(CHAR, far), '')})"
                              f"{self.paren(text, prec, 14)}", lv.terms, lv.off, 1, far)
        return re.sub(r"^\*\([^()]*\)", "", s), 14, self.ptr_to(CHAR, far)

    def summed(self, lv, w):
        """was the index of a pointer to things of w bytes summed first, p + (n + 2)?  Of one
        byte: add ax,[p] to the index's register, where p + f() + 2 has mov bx,[p]; add bx,ax.  Of
        more: 2 is added before n is multiplied, not after the pointer"""
        ins, got, at = self.f.ins, set(), self.f.index.get(lv.base.at)
        for k in range(at, len(ins)) if at is not None else ():
            i = ins[k].ins
            if i.op0_kind != _K.REGISTER or i.op_count != 2 and i.mnemonic != _M.POP:
                break
            r = i.op0_register
            if i.mnemonic == _M.ADD:
                if w == 1 or not lv.off:
                    return r not in got
                i = ins[k + 1].ins if k + 1 < len(ins) else i
                return i.op0_kind != _K.REGISTER or i.op0_register != r or not (
                    i.mnemonic in (_M.INC, _M.DEC) or i.mnemonic in (_M.ADD, _M.SUB) and
                    i.op1_kind not in (_K.REGISTER, _K.MEMORY))
            got.add(r)
        return True

    def taken(self, neg):
        """what is taken from a pointer, one after another"""
        return "".join(f" - {self.ex(x.a[0], 12.5)[0]}" for x in neg)

    def literal(self, lv):
        """the string at an unnamed place of the data that is only ever pointed to"""
        sym = lv.base[1]
        where = self.ob.absolute(sym, lv.off)
        if where is None or lv.off < 0 or lv.off and not sym.startswith("@"):
            return None
        if sym.startswith("@") and (self.ob.variable(*where) or self.leading(*where)):
            return None
        if sym.startswith("@") and (where[1] >= self.ob.pool(where[0]) or
                                    self.ob.listed(*where)):
            return self.quoted(self.ob.obj.segments[where[0]][
                where[1]:self.ob.piece(*where) - 1])
        if where[1] < self.ob.floor(where[0]):
            return None
        if sym.startswith("@"):
            v = self.var_at(lv.base, lv.off)
            if v is None or v[0] != lv.off or any(s or z for s, _, z, _ in v[3].accs):
                return None
        seg, at = where
        data = self.ob.obj.segments.get(seg)
        if data is None:
            return None
        e = data.find(b"\0", at)
        raw = bytes(data[at:e]) if e >= 0 else b""
        if not sym.startswith("@") or any(data[e + 1:self.ob.after(seg, at)]):
            return None
        if any(f.off < e and f.off + f.size > at for f in self.ob.obj.fixups[seg]):
            return None
        if not raw and not self.shared(seg, at) or not (
                all(32 <= c < 127 or c in (9, 10, 13) or c >= 128 for c in raw) or
                len(raw) > 1 and self.strings_from(seg, at) and
                not any(at < o <= e for o in self.ob.refs(seg))):     # an int, and a text after it
            return None
        self.used.pop((lv.base, v[2]), None)
        return self.quoted(raw)

    def strings_from(self, seg, at):
        """could all that the object points to from seg:at on be strings, whatever their letters?
        Two bytes or more, or a letter, and a NUL, one after another to the segment's end.  A static
        array with the same bytes is the same object, and so is a long of three: a number of one
        byte, which an int can be as well, is left as it was"""
        data, refs = self.ob.obj.segments[seg], self.ob.refs(seg)
        while at < len(data) and at < self.ob.pool(seg):
            e = data.find(b"\0", at)
            read = e - at == 1 and refs.get(at) == ["r"]         # "-"[0]
            if e <= at or e - at == 1 and not 32 <= data[at] < 127 or self.ob.variable(seg, at) or \
                    not (read or self.ob.given(refs.get(at, ()))):
                return False
            at = e + 1
        return True

    def lettered(self, lv):
        """the string of one letter that is only read: "-"[0].  A variable of one char would have
        no NUL after it"""
        seg = lv.base[1][1:]
        data, refs = self.ob.obj.segments.get(seg, b""), self.ob.refs(seg)
        at, end = lv.off, lv.off + 2
        if self.ob.opt.align and end != len(data) or "BSS" in seg or \
                not self.ob.floor(seg) <= at <= len(data) - 2 or data[at + 1] or \
                not 32 <= data[at] < 127 or refs.get(at) != ["r"] or at + 1 in refs or \
                end < len(data) and end not in refs or not self.strings_from(seg, end):
            return None
        return self.quoted(data[at:at + 1])

    def leading(self, seg, at):
        """is the text at seg:at a variable?  They come before the strings: how many of the
        function's texts are variables is a choice, none at first, up to the last that the
        object leaves in doubt"""
        if seg not in self.doubts:
            refs = self.ob.refs(seg)
            texts = sorted({
                v[0][2] for x in self.f.ins for _, _, kind, v in x.parts if kind == "fix" and
                v[1] != "s" and v[0][0] in "SG" and v[0][1] == seg and
                self.ob.given(refs.get(v[0][2], ())) and not self.ob.variable(seg, v[0][2]) and
                not self.ob.listed(seg, v[0][2])})
            last = max((o for o in texts if o < self.ob.pool(seg) or self.shared(seg, o)),
                       default=-1)
            self.doubts[seg] = [o for o in texts if o <= last]
        doubts = self.doubts[seg]
        return at in doubts and \
            doubts.index(at) < self.choose(("string", seg), len(doubts) + 1)

    def shared(self, seg, at):
        """under -d, does the text at seg:at run through another place that is pointed to, or
        is it in the text of another?  One string can be the end of another"""
        if "-d" not in self.ob.opt.list:
            return False
        data = self.ob.obj.segments.get(seg, b"")
        e = data.find(b"\0", at)
        return any(at < o <= e or
                   o != at and data[at:e + 1] in data[o:data.find(b"\0", o) + 1]
                   for o, how in self.ob.refs(seg).items() if self.ob.given(how))

    @staticmethod
    def quoted(raw):
        """bytes as a string of C"""
        out = ""
        for c in raw:
            ch = chr(c)
            out += {'"': '\\"', "\\": "\\\\", "\n": "\\n", "\r": "\\r", "\t": "\\t"}.get(ch) or \
                (ch if 31 < c < 127 else f"\\{c:03o}")
        return f'"{out}"'

    def _x_seg(self, x, ctx):
        if x.f in ("ds", "ss", "cs", "es"):
            return "_" + x.f.upper(), 16, UINT
        self.unknown.append("a segment")
        return "unknown", 16, INT

    def _x_pa(self, x, ctx):
        p, y = x.a
        terms, off = (), 0
        if y.op == "b" and y.f in "+-" and p.op == "ld" and \
                0 < max(z.at for z in walk(y)) < p.at:       # r + (i - 1): the index was first
            tp, pp, t = self.ex(p, 12)
            if t.k == "ptr" and t.size() == 4 and t.to is not None and t.to.size() == 1:
                return f"{self.paren(tp, pp, 12)} + ({self.ex(y)[0]})", 12, t
        while True:
            b, t, c = self.f.lifter.lin(y)
            if b is not None:
                self.unknown.append("a far pointer plus an address")
                return "unknown", 16, LONG
            terms, off = t + terms, off + c
            if p.op != "pa":
                break
            p, y = p.a
        if p.op == "fa" and p.a[1].op == "lea":
            lv = p.a[1].a[0]
            return self._x_fa(N("fa", (p.a[0], N("lea", (LV(lv.base, lv.terms + terms,
                                                            lv.off + off, 1),))), 4), ctx)
        return self.through_addr(LV(p, terms, off, 1))

    def is_u(self, t):
        return t.k == "ptr" or t.k == "int" and t.u and t.sz >= 2

    def is_ctype(self, x):
        """_ctype[c + 1] & 2 as isdigit(c), the macro that gives it"""
        y = self.bare_of(x.a[0])
        while y.op in ("z", "s"):
            y = y.a[0]
        name = ISCTYPE.get(x.a[1].a[0]) if x.a[1].op == "k" else None
        if name and y.op == "ld" and y.a[0].base == ("g", "__ctype") and "__ctype" in self.lib and \
                y.a[0].off == 1 and [c for c, _ in y.a[0].terms] == [1] and \
                self.fine("ctype", x.at):
            text, prec, _ = self.ex(y.a[0].terms[0][1])
            return f"{name}({self.unwrap(text, prec)[0]})"
        return None

    def _x_b(self, x, ctx):
        if x.f == "&":
            text = self.is_ctype(x)
            if text:
                return text, 16, INT
        if isfp(x.sz):
            return self.real2(x)
        f = x.f
        a, b = x.a
        op = f[:-1] if f[-1] in "us" else f
        sign = f[-1] if f[-1] in "us" else ""
        prec = PREC[op]
        c4 = 4 if x.sz == 4 else 1 if x.sz == ctx == 1 and op in ("+", "-", "*", "&", "|", "^") \
            and self.fine("byte", x.at) else 0
        if x.sz == 2 and f in ("/s", ">>s") and b.op == "k":
            old = self.inline, self.done
            d = self.difference(a)           # (p - q) / sizeof *p
            if d and d[2] > 1 and d[2] == (b.a[0] if op == "/" else 1 << b.a[0]):
                return f"{d[0]} - {d[1]}", 12, INT
            self.inline, self.done = old
        if x.sz == 2 and op in "+-":         # a near pointer and an index
            pa = self.trial(self.near_sum, x)
            if pa:
                return pa
        if x.sz == 4 and f in ("-", "/s"):
            pa = self.trial(self.far_minus, x)
            if pa:
                return pa
        if op in ("+", "*", "&", "|", "^") and a.op != "k" and b.op != "k" and \
                self.choose(("swap", x.at, op), 2, x.at):
            a, b = b, a
        if x.sz == 4 and op == "<<" and b.op == "k" and b.a[0] == 16 and a.op in "zs" and \
                self.fine("wide", x.at):
            y = self.long_of(a.a[0])         # the low half of a long, made the high one
            a = y if y is not None and y.op == "ld" else a
        if x.sz == 4:                        # arithmetic is on longs, not on far pointers
            self.shifted |= {id(y) for y in (a, b) if y.op == "j"}
        ta, pa, tya = self.ex(a, prec, c4)
        clear = op in ("&", "|", "^", "<<", ">>") and self.fine("parens")
        if clear and prec != pa < 14:        # (a << 8) | b, (a + b) & c
            ta, pa = f"({ta})", 16
        if b.op == "k" and op not in ("<<", ">>"):
            if op == "-" and b.f == "add" and tya.k == "int" and tya.u and x.sz == 4:
                op, b = "+", K(-b.a[0], x.sz, b.at)          # of an unsigned x - 1 is a sub
            elif op == "-" and b.f == "add" and x.sz == 2 and a.op == "b" and a.f in ("+", "-") and \
                    tya.k == "int" and tya.u and a.a[1].op != "k":
                ta, pa, tya = f"(int){self.paren(ta, pa, 14)}", 14, INT      # n - (unsigned)p - 8
            tb, tyb = self.mask(b, op, tya, ("k", b.at, x.at)) if op in ("&", "|", "^") else \
                self.constant(b, tya, ("k", b.at, x.at))
            pb = 16 if tb[0] != "-" else 14
            if op == "-" and b.f == "sub" and x.sz < 4 and sign != "s" and tb.isdigit() and \
                    tya.k == "int" and not self.is_u(tya) and self.f.subtracts(b.at):
                tb, tyb = tb + "U", UINT     # x - K stays a sub only where it is unsigned, and
                #                              of an int it is x + -K (constfld.c:384-387)
        else:
            count = b.sz == 1 and op in ("<<", ">>") and self.fine("count", x.at)
            tb, pb, tyb = self.ex(b, prec + 0.5, 1 if count else c4)
            if clear and pb < 14:
                tb, pb = f"({tb})", 16
        if x.sz == 4 and op not in ("<<", ">>") and tya.size() != 4 and tyb.size() != 4:
            ta = f"(long){self.paren(ta, pa, 14)}"
            tya, pa = LONG, 14
        elif x.sz == 4 and op in ("<<", ">>") and tya.size() != 4:
            ta = f"(long){self.paren(ta, pa, 14)}"
            tya, pa = LONG, 14
        ua, ub = (self.is_u(t) and (x.sz != 4 or t.size() == 4) for t in (tya, tyb))
        u = ua or op not in ("<<", ">>") and ub          # unsigned + long is a long
        if x.sz == 1 and op == ">>":
            u = u or tya.k == "int" and tya.u
        if sign == "u" and not u and x.sz >= 2:
            ty = ULONG if x.sz == 4 else UINT
            ta, tya, u = f"({NAMES[ty.sz, True]}){self.paren(ta, pa, 14)}", ty, True
        elif sign == "s" and u and x.sz >= 2:
            ty = LONG if x.sz == 4 else INT
            if self.is_u(tya):
                ta = f"({NAMES[ty.sz, False]}){self.paren(ta, pa, 14)}"
            if op != ">>" and self.is_u(tyb) and b.op != "k":
                tb = f"({NAMES[ty.sz, False]}){self.paren(tb, pb, 14)}"
            u = False
        nm = NAMES[4 if x.sz == 4 else 2, True]
        if tya.k == "ptr" and (x.sz == 4 or op not in "+-"):
            ta = f"({nm}){self.paren(ta, pa, 14)}"
        if tyb.k == "ptr" and (op not in "+-" or tya.k == "ptr" or op == "-"):
            tb = f"({nm}){self.paren(tb, pb, 14)}"       # no C for it on pointers
            if tya.k == "ptr" and op == "-":
                ta = f"({nm}){self.paren(ta, pa, 14)}"
            elif tya.k == "ptr" and x.sz == 2:   # p + (unsigned)q is still a pointer
                if not self.strides(tya):
                    return f"{ta} {op} {tb}", prec, tya
                ta = f"(int){self.paren(ta, pa, 14)}"
        elif x.sz == 2 and op in "+-":
            # p - n of bytes: C would multiply n by the size of what p points to (exprpars.c:
            # 897-902).  (int)(p + i) - n is another sum than p + i - n
            if self.strides(tya) and not self.strides(tyb) and a.op != "ld":
                return f"(int)((char *){self.paren(ta, pa, 14)} {op} " \
                    f"{self.paren(tb, pb, 12.5)})", 14, INT
            if self.strides(tya):
                ta = f"(int){self.paren(ta, pa, 14)}"
            if self.strides(tyb):
                tb = f"(int){self.paren(tb, pb, 14)}"
        t = T("int", 4 if x.sz == 4 else 2, bool(u))
        return f"{ta} {op} {tb}", prec, t

    @staticmethod
    def strides(t):
        """is it a pointer to things of more than one byte?"""
        return t.k == "ptr" and (t.to is None or t.to.k in ("fn", "void") or t.to.size() != 1)

    def trial(self, fn, *args):
        """fn(*args), forgetting what it wrote when it gives None: its text is not used"""
        old = self.inline, self.done
        got = fn(*args)
        if got is None:
            self.inline, self.done = old
        return got

    def again(self, x, want=0, ctx=0):
        """ex(x) once more, in place of the text of the last time"""
        self.inline, self.done = self.first.get(id(x), (self.inline, self.done))
        return self.ex(x, want, ctx)

    def difference(self, x):
        """p - q of two pointers -> (text of each, their element's size), or None"""
        if x.op != "b" or x.f != "-" or x.sz != 2 or x.a[1].op == "k":
            return None
        p, q = self.ex(x.a[0], 12), self.ex(x.a[1], 12.5)
        if p[2].k != "ptr" or q[2].k != "ptr":
            return None
        n = [max(t.to.size(), 1) if t.to else 1 for t in (p[2], q[2])]
        return p[0], q[0], n[0] if n[0] == n[1] else 0

    def farptr(self, y):
        """(text, precedence, type) of the far pointer whose offset y is, or None"""
        while y.op == "old":
            y = y.a[1]
        if y.op == "lo":
            y = y.a[0]
        elif y.op == "?" and y.sz == 2 and all(
                z.op == "ld" and z.sz == 2 and not lift._isreg(z.a[0]) for z in y.a[1:]):
            y = N("?", (y.a[0],) + tuple(N("ld", (z.a[0].moved(0, 4),), 4, None, z.at)
                                         for z in y.a[1:]), 4, None, y.at)
        elif y.op == "ld" and y.sz == 2 and not lift._isreg(y.a[0]):
            y = N("ld", (y.a[0].moved(0, 4),), 4, None, y.at)
        elif y.op == "b" and y.f in ("+", "-") and self.summands(y)[0]:      # p + i + 5 - q
            got, terms, off = self.summands(y)
            for p in got:
                lv = LV(N("ld", (p.a[0].moved(0, 4),), 4, None, p.at),
                        tuple(t for t in terms if t[1] is not p), off, 1)
                if self.held(p.a[0].moved(0, 4)):
                    break
            else:
                return None
            y = N("lea", (lv,), 4, None, y.at)
        elif y.op != "lea" and not (y.op == "b" and y.f == "+"):
            return None
        text, p, t = self.ex(y)
        if t.k != "ptr" or t.size() != 4 or t.to is None or "(*(" in text or "((" in text:
            return None
        return text, p, t

    def far_diff(self, x):
        """p - q of far pointers, a long of the difference of their offsets -> (text of each,
        element's size) or None"""
        if x.op != "b" or x.f != "-" or x.sz != 4 or any(y.op != "z" or y.a[0].sz != 2 or
                                                         y.a[0].op == "k" for y in x.a):
            return None
        p, q = self.farptr(x.a[0].a[0]), self.farptr(x.a[1].a[0])
        if p is None or q is None:
            return None
        n = [max(t.to.size(), 1) for t in (p[2], q[2])]
        return self.paren(p[0], p[1], 12), self.paren(q[0], q[1], 12.5), \
            n[0] if n[0] == n[1] else 0

    def far_minus(self, x):
        n = 1
        if x.f == "/s" and x.a[1].op == "k":
            x, n = x.a[0], x.a[1].a[0]
        d = self.far_diff(x)
        if d is None or n != 1 and d[2] != n:
            return None
        if d[2] != n:
            c = self.cast(self.ptr_to(CHAR, True))
            return f"{c}({d[0]}) - {c}({d[1]})", 12, LONG
        return f"{d[0]} - {d[1]}", 12, LONG

    def far_order(self, x):
        """p < q of far pointers, which compares their offsets"""
        p = self.farptr(x.a[0])
        q = self.farptr(x.a[1]) if p is not None else None
        if q is None:
            return None
        prec = PREC[x.f[0]]
        return f"{self.paren(p[0], p[1], prec)} {x.f[0]} {self.paren(q[0], q[1], prec + 0.5)}", \
            prec, INT

    def near_sum(self, x):
        """p + i * n on a near pointer -> its address form, or None"""
        if x.f == "-" and x.a[1].op != "k":
            d = self.difference(x)
            if d and d[2] == 1:
                return f"{d[0]} - {d[1]}", 12, INT
            if d:
                p, q = self.again(x.a[0], 14)[0], self.ex(x.a[1], 14)[0]
                return f"(char *){p} - (char *){q}", 12, INT
            return None
        if self.far_data:
            return None
        if self.ahead(x) and self.quick(x.a[0]) != "ptr":
            return None
        base, terms, off = self.f.lifter.lin(x)
        if base is not None:
            if isinstance(base, tuple) and base[0] in ("g", "f"):
                return self.addr(LV(base, terms, off, 1), False)
            return None
        ptr = [k for k, (c, t) in enumerate(terms) if c == 1 and self.quick(t) == "ptr"]
        if len(ptr) != 1:
            return None
        k = ptr[0]
        if terms[k][1] is x:
            return None
        return self.through_addr(LV(terms[k][1], terms[:k] + terms[k + 1:], off, 1))

    def _x_n(self, x, ctx):
        if isfp(x.sz):
            t, p, ty = self.ex(x.a[0], 14, 0)
            return f"-({t})" if t[0] == "-" else f"-{t}", 14, ty
        t, p, ty = self.ex(x.a[0], 14, 4 if x.sz == 4 else
                           1 if x.sz == ctx == 1 and self.fine("byte", x.at) else 0)
        if ty.k == "ptr":
            ty = T("int", 4 if x.sz == 4 else 2)
            t, p = f"({NAMES[ty.sz, False]}){self.paren(t, p, 14)}", 14
        if t.startswith("-") and x.f != "~":
            t = f"({t})"
        if x.sz == 4 and ty.size() != 4:
            t, p, ty = f"(long){self.paren(t, p, 14)}", 14, LONG
        return f"{'~' if x.f == '~' else '-'}{t}", 14, ty if ty.size() > 1 else INT

    def _x_wide(self, x, ctx):
        y = x.a[0]
        u = x.op == "z"
        if y.sz == 1:
            text, prec, t = self.ex(y)
            exact = y.op in ("ld", "ref", "rv", "old", "=", "o=", "pre") and t.k == "int" and \
                t.sz == 1 and t.u == u
            if exact or y.op == "k":
                if x.sz == 4 and ctx != 4:
                    return f"(long){self.paren(text, prec, 14)}", 14, LONG
                return text, prec, INT
            ty = T("int", 1, u)
            return f"({NAMES[1, u]}){self.paren(text, prec, 14)}", 14, INT
        text, prec, t = self.ex(y)
        if y.op == "k":
            text, t = self.number(y.a[0], 2, UINT if u else INT, y.at)
        if t.k == "int" and u and y.op == "z" and self.fine("cast", y.at):
            if ctx == 4:                     # an unsigned char: it has no sign to lose
                return text, prec, t
            return f"(long){self.paren(text, prec, 14)}", 14, LONG
        if t.k == "int" and t.u != u or t.k == "ptr":
            if text.startswith("(int)") and y.op == "ld" and self.fine("recast", y.at):
                text = text[5:]              # (unsigned)(int)x
            text = f"({NAMES[2, u]}){self.paren(text, prec, 14)}"
            prec, t = 14, T("int", 2, u)
        if ctx == 4:
            return text, prec, t
        return f"({NAMES[4, u]}){self.paren(text, prec, 14)}", 14, T("int", 4, u)

    def _x_low(self, x, ctx):
        """the low part of a wider value"""
        y = x.a[0]
        text, prec, t = self.ex(y)
        if t.k == "ptr" and x.sz == 2 and self.f.lifter.machine:
            self.fp = True
            return f"FP_OFF({text})", 16, UINT
        if ctx == x.sz:
            return text, prec, T("int", x.sz, t.u if t.k == "int" else True)
        u = t.k == "int" and t.u
        ty = T("int", x.sz, u)
        return f"({NAMES[x.sz, u]}){self.paren(text, prec, 14)}", 14, ty

    def _x_hi(self, x, ctx):
        y = x.a[0]
        text, prec, t = self.ex(y, 11)
        if t.k == "ptr" and self.f.lifter.machine:
            self.fp = True
            return f"FP_SEG({self.again(y)[0]})", 16, UINT
        if t.k == "ptr":
            text = f"(unsigned long){self.again(y, 14)[0]}"
        elif y.op == "b" and y.f in ("*", "+", "-", "&", "|", "^") and not (t.k == "int" and t.u) \
                and self.choose(("hiu", x.at), 2, x.at):
            a, b = y.a                       # a long's high half as an int is followed by cwd
            ta = self.again(a, 14)[0].replace("(unsigned long)", "", 1)
            text = f"(unsigned long){ta} {y.f} {self.ex(b, 14)[0]}"
        return f"(int)({text} >> 16)", 14, INT

    def _x_h8(self, x, ctx):
        text, prec, t = self.ex(x.a[0], 11)
        return f"{text} >> 8", 11, INT

    def _x_bw(self, x, ctx):
        return self._ex(x.a[0], ctx or 1)

    def added(self, hi, lo):
        """was lo's sum made on the far pointer, ((struct s far *)MK_FP(hi, p))->a, not on the
        offset, MK_FP(hi, p + 8)?  TCC then loads the segment first, but pushes it last"""
        a, b = hi.at, min((y.at for y in walk(lo) if y.at), default=0)
        return bool(a and b) and (a < b) != self.f.pushed(a)

    def _x_j(self, x, ctx):
        """a far pointer made of a segment and an offset"""
        hi, lo = x.a
        if any(y.op in ("x", "in") for y in x.a):
            self.unknown.append("two halves of different values")
            return "unknown", 16, LONG
        if lo.op == "b" and lo.f == "|" and lo.a[0].op == "k" and lo.a[0].a[0] == 0:
            lo = lo.a[1]                     # xor bx,bx; or bx,ax: the shifted half's zeros
        if hi.op == lo.op == "b" and hi.f == lo.f == "|" and \
                self.choose(("mklong", x.at), 2, x.at) == 0:
            return self._ex(lift.whole(x), ctx)
        if hi.op == "lo" and hi.a[0].op in ("b", "n") and lo.op == "k" and lo.a[0] == 0:
            text, prec, t = self.ex(hi.a[0], PREC["<<"], 4)  # all of it was worked out
            if t.k == "int" and t.sz == 4:
                return f"{text} << 16", PREC["<<"], t
            text = self.again(hi.a[0], 14, 4)[0]
            return f"(long){text} << 16", PREC["<<"], LONG
        if lo.op == "k" and lo.a[0] == 0 and hi.at in self.f.lifter.cwds:
            # i made long for the shift, and the shift only moves the word: the cwd stays
            return f"(long){self.again(hi, 14, 2)[0]} << 16", PREC["<<"], LONG
        if id(x) not in self.shifted and self.choose(("mkfp",), 2) == 0:
            self.mk_fp = True
            if lo.op == "b" and lo.f in ("+", "-") and lo.sz == 2 and \
                    self.choose(("mkadd", x.at), 2, x.at) == (0 if self.added(hi, lo) else 1):
                y, z = lo.a
                zt = self.number(z.a[0], 2, INT, z.at)[0] if z.op == "k" else self.ex(z, 12.5)[0]
                return f"(char far *)MK_FP({self.ex(hi, 3)[0]}, {self.ex(y, 3)[0]}) " \
                    f"{lo.f} {zt}", 12, T("ptr", 4, to=CHAR, far=True)
            return f"MK_FP({self.ex(hi, 3)[0]}, {self.ex(lo, 3)[0]})", 16, \
                T("ptr", 4, to=VOID, far=True)
        text = f"(unsigned long){self.ex(hi, 14)[0]} << 16"
        if lo.op == "k" and lo.a[0] == 0:
            return text, PREC["<<"], ULONG
        if lo.op == "k":
            return f"{text} | {self.number(lo.a[0], 2, UINT, lo.at)[0]}", 6, LONG
        s, p, t = self.ex(lo, 6)
        if t.k != "int" or not t.u:
            s = f"(unsigned){self.again(lo, 14)[0]}"
        return f"{text} | {s}", 6, LONG

    def buffered(self, c, a, b, at):
        """--f->level >= 0 ? *f->curp++ : _fgetc(f) as getc(f), and what is putc(c, f): the macros
        of STDIO.H that give it"""
        def stream(v):
            while v.op in ("rv", "z", "s", "bw", "t", "lo"):
                v = v.a[0]
            return v if v.op == "call" and v.f.target in ("__fgetc", "__fputc") and \
                v.f.target in self.lib else None
        call = stream(b) or stream(a)
        if call is None or c.op != "c" or c.a[1].op != "k" or c.a[1].a[0] or \
                c.a[0].op not in ("=", "pre", "o=") or getattr(self.choose, "plain", None) is None:
            return None
        lv = c.a[0].a[0]
        key, name = call.f.target, "getc" if call.f.target == "__fgetc" else "putc"
        if (c.f[0] == (">=" if name == "getc" else "<")) != (stream(b) is call) or lv.sz != 2 or \
                not self.lvalue(lv)[0].endswith(("->level", ".level")) or \
                not self.fine("getc", at):
            return None
        return f"{name}(" + ", ".join(
            self.unwrap(self.arg(key, n, v))[0]
            for n, v in enumerate(self.fit(self.ordered(call), self.params[key]))) + ")"

    def _x_cond(self, x, ctx):
        text = self.trial(self.buffered, *x.a, x.at)
        if text:
            return text, 16, INT
        c, a, b = x.a
        if x.sz < 4 and a.op == "k" and b.op == "k" and {a.a[0], b.a[0]} == {0, 1}:
            c0 = c
            # what TCC writes for c >= d has the 1 first, and is a word
            asis = a.a[0] == 0 or a.sz == b.sz == 1 and not self.word_arms(a, b)
            if b.a[0]:
                c = lift.negate(c)
            if c.op == "c" and c.f[0] == "==" and c.a[1].op == "k" and c.a[1].a[0] == 0 and \
                    c.sz <= 2 and self.choose(("not", x.at), 2, x.at) == 0:
                return f"{self.ex(c0, 3.5)[0]} ? {a.a[0]} : {b.a[0]}", 3, INT    # !x has no jump
            if self.choose(("bool", x.at), 2, x.at) == asis:
                if id(x) not in self.commas:
                    return self.truth(c)
                s, (t, p, _) = self.commas[id(x)], self.truth(c)
                if s is None:
                    return f"{self.paren(t, p, 9)} != 0", 9, INT
                return f"{self.ex(s, 2, -1)[0]}, {t}", 1, INT
            if a.a[0] == 0:
                return f"{self.ex(c0, 3.5)[0]} ? 0 : 1", 3, INT
            return f"{self.ex(c, 3.5)[0]} ? 1 : 0", 3, INT
        if ctx == -1:                        # a statement: c ? x++ : (y = 0);
            tc, ta, tb = self.ex(c, 3.5)[0], self.ex(a, 3.5, -1)[0], self.ex(b, 3, -1)[0]
            return f"{tc} ? {ta} : {tb}", 3, INT
        tc, _, _ = self.ex(c, 3.5)
        ta, _, ty = self.ex(a, 3.5, ctx or a.sz)
        tb, _, tyb = self.ex(b, 3, ctx or b.sz)
        if a.op == "k" and tyb.k == "ptr" and a.a[0] == 0:
            ta, ty = "0", tyb
        if b.op == "k" and ty.k == "ptr" and b.a[0] == 0:
            tb = "0"
        if a.sz == b.sz >= 2 and {ty.k, tyb.k} == {"int", "ptr"} and "k" not in (a.op, b.op):
            if ty.k == "int":                # c ? f() : "text", f without a type of its own
                ta, ty = f"{self.cast(tyb)}{self.again(a, 14)[0]}", tyb
            else:
                tb = f"{self.cast(ty)}{self.again(b, 14)[0]}"
        if x.sz == 4 and a.op in ("z", "s") and b.op in ("z", "s") and \
                4 not in (ty.size(), tyb.size()):            # each arm made long: else TCC does
            ta, ty = f"(long){self.again(a, 14, 4)[0]}", LONG            # it once, after them
        return f"{tc} ? {ta} : {tb}", 3, ty if a.op != "k" else tyb

    def word_test(self, s):
        """the value 0 or 1 that the if s tests as a word, or None: mov ax,1; xor ax,ax; or ax,ax.
        A test of a && b only jumps.  It is made a word where a value is wanted (cgexpr.c:540-552):
        by a comma, if (x = v, a && b), or by what compares it, (a && b) != 0"""
        c = s.x if s is not None and s.kind == "if" else None
        if not isinstance(c, N) or c.op != "c" or c.f[0] not in ("==", "!=") or \
                c.a[1].op != "k" or c.a[1].a[0] or c.a[0].op != "?" or c.a[0].sz >= 4:
            return None
        _, a, b = c.a[0].a
        return c.a[0] if a.op == b.op == "k" and {a.a[0], b.a[0]} == {0, 1} and \
            self.word_arms(a, b) else None

    def word_arms(self, a, b):
        """are the 1 and the 0 loaded as words, mov ax,1 and xor ax,ax, though a byte is
        used?  The value of a comparison is an int, cond ? 1 : 0 made by TCC (cgexpr.c:547),
        and is narrowed after it; the arms of a ?: that is written are made chars first"""
        f = self.f
        one = a if a.a[0] else b
        k = f.index.get(one.at)
        return k is not None and f.ins[k].raw[:1] == b"\xb8"

    def truth(self, c):
        """a test whose value, 0 or 1, is what is wanted"""
        if c.op == "c" and c.f[0] == "!=" and c.a[1].op == "k" and c.a[1].a[0] == 0:
            return f"{self.ex(c.a[0], 9)[0]} != 0", 9, INT
        return self._ex(c)

    def _x_nil(self, x, ctx):
        return f"{self.ex(x.a[0], 2, -1)[0]}, (void)0", 1, VOID

    def _x_logic(self, x, ctx):
        p = PREC[x.op]
        if x.op == "||" and lift.widened(x) == {"!="}:       # a || c with c made an int, which
            # only a ! on it does (RULES.md, R-116): !(!a && !c)
            return f"!({self.ex(lift.negate(x), 0)[0]})", 14, INT
        clear = 5.5 if x.op == "||" and self.fine("parens") else 0           # (a && b) || c
        return f" {x.op} ".join(self.ex(y, max(p + 0.5, clear * (y.op == "&&")))[0]
                                for y in x.a), p, INT

    def _x_not(self, x, ctx):
        return "!" + self.ex(x.a[0], 14)[0], 14, INT

    def _x_cmp(self, x, ctx):
        if isfp(x.sz):
            return self.real_test(x)
        rel, sign = x.f
        a, b = x.a
        if a.op == b.op == "k" and rel in ("==", "!="):      # the 1 of 1 || x (Lifter._never)
            return str(int((a.a[0] == b.a[0]) == (rel == "=="))), 16, INT
        if b.op == "ld" and lift._isreg(b.a[0]) and a.op not in ("ld", "k") and \
                rel in SWAP and self.choose(("side", x.at), 2, x.at) == 0:
            rel, a, b = SWAP[rel], b, a      # cmp ax,si; ja: si < ...
        prec = PREC[rel]
        if self.far_data and sign == "u" and x.sz == 2 and b.op != "k":
            got = self.trial(self.far_order, N("c", (a, b), 2, (rel, sign), x.at))
            if got:
                return got
        both = a.op == b.op and a.op in ("z", "s")           # two words compared as longs
        ta, pa, tya = self.ex(a, prec, 4 * (not both) if x.sz == 4 else
                              x.sz if a.op == "t" else 0)
        if b.op == "k":
            if b.a[0] == 0 and rel in ("==", "!=") and a.op not in ("=", "k"):
                if tya.k == "ptr" or self.choose(("zero", x.at), 2, x.at) == 0:
                    return self._zero(x, rel, ta, a, pa)
                if rel == "!=" and x.sz == 2 and a.op in ("z", "s", "bw") and a.a[0].op == "ld":
                    # a char made an int: if (c) and c != 0 look at the byte (RULES.md, R-116)
                    return f"!!{self.paren(ta, pa, 14)}", 14, INT
            if tya.k == "ptr" and b.a[0] == 0:
                return f"{ta} {rel} {'NULL' if self.null(tya, x.at) else 0}", prec, INT
            hint = tya
            if x.sz == 2 and sign == "u" and b.a[0] > 0x7FFF:
                hint = UINT
            if x.sz == 4 and sign:
                hint = ULONG if sign == "u" else LONG
            if x.sz == 4 and a.op in ("z", "s") and tya.k == "int" and tya.size() < 4 and \
                    self.held_by(b.a[0], tya, rel):
                ty = ULONG if sign == "u" else LONG
                ta, pa, tya = f"({NAMES[4, ty.u]}){self.again(a, 14, 4)[0]}", 14, ty
            tb, tyb = self.mask(b, "c", hint, ("k", b.at, x.at)) \
                if self.bare_of(a).op == "b" and self.bare_of(a).f == "&" else \
                self.constant(b, hint, ("k", b.at, x.at))
            pb = 16
        else:
            tb, pb, tyb = self.ex(b, prec + 0.5, 4 if x.sz == 4 else 0)
        if x.sz >= 2 and sign:
            u = self.is_u(tya) or self.is_u(tyb)
            nm = NAMES[x.sz, sign == "u"]
            if sign == "u" and not u:
                ta = f"({nm}){self.paren(ta, pa, 14)}"
            elif sign == "s" and u:
                if self.is_u(tya):
                    ta = f"({nm}){self.paren(ta, pa, 14)}"
                if self.is_u(tyb) and b.op != "k":
                    tb = f"({nm}){self.paren(tb, pb, 14)}"
        if x.sz == 1 and sign == "u" and not any(t.k == "int" and t.u for t in (tya, tyb)):
            # two chars are compared as chars, and as unsigned ones if one of them is
            ta = f"(unsigned char){self.paren(ta, pa, 14)}"
        return f"{ta} {rel} {tb}", prec, INT

    @staticmethod
    def held_by(v, t, rel):
        """would TCC compare a t with the long v in t's own size (exprpars.c:1394-1413)?  Then a
        comparison of longs was written with a cast"""
        v = v - (1 << 32) if v >> 31 else v
        lo, hi = (0, (1 << 8 * t.sz) - 1) if t.u else (-1 << 8 * t.sz - 1, (1 << 8 * t.sz - 1) - 1)
        return lo <= v <= hi and not (rel == ">=" and v == lo or rel == "<=" and v == hi)

    def _zero(self, x, rel, ta, a, pa):
        """x == 0 as !x, x != 0 as x"""
        if rel == "!=":
            if pa == 16 and self.fine("parens"):
                ta, pa = self.unwrap(ta, pa)
            return ta, pa, INT
        return "!" + self.paren(ta, pa, 14), 14, INT

    def _x_assign(self, x, ctx):
        lv, v = x.a
        if isfp(lv.sz) or self.whole_of_is(v):
            return self.real_set(x if v.op not in ("bw", "t") else N(
                "=", (lv, self.bare_of(v)), x.sz, x.f, x.at), ctx)
        text, prec, t = self.lvalue(lv)
        if x.f == "copy" or lv.sz not in (1, 2, 4):
            q, qp, qt = self.ex(v, 2)
            if t.k != "struct" or qt.k != "struct" or t.st is not qt.st or t.st.size != lv.sz:
                blob = self.blob(lv.sz)
                c, d = (self.cast(self.ptr_to(blob, y.base.sz == 4 if isinstance(y.base, N)
                                              else self.far_data))
                        for y in (lv, v.a[0] if v.a and isinstance(v.a[0], LV) else lv))
                text = f"*{c}&{self.paren(text, prec, 14)}"
                q = f"*{d}&{self.paren(q, qp, 14)}"
            return f"{text} = {q}", 2, t
        # x = x op y
        if v.op == "b" and v.sz == lv.sz:
            y, z = v.a
            if v.f == "*" and v.sz == 4 and z.op == "ld" and lift.same_place(z.a[0], lv) and \
                    self.choose(("op=", x.at), 2, x.at) == 0:
                return f"{text} *= {self.ex(y, 2, 4)[0]}", 2, t      # l *= x: l comes second
            hit = y.op == "ld" and lift.same_place(y.a[0], lv)
            f = v.f[:-1] if v.f[-1] in "us" else v.f
            # c += d is done in c's own place, c = c + d in AL and then stored
            apart = lv.sz == 1 and z.op == "ld" and v.at != x.at
            pick = hit and self.choose(("op=", x.at), 2, x.at) == \
                (1 if apart else 0 if lv.sz == 1 or isinstance(lv.base, tuple) and lv.base[0] == "p" or
                 v.at in self.f.lifter.counted else 1)
            if hit and not pick and f in "+-&|^" and lv.sz > 1 and t.k == "int" and not t.u and \
                    z.op != "k" and self.fine("update", x.at):
                old = self.inline, self.done
                ty = self.ex(z, 2, lv.sz)[2]                  # i += u, in a register
                self.inline, self.done = old
                pick = self.is_u(ty) and ty.size() == lv.sz
            pick = pick or hit and ctx != -1 and f in "+-" and z.op == "k" and \
                self.fine("value", x.at)     # --p->level >= 0
            if pick:
                if t.k != "ptr":
                    if z.op == "k":
                        zt = (self.mask(z, f, t, ("k", z.at, x.at)) if f in ("&", "|", "^") else
                              self.constant(z, t, ("k", z.at, x.at)))[0]
                        if zt == "1" and f in "+-":
                            return f"{text}{f}{f}" if ctx == -1 else f"{f}{f}{text}", 14, t
                    else:
                        zt = self.ex(z, 2, lv.sz)[0]
                    return f"{text} {f}= {zt}", 2, t
        if v.op == "k":
            if isinstance(lv.base, tuple) and lv.base[0] == "p":
                r = self.hexa(v)
            elif t.k == "ptr":
                n = v.a[0]
                r = ("NULL" if self.null(t, v.at) else "0") if n == 0 else \
                    f"{self.cast(t)}{self.number(n, v.sz)[0]}"
            else:
                r = self.constant(v, t, ("k", v.at))[0]
        else:
            r, _, ty = self.ex(v, 2, lv.sz)
        return f"{text} = {r}", 2, t

    @staticmethod
    def bare_of(v):
        while v.op in ("bw", "t"):
            v = v.a[0]
        return v

    def _x_update(self, x, ctx):
        lv, v = x.a
        op = x.f[:-1] if x.f[-1] in "us" else x.f
        if op in "+-" and v.op == "k":       # a far pointer steps by its offset
            whole = self.clean4(lv, v.a[0])
            if whole:
                text, prec, t, n = whole
                if n == 1:
                    return (f"{self.paren(text, prec, 15)}{op}{op}" if ctx == -1 else
                            f"{op}{op}{self.paren(text, prec, 14)}"), 14, t
                return f"{text} {op}= {n}", 2, t
        if op in "+-" and v.op == "lo" and self.far_diff(v.a[0]):
            whole = self.clean4(lv, 1)       # p += q - r
            if whole:
                return f"{whole[0]} {op}= {self.ex(v.a[0], 2)[0]}", 2, whole[2]
        text, prec, t = self.lvalue(lv)
        if ctx != -1 and text.startswith("((int *)&") and self.choose(("word", x.at), 2, x.at):
            # if (((unsigned *)&p)[0] -= n): an unsigned is loaded again to be tested, an int leaves
            text, t = "((unsigned *)&" + text[9:], UINT      # the flags (cgexpr.c:118-142)
        if t.k == "ptr" or lv.sz == 2 and t.size() == 4:
            w = max(t.to.size(), 1) if t.k == "ptr" and t.to else 1
            b, terms, off = self.f.lifter.lin(v)
            if b is None and off % w == 0 and all(c % w == 0 for c, _ in terms) and \
                    t.k == "ptr" and op in "+-":
                return f"{text} {op}= " \
                    f"{self.index([(c // w, y) for c, y in terms], off // w)}", 2, t
            if t.k == "int" and v.op == "j":
                self.shifted.add(id(v))
            if t.k == "ptr" and op in "+-":
                cast = self.cast(self.ptr_to(self.ptr_to(CHAR, t.far), self.far_data))
                return f"*{cast}&{text} {op}= {self.ex(v, 2)[0]}", 2, t
        if v.op == "k":
            tk = t if v.sz > 1 or lv.sz == 1 else None
            r = (self.mask(v, op, tk, ("k", v.at)) if op in ("&", "|", "^") else
                 self.constant(v, tk, ("k", v.at)))[0]
            if lv.sz == 4 and op in "+-" and v.a[0] == 1:
                return (f"{text}{op}{op}" if ctx == -1 else f"{op}{op}{text}"), 14, t
        else:
            if v.op == "j":
                self.shifted.add(id(v))
            count = v.sz == 1 and op in ("<<", ">>") and self.fine("count", x.at)
            r, p, ty = self.ex(v, 2, 1 if count else
                               0 if v.op == "lo" and v.a[0].op == "b" else lv.sz)
            if ty.k == "ptr":                # i += p, a number
                p, r = 14, f"({NAMES[lv.sz, False]}){self.paren(r, p, 14)}"
            elif lv.sz in (2, 4) and op in "+-&|^" and not self.is_u(t) and self.is_u(ty) and \
                    t.k == "int" and ty.size() == lv.sz and (lv.sz == 2 or t.size() == 4):
                was = f"({NAMES[lv.sz, True]})"      # i += u adds in a register
                r = r[len(was):] if r.startswith(was) and (p == 14 or re.fullmatch(
                    r"[^ ]+ << \d+", r[len(was):])) else self.paren(r, p, 14)
                p, r = 14, f"({NAMES[lv.sz, False]}){r}"
            if t.k == "ptr" and op not in "+-":              # p |= n: no C has it
                return f"{text} = {self.cast(t)}(({NAMES[lv.sz, True]}){text} {op} " \
                    f"{self.paren(r, p, PREC[op] + 1)})", 2, t
        return f"{text} {op}= {r}", 2, t

    def _x_field(self, x, ctx):
        """a bit-field read, or set"""
        text, prec, t = self.lvalue(x.a[0])
        s, w, _ = x.f
        if t.k != "struct" or not any((s, w, u) in (t.st.bits or ()) for u in "us"):
            self.unknown.append("bit-fields that overlap")
            return "unknown", 16, INT
        text = f"{self.paren(text, prec, 16)}.b_{s}"
        if x.op == "bf":
            return text, 16, INT if x.f[2] else UINT
        v = x.a[1]
        if v.op == "b" and v.f == "-" and v.a[1].op == "k" and v.a[1].f != "add" and \
                v.a[0].op == "bf" and v.a[0].f[:2] == x.f[:2] and \
                lift.same_place(v.a[0].a[0], x.a[0]):
            # x.b -= 2 is x.b = x.b - 2 as it stands, a sub (bitfield.c:36-40); written so,
            # the 2 is made -2 and added (constfld.c)
            return f"{text} -= {self.number(v.a[1].a[0], 2, INT, v.at)[0]}", 2, UINT
        r = self.number(v.a[0], 2, UINT, v.at)[0] if v.op == "k" else self.ex(v, 2)[0]
        return f"{text} = {r}", 2, UINT

    def _x_pre(self, x, ctx):
        whole = self.clean4(x.a[0], x.f)
        sg = "+" if x.f > 0 else "-"
        if whole:
            text, prec, t, n = whole
        else:
            text, prec, t = self.lvalue(x.a[0])
            n = self.step(x, t)
        if x.a[0].sz == 2 and t.size() == 4 and t.k == "int":
            n = None
        if n is None:
            cast = self.cast(self.ptr_to(self.ptr_to(CHAR, t.far) if t.k == "ptr" else INT,
                                         self.far_data))
            if abs(x.f) == 1 and ctx != -1:              # its value is used: the one after it
                return f"{sg}{sg}*{cast}&{text}", 14, t
            return f"(*{cast}&{text}){sg}{sg}" if abs(x.f) == 1 else \
                f"*{cast}&{text} {sg}= {abs(x.f)}", 2, t
        if abs(n) == 1:
            return (f"{self.paren(text, prec, 15)}{sg}{sg}" if ctx == -1 else
                    f"{sg}{sg}{self.paren(text, prec, 14)}"), 14, t
        return f"{text} {sg}= {abs(n)}", 2, t

    def _x_comma(self, x, ctx):
        lst = list(x.a)
        if len(lst) == 2:                    # ++p, *p: *++p
            y = self.embedded(lst[0], shape.S("e", lst[1]), True)
            if y is not None:
                self.subst[id(y)] = lst[0]
                return self.ex(lst[1], 0, ctx)
        parts = [self.ex(y, 2, -1)[0] for y in lst[:-1]]
        t, p, ty = self.ex(lst[-1], 2)
        return ", ".join(parts + [t]), 1, ty

    # ---- statements as C

    def offsets(self, group):
        """the symbols of other files whose offset is one in DGROUP, so data; or is not"""
        fx = self.ob.fixat[self.f.seg]
        return {("g", v[0][1]) for x in self.f.ins for o, _, kind, v in x.parts
                if kind == "fix" and v[1] == "o" and not v[2] and v[0][0] == "E" and
                x.start + o in fx and fx[x.start + o].group == group}

    def code_offsets(self):
        """the symbols whose offset is not in DGROUP: functions, but in the huge model"""
        return set() if self.f.model == "h" else {
            b for b in self.offsets(False) - self.offsets(True) if self.ob.kind(b[1]) != "data"}

    def finds_fnsyms(self):
        """data symbols of other files that are functions: called, or a near offset pushed
        where a data address would be far"""
        self.fnsyms = set()
        for key in self.protos:
            if isinstance(key, str):
                self.fnsyms.add(("g", key))
        fa, data = set(), self.offsets(True)
        for s, x, ys in self.exprs():        # push ds; push offset: data
            if x is s.x:
                for y in ys:
                    if y.op == "call":
                        for p, q in zip(y.a, y.a[1:]):
                            if p.op == "seg" and q.op == "lea":
                                fa.add(id(q))
                                if isinstance(q.a[0].base, tuple):
                                    self.by_segment(p.f, q.a[0].base)
        for s, x, ys in self.exprs():
            if x is s.x:
                for y in ys:
                    if y.op == "fa" and y.a[1].op == "lea":
                        fa.add(id(y.a[1]))
                        lv = y.a[1].a[0]
                        if y.a[0].f == "ds" and isinstance(lv.base, tuple):
                            data.add(lv.base)
                        if isinstance(y.a[0].f, tuple) and not lv.terms and lv.off == 0 and \
                                isinstance(lv.base, tuple) and lv.base[0] == "g" and \
                                self.far_code:
                            self.fnsyms.add(lv.base)
        fx = self.ob.fixat[self.f.seg]       # under -Y a far function's offset says so
        self.fnsyms |= {("g", v[0][1]) for x in self.f.ins for o, _, how, v in x.parts
                        if how == "fix" and v[0][0] == "E" and x.start + o in fx and
                        fx[x.start + o].far}
        self.fnsyms |= {b for b in self.code_offsets() if b not in data and not any(
            z for _, _, z, _ in self.area(b).accs)}
        for s, x, ys in self.exprs() if self.far_data and not self.far_code else ():
            if x is s.x:
                for y in ys:
                    if y.op == "lea" and id(y) not in fa and not y.a[0].terms and \
                            y.a[0].off == 0 and isinstance(y.a[0].base, tuple) and \
                            y.a[0].base[0] == "g" and not y.a[0].base[1].startswith("@"):
                        if y.a[0].base not in data and \
                                not any(z for _, _, z, _ in self.area(y.a[0].base).accs):
                            self.fnsyms.add(y.a[0].base)
        called = {("g", k) for k in self.protos if isinstance(k, str)}
        for b in sorted(self.fnsyms - called):   # what the rest of the object says of it
            kind = self.ob.kind(b[1])
            if b[1].startswith("@") and not self.ob._is_code(b[1][1:]):
                kind = "data"                # a static, reached by its segment
            if kind is None and not self.ob.groups:
                # made from an EXE: nothing tells, and both are tried.  Where data is far, &x comes
                # with its segment, so a near address is first taken for a function's
                first = self.far_data
                kind = ("code", "data")[self.choose(("fn", b[1]), 2, next(
                    x.start for x in self.f.ins for _, _, k, v in x.parts if k == "fix" and
                    v[0][:2] == ("E", b[1]))) ^ (not first)]
            if kind == "data":
                self.fnsyms.discard(b)

    def is_near(self, sym):
        """is a function, of which only the address is used, a near one in a model where they are
        far?  Under -Y its offset has not the kind of a far one's (omfwrite.c:491-496)"""
        fx, st = self.ob.fixat[self.f.seg], self.ob.funcs.get(sym)
        at = self.ob.obj.publics.get(sym)
        return self.ob.marked and self.far_code and any(
            how == "fix" and v[1] == "o" and x.start + o in fx and not fx[x.start + o].far and (
                v[0][:2] == ("E", sym) or v[0][0] == "S" and (v[0][1:] == at or st is not None and
                                                              v[0][1:] == (st.seg, st.start)))
            for x in self.f.ins for o, _, how, v in x.parts)

    def uses(self, x, e):
        return any(y.op == "ref" and y.a[0] is e for y in self.tree(x))

    def scopes(self):
        """{the first statement of a list: the variables declared at its top}: a variable in a
        register that only the code of an inner block leaves free (regvars.c:157) is declared in
        the innermost block that has all its uses"""
        names = {x[3] for x in getattr(getattr(self.f.lifter, "regvars", None), "scoped", ())} - \
            {v[0] for v in self.rinit.values()}
        found = {}
        if not names:
            return {}
        every = self.named(self.body, names)

        def visit(lst):
            for s in lst:
                for sub in self.lists(s):
                    visit(sub)
            got = self.named(lst, names)
            for n in sorted(got):
                if got[n] == every[n] and n not in found and lst:
                    found[n] = lst
        visit(self.body)
        out = {}
        last = ("ds", "ss", "cs", "es", "c", "b", "dx", "dl", "dh", "a", "di", "si")
        found = sorted(found.items())
        # of two that are named as often the later declared one has the first choice (regvars.c:
        # 169), and that is the lowest register free (:208, :222): SI before DI, which a first
        # round gives out alone (codepass.c:130-137), then DX before BX before CX
        found.sort(key=lambda x: next(k for k, r in enumerate(last) if x[0].startswith(r)))
        for n, lst in found:
            out.setdefault(id(lst[0]), []).append(n)
        return out

    def span(self, lst):
        """(the first, the last) address of the values in a list of statements"""
        ats = [y.at for s in self.stmts(lst) for x in [s.x] + (
            list(s.other[0]) if s.kind == "while" and s.other else []) if isinstance(x, N)
            for y in self.tree(x) if y.at]
        return (min(ats), max(ats)) if ats else (0, 0)

    @staticmethod
    def lists(s):
        """the lists of statements inside a statement"""
        if s.kind == "sw":
            return [b for _, b in s.other]
        return [s.body or []] + ([s.other] if s.kind == "if" and s.other else [])

    def named(self, lst, names):
        """how often each of the block's variables is named in a list of statements"""
        n = collections.Counter()
        for s in lst:
            for r, k in self.said(s).items():
                if r in names:
                    n[r] += k
        return n

    def said(self, s):
        """{register variable: how often it is named} in a statement and those inside it, worked
        out once: asked only when nothing changes the trees any more, from scopes() on"""
        got = self.spoken.get(id(s))
        if got is None:
            n = {}
            for x in [s.x] + (list(s.other[0]) if s.kind == "while" and s.other else []):
                for y in self.tree(x) if isinstance(x, N) else ():
                    for lv in y.a if isinstance(y.a, tuple) else ():
                        if isinstance(lv, LV) and isinstance(lv.base, tuple) and \
                                lv.base[0] == "r":
                            n[lv.base[1]] = n.get(lv.base[1], 0) + 1
            for sub in self.lists(s):
                for t in sub:
                    for r, k in self.said(t).items():
                        n[r] = n.get(r, 0) + k
            got = self.spoken[id(s)] = s, n
        return got[1]

    def scoped(self, lst, depth, out, host):
        """a list with variables of its own: the declarations first, if whoever asks puts braces
        around it (host); else a block around the statements that use them, or from there on"""
        mine = self.scopes_.pop(id(lst[0]))
        try:
            self._scoped(mine, lst, depth, out, host)
        finally:
            self.scopes_[id(lst[0])] = mine

    def _scoped(self, mine, lst, depth, out, host):
        pad = "    " * depth
        decl = []
        for n in mine:
            t = self.scalar(self.cells.get(("r", n)) or Cell(("r", n), 1 + (n[1] not in "lh")))
            decl.append(self.decl(t, self.regname(n)) + ";")
        uses = [k for k, s in enumerate(lst) if self.named([s], set(mine))]
        groups = self.beside(mine, lst)
        if len(groups) > 1:                  # one register, two variables: a block for each
            k = 0
            for names, i, j in groups:
                self.block(lst[k:i], depth, out)
                out.append(pad + "{")
                out += [pad + "    " + d for n, d in zip(mine, decl) if n in names]
                self.block(lst[i:j], depth + 1, out)
                out.append(pad + "}")
                k = j
            self.block(lst[k:], depth, out)
            return
        how = self.choose(("scope", mine[0]), 2, lst[0].at or 0)
        inner = [] if how else [n for n in mine if self.crowded(n, lst)]
        said = dict(zip(mine, decl))
        if host and not how or len(inner) == len(mine):
            out += [pad + d for n, d in said.items() if n not in inner]
            self.set_apart(inner, said, lst, depth, out, host)
            return
        i, j = uses[0], len(lst) if how and not host else self.held_on(mine, lst, uses[-1] + 1)
        for k, s in enumerate(lst):          # a block of the frame is inside or outside, whole
            fs = self.framed(s)
            n = next((q for q in range(k, len(lst)) if id(lst[q]) == fs[0]), len(lst) - 1) \
                if fs is not None else k
            if k < j and n >= i:
                i, j = min(i, k), max(j, n + 1)
        self.block(lst[:i], depth, out)
        out.append(pad + "{")
        out += [pad + "    " + d for n, d in said.items() if n not in inner]
        self.set_apart(inner, said, lst[i:j], depth + 1, out, False)
        out.append(pad + "}")
        self.block(lst[j:], depth, out)

    def held_on(self, mine, lst, j):
        """where the block of the variables ends in the list lst, j or further on: SI or DI, which
        the code uses for its own addresses outside the block, is still the variable's where BX
        is saved with a push for want of a register (regalloc.c:664-685, SPILL_REGISTER)"""
        f = self.f
        his = [hi for r, _, hi, n in f.lifter.regvars.scoped
               if n in mine and r in f.lifter.cfg.get("scratch", ())]
        saves = [x.start for x in f.body if x.raw == b"\x53" and x.start < max(his)] if his else []
        for k in range(j, len(lst)) if saves else ():
            lo, hi = self.span(lst[k:k + 1])
            if any(lo <= at <= hi and any(x.raw == b"\x5b" and at < x.start <= hi for x in f.body)
                   for at in saves):
                j = k + 1
        return j

    def set_apart(self, inner, said, lst, depth, out, host):
        """a list where the register of some variables, inner, is taken elsewhere (crowded):
        braces of their own around them, with what said declares"""
        if not inner:
            self.block(lst, depth, out, host)
            return
        pad, k = "    " * depth, 0
        for names, i, j in self.apiece(inner, lst):
            self.block(lst[k:i], depth, out)
            out.append(pad + "{")
            out += [pad + "    " + d for n, d in said.items() if n in names]
            self.block(lst[i:j], depth + 1, out)
            out.append(pad + "}")
            k = j
        self.block(lst[k:], depth, out)

    def crowded(self, n, lst):
        """does the code of the list lst use the register of the block's variable n for anything
        but n?  Then n is not declared at the top of the list but in braces of its own: a
        register given to a variable is not free anywhere in its scope (regvars.c:89-94,
        codepass.c:161-164)"""
        f = self.f
        r, lo, hi = next(x[:3] for x in f.lifter.regvars.scoped if x[3] == n)
        us = set(lift.UNITS.get(r, (r,)))
        i, j = self.span(lst)
        return any(us & f.lifter.reads(x)[1] for x in f.body
                   if i <= x.start <= j and not lo <= x.start < hi)

    def apiece(self, names, lst):
        """the variables of a list in braces of their own: [(names, from, to)], those whose
        statements cross together, and a block of the frame inside or outside, whole"""
        out = []
        for i, j, n in sorted((at[0], at[-1] + 1, n) for n in names
                              for at in [[k for k, s in enumerate(lst) if self.named([s], {n})]]):
            j = self.held_on([n], lst, j)
            for k, s in enumerate(lst):
                fs = self.framed(s)
                last = next((q for q in range(k, len(lst)) if id(lst[q]) == fs[0]),
                            len(lst) - 1) if fs is not None else k
                if k < j and last >= i:
                    i, j = min(i, k), max(j, last + 1)
            had = [n]
            while out and out[-1][2] > i:
                more, a, b = out.pop()
                had, i, j = more + had, min(a, i), max(b, j)
            out.append((had, i, j))
        return out

    def beside(self, mine, lst):
        """the variables of a list by the blocks they need: [(names, from, to)].  Two in one
        register are of two blocks, one after the other (regvars.c:157: a register is free for
        one variable of a scope); the others go with the first whose statements they share"""
        span = {}
        for n in mine:
            at = [k for k, s in enumerate(lst) if self.named([s], {n})]
            span[n] = (at[0], at[-1] + 1)
        reg = {x[3]: x[0][0] for x in self.f.lifter.regvars.scoped}
        groups = []
        for n in sorted(mine, key=lambda n: span[n]):
            i, j = span[n]
            g = groups[-1] if groups else None
            if g is not None and i < g[2] and not any(reg.get(m) == reg.get(n) for m in g[0]):
                g[0].append(n)
                g[2] = max(g[2], j)
            elif g is not None and i < g[2]:
                return [(list(mine), 0, len(lst))]           # they cross: not two blocks
            else:
                groups.append([[n], i, j])
        if len(groups) < 2 or len({reg.get(n) for n in mine}) == len(mine):
            return [(list(mine), 0, len(lst))]
        return [tuple(g) for g in groups]

    def framed(self, s):
        """the block of the frame that begins with the statement s and is not open yet
        (frame_blocks): [the last statement's id, its number, are they a whole list], or None"""
        return self.fscopes_.get(id(s)) if self.fscopes_ and id(s) not in self.fopen else None

    def fdecls(self, g, pad):
        """the declarations of a block's variables in the frame, in the order of their places
        (frame.c:71-94)"""
        out, here = [], sorted(self.flocals.get(g, ()), key=lambda v: -v[0])
        mine = {off: v for off, v in self.finit.items() if fgroup(off) == g}
        if sum(off in mine and t.k in ("int", "ptr", "fp") and t.size() == mine[off][0].a[0].sz
               for off, _, t in here) != len(mine):      # a member of a struct is set there:
            for off, (_, parts, s) in mine.items():      # they stay statements
                self.begins -= {id(q) for q in [*parts, s]}
                del self.finit[off]
        for off, name, t in here:
            if off in self.finit:
                out.append(f"{pad}{self.decl(t, name)}{self.begin(*self.finit[off][:2])};")
            elif self.f.lifter.cfg.get("volatile") and t.k in ("int", "ptr") and t.size() == 2:
                out.append(pad + (f"volatile {self.decl(t, name)}" if t.k == "int" else
                                  self.decl(t, "volatile " + name)) + ";")
            else:
                out.append(f"{pad}{self.decl(t, name)};")
        return out

    def block(self, lst, depth, out, host=False):
        """the lines of a list of statements"""
        pad = "    " * depth
        fs = self.framed(lst[0]) if lst else None
        if fs is not None and host and fs[2]:
            self.fopen.add(id(lst[0]))       # the braces are there: its declarations first
            try:
                out += self.fdecls(fs[1], pad)
                return self.block(lst, depth, out, host)
            finally:
                self.fopen.discard(id(lst[0]))
        if lst and id(lst[0]) in self.scopes_:
            return self.scoped(lst, depth, out, host)
        k = 0
        lst = [s for s in lst]
        while k < len(lst):
            s = lst[k]
            fs = self.framed(s)
            if fs is not None:               # braces of its own, up to its last statement
                n = next((j for j in range(k, len(lst)) if id(lst[j]) == fs[0]), len(lst) - 1)
                whole, i, j = self.flists[fs[1]]
                at = next((q for q in range(i, j) if whole[q] is lst[n]), j - 1)
                if at + 1 < j:               # cut by another's braces: open again after them
                    self.fscopes_[id(whole[at + 1])] = fs
                self.fopen.add(id(s))
                try:
                    out.append(pad + "{")
                    out += self.fdecls(fs[1], pad + "    ")
                    self.block(lst[k:n + 1], depth + 1, out)
                    out.append(pad + "}")
                finally:
                    self.fopen.discard(id(s))
                k = n + 1
                continue
            if id(s) in self.begins:         # it is in a declaration
                k += 1
                continue
            if id(s) in self.rinit:          # int n = t[++k] = v; and the statements that use n
                n, e, parts, last = self.rinit[id(s)]
                j = next((q for q in range(k, len(lst)) if id(lst[q]) == last), len(lst) - 1)
                more = "" if host and k == 0 else "    "
                t = self.scalar(self.cells.get(("r", n)) or Cell(("r", n), 1 + (n[1] not in "lh")))
                out += [pad + "{"] * bool(more) + [
                    f"{pad}{more}{self.decl(t, self.regname(n))}{self.begin(e, parts)};"]
                k += 1 + len(parts)
                if more:
                    self.block(lst[k:j + 1], depth + 1, out)
                    out.append(pad + "}")
                    k = j + 1
                continue
            nxt = lst[k + 1] if k + 1 < len(lst) else None
            if nxt is not None and (self.framed(nxt) is not None or id(nxt) in self.rinit):
                nxt = None                   # what begins a block is not joined to what is before
            if s.kind == "e":
                w = self.word_test(nxt)
                if w is not None and s.x.op in ("=", "o=", "pre", "call") and \
                        self.choose(("asked", s.x.at), 2, nxt.at or s.x.at) == 0:
                    self.commas[id(w)] = s.x
                    k += 1
                    continue
                # x = v whose value the next statement uses from the register
                if nxt is not None and nxt.x is not None and isinstance(nxt.x, N) and \
                        nxt.kind in ("e", "ret", "if", "sw") and \
                        s.x.op in ("=", "o=", "pre", "bf=") and self.uses(nxt.x, s.x):
                    d = isfp(s.x.sz) or self.embeds(s.x, nxt)
                    if self.choose(("in", s.x.at, nxt.at), 2, nxt.at or s.x.at) == \
                            (0 if d else 1):
                        self.inline |= {id(s.x)}
                        k += 1
                        continue
                y = self.embedded(s.x, nxt)
                if y is not None:
                    self.subst[id(y)] = s.x
                    k += 1
                    continue
                w = nxt
                if w is not None and w.kind == "while" and self.forlike(s.x, w):
                    k += 1
                    self.loop(w, depth, out, s.x)
                    k += 1
                    continue
                both = self.whole(s, nxt)
                if both is not None:
                    out.append(pad + self.ex(both, 0, -1)[0] + ";")
                    k += 2
                    continue
                if s.x.op == "?" and "nil" not in [y.op for y in s.x.a] and \
                        id(s.x) not in self.f.lifter.dropped and \
                        self.fine("ifelse", s.x.at):         # c ? (x = a) : (x = b);
                    c, a, b = s.x.a
                    self.branch(type(s)("if", c, [type(s)("e", a, at=a.at)],
                                        [type(s)("e", b, at=b.at)], s.x.at), depth, out)
                    k += 1
                    continue
                out.append(pad + self.ex(s.x, 0, -1)[0] + ";")
            elif s.kind == "if":
                w = self.word_test(s)
                if w is not None:
                    self.commas.setdefault(id(w), None)
                r = s.other[0] if s.other and len(s.other) == 1 else nxt
                if len(s.body) == 1 and r is not None and s.body[0].kind == r.kind == "ret" and \
                        s.body[0].x is not None and r.x is not None and (r is nxt or not s.other):
                    text = self.trial(self.buffered, s.x, s.body[0].x, r.x, s.at)
                    if text:
                        out.append(f"{pad}return {text};")
                        k += 1 + (r is nxt)
                        continue
                self.branch(s, depth, out)
            elif s.kind == "while":
                self.loop(s, depth, out, None)
            elif s.kind == "do":
                out.append(pad + "do {")
                body, last = s.body, s.body[-1] if s.body else None
                if last is not None and last.kind == "e" and not self.conts(body):
                    y = self.embedded(last.x, S("if", s.x, at=s.at))
                    if y is not None:        # while (++i < n);
                        self.subst[id(y)] = last.x
                        body = body[:-1]
                self.block(body, depth + 1, out, True)
                out.append(pad + f"}} while ({self.ex(s.x)[0]});")
            elif s.kind == "loop":
                out.append(pad + "for (;;) {")
                self.block(s.body, depth + 1, out, True)
                out.append(pad + "}")
            elif s.kind == "sw":
                text, _, ty = self.ex(s.x)
                out.append(pad + f"switch ({text}) {{")
                for n, (vals, body) in enumerate(s.other):
                    for v in vals:
                        if (id(s), v) in self.letters:
                            v = self.letter(v)
                        elif v != "default" and v < 0 and self.is_u(ty) and ty.size() == 2:
                            v = f"{v & 0xFFFF}U"
                        out.append(pad + (f"case {v}:" if v != "default" else "default:"))
                    self.block(body, depth + 1, out)
                    if n == len(s.other) - 1 and not body:
                        out.append(pad + "    break;")
                out.append(pad + "}")
            elif s.kind == "break":
                out.append(pad + "break;")
            elif s.kind == "none":           # a case with no statement TCC leaves out
                out.append(pad + "(void)0;")
            elif s.kind == "cont":
                out.append(pad + "continue;")
            elif s.kind == "ret":
                if s.x is None:
                    out.append(pad + "return;")
                else:
                    v = s.x
                    if v.op == "k":
                        t = self.number(v.a[0], v.sz, self.rtype, v.at)[0]
                        if self.rtype.k == "ptr":
                            t = "0" if v.a[0] == 0 else f"{self.cast(self.rtype)}{t}"
                    elif self.whole_of_is(v):
                        t = self.whole_of(v)[0]
                    else:
                        t = self.ex(v, 0, self.f.returns)[0]
                    out.append(pad + f"return {t};")
            elif s.kind == "goto":
                out.append(pad + f"goto {self.label(s.x)};")
            elif s.kind == "label":
                out.append(pad[:-4] + f"{self.label(s.x)}:")
                if k + 1 == len(lst):
                    out.append(pad + ";")
            k += 1

    def whole(self, s, nxt):
        """p[0] = 0; p[1] = 0 on the halves of a long or far pointer -> the one assignment"""
        if nxt is None or nxt.kind != "e" or not s.x.op == nxt.x.op == "=":
            return None
        (p, v), (q, w) = s.x.a, nxt.x.a
        if p.sz == q.sz == 2 and w.op == "k" and w.a[0] == 0 and v.op != "k" and \
                lift.same_place(p.moved(2, 2), q) and self.fine("wide", s.x.at):
            return self.widened(p, v, s.x.at)
        if not (p.sz == q.sz == 2 and v.op == w.op == "k" and lift.same_place(p.moved(2, 2), q)):
            return None
        if self.parted(s.x.at, nxt.x.at):
            return None
        lv = p.moved(0, 4)
        old = self.inline, self.done
        text, _, t = self.lvalue(lv)
        self.inline, self.done = old
        if t.k not in ("int", "ptr") or t.size() != 4 or "(*(" in text or text[0] in "(*":
            return None
        return N("=", (lv, lift.join(w, v)), 4, None, s.x.at)

    def parted(self, a, b):
        """is there an instruction between the stores at a and at b?  A long is stored with
        its address loaded once (cgoper.c:223-226, one left operand for both halves): two words
        with anything between them, a les again, are two assignments"""
        nxt = {x.start: x.end for x in self.f.ins}
        return bool(a and b) and a in nxt and b in nxt and nxt[a] != b

    def widened(self, p, v, at):
        """x[0] = v; x[1] = 0 on the halves of a long: x = (unsigned)v.  v & -1 is what is left of
        y & 0xFFFFL, or of y >> 16 & 0xFFFFL"""
        if not self.is_long(p.moved(0, 4)):
            return None
        masked = self.masked(v)
        w = v.a[0] if masked else v
        y = self.long_of(w)
        if masked:
            y = N("b", (y or N("z", (w,), 4, None, w.at), K(0xFFFF, 4, v.at)), 4, "&", v.at)
        elif y is None or y.op == "ld":
            y = N("z", (v,), 4, None, v.at)
        return N("=", (p.moved(0, 4), y), 4, None, at)

    def is_long(self, lv):
        """is it all of a variable or member that is a long?"""
        old, n = (self.inline, self.done, self.reads), len(self.unknown)
        self.reads = 0
        text, _, t = self.lvalue(lv)
        self.inline, self.done, self.reads = old
        bad = len(self.unknown) > n
        del self.unknown[n:]
        return not bad and t.k == "int" and t.size() == 4 and text[0] not in "(*"

    def long_of(self, v):
        """the long that the word v is half of, y or y >> 16, or None"""
        if v.op in ("hi", "lo") and v.a[0].op == "ld" and v.a[0].sz == 4 and v.sz == 2 and \
                self.is_long(v.a[0].a[0]):
            return v.a[0] if v.op == "lo" else \
                N("b", (v.a[0], K(16, 1, v.at)), 4, ">>u", v.at)
        if v.op != "ld" or v.sz != 2 or lift._isreg(v.a[0]):
            return None
        for off in (0, -2):
            lv = v.a[0].moved(off, 4)
            if (lv.off >= 0 or lv.base == ("f",)) and self.is_long(lv):
                y = N("ld", (lv,), 4, None, v.at)
                return N("b", (y, K(16, 1, v.at)), 4, ">>u", v.at) if off else y
        return None

    @staticmethod
    def label(t):
        return "L" + "_".join(f"{x:x}" if isinstance(x, int) else str(x) for x in
                              (t if isinstance(t, tuple) else (t,)) if not isinstance(x, tuple))

    def embedded(self, e, nxt, comma=False):
        """--i; f(t[i]) with t[i] reached the long way: written f(t[--i]) -> the i, or None.
        comma: the two are in one expression, where e cannot be a statement"""
        if e.op not in ("pre", "o=") or nxt is None or nxt.kind not in ("e", "ret", "if") or \
                not isinstance(nxt.x, N):
            return None
        seen, far = None, comma or e.op == "o=" and self.stepped(e)
        far |= self.under_way(nxt.x, e)      # push [q]; sub [p],2; push [p]
        for y in walk(nxt.x):
            lv = y.a[0] if y.op in ("ld", "=") and y.a else None
            if isinstance(lv, LV) and lv.terms and lv.base == ("f",) and self.f.indirect(y.at):
                far = True
            if isinstance(lv, LV) and isinstance(lv.base, N) and lv.base.op == "ld" and \
                    lift.same_place(lv.base.a[0], e.a[0]):
                bx, var = self.f.by_bx(y.at), lift._isreg(e.a[0])
                if bx if var else self.f.loaded_again(lv.base.at) or self.f.by_halves(
                        lv.base.at) or bx and any(
                        z.op == "ld" and z is not lv.base and
                        lift.same_place(z.a[0], e.a[0]) for z in walk(nxt.x)):
                    far = True               # mov bx,si; mov al,[bx]: *++p.  In the frame both
                                             # forms are one code, but for what follows: p loaded
                                             # again, or read in the order a step asks for
                elif bx and not far:         # nothing tells.  Apart they name p once more, and the
                    self.f.lifter.either = True      # uses decide who gets SI (varuses.c:39-56):
                    far = bool(self.f.lifter.cfg.get("inner"))       # the search tries both
            if y.op == "c" and y.a[0].op == "ld" and lift.same_place(y.a[0].a[0], e.a[0]) and \
                    self.f.by_ax(y.at):
                far = True                   # or si,32; mov ax,si; cmp ax,97: (c |= 32) == 97
            if y.op == "ld" and lift.same_place(y.a[0], e.a[0]) and seen is None:
                seen = y
        if seen is None or self.choose(("pre", e.at), 2, e.at) != (0 if far else 1):
            return None
        return seen

    def under_way(self, x, e):
        """was something of x loaded before the step e, and after the statement that ended before
        it?  What a statement further back loaded says nothing, nor what e did for itself: TCC
        finds it in its register, ES:BX or another (peephole.c:135)"""
        if self.ends is None:
            self.ends = sorted(max(y.at for y in ys) for _, _, ys in self.exprs())
        k = bisect.bisect_left(self.ends, e.at)
        lo, own = self.ends[k - 1] if k else 0, {y.at for y in walk(e)}
        return any(max(lo, 0) < y.at < e.at and y.at not in own for y in self.tree(x))

    @staticmethod
    def stepped(e):
        """does an assignment step a pointer or an index before it reads by it?  In a statement of
        its own TCC does that last: *q = n += *p++, or a declaration, int c = *p++"""
        for y in walk(e.a[1]):
            if y.op == "ld" and y is not e and (isinstance(y.a[0].base, N) or y.a[0].terms):
                for z in walk((y.a[0].base, *y.a[0].terms)):
                    if z.op == "old" and z.a[0].at < y.at:
                        return True
        return False

    def embeds(self, e, nxt):
        """is an assignment whose value the next statement takes from the register written
        inside it by default?"""
        lv = e.a[0]
        x = nxt.x
        if lift.too_early(e, x):
            return False
        if nxt.kind in ("if", "sw"):
            return True
        if isinstance(lv.base, tuple) and lv.base[0] == "r":
            # not where that would be all there is of it: named once a variable gets no register,
            # its score is its uses less one and has to be at least 1 (regvars.c:77, :169, :243-246)
            if e.op == "=" and not self.named_twice(lv.base):
                return False
            return True
        v = x.a[1] if x.op == "=" else x
        while v.op in ("t", "z", "s", "lo") and x.op == "=":
            v = v.a[0]
        if x.op == "=" and v.op == "ref" and v.a[0] is e:
            return True
        if any(y.op == "b" and y.f in ("<<", ">>u", ">>s") and y.a[1].op == "ref" and
               y.a[1].a[0] is e for y in walk(x)):
            return True                      # x << (n -= 2): the count is loaded as a word
        r = self.f.handed_on(e.at, e.sz == 4)
        r = lift.R16.get(r) or lift.SEG.get(r)
        if r in lift.SCRATCH and r not in self.f.lifter.regvars:
            return True                      # (p = q + n)->i: mov es,dx.  A p of its own is loaded
                                             # into ES:BX, that do not hold it (peephole.c:176-192)
        return isinstance(lv.base, N) and x.op == "=" and e.op == "="

    def named_twice(self, base):
        """does the code load or set the register variable base more than once?  A value taken
        from the register it was just made in is no load of it"""
        if self.named_ is None:
            self.named_ = collections.Counter({      # a value that is taken is met there again
                id(y): y.a[0].base for _, _, ys in self.exprs() for y in ys
                if y.op in ("ld", "pre", "o=", "=") and
                isinstance(y.a[0], LV) and lift._isreg(y.a[0])}.values())
        return self.named_[base] > 1

    def forlike(self, e, w):
        """does e set what the loop w tests and steps?"""
        steps = w.other[0] if w.other else ()
        if e.op != "=" or not steps:
            return False
        lv = e.a[0]
        while e.a[1].op == "=":
            e = e.a[1]
        return any(x.op in ("=", "pre", "o=") and lift.same_place(x.a[0], lv)
                   for s in steps for x in walk(s))

    def branch(self, s, depth, out, lead=""):
        pad = "    " * depth
        body, other, c = s.body, s.other, s.x
        if other and len(body) == len(other) == 1 and body[0].kind == other[0].kind == "e":
            text = self.trial(self.buffered, c, body[0].x, other[0].x, s.at)
            if text:
                out += [lead.rstrip()] * bool(lead) + [f"{pad}{'    ' * bool(lead)}{text};"]
                return
        real = [q for q in body if q.kind != "label"]
        if other and (not real or self.choose(("if", s.at), 2, s.at)):
            body, other, c = other, body, lift.negate(c)
        text = self.ex(c)[0]
        inner = []
        self.block(body, depth + 1, inner, True)
        many = len(inner) != 1 or inner[0].strip().startswith(("if", "for", "while", "do"))
        if not inner:
            out.append(f"{lead or pad}if ({text})")
            out.append(pad + "    ;")
        elif many:
            out.append(f"{lead or pad}if ({text}) {{")
            out += inner
        else:
            out.append(f"{lead or pad}if ({text})")
            out += inner
        if other and [q for q in other if q.kind != "label"]:
            head = pad + ("} else" if many and inner else "else")
            one = [q for q in other if q.kind != "label"]
            if len(other) == 1 and one[0].kind == "if" and id(other[0]) not in self.scopes_ and \
                    self.framed(other[0]) is None:
                self.branch(one[0], depth, out, head + " ")
                return
            inner2 = []
            self.block(other, depth + 1, inner2, True)
            if len(inner2) == 1 and not inner2[0].strip().startswith(("if", "for", "while",
                                                                       "do")):
                out.append(head)
                out += inner2
            else:
                out.append(head + " {")
                out += inner2
                out.append(pad + "}")
        elif many and inner:
            out.append(pad + "}")

    def conts(self, lst):
        for s in lst:
            if s.kind == "cont":
                return True
            if s.kind == "if" and (self.conts(s.body) or s.other and self.conts(s.other)):
                return True
            if s.kind == "sw" and any(self.conts(b) for _, b in s.other):
                return True
        return False

    def left_out(self, c):
        """does the test c look at a variable that stayed in the frame with a register free, and
        that nothing took the address of?  It was counted little (regvars.c:192-247)"""
        f = self.f
        if not f.opt.regs or len(f.saved) > 1:
            return False
        seen = {y.a[0].off for y in walk(c) if y.op in ("ld", "pre", "=", "o=") and
                isinstance(y.a[0], LV) and y.a[0].base == ("f",) and not y.a[0].terms and
                y.a[0].sz == 2}
        for s, x, ys in self.exprs() if seen else ():
            if x is s.x:
                seen -= {y.a[0].off for y in ys if y.op == "lea" and
                         y.a[0].base == ("f",)}
        return bool(seen)

    def step_value(self, body, steps):
        """for (v = *p; v; v = *++p): a step of the for that uses the value of the step done
        just before it, where the code tells (Lifter.kept; mov bx,si for a pointer in a
        register, as in embedded) -> the body and the steps without the first of the two,
        which is written inside the other"""
        last = body[-1] if body and body[-1].kind == "e" and not self.conts(body) else None
        seq = ([last.x] if last is not None else []) + steps
        for k in range(len(seq) - 1, 0, -1):
            e, nxt = seq[k - 1], seq[k]
            if not isinstance(e, N) or e.op not in ("pre", "o=") or not isinstance(nxt, N) or \
                    not isinstance(e.a[0], LV) or e.a[0].terms or id(e) in self.subst:
                continue
            reg, seen, lds = lift._isreg(e.a[0]), None, 0
            for y in walk(nxt):
                lv = y.a[0] if y.op in ("ld", "=", "pre", "o=", "old") and y.a else None
                if not isinstance(lv, LV):
                    continue
                if lift.same_place(lv, e.a[0]):
                    lds += 1
                    if y.op == "ld" and not reg and (self.f.lifter.kept(y.at) or
                                                     self.f.by_halves(y.at)):
                        seen = y
                elif reg and y.op in ("ld", "=") and isinstance(lv.base, N) and \
                        lv.base.op == "ld" and not lv.terms and \
                        lift.same_place(lv.base.a[0], e.a[0]) and self.f.by_bx(y.at):
                    seen = lv.base
            refs = [y for y in walk(nxt) if y.op == "ref" and y.a[0] is e]
            if refs:                         # the lifter saw the value taken from the register
                if len(refs) != 1 or not (reg or self.f.lifter.kept(refs[0].at)):
                    continue
                self.inline |= {id(e)}
            elif seen is None or lds != 1:
                continue
            else:
                self.subst[id(seen)] = e
            if last is not None and k == 1:
                body = body[:-1]
            else:
                steps = [x for x in steps if x is not e]
        return body, steps

    def loop(self, w, depth, out, init):
        pad = "    " * depth
        steps = list(w.other[0]) if w.other else []
        body = w.body
        # the same code, but the test of a while counts as outside the loop, and that of a for as
        # inside (stmtc.c:592 before :597, :695 before :699): with -G it says who gets a register
        inside = steps and (self.conts(body) or any(shape.inplace(x) for x in steps))
        a_for = inside or init is not None
        if not inside and self.f.opt.speed or steps and not inside and init is None:
            if a_for and self.left_out(w.x):
                a_for = False
            a_for ^= self.choose(("step", w.at), 2, w.at)
        if not a_for:
            if init is not None:
                out.append(pad + self.ex(init, 0, -1)[0] + ";")
                init = None
            body = body + [S("e", x, at=x.at) for x in steps]
            steps = []
        if a_for and steps:
            body, steps = self.step_value(body, steps)
        it = self.ex(init, 0, -1)[0] if init is not None else ""
        c = self.ex(w.x)[0]
        if a_for:
            st = ", ".join(self.ex(x, 2, -1)[0] for x in steps)
            head = f"for ({it}; {c}; {st})" if it else f"for (; {c}; {st})"
        else:
            head = f"while ({c})"
        inner = []
        self.block(body, depth + 1, inner, True)
        if not inner:
            out += [pad + head, pad + "    ;"]
        elif len(inner) == 1:
            out += [pad + head] + inner
        else:
            out += [pad + head + " {"] + inner + [pad + "}"]

    # ---- declarations as C

    def decl(self, t, name):
        """a declaration of name as a t"""
        if t.k == "int":
            s = NAMES[t.sz, t.u]
        elif t.k == "fp":
            s = FNAMES[int(t.sz)]
        elif t.k == "void":
            s = "void"
        elif t.k == "struct":
            s = t.st.said or f"struct {t.st.name}"
            if t.st.said:
                self.saids[t.st.said] = t.st.lib
        elif t.k == "arr":
            return self.decl(t.to, f"{name}[{'' if t.n is None else t.n}]")
        elif t.k == "ptr":
            to = t.to or CHAR
            if to.k == "fn":
                near = t.sz == 2
                mod = "" if near != self.far_code else ("near " if near else "far ")
                return self.decl(self.fnret(to), f"({mod}*{name})({self.fnargs(to)})")
            mod = "" if t.far == self.far_data else ("far " if t.far else "near ")
            inner = f"{mod}*{name}"
            if to.k == "arr":
                inner = f"({inner})"
            return self.decl(to, inner)
        elif t.k == "fn":
            return self.decl(self.fnret(t), f"{name}()")
        else:
            s = "int"
        return f"{s} {name}".rstrip()

    def fnargs(self, t):
        """the parameters of a function reached through a pointer: only where one is a char, which
        is an int without a prototype, or gets a long, of which a prototype pushes a word"""
        if t.st is None:                     # one settled for the object
            return ", ".join(self.decl(p, "") for p in t.n or ())
        key = ("*", t.st.find().key)
        if key not in self.params or key in self.loose or not self.params[key] or \
                not any(y.op == "bw" or y.op == "lo" and y.sz == 2 and y.a[0].op == "b"
                        for x in self.protos[key] for y in self.fit(
                            self.ordered(x), self.params[key])):
            return ""
        return ", ".join(self.decl(p, "") for p in self.ptypes(key))

    def fnret(self, t):
        c = t.st
        if c is None:
            return t.to if t.to is not None else INT
        r = self.cells.get(("ret", c.key))
        return VOID if r is None or not r.sz else self.scalar(r)

    def look_only(self):
        """what the function shows of the structs it uses, and of the types of what it shares with
        others"""
        self.start()
        return self.nodes(), self.slots()

    def start(self):
        self.inline, self.done, self.subst = frozenset(), frozenset(), {}
        self.commas = {}
        self.shifted, self.low = set(), set()
        lift.unshift(self.f)
        self.set_by_step(self.body)
        self.set_wide(self.body)
        self.turn()
        self.parameters()
        self.f.lifter = getattr(self.f, "lifter", None)
        self.frame_blocks()
        self.collect()

    def run(self):
        self.start()
        self.finds_fnsyms()
        self.declare()
        r = self.f.returns
        self.rtype = VOID
        if isfp(r):
            self.rtype = FLOATS[int(r)]
        elif r:
            c = Cell(("ret", "self"), r)
            for x in self.rets:
                y = x
                while y.op == "?":
                    y = y.a[1] if y.a[1].op != "k" else y.a[2]
                call = y.a[0] if y.op == "rv" else y
                lib = self.lib.get(call.f.target) if call.op == "call" and \
                    isinstance(call.f.target, str) else None
                d = self.pointer(y) if y.op in ("ld", "ref", "rv", "old") else None
                if lib is not None and lib.ret.k == "ptr" and lib.ret.size() == r:
                    c.type = lib.ret         # return strchr(s, '.');
                elif d is not None and d.sz == r:
                    ty = self.scalar(d)
                    c.isptr += ty.k == "ptr"
                    c.u += ty.k == "int" and ty.u
                    if ty.k == "ptr":
                        c.type = ty
                    if ty.k == "int" and r == 4:
                        c.long += 1
                elif y.op in ("fa", "pa", "lea"):
                    c.isptr += 1
                elif r == 4 and y.op in ("n", "b", "s", "z"):
                    c.long += 3
            c.ats = [x.at for x in self.rets]
            t = (getattr(self.ob, "agreed", None) or {}).get(("o", self.f.name))
            if t is not None and t.size() == r and self.fine(("agree", "o")):
                if not guessed(t) or c.type is None and c.ptr is None:
                    c.type = t
            self.rtype = self.scalar(c)
        lines = []
        self.begin_registers()
        self.scopes_ = self.scopes()
        self.block(self.body, 1, lines)
        return self.assemble(lines), self.names

    def frame_places(self):
        """every use of a place of the frame below BP: [(the LV, its node, ((id of a list,
        index of the statement)...) from the function's list inwards)]; and self.finfo {id of
        a list: (the list, the id of the list around it, the index there, has it braces of
        its own)}"""
        out, self.finfo = [], {}

        def lvs(x, y, path):
            if isinstance(x, N):
                for z in x.a if isinstance(x.a, tuple) else ():
                    lvs(z, x, path)
            elif isinstance(x, LV):
                if x.base == ("f",) and x.off < 0:
                    out.append((x, y, path))
                for _, z in x.terms:
                    lvs(z, y, path)
                if isinstance(x.base, N):
                    lvs(x.base, y, path)
            elif isinstance(x, tuple):
                for z in x:
                    lvs(z, y, path)

        def visit(lst, up, k, host, path):
            self.finfo[id(lst)] = lst, up, k, host
            for j, s in enumerate(lst):
                here = path + ((id(lst), j),)
                for x in [s.x] + (list(s.other[0]) if s.kind == "while" and s.other else []):
                    lvs(x, None, here)
                if s.kind == "sw":
                    for _, b in s.other:
                        visit(b, id(lst), j, False, here)
                else:
                    if s.body:
                        visit(s.body, id(lst), j, True, here)
                    if s.kind == "if" and s.other:
                        visit(s.other, id(lst), j, True, here)
        visit(self.body, None, 0, False, ())
        return out

    def fplace(self, occs, d, forced):
        """the blocks for the uses occs of one place, which are all in one list at depth d:
        [(block, uses)].  A block is (id of the list, first statement, after the last); None,
        the function itself.  The innermost list that has all the uses.  Where they are in
        several lists of one statement, the arms of an if or the cases of a switch, each
        beginning by setting the place, a variable of each: nothing of one arm's value is read
        in another, and blocks beside each other share their bytes (frame.c:96-100).  And
        where the statements of one list set it anew (fruns), a variable for each part, in
        braces of its own"""
        lid = occs[0][2][d][0]
        lst = self.finfo[lid][0]
        at = {}
        for o in occs:
            at.setdefault(o[2][d][1], []).append(o)
        runs = self.fruns(lst, at) if self.fblock else []
        if len(runs) > 1:
            return [p for r in runs
                    for p in self.fpart([o for k in r for o in at[k]], d, True, r, True)]
        return self.fpart(occs, d, forced, sorted(at), False)

    def fpart(self, occs, d, forced, ks, own):
        """fplace for the uses in the statements ks of their list, which are one variable's
        there; own: the list has more of the place than these"""
        lid = occs[0][2][d][0]
        lst, _, _, host = self.finfo[lid]
        if len(ks) == 1 and all(len(o[2]) > d + 1 for o in occs):
            subs = {}
            for o in occs:
                subs.setdefault(o[2][d + 1][0], []).append(o)
            if len(subs) == 1:
                return self.fplace(occs, d + 1, forced)
            ids = [{id(o[0]) for o in sub} for sub in subs.values()]
            if all(self.fset(sub) for sub in subs.values()) and \
                    sum(len(i) for i in ids) == len(set().union(*ids)):
                return [p for sub in subs.values() for p in self.fplace(sub, d + 1, forced)]
        if d == 0 and not forced:
            return [(None, occs)]
        if host and not own:
            return [((lid, 0, len(lst)), occs)]
        return [((lid, ks[0], ks[-1] + 1), occs)]

    def fruns(self, lst, at):
        """the statements of the list lst that use a place, at {index: uses}, in parts that
        each begin by setting it: [[index...]].  A part begins at a statement that is the
        assignment itself, `n = e;` with no n in e, and at one that sets the place first
        inside it if no later statement of the part uses it: what such a part leaves is not
        read after it.  Each is then a variable of a block of its own: it has the bytes of
        the others (frame.c:96-100) and is counted alone for a register (regvars.c:155-180).
        One part, or none where a label is between them or the first does not set the place"""
        ks = sorted(at)
        if any(s.kind == "label" for s in lst[ks[0]:ks[-1] + 1]):
            return []
        runs, weak = [], False               # weak: the last part begins inside a statement
        for k in ks:
            x = lst[k].x if lst[k].kind == "e" else None
            whole = isinstance(x, N) and x.op == "=" and len({id(o[0]) for o in at[k]}) == 1 \
                and x.a[0] is at[k][0][0]
            if not runs or whole or self.fset(at[k], True):
                if weak and len(runs[-1]) > 1 and len(runs) > 1:
                    last = runs.pop()
                    runs[-1] += last
                runs.append([k])
                weak = not whole
            else:
                runs[-1].append(k)
        if weak and len(runs[-1]) > 1 and len(runs) > 1:
            last = runs.pop()
            runs[-1] += last
        ids = [{id(o[0]) for k in r for o in at[k]} for r in runs]
        if not all(self.fset([o for k in r for o in at[k]], True) for r in runs) or \
                sum(len(i) for i in ids) != len(set().union(*ids)):
            return []
        return runs

    def fcut(self, occs, lst, i):
        """the uses of a place from the statement i of the list lst on, and the others; the first
        empty if something that they read is not set by them: then it is one variable's"""
        here = [o for o in occs if any(lid == id(lst) and j >= i for lid, j in o[2])]
        rest = [o for o in occs if not any(o is q for q in here)]
        done = set()
        for lv, y, _ in sorted(here, key=lambda o: (tuple(j for _, j in o[2]),
                                                    getattr(o[1], "at", 0) or 0)):
            w = 1 if y is None or y.op == "lea" or lv.terms else int(lv.sz)
            us = set(range(lv.off, lv.off + w))
            if y is not None and (y.op == "lea" or y.op == "=" and y.a[0] is lv):
                done |= us
            elif us - done:
                return [], occs
        return here, rest

    def begin_frame(self, begun, order, inner):
        """self.finit {place of a block's variable: (its assignment, the statements before it that
        are part of its value, itself)}: those of begun(), where the block begins with them.  The
        ones before them in the block go with them, and have to be in the order of the places: the
        initialisers run in the order of the declarations, and that is the order of the frame
        (frame.c:71-94).  fdecls() takes back what turns out to be a member of a struct"""
        for g, sc in enumerate(order, 1):
            lst = self.finfo[sc[0]][0]
            mine = {id(o[0]) for (_, s2), sub in inner.items() if s2 == sc for o in sub}
            marks = {i: k for q, i, k in begun if q is lst}
            i, low, got, run = sc[1], 0, [], []
            while i < sc[2]:
                k = marks.get(i, i)
                x = lst[k].x if lst[k].kind == "e" else None
                if x is None or x.op != "=" or x.f == "copy" or id(x.a[0]) not in mine or \
                        x.a[0].terms or x.a[0].off >= low:
                    break
                low = x.a[0].off
                run.append((low - SHIFT * g, x, lst[i:k], lst[k]))
                if i in marks:
                    got = list(run)
                i = k + 1
            for off, x, parts, s in got:
                self.finit[off] = x, parts, s
                self.begins |= {id(q) for q in [*parts, s]}

    @staticmethod
    def fset(occs, store=False):
        """does the first of the uses set the place or take its address?  store: set it.
        The first by the order of the statements, and in one statement by address: a use
        inside an expression has no address of its own and counts as the earliest there"""
        lv, y, _ = min(occs, key=lambda o: (tuple(j for _, j in o[2]),
                                            getattr(o[1], "at", 0) or 0))
        return y is not None and (y.op == "lea" and not store or y.op == "=" and y.a[0] is lv)

    def finside(self, sc, around):
        """is the block sc inside the block around, or the same?"""
        if around is None:
            return True
        if sc is None:
            return False
        lid, i, j = sc
        while lid != around[0]:
            _, up, k, _ = self.finfo[lid]
            if up is None:
                return False
            lid, i, j = up, k, k + 1
        return around[1] <= i and j <= around[2]

    def frame_blocks(self):
        """the variables of inner blocks that are in the frame.

        What TCC does (frame.c:68-103, run for the variables of ten bytes or less and then
        for the larger ones, cgdriver.c:59-60): a scope's variables go down from where the
        scope around it ended, in the order of their declarations, and each scope inside
        starts again where its parent ended; so the function's own are above all those of its
        blocks, and blocks beside each other share their bytes.  A temporary is the outer
        scope's and comes after its declarations (regvars.c:117; switch.c:121, saveregs.c:388,
        :404): between the function's variables and its blocks'.

        So a place of ten bytes or less below a temporary is a block's variable: no
        declaration at the top puts it there.  And with the reading `fblock`, a place whose
        uses are in several arms, each setting it first, is a variable of each arm (fplace),
        with all below it: two variables are two entries of TCC's table, counted apart for
        the registers (regvars.c:155-180, :235) and not the same operand when -O joins
        equal tails (crossjmp.c:82-84), though their bytes are the same.

        The uses of a block's variable get an offset of their own, SHIFT lower for each
        block, so that the rest of this pass sees them as other places; lift.unshift puts
        them back.  self.fscopes_ {id of a block's first statement: [id of its last, the
        block's number, is it a whole list]}, self.fwin {block: (where its variables begin,
        how low the last may reach)}, self.fslots: where the function has no variables of its
        own, self.flists {block: (list, first, after the last)}"""
        f = self.f
        if self.flat or not f.locals or f.locals >= SHIFT or not self.body:
            return
        temps = sorted([list(s) for s in f.slots] +
                       [[o, o + n] for o, n in getattr(f, "temps", {}).items()])
        edge = max((a for a, _ in temps), default=None)

        def values():
            return [v for v in self.begun() if v[0][v[2]].x.a[0].base == ("f",)]

        def below():
            return edge is not None and any(o[0].off < edge and not any(
                a <= o[0].off < b for a, b in temps) for o in self.frame_places())
        if not self.fblock and not values() and not below():
            return
        probe = Gen(f, self.body0, lambda key, n, at=0: 0)
        probe.flat = True                    # the frame as one scope's: its variables
        try:
            probe.start()
            probe.finds_fnsyms()
            probe.declare()
        except (lift.Fail, LookupError, AttributeError, TypeError, ValueError, ArithmeticError,
                StopIteration, RecursionError):
            return
        self.changed()                       # now: that look puts the words of a call together, and
        occs, begun = self.frame_places(), values()      # the two halves of a long in one statement
        spans = sorted(v[:2] for v in probe.vars.get(("f",), ()) if v[0] < 0)
        small = [v for v in spans if v[1] - v[0] <= 10]
        size = {v[0]: v[1] - v[0] for v in small}
        by = {}
        for o in occs:
            off = probe.moved.get((("f",), o[0].off), o[0].off)
            v = max((v for v in small if v[0] <= off < v[1]), default=None)
            if v is not None:
                by.setdefault(v[0], []).append(o)
        forced = {a for a in by if edge is not None and a < edge}
        placed = {a: self.fplace(by[a], 0, a in forced) for a in by}
        cut = max((a for a, p in placed.items() if len(p) > 1), default=None) \
            if self.fblock else None
        firsts, own = {}, set()              # {id of a block's first statement: its list, index}
        for lst, i, k in begun:              # a declaration with its value: a block from there on
            off = lst[k].x.a[0].off
            a = max((v for v in by if v <= off < v + size[v]), default=None)
            here, _ = self.fcut(by[a], lst, i) if a is not None else ((), ())
            if any(o[1] is not None and o[1].op != "=" and o[0].off == off for o in here):
                firsts[id(lst[i])] = lst, i
                own.add(a)
                cut = a if cut is None else max(a, cut)
        for a in by:                         # below a block's variable: a block's too
            if cut is not None and (a < cut or a in own) and a not in forced:
                got = [(None, by[a])]
                for lst, i in firsts.values():       # what is used on both sides of its beginning
                    new = []
                    for _, sub in got:
                        here, rest = self.fcut(sub, lst, i)
                        new += [(None, v) for v in (rest, here) if v]
                    got = new
                placed[a] = [q for _, sub in got for q in self.fplace(sub, 0, True)]
        forced |= {a for a in by if firsts and a <= cut}
        for lst, i in firsts.values():       # what begins inside such a block and ends after it
            mine = [sc for p in placed.values() for sc, _ in p      # is of one that has both
                    if sc is not None and sc[0] == id(lst) and sc[1] >= i]
            end, more = i + 1, True
            while more:
                more = [sc[2] for sc in mine if sc[1] < end < sc[2]]
                end = max(more, default=end)
            if i == 0 and self.finfo[id(lst)][3]:
                end = len(lst)               # it has braces already
            for p in placed.values():
                p[:] = [((id(lst), i, end) if sc in mine and sc[1] < end else sc, v) for sc, v in p]
        parts = {}                           # {(place, block): uses}
        for a, p in placed.items():
            if a not in forced and (cut is None or a > cut):
                p = [(None, by[a])]
            for sc, sub in p:
                parts.setdefault((a, sc), []).extend(sub)
        while True:
            # a scope's own variables are above those of the scopes inside it (frame.c:71-100)
            again = True
            while again:
                again = False
                for a, sa in list(parts):
                    b = next((k for k in parts if k[0] > a and k[1] != sa and
                              self.finside(k[1], sa)), None)
                    if b is not None:
                        for k in [k for k in parts if k[0] == b[0] and self.finside(k[1], sa)]:
                            parts.setdefault((b[0], sa), [])
                            if k != (b[0], sa):
                                parts[b[0], sa].extend(parts.pop(k))
                        again = True
                        break
                # and a scope begins where the one around it ended (frame.c:96-100): a place
                # between the two is a variable of the outer one, whoever uses it
                for sa in [] if again else list(dict.fromkeys(k[1] for k in parts if k[1] is not None)):
                    up = None                    # the innermost block around sa that has variables
                    for _, s2 in parts:
                        if s2 is not None and s2 != sa and self.finside(sa, s2) and (
                                up is None or self.finside(s2, up)):
                            up = s2
                    a = max(a for a, s2 in parts if s2 == sa)
                    if any(o[1] is None or o[1].op == "lea" or o[0].terms or o[0].off != a
                           for o in parts[a, sa]):
                        continue                 # an array or a struct: where it ends is not seen
                    top = a + max(int(o[0].sz) for o in parts[a, sa])
                    floor = min([a for a, s2 in parts if s2 == up] +
                                ([a for a, _ in temps] if up is None else []), default=0)
                    gap = {k[0] for k in parts if top <= k[0] and k[0] + size[k[0]] <= floor and
                           k[1] != up and not self.finside(k[1], sa)}
                    gap = [k for k in parts if k[0] in gap and k[1] != up and
                           self.finside(k[1], up)]
                    if len(gap) > 0:
                        for k in gap:
                            parts.setdefault((k[0], up), []).extend(parts.pop(k))
                        again = True
                        break
            # braces of their own in one list: those that cross are one block
            ranges, moved = {}, False
            for a, sc in parts:
                if sc is not None and not (self.finfo[sc[0]][3] and sc[1] == 0 and
                                           sc[2] == len(self.finfo[sc[0]][0])):
                    ranges.setdefault(sc[0], []).append([sc[1], sc[2]])
            for lid, rs in ranges.items():
                rs.sort()
                k = 1
                while k < len(rs):
                    if rs[k][0] < rs[k - 1][1]:
                        rs[k - 1][1] = max(rs[k - 1][1], rs.pop(k)[1])
                    else:
                        k += 1
            for a, sc in list(parts):
                for i, j in ranges.get(sc[0], ()) if sc is not None else ():
                    if i <= sc[1] and sc[2] <= j and (i, j) != sc[1:]:
                        parts.setdefault((a, (sc[0], i, j)), []).extend(parts.pop((a, sc)))
                        moved = True
            if not moved:
                break
        inner = {k: v for k, v in parts.items() if k[1] is not None}
        if not inner:
            return
        first = {}
        for (a, sc), sub in inner.items():
            at = min((o[1].at or 0) if o[1] is not None else 0 for o in sub)
            first[sc] = min(first.get(sc, at), at)
        order = sorted(first, key=lambda sc: (first[sc], sc[1], sc[2]))
        tops = [a for a, sc in parts if sc is None] + [a for a, _ in temps]
        offs = [o[0].off for sub in inner.values() for o in sub]
        bigs = len(spans) > len(small)

        def width(o):
            return 1 if o[1] is None or o[1].op == "lea" or o[0].terms else int(o[0].sz)
        for g, sc in enumerate(order, 1):
            mine = [o[0].off for (a, s2), sub in inner.items() if s2 == sc for o in sub]
            hi, lo = max(mine), min(mine)
            above = [a for a in tops if a > hi] + [
                o[0].off for (a, s2), sub in inner.items()
                if s2 != sc and self.finside(sc, s2) for o in sub if o[0].off > hi]
            below = [o[0].off + width(o) for (a, s2), sub in inner.items()
                     if s2 != sc and self.finside(s2, sc) for o in sub]
            low = min(lo, max(below)) if below else \
                -f.locals if not bigs and lo == min(offs) else lo
            self.fwin[g] = min(above, default=0) - SHIFT * g, low - SHIFT * g
            lst = self.finfo[sc[0]][0]
            self.flists[g] = lst, sc[1], sc[2]
            self.fscopes_[id(lst[sc[1]])] = [
                id(lst[sc[2] - 1]), g, self.finfo[sc[0]][3] and sc[1] == 0 and sc[2] == len(lst)]
        self.begin_frame(begun, order, inner)
        self.fslots = [[min(offs) if bigs else -f.locals,
                        min((a for a in tops if a > max(offs)), default=0)]]
        seen = set()
        f.fshift = []
        for (a, sc), sub in inner.items():
            for o in sub:
                if id(o[0]) not in seen:
                    seen.add(id(o[0]))
                    f.fshift.append((o[0], o[0].off))
                    o[0].off -= SHIFT * (order.index(sc) + 1)

    def parameters(self):
        """self.old_style: the float parameters of a function f(a) float a; { }.  It is passed a
        double, and begins by making a float of it in the same place"""
        self.old_style = set()
        while self.body and self.body[0].kind in ("e", "label"):
            k = next((k for k, s in enumerate(self.body) if s.kind != "label"), None)
            x = self.body[k].x if k is not None and self.body[k].kind == "e" else None
            if x is None or x.op != "=" or x.a[0].sz != 4 or not isfp(x.a[0].sz) or \
                    x.a[1].op != "ld" or x.a[1].sz != 8 or x.a[0].base != ("f",) or \
                    x.a[0].off < 4 or not lift.same_place(x.a[0], x.a[1].a[0]):
                break
            self.old_style.add(x.a[0].off)
            self.body = self.body[:k] + self.body[k + 1:]

    def registers(self):
        """the declarations of the register variables, in the order and with the `register`
        the search picked: SI goes to the highest score, ties to the later one (N-001)"""
        regs = []
        inner = {x[3] for x in getattr(self.f.lifter.regvars, "scoped", ())} | \
            {v[0] for v in self.rinit.values()}
        for key, c in self.cells.items():
            if key[0] == "r" and key[1] not in self.f.regparams and key[1] not in inner:
                regs.append((key[1], self.scalar(c)))
        order = {"ax": 7, "si": 6, "di": 5, "dx": 4, "bx": 3, "cx": 2}
        regs.sort(key=lambda r: (order.get(r[0], 5), r[0]))
        params = sorted(self.f.regparams)
        n = len(regs)
        opts = [(regs, ())]
        names = [r for r, _ in regs] + params
        if names:
            opts.append((regs, tuple(names)))
            if n > 2:
                opts += [(p, ()) for p in itertools.permutations(regs) if list(p) != regs][:23]
            if n == 2:
                opts.append((regs[::-1], ()))
                opts.append((regs[::-1], tuple(names)))
            if len(names) > 1:
                opts += [(regs, (r,)) for r in names]
                if n == 2:
                    opts += [(regs[::-1], (r,)) for r in names]
            if n > 2:
                opts += [(list(p), tuple(names))
                         for p in itertools.permutations(regs) if list(p) != regs][:11]
            if len(names) > 2:               # it is worth more than any use (regvars.c:228-229)
                opts += [(regs, two) for two in itertools.combinations(names, 2)][:10]
        return opts[self.choose(("reg",), len(opts), 0)]

    def arglist(self):
        f = self.f
        return sorted(self.args, key=lambda a: a[0],
                      reverse=f.left_first)

    def twice(self, sym, t):
        """is it an array of the file itself, in the huge model, declared extern and then defined?
        It is reached by its segment, but t[i] by DS: the flags of both declarations stay
        (csymtab.c, DECLARE_SYMBOL), and one of them says that the array is in the file's own data
        (constfld.c:629, exprpars.c:130).  Where the file has only t[i], the order of what is
        loaded says if it was so: the symbol of a far variable needs a register (flowblk.c:543)"""
        ob = self.ob
        at = ob.obj.publics.get(sym)
        if self.f.model != "h" or sym not in self.by_index or t.k != "arr" or at is None or \
                at[0] != ob.home:
            return False
        if sym not in self.segs:
            end = min([o for o, _ in ob.pubs[at[0]] if o > at[1]] + [ob.pool(at[0])])
            ways = set().union(*(v for o, v in ob.ways(at[0]).items() if at[1] <= o < end))
            if "S" not in ways and ("D" in ways or
                                    not self.choose(("twice", sym), 2, self.f.start)):
                return False
            self.segs.add(sym)               # tools/whole.py declares it so
        self.both.add(sym)
        return True

    def assemble(self, lines):
        regs, kw = self.registers()
        f = self.f
        args = self.arglist()
        ps = []
        for off, name, t in args:
            r = next((r for r, o in f.regparams.items() if o == off), None)
            ps.append(("register " if r in kw and r else "") + self.decl(t, name))
        body = []
        for off, name, t in sorted(self.locals, key=lambda v: -v[0]):
            init = ""
            if off in self.early:
                init = " = " + self.ex(self.early[off], 0, -1)[0].split(" = ", 1)[1]
            if off in self.inits:
                init = self.initialiser(t, *self.inits[off][1])
                if init is None:
                    self.unknown.append("an initialiser")
                init = f" = {init}"
            if self.f.lifter.cfg.get("volatile") and t.k in ("int", "ptr") and t.size() == 2:
                body.append("    " + (f"volatile {self.decl(t, name)}" if t.k == "int" else
                                      self.decl(t, "volatile " + name)) + f"{init};")
                continue
            body.append(f"    {self.decl(t, name)}{init};")
        order = self.ran                     # the initialisers run in this order
        regs = list(regs)
        mine = sorted((v for v in regs if v[0] in self.early), key=lambda v: order.index(v[0]))
        regs = [mine.pop(0) if v[0] in self.early else v for v in regs]
        for r, t in regs:
            init, at = "", len(body)
            if r in self.early:
                init = " = " + self.ex(self.early[r], 0, -1)[0].split(" = ", 1)[1]
                later = [k for k, (o, _, _) in enumerate(sorted(self.locals, key=lambda v: -v[0]))
                         if o in order and order.index(o) > order.index(r)]
                at = min(later, default=len(self.locals)) + len(body) - len(self.locals)
            body.insert(at, f"    {'register ' if r in kw else ''}"
                        f"{self.decl(t, self.regname(r))}{init};")
        me = self.cname(f.name)
        self.names[me] = (f.name, 0)
        head = self.convention(f.name)
        far = ""
        if f.far != self.far_code or f.loads_ds:
            far = "far " if f.far else "near "
        if f.loads_ds:                       # without near or far it returns near, not marked
            far = far * (f.far or f.marked or not f.opt.overlay) + "_loadds "
        old = []
        if self.old_style:
            old = [f"{p};" for p in ps]
            ps = [name for _, name, _ in args]
        self.mods = far + head
        sig = self.decl(self.rtype, f"{far}{head}{me}({', '.join(ps) or 'void'})")
        # globals and functions
        ext, own = [], []                    # own: (name, type, parameters or None) declared here
        for (key, name), v in sorted(self.used.items(), key=lambda kv: (kv[0][0], kv[1][0])):
            if key[0] != "g":
                continue
            sym = key[1]
            self.names[name] = (sym, v[0])
            t = v[4]
            if t.k == "arr" and t.n:
                t = T("arr", to=t.to, n=None)
            if sym in self.lib:
                continue
            conv = self.convention(sym) if not sym.startswith("@") else ""
            # in the huge model what is extern is far, unless near is said (cdecl.c:1511-1515): of
            # the file's own, those not declared extern, and an external with near
            mod = "far " if sym in self.segs and f.model != "h" else \
                "near " if sym not in self.segs and f.model == "h" else ""
            if self.twice(sym, t):           # as extern t[]; and its definition after it
                ext.append(f"extern {self.decl(t, conv + name)};")
                mod = "near "
            ext.append(f"extern {self.decl(t, mod + conv + name)};")
            own.append((name, t, None))
        protos, stubs = [], []
        for sym, name in sorted(self.takes.items(), key=lambda kv: kv[1]):
            if sym == f.name or sym in self.lib:
                continue
            c = self.cells.get(("ret", sym))
            ret = self.scalar(c) if c is not None and c.sz else VOID
            if ret is VOID and self.fine(("agree", "r", sym)):
                ret = (getattr(self.ob, "agreed", None) or {}).get(("o", sym), VOID)
            if sym in self.params and self.params[sym] is not None:
                plist = ", ".join([self.decl(t, "") for t in self.ptypes(sym)] +
                                  ["..."] * (sym in self.loose)) or "void"
            elif sym in self.params:
                plist = ""
            else:
                ret, plist = INT if ret is VOID else ret, ""
            conv = self.convention(sym)
            own.append((name, T("fn", to=ret), self.ptypes(sym) if plist else None))
            calls = self.protos.get(sym, ())
            nearcall = any(x.f.near is True for x in calls) or sym in self.unsaid
            if nearcall and self.far_code:   # push cs; call near: defined before, in this file.
                #                              push cs; mov ax,offset f: with no prototype either
                names = [self.decl(t, f"p{k}") for k, t in enumerate(self.ptypes(sym))] \
                    if self.params.get(sym) is not None else []
                names += ["..."] * (sym in self.loose)
                if not names and plist == "void":
                    names = ["void"]
                me = f"{conv}{name}({', '.join(names)})"
                stubs.append(f"{self.decl(ret, me)} "
                             f"{{ }}      /* stands for the one in this file */")
            else:
                mod = ""
                if not self.far_code and any(x.f.near is False for x in calls):
                    mod = "far "
                elif any(x.f.near == "near" for x in calls) or not calls and self.is_near(sym):
                    mod = "near "
                me = f"{mod}{conv}{name}({plist})"     # inside, when it gives a pointer to a
                protos.append(f"extern {self.decl(ret, me)};")     # function: void (*f(int))()
        out, structs = [], self.order_structs()
        if getattr(self.choose, "plain", None) is not None:      # those that the text names
            by, need = {st.name: st for st in structs}, set()
            todo = re.findall(r"\bstruct (\w+)", "\n".join([sig, *old, *body, *lines, *ext, *protos,
                                                           *stubs]))
            while todo:
                n = todo.pop()
                if n in by and n not in need:
                    need.add(n)
                    todo += re.findall(r"\bstruct (\w+)", "\n".join(self.struct_text(by[n])[1:]))
            structs = [st for st in structs if st.name in need]
        for st in structs:
            out += self.struct_text(st)
        out += ext + protos
        if out:
            out.append("")
        dos = [s.replace(n + "()", n + "_()") if n in self.bare else s
               for n in sorted(self.dos) for s in DOS[n]
               if n not in self.bare or n in ("disable", "enable") or s[0] != "#"]
        if self.emits or self.dos & {"disable", "enable"}:
            dos.insert(0, "void __emit__();")
        if (dos or self.fp or self.mk_fp) and not self.bare and \
                getattr(self.ob, "headers", None) and "dos.h" in self.ob.headers.files and \
                "dos.h" not in self.barred() and self.fine("dos.h"):
            self.heads.add("dos.h")
        if self.inplace and "stdlib.h" not in self.heads:
            dos.append("int __abs__(int);")
        said = "\n".join([sig, *old, *body, *lines, *ext, *protos, *stubs])
        for n, lib in sorted(self.saids.items()):        # a type of the library that came from
            if lib and " " not in n and lib not in self.barred() and \
                    re.search(rf"\b{n}\b", said):        # the file's other functions: its header
                self.heads.add(lib)
        heads = self.including()
        self.parts = self.pieces(structs, dos, sig, old, body, lines)
        dos = [s for s in dos if "dos.h" not in heads or "__abs__" in s]     # it has the others
        out = dos + (FP if self.fp and "dos.h" not in heads else []) + out
        if self.mk_fp and "dos.h" not in heads:
            out = ["#define MK_FP(seg, off) ((void _seg *)(seg) + (void near *)(off))"] + out
        if stubs:
            out += stubs + [""]
        if f.padded and not f.opt.align and self.choose(("-a",), 2, f.end) == 0:
            out += ["#pragma option -a", ""]
        if heads:
            out = [f"#include <{n}>" for n in heads] + [""] * (not out or out[0] != "") + out
        out += [sig] + old + ["{"] + body
        if body:
            out.append("")
        out += lines + ["}"]
        self.refused = self.refusal(heads, own, out)
        return "\n".join(out) + "\n"

    def refusal(self, heads, own, out):
        """why TCC cannot take this text, where that is sure without a compile; None where it is
        not known.  A name of a type that only a header gives, with no header that has it: no
        declaration can begin with it.  A name declared here that a header of the text declares
        as another type (csymtab.c:71-76 with typerec.c:388-460: another kind, another struct,
        another count of parameters).  A return, in a function that gives a value, of the call
        of one that a header says gives none (stmtc.c:795-797, exprpars.c:984-986)"""
        h = getattr(self.ob, "headers", None)
        if h is None:
            return None
        words = set().union(*(h.words.get(n, ()) for n in heads))
        macros = set().union(*(h.odd.get(n, set()) | h.macros.get(n, set()) for n in heads))
        text = re.sub(r'"(?:[^"\\\n]|\\.)*"|/\*.*?\*/', " ", "\n".join(out))
        for n in sorted(self.saids):
            if " " not in n and n not in words and re.search(rf"\b{n}\b[\s*]*[\w),]", text):
                return f"{n} is a type of a header that the text does not include"
        for name, t, ps in own:
            f, v = h.funcs.get(name), h.vars.get(name)
            if name in macros or not set(heads) & set(f.files if f else v[1] if v else ()):
                continue
            theirs = T("fn", to=f.ret) if f else v[0]
            if self.two_types(t, theirs) or f and ps is not None and f.args is not None and (
                    len(ps) != len(f.args) or any(
                        self.two_types(a, b) for a, b in zip(ps, f.args)
                        if "arr" not in (a.k, b.k))):
                return f"{name} is declared another way by a header of the text"
        if self.rtype.k in ("int", "fp", "ptr"):
            void = {self.cname(s) for s, f in self.lib.items()
                    if hasattr(f, "ret") and f.ret.k == "void"} - macros
            for s in out:
                m = re.match(r"\s*return (\w+)\(", s)
                if m and m[1] in void and self.closes(s, m.end()) == len(s) - 2:
                    return f"{m[1]} gives no value to return"
        return None

    @staticmethod
    def closes(s, k):
        """where the parenthesis opened just before s[k] closes, or -1: no string or character
        in between is read"""
        depth = 1
        for k in range(k, len(s)):
            if s[k] in "\"'":
                return -1
            depth += (s[k] == "(") - (s[k] == ")")
            if not depth:
                return k
        return -1

    @staticmethod
    def two_types(a, b):
        """are these two types for TCC for sure (typerec.c:388-460, exact)?  What is not known
        here, the parameters of a function or what a pointer to one gives, is not"""
        while True:
            a, b = a or CHAR, b or CHAR
            if a.k != b.k:
                return True
            if a.k == "int":
                return (a.sz, bool(a.u)) != (b.sz, bool(b.u))
            if a.k == "fp":
                return int(a.sz) != int(b.sz)
            if a.k == "struct":
                x, y = a.st.said, b.st.said      # one of a header is not one of the text
                return a.st is not b.st and (x or y) is not None and x != y
            if a.k == "ptr" and a.sz != b.sz:
                return True
            if a.k not in ("ptr", "arr", "fn") or (a.to or CHAR).k == (b.to or CHAR).k == "fn":
                return False
            a, b = a.to, b.to

    def pieces(self, structs, dos, sig, old, body, lines):
        """what assemble() puts together, for the whole file: types that need nothing else of
        this function"""
        memo = {}
        self.head = [self.still(self.rtype, memo)] + [self.still(t, memo) for _, _, t in
                                                      self.arglist()]
        named = [(st, self.still(T("struct", st=st), memo).st) for st in structs]
        out = {"structs": [st for _, st in named], "dos": dos,
               "fp": self.fp, "mk_fp": self.mk_fp, "sig": sig, "old": old, "body": body,
               "lines": lines, "ret": self.head[0], "args": self.head[1:], "vars": [],
               "calls": [], "padded": self.f.padded and not self.f.opt.align,
               "inits": [(*at, n) for n, at in self.inits.values()],
               "unsaid": self.unsaid, "mods": self.mods, "heads": sorted(self.heads),
               "capitals": sorted(self.f.capitals),
               "lib": {self.cname(s): f.files if hasattr(f, "files") else f[1]
                       for s, f in self.lib.items()}}
        for (key, name), v in sorted(self.used.items(), key=lambda kv: str(kv[0])):
            if key[0] == "g" and key[1] not in self.lib:
                out["vars"].append((name, key[1], v[0], self.still(v[4], memo),
                                    "twice" if key[1] in self.both else key[1] in self.segs))
        for sym, name in sorted(self.takes.items(), key=lambda kv: kv[1]):
            if sym in self.lib:
                continue
            c = self.cells.get(("ret", sym))
            ret = self.still(self.scalar(c), memo) if c is not None and c.sz else None
            known = self.params.get(sym) is not None
            out["calls"].append((name, sym, ret, [self.still(t, memo) for t in self.ptypes(sym)]
                                 if known else None, sym in self.loose, sym in self.params,
                                 {x.f.near for x in self.protos.get(sym, ())}))
        return out

    def still(self, t, memo):
        """a type that needs nothing else of this function; memo {id of a Struct: its copy}"""
        if t is None:
            return None
        if t.k == "fn":
            if t.st is None:
                return T("fn", to=self.still(t.to, memo), n=tuple(self.still(p, memo)
                                                                  for p in t.n or ()))
            r, args = self.cells.get(("ret", t.st.key)), ()
            if self.fnargs(t):
                args = tuple(self.still(p, memo) for p in self.ptypes(("*", t.st.find().key)))
            return T("fn", to=VOID if r is None or not r.sz else
                     self.still(self.scalar(r), memo), n=args)
        if t.k == "struct" and t.st.said:
            return t
        if t.k == "struct":
            new = memo.get(id(t.st))
            if new is None:
                new = memo[id(t.st)] = Struct(t.st.name)
                new.size, new.bits, new.rec = t.st.size, t.st.bits, bool(t.st.rec)
                new.fields = [(o, n, self.still(f, memo)) for o, n, f in t.st.fields]
            return T("struct", st=new)
        return T(t.k, t.sz, t.u, to=self.still(t.to, memo), n=t.n, far=t.far)

    def order_structs(self):
        """the structs the C names, each after those it contains"""
        done, out, busy = set(), [], set()

        def visit(t):
            whole = True                     # needed for more than its name
            while t is not None and t.k in ("ptr", "arr"):
                t, whole = t.to, whole and t.k == "arr"
            if t is not None and t.k == "struct" and not t.st.said and (
                    whole or t.st.rec is None or t.st.name in self.touched):
                go(t.st)

        def go(st):
            if st.name in done or st.name in busy:
                return
            busy.add(st.name)
            for _, _, t in st.fields:
                if t.k != "ptr":
                    visit(t)
            done.add(st.name)
            out.append(st)
            for _, _, t in st.fields:
                visit(t)
        for (key, _), v in sorted(self.used.items(), key=lambda kv: str(kv[0])):
            visit(v[4])
        for _, _, t in self.locals + self.args + [v for g in sorted(self.flocals)
                                                   for v in self.flocals[g]]:
            visit(t)
        for st in self.blobs.values():
            go(st)
        for c in list(self.cells.values()):
            if c.type is not None:
                visit(c.type)
        for a in list(self.areas.values()):
            if a.elem is not None:
                visit(a.elem)
        return out

    def struct_text(self, st):
        out = [f"struct {st.name} {{"]
        at, bits = 0, False
        if st.bits:
            return out + [f"    {'int' if used == 's' else 'unsigned'} "
                          f"{'b' if used else 'pad'}_{s}:{w};"
                          for s, w, used in st.bits] + ["};"]
        for o, name, t in st.fields:
            if o > at and not (o - at == 1 and bits and self.f.opt.align):   # -a: a whole word
                out.append(f"    char pad_{at:x}[{o - at}];")
            if o < at:
                continue
            out.append(f"    {self.decl(t, name)};")
            at = o + t.size()
            bits = t.k == "struct" and bool(t.st.bits)
        if st.size > at:
            out.append(f"    char pad_{at:x}[{st.size - at}];")
        out.append("};")
        return out


_METHOD = {"bf": "field", "bf=": "field", "?": "cond", "&&": "logic", "||": "logic",
           "!": "not", "c": "cmp", "=": "assign", "o=": "update", ",": "comma",
           "z": "wide", "s": "wide", "t": "low", "lo": "low",
           "x": "text", "sgn": "text"}
