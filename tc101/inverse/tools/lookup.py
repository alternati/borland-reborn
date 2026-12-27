"""Look bytes up in the inverse dictionary (docs/DICTIONARY.md).

    lookup.py [--db build/dict.sqlite] --optset bumpyz --hex "8b46fe 0346fc"  # one fragment
    lookup.py --optset bumpyz --obj X.OBJ [--func _f]      # cover each function's body
    lookup.py --optset bumpyz --src T.C [--func f]         # compile T.C first (libtcc101)

A hex string may write a fixup byte as ??.  The fragment mode prints the candidate C,
grouped by equivalence class.  The cover mode cuts a function's body into fragments (dynamic
programming over instruction boundaries), puts the target's constants and offsets into those
that need it, joins the parts of a statement, and prints each piece with its C and how sure
it is (Unit.level).  Needs iced-x86."""
import argparse
import array
import bisect
import re
import sqlite3
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import dictlib  # noqa: E402
import fit  # noqa: E402
import gendict  # noqa: E402

DB = HERE.parent / "build" / "dict.sqlite"
LEVELS = dictlib.LEVELS
# how a piece of a cover is known.  The first five are exact: the C proposed compiles to
# these bytes.  part: exact, but a part of a statement that was not joined, or a statement
# that takes a value from a register nothing before it explains.  jump: a lone jmp, which is
# control flow and no statement.  shape: only the instructions look alike.
EXACT = ("strict", "loose", "canon", "fit", "joined")
UNIT_LEVELS = EXACT + ("part", "jump", "shape")

_BIT = {(k, s): gendict.kind_bit(k, s) for k in gendict.KINDS for s in gendict.STARTS}


class Unit:
    """a piece of a cover: body[i:j], level (UNIT_LEVELS, None: not explained), kind, cands
    [fit.Bound or (c, ctx)] the likelier first"""
    __slots__ = ("i", "j", "level", "kind", "start", "cands", "frags")

    def __init__(self, i, j, level, kind=None, start=None, cands=(), frags=()):
        self.i, self.j, self.level, self.kind, self.start = i, j, level, kind, start
        self.cands, self.frags = list(cands), list(frags)

    def texts(self):
        return [fit.named(c) for c in self.cands] or [f["c"] for f in self.frags]


def rank(c, ctx):
    """how unlikely a candidate is: its length, casts, the rarer types"""
    n = len(c) + 6 * c.count("(") + 4 * len(re.findall(r"\bsigned|long\)|int\)", c))
    for t in re.findall(r"[:$]:?(\w+)(?::[gar]\b| )", ctx.split(" ", 1)[-1] + " "):
        n += {"i": 0, "uc": 0, "u": 1, "c": 1, "up": 0, "ul": 5, "l": 3}.get(t, 1)
        n += 3 * (t in ("ncp", "nup", "np", "nsp", "nqp"))
    return n, c, ctx


class Dictionary:
    def __init__(self, db=DB, optset="bumpyz"):
        if not Path(db).exists():
            raise SystemExit(f"lookup: no dictionary at {db} (make dictionary)")
        self.con = sqlite3.connect(db)
        self.optset = optset
        row = self.con.execute("SELECT maxins, hashes FROM prefix WHERE optset=?",
                               (optset,)).fetchone()
        if row is None:
            raise SystemExit(f"lookup: {db} has no option set {optset}")
        self.maxins = row[0]
        self.prefixes = array.array("q")
        self.prefixes.frombytes(row[1])
        self.keys = {}
        for level, h, k in self.con.execute("SELECT level, hashes, kinds FROM keys WHERE optset=?",
                                            (optset,)):
            hs, ks = array.array("q"), array.array("l")
            hs.frombytes(h)
            ks.frombytes(k)
            self.keys[level] = hs, ks
        self.g = gendict.load_grammar()
        self.compiler = fit.Compiler(optset, self.g)
        self._cands = {}

    @staticmethod
    def _find(arr, h):
        k = bisect.bisect_left(arr, h)
        return k if k < len(arr) and arr[k] == h else -1

    def kinds(self, level, key):
        """the kinds (bits) of the fragments with a key, 0 when none has it"""
        hs, ks = self.keys[level]
        k = self._find(hs, dictlib.hash_key(key))
        return ks[k] if k >= 0 else 0

    def match(self, ins, levels=LEVELS):
        """the best level at which the run of instructions is a key, with the key, or None"""
        k = dictlib.all_keys(ins)
        for level in levels:
            if self.kinds(level, k[level]):
                return level, k[level]
        return None

    def candidates(self, level, key, limit=8, mask=-1):
        """[(c, ctx)] of a key, the likelier first"""
        h = dictlib.hash_key(key)
        at = (level, h, mask)
        if at not in self._cands:
            rows = self.con.execute(
                f"SELECT DISTINCT c, ctx FROM frag WHERE optset=? AND {level}=? AND kinds & ? "
                "LIMIT 400", (self.optset, h, mask)).fetchall()
            # in turns from each group of variable types: a statement next to this one may
            # settle for another type
            turn, seen = {}, {}
            for r in sorted(rows, key=lambda r: rank(*r)):
                t = tuple(x.split(":")[1] for x in r[1].split() if x.count(":") == 2)
                seen[t] = turn[r] = seen.get(t, -1) + 1
            self._cands[at] = sorted(turn, key=lambda r: (turn[r], rank(*r)))[:40]
        return self._cands[at][:limit]

    def classes(self, level, key):
        return self.con.execute(f"SELECT COUNT(DISTINCT strict), COUNT(*) FROM frag WHERE "
                                f"optset=? AND {level}=?",
                                (self.optset, dictlib.hash_key(key))).fetchone()

    def cover(self, body):
        """[Unit] covering all of body (dictlib.body_of)"""
        return Cover(self, body).units()


# ---- covering a function ----

_PUSH = set(range(0x50, 0x58)) | {0x06, 0x0E, 0x16, 0x1E, 0x68, 0x6A}
_POP = set(range(0x58, 0x60)) | {0x07, 0x17, 0x1F}
_CLEANS = {"N_LDIV@": 4, "N_LMOD@": 4, "N_LUDIV@": 4, "N_LUMOD@": 4, "F_SCOPY@": 4,
           "N_SCOPY@": 4}                    # helpers that take their arguments off, in words


class Cover:
    def __init__(self, d, body):
        self.d, self.body, self.n = d, body, len(body)
        self.size = [len(x.raw) for x in body]
        self.at = {x.start: k for k, x in enumerate(body)}
        end = body[-1].end if body else 0
        self.at[end] = self.n
        self.sources = {}                    # target index -> indexes of the jumps to it
        for k, x in enumerate(body):
            for _, _, kind, v in x.parts:
                if kind == "br" and v in self.at:
                    self.sources.setdefault(self.at[v], []).append(k)
        self.depth = self._depth()
        self._keys = {}
        self.hits, self.banned = None, set()
        # with the symbols known, a match that mixes them up is no match
        self.levels = LEVELS if any(p[2] == "fix" and p[3][0][0] == "?" for x in body
                                    for p in x.parts) else ("strict", "canon", "shape")

    def _depth(self):
        """words on the stack for calls not yet made, at each instruction boundary"""
        out, known, d = [], {}, 0
        for k, x in enumerate(self.body):
            d = known.get(k, d)
            out.append(d)
            b, m = x.raw[0], x.raw[1] if len(x.raw) > 1 else 0
            if b in _PUSH or (b == 0xFF and m >> 3 & 7 == 6) or x.raw[:2] == b"\x26\xff" and \
                    x.raw[2] >> 3 & 7 == 6:
                d += 1
            elif b in _POP:
                d -= 1
            elif b == 0x44:
                d -= 0.5
            elif x.raw[:2] in (b"\x83\xc4", b"\x81\xc4"):
                d -= int.from_bytes(x.raw[2:], "little") / 2
            elif b in (0xE8, 0x9A):
                for p in x.parts:
                    if p[2] == "fix":
                        d -= _CLEANS.get(str(p[3][0][1]), 0)
            for _, _, kind, v in x.parts:
                if kind == "br" and v in self.at:
                    known.setdefault(self.at[v], d)
            if b in (0xEB, 0xE9):
                d = 0
            d = max(d, 0)
        out.append(0)
        return out

    def closed(self, i, j):
        """does no jump from outside land inside body[i:j]?"""
        for t in range(i + 1, j):
            for s in self.sources.get(t, ()):
                if not i <= s < j:
                    return False
        return True

    def allowed(self, i, j):
        """the kinds (bits) a piece body[i:j] can be"""
        n, dep = self.n, self.depth
        if not self.closed(i, j):
            return 0
        if any(self.body[k].raw[0] in (0xEB, 0xE9) and k + 1 not in self.sources
               for k in range(i, j - 1)):
            return 0
        a, b = dep[i], dep[j]
        ends = j == n or self.body[j].raw[0] in (0xEB, 0xE9)
        out = 0
        inside = i > 0 and i not in self.sources and \
            self.body[i - 1].raw[0] not in (0xEB, 0xE9)
        # where the two values of a ?: meet: a value may be in AX
        after = i in self.sources and self.body[i - 1].raw[0] not in (0xEB, 0xE9) and \
            all(self.body[s].raw[0] in (0xEB, 0xE9) and s < i for s in self.sources[i])
        for kind in gendict.KINDS:
            if kind == "head":               # with arguments pushed: the test of a ?:
                ok = a == b or a == 0 and j == n
            elif kind in gendict.ALONE:
                ok = a == 0 and (b == 0 or j == n)
            elif kind == "ret":
                ok = a == b
            elif kind in ("arg", "argc"):
                ok = b > a
            elif kind == "callend":
                ok = ends and a > 0
            else:
                ok = b <= a
            if ok:
                out |= _BIT[kind, "plain"]
                if inside:
                    out |= _BIT[kind, "hold"] | _BIT[kind, "live"] | _BIT[kind, "both"]
                elif after:
                    out |= _BIT[kind, "hold"]
        return out

    def key(self, i, j):
        if (i, j) not in self._keys:
            self._keys[i, j] = dictlib.all_keys(self.body[i:j])
        return self._keys[i, j]

    def matches(self):
        """{(i, j): (level, key, kinds)}: the runs that are keys, at the best level; those at
        the shape level only once their constants are fitted ('fit') or not ('shape')"""
        d, out, shapes = self.d, {}, []
        pre = d.prefixes
        for i in range(self.n):
            t = dictlib.Tokens()
            for j in range(i + 1, min(self.n, i + d.maxins) + 1):
                t.add(self.body[j - 1])
                if d._find(pre, dictlib.hash_key(t.prefix())) < 0:
                    break
                may = self.allowed(i, j)
                if not may:
                    continue
                k = t.keys()
                hit = 0
                for level, key in zip(LEVELS, k):
                    if level not in self.levels:
                        continue
                    m = d.kinds(level, key) & may
                    if m & ~hit:
                        if level == "shape":
                            shapes.append((i, j, key, m & ~hit))
                        else:
                            out.setdefault((i, j), []).append((level, key, m & ~hit))
                        hit |= m
        self._fit(shapes, out)
        return out

    def _fit(self, shapes, out):
        """try the target's constants in the entries that match by shape"""
        d, g = self.d, self.d.g
        work = []
        for i, j, key, may in shapes:
            for (kind, start), bit in _BIT.items():
                if may & bit:
                    for c, ctx in d.candidates("shape", key, 10, bit):
                        work.append((i, j, bit, gendict.from_c(c, ctx)))
        first = d.compiler.regions([w[3] for w in work])
        tries = []
        for (i, j, bit, f), body in zip(work, first):
            if body is None:
                continue
            for t in fit.fit(f, body, self.body[i:j], g):
                tries.append((i, j, bit, t))
        second = d.compiler.regions([t[3] for t in tries])
        good = {}
        for (i, j, bit, f), body in zip(tries, second):
            if body and len(body) == j - i and \
                    dictlib.all_keys(body)["canon"] == self.key(i, j)["canon"]:
                good.setdefault((i, j), {}).setdefault(bit, []).append(f)
        for by in good.values():             # the likeliest first
            for fs in by.values():
                k = min(range(len(fs)), key=lambda k: rank(fs[k]["c"], fs[k]["ctx"]))
                fs.insert(0, fs.pop(k))
        self.fitted = good
        for i, j, key, may in shapes:
            ok = good.get((i, j), {})
            mask = 0
            for bit in ok:
                mask |= bit
            if mask:
                out.setdefault((i, j), []).append(("fit", key, mask))
            if may & ~mask:
                out.setdefault((i, j), []).append(("shape", key, may & ~mask))

    WEIGHT = {"strict": 1.0, "loose": 1.0, "canon": 1.0, "fit": 1.0, "shape": 0.45}

    def pieces(self):
        """dynamic programming -> [Unit], one a dictionary piece.  Two states: a value was
        just left in AX for the next piece (it must use it, or be a jump or the end), or
        not."""
        if self.hits is None:
            self.hits = self.matches()
        hits = self.hits
        byend = {}
        for (i, j), lst in hits.items():
            byend.setdefault(j, []).append((i, lst))
        n = self.n
        NO = -1e9
        best = [[0.0, NO, NO]] + [[NO] * 3 for _ in range(n)]   # clean, value, unknown
        back = [[None] * 3 for _ in range(n + 1)]

        def put(j, s, score, frm):
            if score > best[j][s] + 1e-9:
                best[j][s], back[j][s] = score, frm
        for j in range(1, n + 1):
            i = j - 1
            x = self.body[i]
            for s in range(3):
                b = best[i][s]
                if b <= NO:
                    continue
                if x.raw[0] in (0xEB, 0xE9):
                    put(j, 0, b + self.size[i] - 0.3, (i, s, "jump", None, None, None))
                put(j, 2, b - 0.5, (i, s, None, None, None, None))
            for i, lst in byend.get(j, ()):
                nb = sum(self.size[i:j])
                for level, key, mask in lst:
                    w = nb * self.WEIGHT[level]
                    for (kind, start), bit in _BIT.items():
                        if not mask & bit or (i, j, bit) in self.banned:
                            continue
                        alone = kind in gendict.ALONE
                        cost = 0.4 if alone and start == "plain" or kind == "callend" else 0.6
                        to = 1 if kind == "ret" else 2 if kind.startswith("call") else 0
                        for s in range(3):
                            b = best[i][s]
                            if b <= NO or s == 1 and start not in ("hold", "both"):
                                continue
                            c = cost
                            if start in ("hold", "both") and s == 0:
                                c += 0.8     # a value left by the statement before
                            if start in ("live", "both"):
                                c += 0.5
                            if kind == "head" and self.depth[i]:
                                c += 0.5
                            put(j, to, b + w - c, (i, s, level, key, kind, start))
        s = max(range(3), key=lambda k: best[n][k])
        out, j, self.used = [], n, []
        while j > 0:
            i, p, level, key, kind, start = back[j][s]
            u = Unit(i, j, level, kind, start)
            if level and level != "jump":
                bit = _BIT[kind, start]
                self.used.append((i, j, "shape" if level == "fit" else level, key, bit))
                if level == "fit":
                    u.frags = self.fitted[i, j][bit]
                else:
                    # strict: also what differs in SI for DI, which the piece cannot tell
                    lv = "canon" if level == "strict" else level
                    u.frags = [gendict.from_c(*c) for c in
                               self.d.candidates(lv, self.key(i, j)[lv], 40, bit)]
                    if kind.startswith("call"):      # of these the one that takes the words
                        words = self.depth[i] - (self.depth[j] if kind == "call" else 0)
                        u.frags = [f for f in u.frags if f"(#{words:g})" in f["c"]]
                    u.frags = u.frags[:16]
            out.append(u)
            j, s = i, p
        return out[::-1]

    # -- from pieces to statements

    def _bind(self, units):
        frags = [f for u in units for f in u.frags]
        self.d.compiler.regions(frags)
        for u in units:
            run = self.body[u.i:u.j]
            for f, body in zip(u.frags, self.d.compiler.regions(u.frags)):
                b = body and len(body) == len(run) and fit.bound(f, body, run, self.d.g)
                if b:
                    u.cands.append(b)

    def _prove(self, i, j, tries):
        """the Bounds among tries whose code is body[i:j]"""
        frags, keep = [], []
        for b in tries:
            f = fit.unbound(b)
            if f:
                frags.append(f)
                keep.append(b)
        want = self.key(i, j)["canon"]
        return [b for b, body in zip(keep, self.d.compiler.regions(frags))
                if body and len(body) == j - i and dictlib.all_keys(body)["canon"] == want]

    def units(self):
        if not self.n:
            return []
        for _ in range(8):
            ps = self.pieces()
            self._bind([u for u in ps if u.level and u.level != "jump"])
            # a piece whose variables do not fit (a long's halves far apart) is no match
            none = [u for u in ps if u.level and u.level != "jump" and not u.cands]
            if not none:
                break
            self.banned |= {(u.i, u.j, _BIT[u.kind, u.start]) for u in none}
        else:
            for u in none:
                u.level = None
        for u in ps:
            if u.level in EXACT and (u.kind not in gendict.ALONE or u.start != "plain"):
                u.level = "part"
        ps = self._join(self._ternaries(ps))
        return self._context(ps)

    def _target(self, u):
        """where the jump that ends a piece goes (an index), or None"""
        for _, _, kind, v in self.body[u.j - 1].parts:
            if kind == "br":
                return self.at.get(v)
        return None

    def _value(self, ps):
        """the value (kind ret) that some pieces leave in AX, as a Unit, or None"""
        if not ps or any(p.level != "part" for p in ps) or ps[-1].kind not in (
                "ret", "call", "callend") or ps[0].start != "plain":
            return None
        if len(ps) == 1 and ps[0].kind == "ret":
            return ps[0]
        tries = []
        for combo in fit.combinations([p.cands[:8] for p in ps], 40, fit.follows):
            try:
                tries += [b for b in fit.join(combo, self.d.g, True)
                          if b.kind == "ret" and not b.live]
            except fit.Clash:
                pass
        good = self._prove(ps[0].i, ps[-1].j, tries) if tries else []
        return Unit(ps[0].i, ps[-1].j, "part", "ret", "plain", good) if good else None

    def _ternaries(self, ps):
        """`c ? x : y`: a test, a value, a jump over another value; innermost first"""
        k = len(ps) - 1
        while k >= 0:
            u = ps[k]
            k -= 1
            if u.kind != "head" or u.level not in EXACT and u.level != "part" or \
                    u.start != "plain" or not u.cands:
                continue
            mid = self._target(u)
            a = k + 1
            b = next((m for m in range(a + 1, len(ps)) if ps[m].i == mid), None)
            if b is None or b < a + 3 or ps[b - 1].level != "jump":
                continue
            end = self._target(ps[b - 1])
            c = next((m for m in range(b, len(ps)) if ps[m].j == end), None)
            if c is None or c - a > 24:
                continue
            x, y = self._value(ps[a + 1:b - 1]), self._value(ps[b:c + 1])
            if not x or not y:
                continue
            tries = []
            for t in fit.combinations([u.cands[:3], x.cands[:8], y.cands[:8]], 200):
                try:
                    tries.append(fit.ternary(*t))
                except fit.Clash:
                    pass
                if len(tries) >= 40:
                    break
            good = self._prove(u.i, ps[c].j, tries) if tries else []
            if good:
                ps = ps[:a] + [Unit(u.i, ps[c].j, "part", "ret", "plain", good)] + ps[c + 1:]
        return ps

    def _ends(self, ps, m):
        """is what follows piece m the function's end or a jump (to it, for a return)?"""
        if ps[m].j == self.n:
            return True
        x = self.body[ps[m].j]
        return x.raw[0] in (0xEB, 0xE9) and \
            self.at.get(x.parts[-1][3]) in (self.n, None)

    def _join(self, ps):
        """join the parts of each statement"""
        out, k = [], 0
        while k < len(ps):
            u = ps[k]
            if u.level != "part":
                out.append(u)
                k += 1
                continue
            m, ends = k, []                  # the parts that follow, to the statement's end
            while m < len(ps) and ps[m].level == "part":
                v = ps[m]
                if m > k or v.start == "plain" and v.kind not in gendict.ALONE:
                    if v.kind in gendict.ALONE or self._ends(ps, m) and v.kind == "ret" or \
                            v.kind.startswith("call") and self.depth[v.j] == 0:
                        ends.append(m)
                if v.kind in gendict.ALONE:
                    break
                m += 1
            done = None
            for m in reversed(ends):
                tries = []
                for combo in fit.combinations([x.cands[:14] for x in ps[k:m + 1]], 60,
                                              fit.follows):
                    try:
                        tries += fit.join(combo, self.d.g, self._ends(ps, m)) if combo else []
                    except fit.Clash:
                        pass
                good = self._prove(u.i, ps[m].j, tries) if tries else []
                alone = [b for b in good if not b.live and not b.hold]
                if good:
                    b = good[0]
                    start = "plain" if alone else "both" if b.live and b.hold else \
                        "live" if b.live else "hold"
                    done = Unit(u.i, ps[m].j, "joined" if alone else "part", b.kind, start,
                                alone or good)
                    k = m + 1
                    break
            if done:
                out.append(done)
            else:
                out.append(u)
                k += 1
        return out

    def _context(self, ps):
        """prove a statement that takes a register from the ones before it, by compiling them
        together; what is proved becomes `joined`"""
        chain = []                           # the statements before: [(Unit, cands)]
        for k, u in enumerate(ps):
            if u.level == "part" and u.start != "plain" and chain and \
                    (u.kind in gendict.ALONE or u.kind == "ret" and self._ends(ps, k)):
                got = None
                for back in range(1, min(4, len(chain)) + 1):
                    prev = chain[-back:]
                    i = prev[0][0].i
                    if not self.closed(i, u.j):
                        break
                    tries = []
                    for combo in fit.combinations([p[1][:4] for p in prev] + [u.cands[:12]], 400):
                        tries += self._after(combo[:-1], combo[-1],
                                             prev[0][0].start in ("live", "both"))
                        if len(tries) >= 60:
                            break
                    good = self._prove(i, u.j, [t[0] for t in tries]) if tries else []
                    if good:
                        ids = {id(b) for b in good}
                        got = [t[1] for t in tries if id(t[0]) in ids]
                        break
                if got:
                    u = ps[k] = Unit(u.i, u.j, "joined", u.kind, u.start, got)
            if u.level in EXACT and u.cands and u.kind in ("stmt", "head"):
                chain.append((u, u.cands))
            else:
                chain = []
        return ps

    def _after(self, before, b, live):
        """[(Bound of the statements together, Bound of the last one with its $ and its
        pointer named)]; live: the first of them found that pointer in ES:BX itself"""
        texts = ["%s"] * len(before)
        if b.live == fit.POINTER:            # a pointer of the statements before, same type
            t = next(v[1] for v in b.vars if v[0] == fit.POINTER)
            out = []
            for ident in dict.fromkeys(v[0] for x in reversed(before) for v in x.vars
                                       if fit.alike(v[1], t)):
                st = next(v[2] for x in before for v in x.vars if v[0] == ident)
                c = fit.Bound(b.text, [(ident, t, st, v[3]) if v[0] == fit.POINTER else v
                                       for v in b.vars], b.kind, b.hold, ident, b.type, b.extern)
                out += self._after(before, c, live)
            return out
        if b.hold and "$" in b.text:
            place = fit.assigned(before[-1])
            if place is None:
                return []
            k = b.text.index("$")
            src = before[-1]
            try:
                m = fit.merge("%s\x02%s", [fit.Bound(place, src.vars, "stmt"),
                                           fit.Bound(b.text, b.vars, b.kind)], b.kind)
            except fit.Clash:
                return []
            pl, tx = m.text.split("\x02")
            k = tx.index("$")
            last = fit.Bound(tx[:k] + pl + tx[k + 1:], m.vars, b.kind, type_=b.type)
        else:
            last = fit.Bound(b.text, b.vars, b.kind, type_=b.type)
        last.extern = b.extern
        n, alltexts, ext = 0, [], []         # the functions f1_, f2_... numbered through
        for x in list(before) + [last]:
            names = sorted(set(re.findall(r"\bf(\d+)_", x.text)), key=int)
            ren = {f"f{k}_": f"f{n + q + 1}_" for q, k in enumerate(names)}
            n += len(names)

            def new(t, ren=ren):
                return re.sub(r"\bf\d+_", lambda m: ren.get(m[0], m[0]), t)
            alltexts.append(fit.Bound(new(x.text), x.vars, x.kind))
            ext += [new(t) for t in x.extern]
        try:
            whole = fit.merge(" ".join(texts + ["%s"]), alltexts, b.kind, b.type)
        except fit.Clash:
            return []
        whole.hold = None
        whole.live = b.live if live else None
        whole.extern = ext
        return [(whole, last)]


def show_cover(d, name, body, out=print, limit=4):
    units = d.cover(body)
    total = sum(len(x.raw) for x in body)
    covered = dict.fromkeys(UNIT_LEVELS, 0)
    for u in units:
        if u.level:
            covered[u.level] += sum(len(x.raw) for x in body[u.i:u.j])
    exact = sum(covered[k] for k in EXACT)
    out(f"== {name}: body {total} bytes, {len(body)} instructions; exact {exact} "
        f"({100 * exact / max(1, total):.0f}%): " +
        ", ".join(f"{k} {v}" for k, v in covered.items() if v))
    for u in units:
        asm = "; ".join(x.text for x in body[u.i:u.j])
        out(f"  {u.level or '?':<6} {asm}")
        for t in u.texts()[:limit]:
            out(f"           {t}")
    return exact, total


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--db", default=str(DB))
    ap.add_argument("--optset", default="bumpyz")
    ap.add_argument("--hex")
    ap.add_argument("--obj")
    ap.add_argument("--src")
    ap.add_argument("--func")
    ap.add_argument("--limit", type=int, default=8)
    a = ap.parse_args(argv)
    d = Dictionary(a.db, a.optset)
    if a.hex:
        levels = ("loose", "shape") if "??" in a.hex else LEVELS
        reads = [dictlib.fuse(r) for r in dictlib.hex_readings(a.hex)]
        ins, m = next(((r, m) for lv in levels for r in reads for m in [d.match(r, (lv,))] if m),
                      (reads[0], None))
        print("; ".join(x.text for x in ins))
        print("keys:", " | ".join(f"{k} {v}" for k, v in dictlib.all_keys(ins).items()))
        if not m:
            print("not found; covering instead")
            show_cover(d, "hex", ins, limit=a.limit)
            return
        nclass, nfrag = d.classes(*m)
        print(f"{m[0]} match: {nfrag} fragments in {nclass} classes")
        for c, ctx in d.candidates(*m, a.limit):
            print(f"  {c}    /* {ctx} */")
        if m[0] == "shape":
            print("only alike; with the constants fitted:")
            show_cover(d, "hex", ins, limit=a.limit)
        return
    if a.src:
        import probe
        opts = gendict.load_grammar()["optsets"][a.optset]
        p = probe.Probe(Path(a.src).read_text(encoding="latin1"), opts, explain=False)
        if p.obj is None:
            raise SystemExit(p.console)
        data = p.objbytes
    else:
        data = Path(a.obj).read_bytes()
    obj = dictlib.ObjFix(data)
    names = [a.func if a.func in obj.publics else "_" + a.func] if a.func else \
        sorted(obj.functions())
    tc = tt = 0
    for name in names:
        r = dictlib.body_of(obj, name)
        if r is None:
            print(f"== {name}: no TCC frame")
            continue
        c, t = show_cover(d, name, r[0], limit=a.limit)
        tc, tt = tc + c, tt + t
    if len(names) > 1:
        print(f"== all: {tc} of {tt} bytes exact ({100 * tc / max(1, tt):.0f}%)")


if __name__ == "__main__":
    main()
