"""Part of make check: decomp.py on the functions below and on those of undotest.py, with -ms and with -ms -O.

  1 from the bytes and the fixups alone it gives a C file that TCC compiles into the same ones, with 12 compilations at
    most, with one function and with none of the ways out that would make it easy;
  2 what it cannot do it says: no C, a reason, and an exit code.  NOT_YET has two of them."""
import os
import re
import subprocess
import sys

import decomp
import fromcode
import states
import undotest

FORBIDDEN = re.compile(r"\basm\b|__emit__|\b_(AX|BX|CX|DX|AL|AH|BL|BH|CL|CH|DL|DH|SI|DI|BP|SP|CS|DS|ES|SS|FLAGS)\b|#|\binterrupt\b")
NAMES = """extern int g, h, t[], k(int), two(int, int), (*fp)(int), (*ft[])(int); extern void fill(int *);
extern unsigned u; extern char c, *p, s[]; extern unsigned char b;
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
    "local arrays": """int f(int i) { char s[7]; int d[3]; int n = k(i); s[i] = n; d[n]++; fill(d); g = s[n + 2]; return d[i] - s[3]; }""",
    "an array over all the frame": "int f(int i) { char s[11]; s[i + 1] = i; fill((int *)s); return s[0] + s[i]; }",
    "the address of a local": "int f(int x) { int y = x + 1, z; fill(&y); z = y; fill(&x); return *(&y + z) + x - z; }",
    "through pointers": """int f(int x, int (*q)(int, int)) { g = (*fp)(x) + ft[x](x - 1); return q(x, g) - ft[3](k(x)); }""",
    "commas in arguments": "int f(int x, int y) { h = two((g = x, x + 1), (y -= 3, y)); return (*fp)((x = h, x + y)); }",
    "a step in a declaration": "int f(int *p, int x) { int a = *--p; if (x) g = a; return a + p[x]; }",
    "a step of an array": "int f(int i) { int t[3]; t[1] = i; s[i] = t[1]++; t[0] = -s[t[1]]; g = t[i]; return t[1]; }",
    "a char out": "char f(char x, int y) { if (y) return x; return k(y); }",
    "a step in an inner block": "int f(int x, char *q) { if (x) { int a = x++; g = a; } else { int d = --x; char e = *++q; h = d + e; } return x; }",
    "conditions known in part": "int f(int x) { g = (x > 3 || 0) ? h : 4; h = (x < g && 0) ? 5 : x; return (k(x) && 1) ? x : g; }",
    "two chars as a word": "int f(char x, unsigned char y) { g = (x + 0) ^ y; h = (y + 0) & y; b *= (char)g; return 0 / 7 + (x - 256); }",
    "words made chars": "int f(char *q, int *r, int x) { *q = q - p; *r++ = x--; g = (x & h) - 2; return *q + x; }",
    "an index in SI": "int f(int x) { t[x] = 3; { register int i = k(x); s[i] = i; } return t[x] | s[x]; }",
    "code nobody reaches": """int f(int x) { while (x > g) { if (x == 3) goto out; if (k(x)) return 1; else return x; x = 2; if (g) goto out; h++; }
x = 7; goto out; g = 5; out: return x; }""",
    "equal ends": "int f(int x) { if (x > 1) { g = x; h = 2; } else if (x) { x++; h = 2; } else { g = 4; h = 2; } return x; }",
    "jumps to jumps": "int f(int x) { do { if (x) { if (g) break; h = 1; } else { if (h) continue; g = x; } x--; } while (k(x)); return x ? g : h; }",
    "jumps that cross": "int f(int x) { if (x > g) goto in; while (k(x)) { x--; in: if (x == h) goto out; g++; } x = 2; out: return x; }",
}
NOT_YET = {"conditions -ms -O": "return x > u is read as two returns, which -O would have joined",
           "conditions known in part -ms": "a jump over a jump is not read as x || 0"}


def main():
    failed, runs, library = [], [], states.Stages()
    texts = {**{name: NAMES + text for name, text in SOURCES.items()}, **undotest.SOURCES}
    every = [(name, text, options) for options in (["-ms"], ["-ms", "-O"]) for name, text in texts.items()]
    every += [(name, text, ["-ms", "-O"]) for name, text in {**undotest.LOADS, **undotest.TAILS}.items()]
    given = {}
    for name, text, options in every:
        name += " " + " ".join(options)
        true = library.compile(text.encode(), options)
        if not true.obj:
            sys.exit(f"decomptest: {name}: {true.console}")
        code = fromcode.write(true.obj)
        asked = decomp.Asked(code, options, library)
        try:
            made = decomp.decompile(code, options, asked)
        except (decomp.Unread, decomp.undo.Unread) as why:
            if name not in NOT_YET:
                failed.append(f"{name}: {why}")
            continue
        runs.append(asked.runs)
        given[" ".join(options)] = code, asked.runs
        obj = library.compile(made.encode(), options, dump=False).obj
        if not obj or fromcode.write(obj) != code:
            failed.append(f"{name}: other code")
        if FORBIDDEN.search(made) or len(re.findall(r"^\{", made, re.M)) != 1 or asked.runs > decomp.MOST:
            failed.append(f"{name}: not as it was asked")
    program = os.path.join(os.path.dirname(os.path.abspath(__file__)), "decomp.py")
    calls = [(options, code, 0, f"compilations {count}") for options, (code, count) in given.items()]
    for options, text, status, last in [*calls, ("-ms", "bytes f4c3", 1, "compilations 0")]:
        run = subprocess.run([sys.executable, program, *options.split()], input=text, capture_output=True, text=True)
        if (run.returncode, run.stderr.strip().split("\n")[-1], bool(run.stdout)) != (status, last, not status):
            failed.append(f"the program itself: {run.returncode} {run.stderr}")
    for line in failed:
        print("decomptest:", line)
    print(f"decomptest: {len(every) + 3 - len(failed)} of {len(every) + 3}, {sum(runs)} compilations")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
