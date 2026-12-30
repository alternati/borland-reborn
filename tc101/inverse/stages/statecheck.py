"""Part of make check: the stages (README.md) on the functions below, with and without -O.

  1 dumping the states changes nothing in the object, and a compile that starts from the text
    of O or of A gives the same object and the same states, also within another function's compile;
  2 a state A with one thing changed that matters gives another object; one that is damaged
    is refused;
  3 the visible file of B stays the same when TCC's numbers are shuffled and when everything
    the README calls hidden is changed, and is another when a register or an op is."""
import random
import sys

import states
import visible

SOURCES = {
    "ties": """extern int k(int);
int f(int a, int b) { int x, y, z; x = k(a); y = k(b); z = k(x); return x + y + z + a; }""",
    "scopes": """extern int k(int); extern int g, t[];
int f(int n) { register int s = 0; int *p = t;
  while (n > 0) { if (n & 1) { int u = k(n); s += u ^ g; } else { char c = n; int v = k(c); s -= v << 2; } n--; p++; }
  return s + *p; }""",
    "memory": """extern unsigned char b[]; extern unsigned u; extern int k(int); extern void h(int *);
int f(unsigned char c, int i) { int w = 7, r; h(&w); r = b[i] * w + c / 3; b[i + 1] = c; if (r < 0 || u > 9) r = -r; return r % 5; }""",
    "values": """extern int k(int); extern int g; extern unsigned char b[];
int f(int a, int c, int *p) { int x, y; x = y = a > c ? a : -c; p[a & 3] += y == c; g = p[1]++ / (x ? 3 : c);
  b[a] = b[c] -= 2; if (k(a) & c) y = !x; return (a < y) + (g = x--) * y; }""",
    "itself": """extern int k(int); int f(int n) { return n < 2 ? k(n) : f(n - 1) + f(n - 2); }""",
}
OPTIONS = (["-ms"], ["-ms", "-O"])

# what the code of "ties" shows.  x, y and z are used 3, 2 and 2 times and there are two registers:
# z has the second only because it is after y in TCC's table, which the listing does not say
LISTING = """visible B version=1
frame bp=1 locals=2 saved=si,di
block 1
  push [bp+4]
  call s1
  pop cx
  mov_w si, ax
  push [bp+6]
  call s1
  pop cx
  mov_w [bp-2], ax
  push si
  call s1
  pop cx
  mov_w di, ax
  mov_w ax, si
  add_w ax, [bp-2]
  add_w ax, di
  add_w ax, [bp+4]
  jmp 2
block 2
"""


def copy(records):
    return [(kind, number, dict(fields)) for kind, number, fields in records]


def of_kind(records, kind):
    return [fields for k, _, fields in records if k == kind]


def swapped(records, a, b):
    """variables a and b of the table in each other's place, every op naming the same one"""
    records = copy(records)
    first, second = of_kind(records, "var")[a - 1], of_kind(records, "var")[b - 1]
    saved = dict(first)
    first.clear(), first.update(second), second.clear(), second.update(saved)
    for op in of_kind(records, "op"):
        if "var" in op:
            op["var"] = {a: b, b: a}.get(op["var"], op["var"])
    return records


def shuffled(state, frame, rnd):
    """the texts of B and F with other numbers for variables, blocks and ops; the ops of a block
    keep following each other, as in TCC"""
    records, frame = copy(state), copy(frame)
    ops = sorted(number for kind, number, _ in records if kind == "op")
    runs, taken = [], set()
    for block in of_kind(records, "block"):
        run = range(block["first"], block["first"] + block["count"]) if not block["kind"] else ()
        if run:
            runs.append(list(run))
            taken.update(run)
    runs += [[op] for op in ops if op not in taken]
    rnd.shuffle(runs)
    to = {"op": {op: n for n, op in enumerate((op for run in runs for op in run), 1)}}
    for kind in ("var", "block"):
        old = [number for k, number, _ in records if k == kind]
        to[kind] = dict(zip(old, rnd.sample(range(1, len(old) * 3 + 1), len(old))))
    ends = {-(run[-1] + 1): -(to["op"][run[-1]] + 1) for run in runs}
    refers = {"block": dict.fromkeys(("target", "parent", "entry", "child", "sibling"), "block") | {"first": "op"},
              "op": {"var": "var", "left": "op", "right": "op"}, "var": {"scope": "block"},
              "move": {"value": "op", "partner": "op", "before": "op"}}
    out = []
    for kind, number, fields in records + frame:
        for name, of in refers.get(kind, {}).items():
            if name in fields:
                fields[name] = {**to[of], **(ends if name == "before" else {})}.get(fields[name], fields[name])
        out.append((kind, to["var" if kind == "slot" else kind][number] if kind in ("slot", *to) else number, fields))
    at = len(records)
    return states.write(out[:at]), states.write(out[at:])


def hidden_changed(state, rnd):
    """B with another value in every field, and in every bit, that is hidden"""
    records = copy(state)
    names = {name: name for name in of_kind(records, "function")[0]}        # that a function calls itself is seen
    for kind, _, fields in records:
        if kind not in ("block", "var", "op", "move", "global"):
            continue
        for name, value in fields.items():
            mask = visible.MASKS.get((kind, name), -1) if name in visible.READ.get(kind, ()) else 0
            if name == "name":
                fields[name] = names.setdefault(value, f"n{rnd.randrange(10 ** 9)}")
            elif (kind, name) == ("var", "type_kind"):      # only: a char or not
                fields[name] = rnd.choice((1, 2) if value <= 2 else (3, 5, 6, 13, 18))
            elif (kind, name) == ("var", "register") and not fields["flags"] & visible.IN_REGISTER:
                fields[name] = rnd.randrange(256)
            elif mask != -1:
                fields[name] = value & mask | rnd.randrange(0x10000) & ~mask
    return states.write(records)


def after(run, point):
    """the states from point on"""
    return {at: run.states[at] for at in "OABF"["OABF".index(point):] if at in run.states}


def shown(state, frame):
    return visible.visible(state, frame)


class Check:
    def __init__(self):
        self.stages, self.done, self.failed = states.Stages(), 0, 0

    def that(self, right, *what):
        self.done += 1
        if not right:
            self.failed += 1
            print("statecheck: FAIL", *what)

    def round_trip(self, name, options):
        source = SOURCES[name].encode()
        plain = self.stages.compile(source, options, dump=False)
        run = self.stages.compile(source, options)
        self.that(run.obj and run.obj == plain.obj, name, options, "the dump changes the object")
        for point in "OA":
            text = run.states[point]
            self.that("\nextra " not in text and "\nnot_covered " not in text, name, options, point, "is not all there")
            again = self.stages.compile(source, options, start=text)
            self.that(again.obj == plain.obj, name, options, "from", point, "another object", again.error or "")
            self.that(after(again, point) == after(run, point), name, options, "from", point, "other states")
        # in the compile of another function with the same variables: nothing of the state comes
        # from outside the text
        at = source.rindex(b"return")
        for point in "OA":
            other = self.stages.compile(source[:at] + b"while (k(3) > 1) { k(k(5) << 1); } " + source[at:], options,
                                        start=run.states[point])
            self.that(after(other, point) == after(run, point), name, options, "from", point,
                      "in another function: other states", other.error or "")
        return run

    def projection(self, name, options, run):
        rnd = random.Random(name)
        b, f = states.parse(run.states["B"]), states.parse(run.states["F"])
        expected = shown(run.states["B"], run.states["F"])
        for _ in range(5):
            self.that(shown(*shuffled(b, f, rnd)) == expected, name, options, "TCC's numbers can be seen")
            self.that(shown(hidden_changed(b, rnd), run.states["F"]) == expected,
                      name, options, "a hidden field can be seen")
        change = copy(b)
        for var in of_kind(change, "var"):
            if var["flags"] & visible.IN_REGISTER:
                var["register"] ^= 1            # SI for DI
                break
        self.that(shown(states.write(change), run.states["F"]) != expected, name, options, "a register cannot be seen")

    def spoiled(self, run):
        """changes to the A of "ties": what matters changes the object, what is broken is refused"""
        source, a = SOURCES["ties"].encode(), states.parse(run.states["A"])
        var = {fields["name"]: number for kind, number, fields in a if kind == "var"}
        x, y = var["x"], var["y"]

        def with_(kind, number, **values):
            records = copy(a)
            for k, n, fields in records:
                if (k, n) == (kind, number):
                    fields.update(values)
            return records

        flags = of_kind(a, "var")[y - 1]["flags"]
        add = next(n for kind, n, fields in a if kind == "op" and fields["code"] == 0x1F)
        for what, records in {
                "the order of the variables": swapped(a, y, var["z"]),
                "a register declaration": with_("var", y, flags=flags | 8),
                "a variable kept in memory": with_("var", x, flags=4),
                "a preferred register": with_("var", x, preferred=9),
                "a use count": with_("var", var["a"], uses=50), "an excluded register": with_("var", x, excluded=0x100),
                "an op": with_("op", add, code=0x28)}.items():
            got = self.stages.compile(source, OPTIONS[0], start=states.write(records))
            self.that(got.obj != run.obj and not got.error, what, "changed in A changes nothing", got.error or "")
        text = run.states["A"]
        for what, damaged in {
                "a missing field": text.replace(" weight=1", "", 1),
                "an unknown field": text.replace(" weight=1", " weight=1 w=1", 1),
                "a missing line": text.replace("\nend\n", "\n"),
                "another version": text.replace("version=1", "version=2"),
                "a state B": run.states["B"], "a missing variable": states.write(with_("op", 1, var=99, offset=0)),
                "an unknown name": text.replace("name=x ", "name=nobody "),
                "an op used before it is made": states.write(with_("op", add, left=add + 1)),
                "a scope that is none": states.write(with_("var", x, scope=2)),
                "a jump to nowhere": states.write(with_("block", 2, jump=1, target=0))}.items():
            got = self.stages.compile(source, OPTIONS[0], start=damaged)
            self.that(got.obj is None and got.error, what, "in A is not refused")


def main():
    check = Check()
    for name in SOURCES:
        for options in OPTIONS:
            run = check.round_trip(name, options)
            check.projection(name, options, run)
            if name == "ties" and options == OPTIONS[0]:
                check.that(shown(run.states["B"], run.states["F"]) == LISTING, "the visible file of ties is another")
                check.spoiled(run)
    print(f"statecheck: {check.done - check.failed} of {check.done} checks right")
    return check.failed != 0


if __name__ == "__main__":
    sys.exit(main())
