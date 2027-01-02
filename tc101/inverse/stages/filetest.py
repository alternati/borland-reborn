"""Part of make check: wholefile.py on the files below, with the four models, with and without -O, and with -G -Z -N.

  1 each gives one C that TCC compiles into the same object, and the program says so with 0;
  2 that C with a string, a datum, a type or a call that is not the same one is seen not to be good, and so is a name too many;
  3 what it cannot do it says: a reason, and not 0;
  4 of the files of BOTH, decomp.py does some functions and tools/decompile.py the rest, and it says so;
  5 the other ways to put a file together give the same object too.

tools/ needs iced-x86.  Without it, here or in the repository's .venv, nothing is tested and it says so."""
import contextlib
import io
import re
import sys
import tempfile
import time
from pathlib import Path

import states
import wholefile

OPTIONS = ("-ms", "-ms -O", "-mm", "-mm -O", "-mc -O", "-ml", "-ml -O", "-mc -G -O -N -Z")
FILES = {
    "variables, strings and calls": """extern int k(int); extern char *name; extern long far_away;
int count = 3; char title[20] = "abc"; static int hidden; static long sum = 70000L; unsigned char flag; char *pages[3] = {"one", "two"};
void say(char *, int); static int add(int, int); int walk(char *);
static int add(int a, int b) { hidden += a; return a + b; }
int walk(char *s) { int n = 0; while (*s++) n++; say("walked", n); return n; }
void say(char *s, int n) { if (n > count) title[n] = *s; name = pages[n]; k(add(n, 2)); }
long total(int n) { sum += n; if (walk("end") || walk(title)) far_away = sum; return sum; }
""",
    "without prototypes": """extern int g; struct S { int a; char b[40]; }; struct S table[4]; extern int h[];
f(x) { return later(&table[g], x) + before(x); }
int before(n) int n; { return n ? h[n - 1] : 0; }
int later(p, n) struct S *p; { p->a = n; p->b[n] = before(n); return f(p->a); }
""",
    "a long beside an array": """extern int k(int); static long last; static int t[8]; static long big[3]; static int one, two;
void f(int i) { last = last + 1; t[i - 1] = k(i); t[i - 2]++; }
long h(int i) { one = two; big[i] = last; two = one + 1; return big[i + 1]; }
int j(void) { return two; }
""",
    "a long beside a public array": """struct N { char *name; int val; int tab[4]; }; struct B { char *ptr; int left; unsigned char flags; long pos; unsigned bits; };
extern int h, next(void); char buf[8]; struct B in = {buf, 4}; extern struct N *cur; extern unsigned char b1; extern long total; static struct B *out; int n1;
int t[16];
void first(int v) { if (!out->bits) next(); if (n1 <= (&in)->bits) t[v]--; }
void middle(void) { static long last; last = total; }
void then(int x) { do { if (h - t[x - 1] > cur->tab[3] || b1 == 92) break; } while (n1); }
""",
    "an end with a string, that several share": """struct N { char *name; int val; char kind, lev; struct N *next; int tab[4]; long crc; }; struct B { char *ptr; int left; };
extern int g, h, n0, n1, t[]; extern unsigned u; extern char tab[], cp[], mode; extern unsigned char b1; extern long larr[]; extern struct N *list, *cur, tree[]; extern struct B in, *out;
extern int set(char *), two(struct B *, char *, struct N *), (*cmp)(char *, char *); extern void put(int, struct B *);
void f(void) {
    char line[20];
    if (tab[h] != '0') if (out->left + in.left < -1 && in.left && n1 & 2) switch ((&tree[g])->kind) { case 27: set("write %d"); }
    switch (t[h]) {
    case 7: return;
    case 'Z': u = 255; break;
    case 8:
        if (t[10 - n0] & 2) { set("name next"); while (list->lev == 1 && mode) ; }
        if (!cur->name[h]) {
            if (!cur->name[1]) put(*out->ptr, &in);
            else if (list->crc != larr[n0]) ;
            else if ((*cmp)("name", line) > 0) while ((&tree[b1])->val + in.left > h) ;
        }
    }
    g = two(out, "write close", list) ^ g;
    switch (two(out, cp, &tree[g])) { }
}
""",
    "constants of code that nothing reaches": """extern double d, e; extern float s; extern int g, k(int);
double first(int x) { for (;;) { if (k(x)) return d; } d = 0.3; return 2.0; }
void second(int x) { d = e * 2.5; if (x) return; s = d * 2.0; }
int third(int x) { for (;;) { if (k(x)) return x; } s = 0.1; }
double last(void) { return d * 0.5; return 0.7; }
""",
    "what -O leaves behind": """extern int k(char *); extern int unused; extern void gone(char *); int n; static char *all[] = {"x", "yy"};
int f(int a) { if (a) { k("first"); return 1; } else { k(all[a]); return 2; } gone("never"); unused = 3; }
int h(int a) { k("second"); for (;;) k("third"); gone("nor this"); return a; }
int j(void) { return k("last"); }
""",
    "addresses in the data": """struct N { char *name; int n; struct N *next; }; extern struct N other[]; struct N tree[3] = {{"root", 1, &tree[1]}, {"leaf", 2, 0}};
struct N *now = &tree[2], *away = &other[2]; int up(int), down(int); int (*steps[])(int) = {up, down}; static char text[30] = "text";
int up(int n) { now = now->next; return n + 1; }
int down(int n) { away = tree; return (*steps[n])(text[n]); }
char *which(int n) { if (n) return text; return "none"; }
""",
    "switches and calls": """extern void v(int); static void low(int); void high(int);
static void low(int n) { switch (n) { case 1: high(2); break; case 2: v(1); break; case 3: high(n); break; case 4: v(4); break; case 5: low(n); } }
void high(int n) { switch (n) { case 10: low(1); break; case 200: v(2); break; case 3000: low(3); } low(n); }
""",
    "a letter of a string": """extern int find(char *, int), g; extern void say(char *); extern char c;
void first(void) { say("first"); say("second"); }
int f(char *s) { if (find(s, "-"[0])) say("-"); return g; }
void h(char *s) { say("third"); if (*s == "/"[0]) say(s); c = "x"[0]; say("last"); }
""",
    "nothing but data": 'char a[2] = {3}; char *b = "xx"; int c[6]; extern int d; int *e = &c[2], *f = &d;',
}
BOTH = {                                        # {name: (the C, the functions that decomp.py does not do; "sub_", the static ones)}
    "constants among the strings": ("""struct F { unsigned a : 3, b : 5; }; extern struct F bf; extern double d, e; extern int g, k(char *); extern void gone(char *); double rate = 0.25; static char name[12] = "abc"; int n;
int first(int x) { k("one"); bf.a = x; d = e * 2.5; return 1; k("never"); }
int second(int x) { if (x > n) return k("two"); return k(name); }
int fourth(void) { d = e * 4.5; return 4; k("nobody"); }
void third(float x) { if (x < 0.1) k("low"); bf.a = n; d = d * 3.5 + rate; }
int last(void) { return first(2) + k("last"); }
""", {"_first", "_third"}),
    "an address past the end": ("""struct F { unsigned a : 3, b : 5; }; extern struct F bf; extern double d, e; extern int g, k(char *); extern void v(int *);
static int t[3] = {1, 2, 3}; int n;
void first(int x) { k("one"); v(&t[90]); t[x] = n; }
int last(int x) { bf.a = x; d = e * 2.5; return k("the last one"); }
""", {"_last"}),
    "a constant and no string": ("""struct F { unsigned a : 3, b : 5; }; extern struct F bf;
struct N { char *name; int val; char kind; unsigned char lev; struct N *next, *up; int tab[4]; long size; unsigned long crc; int (*fn)(int); char id[6]; };
struct B { char *ptr; int left; unsigned char flags; long pos; unsigned bits; }; struct P { double x, y; float w; int n; struct P *nx; };
struct V { int tag; union { double d; char *s; int i; struct N *p; } v; }; extern struct V *top, vt[]; extern struct N *list, tree[]; extern struct P *pp; extern int h; extern unsigned u;
float f0; char text[60] = "gugu vidorba!"; char buf[40]; char c1; static unsigned char b1; double d0; static struct N *cur = 0; struct B in = {buf, 4};
int n1; struct B *out; static int t[4] = {1, 2, 3, 4};
struct N *second(unsigned char, char *); static double last(float, int);
int first(void) { switch (t[h + 1]) { } }
struct N *second(unsigned char a, char *p) { d0 = last(f0, 3); bf.a = a; if (a != 'Z') put(b1, (&in)); else return 0; }
struct N *third(void) { int *v; return cur; if (!(&tree[h])->lev || (out->pos & 1) != 0) (*(&tree[h])->fn)(b1); return 0; }
static double last(float p, int x) {
    char *v; char line[8];
    v = v; bf.a = x;
    do { top->v.d -= pp->y; *v++ = '9'; if (t[x] == out->bits) break; } while (k2(u, x) < 0);
    if (f0 >= 0) { shw(text, f0); } else cur->name = line;
    return 100.0;
}
""", {"_second", "sub_"}),
    "a function that is pascal": ("""extern int k(char *), g; static int n;
int pascal add(int a, int b) { n += a; return a + b; }
int twice(int a) { k("twice"); return add(a, n) + add(g, 2); }
int plain(int a) { n = a; return k("plain") + 1; }
""", {"ADD", "_twice"}),
}
NOT_MM = {                                      # with -mm decomp.py does not know pointers to functions
    "addresses of its functions": """extern void v(int (*)(int)); extern int (*p)(int), (*q)(int), away(int); int later(int);
static int low(int x) { return x + 1; }
void set(int n) { p = low; q = later; v(low); v(later); if (n) q = away; }
int is(int n) { if (q == low) return n; return 2; }
int later(int x) { p = low; return low(x); }
""",
}
SPOILED = {                                     # in the C of SMALL with -ms
    "a string": [('"walked"', '"talked"')], "a datum": [("cnt = 3", "cnt = 4")], "a type": [("int f(int);", "int f(char);"), ("int f(int p4)", "int f(char p4)")],
    "a call": [("return sub_0(", "return k(")], "a name too many": [("extern ", "extern int more; extern "), ("return ", "more; return ")],
}
SMALL = """extern int k(int); extern unsigned u; extern char *p; int cnt = 3;
static int add(int a, int b) { cnt += a; return a + b; }
int f(int a) { if (u > 5) p = "walked"; return add(a, 2); }
"""
STRANGE = "extern void __emit__(); int g; int f(int a) { return a + g; } void h(void) { _DI = g; _AX = 0; _CX = 8; __emit__(0xF3, 0xAB); }"

TURBO = "extern void in(double *); double d; int n; int f(int a) { return a + n; in(&d); } int g(int a) { return a * n; }"
SLOW = "int g; void h(void) { g = 0x1234; } int f(int a) { return a + g; } int k(int a) { while (a > g) a -= 3; return a; }"


NOTED = {                                       # {name: (what those statements have, their note, how many)}
    "constants of code that nothing reaches": ("*(double *)0 = ", wholefile.CONSTANT, 3),
    "what -O leaves behind": ("    \"", wholefile.TEXT, 2),
}


def noted(text, what, mark, count):
    """have these statements of the C, and no others, their note, and is none left as a number?"""
    lines = text.split("\n")
    told = [line for line in lines if line.endswith(wholefile.NOTES[mark])]
    return len(told) == count and all(line.lstrip().startswith(what.lstrip()) for line in told) and \
        not any(line.endswith(one) for line in lines for one in wholefile.NOTES)


def made(library, source, options):
    done = library.compile(source.encode(), options, dump=False)
    assert done.obj, done.console
    return done.obj


def run(data, options):
    """the program as it is called: (its code, its stdout, its stderr)"""
    with tempfile.TemporaryDirectory() as place:
        path = Path(place) / "T.OBJ"
        path.write_bytes(data)
        out, error, keep = io.StringIO(), io.StringIO(), sys.argv
        sys.argv = ["wholefile.py", *options, str(path)]
        try:
            with contextlib.redirect_stdout(out), contextlib.redirect_stderr(error):
                code = wholefile.main()
        finally:
            sys.argv = keep
    return code, out.getvalue(), error.getvalue()


def slow(data, library):
    """a function that takes too long is cut and the others are done; one that has time enough at the end is done too"""
    wrong, keep = [], (wholefile.SECONDS, wholefile.decomp.decompile, wholefile.WholeFile.older)
    try:
        for needs, seconds, missing in ((1.5, 4, []), (1000, 3, ["_h"])):
            def decompile(text, options, asked):
                end = time.monotonic() + needs * ("3412" in text)
                while time.monotonic() < end:
                    pass
                return keep[1](text, options, asked)

            wholefile.SECONDS, wholefile.decomp.decompile, begun = seconds, decompile, time.monotonic()
            wholefile.WholeFile.older = lambda self, name, begin=None: wholefile.Result("INCOMPLETE", why=["not asked here"])
            done = wholefile.WholeFile(data, ["-ms"], library)
            if [name for name, why in done.done.items() if why] != missing or done.exact == bool(missing) or \
                    time.monotonic() - begun > seconds + 2:
                wrong.append(f"a function that takes {needs} s of {seconds}: {done.why}, {time.monotonic() - begun:.1f} s")
    finally:
        wholefile.SECONDS, wholefile.decomp.decompile, wholefile.WholeFile.older = keep
    return wrong


def main():
    wholefile.with_tools("filetest: nothing tested, tools/ needs iced-x86", 0)
    library, wrong, count = states.Stages(), [], 0
    both = {name: source for name, (source, _) in BOTH.items()}
    for name, source in {**FILES, **NOT_MM, **both}.items():
        for options in map(str.split, OPTIONS):
            if name in NOT_MM and "-mm" in options:
                continue
            count += 1
            data = made(library, source, options)
            code, text, error = run(data, options)
            same = code == 0 and not wholefile.different(data, library.compile(text.encode("latin1"), options, dump=False).obj)[0]
            if not same:
                wrong.append(f"{name}, {' '.join(options)}: {error}")
            elif "-O" in options and name in NOTED and not noted(text, *NOTED[name]):
                wrong.append(f"{name}, {' '.join(options)}: a statement that nobody wrote is not told, or another one is: {text}")
            elif "-O" in options and name.startswith("what -O") and not ("_unused" in error and "_gone" in error):
                wrong.append(f"{name}, {' '.join(options)}: it does not name what nothing uses: {error}")
            elif name in both and any((one in BOTH[name][1] or one[:4] in BOTH[name][1]) != (one in who.split()) for who in re.findall(r"from tools/decompile.py: (.*)", error) or [""] for one in
                                      re.findall(r"FUNCTION (\S+)", text)):
                wrong.append(f"{name}, {' '.join(options)}: not who did it: {error}")
    data = made(library, SMALL, ["-ms"])
    good = wholefile.WholeFile(data, ["-ms"], library)
    count += 1
    if not good.exact:
        wrong.append(f"the file to spoil: {good.why}")
    places = wholefile.Places(good.ob)
    places.where = "now"
    for name, places, hands in (("tools/ alone", None, [1, 1]), ("tools/ first", places, [1, 1]), ("one of each", places, [0, 1]), ("the other way round", places, [1, 0])):
        count += 1
        way = good.attempt(places, {one: wholefile.HANDS[hand] for one, hand in zip(good.ob.funcs, hands)})
        if way.why or list(way.by.values()) != [wholefile.HANDS[hand] for hand in hands]:
            wrong.append(f"{name}: {way.by} {way.why}")
    count += 1
    good.whole, whole = None, good.whole                        # tools/whole.py does not know the file: the functions are not lost
    way = good.attempt(places, {name: wholefile.HANDS[0] for name in good.ob.funcs})
    if not way.why or any(f"FUNCTION {name}, by itself" not in way.text for name in good.ob.funcs):
        wrong.append(f"a file that tools/whole.py does not put together: {way.text} {way.why}")
    good.whole = whole
    for name, changes in SPOILED.items():
        count += 1
        text = good.text
        for old, new in changes:
            text = text.replace(old, new, 1)
        if text == good.text or not good.compared(text)[0]:
            wrong.append(f"{name} that is not the same is taken for good")
    count += 1
    code, text, error = run(made(library, STRANGE, ["-ms"]), ["-ms"])
    if not code or "FUNCTION _h" not in error:
        wrong.append(f"a function that is not known is not told: {code} {error}")
    for options in (["-ms"], ["-ms", "-O"]):
        count += 1
        code, text, error = run(made(library, TURBO, options), options)
        if code or not noted(text, "&*(float *)&", wholefile.ADDRESS, 1) or b"__turboFloat" not in library.compile(text.encode(), options, dump=False).obj:
            wrong.append(f"an object that names __turboFloat and has no floating point: {code} {error}")
    wrong += slow(made(library, SLOW, ["-ms"]), library)
    count += 2
    print(f"filetest: {count - len(wrong)} of {count}")
    for one in wrong:
        print("  " + one)
    return bool(wrong)


if __name__ == "__main__":
    sys.exit(main())
