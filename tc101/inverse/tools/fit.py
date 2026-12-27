"""From a dictionary entry to C for the code at hand (docs/DICTIONARY.md, "Fitting" and
"Joining"); used by tools/lookup.py.

- fit: an entry found at the shape level has the same instructions with other constants,
  member offsets or element sizes.  The target's own are put into the entry's C and struct,
  which is compiled again: only an exact match (the canon key) counts.
- bind: which variable of the target each letter of an entry's C is, from comparing the
  entry's bytes with the target's field by field.
- join: pieces of one statement (values, pushed arguments, calls, uses of AX) put together
  into its C, with one name for one variable, and compiled again: only an exact match counts.
  In the same way a statement that reuses a register is proved after the ones before it."""
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import dictlib  # noqa: E402
import gendict  # noqa: E402
import tcclib  # noqa: E402

LITERAL = re.compile(r"(?:(?<=\()-|(?<=[-+*/%&|^<>=,?:] )-|(?<=return )-)?(?<![\w.#])\d+L?\b")


class Compiler:
    """fragments compiled in batches, with a memory of their instructions"""
    def __init__(self, optset, g=None):
        self.g = g or gendict.load_grammar()
        self.opts = self.g["optsets"][optset]
        self.lib, self.root = tcclib.Library(), tcclib.default_root()
        self.memory = {}

    @staticmethod
    def ident(f):
        return (f["c"], f["ctx"], repr(sorted((k, sorted(v.items()))
                                              for k, v in f["layout"].items())),
                tuple(f.get("extern", ())))

    def regions(self, frags):
        """[frag] -> [[Ins] or None]"""
        ids = [self.ident(f) for f in frags]
        todo = {}
        for i, f in zip(ids, frags):
            if i not in self.memory:
                todo.setdefault(i, f)
        items = list(todo.items())
        for k in range(0, len(items), 100):
            part, good = items[k:k + 100], []
            for n, (i, f) in enumerate(part):
                self.memory[i] = None
                try:
                    gendict.render(f, n, self.g)
                    good.append((n, f))
                except (gendict.Reject, ValueError, TypeError, AttributeError):
                    pass
            if good:
                for n, body in gendict.compile_regions(self.opts, good, self.lib, self.root,
                                                       self.g):
                    self.memory[part[n][0]] = None if isinstance(body, str) else body
        return [self.memory[i] for i in ids]


# ---- fields ----

def signed(v, size):
    n = 1 << (8 * size)
    v &= n - 1
    return v - n if v >= n >> 1 else v


def fields(x):
    """(immediates [(value, size)], displacement or None) of an instruction, without the
    fixups, the frame's and the branches'"""
    imm, disp = [], None
    for o, s, kind, val in x.parts:
        if kind == "imm":
            imm.append((signed(int.from_bytes(bytes.fromhex(val), "little"), s), s))
        elif kind == "disp":
            disp = signed(int.from_bytes(bytes.fromhex(val), "little"), s)
    if disp is None and x.ins and not any(k in ("fix", "frame") for _, _, k, _ in x.parts):
        o = 1 if x.raw[0] == 0x26 else 0
        R = dictlib._R
        if (x.ins.memory_base in (R.BX, R.SI, R.DI) or x.ins.memory_index in (R.SI, R.DI)) and \
                len(x.raw) > o + 1 and x.raw[o + 1] >> 6 == 0:
            disp = 0
    return imm, disp


def places_of(frag, g):
    """what a displacement can be in the fragment's C: [(letter, 'm' member or 'x' index,
    match, offset, size)] in the text's order"""
    T, out = g["types"], []
    types = {n: t for n, t, _ in frag["slots"]}
    if frag["hold"]:
        types["$"] = frag["hold"]
    for m in re.finditer(r"(?<![\w.>])([a-h$])(?:->(\w+)|\[(\d+)\])", frag["c"]):
        n = m[1]
        if n not in types or T[types[n]]["cls"] not in ("p", "sp", "wp"):
            continue
        e = T[types[n]]["elem"]
        if m[2]:
            t, off = g["members"][e][m[2]]
            off = frag["layout"].get(n, {}).get(m[2], off)
            out.append((n, m[2], m, off, T[t]["size"]))
        else:
            size = T[e]["size"]
            out.append((n, None, m, int(m[3]) * size, size))
    for m in re.finditer(r"(?<![\w.>])([a-h$])\[[^\[\]]*\]\.(\w+)", frag["c"]):
        n = m[1]                             # a pointer to structs with an index: a[b].m
        if n in types and T[types[n]]["cls"] == "sp":
            t, off = g["members"][T[types[n]]["elem"]][m[2]]
            out.append((n, m[2], m, frag["layout"].get(n, {}).get(m[2], off), T[t]["size"]))
    for m in re.finditer(r"(?<![\w.>])([a-h$])\[([^\[\]]*[a-h$][^\[\]]*)\](?!\.)", frag["c"]):
        n = m[1]                             # a variable index: x[i] -> x[i + 2]
        if n in types and T[types[n]]["cls"] == "p":
            out.append((n, "", m, 0, T[T[types[n]]["elem"]]["size"]))
    return out


def fit(frag, body, run, g):
    """fragments like frag (whose code is body) with the constants and offsets of run, a few
    to try, or [] when the difference is not one of those"""
    if len(body) != len(run):
        return []
    imms, disps = [], []
    for x, y in zip(body, run):
        (ix, dx), (iy, dy) = fields(x), fields(y)
        if len(ix) != len(iy) or (dx is None) != (dy is None):
            return []
        imms += [(a, b, max(sa, sb)) for (a, sa), (b, sb) in zip(ix, iy)]
        if dx is not None:
            disps.append((dx, dy))
    c = frag["c"]
    # displacements: a member's offset, a constant index
    layout = {k: dict(v) for k, v in frag["layout"].items()}
    edits = []                               # (start, end, new text) in c
    acc = places_of(frag, g)
    seen = {}
    for a, b in disps:
        hit = next((p for p in acc if p[3] <= a < p[3] + p[4] and
                    seen.get(p[2].start(), b - (a - p[3])) == b - (a - p[3])), None)
        if hit is None:
            if a != b:
                return []
            continue
        n, mem, m, off, size = hit
        if mem == "":
            by = b - a
            if by % size:
                return []
            if by and m.start() not in seen:
                edits.append((m.end(2), m.end(2), f" {'-' if by < 0 else '+'} {abs(by) // size}"))
            seen[m.start()] = b - (a - off)
            continue
        new = b - (a - off)
        seen[m.start()] = new
        if new == off:
            continue
        if mem:
            if n == "$":
                return []
            lay = layout.setdefault(n, {})
            if lay.get(mem, new) != new or new < 0:
                return []
            lay[mem] = new
        else:
            if new % size:
                return []
            edits.append((m.start(3), m.end(3), str(new // size)))
    for n, lay in layout.items():            # the members left where they were
        t = next(s[1] for s in frag["slots"] if s[0] == n)
        for p in acc:
            if p[0] == n and p[1]:
                lay.setdefault(p[1], p[3])
        if g["types"][t]["cls"] == "ar":
            return []
    # element sizes: the imul's constant
    left = list(imms)
    for n, t, _ in frag["slots"]:
        e = g["types"][t].get("elem")
        cls = g["types"][t]["cls"]
        if e in g["structsize"] and (cls in ("ar", "st") or cls == "sp" and re.search(
                rf"\b{n}\[", c)):
            old = g["structsize"][e]
            for k in left:
                if k[0] == old and k[1] != old and k[2] == 2:
                    mems = {m: g["members"][e][m][1]
                            for m in re.findall(rf"\b{n}\[[^\]]*\]\.(\w+)", c)}
                    top = max((g["types"][g["members"][e][m][0]]["size"] for m in mems),
                              default=1)
                    if k[1] < top:
                        return []
                    if cls == "ar":
                        layout[n] = {m: 0 for m in list(mems)[:1]}
                    elif cls == "sp":
                        layout.setdefault(n, {m: mems[m] for m in list(mems)[:1]})
                    else:
                        layout[n] = {"c": 0}
                    layout[n]["#"] = k[1]
                    if cls == "st":          # both structs of a copy have the one size
                        for n2, t2, _ in frag["slots"]:
                            if t2 == t:
                                layout[n2] = {"c": 0, "#": k[1]}
                    left.remove(k)
                    if len(mems) > 1:
                        return []
                    break
    if frag["kind"] == "switch":             # the cases' range, last; before it the first case
        m = re.search(r"case (-?\d+)\.\.(-?\d+):$", c)
        lo, hi = int(m[1]), int(m[2])
        if not left or left[-1][0] != hi - lo:
            return []
        span = left.pop()[1]
        if lo == 5 and left and abs(left[-1][0]) == 5:
            k = left.pop()
            lo = k[1] * (1 if k[0] == 5 else -1)
        if any(a != b for a, b, _ in left):
            return []
        edits.append((m.start(1), m.end(2), f"{lo}..{lo + span}"))
        for s, e, t in sorted(edits, reverse=True):
            c = c[:s] + t + c[e:]
        return [gendict.from_c(c, frag["ctx"], layout)]
    # constants
    index = {m.start(3) for _, mem, m, _, _ in acc if mem is None}
    lits = [m for m in LITERAL.finditer(c) if m.start() not in index]
    out = []
    for order in (1, -1):
        for unsigned in ((True, False) if re.search(r":(uc|up|nup|uca|u|ul):|\$:uc|->d|\.d",
                                                    frag["ctx"] + c) else (False, True)):
            free, new, ok = list(left)[::order], [], True
            for m in lits:
                v, long = int(m[0].rstrip("L")), m[0].endswith("L")
                val = None
                if long and v:
                    lo = next((k for k in free if k[0] == signed(v, 2)), None)
                    hi = next((k for k in free if k is not lo and k[0] == signed(v >> 16, 2)),
                              None)
                    if hi and not lo and v & 0xFFFF == 0:
                        val = (hi[1] & 0xFFFF) << 16
                        val -= (val >> 31) << 32
                        free.remove(hi)
                    elif lo and hi:
                        val = (lo[1] & 0xFFFF) | (hi[1] & 0xFFFF) << 16
                        val -= (val >> 31) << 32
                        free.remove(lo)
                        free.remove(hi)
                if val is None:
                    for f in (1, -1, 2, 4, -2, -4):
                        k = next((k for k in free if signed(v * f, k[2]) == k[0] or
                                  signed(v * f, 1) == k[0]), None)
                        if k and k[1] % f == 0:
                            val = k[1] // f
                            if unsigned and val < 0 and not long:
                                val += 256 if val >= -128 and k[2] == 1 else 65536
                            free.remove(k)
                            break
                if val is not None and val != v:
                    # 32768 and more is a long in decimal, an unsigned in hexadecimal
                    new.append((m.start(), m.end(), f"{val}L" if long else str(val)
                                if -32768 < val < 32768 else f"0x{val & 0xFFFF:X}"))
            # a constant used twice (a op= with a pair of immediates)
            ok = all(a == b for a, b, _ in free)
            if not ok:
                continue
            text = c
            for s, e, t in sorted(edits + new, reverse=True):
                if t[0] == "-" and text[:s].endswith("- "):
                    s, t = s - 2, "+ " + t[1:]
                elif t[0] == "-" and text[:s].endswith("+ "):
                    s, t = s - 2, "- " + t[1:]
                elif t[0] == "-" and text[:s].endswith("-"):
                    s, t = s - 1, t[1:]
                text = text[:s] + t + text[e:]
            f = gendict.from_c(text, frag["ctx"], layout)
            if not any(x["c"] == f["c"] for x in out):
                out.append(f)
    return out


# ---- variables ----

def frame_of(frag, g):
    """{letter: (offset, size)} of the fragment's frame variables (RULES.md, R-020, N-007):
    declaration order down from bp, those of 10 bytes or less first, all but chars even"""
    T, out, at = g["types"], {}, 0
    autos = []
    for n, t, st in frag["slots"]:
        if st != "a":
            continue
        d = T[t]
        if d["cls"] == "ar":
            e = d["elem"]
            size = (g["structsize"].get(e) or T[e]["size"]) * int(re.search(r"\[(\d+)\]",
                                                                            d["decl"])[1])
            if frag["layout"].get(n, {}).get("#"):
                size = size // g["structsize"][e] * frag["layout"][n]["#"]
        else:
            size = d.get("size", 2)
        autos.append((n, t, size))
    for big in (False, True):
        for n, t, size in autos:
            if (size > 10) != big:
                continue
            at -= size
            if t not in ("c", "uc") and at & 1:
                at -= 1
            out[n] = (at, size)
    return out


SEGREG = {dictlib._R.SI: "si", dictlib._R.DI: "di"}


def bind(frag, body, run, g):
    """{letter: identity} of the target's variables: ('S', kind, symbol, offset), ('F', bp
    displacement) or ('R', register); None when a letter would be two of them"""
    out, frame = {}, frame_of(frag, g)
    regs = [n for n, _, st in frag["slots"] if st == "r"]

    def put(n, ident):
        return out.setdefault(n, ident) == ident
    for x, y in zip(body, run):
        for (_, _, kx, vx), (_, _, ky, vy) in zip(x.parts, y.parts):
            if kx != ky:
                continue
            if kx == "fix" and not dictlib.helper(vx[0]):
                m = re.match(r"_g([a-h])_", str(vx[0][1]))
                if m:
                    t = vy[0]
                    base = t[2] - vx[0][2] if len(t) > 2 and isinstance(t[2], int) else t[-1]
                    if not put(m[1], ("S", t[0], t[1], base)):
                        return None
            elif kx == "frame":
                n = next((n for n, (o, s) in frame.items() if o <= vx < o + s), None)
                if n is None or not put(n, ("F", vy - (vx - frame[n][0]))):
                    return None
        if regs and x.ins and y.ins:
            for a, b in zip(dictlib._sidi(x.ins), dictlib._sidi(y.ins)):
                if len(regs) == 1 and not put(regs[0], ("R", SEGREG[b])):
                    return None
                if len(regs) == 2:           # the later declared gets SI on a tie (N-001)
                    out.setdefault("regs", {})[SEGREG[a]] = SEGREG[b]
    if len(regs) == 2:
        r = out.pop("regs", {})
        out[regs[1]] = ("R", r.get("si", "si"))
        out[regs[0]] = ("R", r.get("di", "di"))
    if frag["live"]:                         # the pointer is in ES:BX: which, the bytes that
        out.setdefault(frag["live"], POINTER)    # loaded it say, before
    if any(n not in out for n, _, _ in frag["slots"]):
        return None
    return out


POINTER = ("P",)


def name_of(ident):
    if ident == POINTER:
        return "ptr"
    if ident[0] == "R":
        return ident[1]
    if ident[0] == "F":
        return f"arg_{ident[1]}" if ident[1] > 0 else f"loc_{-ident[1]}"
    kind, sym, off = ident[1:]
    if kind == "E":
        sym = str(sym).lstrip("_")
    elif kind == "?":
        return f"var_{off}"
    return f"{sym}_{off:X}" if off or kind != "E" else sym


class Bound:
    """C of a piece of the target: text with {0}, {1}... for its variables; vars [(identity,
    type, storage, layout)]"""
    __slots__ = ("text", "vars", "kind", "hold", "live", "type", "extern", "free", "via")

    def __init__(self, text, vars_, kind, hold=None, live=None, type_=None, extern=(),
                 free=None, via=None):
        self.free = free                     # SI and DI hold no variable of the function
        self.via = via                       # $ is a variable the statement before assigned
        self.text, self.vars, self.kind = text, vars_, kind
        self.hold, self.live, self.type = hold, live, type_
        self.extern = list(extern)           # declarations of the functions it calls


class Clash(Exception):
    pass


def bound(frag, body, run, g):
    b = bind(frag, body, run, g)
    if b is None:
        return None
    num = {n: k for k, (n, _, _) in enumerate(frag["slots"])}
    vars_, text = [], frag["c"]
    for n, t, st in frag["slots"]:           # members named by their offset: i_20
        tag, lay, out = g["types"][t].get("elem"), frag["layout"].get(n) or {}, {}
        if tag in g["members"]:
            for m in dict.fromkeys(re.findall(rf"(?<![\w.>]){n}(?:\[[^\]]*\])?(?:->|\.)(\w+)",
                                              text)):
                off = lay.get(m, g["members"][tag][m][1])
                out[f"{m}_{off}"] = off
                text = re.sub(rf"(?<![\w.>])({n}(?:\[[^\]]*\])?(?:->|\.)){m}\b",
                              rf"\g<1>{m}_{off}", text)
            if g["types"][t]["cls"] != "wp" and (out or "#" in lay):
                size = lay.get("#", g["structsize"][tag])
                if re.search(rf"(?<![\w.>]){n}\[[^\]]*\]\.", text) or "#" in lay:
                    out["#"] = size
            if g["types"][t]["cls"] == "st":
                out = {"c_0": 0, "#": out.get("#", g["structsize"][tag])}
        vars_.append((b[n], t, st, out))
    frag = dict(frag, c=text)
    if len({v[0] for v in vars_}) < len(vars_):
        try:                                 # two letters are one variable here
            return merge("%s", [Bound(_number(frag["c"], num), vars_, frag["kind"],
                                      frag["hold"], frag["live"] and b[frag["live"]],
                                      free=frag["free"], via=frag["via"])], frag["kind"],
                         frag["ret"])
        except Clash:
            return None
    return Bound(_number(frag["c"], num), vars_, frag["kind"], frag["hold"],
                 frag["live"] and b[frag["live"]], frag["ret"], free=frag["free"],
                 via=frag["via"])


def _number(c, num):
    return re.sub(r"(?<![\w.>])([a-h])\b(?!\()", lambda m: "{%d}" % num[m[1]]
                  if m[1] in num else m[0], c)


def alike(a, b):
    """can one variable have been given either type?"""
    return a == b or {a, b} in ({"fsp", "fqp"}, {"nsp", "nqp"})


def merge(fmt, parts, kind, type_=None):
    """the parts' texts in fmt, one number for one variable; Clash when a variable would have
    two types"""
    vars_, texts = [], []
    for p in parts:
        ren = {}
        for k, (ident, t, st, lay) in enumerate(p.vars):
            for n, v in enumerate(vars_):
                if v[0] == ident:
                    if v[1] != t:            # Q's members are S's: one struct with both
                        if not alike(v[1], t):
                            raise Clash
                        t = "fsp" if t[0] == "f" else "nsp"
                    for m, o in lay.items():
                        if v[3].get(m, o) != o:
                            raise Clash
                    vars_[n] = (ident, t, st, {**v[3], **lay})
                    ren[k] = n
                    break
            else:
                ren[k] = len(vars_)
                vars_.append((ident, t, st, dict(lay)))
        texts.append(re.sub(r"\{(\d+)\}", lambda m: "{%d}" % ren[int(m[1])], p.text))
    first = parts[0] if parts else None
    return Bound(fmt % tuple(texts), vars_, kind, first.hold if first else None,
                 first.live if first else None, type_,
                 free="1" if any(p.free for p in parts) else None,
                 via=first.via if first else None)


def unbound(b):
    """the fragment to compile for a Bound"""
    if len(b.vars) > len(gendict.LETTERS) or sum(v[2] == "r" for v in b.vars) > 2:
        return None
    L = gendict.LETTERS
    if any(v[0] == POINTER for v in b.vars) and b.live != POINTER:
        return None
    c = re.sub(r"\{(\d+)\}", lambda m: L[int(m[1])], b.text)
    ctx = [f"k:{b.kind}"] + ([f"$:{b.hold}"] if b.hold and "$" in c else [])
    lay = {}
    for k, (ident, t, st, y) in enumerate(b.vars):
        ctx.append(f"{L[k]}:{t}:{st}")
        if y:
            lay[L[k]] = y
    if b.live and b.live in [v[0] for v in b.vars]:
        ctx.insert(1, "live:" + L[[v[0] for v in b.vars].index(b.live)])
    if b.kind == "ret":
        ctx.append(f"ret:{b.type}")
    if b.free:
        ctx.append("free:1")
    if b.via and b.hold and "$" in c:
        ctx.append("via:1")
    f = gendict.from_c(c, " ".join(ctx), lay)
    f["extern"] = b.extern
    return f


def named(b):
    """the C with the target's names"""
    return re.sub(r"\{(\d+)\}", lambda m: name_of(b.vars[int(m[1])][0]), b.text)


# ---- joining the pieces of a statement ----

def inner(text):
    """the expression of `return E;`, `arg(E)`"""
    return text[7:-1] if text.startswith("return ") else text[4:-1]


def join(pieces, g, at_end):
    """[Bound] a statement made of the pieces can be: from nothing, or, when a piece has a
    pointer in ES:BX or BX already, with that pointer there from before"""
    ways = [pieces]
    for k, p in enumerate(pieces):           # push ax of a char: to a function f(char) too
        if p.kind == "arg" and p.text == "arg($)" and (k == 0 or pieces[k - 1].type in CHARS):
            for t in CHARS if k == 0 else (pieces[k - 1].type,):
                ways.append(list(pieces[:k]) + [Bound(p.text, p.vars, "argc", t, None, t)] +
                            list(pieces[k + 1:]))
    out = []
    for way in ways:
        try:
            r = _join(way, g, at_end)
        except Clash:
            continue
        if r is None:
            continue
        b, ext = r
        b.free = "1" if any(p.free for p in pieces) else None
        b.extern = externs(ext, g)
        b.live, b.hold = None, way[0].hold if "$" in b.text else None
        b.via = way[0].via
        out.append(b)
        for x in dict.fromkeys(p.live for p in pieces if p.live):
            out.append(Bound(b.text, b.vars, b.kind, b.hold, x, b.type, b.extern, b.free,
                             b.via))
    return out


CHARS = ("uc", "c")


def _join(pieces, g, at_end):
    """pieces: [Bound] in the code's order -> (Bound, its functions `type|name()`) of the
    whole statement, or None.  A value (ret) goes where the next piece has $; an argument (arg) to
    the call that takes it, the last pushed first."""
    T = gendict.Types(g)
    value, args, extern, calls = None, [], [], 0
    if any(p.extern for p in pieces):
        raise Clash                          # calls already named: not joined further

    def paren(b):
        return b.text if re.fullmatch(r"[\w{}.$]+(\(.*\))?|\{\d+\}(->\w+|\[[^][]*\](\.\w+)?)",
                                      b.text) else f"({b.text})"

    def feed(p, text):
        """p's text with the value in place of its $"""
        nonlocal value
        if not p.hold:
            if value is not None:
                raise Clash
            return Bound(text, p.vars, p.kind)
        if value is None:
            if p is not pieces[0]:
                raise Clash
            return Bound(text, p.vars, p.kind)    # from the statement before: $ stays
        v = value
        if v.type is None:                   # a call: declared to return what is used
            if g["types"][p.hold]["cls"] == "sp":
                raise Clash
            v = Bound(v.text.replace("\x01", p.hold), v.vars, v.kind, type_=p.hold)
            extern[:] = [x.replace("\x01", p.hold) for x in extern]
        elif T.promote(v.type) != T.promote(p.hold) or \
                p.hold in ("c", "uc") and v.type != p.hold:
            raise Clash
        k = text.index("$")
        left = Bound(text[:k].replace("%", "%%") + "%s" + text[k + 1:].replace("%", "%%"),
                     p.vars, p.kind)
        out = merge("%s\x02%s", [Bound(paren(v), v.vars, "x"), left], p.kind)
        a, b = out.text.split("\x02")
        value = None
        return Bound(b.replace("%s", a, 1).replace("%%", "%"), out.vars, p.kind)
    last = len(pieces) - 1
    for k, p in enumerate(pieces):
        if p.kind == "ret":
            e = feed(p, inner(p.text))
            value = Bound(e.text, e.vars, "ret", type_=p.type)
            if k == last:
                if args or not at_end:
                    return None
                return Bound(f"return {value.text};", value.vars, "ret", type_=p.type), extern
        elif p.kind in ("arg", "argc"):
            if p.hold and value is None and args:
                a = args[-1][0]              # the last argument's value, pushed again
                value = Bound(a.text, a.vars, "x", type_=a.type)
            e = feed(p, inner(p.text))
            e.type = p.type
            args.append((e, p.kind))
        elif p.kind in ("call", "callend"):
            m = re.match(r"(.*)\(#(\d+)\);$", p.text)
            words, mine = int(m[2]), []
            callee = m[1]
            f = feed(p, callee)
            got = 0
            while got < words and args:
                e, how = args.pop()
                mine.append((e, how))
                got += sum(2 if t in ("l", "ul", "fp", "cp", "up", "lp", "upp", "fsp",
                                               "fqp", "fwp") else 1
                           for t in (e.type or "i").split("+"))
            if got != words:
                return None
            if callee == "fv":
                calls += 1
                name = f"f{calls}_\x01"
                proto = "()"
                if any(how == "argc" for _, how in mine):
                    if any("+" in (e.type or "") for e, _ in mine):
                        raise Clash
                    proto = "(" + ", ".join("char" if how == "argc" else
                                            (g["types"][e.type]["decl"] % "").strip()
                                            for e, how in mine) + ")"
                extern.append(f"\x01|{name}{proto}")
                f = Bound(name, f.vars, "x")
            whole = merge("%s\x02" + "\x02".join(["%s"] * len(mine)),
                          [f] + [e for e, _ in mine], "ret") if mine else f
            parts = whole.text.split("\x02")
            value = Bound(parts[0] + "(" + ", ".join(parts[1:]) + ")", whole.vars, "ret")
            if k == last:
                if args:
                    return None
                return Bound(value.text.replace("\x01", "v") + ";", value.vars,
                             "end" if p.kind == "callend" else "stmt"), \
                    [x.replace("\x01", "v") for x in extern]
        else:
            e = feed(p, p.text)
            if k != last or args:
                return None
            return e, extern
    return None


def externs(lines, g):
    """`type|name(...)` -> declarations"""
    out = []
    for x in lines:
        t, name = x.split("|")
        t = "i" if t == "\x01" else t
        name = name.replace("\x01", t)
        out.append((g["types"][t]["decl"] if t != "v" else "void %s") % name + ";")
    return out


def assigned(b):
    """the place a statement `place = ...;` stores to, as text, or None"""
    m = re.match(r"(\{\d+\}(?:->\w+|\[[^][]*\](?:\.\w+)?)?) [^=]{0,2}= .*;$|"
                 r"(\{\d+\}(?:->\w+|\[[^][]*\](?:\.\w+)?)?)(?:\+\+|--);$", b.text)
    return (m[1] or m[2]) if m else None


def follows(a, b):
    """can piece b come after piece a, by the type of the value a leaves for b's $?"""
    if a.kind != "ret":
        return True
    if not b.hold:
        return False
    P = gendict.Types.promote
    return a.type is None or P(a.type) == P(b.hold) and (b.hold not in ("c", "uc") or
                                                         a.type == b.hold)


def combinations(options, limit, ok=lambda a, b: True):
    """tuples of one option of each, neighbours agreeing by ok, the likelier first"""
    beam = [(0, ())]
    for opts in options:
        beam = sorted(((n + k, t + (o,)) for n, t in beam for k, o in enumerate(opts)
                       if not t or ok(t[-1], o)), key=lambda x: x[0])[:limit]
    return [t for _, t in beam if t]


def ternary(c, x, y):
    """the value `c ? x : y` of a condition's piece `if (c) {` and two values"""
    if x.type != y.type and not ({x.type, y.type} <= {"i", "u", "l", "ul"}):
        raise Clash
    t = x.type if x.type == y.type else gendict.Types(None).usual(x.type, y.type)
    b = merge("return %s ? %s : %s;", [Bound(c.text[4:-3], c.vars, "x", free=c.free)] +
              [Bound(inner(v.text), v.vars, "x", free=v.free) for v in (x, y)], "ret", t)
    b.extern = c.extern + x.extern + y.extern
    b.hold, b.live = None, None
    return b
