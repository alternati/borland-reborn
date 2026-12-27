/* opts: -ms -O -Z */
/* What TCC does at once: a step inside an expression; an array read at one of its ends; the
   ways a test and a jump stand before a loop; a case with nothing left of it. */
/* text sums: = loc_ */
/* text upper: return; */
/* text early: ? 0 : 1; */
/* text gone: (void)0; */
/* text count_down: while (left--) */
struct ls { int a, e; };
extern int f(int), h(char *), d[], v; extern unsigned u; extern long left;
void sums(int *b, int n)
{
    int c[17], x[16], i, j, *p, *xp;

    i = n;
    do {
        c[*b++]++;
    } while (--i);
    x[1] = j = 0; p = c + 1; xp = x + 2; i = n;
    while (--i)
        *xp++ = (j += *p++);
    b -= n; i = 0;
    do {
        if ((j = *b++) != 0) x[j]++;
    } while (++i < n);
    x[0] = i = 0;
    f(x[n]); f(i); f(c[i]);
}
void letters(void) { char l[80]; if (l[0] == '-') f(1); h(l); h(l + 1); f(l[f(3)]); }
void shifted(int n)
{
    int c[17], s[18], i;

    for (i = 1; i <= 16; i++) c[i] = 0;
    for (i = 0; i < n; i++) c[f(i)]++;
    s[1] = 0;
    for (i = 1; i <= 16; i++) s[i + 1] = s[i] + (c[i] << (16 - i));
    if (s[17]) f(1);
}
void upper(char *s) { if (s == 0) return; while (*s) { *s += 1; s++; } }
int either(char *s, int n)
{
    for (;;) {
        if (n == 5) { while (*s) s++; } else break;
        n = *s++;
    }
    *s = n;
    return 0;
}
void early(struct ls *p)
{
    int n; unsigned l;

    for (l = 0; l < 2; l++) {
        n = f(1);
        if (n != d[l]) { if (l) p->a++; if (n != -1) p->a--; p->e = p->a ? 0 : 1; return; }
    }
    n = f(2);
    if (n != 8) { p->e = -3; return; }
    f(n); p->e = p->a ? -3 : 0;
}
int gone(int n)
{
    switch (n) { case 1: (void)0; break; case 2: return 5; case 3: return 6; }
    return 0;
}
int merged(int n)
{
    switch (n) { case 12: return 0; case 13: return 24; case 15: return 16; case 14: return 8; }
    return 8;
}
void count_down(void) { while (left--) f(1); }
void mixed(int *s) { *s -= u & 7; *s |= u + 1; }
int store_last(int *p, int n)
{
    if (!n) return 0;
    if (n == 2) return f(3);
    p[1] = p[2]; p[3] = ++v; p[4] = 0;
}
int last(int *q, int n)
{
    int i = 0;

    if (n == 0) { *q = 0; return 0; }
    do {
        if (n & 1) return -3;
        i = n;
        do { if (i == 5) return -3; } while (i = f(i));
    } while (n--);
    return f(0) ? -5 : 0;
}
