/* opts: -ms -G -O */
/* The forms written once a function is exact, where they give the same bytes: longs joined from
   their halves, letters, counts, whole longs given to a function of a varying number of words. */
/* text halves: arg_4 & 0xFFFF */
/* text halves: >> 16 */
/* text blanks: == ' ' */
/* text blanks: = '\n' */
/* text upper: >= 'a' */
/* text key: case 'q': */
/* text kinds: case 65: */
/* text level: > 65 */
/* text report: printf("%9lu %9lu ", total_in, total_out) */
/* text both: two(int, char *) */
/* text whole: int whole(int arg_4, int *arg_6) */
/* text send: put(arg_4, arg_6, arg_8) */
/* text bits: & 0xFF */
/* text shift: << arg_ */
/* text flag: 0x10 */
extern unsigned long wide;
extern unsigned char kept[];
extern unsigned tray;
extern int amount, key_of(char *), one(char *), len(char *), printf(char *, ...), next(int *);
extern long total_in, total_out, a, b;
extern int put(int, char *, int);
extern void use(int), used(unsigned long), two(int, char *);

void halves(unsigned long x)
{
    unsigned long s = x & 0xffff, t = (x >> 16) & 0xffff;
    used((t << 16) | s);
}

void blanks(char *p)
{
    while (*p == ' ')
        p++;
    if (*p == '.' || *p == '\\')
        *p = '\n';
}

void upper(char c)
{
    if (c >= 'a' && c <= 'z')
        c = c - 'a' + 'A';
    use(c);
}

void key(char c)
{
    switch (c) {
    case 'q': use(1); break;
    case 'r': use(2); break;
    case 'x': use(4); break;
    case '?': use(3);
    }
}

void kinds(int k)
{
    switch (k) {
    case 65: use(1); break;
    case 66: use(2); break;
    case 70: use(4); break;
    case 90: use(3);
    }
}

void level(int n) { if (n > 65) use(n + 97); }

void report(int k)
{
    if (k) {
        printf("%9lu %9lu ", total_in, total_out);
        return;
    }
    printf("%s", "x");
    total_in += a;
    total_out += b;
    printf("%9ld %9ld ", a, b);
    printf("%d", k);
}

void both(int n, char *s) { two(n, s); if (*s == 0) two(n + 1, s); }

int whole(int n, int *p)
{
    while (next(&n) > 0)
        n -= p[n];
    return n;
}

void send(int to, char *from, int n)
{
    int done;
    while ((done = put(to, from, n)) != n) {
        if (done == -1)
            use(0);
        n -= done;
        from += done;
    }
}

void bits(int v)
{
    kept[amount++] = (unsigned char)(tray & 0xff);
    kept[amount++] = (unsigned char)(tray >> 8);
    tray = v;
}

void shift(unsigned long w, int k)
{
    w >>= k;
    w |= (unsigned long)kept[amount] << k;
    wide = w;
}

void flag(void) { if (tray & 16) use(1); }
