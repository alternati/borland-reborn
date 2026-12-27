/* opts: -mm -G- -O -Z -p -Y -a */
/* values used where they are made, tails shared by two statements, longs a half at a time */
/* two values of comparisons in one shared tail, the second before the first is read: */
/* near: compared */
#define MK_FP(seg, off) ((void _seg *)(seg) + (void near *)(off))
struct leaf { unsigned char tag, mark; int up, next, size; char text[1]; };
#define LEAF(p) ((struct leaf far *)MK_FP(leaf_seg, p))

extern unsigned leaf_seg, first_leaf, heads[], seed;
extern unsigned char traits[], quiet;
extern int row, last_seen, errors;
extern long place, start, spots[];
extern char far *found;
extern int part(int), step(void);
extern void complain(int), show(char far *, int);
extern int cdecl print(int, int);

int skip_marked(char *s)
{
    int n = 0;

    while (traits[*++s] & 2)
        n++;
    return n + *s;
}

int skip_text(char *s)
{
    int n = 0;

    while (*++s)
        n++;
    return n;
}

int digit(int c)
{
    if ((c |= 32) >= 97 && c <= 102)
        c -= 87;
    return c;
}

int all_digits(char *s, int base)
{
    int v = 0, d;

    if (s[0] == '0' && (s[1] | 0x20) == 'x') {
        base = 16;
        s += 2;
    }
    while (traits[*s] & 3) {
        d = *s >= 'a' ? *s - 'a' + 10 : *s >= 'A' ? *s - 'A' + 10 : *s - '0';
        if (d >= base)
            break;
        v = v * base + d;
        s++;
    }
    return *s ? -1 : v;
}

void text_of(int p)
{
    found = LEAF(p)->text;
}

void text_at(int p)
{
    found = MK_FP(leaf_seg, p + 8);
}

void show_leaf(int p)
{
    show(LEAF(p)->text, 1);
}

void round_up(unsigned n)
{
    place = place + n - 1 & ~(long)(n - 1);
}

long grown(long v, int n)
{
    while (n--)
        v *= 10;
    return v;
}

long joined(int a, int b)
{
    return ((long)a << 16) + (unsigned)b;
}

unsigned chance(unsigned n)
{
    seed = seed * 257 + 11;
    return (unsigned)((unsigned long)seed * n >> 16);
}

void no_spot(void)
{
    spots[row] = -1L;
}

long compared(long a, long b, int how)
{
    switch (how) {
    case 1:
        a = a < b;
        break;
    case 2:
        a = a == b;
        break;
    default:
        return b;
    }
    start = a;
    return a;
}

int product(void)
{
    int left, op;

    left = part(3);
    while (last_seen == '*' || last_seen == '/' || last_seen == '%') {
        op = last_seen;
        step();
        switch (op) {
        case '*':
            left *= part(3);
            break;
        case '/':
            op = part(3);
            if (!op) {
                complain(7);
                break;
            }
            left /= op;
            break;
        default:
            left %= part(3);
        }
    }
    return left;
}

void cdecl tell(int level, int what, int more)
{
    int *p;
    int v;

    if (level >= 100 || !quiet) {
        p = &more;
        v = *p++;
        print(what, v);
        errors++;
    }
}
