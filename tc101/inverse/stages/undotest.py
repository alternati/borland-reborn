"""Part of make check: undo.py and possible.py (registers.md) on the functions below.

  1 undo.py gives a C and a state A (with -O a state O) that take TCC to the same visible file and
    the same code, and possible.py accepts it, each in a process of its own that has nothing else;
  2 possible.py accepts TCC's own state of each;
  3 it refuses a state with one thing changed: a value the code does not show, two ops in the other
    order, a label marked as a loop's;
  4 without -O the code and its fixups alone give the same visible file (fromcode.py), and undo.py --code a state with
    the same code that possible.py accepts; with -O too, whatever the two passes after B did (after.md);
  5 loads.py puts back the loads that TCC dropped from the functions of LOADS: the first listing is B's;
  6 tails.py copies the tails that TCC joined in the functions of TAILS: a listing is B's, and without it none is."""
import re
import sys

import fromcode
import loads
import possible
import states
import tails
import undocheck
import visible

SOURCES = {
    "calls": """extern int k(int); extern int two(int, int); extern int g;
int f(int a, int b) { g = two(k(a) + b, k(b)) - a; return k(g) ^ 5; }""",
    "divisions": """extern int g, h; extern unsigned u;
int f(int a) { g = a / 7 + h % a; u = u / 10; h = g * a; return u % 3; }""",
    "chars": """extern char c; extern unsigned char b, s[]; extern int g;
int f(int i) { c = c + b; s[i] = c; b *= 3; c %= 5; g = s[i + 1] << 2; return c; }""",
    "choices": """extern int k(int); extern int g, h, t[];
int f(int a) { g = a > h ? k(a) : t[a]; if (!a || g < 3 && h != a) h = !g; else t[a + 2] += g; return a <= g; }""",
    "loops": """extern int k(int); extern int g, t[]; extern unsigned char s[];
int f(int n) { int i; g = 0; for (i = 0; i < n; i++) { if (s[i] == g) continue; t[i] = g++; }
  do n >>= 1; while (k(n)); return n; }""",
    "itself": """extern void put(int);
int f(int n) { if (n < 2) return n; put(n % 10 + '0'); return f(n - 1) + f(n - 2); }""",
    "bytes given": """extern int k(char, int); extern int p(int, ...); extern unsigned char s[];
int f(int a, char b, unsigned char c) { if (c > s[a]) a = k(b, c) + k(a, 3); return p(a) + p(a, b, c) + f(1, c, b); }""",
    "a block's own": """extern int k(int); extern int g, t[];
int f(int n) { int a = k(n), b = k(a); if (n > a) { register int c = b; int d = k(c); g = t[c] + d + c; }
  else { int e = k(b); int h = e + n; t[h] = e; h = k(e); g += h; } while (n--) { int i = t[n]; b += i ^ a; } return b; }""",
    "out of a loop": """extern int k(int); extern int g;
int f(int n) { int i, r, c = 0; for (i = 0; i < n; i++) { r = k(i); if (r == 0) continue; if (r < 0) break; c += r; }
  while (1) { if (c > g) break; c += k(c); if (c < 0) return c; } g = c; return 0; }""",
    "one after another": """extern int st; extern int go(int);
void f(void) { if (st == 0) { st = 1; } else if (st == 1) { st = 2; } else { go(st); st = 0; } }""",
    "a call and the end": """extern int st; extern void go(int);
void f(int c) { if (st == 0) { if (c == 1) st = 1; } else if (st == 1) { if (c == 2) { st = 2; go(c); } else st = 0; }
  else { go(st); st = 0; } }""",
    "copies": """void f(char *d, char *s) { while (*d) d++; while (*s) *d++ = *s++; *d = 0; }""",
    "gotos": """extern int k(int); extern int g;
int f(int a) { again: a = k(a); if (a > 10) goto again; if (a < 0) goto out; k(g); goto again; out: g = a; return a; }""",
    "without code": """extern int k(int); extern int g;
int f(int a, int b) { if (a > b) 5; while (k(a)) 5; if (a > g) ; if (k(b)) ; return g; }""",
    "a reference too many": """extern int g, h;
int f(int a) { g = 1; goto over; dead: h = 2; over: return a; 5; goto dead; }""",
    "nothing of it": """extern int g, h; extern unsigned char b;
int f(int a) { register int x = 0 ^ a; g = (0 & a) == h; h |= 0 & b; if ((0 | g) >= x) g = x & a; return x; }""",
    "between two arms": """extern int k(int); extern int g;
int f(int a, int b) { if (a) { k(b); g = 2; } else return k(a); g = b > 3 ? a : b; return g; }""",
    "an address of a local": """extern int fill(int *); extern int g;
int f(int a) { int x, y, z; x = a; y = fill(&x); z = x + y; g = z ^ x; fill(&a); return z * a; }""",
    "through a pointer": """extern int (*fp)(int), (*ft[])(int); extern int g;
int f(int a, int (*q)(void)) { g = fp(a + 1); ft[g](a); if (ft[2](3) > a) (*q)(); return g - q(); }""",
    "arrays in the frame": """extern int k(int); extern int g;
int f(int i) { char s[6]; int t[9]; int n = k(i); s[i] = n; t[1] = s[2]; t[n] += 3; s[n + 1] = t[i]; return t[1] + s[i] + n; }""",
    "the address of an array": """extern void fill(int *, int); extern int g;
int f(int i) { int t[4]; fill(t, 4); fill(&t[2], i); g = t[i]; return t[3]; }""",
}
# with -O loads go from all of these but the last, where one stays: a jump came to it (jumpopt.c:273)
LOADS = {
    "stored and read": """extern int k(int); extern int g, h;
int f(int a) { int x; g = a + 1; h = g; x = k(g); g = x * 2; if (g > a) h = g; return x + h; }""",
    "in the sum": """extern int g, h, t[];
int f(int a, int *p) { h = a - 1; g = 5 + h; t[g] = a; a = g ^ 3; p[1] = a; g = p[1] + p[2]; return h; }""",
    "a pointer in BX": """extern int g, h; extern char *cp;
int f(int a) { int x; x = cp[2] + a; g = cp[3]; cp[4] = x; h = cp[1] - cp[2]; return x; }""",
    "numbers": """extern int k(int, int); extern int g, h;
int f(int a) { g = a / 10; h = g / 10; k(3, 3); g = a << 4; return a % 7; }""",
    "a variable in CX": """extern int g, h, t[];
int f(int a, int b, int c) { register int x, y; x = a; y = b; c = x + y; g = c; t[c] = c - x; h = c; c = c + y; return c ^ h; }""",
    "a place forgotten": """extern int g, h;
int f(int a) { g = a + 2; goto on; on: h = g; return a - h; }""",
}
# with -O equal ends of blocks are joined in all of these but the last four, where the ways of a ?: only meet
TAILS = {
    "an argument on its way": """extern int two(int, int); extern int g;
int f(int a, int b) { if (a > b) two(a + b, 1); else two(a ^ b, 1); g = a; return b; }""",
    "a value on its way": """extern int k(int); extern int g, h;
int f(int a, int b) { if (a) { h = b; g = a + b; } else { k(b); g = k(a) - 3; } return a; }""",
    "an address on its way": """extern int g, h;
int f(int a, int *p, int *q) { if (a) { g = 1; p[a] = 5; } else { h = 2; q[a + h] = 5; } return g; }""",
    "a ?: twice": """extern int k(int); extern int g, h;
int f(int a, int b) { if (a > g) { h = a; k(b > 3 ? a : b); } else { h = b; k(b > 3 ? a : b); } return h; }""",
    "three ways": """extern int k(int); extern int g, h;
int f(int a, int b) { if (a > 5) k(a - b); else if (b > 5) { g = 2; k(b); k(a + b); } else { h = 1; k(a ^ b); } return g; }""",
    "before a loop": """extern int k(int); extern int g;
int f(int a, int b) { if (a) { b = 1; g = k(a + 1); } else g = k(b); while (b != a) { b = k(b) - 1; a++; } return b; }""",
    "a loop without a start": """extern int k(int); extern int g;
int f(int a, int b) { if (a) { b = 1; g = k(a); } else g = k(b + 1); for (a = a; a != b; a++) b = k(b) - 1; return b; }""",
    "a ?: once": """extern int g, h;
int f(int a, int b) { h = a ? b : g; g = a > b; return h; }""",
    "a ?: for an argument": """extern int two(int, int); extern int g;
int f(int a, int b) { g = two(b > 3 ? a + 1 : g, a); return b; }""",
    "a ?: with a store": """extern int k(int); extern int g, h;
int f(int a, int b) { g = a > h ? b++ : h; k(a); return b; }""",
    "a ?: in a ?:": """extern int k(int); extern int g, h;
int f(int a, int b) { g = a > 3 ? b : b ? h - 1 : a; k(b); b = k(b) + b; return g; }""",
}
# the 8087: visible.py does not say which bytes a constant has, so these go from the code alone, and possible.py does not know their ops
REAL_NAMES = """extern double d, e, v[], sq(double), two(double, int), *p; extern float s, w[], *q, half(float); extern long double x, y; extern long l;
extern int g, k(int), yes(double); extern unsigned u; extern unsigned char uc; struct R { double a; float b; int n; }; extern struct R *r; extern void say(char *, ...);
"""
REALS = {
    "sums": "double f(double a, float b) { d = a + b * e; s = a - d; return (a + b) / (d - 2.5); }",
    "changes in place": "void f(int i) { d += e; s *= 2.0; v[i] -= d; r->a /= u; w[i] = -w[i]; x += d; *p -= s; }",
    "one more and one less": "int f(int i) { r->a++; d = e--; s = ++w[i]; return (int)v[i]; }",
    "constants": "float f(int i) { d = 0.0; e = 1.0; s = 0.1; x = 0.1; v[i] = 1e-3; y = x * 3.14159; return 1e-3; }",
    "tests": "int f(double a) { if (a > d && s <= 0.0) return 1; while (a != e || !s) a = a * 0.5; return a < 3.0 ? g : a == d; }",
    "conversions": "double f(int i, char c) { d = i + u; l = d; u = s; g = e * 2.0; uc = d; e = c + l; return uc; }",
    "arguments": """double f(float a) { say("%f %d", a, g); d = two(a * 2.0, 3) + sq(d); half(s); return half(a); }""",
    "a ?: of two numbers": "void f(int i) { d = i ? e : 0.5; sq(d > e ? d : e); s = i > 3 ? s + 1.0 : w[i]; }",
    "the end of a loop": "int f(register int i) { for (i = g; i >= 0; i--) { d += 10.0; } return i; }",
    "two ends alike": "void f(int i) { if (i) { g = 1; d = e * 2.0; } else { k(i); v[i] = e * 2.0; } while (d < 100.0) { d = d * d; if (g) s = d; } }",
    "a full stack": "void f(void) { d = ((d * e + s * d) / (d - s * e)) + ((d + e) * (s + d) - (d * s) / (e + (d * (e - (s + (d * e)))))); }",
    "two at once": "double f(int i) { d = v[i] = e; x = y = d; s = r->a = 0.1; return e = d; }",
    "an old function": "double f(a, i) float a; int i; { s = a * i; return sq(a) - a; }",
    "a switch over much": """void f(int i) { switch (g) { case 8: d /= r->a + r->n + 1e-3; case 2: d = -d; e = r->b - v[i];
v[g] = d * e; d = d * s; r->n = k(i); } }""",
    "an int and a float": "int f(float a) { a = a / g; d = a / (double)u; return g >= a * u + v[g]; }",
    "a static": "double f(void) { static double c = 2.5; static float z = 1.0; return d * c + z; }",
}
WHERE_WAYS_MEET = list(TAILS)[-4:]
OPTIONS = (["-ms"], ["-ms", "-O"])


def fields_of(records, kind, codes=()):
    return [fields for k, _, fields in records if k == kind and (not codes or fields["code"] in codes)]


def spoilings(state, names):
    """(what, the state with that changed): only what the code does not show"""
    number = {name: code for code, name in names.items()}
    for what, kind, code, name, step in (
            ("what a call destroys", "op", "CALL_NEAR", "offset", 1), ("the mask of LOST_REGS", "op", "LOST_REGS", "low", 1),
            ("what a call through a pointer destroys", "op", "CALL_REGS", "low", 1),
            ("the pointer of a call", "op", "CALL_IND_NEAR", "left", -1),
            ("the operand of CWD", "op", "CWD", "left", 1), ("the dividend", "op", "IDIV_W", "left", 1),
            ("the dividend", "op", "IDIV_REM_W", "left", 1), ("a flag of an op", "op", "VAR_W", "flags", 0x40),
            ("a scope's info", "block", None, "info", 8), ("a block's references", "block", None, "refs", 1),
            ("a type", "var", None, "type_kind", 1), ("a constant's high word", "op", "CONST_W", "high", 1),
            ("a label's flags", "block", None, "flags", 0x10), ("a kind of symbol", "var", None, "symbol_kind", 1),
            ("a variable's scope", "var", None, "scope", 1), ("a use count", "var", None, "stamp", 1)):
        records = states.parse(state)
        for k, _, fields in records:
            if k == kind and name in fields and (not code or fields["code"] == number[code]):
                fields[name] += step
                yield what, states.write(records)
                break
    records = states.parse(state)               # `x + 5`: the 5 is not made first, and does not go on the left
    ops = [fields for kind, _, fields in records if kind == "op"]
    for n, op in enumerate(ops[2:], 3):
        a, b = ops[n - 3], ops[n - 2]
        if (op["code"], op.get("left"), a["code"], b["code"]) == (
                number["ADD_W"], n - 2, number["VAR_W"], number["CONST_W"]) and not op["flags"] & 2:
            first, second = dict(a), dict(b)
            for fields, other in ((a, second), (b, first)):
                fields.clear()
                fields.update(other)
            yield "the sides of a sum", states.write(records)
            op["left"], op["right"] = op["right"], op["left"]
            yield "the order of two ops", states.write(records)
            break
    records = states.parse(state)
    for fields in fields_of(records, "var"):    # its address is taken (34h), and nothing says so
        if fields["symbol_kind"] in (5, 6) and fields["flags"] & 4:
            fields["flags"] &= ~0x14
            yield "the mark of an address taken", states.write(records)
            break
    records = states.parse(state)
    for n, op in enumerate(ops[1:], 1):         # the pointer of a call is made when the arguments have been pushed
        if op["code"] == number["CALL_REGS"] and ops[n - 1]["code"] in (number["PUSH_W"], number["LOST_REGS"]):
            at = [fields for kind, _, fields in records if kind == "op"]
            mine, before = dict(at[n]), dict(at[n - 1])
            for fields, other in ((at[n], before), (at[n - 1], mine)):
                fields.clear()
                fields.update(other)
            yield "the pointer before the last argument", states.write(records)
            break
    records = states.parse(state)
    labels = [fields for kind, _, fields in records if kind == "block" and fields["kind"] == 3]
    if labels and not labels[-1]["flags"]:
        labels[-1]["flags"] = 1                 # the last label is the return's or the one for break
        yield "the mark of a loop", states.write(records)


def same(listing):
    """a listing without what does not count: the lines of tails.py, the numbers of the symbols and an empty end"""
    seen = {}
    lines = [line for line in listing.splitlines() if line != tails.TAIL]
    lines = lines[:-1] if lines[-1].startswith("block") else lines
    return [re.sub(r"\bs(\d+)", lambda found: seen.setdefault(found[0], f"s{len(seen) + 1}"), line) for line in lines]


def from_code(library, name, options, true, shown, that):
    """4: from the object's bytes"""
    code = fromcode.write(true.obj)
    seen = fromcode.listing(code)
    that("-O" in options or seen == shown, name, *options, "the code read is not the visible file")
    if "-O" in options:
        tries = list(loads.restored(seen))
        if name in TAILS:
            that((same(shown) in map(same, tries)) == (name in WHERE_WAYS_MEET), name, *options, "no tail was joined")
            that(same(shown) in [same(text) for split in tails.split(seen) for text in loads.restored(split)],
                 name, *options, "the tails are not as they were")
        if name in LOADS:
            that(tries[0] == shown or name == "a place forgotten", name, *options, "the loads are not where they were")
            that(seen != shown or name == "a place forgotten", name, *options, "no load went")
    status, both, said = undocheck.run("undo.py", ["--code", *options], code)
    that(status == 0, name, *options, "undo.py --code:", *said)
    if status:
        return
    made, _, state = both.partition("=== A\n")
    ours = library.compile(made.encode(), options, start=state)
    that(ours.obj and fromcode.write(ours.obj) == code, name, *options, "other code, from the code")
    status, _, said = undocheck.run("possible.py", options, both)
    that(status == 0, name, *options, "possible.py, from the code:", *said)


def real(library, name, options, that):
    """from the code of a function with floating point to the same code"""
    code = fromcode.write(library.compile((REAL_NAMES + REALS[name]).encode(), options).obj)
    status, both, said = undocheck.run("undo.py", ["--code", *options], code)
    that(status == 0, name, *options, "undo.py --code:", *said)
    if not status:
        made, _, state = both.partition("=== A\n")
        ours = library.compile(made.encode(), options, start=state)
        that(ours.obj and fromcode.write(ours.obj) == code, name, *options, "other code, from the code")


def refused(function, text):
    try:
        function(text)
    except fromcode.Unread:
        return True
    return False


def main():
    library, names = states.Stages(), states.op_names()
    done, failed, same_code, seen_changes = 0, 0, set(), set()

    def that(right, *what):
        nonlocal done, failed
        done += 1
        if not right:
            failed += 1
            print("undotest: FAIL", *what)

    for name, source, options in [(*item, options) for options in OPTIONS for item in [
            *SOURCES.items(), *LOADS.items(), *TAILS.items()]]:
        true = library.compile(source.encode(), options)
        shown = visible.visible(true.states["B"], true.states["F"])
        from_code(library, name, options, true, shown, that)
        point = "O" if "-O" in options else "A"
        why = possible.check(source, true.states[point], options)
        that(why is None, name, *options, "TCC's own state:", why)
        status, both, said = undocheck.run("undo.py", options, shown)
        that(status == 0, name, *options, "undo.py:", *said)
        if status:
            continue
        status, _, said = undocheck.run("possible.py", options, both)
        that(status == 0, name, *options, "possible.py:", *said)
        made, _, state = both.partition("=== A\n")
        that(state.startswith(f"state {point} "), name, *options, "is no state", point)
        ours = library.compile(made.encode(), options, start=state)
        that(ours.obj and visible.visible(ours.states["B"], ours.states["F"]) == shown, name, *options, "another visible file")
        alike = ours.obj and undocheck.code_of(ours.obj) == undocheck.code_of(true.obj)
        that(alike or name == "a place forgotten" and "-O" in options, name, *options, "other code")    # B does not show it
        for what, damaged in spoilings(state, names):
            seen_changes.add(what)
            that(possible.check(made, damaged, options) is not None, name, *options, "accepted with another value in", what)
            if library.compile(made.encode(), options, start=damaged).obj == ours.obj:
                same_code.add(what)
    for options in (["-ms"], ["-ms", "-O"], ["-mc", "-O"], ["-ms", "-O", "-f287"]):
        for name in REALS:
            real(library, name, options, that)
    calls = SOURCES["calls"]
    that(possible.check(calls, library.compile(calls.encode(), OPTIONS[0]).states["A"], OPTIONS[1]),
         "a state A is accepted with -O")
    that({"the mark of an address taken", "the pointer before the last argument"} <= seen_changes
         and {"what a call destroys", "the operand of CWD", "a use count"} <= same_code,
         "the changes were to give the same code:", *sorted(same_code))
    status, _, _ = undocheck.run("undo.py", OPTIONS[0], "visible B version=1\nblock 1\n  hlt\n")
    that(status, "undo.py takes what it cannot read")
    for what, text in (("an instruction it does not know", "bytes f4c3"), ("another end than its start", "bytes 5633c0c3"),
                       ("a jump into an instruction", "bytes eb0133c0c3"), ("the end of the code in an instruction", "bytes 33c3")):
        that(refused(fromcode.listing, text), "fromcode.py takes", what)
    far = "bytes 7403e90100" + "4031c0c3"       # `je $+5; jmp near`: one jump, to where the second goes
    that("  jne 3\nblock 2\n  inc_w ax\nblock 3\n" in fromcode.listing(far), "a jump that is too far for its short form")
    print(f"undotest: {done - failed} of {done}")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
