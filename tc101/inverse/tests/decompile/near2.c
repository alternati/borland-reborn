/* opts: -mm -G -O -Z -p */
/* More of near data: tables of structs, far memory, states, bit sets, long and unsigned. */
typedef unsigned char byte;
typedef unsigned int word;
struct seg { word base; word size; byte far *mem; struct seg *next; int refs; };
struct job { char name[9]; byte state; int prio; long due; void (*run)(int); };
struct opt { char letter; int *where; int value; };
struct node { byte op; byte flag; struct node *left, *right; long value; };
extern struct seg *segs, *last_seg;
extern struct job jobs[], *now;
extern struct opt opts[];
extern struct node *root;
extern byte charmap[], bitmap[];
extern int njobs, errors, level, column, tokens;
extern word limit, used;
extern long ticks;
extern char *names[], path[], *out;
extern struct seg *new_seg(word), *grow(struct seg *, word);
extern void put_word(word), put_byte(byte), warn(int, char *), quit(int), idle(void);
extern int read_byte(void), same(char *, char *);
extern word far *screen;
extern int (*hooks[])(int, char *);
static word pending, count;
static char quoted;

void reserve(word n)
{
    struct seg *s;
    if (used + n > limit) {
        s = new_seg(n);
        s->next = segs;
        segs = s;
        used = 0;
    }
    used += n;
}
byte far *place(struct seg *s, word at) { if (at >= s->size) return 0; return s->mem + at; }
int find_job(char *name)
{
    int i;
    for (i = 0; i < njobs; i++)
        if (same(jobs[i].name, name))
            return i;
    return -1;
}
void start(int i, int arg)
{
    now = &jobs[i];
    now->state = 2;
    now->due = ticks + 18;
    now->run(arg);
}
void run_due(void)
{
    struct job *j;
    for (j = jobs; j < jobs + njobs; j++) {
        if (j->state == 0)
            continue;
        if (j->due <= ticks && j->prio > level) {
            j->state = 0;
            (*j->run)(j - jobs);
        }
    }
}
int option(char *s)
{
    struct opt *o;
    char c;
    c = *s++;
    for (o = opts; o->letter; o++)
        if (o->letter == c) {
            if (*s == '-')
                *o->where = 0;
            else
                *o->where = o->value;
            return 1;
        }
    warn(3, s);
    return 0;
}
void set_bit(word n) { bitmap[n >> 3] |= 1 << (n & 7); }
int has_bit(word n) { return (bitmap[n >> 3] & (1 << (n & 7))) != 0; }
long eval(struct node *n)
{
    long a, b;
    if (n->flag & 1)
        return n->value;
    a = eval(n->left);
    if (n->op == 7)
        return -a;
    b = eval(n->right);
    switch (n->op) {
    case 1: return a + b;
    case 2: return a - b;
    case 3: return a * b;
    case 4:
        if (b == 0) {
            warn(9, names[n->op]);
            return 0;
        }
        return a / b;
    case 5: return a & b;
    case 6: return a << (int)b;
    }
    return 0;
}
int read_string(void)
{
    register int c;
    register char *p;
    p = path;
    quoted = 0;
    while ((c = read_byte()) != -1) {
        if (c == '"') {
            quoted = !quoted;
            continue;
        }
        if (c == '\n' || (c == ' ' && !quoted))
            break;
        if (p < path + 79)
            *p++ = c;
    }
    *p = '\0';
    return p - path;
}
void flush(void)
{
    if (count == 0)
        return;
    put_byte(count);
    put_word(pending);
    pending = count = 0;
}
void cell(int x, int y, char c, byte color) { screen[y * 80 + x] = color << 8 | (byte)c; }
int hook(int n, char *s) { if (n < 0 || n >= 4 || hooks[n] == 0) return -1; return (*hooks[n])(n, s); }
void upper(char *s) { for (; *s; s++) if (*s >= 'a' && *s <= 'z') *s -= 32; }
void release(struct seg *s)
{
    if (--s->refs == 0) {
        if (last_seg == s)
            last_seg = 0;
        s->next = 0;
    }
}
word checksum(byte *p, word n)
{
    word sum;
    for (sum = 0; n > 0; n--, p++) {
        sum ^= *p;
        sum = sum << 1 | sum >> 15;
    }
    return sum;
}
int hex(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    c |= 0x20;
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}
void wait_until(long t) { while (ticks < t) idle(); errors = 0; }
int compare(byte *a, byte *b, int n)
{
    while (n-- > 0) {
        if (*a != *b)
            return *a - *b;
        a++;
        b++;
    }
    return 0;
}
void leave(int code)
{
    struct seg *s;
    int n;
    for (n = 0, s = segs; s; s = s->next)
        n += s->refs;
    if (n) warn(1, "still in use");
    if (code || errors > 10) quit(errors ? 2 : code);
    column = level = 0;
}
