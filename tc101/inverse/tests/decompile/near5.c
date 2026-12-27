/* opts: -mm -G -O -Z -p -Y */
/* Pools with free lists, scanners driven by tables, output of numbers, stacks of states, pointers
   to pointers, far and near mixed, long counters, many arguments. */
typedef unsigned char byte;
typedef unsigned int word;
typedef unsigned long dword;
struct cell { struct cell *next; int size; };
struct pool { struct cell *free; char *base; word left; word total; struct pool *more; };
struct type { byte kind; byte bits; int size; struct type *of; struct sym *members; };
struct sym { struct sym *next; char *name; struct type *type; int value; byte store; byte used; };
struct scope { struct sym *first, **last; struct scope *outer; int level; };
struct state { int kind; long pos; struct state *under; };
struct line { char far *text; word len; struct line far *next; };
struct ctx { int fd; char *ptr; int cnt; byte mode; byte back; char *name; };
extern struct pool *pools, main_pool;
extern struct scope *here;
extern struct state *states, *free_states;
extern struct line far *first_line, far *last_line;
extern struct ctx *in, *out, streams[10];
extern struct type int_type, char_type, *types[];
extern char *keys[], *key_end, id[], *id_ptr;
extern byte key_len[], next_state[][16], kinds[];
extern int nkeys, cur, bracket, had_error, tab_width, out_col;
extern word heap_top, heap_end;
extern long char_count, line_starts[];
extern int cdecl write(int, void *, word), cdecl read(int, void *, word);
extern long cdecl lseek(int, long, int);
extern void cdecl memmove(void *, void *, word);
extern int cdecl strncmp(char *, char *, word), cdecl strlen(char *);
extern char *cdecl strcat(char *, char *);
extern void *cdecl sbrk(word);
extern void bad(int, ...), die(char *), put(int), puts_n(char *, int), advance(void);
extern struct type *new_type(int);
extern word far_seg(void);
static struct cell *last_freed;
static int nested, calls;
static char buffer[512];

void *get(struct pool *p, int n)
{
    struct cell *c, **back;

    n = (n + 3) & ~3;
    back = &p->free;
    while ((c = *back) != 0) {
        if (c->size >= n) {
            if (c->size - n < 8)
                *back = c->next;
            else {
                c->size -= n;
                c = (struct cell *)((char *)c + c->size);
                c->size = n;
            }
            return c;
        }
        back = &c->next;
    }
    if (p->left < n)
        return 0;
    p->left -= n;
    return p->base + p->left;
}

void give_back(struct pool *p, void *what, int n)
{
    struct cell *c, *q;

    c = what;
    c->size = n;
    for (q = p->free; q; q = q->next)
        if (q == c) {
            bad(70);
            return;
        }
    c->next = p->free;
    p->free = last_freed = c;
}

int grow(struct pool *p, word n)
{
    if (heap_end - heap_top < n) {
        if (sbrk(n) == (void *)-1)
            return 0;
        heap_end += n;
    }
    heap_top += n;
    p->total += n;
    p->left += n;
    return 1;
}

struct sym *declare(char *name, struct type *t, int store)
{
    struct sym *s;

    for (s = here->first; s; s = s->next)
        if (s->name == name) {
            if (s->type != t || s->store != store)
                bad(71, name);
            return s;
        }
    s = get(&main_pool, sizeof(struct sym));
    s->next = 0;
    s->name = name;
    s->type = t;
    s->store = store;
    s->used = 0;
    s->value = here->level == 0 ? -1 : 0;
    *here->last = s;
    here->last = &s->next;
    return s;
}

struct sym *resolve(char *name)
{
    struct scope *sc;
    struct sym *s;

    for (sc = here; sc; sc = sc->outer)
        for (s = sc->first; s; s = s->next)
            if (s->name == name) {
                s->used++;
                return s;
            }
    return 0;
}

int size_of(struct type *t)
{
    switch (t->kind) {
    case 0: return 1;
    case 1:
    case 2: return 2;
    case 3: return 4;
    case 4: return t->bits & 1 ? 4 : 2;
    case 5: return t->size * size_of(t->of);
    case 6:
    case 7:
        if (t->size == 0)
            bad(72);
        return t->size;
    default: return 0;
    }
}

int compatible(struct type *a, struct type *b)
{
    while (a != b) {
        if (a->kind != b->kind || a->bits != b->bits)
            return 0;
        if (a->kind < 4)
            break;
        if (a->kind == 5 && a->size && b->size && a->size != b->size)
            return 0;
        a = a->of;
        b = b->of;
        if (!a || !b)
            return 0;
    }
    return 1;
}

int keyword(char *s, int n)
{
    int lo, hi, mid, r;

    lo = 0;
    hi = nkeys;
    while (lo < hi) {
        mid = (lo + hi) >> 1;
        r = strncmp(s, keys[mid], n);
        if (r == 0) {
            if (key_len[mid] == n)
                return kinds[mid];
            r = n - key_len[mid];
        }
        if (r < 0)
            hi = mid;
        else
            lo = mid + 1;
    }
    return -1;
}

int scan(void)
{
    int state, c, best;

    state = best = 0;
    id_ptr = id;
    for (;;) {
        c = cur;
        if (c >= 'A' && c <= 'Z' || c >= 'a' && c <= 'z' || c == '_')
            c = 1;
        else if (c >= '0' && c <= '9')
            c = 2;
        else if (c == ' ' || c == '\t')
            c = 0;
        else
            c = 3 + (c & 7);
        state = next_state[state][c];
        if (state == 0xFF)
            break;
        if (state & 0x80)
            best = state & 0x7F;
        if (id_ptr < id + 32)
            *id_ptr++ = cur;
        advance();
    }
    *id_ptr = 0;
    return best;
}

void push_state(int kind)
{
    struct state *s;

    if (free_states) {
        s = free_states;
        free_states = s->under;
    } else
        s = get(&main_pool, sizeof *s);
    s->kind = kind;
    s->pos = char_count;
    s->under = states;
    states = s;
    nested++;
}

long pop_state(int kind)
{
    struct state *s;
    long pos;

    s = states;
    if (s == 0 || s->kind != kind) {
        bad(73, kind);
        return -1L;
    }
    pos = s->pos;
    states = s->under;
    s->under = free_states;
    free_states = s;
    nested--;
    return pos;
}

int fill_buffer(struct ctx *f)
{
    if (f->back) {
        f->back = 0;
        return 1;
    }
    if (f == in && had_error > 25)
        die("too many errors");
    f->cnt = read(f->fd, buffer, 512);
    if (f->cnt <= 0) {
        f->cnt = 0;
        return 0;
    }
    f->ptr = buffer;
    char_count += f->cnt;
    return 1;
}

int put_byte(int c, struct ctx *f)
{
    if (--f->cnt < 0) {
        if (write(f->fd, buffer, f->ptr - buffer) != f->ptr - buffer)
            return -1;
        f->ptr = buffer;
        f->cnt = 511;
    }
    return *f->ptr++ = c;
}

void put_dec(word n)
{
    if (n > 9)
        put_dec(n / 10);
    put(n % 10 + '0');
}

void put_hex(dword n, int width)
{
    int shift;

    for (shift = (width - 1) * 4; shift >= 0; shift -= 4)
        put("0123456789abcdef"[(int)(n >> shift) & 15]);
}

void expand(char *s)
{
    int c;

    while ((c = *s++) != 0)
        if (c == '\t')
            do {
                put(' ');
                out_col++;
            } while (out_col % tab_width);
        else if (c == '\n') {
            put('\r');
            put(c);
            out_col = 0;
        } else {
            put(c);
            out_col++;
        }
}

void add_line(char far *text, word len)
{
    struct line far *l;

    l = (struct line far *)(((dword)far_seg() << 16) + 0);
    l->text = text;
    l->len = len;
    l->next = 0;
    if (first_line == 0)
        first_line = l;
    else
        last_line->next = l;
    last_line = l;
}

word longest(void)
{
    struct line far *l;
    word best;

    best = 0;
    for (l = first_line; l; l = l->next)
        if (l->len > best)
            best = l->len;
    return best;
}

int line_of(long pos)
{
    int n;

    for (n = 0; line_starts[n] >= 0; n++)
        if (line_starts[n] > pos)
            break;
    return n;
}

struct type *pointer_to(struct type *t, int far_one)
{
    struct type *p;
    int i;

    for (i = 0; (p = types[i]) != 0; i++)
        if (p->kind == 4 && p->of == t && (p->bits & 1) == far_one)
            return p;
    p = new_type(4);
    p->of = t;
    p->bits = far_one ? 1 : 0;
    return types[i] = p;
}

void reopen(char *name, int fd)
{
    register struct ctx *f;

    for (f = streams; f < &streams[10]; f++)
        if (f->mode == 0) {
            f->fd = fd;
            f->name = name;
            f->mode = fd > 2 ? 1 : 3;
            f->cnt = 0;
            f->back = f->mode & 2 && fd != 2;
            in = f;
            return;
        }
    die(name);
}

void remove_at(char *s, int at, int n)
{
    int len;

    len = strlen(s);
    if (at + n > len)
        n = len - at;
    if (n > 0)
        memmove(s + at, s + at + n, len - at - n + 1);
}

int balance(char *s)
{
    int round, square, curly;

    round = square = curly = 0;
    for (; *s; ++s)
        switch (*s) {
        case '(': round++; break;
        case ')': if (--round < 0) return -1; break;
        case '[': square++; break;
        case ']': if (--square < 0) return -1; break;
        case '{': curly++; break;
        case '}': if (--curly < 0) return -1;
        }
    return round | square | curly ? 1 : 0;
}

void rewind(struct ctx *f, long at)
{
    if (lseek(f->fd, at, 0) != at) {
        bad(74, f->name, at);
        had_error = 1;
    } else {
        f->cnt = 0;
        f->mode &= 0xF0;
        char_count = at;
    }
}

int once(void)
{
    static int done;

    if (done++)
        return 0;
    calls = 0;
    return 1;
}

int sign(long n) { return n < 0 ? -1 : n > 0; }
int leap(word y) { return y % 4 == 0 && y % 100 != 0 || y % 400 == 0; }
word swap(word w) { return w << 8 | w >> 8; }
char *skip(char *s, char *set) { char *p; for (; *s; s++) { for (p = set; *p; p++) if (*p == *s) break; if (!*p) break; } return s; }
void both(int *a, int *b) { int t; t = *a; *a = *b; *b = t; }
long scale(int a, int b, int c) { return (long)a * b / c; }
