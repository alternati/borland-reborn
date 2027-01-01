"""Part of make check: wholefile.py on the files below, with the four models, with and without -O, and with -G -Z -N.

  1 each gives one C that TCC compiles into the same object, and the program says so with 0;
  2 that C with a string, a datum, a type or a call that is not the same one is seen not to be good, and so is a name too many;
  3 what it cannot do it says: a reason, and not 0.

tools/ needs iced-x86.  Without it, here or in the repository's .venv, nothing is tested and it says so."""
import contextlib
import io
import sys
import tempfile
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
    "nothing but data": 'char a[2] = {3}; char *b = "xx"; int c[6]; extern int d; int *e = &c[2], *f = &d;',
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
STRANGE = "extern double d; int g; int f(int a) { return a + g; } void h(void) { d = d * 2.5; }"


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


def main():
    wholefile.with_tools("filetest: nothing tested, tools/ needs iced-x86", 0)
    library, wrong, count = states.Stages(), [], 0
    for name, source in {**FILES, **NOT_MM}.items():
        for options in map(str.split, OPTIONS):
            if name in NOT_MM and "-mm" in options:
                continue
            count += 1
            data = made(library, source, options)
            code, text, error = run(data, options)
            same = code == 0 and not wholefile.different(data, library.compile(text.encode("latin1"), options, dump=False).obj)[0]
            if not same:
                wrong.append(f"{name}, {' '.join(options)}: {error}")
            elif "-O" in options and name.startswith("what -O") and not ("_unused" in error and "_gone" in error):
                wrong.append(f"{name}, {' '.join(options)}: it does not name what nothing uses: {error}")
    data = made(library, SMALL, ["-ms"])
    good = wholefile.WholeFile(data, ["-ms"], library)
    count += 1
    if not good.exact:
        wrong.append(f"the file to spoil: {good.why}")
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
    print(f"filetest: {count - len(wrong)} of {count}")
    for one in wrong:
        print("  " + one)
    return bool(wrong)


if __name__ == "__main__":
    sys.exit(main())
