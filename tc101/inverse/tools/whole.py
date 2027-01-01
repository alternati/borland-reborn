"""The functions of an object, and its data, as one C file (docs/DECOMPILER.md, "The whole file").

    w = whole(ob, opts)                # Whole: text, verdict, funcs, data, why

decompile.py gives a C for each function, each with its own idea of the variables and of what it
calls.  Here each variable gets one type and each function one prototype (settle), the data is
defined with its values, in the order of its addresses, and the file is compiled whole and
compared with the object, all of it (Judge).  Where a function sees something else than the
file's type, it is first tried as the file says; if that gives other bytes, a cast at that name.

It is apart from cgen.py because it starts where that ends: from the pieces of exact functions
(Gen.pieces), not from code."""
import argparse
import re
import sys
from pathlib import Path

import cgen
import decompile
import dictlib
import objview
from cgen import CHAR, INT, UCHAR, VOID, Struct, T

ROUNDS = 60                                  # compiles of the whole file, at most
PLACES = 40                                  # where strings may begin, tried by compiling
SIGNIFICANT = 32                             # letters of a name that TCC tells apart
NOTE = "/* type unknown */"


LITERALS = "strings", "constants"
VERDICTS = ("IDENTICAL", "FUNCTIONS", "JOINED", "HOLES", "ASSEMBLER", "PARTIAL")
REPAIRS = 60                                 # declarations put in another form, at most


class Line(str):
    """a line of the file that declares something: of, ("item", "extern", "function" or
    "struct", its name)"""

    @classmethod
    def all(cls, text, *of):
        out = [cls(s) for s in text.split("\n")]
        for s in out:
            s.of = of
        return out


class Shown(cgen.Gen):
    """declarations, away from any function"""

    def __init__(self, ob):
        self.ob, self.opt = ob, ob.opt
        self.far_data, self.far_code = ob.opt.model in "clh", ob.opt.model in "mlh"
        self.f = self                        # Gen asks its function for the options
        self.saids = {}                      # {type of the library written: its header}

    def fnargs(self, t):
        return ", ".join(self.decl(p, "") for p in t.n or ())

    def is_cdecl(self, name):
        return self.ob.is_cdecl(name)


class Types:
    """the structs of all the functions, each once: the same members, one name.  s1, s2... keep
    their names, t1, t2... are numbered anew over the file"""

    def __init__(self):
        self.by, self.all = {}, {}           # {what it looks like: Struct}, {name: Struct}
        self.shared = {}                     # {name: s1, s2...}
        self.memo = {}

    def look(self, st, seen=()):
        """what a struct looks like, whatever its name"""
        if st.said or st.rec:
            return st.said or st.name
        if id(st) in seen:
            return f"^{len(seen) - seen.index(id(st))}"
        return repr((st.size, st.bits, [(o, n, self.key(t, seen + (id(st),)))
                                        for o, n, t in st.fields]))

    def key(self, t, seen=()):
        if t is None:
            return "?"
        if t.k == "struct":
            return self.look(t.st, seen)
        return f"{t.k} {t.sz} {t.u} {t.far} {t.n if t.k == 'arr' else ''}" + (
            "(" + self.key(t.to, seen) + ")" if t.to else "") + (
            str([self.key(p, seen) for p in t.n]) if t.k == "fn" and t.n else "")

    def one(self, st):
        """the file's Struct for one of a function's"""
        new = self.memo.get(id(st))
        if new is None:
            k = self.look(st)
            new = self.by.get(k)
            if new is None:
                name = st.name if st.rec else f"t{1 + sum(not s.rec for s in self.by.values())}"
                new = self.by[k] = self.all[name] = Struct(name)
                new.size, new.bits, new.rec = st.size, st.bits, st.rec
            self.memo[id(st)] = new
            if not new.fields:
                new.fields = [(o, n, self.of(t)) for o, n, t in st.fields]
            self.keep = getattr(self, "keep", []) + [st]
        return new

    def of(self, t):
        """a function's type as the file's"""
        if t is None:
            return None
        if t.k == "struct" and t.st.said:
            return t
        if t.k == "struct":
            return T("struct", st=self.one(t.st))
        n = tuple(self.of(p) for p in t.n) if t.k == "fn" and t.n else t.n
        return T(t.k, t.sz, t.u, to=self.of(t.to), n=n, far=t.far)


class Part:
    """an exact function in the file: views {C name: how it sees it}, casts: the names that it
    writes with a cast"""

    def __init__(self, f, r, types):
        self.f, self.name, self.p = f, f.name, r.parts
        self.casts, self.views, self.fixed = set(), {}, set()
        self.names = {}                      # {C name: (symbol, offset)}
        p, new = self.p, {}
        for st in p["structs"]:
            new[st.name] = types.one(st).name
        self.ret, self.args = types.of(p["ret"]), [types.of(t) for t in p["args"]]
        for name, sym, off, t, far in p["vars"]:
            self.views[name] = ("var", types.of(t), far)
            self.names[name] = sym, off
        for name, sym, ret, args, loose, known, near in p["calls"]:
            self.views[name] = ("fn", types.of(ret), None if args is None else
                                [types.of(t) for t in args], loose, near)
            self.names[name] = sym, 0
        self.new = {k: v for k, v in new.items() if k != v}

    def rename(self, line):
        """the file's names of the structs"""
        if self.new:
            line = _code(line, lambda s: re.sub(
                r"\bstruct (\w+)\b", lambda m: "struct " + self.new.get(m[1], m[1]), s))
        return line


def _code(line, change):
    """change the C of a line that is not in quotes"""
    return "".join(s if k % 2 else change(s) for k, s in
                   enumerate(re.split(r"""("(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*')""", line)))


class Item:
    """something of the data: seg, from off to end, name in C, sym its public name or None, type,
    part: (the item it is a part of, offset) when a function points into another; init: a
    function's, the values a local array begins with"""

    def __init__(self, seg, off, sym=None, name=None):
        self.seg, self.off, self.end, self.sym, self.name = seg, off, off, sym, name
        self.type, self.unknown, self.init, self.far = None, False, None, False
        self.text = False                    # strings or numbers of another file, before variables
        self.place = self.refd = 0           # how many functions come before it; is it used there?
        self.pad = 0


class Whole:
    """text, why [text], causes {short text: how many}, and the verdicts:

    - verdict, of the file: IDENTICAL, nothing of what Facts compares differs; FUNCTIONS, every
      function is exact, the data is not the same; JOINED, the same, because the object is of two
      files or more; HOLES, every function is exact or a hole, and so is the data; ASSEMBLER,
      all the functions are holes; PARTIAL, some function is not exact, and none of these;
    - holes {name: [what shows it]}: the functions that are not C that TCC compiled
      (Func.foreign).  One that is only not exact is not among them;
    - forms {(kind, name): [level, why]}: the declarations that did not compile as they were;
    - funcs {name: (EXACT, NEAR or INCOMPLETE, why)}, in the file, not alone;
    - data [(segment, offset, size, name, verdict)]: SAME, MOVED (right, at another place) or
      DIFFERS;
    - names {public of the object: its name in the text}: those that had to have another for _BSS
      to be in order (sort_bss).  The text and what it compiles to have the new names, all the
      rest here the object's.  Given as the argument names, from join_names(), those and no
      others are used, for what is defined here and for what is not"""

    def __init__(self, ob, opts, budget=decompile.BUDGET, results=None, names=None,
                 prefer=None):
        self.ob, self.opts, self.budget = ob, [o for o in opts if o], budget
        self.told = names is not None        # are the names given?
        self.names, self.back = {}, {}
        if names:
            self.tell(names)
        self.orig = Facts(ob.obj)
        decompile.with_headers(ob)
        self.results = results or {n: self.alone(n) for n in ob.funcs}
        ob.capitals.update(n for r in self.results.values() if r.parts for n in r.parts["capitals"])
        self.show, self.types = Shown(ob), Types()
        self.compiles, self.why, self.causes = 0, [], {}
        self.left = {n: r for n, r in self.results.items()
                     if r.verdict != "EXACT" or not r.parts}
        self.parts = {n: Part(ob.funcs[n], r, self.types) for n, r in self.results.items()
                      if n not in self.left}
        self.order = list(ob.funcs)
        self.file = next((s[:-5] for s in ob.obj.segments if s.endswith("_TEXT") and s[:-5]),
                         "T")
        self.prefer = dict(prefer or {})     # {C name of a variable: the key of its type}
        self.asked = prefer is None          # are they to be looked for?
        self.rename, self.tents = {}, []     # {C name of a static: another that sorts right}
        self.holes = {n: how for n in self.left for how in [ob.funcs[n].foreign()] if how}
        self.forms, self.message = {}, ""
        self.bare = set()                    # functions left out that cannot have a stub either
        self.run()

    def alone(self, n):
        return decompile.decompile(self.ob, n, self.opts, self.budget)

    # -- types

    def cname(self, sym):
        return self.show.cname(sym)

    def say(self, name):
        """a C name as the text has it"""
        return self.rename.get(name, name)

    def tell(self, names):
        """take the new names of publics and externals: {symbol: new symbol}"""
        o = self.ob.obj
        here = {*o.publics, *o.externals}
        bad = names_wrong(names, here)
        if bad:
            raise ValueError("names: " + "; ".join(bad))
        self.names = {s: n for s, n in sorted(names.items()) if s in here}
        self.back = {n: s for s, n in self.names.items()}

    def read(self, data):
        """the object that a text of the file compiles to, with the original's names: through the
        map and only so.  A thing that keeps a name that the map changes is another thing"""
        o = dictlib.ObjFix(data)
        if self.names:
            def was(s):
                return self.back.get(s) or ("?" + s if s in self.names else s)
            o.publics = {was(s): v for s, v in o.publics.items()}
            o.externals = [was(s) for s in o.externals]
            for fs in o.fixups.values():
                for f in fs:
                    if f.target[0] == "E":
                        f.target = "E", was(f.target[1]), f.target[2]
        return o

    def weight(self, t):
        """how much a type tells"""
        if t.k == "arr":
            return self.weight(t.to) + 0.5 if t.to != CHAR else 0
        if t.k == "struct":
            return 7 if t.st.said else 6 if t.st.rec else 5
        if t.k == "ptr":
            to = t.to
            return 3 if to is None or to.k in ("int", "void") and to.sz < 2 else \
                4.5 if to.k == "struct" and (to.st.rec or to.st.said) else 4
        return 4 if t.k == "fp" else 1 if t.u else 0

    def best(self, views, first=None):
        """[type], the one that says most and that most functions see, first; before it, that with
        the key first"""
        seen = {}
        for t in views:
            seen.setdefault(self.types.key(t), []).append(t)
        return [v[0] for k, v in sorted(seen.items(), key=lambda kv: (
            kv[0] != first, -self.weight(kv[1][0]) - 1.5 * len(kv[1]).bit_length(), kv[0]))]

    def settle(self):
        """one type for each variable, one prototype for each function"""
        ob = self.ob
        seen, calls = {}, {}
        for p in self.parts.values():
            for name, v in p.views.items():
                (seen if v[0] == "var" else calls).setdefault(name, []).append((p, v))
        self.vars, self.externs, self.protos = {}, {}, {}
        self.include([p.p for p in self.parts.values()])
        for name, vs in seen.items():
            sym, off = vs[0][0].names[name]
            at = ob.absolute(sym, off)
            types = self.best([v[1] for _, v in vs], self.prefer.get(name))
            if self.header(name):
                self.externs[name] = self.types.of(self.header(name)[0]), False, sym
            elif at is None:
                self.externs[name] = types[0], any(v[2] for _, v in vs), sym
            else:
                hows = {v[2] for _, v in vs}
                self.vars[name] = at, types, "twice" if "twice" in hows else True in hows
        for name, vs in calls.items():
            sym = vs[0][0].names[name][0]
            self.protos[name] = self.given_proto(sym, name) if self.header(name) else \
                (sym, *self.proto(sym, [v for _, v in vs]))
        for n, p in self.parts.items():      # what is defined here is as it is defined
            name = self.cname(n)
            used = [v[1] for _, v in calls.get(name, ()) if v[1] is not None]
            if p.ret.k == "void" and used:
                p.ret = self.best(used)[0]
            self.protos[name] = n, p.ret, None if p.p["old"] else p.args, False, self.reach(n)
        for n in self.left:                  # as the calls to it show it
            self.protos.setdefault(self.cname(n), (n, INT, None, False, self.reach(n)))

    def include(self, pieces):
        """heads: the headers that the functions want"""
        h = self.ob.headers if self.parts else None
        self.heads = h.cover([f for p in pieces for f in p["lib"].values()],
                             {x for p in pieces for x in p["heads"]},
                             cgen.barred(self.ob, self.cname)) \
            if h is not None and any(p["lib"] or p["heads"] for p in pieces) else []

    def header(self, name):
        """what a header of the file declares name as: Func, (type, files) or None"""
        h = self.ob.headers if self.heads else None
        f = h and (h.funcs.get(name) or h.vars.get(name))
        return f if f and set(self.heads) & set(f.files if hasattr(f, "files") else f[1]) else None

    def given_proto(self, sym, name):
        f = self.header(name)
        return sym, self.types.of(f.ret), None if f.args is None else \
            [self.types.of(t) for t in f.args], f.loose, set()

    def reach(self, n):
        """near or far, of a function that is not what the model says"""
        f = self.ob.funcs[n]
        return set() if not f.ins or f.far == self.show.far_code else {
            False if f.far else "near"}

    def proto(self, sym, vs):
        """(result, arguments or None, are there more?, how it is called), from the calls"""
        rets = [v[1] for v in vs if v[1] is not None]
        ret = self.best(rets)[0] if rets else VOID
        near = set().union(*(v[4] for v in vs))
        known = [v for v in vs if v[2] is not None]
        if not known:
            return (INT if not rets else ret), None, False, near
        sizes = [tuple(t.size() if t.size() > 1 else 2 for t in v[2]) for v in known]
        n = max(set(sizes), key=lambda s: (sizes.count(s), -len(s), s))
        known = [v for v, s in zip(known, sizes) if s == n]
        args = [self.best([v[2][k] for v in known])[0] for k in range(len(n))]
        return ret, args, any(v[3] for v in known), near

    def agrees(self, part, name):
        """does a function see a name as the file declares it?"""
        if part.views[name][0] == "var" and name not in self.externs and name not in self.where:
            return True                      # nothing to say it with
        v, key = part.views[name], self.types.key
        if v[0] == "fn":
            if name not in self.protos:
                return True
            _, ret, args, loose, _ = self.protos[name]
            return (v[1] is None or key(v[1]) == key(ret)) and loose == v[3] and (
                v[2] is None) == (args is None) and (
                args is None or list(map(key, args)) == list(map(key, v[2])))
        if name in self.externs:
            return key(self.externs[name][0]) == key(v[1])
        it, off = self.where[name]
        t, u = v[1], it.type
        return off == 0 and (key(t) == key(u) or t.k == u.k == "arr" and key(t.to) == key(u.to))

    # -- data

    def lay(self):
        """the Items of each segment of data, in order; where {C name: (Item, offset in it)}"""
        ob = self.ob
        self.items, self.where = {}, {}
        inits = {}
        for n, p in self.parts.items():
            for seg, off, size in p.p["inits"]:
                inits[seg, off] = n, size
        for seg, data in ob.obj.segments.items():
            if ob._is_code(seg) or not len(data):
                continue
            end = self.pools.get(seg, len(data))
            starts = {}
            for off, sym in ob.pubs.get(seg, ()):
                starts.setdefault(off, Item(seg, off, sym, self.cname(sym)))
            for name, (at, types, far) in sorted(self.vars.items(), key=lambda kv: kv[1][0]):
                if at[0] == seg and at[1] not in starts and at[1] < end:
                    starts[at[1]] = Item(seg, at[1], None, name)
            for (s, off), (n, size) in inits.items():
                if s == seg:
                    it = starts[off] = Item(seg, off)
                    it.init, it.end = n, off + size
            for off in sorted(ob.strings) if seg == ob.home else ():
                if ob.listed(seg, off) and off not in starts:
                    it = starts[off] = Item(seg, off)
                    it.text, it.end = True, data.find(b"\0", off) + 1
            for off, n in ob.constants.items() if seg == ob.home else ():
                it = starts[off] = Item(seg, off)
                it.text, it.end = True, off + n
            for off, how in ob.refs(seg).items():    # only data points there
                if off < end and "d" in how and off not in starts:
                    starts[off] = Item(seg, off, None, f"{_low(seg)}_{off:x}")
            lst = [starts[o] for o in sorted(starts) if o < end]
            out, at = [], 0
            for k, it in enumerate(lst):
                if it.text:
                    if out and out[-1].text and it.off <= at:
                        out[-1].end = at = max(at, it.end)
                        continue
                    if out and it.off < at:
                        continue
                if out and it.off < at:      # inside a struct, or what a function begins with
                    if it.init or out[-1].init or it.sym:
                        self.fault("data that lies across other data",
                                   f"{_low(seg)}_{it.off:x} lies across "
                                   f"{out[-1].name or out[-1].init}")
                        continue
                    self.where[it.name] = out[-1], it.off - out[-1].off
                    continue
                if it.off > at:
                    out.append(self.rest(seg, at, it.off))
                top = lst[k + 1].off if k + 1 < len(lst) else end
                if not it.init and not it.text:
                    self.shape(it, top, end, [x for x in lst[k + 1:] if x.off < it.off + 512])
                    self.where[it.name] = it, 0
                out.append(it)
                at = it.end
            if at < end:
                out.append(self.rest(seg, at, end))
            self.items[seg] = out
            for name, (at, _, _) in self.vars.items():
                if at[0] == seg and name not in self.where and out:
                    near = min((x for x in out if x.name), default=None, key=lambda x: abs(
                        x.off - objview._s16(at[1])))    # before the first, or after the last
                    if near is not None:
                        self.where[name] = near, objview._s16(at[1]) - near.off
        self.pads()
        self.pointers()
        for lst in self.items.values():      # what did not compile keeps its other form
            for it in lst:
                self.reform(it)

    def pointers(self):
        """a table that no function tells the type of: pointers to what is there; and bytes that a
        char * of the data points to, chars"""
        spots = {(s, it.off): it for s, lst in self.items.items() for it in lst if it.name}
        w = self.show
        for seg, lst in self.items.items():
            for it in lst:
                t = it.type if it.type is not None else VOID
                one = t.to if t.k == "arr" else t
                fixes = [f for f in self.ob.obj.fixups[seg] if it.off <= f.off < it.end]
                if it.unknown and one.k == "struct" and fixes:
                    it.type = self.told_by(one.st, fixes, it.off, spots)
                if one.k != "ptr" or not fixes or it.init or it.text:
                    continue
                to = [spots.get(f.target[1:]) if f.target[0] != "E" else None for f in fixes]
                if one.to is not None and same_byte(one.to):
                    for x in to:
                        y = x.type.to if x is not None and x.unknown and x.type.k == "arr" else None
                        if y is UCHAR and not one.to.u and max(
                                self.ob.obj.segments[x.seg][x.off:x.end]) < 128:
                            x.type = T("arr", to=CHAR, n=x.type.n)
                if not it.unknown:
                    continue
                if all(f.target[1:] in self.ob.starts or f.target[0] == "E" and
                       self.cname(f.target[1]) in self.protos for f in fixes) and (
                           one.sz == 4) == w.far_code:
                    new = T("ptr", one.sz, to=T("fn", to=VOID), far=w.far_code)
                else:
                    keys = {self.types.key(x.type.to if x.type.k == "arr" else x.type)
                            for x in to if x is not None}
                    if None in to or len(keys) != 1:
                        continue
                    new = T("ptr", one.sz, to=to[0].type.to if to[0].type.k == "arr" else
                            to[0].type, far=one.far)
                it.type = T("arr", to=new, n=t.n) if t.k == "arr" else new

    def told_by(self, st, fixes, off, spots):
        """the struct of plain(), at off, with each address a pointer to what is there"""
        to, new = {}, Struct("")
        for f in fixes:
            x = spots.get(f.target[1:]) if f.target[0] != "E" else None
            if x is not None and not x.init and not x.text:
                to[f.off - off] = x.type.to if x.type.k == "arr" else x.type
            elif f.target[1:] in self.ob.starts and (f.size == 4) == self.show.far_code:
                to[f.off - off] = T("fn", to=VOID)
        new.fields = [(o, n, T("ptr", t.sz, to=to[o], far=t.far) if t.k == "ptr" and o in to
                       else t) for o, n, t in st.fields]
        new.size = st.size
        return T("struct", st=self.types.one(new))

    def reform(self, it):
        """an item whose declaration does not compile: 1, bytes and addresses; 2, bytes alone"""
        level = self.forms.get(("item", it.name), (0,))[0]
        if level and level != "float":
            n = it.end - it.off
            it.unknown = True
            it.type = self.plain(it.seg, it.off, it.end) if level == 1 else \
                T("arr", to=UCHAR, n=n) if n > 1 else UCHAR
        elif level:
            it.type = T("fp", 8 if it.end - it.off == 8 else 4)

    def repair(self, of, message):
        """put a declaration that does not compile in another form, or leave it out.  Is there one
        left to try?"""
        if of is None or len(self.forms) >= REPAIRS:
            return False
        kind, name = of
        level, why = self.forms.get(of, (0, message))
        level = 3 if level == "float" else level + 1
        if level > 3:
            return False
        if kind == "item":
            it = next((x for lst in self.items.values() for x in lst if x.name == name), None)
            if it is None:
                return False
            if level == 1 and self.types.key(it.type) == self.types.key(
                    self.plain(it.seg, it.off, it.end)):
                level = 2
        elif kind == "extern":
            if level == 1:
                self.externs[name] = T("arr", to=CHAR, n=None), *self.externs[name][1:]
            else:
                level = 3
        elif kind == "function":
            if level == 1 and self.protos[name][2] is not None:
                self.protos[name] = self.protos[name][0], INT, None, False, self.protos[name][4]
            else:
                level = 3
        elif level == 1:                     # a struct: as many bytes
            st = self.types.all[name]
            st.fields, st.bits = [(0, "a_0", T("arr", to=UCHAR, n=max(st.size, 1)))], None
        else:
            level = 3
        self.forms[of] = level, why
        if kind == "item":
            self.reform(it)
        return True

    def gone(self, *of):
        """was a declaration left out?"""
        return self.forms.get(of, (0,))[0] == 3

    def rest(self, seg, a, b):
        it = Item(seg, a, None, f"{_low(seg)}_{a:x}")
        it.end, it.unknown = b, True
        it.type = self.plain(seg, a, b)
        return it

    def plain(self, seg, a, b):
        """bytes; and addresses, where the object has them"""
        fixes = [f for f in self.ob.obj.fixups[seg] if a <= f.off < b]
        if not fixes:
            return T("arr", to=UCHAR, n=b - a) if b - a > 1 else UCHAR
        w = max(f.size for f in fixes)
        ptr = T("ptr", w, to=CHAR, far=w == 4)
        off = {f.off for f in fixes}
        data = self.ob.obj.segments[seg]
        if (b - a) % w == 0 and all((o - a) % w == 0 for o in off) and not any(
                any(data[o:o + w]) for o in range(a, b, w) if o not in off):
            n = (b - a) // w
            return ptr if n == 1 else T("arr", to=ptr, n=n)
        st, at = Struct(""), a
        for f in fixes:
            if f.off > at:
                st.fields.append((at - a, f"a_{at - a:x}", T("arr", to=UCHAR, n=f.off - at)))
            st.fields.append((f.off - a, f"p_{f.off - a:x}",
                              T("ptr", f.size, to=CHAR, far=f.size == 4)))
            at = f.off + f.size
        if at < b:
            st.fields.append((at - a, f"a_{at - a:x}", T("arr", to=UCHAR, n=b - at)))
        st.size = b - a
        return T("struct", st=self.types.one(st))

    def shape(self, it, top, end, later):
        """the type and the end of an item that has from it.off to top for itself, or more when
        what comes later is a part of it"""
        name = it.name
        _, types, it.far = self.vars.get(name, (None, [], False))
        gap = top - it.off
        even = "BSS" in it.seg or self.ob.opt.align
        for t in types:
            if even and it.off % 2 and self.evened(t):
                continue                     # only char and its arrays are at odd places
            one = t.to if t.k == "arr" else t
            odd = int(self.ob.opt.align and one.k == "struct" and one.size() % 2)
            if odd and (t.k == "arr" or gap <= t.size() or self.ob.obj.segments[it.seg][
                    it.off + t.size()]):
                continue                     # -a gives it one byte more, which is not there
            if t.k == "arr":
                w = max(t.to.size(), 1)
                if gap // w == 0:
                    continue
                t = T("arr", to=t.to, n=gap // w)
            elif t.size() > gap:             # what comes later is a part of it?
                if it.off + t.size() > end or any(
                        x.sym or x.init for x in later if x.off < it.off + t.size()):
                    continue
            elif t.k == "struct" and t.size() < gap and gap - t.size() > 1 and \
                    not self.used_twice(t.st):
                t.st.size = gap              # members that no function of this file uses
            if t.size() and self.holds(t, it.seg, it.off):
                w = t.size()
                if "BSS" in it.seg and gap - w > 1 and gap % w == 0 and t.k != "struct":
                    t = T("arr", to=t, n=gap // w)   # nobody uses the rest of it
                it.type, it.end = t, it.off + t.size() + odd
                return
        it.type, it.end, it.unknown = self.plain(it.seg, it.off, top), top, not (
            types and even and it.off % 2)

    def used_twice(self, st):
        """is a struct the type of more than one thing?"""
        n = 0
        for _, types, _ in self.vars.values():
            n += any(self.has(t, st) for t in types)
        return n > 1 or any(self.has(t, st) for p in self.parts.values()
                            for t in [p.ret, *p.args]) or \
            any(self.has(t, st) for t, _, _ in self.externs.values()) or \
            any(self.has(f, st) for s in self.types.all.values() for _, _, f in s.fields)

    @staticmethod
    def has(t, st):
        while t is not None:
            if t.k == "struct":
                return t.st is st
            t = t.to
        return False

    def holds(self, t, seg, off):
        """is there a pointer in a t wherever the object has an address?"""
        fixes = {f.off - off: f.size for f in self.ob.obj.fixups[seg]
                 if off <= f.off < off + t.size()}
        return not fixes or all(any(o == p and z == q for p, q in self.leaves(t, max(fixes) + 1))
                                for o, z in fixes.items())

    def leaves(self, t, top, at=0):
        """(offset, size) of the pointers of a type"""
        if t.k == "ptr":
            yield at, t.sz
        elif t.k == "arr":
            for k in range(t.n or 0):
                if k * t.to.size() < top - at + t.to.size():
                    yield from self.leaves(t.to, top, at + k * t.to.size())
        elif t.k == "struct" and not t.st.bits:
            for o, _, f in t.st.fields:
                yield from self.leaves(f, top, at + o)

    def pads(self):
        """a byte that TCC leaves to begin the next thing at an even place is not one of ours"""
        for seg, lst in self.items.items():
            data, out = self.ob.obj.segments[seg], []
            even = "BSS" in seg or self.ob.opt.align
            for k, it in enumerate(lst):
                nxt = lst[k + 1] if k + 1 < len(lst) else None
                big = nxt is not None and (nxt.init or nxt.text or self.evened(nxt.type))
                if even and it.off % 2 and it.end - it.off == 1 and it.unknown and not it.sym \
                        and big and not data[it.off] and out and not self.pointed(it):
                    out[-1].pad = 1
                    continue
                out.append(it)
            self.items[seg] = out

    def evened(self, t):
        """does TCC lay it out at an even place, where it does so?  All but char and its arrays"""
        return self.evened(t.to) if t.k == "arr" else t.k == "struct" or t.size() > 1

    def pointed(self, it):
        return any(o == it.off for o in self.ob.refs(it.seg))

    # -- what the data holds

    def address(self, target, want, add=0, code=False):
        """C for the address that a fixup of the data gives, in a pointer of type want.  add: what
        the bytes of a far one add to an external name; code: a near address that is not of DGROUP"""
        kind, name, off = target
        ob = self.ob
        if kind == "E":
            c = self.cname(name)
            off += add
            if c not in self.externs and c not in self.protos and self.header(c):
                if hasattr(self.header(c), "files"):
                    self.protos[c] = self.given_proto(name, c)
                else:
                    self.externs[c] = self.types.of(self.header(c)[0]), None, name
            if c not in self.externs and c not in self.protos and (code or want.to is not None and
                                                                  want.to.k == "fn"):
                self.protos[c] = name, VOID, None, False, {"near"} if code else set()
                want = T("ptr", want.sz, to=T("fn", to=VOID), far=want.far) if want.to is None \
                    or want.to.k != "fn" else want
                return f"({self.show.decl(want, '')}){c}" if not off else None
            if c not in self.externs and c not in self.protos:
                self.externs[c] = T("arr", to=CHAR, n=None), None, name
            if c in self.protos:
                return c if not off else None
            t = self.externs[c][0]
            return self.point(self.say(c), t, objview._s16(off), want)
        if (name, off) in ob.starts:
            c = self.cname(ob.starts[name, off])
            return c if want.to is not None and want.to.k == "fn" else \
                f"({self.show.decl(want, '')}){c}"
        if ob._is_code(name):
            return None
        if off >= self.pools.get(name, 1 << 16) or ob.listed(name, off):
            data = ob.obj.segments[name]
            e = data.find(b"\0", off)
            return cgen.Gen.quoted(bytes(data[off:e])) if e >= 0 else None
        for it in self.items.get(name, ()):
            if it.off <= off < max(it.end, it.off + 1) and it.name:
                return self.point(self.say(it.name), it.type, off - it.off, want)
        return None

    def point(self, name, t, off, want):
        same = self.types.key
        w = max(t.to.size(), 1) if t.k == "arr" else 0
        if t.k == "arr" and want.to is not None and same(t.to) == same(want.to) and off % w == 0:
            return name if not off else f"{name} + {off // w}" if off > 0 else \
                f"{name} - {-off // w}"
        amp = name if t.k == "arr" else "&" + name
        if not off and want.to is not None and same(t) == same(want.to):
            return amp
        cast = self.show.decl(want, "")
        if not off:
            return f"({cast}){amp}"
        text = f"(char *){amp} {'+' if off > 0 else '-'} {abs(off)}"
        return text if want.to is not None and same(want.to) == same(CHAR) else \
            f"({cast})({text})"

    def value(self, t, seg, off):
        """the initialiser of a t that holds what is at seg:off, or None"""
        ob = self.ob
        raw = bytes(ob.obj.segments[seg][off:off + t.size()])
        if t.k == "int":
            v = int.from_bytes(raw, "little", signed=not t.u)
            if t.sz == 4:
                return f"{v}{'UL' if t.u else 'L'}" if v != -1 << 31 else "0x80000000L"
            return "-32767 - 1" if v == -32768 else f"{v}" + "U" * (v > 32767)
        if t.k == "fp":
            got = cgen.decimals(raw, t.size())
            return got[0] if got else None
        if t.k == "ptr":
            f = ob.fixat[seg].get(off)
            if f is not None:
                add = int.from_bytes(raw[:2], "little") if f.size == 4 else 0    # ObjFix has
                return self.address(f.target, t, add,                            # a near one's
                                    f.size == 2 and not f.group and self.orig.groups)
            v = int.from_bytes(raw, "little")
            return "0" if not v else f"({self.show.decl(t, '')})0x{v:X}{'L' * (t.sz == 4)}"
        if t.k == "arr":
            if t.to.k == "int" and t.to.sz == 1 and not t.to.u:
                n = len(raw.rstrip(b"\0"))
                if n and all(32 <= c < 127 or c in (9, 10, 13) for c in raw[:n]) and \
                        sum(c >= 32 for c in raw[:n]) > n / 2:
                    return cgen.Gen.quoted(raw[:n])
            w = t.to.size()
            vals = [self.value(t.to, seg, off + k * w) for k in range(t.n)]
            if None in vals:
                return None
            while len(vals) > 1 and vals[-1] == vals[-2] == "0":
                vals.pop()                   # zeros at the end say themselves
            return _wrap(vals)
        if t.k == "struct":
            if t.st.bits:
                v = int.from_bytes(raw, "little")
                return _wrap([str(v >> s & (1 << w) - 1) for s, w, _ in t.st.bits])
            vals, at, bits = [], 0, False
            for o, _, f in t.st.fields:
                if o > at and not (o - at == 1 and bits and ob.opt.align):   # as struct_text()
                    vals.append(self.value(T("arr", to=CHAR, n=o - at), seg, off + at))
                vals.append(self.value(f, seg, off + o))
                at, bits = o + f.size(), f.k == "struct" and bool(f.st.bits)
            if t.st.size > at:
                vals.append(self.value(T("arr", to=CHAR, n=t.st.size - at), seg, off + at))
            return None if None in vals else _wrap(vals)
        return None

    # -- the text

    def declared(self, it, near=""):
        name = self.say(it.name)
        far = "far " if it.seg not in (self.ob.home, "_BSS") and self.ob.opt.model != "h" else ""
        conv = self.show.convention(it.sym) if it.sym else ""
        return self.show.decl(it.type, near + far + conv + name)

    def ahead(self, it):
        """an item declared before its definition.  In the huge model extern makes it one that is
        reached by its segment, for all that comes after, and near does not (cdecl.c:1509-1515;
        csymtab.c, DECLARE_SYMBOL, keeps what the declarations before said)"""
        if self.ob.opt.model != "h":
            return f"{'extern ' if it.sym else 'static '}{self.declared(it)};"
        if not it.far:
            return f"{'extern' if it.sym else 'static'} " + self.declared(it, "near ") + ";"
        text = f"extern {self.declared(it)};"
        if it.far == "twice":                # t[i] by DS: see cgen.Gen.twice
            text += f"\nextern {self.declared(it, 'near ')};"
        return text

    def view(self, part, name):
        """a cast of a name to what the function sees"""
        v = part.views[name]
        to = self.say(name)
        show = self.show
        if v[0] == "fn":
            sym = part.names[name][0]
            args = "" if v[2] is None else ", ".join(
                [show.decl(t, "") for t in v[2]] + ["..."] * v[3]) or "void"
            near = "near" in v[4] and show.far_code
            far = v[4] & {False} and not show.far_code
            mod = "near " if near else "far " if far else ""
            ret = v[1] if v[1] is not None else INT if v[2] is None else VOID
            # a pointer to an f() or to a near one is not to a pascal function, even under -p
            mod += show.convention(sym) or "pascal " * self.ob.opt.pascal
            # without the * the declaration still says how many arguments the call pops; with it a
            # static function gets a name in the object under -Y
            known = self.protos[name][2]
            star = "*" * (known is not None and (v[2] is None or len(v[2]) > len(known)))
            return "fn", f"({star}({show.decl(ret, f'({mod}*)({args})')}){to})"
        t, far = v[1], v[2] or show.far_data
        k, u = 0, None
        if name in self.where:
            it, k = self.where[name]
            to, u = self.say(it.name), it.type
        else:
            u = self.externs[name][0]
        base = to if u.k == "arr" else "&" + to
        if k:
            base = f"((char {'far ' if far and not show.far_data else ''}*){base} + {k})"
        ptr = T("ptr", 4 if far else 2, to=t.to if t.k == "arr" else t, far=bool(far))
        text = f"(({show.decl(ptr, '')}){base})"
        return ("arr", text) if t.k == "arr" else ("var", text)

    def body(self, part):
        """a function's lines, with the file's names and its casts"""
        p, swap = part.p, {}
        for name in part.views:
            if name in part.casts:
                swap[name] = self.view(part, name)
            elif name in self.rename:
                swap[name] = "name", self.rename[name]
        rx = swap and re.compile(r"(?<![\w.>])(" + "|".join(map(re.escape, sorted(
            swap, key=len, reverse=True))) + r")\b(\s*\(|\.)?")

        def one(m):
            kind, text = swap[m[1]]
            tail = m[2] or ""
            if kind == "name" or kind == "arr":
                return text + tail
            if kind == "fn":
                return text + tail if tail.endswith("(") else m[0]
            if tail == ".":
                return text + "->"
            return f"(*{text}){tail}"
        out = []
        for line in p["body"] + p["lines"]:
            line = part.rename(line)
            out.append(_code(line, lambda s: rx.sub(one, s)) if rx else line)
        return out

    def signature(self, part):
        """(the first line of a function's definition, its prototype)"""
        p, show, n = part.p, self.show, part.name
        me = self.cname(n)
        static = "" if n in self.ob.obj.publics else "static "
        a = z = p["sig"].index(me + "(") + len(me)
        deep = 0
        while z == a or deep:                # the parameters: void (*f(int a))() has more after
            deep += {"(": 1, ")": -1}.get(p["sig"][z], 0)
            z += 1
        plist = "" if p["old"] else ", ".join(show.decl(t, "") for t in part.args) or "void"
        return tuple(static + show.decl(part.ret, f"{p['mods']}{me}{ps}")
                     for ps in (part.rename(p["sig"][a:z]), f"({plist});"))

    def prototype(self, name):
        sym, ret, args, loose, near = self.protos[name]
        show = self.show
        plist = "" if args is None else ", ".join(
            [show.decl(t, "") for t in args] + ["..."] * loose) or "void"
        mod = ""
        if show.far_code and "near" in near:
            mod = "near "
        elif not show.far_code and False in near:
            mod = "far "
        return show.decl(ret, f"{mod}{show.convention(sym)}{name}({plist})")

    def grouped(self):
        """the C names of -N's own variables that the object has in a group and nothing of the file
        declares.  TCC knows them by itself, but only a declaration, as that of DOS.H, gives the
        group"""
        with_group = {f.target[1] for fs in self.ob.obj.fixups.values() for f in fs
                      if f.group and f.target[0] == "E"} if self.ob.opt.under else set()
        return [c for s, c in (("__stklen", "_stklen"), ("___brklvl", "__brklvl"))
                if s in with_group and c not in self.externs and not self.header(c)]

    def structs(self):
        """the definitions, each after those it contains"""
        out, done = [], set()

        def put(st):
            if st.name in done:
                return
            done.add(st.name)
            for _, _, t in st.fields:
                while t.k == "arr":
                    t = t.to
                if t.k == "struct":
                    put(t.st)
            if not self.gone("struct", st.name):
                out.extend(x for s in self.show.struct_text(st)
                           for x in Line.all(s, "struct", st.name))
        for _, st in sorted(self.types.all.items(), key=lambda kv: (
                kv[0][0], int(kv[0][1:]))):
            if st.fields or st.bits or not st.rec:
                put(st)
        return out

    def compose(self, heads=()):
        """the C of the file; lines: which function each line is of; stubs {function left out:
        an empty one}.  A type of the library that the file's own declarations write, where no
        function asked for a header that has it, brings its header as it does in a function
        (cgen.Gen.assemble), unless the object bars it: the file is put together once more"""
        text = self.composed(heads)
        h, code, again = getattr(self.ob, "headers", None), None, False
        for n, lib in sorted(self.show.saids.items() if h is not None else ()):
            if lib and " " not in n and lib in h.words and lib not in self.heads and \
                    not any(n in h.words[x] for x in self.heads) and \
                    lib not in cgen.barred(self.ob, self.cname):
                code = code or "\n".join(_code(x, lambda c: re.sub(r"/\*.*?\*/", "", c))
                                         for x in text.split("\n"))
                if re.search(rf"\b{n}\b", code):
                    self.heads, again = h.cover([], {*self.heads, lib}), True
        return self.composed(heads) if again else text

    def composed(self, heads):
        out, self.lines, self.stubs = list(heads), {}, {}
        parts = [self.parts[n] for n in self.order if n in self.parts]
        out += [f"#include <{n}>" for n in self.heads]
        dos = "dos.h" in self.heads          # it has them all
        if any(p.p["mk_fp"] for p in parts) and not dos:
            out.append("#define MK_FP(seg, off) ((void _seg *)(seg) + (void near *)(off))")
        if any(p.p["fp"] for p in parts) and not dos:
            out += cgen.FP
        out += [f"extern unsigned {c};" for c in self.grouped()]
        for p in parts:
            out += [s for s in p.p["dos"] if s not in out and not (
                dos and s in cgen.IN_DOS)]
        out.append("")
        vals = {}                            # first: they may name what nothing else does
        for seg, lst in self.items.items():
            for it in lst:
                if "BSS" not in seg and not it.init and not it.text:
                    vals[it.name] = self.value(it.type, seg, it.off)
        out += self.structs()
        for name, (t, far, sym) in sorted(self.externs.items()):
            if t.k == "arr":
                t = T("arr", to=t.to, n=None)
            mod = "far " if far and self.ob.opt.model != "h" else \
                "near " if far is False and self.ob.opt.model == "h" else ""
            conv = self.show.convention(sym) if not sym.startswith("@") else ""
            if not self.gone("extern", name) and not self.header(name):
                d = self.show.decl(t, mod + conv + self.say(name))
                out += Line.all(f"extern {d};", "extern", name)
        heads = {p.name: self.signature(p) for p in parts}
        heads_of = {self.cname(n): h for n, h in heads.items()}
        bss, given = [], [[] for _ in range(len(self.order) + 1)]
        for seg, lst in self.items.items():
            for it in lst:
                if it.init:
                    continue
                if it.text:
                    given[it.place].append(f"/* {it.end - it.off} bytes of {self.what(it)} here, "
                                           "of another file: they are in its functions */")
                    continue
                d, static = self.declared(it), "" if it.sym else "static "
                note = "      " + NOTE if it.unknown else ""
                if self.gone("item", it.name):
                    given[it.place].append(f"/* {it.name}: no C for it compiles */")
                    continue
                if "BSS" in seg:
                    bss.append((it, *Line.all(f"{static}{d};{note}", "item", it.name)))
                    continue
                v = vals[it.name]
                if v is None:
                    self.fault("data that no initialiser gives",
                               f"{it.name}: no initialiser gives it")
                    v = "0"
                given[it.place] += Line.all(f"{static}{d} = {v};{note}", "item", it.name)
                if it.place or it.refd or it.far and self.ob.opt.model == "h":
                    out += Line.all(self.ahead(it), "item", it.name)     # used before it is defined
        rank = {n: k for k, n in enumerate(self.tents)}
        out += [s for _, s in sorted(bss, key=lambda b: rank.get(b[0].name, 0))]
        done = set()
        for n in self.order:
            name = self.cname(n)
            done.add(name)
            if n in heads:
                out.append(heads[n][1])
                self.lines[len(out)] = n
            elif name in self.protos and not self.gone("function", name) and \
                    not self.header(name):
                out += Line.all(f"extern {self.prototype(name)};", "function", name)
        for name in sorted(set(self.protos) - done):
            if not self.gone("function", name) and not self.header(name):
                out += Line.all(f"extern {self.prototype(name)};", "function", name)
        out.append("")
        padded = False
        for k, n in enumerate(self.order):
            out += given[k] + [""] * bool(given[k])
            f, r = self.ob.funcs[n], self.results[n]
            if n not in self.parts:
                out.append(f"/* FUNCTION {n} {f.end - f.start} "
                           f"{r.verdict if n in self.left else 'NEAR'}: "
                           f"{self.short(n).replace('*/', '* /')} */")
                if n in self.holes:
                    out.append(f"/* HOLE {n}: not C that TCC compiled: "
                               f"{', '.join(self.holes[n][:3])} */")
                if self.cname(n) in self.protos and n not in self.bare:
                    self.stubs[n] = self.stub(n)
                out += ["#if 0"] + r.text.rstrip("\n").split("\n") + ["#endif"]
                out.append("")
                continue
            part = self.parts[n]
            if part.p["padded"] and not padded:
                out.append("#pragma option -a")
                padded = True
            a = len(out) + 1
            out.append(f"/* FUNCTION {n} {f.end - f.start} {self.funcs.get(n, ('EXACT',))[0]} */")
            out += [heads[n][0]] + part.p["old"] + ["{"]
            body = self.body(part)
            if part.p["body"]:
                body.insert(len(part.p["body"]), "")
            out += body + ["}", ""]
            for j in range(a, len(out) + 1):
                self.lines[j] = n
        out += given[len(self.order)]
        for name in {self.cname(n) for q in parts for n in q.p["unsaid"] if n in heads}:
            # h(f) has push cs; mov ax,offset f only if no prototype of f was read
            at = [k for k, s in enumerate(out) if re.search(rf"\b{re.escape(name)}\b", _code(
                s, lambda c: re.sub(r"/\*.*?\*/", "", c)))]
            if len(at) > 1 and out[at[0]] == heads_of[name][1] and out[at[1]] == heads_of[name][0]:
                out[at[0]] = f"/* no prototype of {name}: its address goes by push cs */"
        self.declares = {k: s.of for k, s in enumerate(out, 1) if isinstance(s, Line)}
        return "\n".join(out).rstrip("\n") + "\n"

    def short(self, n):
        """why a function is not in the file"""
        r, f = self.results[n], self.ob.funcs[n]
        return self.lost.get(n) or "; ".join(r.why or ()) or \
            f"{r.score} of {f.end - f.start} bytes differ"

    def stub(self, n):
        """a function in place of one left out, with nothing but a string: what the others have
        after the strings of that one must not come right after a variable"""
        _, ret, args, loose, near = self.protos[self.cname(n)]
        show = self.show
        names = "" if args is None else ", ".join(
            [show.decl(t, f"p{j}") for j, t in enumerate(args)] + ["..."] * loose) or "void"
        mod = "near " if show.far_code and "near" in near else \
            "far " if not show.far_code and False in near else ""
        return show.decl(ret, f"{mod}{show.convention(n)}{self.cname(n)}({names})") + " " + \
            r'{ char *s = "(left out)"; }'

    def stubbed(self, text, odd=False):
        """a text of the file with what was left out in it, empty.  odd: the first of them with an
        odd number of bytes more, for under -a the byte before the table of a switch depends on
        where its function begins"""
        for k, (n, s) in enumerate(self.stubs.items()):
            if odd and not k:
                s = s[:-1] + "s++; }"
            text = re.sub(rf"(?m)^(/\* FUNCTION {re.escape(n)} .*\*/)$",
                          lambda m: m[1] + " " + s, text, count=1)
        return text

    # -- the search

    def compile(self, text):
        self.compiles += 1
        return compile_as(text, self.opts, self.file)

    def fault(self, cause, text):
        if text not in self.why:
            self.why.append(text)
            self.causes[cause] = self.causes.get(cause, 0) + 1

    def run(self):
        ob = self.ob
        self.lost, self.funcs, self.data = {}, {}, []
        self.pools = {s: ob.pool(s) for s in ob.obj.segments if not ob._is_code(s)}
        self.settle()
        self.prepare()
        if self.literals():
            self.prepare()
        mixed = ob.strings or any(it.text for lst in self.items.values() for it in lst)
        for _ in range(0 if self.left or mixed else 3):
            # where the strings begin, by how many bytes of them the C has
            obj, _ = self.compile(self.compose())
            if obj is None or not self.repool(self.read(obj)):
                break
            self.prepare()
        self.search()
        if self.asked:
            self.fewer_casts()
        self.seek()
        self.floats()
        self.judge()

    def low(self, seg):
        """the variables of a segment go as far as this, at least"""
        return max([at[1] + 1 for at, _, _ in self.vars.values() if at[0] == seg] +
                   [o + 1 for o, _ in self.ob.pubs.get(seg, ())] + [0])

    def literals(self):
        """what an exact function has as a string or a number, and not as a variable, is after the
        variables.  Did it change where they end?"""
        new = False
        for n, p in self.parts.items():
            own = [(s, o, o + z) for s, o, z in p.p["inits"]]
            for name, (sym, off) in p.names.items():
                at, v = self.ob.absolute(sym, off), p.views[name]
                if at and v[0] == "var":     # an array: to what comes after it
                    size = v[1].size() if v[1].k != "arr" or v[1].n else min(
                        [a[1] for a, _, _ in self.vars.values() if a[0] == at[0] and
                         a[1] > at[1]] + [o for o, _ in self.ob.pubs.get(at[0], ()) if
                                          o > at[1]], default=1 << 16) - at[1]
                    own.append((at[0], at[1], at[1] + max(size, 1)))
            for x in p.f.ins:
                for _, _, kind, v in x.parts:
                    if kind != "fix" or v[1] == "s" or v[0][0] not in "SG":
                        continue
                    seg, off = v[0][1:3]
                    if "BSS" in seg or not self.low(seg) <= off < self.pools.get(seg, 0) or \
                            self.ob.listed(seg, off) or \
                            any(s == seg and a <= off < b for s, a, b in own) and not (
                                seg == self.ob.home and off in self.ob.constants):
                        continue
                    self.pools[seg], new = off, True
        for seg, lst in self.items.items():  # and texts that only the data points to
            data = self.ob.obj.segments[seg]
            for it in reversed(lst if "BSS" not in seg else ()):
                if it.off >= self.pools[seg]:
                    continue
                if not it.unknown or it.sym or set(self.ob.refs(seg).get(it.off, ())) != {"d"} or \
                        data[it.end - 1] or not self.ob.text(data[it.off:it.end - 1]):
                    break
                self.pools[seg], new = it.off, True
        return new

    def seek(self):
        """if the data of a file with all its functions is not right, the strings may begin
        elsewhere: at another thing that something points to?"""
        if self.left or self.lost or self.ob.strings:
            return
        for seg in [s for s in self.pools if "BSS" not in s]:
            want = self.orig.o.segments[seg]

            def right():
                obj, _ = self.compile(self.compose())
                return obj is None or self.read(obj).segments.get(seg) == want
            if not want or right():
                continue
            was = self.pools[seg]
            for off in [o for o in sorted(self.ob.refs(seg), reverse=True)
                        if o >= self.low(seg)][:PLACES]:
                self.pools[seg] = off
                self.prepare()
                if right():
                    break
            else:
                self.pools[seg] = was
                self.prepare()

    def repool(self, mine):
        """set where the strings of a segment begin, as far as it can be: what the compiled file
        has after its variables is as long there.  Did it change?"""
        new = False
        for seg, p in self.pools.items():
            lst = self.items.get(seg)
            if "BSS" in seg or not lst and seg not in mine.segments:
                continue
            size = len(self.ob.obj.segments[seg])
            q = size - (len(mine.segments.get(seg, b"")) - (lst[-1].end if lst else 0))
            if q != p and self.low(seg) <= q <= size:
                self.pools[seg], new = q, True
        return new

    def prepare(self):
        """the data, and where each part of it is defined"""
        self.why, self.causes = [], {}
        self.lay()
        self.spread()
        self.sort_bss()

    def spread(self):
        """an item goes before the first function that has to come after it: those whose own data
        (the values of local arrays) lies after it, and whose strings come after its strings"""
        ob, count = self.ob, len(self.order)
        rank = {n: k for k, n in enumerate(self.order)}
        for seg, lst in self.items.items():
            pool, first = self.pools.get(seg, 0), []
            for n in self.order:             # the strings that each function is the first to use
                f = ob.funcs[n]
                got = [v[0][2] for x in f.ins for _, _, kind, v in x.parts if kind == "fix" and
                       v[0][0] in "SG" and v[0][1] == seg and v[1] != "s" and v[0][2] >= pool]
                first.append(got)
            at, own = 0, set()
            for it in lst:
                it.place = it.refd = 0
            for k, it in enumerate(lst):
                if it.init:
                    at = max(at, rank[it.init] + 1)
                    continue
                mine = [f.target[2] for f in ob.obj.fixups[seg] if it.off <= f.off < it.end and
                        f.target[0] in "SG" and f.target[1] == seg and f.target[2] >= pool]
                if mine:
                    low = min(mine)
                    before = [j for j in range(count) if any(o < low for o in first[j])]
                    after = [j for j in range(count) if any(o > low for o in first[j]) and
                             j not in before]
                    if "-d" not in ob.opt.list or not before or max(before) < min(
                            after, default=count):
                        at = max([at] + [j + 1 for j in before])
                    own |= set(mine)
                late = max((j + 1 for j, n in enumerate(self.order)
                            if ob.indexed_far(ob.funcs[n], seg, it.off, it.end)), default=0)
                if late and all(rank[x.init] >= late for x in lst[k + 1:] if x.init):
                    at, it.far = max(at, late), True     # only declared extern before
                it.place = at
                it.refd = int(any(o == p for p in range(it.off, it.end)
                                  for o, how in ob.refs(seg).items() if "d" in how and o == p))

    def sort_bss(self):
        """TCC lays out what has no value by its table of names (place()), and what has the same
        place there as it is declared.  A static's name is ours: another, that sorts where it has
        to be.  A public's too, if they are not in that order among themselves, as the publics of
        an object of TCC's always are: then the names are not the program's.  As few as can be are
        changed, publics before all, and always in the same way"""
        self.rename = {self.cname(s): self.show.cname_as(n) for s, n in self.names.items()} \
            if self.told else {}
        lst = [it for s, l in self.items.items() if "BSS" in s for it in l]
        self.tents = [it.name for it in lst]
        if not lst:
            return
        pubs = [place(self.say(it.name)) for it in lst if it.sym]
        free = not self.told and pubs != sorted(pubs)
        at = [place(self.say(it.name)) for it in lst]
        used = {self.say(it.name) for it in lst} | {self.cname(s) for s in {
            *self.ob.obj.publics, *self.ob.obj.externals}} if at != sorted(at) else ()
        ways = []
        for it in lst if used else ():       # {place: (cost, None or (symbol, C name))}
            way = {place(self.say(it.name)): (0, None)}
            cost = PUBLIC if it.sym else 1000
            if not it.sym or free and not self.library(it):
                for sym, name in self.others(it):
                    p, dear = place(name), cost + len(name)
                    if name not in used and (p not in way or way[p][0] > dear):
                        way[p] = dear, (sym, name)
            ways.append(way)
        got = _in_order(ways) if ways else [None] * len(lst)
        new = {}
        for it, way in zip(lst, got or ()):
            if way:
                self.rename[it.name] = way[1]
                if it.sym:
                    new[it.sym] = way[0]
        if not self.told:
            self.names, self.back = new, {n: s for s, n in new.items()}
        want = [self.say(it.name) for it in lst]
        if got is None or self.table(want) != want:
            self.fault("the order of _BSS",
                       "the names given do not give the order of _BSS" if self.told else
                       "no names give the order of _BSS: local statics, or another file's")

    def library(self, it):
        """is a public of the library's, by its name?  That is no name to change"""
        h = self.ob.headers
        return it.name.startswith("_") or h is not None and (it.name in h.vars or
                                                             it.name in h.funcs)

    def others(self, it):
        """(symbol or None, C name) of an item with something more at the end, the shortest first:
        its last letter but one and how many there are say its place, but for the last three bits,
        which are the first letter's.  So a static, which may have to be right between two
        publics, can have a letter more at the beginning too"""
        cdecl = not it.sym or self.ob.is_cdecl(it.sym)
        for first in ("",) if it.sym else ("", "a_", "b_", "c_", "d_", "e_", "f_", "g_", "h_"):
            if first:
                yield None, first + it.name
            for n in range(1, SIGNIFICANT):
                for x in LETTERS[:None if cdecl else 36] if n > 1 else "a":
                    more = "_" + ("a" * (n - 2) + x + "a" if n > 1 else x)
                    sym = it.sym and it.sym + (more if cdecl else more.upper())
                    name = self.show.cname_as(sym) if sym else first + it.name + more
                    if len(name) <= SIGNIFICANT:
                        yield sym, name

    def table(self, names):
        """the order in which TCC lays out variables without a value"""
        obj, _ = self.compile("".join(f"char {n};\n" for n in names))
        if obj is None:
            return None
        under = "_" if self.ob.opt.under and not self.ob.opt.pascal else ""
        low = {(under + n if under else n.upper() if self.ob.opt.pascal else n): n for n in names}
        ob = objview.Object(obj, self.opts)
        return [low[s] for l in ob.pubs.values() for _, s in l if s in low]

    def search(self):
        """until all the declarations compile"""
        while self.hunt():
            pass

    def casts(self):
        """{C name of a variable: {key of the type of a cast: how many}}, of those with another
        type at that place"""
        out = {}
        for p in self.parts.values():
            for name in p.casts:
                if p.views[name][0] == "var" and self.where.get(name, (0, 0))[1] == 0 and \
                        not self.header(name):
                    rx = re.compile(rf"(?<![\w.>]){re.escape(name)}\b")
                    n = sum(len(rx.findall(s)) for s in p.p["body"] + p.p["lines"])
                    by, k = out.setdefault(name, {}), self.types.key(p.views[name][1])
                    by[k] = by.get(k, 0) + n
        return out

    def fewer_casts(self):
        """a function that stores a char sees it signed as well as unsigned; one that widens it does
        not.  So where casts were needed, the type of most of them is tried as the variable's, all
        at once, and it stays where there are fewer casts with it"""
        def total(by):
            return sum(by.values())

        def again(prefer):               # from where it was: shape() makes structs longer
            self.prefer, self.parts, self.lost = prefer, dict(parts), dict(lost)
            self.forms = dict(forms)
            self.types.by, self.types.all, self.types.memo = map(dict, known)
            for st, size, bits, fields in structs:
                st.size, st.bits, st.fields = size, bits, list(fields)
            self.settle()
            self.prepare()
            self.search()
            return self.casts()
        was, parts, lost, faults = self.casts(), dict(self.parts), dict(self.lost), len(self.why)
        forms, structs = dict(self.forms), [(st, st.size, st.bits, list(st.fields))
                                            for st in self.types.all.values()]
        unlike = set(self.unlike)
        known = [dict(d) for d in (self.types.by, self.types.all, self.types.memo)]
        want = {n: max(sorted(by), key=by.get) for n, by in was.items()}
        while want:
            now = again(want)
            if len(self.lost) > len(lost) or len(self.why) > faults or self.unlike - unlike:
                want = {}
            good = {n: k for n, k in want.items() if total(now.get(n, {})) < total(was[n])}
            if good == want and sum(map(total, now.values())) < sum(map(total, was.values())):
                return
            want = good if good != want else {}
        if self.prefer:
            again({})

    def hunt(self):
        """each function as the file has things; those that are not exact with casts; then without
        those that are not needed.  True if a declaration had to be put in another form: again"""
        for p in self.parts.values():
            p.other = [n for n in p.views if not self.agrees(p, n)]
            p.casts = {n for n in p.other if self.where.get(n, (None, 0))[1]}
            p.fixed = set(p.casts)           # inside something else: always
            p.todo = None
        for _ in range(ROUNDS):
            bad = self.trial()
            self.unlike = set(bad or ())     # what is not exact as it is now
            if bad is None:                  # a line of no function does not compile
                return self.repaired
            again = False
            for n in list(bad):
                p = self.parts.get(n)
                if p is None:
                    continue
                if p.todo:                   # that cast is needed
                    p.casts |= p.todo[0]
                    p.todo = [t for t in _halves(p.todo[0])] + p.todo[1:]
                    again = True
                elif p.todo is None and set(p.other) - p.casts:
                    p.casts = set(p.other)
                    p.todo, again = [], True
                    p.fresh = True
                elif bad[n] is not None and bad[n].startswith("!"):
                    self.lost[n] = "does not compile in the file: " + bad[n][1:]
                    del self.parts[n]
                    again = True
            for n, p in self.parts.items():
                if n not in bad and self.broken:     # nothing is known of it yet
                    again = True
                    continue
                if n in bad:
                    if p.todo:
                        p.casts -= p.todo[0]
                    continue
                if getattr(p, "fresh", False):       # exact with casts: which are needed?
                    p.fresh = False
                    free = sorted(p.casts - p.fixed)
                    p.todo = [set(free[:len(free) // 2]), set(free[len(free) // 2:])] \
                        if len(free) > 1 else []
                elif p.todo:                 # exact without: they go
                    p.todo = p.todo[1:]
                p.todo = [t for t in p.todo or () if t]
                if p.todo:
                    p.casts -= p.todo[0]
                    again = True
            if not again:
                break
        return False

    def floats(self):
        """__turboFloat, an external that TCC adds where the address of a float is taken.  If the
        object has it and the file does not, some thing of which only the address is seen is a
        float: one given to a function with a format that says so (%f), or else the first with
        which the file is right.  Only a file that compiles to it is taken"""
        if "__turboFloat" not in self.orig.names:
            return
        obj, _ = self.compile(self.compose())
        if obj is None or "__turboFloat" in self.read(obj).externals:
            return
        real = re.compile(r'"[^"]*%[-+ #*0-9.]*[lL]?[efgEG]')
        lines = {n: [_code(s, lambda s: s) for s in p.p["lines"]] for n, p in self.parts.items()}
        some = []
        for n, p in self.parts.items():
            for k, d in enumerate(p.p["body"]):
                m = re.fullmatch(r"(\s*)(?:char|(?:unsigned )?long) (\w+)(?:\[(\d+)\])?;.*", d)
                size = m and (int(m[3]) if m[3] else 4 if "long" in d else 1)
                if size not in (4, 5, 8, 9):
                    continue
                rx = re.compile(rf"(?<![\w.>&*]){m[2]}\b(?!\s*[\[.=-])" if m[3] else
                                rf"&{m[2]}\b(?!\s*[\[.=-])")
                uses = [s for s in lines[n] if re.search(rf"\b{m[2]}\b", s)]
                if uses and all(len(rx.findall(s)) == len(re.findall(rf"\b{m[2]}\b", s))
                                for s in uses):
                    some.append((not any(real.search(s) for s in uses), n, k, m, size, rx))
        for lst in self.items.values():
            for it in lst:
                if it.unknown and it.end - it.off in (4, 8) and not any(
                        it.off <= f.off < it.end for f in self.ob.obj.fixups[it.seg]):
                    uses = [s for ls in lines.values() for s in ls if
                            re.search(rf"\b{re.escape(it.name)}\b", s)]
                    some.append((not any(real.search(s) for s in uses), None, 0, it, 0, None))
        was = self.trial()
        for _, n, k, m, size, rx in sorted(some, key=lambda s: s[0])[:PLACES]:
            if n is None:
                old = m.type, m.unknown
                self.forms["item", m.name] = "float", ""
                self.reform(m)
                m.unknown = False
            else:
                p = self.parts[n]
                old, p.p = p.p, dict(p.p)
                p.p["body"] = list(p.p["body"])
                p.p["body"][k] = f"{m[1]}{'float' if size < 8 else 'double'} {m[2]};"
                p.p["lines"] = [_code(s, lambda s: rx.sub("&" + m[2], s)) for s in p.p["lines"]]
            if was is not None and self.trial() == was:
                obj, _ = self.compile(self.compose())
                if obj is not None and "__turboFloat" in self.read(obj).externals:
                    return
            if n is None:
                m.type, m.unknown = old
                del self.forms["item", m.name]
            else:
                p.p = old

    def trial(self):
        """compile the file and compare: {function that is not exact: message or None}"""
        text = self.stubbed(self.compose())
        obj, msg = self.compile(re.sub(r"(?m)^static ", "", text))
        self.broken = obj is None
        if obj is None:
            return self.culprits(text, msg)
        ob2 = objview.Object(self.read(obj), self.ob.opt)
        sym = self.symbols(ob2)
        bad = {n: None for n in self.parts if self.differs(n, ob2, sym)}
        if any(self.tabled(n) for n in bad):
            other = self.placed(self.stubbed(self.compose(), True), None)
            bad = {n: None for n in bad if not self.tabled(n) or other is None or
                   self.differs(n, *other)}
        return bad

    def tabled(self, n):
        """may what was left out change the byte before the table of a function's switch?"""
        f = self.ob.funcs[n]
        return bool(self.stubs) and f.stop < f.end and (self.ob.opt.align or f.padded)

    def culprits(self, text, msg):
        """{function that does not compile: "!" and the message}; or None when it is a declaration,
        and repaired says whether it has another form now"""
        bad, self.repaired = {}, False
        for m in re.finditer(r"Error \S+ (\d+): *([^\n]*)", msg):
            k = re.search(r" in function (\w+)", m[2])
            n = next((n for n in self.parts if k and self.cname(n) == k[1]),
                     self.lines.get(int(m[1])))
            if n is None:
                line = text.split("\n")[int(m[1]) - 1]
                k = re.match(r"/\* FUNCTION (\S+) ", line)
                if k and k[1] in self.stubs:
                    self.bare.add(k[1])
                    self.repaired = True
                    return None
                self.repaired = self.repair(self.declares.get(int(m[1])),
                                            f"{m[2].strip()}: {line.strip()[:80]}")
                if not self.repaired:
                    self.fault("a declaration that does not compile",
                               f"{m[2].strip()}: {line[:80]}")
                return None
            bad.setdefault(n, "!" + m[2].strip())
        if not bad:
            self.fault("the file does not compile", msg.strip()[-120:])
            return None
        return bad

    def symbols(self, ob2):
        """{name in the compiled object: place in the original} of what has no name there"""
        names = {}
        for lst in self.items.values():
            for it in lst:
                if it.name and not it.sym:
                    names[self.say(it.name)] = "@" + it.seg, it.off
        for n in self.order:
            if n not in self.ob.obj.publics:
                names[self.cname(n)] = n, 0
        d = decompile.Decompiler.__new__(decompile.Decompiler)
        d.f = self.ob.funcs[self.order[0]] if self.order else None
        return d.unnamed(ob2, names) if self.order else {}

    def mine(self, n, ob2, sym):
        me = n if self.ob.named(n) else next((s for s, v in sym.items() if v == (n, 0)), None)
        return ob2.funcs.get(me) if me else None

    # -- the verdict

    def judge(self):
        """compare what is given, all of it, and write the verdicts in it"""
        for _ in range(REPAIRS):
            self.text = self.compose()
            self.check(self.text)
            if self.given is not None:
                break
            bad = self.culprits(self.text, self.message)     # what only `static` shows
            if bad is None and not self.repaired:
                break
            for n in bad or ():
                self.lost[n] = "does not compile in the file: " + bad[n][1:]
                del self.parts[n]
            self.search()
        self.names_causes()
        text = self.compose(heads=self.heading())
        first, (obj, _) = self.given, self.compile(text)
        if (obj is None) != (first is None) or obj is not None and \
                Facts(self.read(obj)).different(Facts(self.read(first)), True):
            raise AssertionError("the verdicts change what the file compiles to")
        self.text, self.given = text, obj

    def check(self, text):
        """compile a text of the file and compare: verdict, funcs, data, diffs

        Three objects.  The text's own is compared with the original, everything (Facts).  In an
        object a static has no name, so a function's targets are read in that of the same text
        without `static`; the two must be the same code and data.  And a function that calls one
        that was left out, by a near call that an extern of a far model does not give, is compared
        where that one is there, empty"""
        ob = self.ob
        self.given, msg = self.compile(text)
        self.funcs, self.data, self.diffs = {}, [], []
        for n in self.order:
            if n not in self.parts:
                self.funcs[n] = self.results[n].verdict if n in self.left else "NEAR", self.short(n)
        self.message = msg
        if self.given is None:
            self.diffs = ["file: it does not compile: " + decompile._message(msg)]
            self.verdict = "PARTIAL"
            for n in self.order:
                self.funcs.setdefault(n, ("NEAR", "the file does not compile"))
            return
        mine, orig = Facts(self.read(self.given)), self.orig
        self.diffs = mine.different(orig)
        named = self.placed(text, mine)
        full = None
        for n in self.order:
            if n in self.funcs:
                continue
            why = "no name to find its data by" if named is None else self.differs(n, *named)
            if why and named is not None and self.stubbed(text) != text:
                if full is None:
                    full = self.placed(self.stubbed(text), None) or named
                odd = self.tabled(n) and self.differs(n, *full) and \
                    self.placed(self.stubbed(text, True), None)
                if not self.differs(n, *(odd or full)):
                    self.funcs[n] = "EXACT", "with the functions left out in this file"
                    continue
            self.funcs[n] = ("NEAR", why) if why else ("EXACT", None)
        spots = {}                           # {place in the original: place in the file}
        if named is not None:
            pubs = named[0].obj.publics
            spots = {(v[0][1:], v[1]): pubs[s] for s, v in named[1].items()
                     if s in pubs and v[0][0] == "@"}
            spots.update((v, pubs[s]) for s, v in ob.obj.publics.items() if s in pubs)
        for seg, lst in self.items.items():
            for it in lst:                   # by its name, where it has one
                at = spots.get((seg, it.off), (seg, it.off))
                same = mine.like(orig, seg, it.off, it.end, at)
                self.data.append((seg, it.off, it.end - it.off, it.sym or it.name or (
                    self.what(it) if it.text else f"of {it.init}"),
                    "DIFFERS" if not same else "SAME" if at == (seg, it.off) else "MOVED"))
        exact = all(v == "EXACT" for v, _ in self.funcs.values())
        self.verdict = "IDENTICAL" if exact and not self.diffs else \
            "JOINED" if exact and self.joined() else "FUNCTIONS" if exact else "PARTIAL"
        if not exact and all(v == "EXACT" or n in self.holes for n, (v, _) in self.funcs.items()):
            if len(self.holes) == len(self.order):
                self.verdict = "ASSEMBLER"
            elif all(d[4] != "DIFFERS" or d[3] in LITERALS for d in self.data):
                self.verdict = "HOLES"       # (the functions show their strings)

    def what(self, it):
        """what an item that is text has: strings, or constants only"""
        own, listed = self.ob.constants, self.ob.strings
        return LITERALS[not any(it.off <= s < it.end for s in listed) and it.off in own]

    def placed(self, text, mine):
        """(the object of the text without `static`, the names of what the original does not
        name), if it is what mine has"""
        obj, _ = self.compile(re.sub(r"(?m)^static ", "", text))
        if obj is None or mine is not None and mine.different(Facts(self.read(obj)), True):
            return None
        ob2 = objview.Object(self.read(obj), self.ob.opt)
        for lst in self.items.values():      # how long each variable is, the C says
            for it in lst:
                sym = it.name and (it.sym or "_" + self.say(it.name))
                if sym in ob2.obj.publics:
                    ob2.ends[ob2.obj.publics[sym]] = it.end - it.off
        return ob2, self.symbols(ob2)

    def differs(self, n, ob2, sym):
        """what is not the same in a function, or None"""
        g = self.mine(n, ob2, sym)
        if g is None:
            return "it is not in the file"
        for ob2.ended in (False, True):      # an address past a variable: of it, or of a literal
            k, first, _ = objview.Compare(self.ob, self.ob.funcs[n], ob2, g, sym).score()
            if not k:
                break
        ob2.ended = False
        return f"{k} bytes differ, at {first - self.ob.funcs[n].start:x}h" if k else None

    def joined(self):
        """[(where another file's variables begin at the latest, its first function as far as the
        strings tell)] when the object is of two files or more: strings lie before variables, and
        one C file has all its strings after all its variables.  Only a list of strings tells it
        (Object's strings): without it they are static arrays, which one file does have.  Or there
        is a byte between two functions, (None, function)"""
        ob, rank, out, text = self.ob, {n: k for k, n in enumerate(self.order)}, [], None
        for it in self.items.get(ob.home, ()):
            if it.text:
                text = it
            elif text and (it.sym or not it.unknown):
                last = max((rank[f.name] for f in ob.funcs.values() for x in f.ins
                            for _, _, kind, v in x.parts if kind == "fix" and v[1] != "s" and
                            v[0][0] in "SG" and v[0][1] == ob.home and
                            text.off <= v[0][2] < text.end), default=-1)
                out.append((it.off, f"from {self.order[last + 1]} on" if last + 1 < len(
                    self.order) else "with no function"))
                text = None
        for a, b in zip(self.order, self.order[1:]):     # TCC leaves nothing between functions
            if ob.funcs[a].seg == ob.funcs[b].seg and ob.funcs[b].start > ob.funcs[a].end:
                out.append((None, f"from {b} on"))
        return out

    def named_text(self, at):
        """the names from at on, up to the next string of the list, if they could be strings: the
        last ends in a NUL, no address is in them and nothing writes to them.  Else None"""
        home = self.ob.home
        out, data = [], self.ob.obj.segments[home]
        taken = list(self.ob.written(home).items()) + [
            (f.off, f.size) for f in self.ob.obj.fixups[home]]
        for it in self.items.get(home, ()):
            if it.off < at:
                continue
            if it.text:
                break
            if not it.name or any(it.off < o + n and o < it.end for o, n in taken):
                return None
            out += [it.name] * bool(it.sym)
            last = data[it.end - 1]
        return out if out and not last else None

    def names_causes(self):
        """what the differences come from, counted"""
        if self.verdict == "IDENTICAL":
            self.why, self.causes = [], {}
            return
        for _, _, why in self.impossible():
            self.fault("a name inside an address", why)
        for (kind, name), (level, why) in self.forms.items():
            if level != "float":
                self.fault("a declaration that does not compile", f"{why}: {name} is " + (
                    "left out" if level == 3 else "in another form"))
        for n, (v, why) in self.funcs.items():
            if n in self.holes:
                self.fault("not C that TCC compiled", f"{n}: not C that TCC compiled: " +
                           ", ".join(self.holes[n][:3]))
            elif v != "EXACT":
                self.fault("a function not exact by itself" if n in self.left else
                           "a function not exact in the file", f"{n}: {v}, {why}")
        if self.verdict == "PARTIAL" and all(v == "EXACT" or n in self.holes
                                             for n, (v, _) in self.funcs.items()):
            for d in self.data:
                if d[4] == "DIFFERS" and d[3] not in LITERALS:
                    self.fault("data that is not the same", f"{d[3]} is not the same")
        for at, name in self.joined():
            texts = self.named_text(at) if at is not None else None
            if texts:
                self.fault("a string with a name, or two files joined",
                           f"{', '.join(texts)}, at {at:#x} of {self.ob.home}, after strings: a "
                           "string that "
                           f"the object names, or the first variable of another file, {name}")
                continue
            self.fault("two files joined", "two files joined: another, " + (
                "with a byte before it" if at is None else
                f"at {at:#x} of {self.ob.home} or before") +
                f", {name} in the code")
        for d in self.diffs:
            if d == "externals: __turboFloat":
                self.fault("__turboFloat", d + ": a function gives the address of a float, "
                           "which it does not use as one")
            elif self.verdict == "FUNCTIONS":    # of the others it is known why
                self.fault(d.split(":")[0], d)

    def impossible(self):
        """[(segment, offset, what)] of what the object says that no object of TCC's does: the
        beginning of a name inside an address"""
        o, out = self.ob.obj, []
        for seg, fixes in o.fixups.items():
            pubs = self.ob.pubs.get(seg, ())
            for f in fixes:
                out += [(seg, f.off, f"{name}, at {off:#x} of {seg}, lies inside the address at "
                         f"{f.off:#x} to {f.off + f.size - 1:#x}: the object is wrong there")
                        for off, name in pubs if f.off < off < f.off + f.size]
        return out

    def heading(self):
        """the comments that begin the file, in a form for scripts"""
        n = sum(v == "EXACT" for v, _ in self.funcs.values())
        out = [f"/* FILE {self.file} {self.verdict} {n} of {len(self.order)} functions" +
               f", {len(self.holes)} hole{'s' * (len(self.holes) > 1)}" * bool(self.holes) +
               " */"]
        if self.names:
            out.append(f"/* NAMES {len(self.names)} of {len(self.ob.obj.publics)} publics have "
                       "another name, for the order of _BSS */" if not self.told else
                       f"/* NAMES {len(self.names)} names as given */")
        for seg in self.items:
            bad = any(d[0] == seg and d[4] != "SAME" for d in self.data) or \
                any(d.startswith(seg + " ") for d in self.diffs) or self.given is None
            out.append(f"/* DATA {seg} {len(self.ob.obj.segments[seg])} "
                       f"{'DIFFERS' if bad else 'SAME'} */")
            out += [f"/* ITEM {seg} {off:#x} {size} {v} {name} */"
                    for s, off, size, name, v in self.data if s == seg and v != "SAME"]
        return out + [f"/* WHY {w.replace('*/', '* /')[:88]} */" for w in self.why]


class Facts:
    """what an object has, in a form that two can be compared: segments in order with size,
    bytes, fixups, publics, externals, which static functions it names (not the names, that are not
    ours to know).  Left out: the file's name, comments (the compiler's, dependencies, debug
    information), line numbers, how the bytes are cut in records, the order of the external names,
    segments with nothing in them, and what the options decide of a segment (class, alignment).  If
    the original has no address in a group at all, a program that makes objects from an EXE lost
    them, and they are not compared; nor static names, if it has none"""

    def __init__(self, obj):
        self.o = o = obj if isinstance(obj, dictlib.ObjFix) else dictlib.ObjFix(obj)
        self.segs = [(n, len(b)) for n, b in o.segments.items() if len(b)]
        self.names = set(o.externals)
        self.groups = any(f.group for fs in o.fixups.values() for f in fs)
        self.fixes = {s: [(f.off, f.size, "F" if f.far else f.loc, f.rel, f.target,
                           bool(f.group)) for f in sorted(fs, key=lambda f: (f.off, f.size))]
                      for s, fs in o.fixups.items()}
        # does it mark a far function's offset under -Y?  See objview.Object.marked; huge, which
        # names no group, has no _DATA
        self.marks = bool(o.groups) or "_DATA" not in o.segments or any(
            f.far for fs in o.fixups.values() for f in fs)

    def fixups(self, seg, groups, a=0, b=1 << 17, marks=True):
        """the fixups from a to b of a segment, their places from a"""
        return [(f[0] - a, f[1], "o" if f[2] == "F" and not marks else f[2], *f[3:5],
                 groups and f[5]) for f in self.fixes.get(seg, ()) if a <= f[0] < b]

    def different(self, orig, twin=False):
        """[what is not the same in orig].  twin: the same text, so only code and data count"""
        out, a, b = [], self.o, orig.o
        if self.segs != orig.segs:
            mine, his = dict(self.segs), dict(orig.segs)
            for s in dict.fromkeys([*his, *mine]):
                if mine.get(s) != his.get(s):
                    out.append(f"{s} size: {mine.get(s)}, not {his.get(s)}")
            if not out:
                out.append("segments order: " + " ".join(mine))
        for s, data in b.segments.items():
            if s not in a.segments:
                continue
            k = next((k for k, (p, q) in enumerate(zip(data, a.segments[s])) if p != q), None)
            if k is not None:
                out.append(f"{s} bytes: from {k:#x}")
            mine, his = (x.fixups(s, orig.groups, marks=orig.marks) for x in (self, orig))
            if mine != his:
                k = next((min(p[0], q[0]) for p, q in zip(mine, his) if p != q),
                         min(len(mine), len(his)))
                out.append(f"{s} addresses: from {k:#x}")
        if not twin and a.publics != b.publics:
            bad = sorted(n for n in {*a.publics, *b.publics} if a.publics.get(n) !=
                         b.publics.get(n))
            for s in dict.fromkeys((b.publics.get(n) or a.publics[n])[0] for n in bad):
                out.append(f"{s} publics: " + ", ".join(
                    n for n in bad if (b.publics.get(n) or a.publics[n])[0] == s)[:80])
        if not twin and a.locals != b.locals and (b.locals or orig.groups):
            out.append("statics with a name: " + ", ".join(
                f"{s}:{o:#x}" for s, o in sorted(a.locals ^ b.locals))[:80])
        if not twin and self.names != orig.names:
            out.append("externals: " + ", ".join(sorted(self.names ^ orig.names))[:80])
        return out

    def like(self, orig, seg, a, b, at):
        """is a piece of orig's data the same here, where it is at: bytes, addresses, publics?"""
        p, q, (to, c) = self.o, orig.o, at
        d = c + b - a
        if to not in p.segments or len(p.segments[to]) < d:
            return False

        def names(o, seg, a, b):
            return {(n, v[1] - a) for n, v in o.publics.items() if v[0] == seg and a <= v[1] < b}
        return p.segments[to][c:d] == q.segments[seg][a:b] and \
            names(p, to, c, d) == names(q, seg, a, b) and \
            self.fixups(to, orig.groups, c, d, orig.marks) == orig.fixups(seg, orig.groups, a, b)


LETTERS = "abcdefghijklmnopqrstuvwxyz0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
PUBLIC = 10 ** 6                             # what it costs to change its name; a static's, 1000


def place(name):
    """where a C name is in TCC's table of names, 0 to 1023 (R-042)"""
    b = name[:SIGNIFICANT].encode("latin1")
    return b[0] if len(b) == 1 else (b[0] + 256 * b[1] + 8 * b[-2] + 64 * len(b)) & 1023


def _in_order(ways):
    """the cheapest way of each, so that their places never go down, or None.  ways [{place: (cost,
    what)}]"""
    best, back = [0] * 1024, []              # best[p]: of those before, none after p
    for way in ways:
        new, how, low = [], [], (float("inf"), None)
        for p in range(1024):
            if p in way:
                low = min(low, (best[p] + way[p][0], p), key=lambda x: x[0])
            new.append(low[0])
            how.append(low[1])
        best = new
        back.append(how)
    if best[-1] == float("inf"):
        return None
    out, p = [], 1023
    for way, how in zip(reversed(ways), reversed(back)):
        p = how[p]
        out.append(way[p][1])
    return out[::-1]


# ---- the new names of the publics, over the files of a program

def names_wrong(names, here=()):
    """[what is wrong with a map {symbol: new symbol}], here: names that are taken"""
    out, given = [], {}
    for s, n in sorted(names.items()):
        if not re.fullmatch(re.escape(s) + r"_[0-9A-Za-z]+", n):
            out.append(f"{n} is not {s} with something more at the end")
        if len(n) > SIGNIFICANT + s.startswith("_"):
            out.append(f"{n} is longer than TCC tells apart")
        if n in given:
            out.append(f"{given[n]} and {s} are both {n}")
        given[n] = s
        if n in here or n in names:
            out.append(f"{n}, for {s}, is another name already")
    return out


def join_names(maps, here=()):
    """one map from those of the files of a program -> (map, [what is wrong]).  maps {file: map};
    here: all the names of the program, as far as they are known.  Where two files ask different
    names for one thing, or a new name is wrong, it is said and not decided: what is in doubt is
    not in the map"""
    seen, out, doubt = {}, [], set()
    for file, names in sorted(maps.items()):
        for s, n in sorted(names.items()):
            seen.setdefault(s, {}).setdefault(n, []).append(file)
    taken = {*here, *seen}
    for s, how in sorted(seen.items()):
        bad = []
        if len(how) > 1:
            bad.append(f"{s}: " + ", ".join(f"{n} in {' and '.join(files)}"
                                            for n, files in sorted(how.items())))
        for n in sorted(how):
            twins = [t for t in sorted(seen) if t != s and n in seen[t]]
            bad += names_wrong({s: n}, taken) + [f"{s} and {t} are both {n}" for t in twins]
        if bad:
            doubt.add(s)
            out += bad
    return {s: n for s, how in sorted(seen.items()) for n in how if s not in doubt}, out


def read_names(path):
    """the map in a file, `name new_name` a line"""
    out = {}
    for k, line in enumerate(Path(path).read_text("latin1").splitlines(), 1):
        two = line.split("#")[0].split()
        if two and (len(two) != 2 or out.get(two[0], two[1]) != two[1]):
            raise ValueError(f"{path}, line {k}: not a name and its one new name")
        if two:
            out[two[0]] = two[1]
    return out


def names_text(names):
    return "".join(f"{s} {n}\n" for s, n in sorted(names.items()))


def same_byte(t):
    return t.k == "int" and t.sz == 1


def _halves(s):
    s = sorted(s)
    return [set(s[:len(s) // 2]), set(s[len(s) // 2:])] if len(s) > 1 else []


def _low(seg):
    return seg.lstrip("_").lower()


def _wrap(vals):
    """{a, b, c} in lines that are not too long"""
    text = "{" + ", ".join(vals) + "}"
    if len(text) <= 80:
        return text
    out, line = [], ""
    for v in vals:
        if len(line) + len(v) > 88 and line:
            out.append(line.rstrip())
            line = ""
        line += v + ", "
    return "{\n    " + "\n    ".join(out + [line.rstrip(", ")]) + "\n}"


def compile_as(text, opts, name):
    """compile text as the file name.C -> (object or None, messages)"""
    if decompile._LIB is None:
        decompile.compile_c("", [])
    lib, root = decompile._LIB
    r = lib.compile(["-c", "-w-"] + decompile.include_args(text, root) + [
        o for o in opts if not o.startswith(("-w", "-I", "-c"))] + [f"{name}.C"],
        {f"{name}.C": text.encode("latin1")}, root=root)
    return r.outputs.get(f"{name}.OBJ"), r.console


def whole(ob, opts, budget=decompile.BUDGET, results=None, names=None):
    return Whole(ob, opts, budget, results, names)


def main(argv=None):
    ap = argparse.ArgumentParser(description="join the names of the files of a program, from "
                                 "decompile.py --whole --names-out: one map, for --names")
    ap.add_argument("maps", nargs="+")
    ap.add_argument("--objects", nargs="*", default=(), help="its objects: no new name may be one "
                    "of theirs")
    ap.add_argument("--out", required=True)
    a = ap.parse_args(argv)
    here = set()
    for p in a.objects:
        o = dictlib.ObjFix(Path(p).read_bytes())
        here |= {*o.publics, *o.externals}
    names, wrong = join_names({p: read_names(p) for p in a.maps}, here)
    for w in wrong:
        print(f"names: {w}", file=sys.stderr)
    Path(a.out).write_text(names_text(names), "latin1")
    return 1 if wrong else 0


if __name__ == "__main__":
    sys.exit(main())
