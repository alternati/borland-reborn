/* opts: -mc -O */
/* In far data: pointers of four bytes stepped, compared and subtracted, longs of two halves
   worked out apart, zeros through a far pointer, ends of tests that are shared. */
struct pipe { char *in; int n; long t; char *msg; struct tank { int k; long l; int w; } *tank; };
struct tool { int a; char *why; void (*undo)(void *, void *); void *with; };
struct text { int a; char *write, *end; };
struct desk { int m; long (*sum)(long, char *, unsigned); long c; };
struct seat { int a; long ad; };
struct pair { char *old, *new; };
extern char *word, *tail, *names[], *get(unsigned long);
extern int spare, count, rows, tell(char *, char *), hold(int), go(char *), clean(struct tank *);
extern unsigned long tide;
extern unsigned pool, *slots, order[], low, high;
extern struct pair pairs[];
extern void put(char *, int);
extern void *calloc(unsigned, unsigned);
extern int more(void);
extern unsigned char ring[];

void twice(void) { tide <<= 1; }
unsigned long halved(unsigned long x) { return x >> 1; }
void maybe(int e) { if (e) put(spare ? word : (char *)0, 0); put(spare ? word : (char *)0, e); }
void apart(void) { count = word - tail - 1; }
int listing(void)
{
    char **p = names;
    tell("top", "of");
    while (*p)
        tell("<%s>", *p++);
    return 0;
}
int emptied(struct pipe *p)
{
    if (p == 0 || p->tank == 0)
        return -4;
    p->t = p->tank->l = 0;
    p->msg = 0;
    p->tank->k = p->tank->w ? 5 : 0;
    clean(p->tank);
    return 0;
}
void summed(struct desk *s, struct seat *z, long *c)
{
    if (c != 0)
        *c = s->c;
    s->m = 0;
    if (s->sum != 0)
        z->ad = s->c = (*s->sum)(0L, (char *)0, 0);
}
int blames(int a, struct tool *z)
{
    int r;
    char *v;
    if ((v = (char *)hold(3)) == 0)
        return -8;
    r = hold(a);
    if (r != 0 || a == 6) {
        if (r == -2)
            z->why = "first";
        else if (r != -8) {
            z->why = "second";
            r = -2;
        }
        (*z->undo)(z->with, v);
        return r;
    }
    (*z->undo)(z->with, v);
    return 0;
}
void wrapped(struct text *s, char *q, unsigned d)
{
    char *f;
    f = q - d;
    while (f < s->write)
        f += s->end - s->write;
    go(f);
}
void grown(int *ac, char ***av, char *e)
{
    int n = 0;
    char **nv;
    *ac += n;
    nv = (char **)calloc(*ac + 1, sizeof(char *));
    nv[0] = e;
    *av = nv;
}
int slotted(unsigned k)
{
    while (low < 3 + (high >> 9)) {
        while (k < 2) {
            if (more())
                k += 7;
            else
                return 1;
        }
        slots[order[low++]] = k & 3;
        k -= 2;
    }
    while (low < 13)
        slots[order[low++]] = 0;
    return more();
}
void joined(unsigned char *b, unsigned long n)
{
    if (tide != ((unsigned long)((unsigned)b[0] | (unsigned)b[1] << 8) |
                 (unsigned long)((unsigned)b[2] | (unsigned)b[3] << 8) << 16))
        spare = 1;
    tide = (unsigned long)((unsigned)b[4] | (unsigned)b[5] << 8) |
           (unsigned long)((unsigned)b[6] | (unsigned)b[7] << 8) << 16;
    if (tide != n)
        go("bad");
}
char *kept(char *q, unsigned i, unsigned z)
{
    char *b = q;
    unsigned long bs = (unsigned long)i * z;
    if (bs < 30000L) {
        b = get(bs);
        if (*(unsigned *)&b != 0)
            return b;
    } else
        b = get(bs + 8L);
    if (b == 0 || rows >= 5)
        return 0;
    pairs[rows].old = b;
    pairs[rows++].new = b;
    return b;
}
void halves(char **v)
{
    char **a = &v[spare - 1];
    char *t;
    while (a < &v[count]) {
        t = *a;
        *a = *names;
        *names = t;
        a--;
    }
}
char *ending(char *n, int l)
{
    char **p = names;
    char s[8];
    int k = go(s);
    do {
        int x = go(*p);
        if (k > x && !tell(s + k - x, *p))
            return n + l - x;
    } while (*++p != 0);
    return 0;
}
int run_of(unsigned h)
{
    register unsigned char *s = ring + h, *m;
    unsigned char *e = ring + h + 40;
    m = ring + pool;
    do {
    } while (*(unsigned *)(s += 2) == *(unsigned *)(m += 2) &&
             *(unsigned *)(s += 2) == *(unsigned *)(m += 2) && s < e);
    if (*s == *m)
        s++;
    return 39 - (int)(e - s);
}
