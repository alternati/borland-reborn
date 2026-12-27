/* opts: -ml -G -O -N */
/* forstep.c with far pointers and -G.  Of no program. */
extern int lamp(int);
extern int sum, low, *shelf[]; extern char *words[];

void n1(int w) { int *q; int v; q = shelf[w]; for (v = *q; v < 50; v = *++q) low += v; }
int n2(int w) { int *q; int v; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    for (v = *q; v; v = *--q) sum -= v;
    return s - t; }
int n3(int w) { char *p; int c; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    p = words[w];
    for (c = *p; c != 32; c = *++p) low += c;
    return s - t; }
int two(int w) { int *q; int v; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    for (v = *q; v; q--, v = *q) sum -= v;
    return s - t; }
