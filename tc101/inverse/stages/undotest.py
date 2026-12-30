"""Part of make check: undo.py and possible.py (registers.md) on the functions below.

  1 undo.py gives a C and a state A (with -O a state O) that take TCC to the same visible file and
    the same code, and possible.py accepts it, each in a process of its own that has nothing else;
  2 possible.py accepts TCC's own state of each;
  3 it refuses a state with one thing changed, all of them changes that give the same code."""
import sys

import possible
import states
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
}
OPTIONS = (["-ms"], ["-ms", "-O"])


def fields_of(records, kind, codes=()):
    return [fields for k, _, fields in records if k == kind and (not codes or fields["code"] in codes)]


def spoilings(state, names):
    """(what, the state with that changed): only what the code does not show"""
    number = {name: code for code, name in names.items()}
    for what, kind, code, name, step in (
            ("what a call destroys", "op", "CALL_NEAR", "offset", 1), ("the mask of LOST_REGS", "op", "LOST_REGS", "low", 1),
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


def main():
    library, names = states.Stages(), states.op_names()
    done, failed, same_code = 0, 0, set()

    def that(right, *what):
        nonlocal done, failed
        done += 1
        if not right:
            failed += 1
            print("undotest: FAIL", *what)

    for name, source, options in [(*item, options) for options in OPTIONS for item in SOURCES.items()]:
        true = library.compile(source.encode(), options)
        shown = visible.visible(true.states["B"], true.states["F"])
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
        that(ours.obj and undocheck.code_of(ours.obj) == undocheck.code_of(true.obj), name, *options, "other code")
        for what, damaged in spoilings(state, names):
            that(possible.check(made, damaged, options) is not None, name, *options, "accepted with another value in", what)
            if library.compile(made.encode(), options, start=damaged).obj == ours.obj:
                same_code.add(what)
    calls = SOURCES["calls"]
    that(possible.check(calls, library.compile(calls.encode(), OPTIONS[0]).states["A"], OPTIONS[1]),
         "a state A is accepted with -O")
    that({"what a call destroys", "the operand of CWD", "a use count"} <= same_code,
         "the changes were to give the same code:", *sorted(same_code))
    status, _, _ = undocheck.run("undo.py", OPTIONS[0], "visible B version=1\nblock 1\n  hlt\n")
    that(status, "undo.py takes what it cannot read")
    print(f"undotest: {done - failed} of {done}")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
