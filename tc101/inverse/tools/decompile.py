"""A function of a Turbo C++ 1.01 object back to C, proved by compiling it (docs/DECOMPILER.md).

    decompile.py --opts "-mc -G -O -N -Z" --obj X.OBJ [--func _f]
    decompile.py --opts "-mm -G -O" --src T.C [--func f]       # compile T.C first
        [--budget N] [--explain] [--strings FILE] [--constants FILE]
    decompile.py --opts "-mc -G -O" --obj X.OBJ --whole        # one file for all of it (whole.py)

--strings: where strings of _DATA begin, for an object put together from more than one file; an
offset a line, decimal or 0x and hexadecimal, # for comments.
--constants: where its constants of the 8087 are, "offset size" a line.

Prints a file that compiles by itself, with its verdict:

- EXACT: it compiles to the function's bytes, prologue to switch tables, and every fixup
  points to the same thing;
- NEAR: it compiles, to other bytes; how many differ and where;
- INCOMPLETE: something was not explained; the C, if any, marks it."""
import argparse
import copy
import os
import re
import sys
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import callwords  # noqa: E402
import cgen  # noqa: E402
import kinds  # noqa: E402
import lift  # noqa: E402
import objview  # noqa: E402
import shape  # noqa: E402
import tcclib  # noqa: E402
try:
    import headers  # noqa: E402
except ImportError:                          # without it no header is read: every name declared
    headers = None

LONG = 1200                                  # bytes from which a function is tried less often
BUDGET = 400                                 # compiles a function, the first included
WORK = 1 << 26                               # steps of work a function (lift.Work)
CRASH = (KeyError, IndexError, AttributeError, TypeError, ValueError, StopIteration,
         RecursionError, ArithmeticError, AssertionError)
FINE = True                                  # readable forms, where they prove exact
DEBUG = bool(os.environ.get("DECOMPILE_DEBUG"))      # let the tools' own errors out
SIGN = re.compile(r"\b(?:unsigned\s+int|unsigned|int)\b")
_LIB = None
_TOLD = False                                # that the headers are missing


def include_args(text, root):
    """the option for a C that includes headers; says it when their directory is not there"""
    global _TOLD
    if not re.search(r"^\s*#\s*include\b", text, re.M):
        return []
    if not _TOLD and not (Path(root) / "INCLUDE").is_dir():
        _TOLD = True
        print(f"decompile: the C has #include, and there is no {Path(root) / 'INCLUDE'}: install "
              "Turbo C++'s headers there, or set TCC101_ROOT to where they are", file=sys.stderr)
    return ["-IC:\\INCLUDE"]


def compile_c(text, opts):
    """(object bytes or None, messages)"""
    global _LIB
    if _LIB is None:
        _LIB = tcclib.Library(), tcclib.default_root()
    lib, root = _LIB
    r = lib.compile(["-c", "-w-"] + include_args(text, root) + [o for o in opts if not o.startswith(
        ("-w", "-I", "-c"))] +
                    ["T.C"], {"T.C": text.encode("latin1")}, root=root)
    return r.outputs.get("T.OBJ"), r.console


def with_headers(ob):
    """what the headers of the library say, in the model of the object"""
    if not hasattr(ob, "headers"):
        ob.headers, ob.barred = headers.get(ob.opt.model) if headers else None, None


def trouble(e):
    """an error of the tools' own as the reason of an INCOMPLETE: what it was, and where"""
    tb = e.__traceback__
    while tb is not None and tb.tb_next is not None:
        tb = tb.tb_next
    at = f" ({Path(tb.tb_frame.f_code.co_filename).name}:{tb.tb_lineno})" if tb else ""
    return f"internal: {type(e).__name__} {e}{at}"


class Choices:
    """the forms picked: {key: index}; seen {key: (how many, addresses)} from the last run"""

    def __init__(self, picked=None, plain=None):
        self.picked, self.seen = dict(picked or {}), {}
        self.plain, self.sites = plain, {}

    def __call__(self, key, n, at=0):
        old = self.seen.get(key)
        ats = (at if isinstance(at, tuple) else (at,)) or (0,)
        self.seen[key] = (n, ats + old[1] if old and old[1] != ats else ats)
        return self.picked.get(key, 0) % n

    def fine(self, kind, at=0):
        """is the readable form written at this place?  Only once the function is exact, and not
        where it was tried and gave other bytes: plain, the places left as they were"""
        if self.plain is None:
            return False
        self.sites[kind, at] = at
        return (kind, at) not in self.plain


class Try:
    """one C for the function: text, score (bytes that differ; None: it does not compile),
    first (address), where, why (what is not explained), choices, cfg"""
    __slots__ = ("text", "score", "first", "where", "why", "choices", "cfg", "gotos",
                 "messages", "far", "names", "emits", "parts", "called")

    def rank(self):
        return (self.score is None, self.score or 0, -(self.far or 0))

    @classmethod
    def none(cls, cfg, choices, why=None):
        """one without a text"""
        t = cls()
        t.cfg, t.choices = cfg, choices
        t.text, t.score, t.first, t.where, t.why = "", None, None, [], why
        t.gotos, t.messages, t.far, t.emits, t.parts, t.names = 0, "", 0, [], None, {}
        return t


class Result:
    """verdict EXACT, NEAR or INCOMPLETE, text, score, first, where, why, compiles, gained
    (did the search find it), gotos, seconds, emits (the instructions the C gives by __emit__,
    since no C does: that much of the function is not decompiled), parts (Gen.pieces),
    frame {the name of a parameter or local: bp+4, bp-2 or si; bp-4_1 for the variable of
    block 1 at bp-4, which other blocks' variables share}, work (the steps it took: lift.Work),
    cut (None, or that they were all that a function may take: the rest is the best until then),
    faults (errors of the tools' own on the way, though another reading may have done)"""

    @classmethod
    def none(cls, func, why):
        """the one of a function that nothing can be said of"""
        r = cls()
        r.verdict, r.why, r.text, r.score, r.first, r.where = "INCOMPLETE", [why], "", None, None, []
        r.names, r.frame, r.emits, r.parts, r.picked, r.cfg = {}, {}, [], None, {}, {}
        r.compiles, r.gotos, r.start, r.gained, r.seconds, r.work = 0, 0, None, False, 0.0, 0
        r.cut, r.faults = None, [why]
        try:
            r.foreign = func.foreign()
        except CRASH:
            r.foreign = []
        return r


OLDNAME = re.compile(r"(?:arg|loc)_[0-9a-f]+(?:_\d+)?|(?:si|di|dx|bx|cx|ax)_")
# the function itself, as cgen writes it last in the text: its type when that is int or void,
# what stands between, its name
OWN = re.compile(r"(?m)^(int|void)( (?:\w+ )*(\w+)\([^\n;{}]*\)\n(?:[^\n{}]*;\n)*\{\n)")


class Decompiler:
    def __init__(self, func, opts, budget=BUDGET):
        self.f, self.opts = func, [o for o in opts if o]
        # each try of a long function costs more: the search ends in a like time
        self.budget = min(budget, max(budget // 4, budget * LONG // max(func.end - func.start, 1)))
        self.compiles = 0
        self.graphs, self.some = {}, []
        self.memo = {}
        self.twins, self.spared = {}, 0      # {text as TCC sees it: (names, text, compiles)}
        self.likes = {}                      # the same, by the text with the signs TCC reads
        self.rough = {}                      # {text without any sign: the one not read yet}
        self.last = None                     # the text, names and state of the last compile made
        self.made = {}                       # {what a C was written from: its Try}, see tried()
        self.best = self.first = self.cut = None     # the nearest Try, the first one; see run()
        self.faults = []                     # errors of the tools' own
        with_headers(func.ob)
        if func.opt.pascal and not func.ob.words:
            func.ob.words = callwords.words(func.ob)

    def graph(self, cfg):
        """the lifted function under a configuration, or a Fail.  `fblock` is for cgen alone,
        and is lifted for itself all the same: cgen leaves its marks in what it is given"""
        key = repr(sorted(cfg.items()))
        if key not in self.graphs:
            f = self.f
            f.reset()
            f.returns = cfg.get("ret")
            f.returns_in = {4: {"al", "ah", "dl", "dh"}, 2: {"al", "ah"}, 1: {"al"}}.get(
                f.returns, set())
            try:
                g = lift.Lifter(f, cfg).run()
                self.graphs[key] = g, f.returns, f.lifter, dict(f.regparams), f.slots
            except lift.Fail as e:
                self.graphs[key] = e, None, None, {}, []
            except CRASH as e:
                self.graphs[key] = lift.Fail(self.crashed(e)), None, None, {}, []
        g, r, lifter, regparams, slots = self.graphs[key]
        if isinstance(g, lift.Fail):
            raise g
        self.f.returns, self.f.lifter, self.f.regparams = r, lifter, regparams
        self.f.slots = slots
        return g

    def crashed(self, e):
        """note an error of the tools' own, or let it out under DECOMPILE_DEBUG -> what it says"""
        if DEBUG:
            raise e
        why = trouble(e)
        if why not in self.faults:
            self.faults.append(why)
        return why

    def tried(self, cfg, picked):
        """attempt() in the search, which comes back to the same C more than once: a climb goes
        again the way that a shorter one went.  The second time the text would be one compiled
        already, and only writing it takes time; so the first Try is given again, a copy"""
        key = self.origin(cfg, picked)
        old = self.made.get(key) if key else None
        if old is None:
            t = self.attempt(cfg, picked)
            if key:
                self.made[key] = t
            if self.best is None or t.rank() < self.best.rank():
                self.best = t
            return t
        t = copy.copy(old)
        t.cfg, t.choices = cfg, Choices(picked)
        t.choices.seen = dict(old.choices.seen)
        return t

    def aside(self, cfg, picked):
        """tried(), for a reading that only counts if it is exact: if not, what the passes noted
        of the function is as before, for blocks() looks at the last reading's (Func.body)"""
        was = dict(vars(self.f))
        t = self.tried(cfg, picked)
        if t.score != 0:
            vars(self.f).clear()
            vars(self.f).update(was)
        return t

    def origin(self, cfg, picked):
        """all that the text of a try is written from, or None: the configuration, the choices
        that are not the first, and the graph as it is.  The first try of a graph settles what
        its blocks return (shape.Shaper), a later one may find that a value is used
        (Lifter.valued, which only grows), and cgen puts the words of a call together in the trees
        themselves (Lifter.turned counts that); so the same choices can give another text later.
        The key holds the nodes themselves, so no other gets the id of one"""
        if self.f.problem or not self.f.body:
            return None
        lift.unshift(self.f)
        try:
            g = self.graph(cfg)
        except lift.Fail:
            return None
        return repr(sorted(cfg.items())), frozenset((k, v) for k, v in picked.items() if v), \
            g.lifter.turned, len(g.lifter.valued), tuple((b.id, b.ret, tuple(b.stmts), *(
                tuple(x) if isinstance(x, list) else x for x in b.term)) for b in g.blocks)

    def attempt(self, cfg, picked, plain=None, called=None):
        """the C for a configuration and choices, compiled and compared -> Try.  called: {arg_4:
        the name to write}; True, only to find them, in the Try"""
        t = Try.none(cfg, Choices(picked, plain))
        f = self.f
        if f.problem:
            t.why = [f.problem]
            return t
        try:
            lift.unshift(f)                  # what the last try moved in the frame
            if f.body:
                g = self.graph(cfg)
                if plain is not None:        # which words of a call go together is seen again
                    for x, a, k in f.lifter.words.values():
                        x.a, x.f = a, k
                        f.lifter.turned += 1
                body, t.gotos = shape.Shaper(g, t.choices).run()
            else:
                f.returns, body = 0, []
                f.lifter = lift.Lifter(f, cfg)
            gen = cgen.Gen(f, body, t.choices)
            gen.fblock = cfg.get("fblock", 0)
            gen.called = {} if called in (None, True) else called
            t.text, names = gen.run()
            if called is True:
                t.called = cgen.Naming(gen).names()
            t.emits, t.parts = list(gen.emits), gen.parts
        except lift.Fail as e:
            t.why, t.first = [e.why], e.at
            return t
        except CRASH as e:
            t.why = [self.crashed(e)]
            return t
        if gen.unknown:
            t.why = sorted(set(gen.unknown))
            return t
        t.names = names
        if t.text in self.memo:
            old = self.memo[t.text]
            t.score, t.first, t.where, t.messages, t.far, t.text = old
            return t
        key, same = t.text, self.void(t.text)
        twin = self.twins.get(same)
        if twin is not None and twin[0] == names:
            # a text that differs from one compiled only in what TCC makes no code of: its
            # result is that one's.  It counts as a compile for the budget, so that the search
            # goes the way it went, and is not one
            t.score, t.first, t.where, t.messages, t.far, text = self.memo[twin[1]]
            if text != twin[1]:
                t.text = self.odd() + t.text
            self.compiles += twin[2]
            self.spared += twin[2]
            self.memo[key] = t.score, t.first, t.where, t.messages, t.far, t.text
            return t
        basis, signs = key if same is None else same, None
        rough = SIGN.sub("int", basis)
        if rough in self.rough:              # only then are the two read: that takes its time
            old, self.rough[rough] = self.rough[rough], None
            if old is not None and kinds.same(old[0], self.opts) is not None:
                self.likes.setdefault(kinds.same(old[0], self.opts), old[1:])
            signs = kinds.same(basis, self.opts)
        like = self.likes.get(signs)
        if like is not None and like[0] == names:
            # a text that differs from one compiled only in an int for an unsigned, or the other
            # way, where TCC does not read the sign (kinds.py): that one's result, counted the
            # same way
            t.score, t.first, t.where, t.messages, t.far, text = self.memo[like[1]]
            if text != like[1]:
                t.text = self.odd() + t.text
            self.compiles += like[2]
            self.spared += like[2]
            self.memo[key] = t.score, t.first, t.where, t.messages, t.far, t.text
            return t
        if plain is not None and gen.refused:
            # a readable form that TCC cannot take (cgen.Gen.refusal) is not compiled: it counts
            # as the compile that would refuse it, and is not one
            t.messages = "Error: " + gen.refused
            self.compiles += 1
            self.spared += 1
            self.last = t.text, dict(names), self.state()
            self.memo[key] = t.score, t.first, t.where, t.messages, t.far, t.text
            if same is not None:
                self.twins.setdefault(same, (dict(names), key, 1))
            return t
        spent = self.compiles
        at = self.judge(t, t.text, names)
        if t.score and f.stop < f.end and (f.opt.align or f.padded) and at % 2 != f.start % 2:
            u = Try()                        # -a pads a switch's table by the file's offset
            u.score = None
            self.judge(u, self.odd() + t.text, names)
            if u.score is not None and u.score < t.score:
                t.text = self.odd() + t.text
                t.score, t.first, t.where, t.far = u.score, u.first, u.where, u.far
        self.memo[key] = t.score, t.first, t.where, t.messages, t.far, t.text
        if same is not None:
            self.twins.setdefault(same, (dict(names), key, self.compiles - spent))
        if t.score is not None and signs is not None:        # only of a text TCC took
            self.likes.setdefault(signs, (dict(names), key, self.compiles - spent))
        elif t.score is not None and rough not in self.rough:
            self.rough[rough] = basis, dict(names), key, self.compiles - spent
        return t

    def void(self, text):
        """the text with void for the int that the function itself returns, where TCC makes the
        same object of the two, or None.  In C the type a function returns is read by a return
        with a value (stmtc.c:792-803, :814; without one only to warn, :805-808), at the end of
        the body to warn (cdecl.c:1146-1150), for the hidden parameter of a struct
        (cdecl.c:373-376), by the epilogue, which tells struct, union, long, far pointer and
        floating apart and nothing else (frame.c:274-314), by the debug records, and by what
        names the function again: so not with a return of a value, with -v, as C++, or where
        the name comes twice"""
        m = None
        for m in OWN.finditer(text):
            pass
        if m is None or re.search(r"\breturn\b(?!\s*;)", text[m.end():]) or \
                len(re.findall(rf"\b{re.escape(m[3])}\b", text)) != 1 or \
                any(o in ("-v", "-P") for o in self.opts):
            return None
        return text[:m.start()] + "void" + text[m.end(1):]

    def state(self):
        """what the comparison could read of the function beside a text and its names"""
        return tuple(sorted(self.f.copies, key=str)), repr(self.f.returns)

    def judge(self, t, text, names):
        """compile text and compare: t's score; -> where the function starts"""
        f = self.f
        self.compiles += 1
        self.last = text, dict(names), self.state()
        obj, t.messages = compile_c(text, self.opts)
        if obj is None:
            return 0
        ob = objview.Object(obj, f.opt)
        sym = self.unnamed(ob, names)
        me = f.name if f.ob.named(f.name) else next(
            (s for s, v in sym.items() if v == (f.name, 0)), None)
        g = ob.funcs.get(me) if ob.named(me) else None
        if g is None:
            return 0
        t.score, t.first, t.where = objview.Compare(f.ob, f, ob, g, sym, True).score()
        if t.score == 0 and any(q is not g and self.reach(n, q.far) for n, q in ob.funcs.items()):
            t.score, t.first, t.where = 1, f.start, [(f.start, f.start + 1)]
        t.far = t.first or 0
        return g.start

    def reach(self, name, far):
        """does what stands for a function of this file return another way than it does?  A caller
        does not show it when it only takes the address"""
        fs = self.f.ob.funcs
        p = fs.get(name) or fs.get(name[1:] if name[:1] == "_" else "_" + name)
        return p is not None and p.far != far

    def odd(self):
        """a function of an odd size, for the one that follows.  An empty one has 5 bytes; huge
        saves and loads DS in it (frame.c:203, :308), and -N tests the stack: with one of the two
        its size is even, and then it has an inc cx more"""
        opt = self.f.opt
        more = "_CX++; " if (opt.model == "h") != ("-N" in opt.list) else ""
        return f"void odd_size(void) {{ {more}}}" \
            "      /* the function starts at an odd offset */\n\n"

    def unnamed(self, ob, names):
        """{name in the compiled object: place} of the original's places without a name, from
        names, {C name: place}.  A name that could be of two places, or that the original gives
        to something else, stands for none"""
        a, out = self.f.ob, {}
        for n, v in names.items():
            if a.named(v[0]) and v[1] == 0:
                continue                     # it has a name: only that one will do
            got = [s for s in dict.fromkeys((n, "_" + n, n.upper())) if ob.named(s)]
            for s in got:
                ok = len(got) == 1 and not a.named(s) and out.get(s, v) == v
                out[s] = v if ok else None
        return {s: v for s, v in out.items() if v is not None}

    # -- the search

    def configs(self):
        """other readings of the registers, tried when the first is not exact"""
        f = self.f
        out = []
        r = f.returns
        for reg in f.saved:
            if reg not in f.regparams:
                out.append({"scratch": (reg,)})
        if len(f.saved) == 2 and not f.regparams:
            out.append({"scratch": ("si", "di")})
        calls = any(x.raw[0] in (0xE8, 0x9A) or x.raw[0] == 0xFF and x.raw[1] >> 3 & 7 in (2, 3)
                    for x in f.body)
        for regs in dict.fromkeys(f.held.get(k, ()) for k in ("loop", "join")):
            if regs:
                out.insert(0, {"regvars": regs})
        if not calls:
            for regs in (("dx",), ("bx",), ("cx",), ("dl",), ("bl",), ("cl",), ("dx", "bx"),
                         ("dx", "cx"), ("dx", "bx", "cx"), ("dl", "bl"), ("dl", "cl"),
                         ("dl", "bl", "cl")):
                out.append({"regvars": regs})
        if r == 0:
            out.append({"ret": f.maybe or 2})
            out.append({"ret": f.maybe or 2, "bare": 1})
            if f.maybe:                      # one way out returns what it stored
                out += [{**c, "ret": f.maybe} for c in out if "regvars" in c]
        elif r:
            out += [{"ret": k} for k in (0, 2, 1, 4) if k != r]
            out.append({"bare": 1})          # return; in a function that returns a value
        if getattr(getattr(f, "lifter", None), "machine", False):
            out.insert(0, {"machine": 1})
        if getattr(getattr(f, "lifter", None), "idled", False):
            out.insert(0, {"idle": 1})       # c ? *p : f(); whose value nothing uses
        if getattr(getattr(f, "lifter", None), "either", False):
            out.insert(0, {"inner": 1})      # *++p for ++p; *p where the code does not tell
        if any(x.raw[0] == 0xC4 and x.raw[1] >> 3 & 7 != 3 for x in f.body):
            out.append({"les": 1})           # les si: _ES = FP_SEG(p); _SI = FP_OFF(p)
        if getattr(getattr(f, "lifter", None), "spills", False):
            out.append({"ldvars": 1})        # a variable, not a number kept through a call
        if f.locals and f.opt.regs and len(f.saved) < 2:
            out.append({"volatile": 1})      # in the frame with a register free: something of
        out.append({"near": 1})              # the C that leaves no code kept it there
        if getattr(getattr(f, "lifter", None), "told", False):
            out.append({"near": 2})
        if f.opt.pascal:
            out.append({"greedy": 1})
        return out

    def blocks(self):
        """configurations with a variable of an inner block in DX, BX, CX or AX, where the code
        may have one (lift.Lifter.scopes): all of them, those that are not in AX, each alone;
        and with SI or DI as the variables of several blocks (lift.Lifter.webs), with those;
        and with SI or DI a variable in some blocks and the code's own elsewhere
        (lift.Lifter.lent), after the first"""
        if not self.f.body:                  # only a ret: attempt() lifts nothing, so no graph
            return []
        plain = self.graphs["[]"][2]         # the lifter of the plain reading
        if plain is None:
            return []
        try:
            found, webs = plain.scopes(), plain.webs()
        except CRASH as e:
            self.crashed(e)
            return []
        try:
            cut = plain.parts(found)
        except CRASH as e:
            self.crashed(e)
            cut = found
        found = [(r, lo, hi, f"{r}{k}") for k, (r, lo, hi) in enumerate(found, 1)]
        webs = [(r, lo, hi, f"{r}{k}") for k, (r, lo, hi) in enumerate(webs, 1)]
        cut = [(r, lo, hi, f"{r}{k}") for k, (r, lo, hi) in enumerate(cut, 1)]
        rest = [x for x in found if x[0] not in ("ax", "al")]
        sets = [rest, found] + [[x] for x in rest[:4]] + [[x for x in found if x not in rest]]
        if len(cut) > len(found):            # each block its own variable in the register
            sets[2:2] = [[x for x in cut if x[0] not in ("ax", "al")], cut]
        if webs:
            sets += [webs, webs + rest, webs + found]
        out = []
        for s in sets:
            if s and {"block": tuple(s)} not in out:
                out.append({"block": tuple(s)})
        try:
            lent = plain.lent()
        except CRASH as e:
            self.crashed(e)
            lent = []
        if lent:                             # SI or DI the code's own, but in its blocks
            lent = [(r, lo, hi, f"{r}{k}") for k, (r, lo, hi) in enumerate(lent, 1)]
            regs = tuple(dict.fromkeys(x[0] for x in lent))
            out[1:1] = [{"scratch": regs, "block": tuple(s)}
                        for s in ([lent + rest, lent] if rest else [lent])]
        return out

    def matters(self, cfg, top):
        """a reading of the blocks if it can mend what top differs in, or None.  A variable
        in DX, BX, CX or AX changes the code of its own addresses: the register is free there
        with or without it (regvars.c:192-247).  So the reading is worth a compile only if top
        differs at an instruction that uses one of its registers there, or next to one.  SI
        or DI as two variables changes who gets the registers (regvars.c:155-180): where SI,
        DI or the frame is used.  All of the reading or nothing: which register a variable
        gets depends on the others of its scope"""
        plain = self.graphs["[]"][2]
        told = top.score is not None and top.where and plain is not None
        self.kept = None
        if not told:                         # nothing to go by: all of it
            return cfg
        keep = []
        for x in cfg["block"]:
            if x[:3] not in self.worth:
                self.worth[x[:3]] = self.touched(plain, *x[:3], top.where)
            if self.worth[x[:3]]:
                keep.append(x)
        self.kept = keep
        return cfg if keep else None

    def touched(self, lifter, r, lo, hi, where):
        """is one of the places that differ, where, at an instruction from lo to hi that uses r,
        or next to one?  For SI and DI anywhere that uses them or the frame (matters)"""
        body = self.f.body
        us = {"si", "di"} if r in ("si", "di") else set(lift.UNITS.get(r, (r,)))
        for k, y in enumerate(body):
            if r in ("si", "di"):
                w = y.start, y.end
            elif lo <= y.start < hi:
                w = body[max(k - 1, 0)].start, body[min(k + 1, len(body) - 1)].end
            else:
                continue
            if not any(a < w[1] and e > w[0] or a == e and w[0] <= a <= w[1] for a, e in where):
                continue
            rd, wr = lifter.reads(y)
            if us & (rd | wr) or r in ("si", "di") and \
                    y.ins.memory_base == lift.iced_x86.Register.BP:
                return True
        return False

    def given(self, cfg):
        """a reading of the blocks where a register that a parameter is loaded into, before
        anything else is done, is the parameter's: a variable of the function and not of a
        block.  A variable set from a parameter gets its value by way of AX"""
        body, params, first = self.f.body, [], 6 if self.f.far else 4
        for x in body:
            i = x.ins
            q = lift.R16.get(i.op0_register) or next(
                (lift.UNITS[n][h] for v, (n, h) in lift.R8.items() if v == i.op0_register), None)
            if i.mnemonic != lift.iced_x86.Mnemonic.MOV or q is None or \
                    i.memory_base != lift.iced_x86.Register.BP or \
                    i.memory_index != lift.iced_x86.Register.NONE or \
                    not first <= i.memory_displacement < 0x80:
                break
            params.append((x.start, q))
        mine = [x for x in cfg["block"] if (x[1], x[0]) in params]
        if not mine:
            return cfg
        regs = tuple(dict.fromkeys(cfg.get("regvars", ()) + tuple(x[0] for x in mine)))
        us = set().union(*(lift.UNITS.get(q, (q,)) for q in regs))      # no block has it then
        out = {**cfg, "regvars": regs, "block": tuple(
            x for x in cfg["block"] if not us & set(lift.UNITS.get(x[0], (x[0],))))}
        if not out["block"]:
            del out["block"]
        return out

    def sound(self, cfg):
        """a reading of the blocks without the variables that the code there cannot be, by the
        lifter, or None: the one at the address it stops at, or else the first without which
        it does not stop.  No compile is made"""
        while cfg is not None:
            try:
                self.graph(cfg)
                return cfg
            except lift.Fail as e:
                if "block" not in cfg:
                    return None
                here = [x for x in cfg["block"] if x[1] <= e.at < x[2]]
                # SI or DI there only when it is none of the others: the code uses them less
                here = [x for x in here if x[0] not in ("si", "di")] or here
                left = [x for x in cfg["block"] if x not in here]
                if len(left) in (0, len(cfg["block"])):
                    return None              # all of them, or none that is to blame
                cfg = {**cfg, "block": tuple(left)}
        return None

    def nearer(self, best):
        """from a reading, the nearest one that changes of one variable at a time give, each where
        the C still differs (moves), and again from what the first that helps gives -> the
        best Try.  Which values of DX, BX and CX are a variable of a block and which the code's
        own is told only by what a C without the variable compiles to (Lifter.lives)"""
        if self.f.problem or not self.f.body or best.score is None:
            return best                      # nothing was lifted, or nothing compiled
        try:
            self.graph({})
            lifter = self.f.lifter
            lives, webs = lifter.lives(), lifter.webs()
        except lift.Fail:
            return best                      # nothing to go by but the reading's own
        except CRASH as e:
            self.crashed(e)
            return best
        spent, better, seen = self.compiles, True, []
        while better and best.score:
            better = False
            for base, some in self.moves(best, lifter, lives, webs):
                if self.compiles - spent >= self.budget // 8:
                    break
                units = [(set(lift.UNITS.get(q, (q,))), lo, hi) for q, lo, hi in some]
                kept = [y for y in base.get("block", ()) if not any(
                    set(lift.UNITS.get(y[0], (y[0],))) & u and y[1] < hi and lo < y[2]
                    for u, lo, hi in units)]
                cfg = self.given({**base, "block": tuple(kept) + tuple(
                    (q, lo, hi, f"{q}{lo:x}") for q, lo, hi in some)})
                if cfg in seen:
                    continue
                seen.append(cfg)
                t = self.tried(cfg, best.choices.picked)
                if t.score is not None and t.rank() < best.rank():
                    best, better = t, True
                    break
        self.budget += self.compiles - spent
        return best

    def moves(self, best, lifter, lives, webs):
        """the changes of the reading of best: [(configuration, variables of blocks added)]"""
        cfg, had = best.cfg, tuple(best.cfg.get("block", ()))
        self.graph(cfg)                      # whose parameters are in registers
        said = [x[:3] for x in had]
        # a value more is a variable
        out = [(cfg, [x]) for x in lives
               if x not in said and self.touched(lifter, *x, best.where)]
        here = [x for x in had if x[0] not in ("si", "di") and
                self.touched(lifter, *x[:3], best.where)]
        # two values, one after the other, are one variable that is set again; a value never read
        # is no variable alone, for one named once gets no register (regvars.c:77, :169, :243)
        idle = [x for x in lives if x not in said and x[2] == lifter._end(x[1]) and
                self.touched(lifter, *x, best.where)]
        row = sorted([x for x in said if x[0] not in ("si", "di")] + idle,
                     key=lambda x: (x[0][0], x[1]))
        out += [(cfg, [(max(a[0], b[0], key=lambda q: q[1] == "x"), a[1], b[2])])
                for a, b in zip(row, row[1:])
                if a[0][0] == b[0][0] and (a in said or b in said) and any(
                    x[:3] in (a, b) for x in here + idle)]
        # the same, where the reading has the value that AX gets from the first of them
        out += [({**cfg, "block": tuple(y for y in had if y is not x)},
                 [(a[0], a[1], b[2])]) for a, b in zip(lives, lives[1:]) for x in here
                if b in idle and a[0] == b[0] and x[0][0] == "a" and x[1] < a[2] and a[1] < x[2]]
        # SI and DI are variables of blocks too
        out += [(cfg, webs)] if webs and had and not any(
            q in ("si", "di") for q, _, _ in said) else []
        # what was a register of the function is one of blocks
        regs = [q for q in cfg.get("regvars", ()) if q not in self.f.regparams]
        us = set().union(*(lift.UNITS.get(q, (q,)) for q in regs))
        left = tuple(q for q in cfg.get("regvars", ()) if q not in regs)
        out += [({**{k: v for k, v in cfg.items() if k != "regvars"},
                  **({"regvars": left} if left else {})},
                 [x for x in lives if us & set(lift.UNITS.get(x[0], (x[0],)))])] if regs else []
        # a value less is a variable
        out += [({**cfg, "block": tuple(y for y in had if y is not x)}, [])
                for x in here if len(had) > 1]
        return out

    def readings(self, top):
        """the readings with a variable of an inner block in a register (blocks) that can mend
        what top differs in (matters), each alone and with top's own configuration"""
        if self.f.problem:
            return []
        out, seen, some = [], [], []
        self.worth = {}
        for cfg in self.blocks():
            cfg = self.sound(self.given(cfg))
            cfg = cfg and "block" in cfg and self.matters(cfg, top)
            if not cfg or [x[:3] for x in cfg["block"]] in seen:
                continue
            seen.append([x[:3] for x in cfg["block"]])
            both = {**top.cfg, **cfg}
            if "scratch" in top.cfg and "scratch" in cfg:
                both["scratch"] = tuple(dict.fromkeys(top.cfg["scratch"] + cfg["scratch"]))
            out += [cfg, both] if top.cfg else [cfg]
            if self.kept and len(self.kept) < len(cfg["block"]):
                some.append({**cfg, "block": tuple(self.kept)})
        self.some = [c for k, c in enumerate(some)
                     if [x[:3] for x in c["block"]] not in seen and c not in some[:k]]
        if self.f.locals:                    # and with the frame by blocks: a block that has a
            out = [c for cfg in out          # variable in a register may have one there too
                   for c in ((cfg, {**cfg, "fblock": 1}) if "fblock" not in cfg else (cfg,))]
        return out

    def fewer(self, top, best):
        """the readings of the blocks with only the variables that can mend what top differs
        in (matters), when all else has failed -> the best Try.  A variable in DX, BX, CX or AX
        changes the code of its own addresses only (regvars.c:192-247), so one that cannot
        matter may be left out; but which register a variable gets depends on the others of
        its scope (regvars.c:157), so the whole readings come first and these last, with
        compiles of their own"""
        spent, out = self.compiles, []
        for cfg in self.some:
            for c in (cfg, {**top.cfg, **cfg}) if top.cfg else (cfg,):
                if self.compiles - spent < self.budget // 8 and not (out and out[-1].score == 0):
                    out.append(self.tried(c, {}))
        out.sort(key=lambda t: t.rank())
        if out and out[0].score is not None and out[0].rank() < best.rank():
            best = out[0]
            if best.score != 0:
                self.budget += self.budget // 8
                t = self.climb(best, self.budget)
                if t.rank() < best.rank():
                    best = t
        return best

    def inner(self, todo):
        """the readings of the blocks tried, best first.  They are tried apart and with compiles
        of their own, so that the search for the other readings is what it was without them"""
        spent, out = self.compiles, []
        for c in todo:
            if self.compiles - spent < self.budget // 8 and not (out and out[-1].score == 0):
                out.append(self.tried(c, {}))
        self.budget += self.compiles - spent
        return sorted(out, key=lambda t: t.rank())

    def run(self):
        """the search, the readable forms and the names -> Result.  Each takes no more steps than
        it may (lift.Work): what the search found until then is the result, and an exact C stays
        what it was before the forms or the names that took too many"""
        t0, was = time.perf_counter(), lift.WORK[0]
        work = lift.WORK[0] = lift.Work(WORK)
        try:
            try:
                best = self.search()
            except lift.Spent:
                self.cut = f"it takes more than {WORK} steps of work (lift.Work)"
                best = self.best or Try.none({}, Choices())
            work.limit = work.n + WORK // 4
            if best.score == 0 and FINE:
                try:
                    old, best = best, self.polish(best)
                    best.choices.picked = old.choices.picked
                except lift.Spent:
                    best = old
                work.limit = work.n + WORK // 4
            return self.result(best, t0, work)
        finally:
            lift.WORK[0] = was

    def search(self):
        """the readings and the choices -> the best Try"""
        best = first = self.first = self.tried({}, {})
        if best.score != 0 and not self.f.problem and self.f.locals and lift.unjoined(self.f):
            # two ends that -O left apart use one place of the frame: two variables there
            # (lift.unjoined), so the frame by blocks is read before any other reading
            spent = self.compiles
            t = self.tried({"fblock": 1}, {})
            self.budget += self.compiles - spent
            if t.score == 0:
                best = t
        if best.score != 0:
            tries = [best]
            ax = any(w == f"a value in {r} from nowhere" for w in best.why or ()
                     for r in ("ax", "al"))
            for cfg in [{"regvars": r} for r in (("ax",), ("al",), ("ax", "dx"), ("ax", "bx"),
                                                 ("ax", "dx", "bx")) if ax] + self.configs() \
                    if not self.f.problem else ():
                if self.compiles >= self.budget // 4:
                    break
                tries.append(self.tried(cfg, {}))
                if tries[-1].score == 0:
                    break
            tries.sort(key=lambda t: t.rank())
            if tries[0].score != 0 and not self.f.problem:   # two of them together
                top = tries[0].cfg
                if tries[0].score is not None and "regvars" in top and "scratch" not in top:
                    more = [{**top, "scratch": (r,)} for r in self.f.saved
                            if r not in self.f.regparams]    # i in DX, and *p++ through SI: BX
                    self.budget += len(more)                 # holds x[i].  Exact at once, or no
                    tries = [t for t in (self.aside(c, {}) for c in more)
                             if t.score == 0][:1] + tries
                for t in tries[1:9]:
                    if self.compiles >= self.budget // 3 or t.score is None and top:
                        break
                    if any(k in top for k in t.cfg):
                        continue
                    tries.append(self.tried({**top, **t.cfg}, {}))
                    if tries[-1].rank() < tries[0].rank():
                        top = tries[-1].cfg
                tries.sort(key=lambda t: t.rank())
            best = plain = tries[0]
            texts = {}                       # the plain reading is always among them
            for t in sorted(tries, key=lambda t: (t is not tries[0], t is not first)):
                if t.score is not None:
                    texts.setdefault(t.text, t)
            tries, even = list(texts.values())[:4], None
            # the frame with a variable for each arm or part that sets a place anew (cgen.Gen.
            # frame_blocks): one compile of its own, and none where it is the same text
            if best.score != 0 and not self.f.problem and self.f.locals:
                spent = self.compiles
                t = self.tried({**plain.cfg, "fblock": 1}, {})
                self.budget += self.compiles - spent
                if t.score is not None and t.rank() < plain.rank():
                    tries = ([t] + tries)[:4]
                    best = plain = t
                elif t.score and t.rank() == plain.rank() and t.text != plain.text:
                    even = t                 # as near: see below
            # the readings of the blocks: the first, which has every variable not in AX; if
            # it brings the C no nearer, a short climb before the others, of no more compiles
            # than they would take: what a choice or two mends is found without them.  The
            # climb below goes the same way again, and what was compiled here costs it
            # nothing (memo)
            todo = self.readings(plain) if best.score != 0 else []
            if todo and tries and tries[0] is plain:
                t = self.climb(plain, self.compiles + 2)
                if t.score == 0:
                    best, todo = t, []
            mine = self.inner(todo[:1])
            if mine and not mine[0].rank() < plain.rank() and tries and tries[0] is plain:
                t = self.climb(plain, self.compiles + len(todo))
                if t.score == 0:
                    best = t
            if mine and mine[0].score != 0 and best.score != 0:
                mine = sorted(mine + self.inner(todo[1:]), key=lambda t: t.rank())
            if mine and mine[0].score == 0:
                best = mine[0]
            for old in sorted([plain] + mine[:1], key=lambda t: t.rank()):
                # from the second not where it is much further: what it lacks is most of the C
                if best.score == 0 or old is not best and best.score and (
                        old.score is None or old.score > 2 * best.score):
                    break
                t = self.nearer(old)
                if t.rank() < best.rank():
                    best = t
                if best.score != 0 and t.rank() < plain.rank():
                    # climbed first: what is left of it is not a block's.  But a few steps from
                    # each start before all those from one, for the nearest is not always the
                    # one that gets there; the climbs below go the same way again (memo).  The
                    # best reading that leaves SI and DI to the function is a start too: a C
                    # with them by blocks can look nearer and be further
                    left = [x for x in mine[1:] if x.score is not None and not any(
                        y[0] in ("si", "di") for y in x.cfg.get("block", ()))
                        and x.text != mine[0].text]
                    for x in [t] + tries + mine[:1] + left[:1]:
                        if best.score != 0:
                            x = self.climb(x, self.compiles + self.budget // 16)
                            best = min(best, x, key=lambda t: t.rank())
                    tries, mine = ([t] + tries)[:4], []
                    break
            for k, t in enumerate(tries):    # the last one may spend all that is left
                if best.score == 0:
                    break
                left = self.budget - self.compiles
                t = self.climb(t, self.compiles + (left if k == len(tries) - 1 else left // 2))
                if t.rank() < best.rank():
                    best = t
            if best.score != 0 and mine and mine[0].score is not None and (
                    mine[0].rank() < plain.rank()):
                self.budget += self.budget // 4
                t = self.climb(mine[0], self.budget)
                if t.rank() < best.rank():
                    best = t
            if best.score != 0 and even is not None:
                # the frame by blocks was as near as the plain reading, and nothing made that
                # one exact: each arm's variable has a type of its own there
                self.budget += self.budget // 8
                t = self.climb(even, self.budget)
                if t.rank() < best.rank():
                    best = t
            if best.score and "regvars" in best.cfg and "scratch" not in best.cfg:
                for r in [r for r in self.f.saved if r not in self.f.regparams]:
                    t = self.tried({**best.cfg, "scratch": (r,)}, {})
                    if t.rank() < best.rank():               # one register more is explained
                        self.budget += self.budget // 16
                        best = self.climb(t, self.compiles + self.budget // 16)
                        break
            if best.score and not self.f.problem and self.f.locals and self.f.opt.regs and \
                    not any("volatile" in t.cfg for t in (best, plain)):
                # in the frame though DX, BX or CX was free, with no call (regvars.c:192-247), or
                # loaded again there: int v[2].  Only if that is all: a start it is not
                for cfg, picked in (({}, {}), ({"fblock": 1}, {}), (best.cfg, best.choices.picked)):
                    t = self.aside({**cfg, "volatile": 1}, picked)
                    if t.score == 0:
                        best = t
                        break
            if best.score and "past" not in best.cfg and getattr(self.graphs.get(
                    repr(sorted(best.cfg.items())), (None,) * 3)[2], "past", False):
                self.budget += self.budget // 8      # if (!s) goto bad; before a loop
                t = self.climb(self.tried({**best.cfg, "past": 1}, {}),
                               self.compiles + self.budget // 8)
                if t.score == 0:
                    best = t
            if best.score != 0 and self.some:
                best = self.fewer(plain, best)
            if best.score:
                best = self.led(best)
        return best

    def led(self, best):
        """(p + i)[j] where the best reading has q[p + i], which is the same code
        (lift.Lifter._pointer): last, for nothing says that it is so but a C that comes nearer"""
        lifter = self.graphs.get(repr(sorted(best.cfg.items())), (None,) * 3)[2]
        if not getattr(lifter, "leads", False) or best.cfg.get("near"):
            return best
        self.budget += 1
        t = self.tried({**best.cfg, "near": 3}, best.choices.picked)
        if t.score and t.rank() < best.rank():
            t = self.climb(t, self.compiles + self.budget // 16)
        return min(best, t, key=lambda t: t.rank())

    def result(self, best, t0, work):
        """the names, the proof, and the Result"""
        frame = {}
        if best.text and best.score is not None:
            try:
                best, frame = self.named(best)
            except lift.Spent:               # the names by place, then
                pass
        if best.score == 0 and not self.last == (best.text, best.names, self.state()):
            # the text that is given, compiled once more from nothing; but not where the last
            # compile made was of this very text with these names, as it is after the names
            # by use or the readable forms: that one is the proof.  The same text is the same
            # object, but for the time of the source written in it (omfwrite.c:361-372)
            proof = Try()
            proof.score = None
            self.judge(proof, best.text, best.names)
            best.score = proof.score
        if best.score is None and best.why and best.text:    # a text with holes: say so when
            self.compiles += 1                               # TCC does not take it either
            obj, messages = compile_c(best.text, self.opts)
            if obj is None:
                best.why = best.why + ["the C does not compile: " + _message(messages)]
        r = Result()
        r.names, r.frame = getattr(best, "names", {}), frame
        r.emits, r.parts = best.emits, best.parts
        r.verdict = "EXACT" if best.score == 0 else "NEAR" if best.score is not None else \
            "INCOMPLETE"
        r.text, r.score, r.first, r.where = best.text, best.score, best.first, best.where
        r.foreign = [] if best.score == 0 else self.f.foreign()
        r.why = best.why or ([] if best.score is not None or not best.text and self.cut else
                             ["the C does not compile: " + _message(best.messages)])
        r.why = r.why + [self.cut] * (self.cut is not None and best.score is None)
        r.cut, r.faults, r.work = self.cut, self.faults, work.n
        start = self.first.score if self.first is not None else None
        r.compiles, r.gotos, r.start = self.compiles - self.spared, best.gotos, start
        r.gained = start != 0 and best.score == 0
        r.picked, r.cfg = dict(best.choices.picked), best.cfg
        r.seconds = time.perf_counter() - t0
        return r

    def named(self, best):
        """the same text with names from the use of each variable, if the bytes are the same ->
        (Try, {name: where it is, bp+4, bp-2 or si})"""
        t, plain, called = best, best.choices.plain, None
        if cgen.BY_USE:
            t = self.attempt(best.cfg, best.choices.picked, plain, True)
            called = getattr(t, "called", None)
            if called and t.text == best.text:
                t = self.attempt(best.cfg, best.choices.picked, plain, called)
            if t.score != best.score:
                t, called = best, None
        called = called if called else {}
        by = {new: old for old, new in called.items()}
        words = set(re.findall(r"\w+", t.text))
        olds = {n: by.get(n, n) for n in words if n in by or OLDNAME.fullmatch(n) and
                n not in called}
        return t, {n: old.replace("arg_", "bp+").replace("loc_", "bp-").rstrip("_")
                   for n, old in sorted(olds.items())}

    def shared(self):
        """the structs that the object's functions share, worked out once"""
        ob, far = self.f.ob, self.f.model in "clh"
        had = getattr(self.f, "lifter", None)
        all_ = [Decompiler(f, self.opts) for f in ob.funcs.values() if f.body and not f.problem]
        was = lift.WORK[0]
        for last in (False, True):           # again, with what the first look says of pointers
            seen = []
            for d in all_:
                if d.cut:
                    continue
                lift.WORK[0] = lift.Work(WORK // 16)      # its own: no neighbour takes this one's
                try:
                    lift.unshift(d.f)
                    g, pick = d.graph({}), Choices(None, frozenset())
                    gen = cgen.Gen(d.f, shape.Shaper(g, pick).run()[0], pick)
                    seen.append(gen.look_only())
                except lift.Spent:
                    d.cut = True             # not again
                except lift.Fail:
                    pass                     # it says nothing: its own result tells why
                except TimeoutError:
                    raise
                except Exception as e:       # nor does its trouble touch this one
                    self.crashed(e)
                finally:
                    lift.WORK[0] = was
            records = cgen.records([n for n, _ in seen], far)
            ob.agreed, ob.widths = cgen.agree([s for _, s in seen], far)
            if not last:
                ob.agreed = {a: t for a, t in ob.agreed.items() if cgen.free(t)}
        ob.records = records
        self.f.lifter = had

    def polish(self, best):
        """an exact text in readable forms, as many as give the same bytes: all of them at once;
        then without those next to what differs; then by halves"""
        if self.f.ob.records is None:        # always, that a text does not depend on what was
            self.shared()                    # asked before it
        limit = self.compiles + max(6, self.budget // 10)

        def attempt(plain):
            return self.attempt(best.cfg, best.choices.picked, frozenset(plain))
        plain = set()
        t = attempt(plain)
        shares = {k for k in t.choices.sites if isinstance(k[0], tuple) and k[0][0] == "share"}
        if t.score != 0 and shares:          # a struct as the object has it does not do here:
            u = attempt(shares)              # which one?
            if u.score == 0:
                todo = [sorted(shares, key=str)]
                while todo and self.compiles < limit:
                    some = todo.pop()
                    if len(some) == len(shares) == 1:
                        break
                    v = attempt(shares - set(some))
                    if v.score == 0:
                        u, shares = v, shares - set(some)
                    elif len(some) > 1:
                        todo += [some[len(some) // 2:], some[:len(some) // 2]]
                return u
            if u.score is not None and (t.score is None or u.score < t.score):
                plain, t = shares, u
        while t.score and self.compiles < limit:
            left = [k for k in t.choices.sites if k not in plain]
            worst = t.score
            for spot, _ in t.where or ((t.first, 0),):
                d = min((abs(t.choices.sites[k] - spot) for k in left), default=0)
                plain |= {k for k in left if abs(t.choices.sites[k] - spot) == d}
            t = attempt(plain)
            if t.score is None or t.score >= worst:
                break
        if t.score == 0:
            return t

        def by_kind(keys):
            kinds = {}
            for k in sorted(keys, key=str):  # first the headers, all at once: one of them with
                lib = isinstance(k[0], tuple) and k[0][0] == "lib"       # a struct for FILE is
                kinds.setdefault("lib" if lib else k[0], []).append(k)   # refused
            first = kinds.pop("lib", None)
            return list(kinds.values()) + ([first] if first else [])
        good, plain, sure = best, set(t.choices.sites), False    # plain: what is not proved yet
        todo = by_kind(plain)
        while todo and self.compiles < limit:
            some = todo.pop()
            u = attempt(plain - set(some))
            if u.score == 0:
                good, plain = u, plain - set(some)
            elif good is best and not sure:  # not one so far: is it exact with all of them plain?
                sure, u = True, attempt(plain)
                more = set(plain)
                while u.score != 0 and not set(u.choices.sites) <= more and self.compiles < limit:
                    more |= set(u.choices.sites)     # where one is plain others can be written
                    u = attempt(more)
                if u.score == 0:
                    good, plain = u, more
                    todo = by_kind(plain)
                elif len(some) > 1:
                    todo += [some[len(some) // 2:], some[:len(some) // 2]]
            elif len(some) > 1:
                todo += [some[len(some) // 2:], some[:len(some) // 2]]
        return good

    def climb(self, t, limit):
        """change one choice at a time, the ones nearest to the first difference first, and keep
        what brings the C nearer; until exact, or nothing helps, or the budget is spent"""
        best = t
        while best.score and self.compiles < limit:
            better = None
            cands = []
            spots = [a for a, _ in best.where] or [best.first]
            early = min(spots) - self.f.start < 16
            for key, (n, ats) in best.choices.seen.items():
                d = min((min(abs(a - s) for s in spots) if a else 40) for a in ats)
                if early and key[0] in ("step", "reg"):
                    d = -100                 # another variable got the register
                elif key[0] == "reg" and len(spots) > 5:
                    d = -50                  # SI for DI all over
                if key[0] == "mkfp":         # one way for the whole function
                    d = -1
                if key[0] in ("guard", "else", "split"):         # the last ones to try
                    d += 1000
                for k in range(1, n):
                    cands.append((d + 6 * (k - 1), len(cands), key, k))
            cands.sort()
            for _, _, key, k in cands[:max(20, limit // 3)]:
                if self.compiles >= limit:
                    break
                picked = dict(best.choices.picked)
                old = picked.get(key, 0)
                n = best.choices.seen[key][0]
                picked[key] = (old + k) % n
                u = self.tried(best.cfg, picked)
                if u.score is not None and u.rank() < best.rank():
                    better = u
                    break
            if better is None:
                break
            best = better
        return best


def _message(text):
    m = re.search(r"Error[^\n]*?: *([^\n]*)", text)
    return (m[1] if m else text.strip()[-100:]).strip()


def decompile(ob, name, opts, budget=BUDGET):
    """the Result of a function.  Whatever its code is, nothing is raised and it ends: an error of
    the tools' own is INCOMPLETE, and says what and where (with DECOMPILE_DEBUG it is raised).
    Not so a TimeoutError, which is a clock of the caller's"""
    func = ob.func(name)
    try:
        return Decompiler(func, opts, budget).run()
    except TimeoutError:
        raise
    except Exception as e:
        if DEBUG:
            raise
        return Result.none(func, trouble(e))


def whole(ob, opts, budget=BUDGET, names=None):
    """the functions of an object and its data as one C file: whole.Whole, with its text, verdict,
    funcs, data, why, and names, the new names of publics; names: those to use
    (whole.join_names)"""
    sys.modules.setdefault("decompile", sys.modules[__name__])   # one library in a process
    import whole as file
    return file.Whole(ob, opts, budget, names=names)


def report(f, r):
    """the comment that says how sure the C is"""
    head = f"/* {f.name}: {r.verdict}"
    if r.verdict == "EXACT":
        head += f", {f.end - f.start} bytes"
    elif r.verdict == "NEAR":
        head += f", {r.score} of {f.end - f.start} bytes differ, at " + ", ".join(
            f"{a - f.start:x}h" for a, _ in r.where[:8])
    else:
        head += ": " + "; ".join(r.why)
        if r.first:
            head += f" (at {r.first - f.start:x}h)"
    if getattr(r, "cut", None) and r.verdict == "NEAR":
        head += "; the search was cut: " + r.cut
    if getattr(r, "foreign", None):
        head += "; not C that TCC compiled: " + ", ".join(r.foreign[:3])
    if r.emits:
        head += "; no C gives " + ", ".join(dict.fromkeys(r.emits)) + ": __emit__"
    return head + " */"


def offsets(path):
    """the offsets in a file of --strings"""
    out = []
    for k, line in enumerate(Path(path).read_text("latin1").splitlines(), 1):
        line = line.split("#")[0].strip()
        if not re.fullmatch(r"(0[xX][0-9a-fA-F]+|\d+)?", line):
            raise ValueError(f"{path}, line {k}: {line} is no offset")
        if line:
            out.append(int(line, 16 if line[:2] in ("0x", "0X") else 10))
    return out


def pairs(path):
    """the (offset, size) of a file of --constants, two numbers a line"""
    out = []
    for k, line in enumerate(Path(path).read_text("latin1").splitlines(), 1):
        two = line.split("#")[0].split()
        if two and not (len(two) == 2 and all(re.fullmatch(r"0[xX][0-9a-fA-F]+|\d+", x)
                                              for x in two)):
            raise ValueError(f"{path}, line {k}: not an offset and a size")
        if two:
            out.append(tuple(int(x, 16 if x[:2] in ("0x", "0X") else 10) for x in two))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--opts", required=True)
    ap.add_argument("--obj")
    ap.add_argument("--src")
    ap.add_argument("--func")
    ap.add_argument("--budget", type=int, default=BUDGET)
    ap.add_argument("--explain", action="store_true", help="what was tried and picked")
    ap.add_argument("--strings", help="a file with the offsets of _DATA where strings begin")
    ap.add_argument("--constants", help="a file with the offset in _DATA and the size of numbers "
                    "that are constants, not variables")
    ap.add_argument("--whole", action="store_true", help="the object as one C file")
    ap.add_argument("--names-out", help="with --whole: write there the names of publics that had "
                    "to be changed, `name new_name` a line (tools/whole.py joins a program's)")
    ap.add_argument("--names", help="with --whole: a file of them to use, those and no others")
    ap.add_argument("--old-names", action="store_true", help="arg_4, loc_2 and si_, by where "
                    "they are, for the parameters and locals")
    a = ap.parse_args(argv)
    cgen.BY_USE = cgen.BY_USE and not a.old_names
    opts = a.opts.split()
    if a.obj:
        data = Path(a.obj).read_bytes()
    else:
        data, msg = compile_c(Path(a.src).read_text("latin1"), opts)
        if data is None:
            raise SystemExit(msg)
    try:
        ob = objview.Object(data, opts, offsets(a.strings) if a.strings else None,
                            pairs(a.constants) if a.constants else None)
    except ValueError as e:
        raise SystemExit(f"decompile: {e}")
    for text in ob.notices:
        print(f"decompile: {text}", file=sys.stderr)
    if a.whole:
        sys.modules.setdefault("decompile", sys.modules[__name__])
        import whole as file
        try:
            w = whole(ob, opts, a.budget, file.read_names(a.names) if a.names else None)
        except ValueError as e:
            raise SystemExit(f"decompile: {e}")
        if a.names_out:
            Path(a.names_out).write_text(file.names_text(w.names), "latin1")
        print(w.text, end="")
        return {"IDENTICAL": 0, "FUNCTIONS": 1, "JOINED": 1, "HOLES": 1}.get(w.verdict, 2)
    names = [ob.func(a.func).name] if a.func else list(ob.funcs)
    worst = 0
    for n in names:
        r = decompile(ob, n, opts, a.budget)
        print(report(ob.funcs[n], r))
        print(r.text)
        if a.explain:
            print(f"/* {r.compiles} compiles, {r.seconds:.2f} s, first try {r.start}, "
                  f"cfg {r.cfg}, picked {r.picked} */\n")
        worst = max(worst, {"EXACT": 0, "NEAR": 1, "INCOMPLETE": 2}[r.verdict])
    return worst


if __name__ == "__main__":
    sys.exit(main())
