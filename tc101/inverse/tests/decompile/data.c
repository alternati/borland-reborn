/* opts: -mc -G -O -Z */
/* Types, places and operators. */
struct point { int x, y; };
struct item { struct item *next; char kind; unsigned size; long pos; struct point at[4]; };
struct modes { char id; unsigned on : 1, level : 3, spare : 4; };
extern int g, table[], *near_p;
extern unsigned u;
extern long total;
extern unsigned long big;
extern char c, name[], *text;
extern unsigned char b;
extern struct item *head, pool[];
extern struct point at0;
extern struct modes *mode;
extern void act(int), show(char *), put(long), byte(char);
static int hits;

long sum(long a, long d) { return a + d * 3; }
void longs(int a) { total += a; total -= 70000; big >>= 2; if (total > 5) total = -total; }
int div_mod(int a, int d) { return a / d + a % 10; }
unsigned bits(unsigned a, int n) { return (a >> n | a << 3) & 0x7f0 ^ u; }
void assign(int a) { g = ~a; g += a; g *= 5; u /= 3; g <<= 2; b |= 4; c -= 3; }
int walk_list(int kind)
{
    struct item *p;
    int n;
    n = 0;
    for (p = head; p != 0; p = p->next)
        if (p->kind == kind)
            n += p->size;
    return n;
}
void fill(struct item *p, int i) { p->size = 3; p->at[i].y = g; p->at[2].x = i; p->pos = total; }
int index(int i, int j) { return table[i] + table[j + 1] + name[i]; }
void locals(int a)
{
    char buf[20];
    int k;
    long l;
    k = a * 2;
    l = k;
    buf[k] = 0;
    buf[3] = 'x';
    show(buf);
    put(l);
}
void strings(void) { show("hello"); text = "a\"b\\c\n"; show(text + 3); }
void chars(char a, unsigned char d) { if (a < 0) c = a; if (d > 9) b = d + 1; byte(b); }
void counted(void) { hits++; if (++hits == 4) hits = 0; act(hits--); }
void through(void (*fn)(int), int a) { if (fn) (*fn)(a); }
void structs(int i) { at0 = pool[i].at[1]; pool[2] = pool[i]; }
int fields(int n) { mode->on = 1; mode->level = 5; mode->spare = n; return mode->on ? mode->level : 0; }
