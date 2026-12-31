"""Part of make check: decomp.py on the functions below and on those of undotest.py, all with -ms.

  1 from the bytes and the fixups alone it gives a C file that TCC compiles into the same ones, with 12 compilations at
    most, with one function and with none of the ways out that would make it easy;
  2 what it cannot do it says: no C, a reason, and an exit code."""
import os
import re
import subprocess
import sys

import decomp
import fromcode
import states
import undotest

FORBIDDEN = re.compile(r"\basm\b|__emit__|\b_(AX|BX|CX|DX|AL|AH|BL|BH|CL|CH|DL|DH|SI|DI|BP|SP|CS|DS|ES|SS|FLAGS)\b|#|\binterrupt\b")
NAMES = """extern int g, h, t[], k(int); extern unsigned u; extern char c, *p, s[]; extern unsigned char b;
"""
SOURCES = {
    "commas": "int f(int x, int y) { if ((g = x, y) > h) y = (x++, 3); return (x = y--, 0); }",
    "steps": "int f(int x, char *q) { int i = x++; *q++ = i--; c = (x -= 3); u >>= x++; return *++q + i; }",
    "the order of the operands": """int f(int x, unsigned v) { x = (x / 3 | u * v) - (t[x] ^ t[v]);
return (x - k(1)) - (k(x) - (t[x] - k(v))); }""",
    "constants": "int f(int x) { b = x + 255; c = x - 7; g = (x | 5) | (x & 9); if ((c | 0) != 9) x = (h - 4) + 6; return x + 256; }",
    "conditions": """int f(int x, int y) { g = x > y && y || !x ? x : y < 3 ? h : 7; h = !(x < y || c == b); u = (x == 4) + 2;
if (x || y && g) return 1; return x > u; }""",
    "bytes": "char f(char x, unsigned char y) { x += y; c = x & y | 5; b %= 3; b /= y; y = (g = y); if (x <= y) x = -x; return x ^ 5; }",
    "jumps that cross": "int f(int x) { if (x > g) goto in; while (k(x)) { x--; in: if (x == h) goto out; g++; } x = 2; out: return x; }",
}


def main():
    options, failed, runs = ["-ms"], [], []
    library = states.Stages()
    every = {**{name: NAMES + text for name, text in SOURCES.items()}, **undotest.SOURCES}
    for name, text in every.items():
        true = library.compile(text.encode(), options)
        if not true.obj:
            sys.exit(f"decomptest: {name}: {true.console}")
        code = fromcode.write(true.obj)
        asked = decomp.Asked(code, options, library)
        try:
            made = decomp.decompile(code, options, asked)
        except (decomp.Unread, decomp.undo.Unread) as why:
            failed.append(f"{name}: {why}")
            continue
        runs.append(asked.runs)
        obj = library.compile(made.encode(), options, dump=False).obj
        if not obj or fromcode.write(obj) != code:
            failed.append(f"{name}: other code")
        if FORBIDDEN.search(made) or len(re.findall(r"^\{", made, re.M)) != 1 or asked.runs > decomp.MOST:
            failed.append(f"{name}: not as it was asked")
    program = os.path.join(os.path.dirname(os.path.abspath(__file__)), "decomp.py")
    for text, status, last in ((code, 0, f"compilations {asked.runs}"), ("bytes f4c3", 1, "compilations 0")):
        run = subprocess.run([sys.executable, program, *options], input=text, capture_output=True, text=True)
        if (run.returncode, run.stderr.strip().split("\n")[-1], bool(run.stdout)) != (status, last, not status):
            failed.append(f"the program itself: {run.returncode} {run.stderr}")
    for line in failed:
        print("decomptest:", line)
    print(f"decomptest: {len(every) + 2 - len(failed)} of {len(every) + 2}, {sum(runs)} compilations")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
