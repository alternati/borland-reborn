/* opts: -mm -G -O -Z -p -Y */
/* Near data, far code, Pascal calls. */
struct sym { struct sym *link; int flags; char kind, len; union { int val; char *str; } v; };
struct tab { int count; struct sym *slot[16]; };
extern struct tab names;
extern struct sym *cur, *free_list;
extern char buf[], *bufp, *bufend;
extern int depth, line;
extern unsigned hash;
extern long where;
extern char far *image;
extern unsigned char kinds[];
extern int fetch(void);
extern struct sym *make(int size, char *s);
extern void cdecl say(char *fmt, ...);
extern void put(int c), store(char far *p, int n), fail(int code);
static int busy;

static int slot_of(char *s)
{
    unsigned h;
    h = 0;
    while (*s)
        h = h * 5 + *s++;
    return h & 15;
}
struct sym *find(char *s, int kind)
{
    struct sym *p;
    for (p = names.slot[slot_of(s)]; p; p = p->link)
        if (p->kind == kind && p->v.str == s)
            return p;
    return 0;
}
struct sym *add(char *s, int kind)
{
    register struct sym *p;
    if ((p = free_list) != 0)
        free_list = p->link;
    else
        p = make(sizeof(struct sym), s);
    p->kind = kind;
    p->flags = 0;
    p->v.str = s;
    names.count++;
    return p;
}
int get(void)
{
    if (bufp == bufend)
        return fetch();
    return *bufp++;
}
void number(int n)
{
    char tmp[8];
    int i;
    i = 0;
    do {
        tmp[i++] = n % 10 + '0';
        n /= 10;
    } while (n);
    while (i > 0)
        put(tmp[--i]);
}
void emit(char *s, int n)
{
    if (depth > 3 && n > line)
        fail(12);
    say("%s:%d\n", s, n);
    store(s, n);
    store(image + n, 2);
}
int skip(int c)
{
    while (c == ' ' || c == '\t' || c == '\n') {
        if (c == '\n')
            line++;
        c = get();
    }
    return c;
}
int classify(int c)
{
    if (kinds[c] & 4)
        return 1;
    switch (c) {
    case '+': case '-': return 2;
    case '*': return 3;
    case '/': if (get() == '*') return 4; bufp--; return 5;
    }
    return 0;
}
void flags(struct sym *p, int on)
{
    if (on) p->flags |= 0x40; else p->flags &= ~0x40;
    p->len++;
    busy = 1;
}
long offset(int seg) { return where + (unsigned)seg * 16L; }
void clear(int *p, int n) { while (n--) *p++ = 0; }
void swap(int *p, int *q) { int t; t = *p; *p = *q; *q = t; }
int depth_of(struct sym *p) { return p ? depth_of(p->link) + 1 : 0; }
char *copy(char *d, char *s) { while (*s) *d++ = *s++; *d = 0; return d; }
void move(char far *d, char far *s, unsigned n) { while (n--) *d++ = *s++; }
