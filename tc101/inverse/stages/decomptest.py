"""Part of make check: decomp.py on the functions below and on those of undotest.py, with -ms, -ms -O and -ml; on those of
LONGS, SWITCHES and PAIRS with several of the four models, with and without -O; on those of CHECKED with -N; on those of
STREAMS, C as people write it, with -ms and -ms -O; on those of SPEED with -G, -Z and -k-; and on those of TOGETHER, whose ends the
pass of -O joins, with -O and with -G beside it.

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
    "a number beside another": "int f(int x) { int i = 1000; unsigned v = 5 | i; g += i; g += x; g += v; two(i, x); return v + i; }",
    "a difference with 0": "void f(int x, unsigned y) { if (t[x] - y == 0) { x = s[x]; y ^= x; } g = y; }",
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
    "it only calls": "void f(void) { h = k(3); fill(t); }",
    "it calls and that is all": "void f(void) { fill(t); }",
    "one call in an if": "void f(int c) { if (c == 0) fill(t); }",
    "not of a char": """int f(char *q, unsigned char v, char d) { while (!*q) q++; if (!v) g = 1; if (!d) h = 2; if (d == 0) h++; g = !v;
u = !!d; return !*q; }""",
    "a value beside a ?:": "int f(int x) { g = 1 - (x ? h : 3); return 5 - (x > g); }",
    "a value for four": "int f(int x, int y) { int i, j; g = x = i = y = h; j = i; g = h = j; return x + i + y; }",
    "steps in conditions": "int f(char *q, int *r) { while (*q++) fill(t); while (r--) if (*r++) return 1; return *q; }",
    "bits of two in memory": "int f(int x, char *q) { if (x & g) h = 1; if (*q & 4) h++; if (b & 128) return 2; while (g & h) x--; return x; }",
    "values nobody reads": "int f(int x, int y) { ~x; x + y; if (x) ~y; y - 3; return y; }",
    "a longer one": """int f(int x, char *q, int *r) { int i, j, n = 0; for (i = 0; i < x; i++) { j = r[i]; if (j > g) { n += j; r[i] = n - g; }
else if (j == h) { q[i] = j; k(n); } } g = n; while (n > 0) { j = k(n); if (!j) break; h += j; n -= two(j, x) + q[n]; }
for (i = x, j = 0; i > j; i--, j++) { n = r[i]; r[i] = r[j]; r[j] = n; } if (x & 1 && *q) { fill(r); *q++ = i; i = *q; }
do { i += t[j]; s[i] = i; j = i / 3; if (j == 7) return n; } while (j < u); return n ? i : j - x; }""",
    "equal ends": "int f(int x) { if (x > 1) { g = x; h = 2; } else if (x) { x++; h = 2; } else { g = 4; h = 2; } return x; }",
    "jumps to jumps": "int f(int x) { do { if (x) { if (g) break; h = 1; } else { if (h) continue; g = x; } x--; } while (k(x)); return x ? g : h; }",
    "jumps that cross": "int f(int x) { if (x > g) goto in; while (k(x)) { x--; in: if (x == h) goto out; g++; } x = 2; out: return x; }",
    "ints that are no long": """int f(int i, int j) { char *r; int n; r = p; n = j; *r++ = i + n; if (j || i) n = (c + i) / 10;
if (j) j |= -n; g = n; return n ? b : j; }""",
}
LONG_NAMES = NAMES + """extern long l, m, a[], *q, kl(int), take(long, int); extern unsigned long v;
"""
LONGS = {
    "a carry": "long f(long x, int i) { l = x + m; x -= a[i]; m = -x; q[i] = ~l & x | m ^ 5; l += 3; x--; return x + i; }",
    "helpers": "long f(long x, int i) { l = x * m; v = v / 3; l %= x; m = x << i; v >>= i; x >>= g; return x / a[i]; }",
    "shifts by 1 and by 16": "long f(long x, int i) { l = x << 1; m = x >> 1; v >>= 1; a[i] = l << 16; g = x >> 16; return v >> 16; }",
    "long comparisons": """int f(long x, int i) { if (x > l && v <= x) i++; if (x == a[i]) return 1; while (x) x -= i;
return x >= 65536L || l != -1L; }""",
    "words of a long": "int f(long x, int i) { g = x; h = (int)l + i; u = v >> 16; c = m; l = i; v = u; return x + 1; }",
    "longs in calls": "long f(long x, int i) { take(x, i); l = kl(i) + kl(3); take(l + x, k(i)); return i ? kl(i) : x; }",
    "a long that waits": "long f(long x, int i) { return (l + i) * (m - x) + (a[i] ^ (long)k(i) << 16); }",
    "a high word in DI": "void f(int x) { l = (a[2] + b) ^ ((long)x - x); a[3] = (long)x ^ x; }",
    "constants of a long": "long f(long x) { l = 0; m = -1; x = x - 65536L; x *= 1; l = x & 0xFFFFL; return 100000L; }",
}
FAR = {
    "far pointers": """int f(char *s1, int *w, int i) { char *z = s1; *z++ = i; w[i] = *w + 3; p = s1 + i; if (z == p) return *--z;
while (*s1) s1++; return p ? z[i] : w == 0; }""",
    "an int as an address": "int f(int i) { *(int *)i = 3; g = *(char *)1000; return *(int *)(unsigned)i; }",
    "an array between pointers": """int f(char *q, int i) { char *z; char a[3]; int n, m; char *y; z = q; y = p; m = k(i); n = k(m); fill(&n); a[1] = m;
while (n < i) { n += z[n] + y[i]; a[1] += m; z++; } return a[1] + y[n] + z[m]; }""",
    "an int where a pointer was": """int f(int i, int j) { if (i > j) { int n = k(i), m = k(j), o = k(3); h = n + k(m) + o; g = n + m + j; } else
{ char *z = p; char *y = p + i; g = z[i] + y[j]; k(j); z[j] = y[i]; } return i + j; }""",
    "a far pointer that is only stepped": "void f(int x) { *p--; t[1] >>= t[x] * 3; *p++; c = x; }",
    "a far place after it": "int f(int *w, char *z, int i) { w[i - 8] = 3; z[i + 1] = c; p[i + 2]++; return w[i + 1] + z[i - 2]; }",
    "far calls": "int f(int i, int (*r)(int)) { g = (*r)(i) + ft[i](3); fill(&i); fill(t + i); return two(k(i), i); }",
}
NOT_YET = {**{f"a long that waits {options} -O": "x ^ y << 16, whose low word -O leaves out" for options in ("-ms", "-ml", "-mc")},
           "read with SI and DI taken -ms -O -Z": "BX is kept from one block to the next and is saved on the stack in between",
           "conditions known in part -ms": "a jump over a jump is not read as x || 0",
           "conditions known in part -ml": "the same"}


SWITCHES = {
    "compares": "int f(int x) { switch (x) { case 3: g = 1; break; case 7: return h; default: x++; } return x; }",
    "a table of jumps": """int f(int x) { switch (x + g) { case 1: x = 4; case 2: h++; break; case 3: case 5: return 7; case 6: x--; break;
default: g = x; } return x; }""",
    "a table of values": """int f(int x) { switch (k(x)) { case 1: return 4; case 100: h = x; break; case -7: x += 2; case 3000: g++; break;
case 512: x = g; } return x + h; }""",
    "a long selector": """int f(int x) { switch (kl(x)) { case 1L: return 4; case 70000L: h = x; break; case -7L: g = 3; break; case 9L: x = 2; }
return x; }""",
    "one in another and in a loop": """int f(int x) { while (x > g) { switch (x) { case 0: x++; continue; case 1: h = 2; break; case 2: case 3:
switch (h) { case 4: g++; break; default: return h; } x -= 2; } x--; } return g; }""",
    "one that leaves another": """int f(int x, int i) { switch (i) { case 1: switch (x) { case 2: g = 1; break; case 5: if (g) return 3; h = 2; break;
case 8: h++; } x = 4; break; case 3: if (x) break; g = 2; case 6: h = x; } return x; }""",
    "returns in it": """int f(int x, int y) { switch (x) { case 1: g = y; return h; case 5: h++; break; case 7: return x; case 9: y = k(y); g = y;
return h; case 11: y -= h; break; default: return k(3); } g += y; return h; }""",
    "all to the default": "int f(int x) { switch (k(x)) { case 1: default: ; } return x; }",
    "a char": "int f(char *q, int x) { switch (*q++) { case 'a': x++; case 'b': x += *q; break; case 'c': return 1; case 'e': g = x; } return x; }",
}
CHECKED = {
    "a loop at the start": "int f(int x) { do x -= g; while (t[x]); return x; }",
    "a jump at the start": "int f(int x) { while (x) x -= g; return g; }",
    "locals": "int f(int x, char *q) { int a[3]; a[x] = *q; fill(a); return a[1] + x; }",
}
STREAM_NAMES = LONG_NAMES + """struct S { int left; unsigned flags; char fd; char *at; long size; struct S *next; int (*fn)(int); };
extern struct S *in, *out, list[]; extern int more(struct S *), full(int, struct S *), none(void); extern void v0(void), done(void);
#define GET(f) (--(f)->left >= 0 ? (unsigned char)*(f)->at++ : more(f))
#define PUT(c, f) (++(f)->left < 0 ? (unsigned char)(*(f)->at++ = (c)) : full((c), (f)))
"""
STREAMS = {
    "the flags of a step": """void f(int n) { if (++g < 0) v0(); if (--out->left >= 0) done(); while (--n); do v0(); while (--h > 0);
if (!--g) return; if ((h -= 3) != 0) done(); }""",
    "a step of an unsigned one": "void f(unsigned n) { while (--n > 0) v0(); if (--u) done(); if (u-- == 0) v0(); }",
    "a step and its value": "int f(int x) { if (++g < 0) x = g; h = --in->left; return --out->left < 0 ? x : none(); }",
    "a value nobody uses": "void f(int x) { x ? (g = 1) : none(); g == 3 || k(x); x && k(g); (x > 3) ? k(1) : k(2); *p; }",
    "a character written": "void f(int x) { PUT(x, out); if (x == 10) PUT(13, out); }",
    "a character read": "int f(int x) { g = GET(in); while ((x = GET(in)) != -1) h += x; return GET(in); }",
    "one written in both arms": "void f(int x) { if (x) PUT('a', out); else PUT(x, out); done(); }",
    "read with SI and DI taken": "int f(int x) { register int i, j; i = j = x; while (i < j + g) { i++; j--; x = GET(in); h = x + i; } return i * j; }",
    "a char nobody reads": """int f(unsigned x, char *q) { while (g) { int i = 0; unsigned char d = x + i; d = -i; }
{ int i = x - x; if ((x ^ q[5]) > x) i <<= q[i] + *q; else q[1] = i; } return x + *q; }""",
    "the last of an if": "void f(int x) { if (x) { if (g) v0(); else done(); } else h++; }",
    "a bit of a char": "int f(char *q) { char d = *q; if ((d & 2) == 0) g++; while (*q & 4) q++; h = d & 1; return !d; }",
    "an index that is taken away": "int f(int x) { g = t[10 - x]; t[7 - g] = x; return list[x].left - t[3 - x]; }",
    "the address of a function": "void f(int x) { out->fn = k; fp = x ? k : 0; list[x].fn = k; ft[x] = fp; }",
    "the last value, that nobody uses": "void f(int x) { g = x; x && k(g); }",
    "one written, or a statement": "void f(int x) { if (x) { PUT(c, out); } else t[b] = 32; if (!(x & 8)) { if (l >= t[x]) PUT(x, out); } else v0(); k(3); }",
    "a switch, and then a value": "void f(int x) { switch (b) { case 0: h = 1; case 4: break; } PUT(x, out); x = g ? 5 : none(); h = x; }",
    "a chain of assignments": "void f(void) { l = m = 0; b = s[b] = 0; g = h = u = 5; out->left = g = 1; v = l = 0; }",
    "a register nobody uses": "int f(int x) { register int i; register int j; j = x; while (j--) v0(); return x; }",
    "a table and a shift": "void f(int x) { v = a[((int)v ^ b) & 255] ^ (v >> 8); l = a[x & 15] ^ l; }",
    "a product with what a register points to": "void f(struct S *q) { q++; g *= q->left; h = h * q->left; q->left *= g; }",
    "a switch that does nothing": "void f(int x) { if (x) { switch (g) { case 3: case 5: ; } } h = x; switch (h) { case 2: ; } }",
    "a loop that a switch ends in": """int f(void) { switch (g) { case 2: case 0: for (;;) { if (out->size <= 40) return 1; v0(); } }
return 1; }""",
}
PAIRS = {
    "a value among equal returns": "int f(int x, int i) { if (x == t[i]) return 1; g++; if (i) return 1; return x > 5; }",
    "a case that leaves": """void f(int x, int i) { if (x > g) { switch (i) { case 0: return; case 1: x += h; break; case 2: h = x; } x = k(x); }
h = x; }""",
    "calls to itself": "long f(long x, int i) { if (i < 2) return x; return f(x + 1L, i - 1) + f(l, i - 2); }",
    "a store where a value is read again": "int f(char *q, int x) { register int i; for (i = x; i > 3; i--) { q++; q[3] = *q | i; } return i; }",
    "a pointer it does not use": "int f(int i, int *q) { if (i) return f(i - 1, q); return g; }",
    "one of two addresses": "int *f(int i) { int *w; w = i ? t : t + 2; fill(w); return i > 3 ? w : t; }",
}
SPEED = {
    "a tree of compares": '''int f(int x) { switch (x + g) { case -9: return h; case 4: g = 1; break; case 60: h++; break; case 700: x = 2; case 5000: x++; break;
case 9000: return 3; default: g = x; } return x; }''',
    "a tree of unsigned ones": '''int f(int x) { switch (u) { case 2: v0(); break; case 90: g = x; break; case 300: h = 1; break; case 40000: g++; case 50000: x--; }
return x; }''',
    "loops in loops": '''int f(int x, int y) { int i, j; for (i = x; i < g; i++) { for (j = 0; j < y; j++) t[j] = i; h += y; } while (x--) { do g += j; while (--j); }
return i * j; }''',
    "a loop without a test": "int f(int x) { int i = x, n = 0; for (;;) { i += g; if (i > x) break; for (; n < i; n++) v0(); } return n; }",
    "a loop left in the middle": "int f(int x, int i) { while (x > g) { if (t[i] == x) break; if (h) { x--; continue; } while (s[i]) i++; } return i; }",
    "two arguments": "void f(int x) { two(x, 1); k(two(g, x)); done(); }",
    "stores and what is known": "int f(int x) { in->left = g; if (g > x) t[x] = g; out->left = h; h = g; list[x].left = h; return g + h; }",
    "one written, others kept": "void f(int x) { PUT(g, out); if (g == x) { PUT(x, in); h = g; } g = h; }",
    "read into another register": "int f(int *q, int x) { register int i = x; register int j; j = i; q[1] = j; g = j; q[i] = g; return j; }",
    "through what a pointer points to": "void f(int **w, int *q, char **e) { *q *= **w; (*w)++; *(*e)++ = *q; *q -= *q; }",
    "a comparison that is stored": "void f(int *q, int x) { q[1] = (q != 0); t[x] = l == m; g = !l; }",
    "a bit of a long": "int f(int x) { if ((a[x] & 1) != 0) return 0; if (a[x] & 256) h = x; return 1; }",
    "one of two values in the middle": "int f(long x, int i) { if (i) { h = 2; return x > 256 ? k(1) : u - 1; } return i ? 4 : g; }",
    "a frame of one struct": "int f(int x) { struct S z; more(&z); z.left += x; z.next = in; return full(x, &z) + z.left; }",
    "a pointer that a loop gives": "int f(struct S *z, int *q) { int i; for (i = g; i < *q; i++) more(z); return i; }",
    "a loop with nothing in it": "void f(int n, char *q) { while (--n) ; while (*q++) ; do ; while (k(n)); }",
    "one written, and a loop that writes": "void f(int x) { PUT(3, in); while (t[x]) { PUT(x, out); } h = 1; }",
    "what nobody comes to": """void f(int x) { if (x) { for (;;) { if (++g < 0) return; } if (h) x = 3; else if (g) h = 2; while (--h >= 0) v0(); } g = x; }""",
    "a step of an unsigned field": "void f(int x) { if (--out->flags >= 0) { PUT(x, in); h = out->flags; } g = 1; }",
    "a value nobody uses at the end": "void f(int x) { if (!x) return; x ? k(3) : (g = 1); }",
    "a tree, and what comes after": """int f(int x) { switch (h) { case 2: x = GET(in); break; case 6: u = 3; break; case 27: c = *in->at; break;
case 1: if (x != 256) b = 45; break; } return 0; }""",
    "a parameter it does not use": "int f(int x) { done(); return g; }",
    "nothing in the frame": "void f(void) { if (g) done(); else { PUT(h, out); v0(); } h = GET(in); }",
}
TOGETHER = {
    "two ?: with a value in common": "int f(int x, int y) { if (y) return x == 4 ? 2 : 0; return x == 4 ? 3 : 1; }",
    "three ?: that meet": "void f(int x) { if (x == 1) k(g ? 1 : 2); else if (x == 2) k(g ? 3 : 2); else k(g ? 4 : 2); }",
    "several that write": """void f(int x) { switch (x) { case 1: PUT('a', out); break; case 2: PUT(x, out); h = 1; break; case 7: PUT(g, in); break;
default: PUT('b', out); } done(); }""",
    "longs that leave": "void f(long x) { if (l < x) return; done(); if (l > x) return; v0(); if (v >= a[3]) return; done(); }",
    "a long or something else in a loop": "int f(long x, int i) { do { if (l > x || i) break; if (k(2)) v0(); else done(); } while (l <= x); return 0; }",
    "two longs in a loop": "int f(long x, int i) { do { if (l < x || l > 20L || i) break; if (k(2)) v0(); else done(); } while (k(i)); return 0; }",
    "a loop on a long in an if": "int f(long x, int i) { if (i) { do i = k(i); while (l <= x); } else v0(); return 0; }",
    "a char and a far jump": "int f(int x, int i) { i = x + 1; if (!*p) { PUT('-', out); h = g = 16; } g = t[i]; return i; }",
    "zeros, and a switch": """void f(int x) { switch (x) { case 3: g = 1; break; case 90: h = 2; break; case 700: v0(); break; case 5000: done(); }
two(0, 0); full(0, out); l = 0L; }""",
    "a sum in both arms": """int f(int x, int i) { int d; if (x) d = k(1); else d = t[2 - x] + *in->at; two(x ? k(3) : t[2 - x] + *in->at, 3);
return d + k(d); }""",
    "a store as an arm": "int f(int x) { if (x > 9) v0(); g ? (x = 1) : none(); x = x * 30; list[x].left = 0; return h; }",
    "one written and kept": "void f(int x) { while (x > 3) { PUT(x, out); x = x << 1; } x = k(x); PUT(x, in); h = x; }",
    "returns in all places": """int f(int x, int i) { while (i--) { if (x == g) return 1; if (t[i] == x) { h++; return 1; } if (!k(i)) return 0; }
if (x) { v0(); return 0; } return 1; }""",
    "a loop that starts with nothing": """void f(int x, char *q) { if (x > 3) { k(x); g++; } else { c = k(3); q++; } for (q = q; *q == ' '; q++) h = *q; while (*q) v0(); }""",
    "an arm that is not there": "void f(int x, int y) { if (x) { k(y); if (2 == 0) x--; else k(x + y); } else h = y; g = y; }",
    "the same in the first case": """int f(int x) { if (x) v0(); else { switch (k(2)) { case 4: v0(); break; case 10: g++; break; case 61: h = 2; break;
case 90: h = 4; break; } } return 0; }""",
    "returns of longs in a switch": """long f(int x) { switch (k(x)) { case 3: v0(); return l >> 3; case 20: done(); return l >> 4; case 1: k(2); return l >> 1;
case 6: return l; case 90: h = 3; } return 5L; }""",
}
WALK_NAMES = """extern char s1[], s2[], s3[]; extern char *p, tag[]; extern unsigned char kinds[]; extern int g, h, k; struct S { int st; char *win; struct
S *in; unsigned char b; }; extern void f0(void), f1(int), f2(char *, char *, int), f3(int, char *, char *); extern int t2(char *, char *);
"""
WALKS = {              # what is read before a loop is read again at its end, and some returns give a number
    "a read before a loop and at its end": "void a1(void){ register int c; for (c = *p; kinds[c + 1] & 2; c = *++p) ; }",
    "the same with a sum": """int a2(void){ register int c; register int n; n = 0; for (c = *p; kinds[c + 1] & 2; c = *++p) n = 10 * n + (c
- '0'); return n; }""",
    "the same with more tests": "void a3(void){ register int c; for (c = *p; (kinds[c + 1] & 14) || c == '_' || c == '.'; c = *++p) f1(c); }",
    "the same as two statements": "void a4(void){ int c; c = *p; while (kinds[c + 1] & 2) { f1(c); c = *++p; } }",
    "the same and a compare": "void a5(void){ register int c; for (c = *p; c != 5; c = *++p) f1(c); }",
    "the same and an index": "void a6(void){ register int c; for (c = *p; kinds[c] & 2; c = *++p) f1(c); }",
    "the same without a pointer": "void a7(void){ int i; for (i = g; kinds[i + 1] & 2; i = h) f1(i); }",
    "returns of a number and a call": """int b1(struct S *s, char *d, int n){ if (s == 0 || s->in == 0 || d == 0 || s->in->st != 42) return
-2; if (n < 3) return 0; f2(s->win, d, n); return 0; }""",
    "a call and then the end": "int b2(struct S *s, char *d, int n){ if (s == 0 || d == 0) return -2; if (n < 3) return 0; f2(s->win, d, n); }",
    "more returns and then the end": """int b3(int c){ if (kinds[c + 1] & 12) { if (t2(tag, s1) == 0 || t2(tag, s2) == 0) return 0; if
(t2(tag, s3) == 0) return 6; } f3(g, tag, p); }""",
    "returns inside an if and then the end": "int b4(int c){ if (c) { if (t2(tag, s1) == 0) return 0; if (t2(tag, s3) == 0) return 6; } f0(); }",
    "a call before the last return": "int b5(int c){ if (c == 1) return -2; if (c == 2) return 0; f0(); return 0; }",
    "a char in a register": "int f(char x) { register char c; for (c = *p; kinds[c + 1] & 6; c = *++p) f1(g); return c; }",
    "two loops, one after the other": """void f(void) { for (g = *p; kinds[g + 1] & 2; g = *++p) k++; g = *p; while (kinds[g] & 4) { f1(g);
g = *++p; } }""",
    "an empty arm before a loop": """void f(int x) { do { switch (x) { case 2: k++; break; case 7: f1(k); break; } for (h = x; h == 5; h =
x) x = g; } while (k); }""",
    "a loop after returns": "int f(int x) { if (x) { if (g) return 3; if (h) return 1; } for (k = x; k >= 2 && k <= 9; k = x) x = x + k; f0(); }",
}
CHAIN_NAMES = """extern char *p, tag[], *nm, *pre; extern int g, h, k, da, db, dc; extern void f0(void), f1(int); extern unsigned long sum(unsigned long,
char *, unsigned); struct Q { int st; unsigned long ad; unsigned bb; int bv; unsigned char *pb; unsigned pn; unsigned hh, sh, mk, *head,
*prev, wm; unsigned char *w; struct Q *in; };
"""
CHAINS = {
    "two switches on a read, one in a loop": """void a1(char *q){ register char *s; s = q; switch (*++s) { case 'd': da = 1; break; case
'l': db = 1; break; default: f0(); } for (;;) { switch (*++s) { case 0: return; case 'd': da = 1; break; case 'l': db = 1; break; default:
f0(); } } }""",
    "returns, and a loop with a value for two places": """int d1(struct Q *m, char *d, unsigned n){ struct Q *s; unsigned l = n; unsigned i;
unsigned hd = 0; if (m == 0 || m->in == 0 || d == 0 || m->in->st != 42) return -2; s = m->in; m->ad = sum(m->ad, d, n); if (l < 3) return 0;
for (i = 0; i <= l - 3; i++) { s->hh = ((s->hh << s->sh) ^ s->w[i + 2]) & s->mk; s->prev[i & s->wm] = hd = s->head[s->hh]; s->head[s->hh] =
i; } return 0; }""",
}
STRUCT_NAMES = STREAM_NAMES + """struct P { int x, y; }; struct T { int a[5]; char b; }; struct C { char c[3]; };
struct M { char *in; unsigned n; unsigned long tin; char *at; long tout; int st; long ck; int own[4]; };
extern struct P pg, pa[], *pq; extern struct T tg, ta[], *tp; extern struct C cg, cs[]; extern struct M sm, *pm;
extern struct P rp(int); extern struct T rt(int); extern void vt(struct P, int), vu(struct T), vc(int, struct C); extern int run(struct M *);
"""
STRUCTS = {
    "a struct copied": "void f(int i) { struct T z; z = tg; *tp = z; ta[i] = ta[i + 1]; cg = cs[i]; pa[i] = *pq; pg = pa[i]; }",
    "a struct passed": "void f(struct T x, int i) { vu(x); vu(ta[i]); vu(*tp); vc(i, cg); vt(pg, x.a[2]); vt(*pq, x.b); }",
    "a struct returned": "struct T f(int i) { if (i > 3) return rt(i); tg = rt(4); if (rt(5).b) pg = rp(3); return ta[i]; }",
    "members of a parameter": "int f(struct P x, struct T y) { y.a[x.x] = x.y; return y.a[1]; }",
    "two ints that are copied as one": "int f(struct P x, int i) { struct P z; z = x; z.y = i; pg = z; pg.x = i; return x.y; }",
    "a struct of which some members are used": """int f(int i) { int n; struct M z; unsigned c[17]; n = k(i); z.tin = v; z.st = n; if (run(&z)) n++;
c[i] += c[i - 1]; c[n]++; if (z.ck != v) return z.st; return n + i; }""",
}
BYTE_NAMES = STREAM_NAMES + """struct R { int k; unsigned char n[4]; char h; }; extern unsigned char uc, mm[], row[][4], *up, kb(unsigned char);
extern char *cp, line[][8]; extern struct R rs[], *rp; extern int ib[][8];
"""
SINGLE = {
    "rows of bytes": "int f(int i) { uc = row[i][g]; line[g][i] = c; line[i][3] = 5; return row[2][i] + line[i][h]; }",
    "a byte to a function": "int f(int i) { kb(i - 1); kb(up[i]); return kb(3) + kb(uc + 1); }",
    "the value of a step stored": "void f(char *s) { *cp = uc++; *s++ = uc--; *cp++ = c++; }",
    "the high word as a byte": "void f(int i) { mm[1] = (unsigned char)(v >> 16); uc = v >> 16; c = (char)(l >> 16); mm[i] = mm[i] + (v >> 16); }",
    "a switch of a byte": "int f(int i) { switch (*up) { case 1: g = 3; break; case 2: case 3: h = i; break; case 4: return 7; case 5: i++; break; case 60: i--; } return i; }",
    "a byte returned": "unsigned char f(int i) { if (g) return i ? uc : 3; if (h > 2) return c == 3; return i > 3 ? 11 : 10; }",
    "an index of bytes first": "void f(struct R *y, char a) { ib[c][g - 1] = y->k + a * 10; ib[uc][c - 2] = rs[uc].k + uc * 3; }",
    "an index before a sign": "int f(int i, int j) { g = -i - (t[i] - j); while (g >= 10) g = -j - (t[j] - g); return g; }",
    "a byte beside a long": "void f(int i) { v |= (unsigned long)uc << 8; l += c; v >>= uc; l -= mm[i]; if ((l = uc) != 0) h++; v ^= v >> mm[1]; }",
}
WORDS = {
    "an arm with a statement of nothing": "void f(int i) { if (i) g ? k(1) : (k(3), (void)0); else if (h) k(4); done(); }",
    "a word with no sign compared with a long": "int f(int i) { if ((unsigned long)u == *q) i++; if (i) v = u; return (unsigned long)u != v; }",
    "the high word, and then a return": "int f(int i) { i = (int)(l >> 16); g = i; return !in->flags; }",
    "the high word returned as a long": "long f(int i) { if (i) return in->size >> 16; return q[i]; }",
    "a long stored by a multiplied index": "void f(int i) { list[i].size = *q; list[g].size += v; }",
    "an arm with a ?: and then an if": "int f(int i) { if (i && g) ++in->left < 0 ? (unsigned char)(*in->at++ = '9') : full('9', in); else if (h) done(); return i; }",
    "a switch that starts with a jump": "int f(int i) { switch (g) { break; case 27: case 3: ; } switch (h) { return 2; case 0: if (i) done(); } return i; }",
    "two returns of a long": "long f(int i) { if (i == 2) { if (!h) { if (g) return kl(i); } return in->size / 10; } return kl(g); }",
    "a loop after a comparison": "void f(int i) { if (g < 255 || (unsigned long)u != v) { while (two(g, h) == 0) h++; } }",
    "a comparison and then nothing": "void f(int i) { while (*in->at++ != 'Z') { if (q[i] != l) continue; } if (u != v) {} }",
    "a ?: inside a ?:": "void f(int i) { h = k(i) ? in->left == 9 ? k(1) : g : 2; done(); }",
    "several shifts": "void f(int i) { v >>= 8; if (i) v <<= 3; else l >>= h; l >>= 5; v <<= g; *q >>= i; }",
    "a value for two places": "void f(struct S *y, int i) { y->left = in->left = i; y->size = h = i; }",
}
FAR_NAMES = '''struct E { char k; char n; struct E *lk; }; struct S { int *ha, *pv; char *o, *w; unsigned cn, sl, bb; int nb; struct E *e; int z; };
extern struct S *sp0; extern char *cp, *cq, buf[], s1[], s2[], *names[]; extern int g, h, t[], *gp, k(int); extern unsigned u, w, *up; extern long lg; extern unsigned long ul, *lp;
extern void v1(int), vs(char *), cpy(char *, char *, unsigned), (*hook)(int);
'''
HALVES = {                                      # the two words of a far pointer or of a long, apart
    "a pointer set and read at once": "char *f(char *p) { *(cp = p) = 0; return cp = cq; }",
    "a pointer set and indexed at once": "void f(struct S *s) { (cq = cp)[g] = 1; *(s->w = cp) = 2; }",
    "a member that is a pointer, by an index": "void f(struct S *s) { s->ha[s->sl] = s->cn; s->pv[g] = h = 3; s->o[s->cn] = s->o[s->cn + 1]; }",
    "a pointer twice as an argument": "void f(struct S *s) { unsigned n = s->cn; cpy(s->w, s->w + s->cn, s->cn); cpy(s->w + n, s->o, n); vs(s->w + s->sl); }",
    "a pointer difference as an int": "int f(struct S *s, char *p) { g = p - buf; u = cp - s->w; ul += (unsigned)(p - buf); v1(s->w - s->o); return (int)(s->o - cp); }",
    "a pointer difference as a long": "long f(struct S *s, struct S *r) { lg = s->w - r->w; ul += cp - buf; return cp - s->w; }",
    "a pointer difference that is compared": "int f(struct S *s, int i) { if (cp - buf < i) h = 1; while (s->w - s->o > g) h++; if (s->w - cp == i) return 1; return g; }",
    "a word against a long": "int f(unsigned long *n) { u = (unsigned)*n; if (u != *n) return 1; if (u < *n) u++; ul = u | *n; return 0; }",
    "strings in a ?:": "void f(int i) { vs(g ? s1 : s2); cpy(buf, i > 3 ? s1 : buf, 5); vs(k(i) ? s1 : h ? s2 : buf); cp = i ? s1 : s2; }",
    "a null in a ?:": "void f(struct S *s, int i) { hook = i ? v1 : 0; s->w = g ? cp : 0; vs(i ? s1 : 0); }",
    "a long of two words": "unsigned long f(unsigned a, unsigned b) { ul = ((unsigned long)u << 16) | w; *lp = ((unsigned long)a << 16) | (b + 3); return ((unsigned long)(a + 1) << 16) | b; }",
    "a long of two words of an array": "void f(unsigned *p, int i) { ul = ((unsigned long)p[0] << 16) | p[1]; *lp = ((unsigned long)p[i + 1] << 16) | p[i]; if ((((unsigned long)u << 16) | w) > ul) h++; }",
    "two words that wait, and no long": "int f(int x, int y) { return (t[y] | k(3)) ^ (t[x] ^ y / *gp); }",
    "a variable in DX that nobody reads, and no long": "int f(int y) { int i; unsigned char b; i = u; b = i; buf[0] = y; i--; h = 0; y ^= (b >> 3); return u + sp0->nb; }",
    "a long of two bytes": "void f(unsigned char *a) { unsigned long n; n = (unsigned long)a[g] | ((unsigned long)a[1] << 8); ul = n; }",
}


def main():
    failed, runs, library = [], [], states.Stages()
    texts = {**{name: NAMES + text for name, text in SOURCES.items()}, **undotest.SOURCES}
    every = [(name, text, options) for options in (["-ms"], ["-ms", "-O"]) for name, text in texts.items()]
    every += [(name, NAMES + text, ["-ml"]) for name, text in {**SOURCES, **FAR}.items()]
    every += [(name, LONG_NAMES + text, options.split()) for options in ("-ms", "-ml", "-ms -O", "-ml -O", "-mm", "-mc -O")
              for name, text in {**LONGS, **PAIRS}.items()]
    every += [(name, LONG_NAMES + text, options.split()) for options in ("-ms", "-ml", "-ms -O") for name, text in SWITCHES.items()]
    every += [(name, NAMES + text, options.split()) for options in ("-ml -O", "-mc") for name, text in FAR.items()]
    every += [(name, NAMES + text, options.split()) for options in ("-ms -N", "-ml -O -N") for name, text in CHECKED.items()]
    every += [(name, STREAM_NAMES + text, options.split()) for options in ("-ms", "-ms -O") for name, text in STREAMS.items()]
    every += [(name, STREAM_NAMES + text, options.split()) for name, text in SPEED.items()
              for options in ("-ms -G", "-ms -G -O -Z", "-mc -G -O -N -Z", "-ml -G -O", "-ms -G -O -k-")]
    every += [(name, STREAM_NAMES + text, options.split()) for name, text in STREAMS.items() for options in ("-mc -G -O -N -Z", "-ms -O -Z")]
    every += [(name, LONG_NAMES + text, ["-ms", "-G", "-O"]) for name, text in SWITCHES.items()]
    every += [(name, text, ["-ms", "-O"]) for name, text in {**undotest.LOADS, **undotest.TAILS}.items()]
    every += [(name, STREAM_NAMES + text, options.split()) for options in ("-ms -O", "-ml -O", "-mc -G -O -N -Z") for name, text in TOGETHER.items()]
    every += [(name, names + text, options.split()) for options in ("-ms", "-ms -O", "-ml", "-mc -G -O -N -Z")
              for names, sources in ((STRUCT_NAMES, STRUCTS), (BYTE_NAMES, SINGLE), (STREAM_NAMES, WORDS)) for name, text in sources.items()]
    every += [(name, WALK_NAMES + text, options.split()) for options in ("-ms -O", "-ms -G -O -Z", "-ml -O") for name, text in WALKS.items()]
    every += [(name, FAR_NAMES + text, options.split()) for options in ("-ml", "-ml -O", "-ms -O", "-mc -O") for name, text in HALVES.items()]
    every += [(name, CHAIN_NAMES + text, ["-ms", "-O"]) for name, text in CHAINS.items()]
    every += [(name, undotest.REAL_NAMES + text, options.split()) for options in ("-ms", "-ms -O", "-mc -O", "-ml -O -f87", "-ms -O -f287")
              for name, text in undotest.REALS.items()]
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
