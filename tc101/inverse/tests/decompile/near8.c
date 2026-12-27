/* opts: -ms -G -O -Z */
/* Words and longs one bit at a time, sums kept in an expression, a value chosen by a test, zeros
   in a chain, structs and arrays in the frame, tests that share their ends. */
struct lamp { int row, col, lit; };
struct tape { char *at; int left; long done; char *mark; struct tape *next; int kind; long sum; };
struct page { unsigned wide, hash, mask; unsigned char *cells; };
struct note { char *text; int pitch; };
struct belt { int stage, from, to; };
struct coin { int face; long a, b, c; };
struct shelf { int a; unsigned bits; int used; char *out; int n; };
extern struct { unsigned code, len; } codes[];
extern long tide;
extern unsigned long wave, *waves;
extern unsigned pool, seed, *left_arm, *right_arm, cups[], links[];
extern int count, spare, moves, *flags;
extern char *word, *tail, letter, *names[], line[];
extern unsigned char ring[], raw[];
extern int more(void), ask(int), same(char *, char *), show(char *), widest(char *);
extern int fill(int, struct tape *), start(struct tape *, char *, int), pull(struct tape *, int);
extern int feed(struct belt *, int), take(int, int *);
extern void put(char *, int), drop(int), all(struct note *), many(char **, int);
extern int print(struct tape *, char *, long);

void twice(void) { tide <<= 1; }
unsigned long halved(unsigned long x) { return x >> 1; }
void bits(long *p) { tide >>= 1; wave >>= 1; *p <<= 1; p[1] >>= 1; }
void one_name(int n) { char *p[1] = { "OAK" }; put(p[0], n); }
void three_names(int n)
{
    char *p[3] = { "ASH", "ELM", 0 };
    put(p[n], n);
    put(p[1], n);
    many(p, 3);
}
void one_note(int n) { struct note a = { "LOW", 3 }; put(a.text, a.pitch + n); all(&a); }
void maybe(int e) { if (e) put(spare ? word : (char *)0, 0); put(spare ? word : (char *)0, e); }
void apart(void) { count = word - tail - 1; }
void zeros(struct coin *p) { p->a = p->b = 0; p->c = 0; tide = wave = 0L; }
void low_byte(void) { *word = (char)pool; pool >>= 8; }
unsigned add_up(char *p, register unsigned n)
{
    unsigned s = 0;
    do {
        s += *p++;
    } while (--n);
    return s;
}
void truths(unsigned a, unsigned b)
{
    letter = (char)(a >= b ? 1 : 0);
    count = a < b ? 1 : 0;
    count = a >= b ? 0 : 1;
}
int descend(int j)
{
    unsigned m = 64;
    do {
        if (pool & m)
            j = right_arm[j];
        else
            j = left_arm[j];
        m >>= 1;
    } while (j >= 11);
    return j;
}
int longer(unsigned n) { unsigned a = n; if ((unsigned long)a != *waves) return -7; return 0; }
int reel(char *d, int len)
{
    struct tape s;
    int e;
    s.next = 0;
    s.mark = 0;
    e = start(&s, "reel", sizeof(struct tape));
    if (e)
        return e;
    s.at = line;
    while (s.sum != len && s.done < 50) {
        s.left = s.kind = 1;
        e = pull(&s, 0);
    }
    return e;
}
void either_way(struct tape *p) { ++p->left >= 0 ? fill('+', p) : (*p->at++ = '+'); }
void signs(long r, struct tape *s)
{
    if (r < 0) {
        ++s->left < 0 ? (unsigned char)(*s->at++ = '~') : fill('~', s);
        r = -r;
    } else
        ++s->left < 0 ? (unsigned char)(*s->at++ = '.') : fill('.', s);
    print(s, "<%ld>", r / 7L);
}
int pieces(int n)
{
    int i, tl, td, k;
    if ((i = take(n, &tl)) != 0) {
        if (i == 1)
            drop(tl);
        return i;
    }
    k = n;
    while (k < 6) {
        if (ask(k))
            return 1;
        k++;
    }
    if ((i = take(k, &td)) != 0) {
        if (i == 1) {
            show("half");
            drop(td);
        }
        drop(tl);
        return i;
    }
    drop(tl);
    drop(td);
    return 0;
}
int stages(struct belt *s, int r)
{
    int k = s->from;
    while (1)
        switch (s->stage) {
        case 0:
            s->to = more();
            s->stage = 1;
        case 1:
            if (more()) {
                s->stage = 2;
                break;
            }
            s->stage = 5;
            r = -6;
            s->from = k;
            return feed(s, r);
        case 2:
            while (k < 4) {
                if (more())
                    r = 0;
                else {
                    s->from = k;
                    return feed(s, r);
                }
                k++;
            }
            s->stage = 0;
            break;
        case 5:
            r = -6;
            s->from = k;
            return feed(s, r);
        default:
            r = -9;
            s->from = k;
            return feed(s, r);
        }
}
int mixed(void)
{
    if ((((~wave) >> 16) & 0xffff) != (wave & 0xffff))
        spare = 4;
    return (unsigned)wave & 0xffff;
}
void spend(struct belt *s, int t)
{
    if ((s->from -= t) != 0)
        return;
    s->stage = s->to ? 5 : 0;
    more();
}
void spin(void) { seed = (seed << 3 ^ ring[pool + 4 - 1]) & 0xfff; }
void pack(int n)
{
    while (n > count) {
        pool |= seed << (n -= count);
        seed = more();
        count = 8;
    }
    pool |= seed >> (count -= n);
}
void powers(int n) { unsigned c = cups[n]; pool = 1U << (c - 1); pool += 1 << c - 1; }
int alike(struct lamp *a, struct lamp *b)
{
    return a->col == b->col && a->row == b->row && a->lit == b->lit;
}
int cover(struct page *s, unsigned char *d, unsigned len)
{
    unsigned n;
    unsigned k = len;
    if (k < 5)
        return 0;
    if (k > s->wide - 20) {
        k = s->wide - 20;
        d += len - k;
    }
    s->hash = s->cells[0] + *d;
    for (n = 0; n <= k - 5; n++)
        s->hash = (s->hash << 2 ^ s->cells[n + 4]) & s->mask;
    return k;
}
char *ending(char *n)
{
    int l, k;
    char **p = names;
    char s[6];
    if (!same(names[0], "zz"))
        p++;
    l = widest(n);
    k = widest(s);
    do {
        int x = widest(*p);
        if (k > x && s[k - x - 1] != ':' && !same(s + k - x, *p))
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
int magic(int in)
{
    unsigned char *h = raw + pool;
    pool += 6 + (unsigned)(h[8] | h[9] << 8);
    if (pool > in || ((unsigned long)((unsigned)h[0] | (unsigned)h[1] << 8) |
                      (unsigned long)((unsigned)h[2] | (unsigned)h[3] << 8) << 16) != 0x1a2b3c4dL)
        return 1;
    return 0;
}
void shift_out(struct shelf *s, int *w)
{
    int c, d;
    unsigned k = 0;
    do {
        d = *w++;
        c = w[k++];
        if (d == 0) {
            int l = codes[c].len;
            if (s->used > 16 - l) {
                int x = codes[c].code;
                s->bits |= (x << s->used);
                s->out[s->n++] = s->bits & 0xff;
                s->bits = (unsigned)x >> (16 - s->used);
                s->used += l - 16;
            } else {
                s->bits |= codes[c].code << s->used;
                s->used += l;
            }
        } else {
            s->bits |= d << s->used;
            s->used += 5;
        }
    } while (k < 9);
}
