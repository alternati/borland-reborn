/* opts: -mm -G -O -Z -p -Y */
/* Harder shapes for the same options: nested switches, shared tails, unions of flags, far
   tables, long arithmetic, calls through tables, functions that call each other. */
typedef unsigned char byte;
typedef unsigned int word;
typedef unsigned long dword;
struct pos { int line; int col; };
struct tok { byte kind; byte sub; union { long num; char *text; struct pos at; } v; struct pos where; };
struct macro { char *name; int nargs; char *body; struct macro *next; word flags; };
struct frame { struct macro *m; char *at; char *args[8]; struct frame *up; };
struct buf { char *start, *pos, *limit; word grow; };
struct rec { word tag; byte far *data; word len; };
struct item { int key; void (*act)(struct item *, int); };
extern struct tok tok, saved_tok;
extern struct macro *macros[32], *last_macro;
extern struct frame *top_frame;
extern struct buf text_buf;
extern struct rec far *records;
extern struct item items[];
extern int nitems, nrecords, in_macro, line_no, col_no, warn_level, stack[], sp_top;
extern byte flags[], shift_of[];
extern word mode_bits, file_size;
extern dword crc_table[256], total;
extern long line_start;
extern char far *screen_ptr;
extern int cdecl printf(char *, ...), cdecl sprintf(char *, char *, ...);
extern void *cdecl malloc(word), cdecl free(void *);
extern void *cdecl memcpy(void *, void *, word), *cdecl memset(void *, int, word);
extern char *cdecl strchr(char *, int);
extern void fail(int code), next_tok(void), expect(int kind), flush_line(char *s, int n);
extern int get(void), is_name(int c), same_text(char *a, char *b, int n);
extern long value(int prec);
extern char *copy_text(char *s, int n);
static word seen;
static struct pos marks[4];

void push_value(int v) { if (sp_top >= 100) fail(7); else stack[sp_top++] = v; }
int pop_value(void) { if (!sp_top) { fail(8); return 0; } return stack[--sp_top]; }

long primary(void)
{
    long v;

    switch (tok.kind) {
    case 1:
        v = tok.v.num;
        next_tok();
        return v;
    case 2:
        next_tok();
        v = value(0);
        expect(3);
        return v;
    case 4:
        next_tok();
        return -primary();
    case 5:
        next_tok();
        return ~primary();
    case 6:
        next_tok();
        return !primary();
    }
    fail(30);
    return 0;
}

long binary(int op, long a, long b)
{
    switch (op) {
    case '+': a += b; break;
    case '-': a -= b; break;
    case '*': a *= b; break;
    case '/':
    case '%':
        if (b == 0) {
            fail(31);
            a = 0;
        } else if (op == '/')
            a /= b;
        else
            a %= b;
        break;
    case '<': a = a < b; break;
    case '>': a = a > b; break;
    case '=': a = a == b; break;
    case 'a': a = a && b; break;
    case 'o': a = a || b; break;
    default: fail(32);
    }
    return a;
}

void save_token(void) { saved_tok = tok; }
void mark(int n) { marks[n].line = line_no; marks[n].col = col_no; }
int marked(int n, struct pos *p) { *p = marks[n]; return p->line != 0; }

struct macro *look_up(char *s, int n)
{
    struct macro *m, *prev;
    int h;

    h = (s[0] + s[n - 1]) & 31;
    prev = 0;
    for (m = macros[h]; m; prev = m, m = m->next)
        if (same_text(m->name, s, n)) {
            if (prev) {
                prev->next = m->next;
                m->next = macros[h];
                macros[h] = m;
            }
            last_macro = m;
            return m;
        }
    return 0;
}

int define(char *name, int len, int nargs)
{
    struct macro *m;

    if ((m = look_up(name, len)) != 0 && (m->flags & 1) != 0) {
        fail(40);
        return -1;
    }
    if (m == 0) {
        m = malloc(sizeof(*m));
        memset(m, 0, sizeof(*m));
        m->name = copy_text(name, len);
        m->next = macros[(name[0] + name[len - 1]) & 31];
        macros[(name[0] + name[len - 1]) & 31] = m;
    }
    m->nargs = nargs;
    m->body = text_buf.pos;
    m->flags |= 4;
    return 0;
}

void pop_frame(void)
{
    struct frame *f;
    int i;

    f = top_frame;
    top_frame = f->up;
    for (i = 0; i < f->m->nargs; i++)
        if (f->args[i])
            free(f->args[i]);
    f->m->flags &= ~2;
    free(f);
    if (!top_frame)
        in_macro = 0;
}

void put_text(char c)
{
    char *old;
    word size;

    if (text_buf.pos == text_buf.limit) {
        old = text_buf.start;
        size = text_buf.limit - old;
        text_buf.start = malloc(size + text_buf.grow);
        memcpy(text_buf.start, old, size);
        free(old);
        text_buf.pos = text_buf.start + size;
        text_buf.limit = text_buf.pos + text_buf.grow;
    }
    *text_buf.pos++ = c;
}

int arguments(struct frame *f)
{
    int depth, n, c, quote;

    n = depth = 0;
    f->args[0] = text_buf.pos;
    while ((c = get()) != -1) {
        switch (c) {
        case '(':
        case '[':
            depth++;
            break;
        case ')':
            if (depth == 0)
                goto done;
        case ']':
            depth--;
            break;
        case ',':
            if (depth)
                break;
            put_text(0);
            if (++n >= 8)
                fail(41);
            f->args[n] = text_buf.pos;
            continue;
        case '"':
        case '\'':
            quote = c;
            do {
                put_text(c);
                if (c == '\\')
                    put_text(get());
                c = get();
            } while (c != quote && c != '\n');
        }
        put_text(c);
    }
    fail(42);
done:
    put_text(0);
    return n + 1;
}

dword crc(byte far *p, word n, dword c)
{
    while (n--)
        c = crc_table[(byte)c ^ *p++] ^ (c >> 8);
    return c;
}

struct rec far *record(word tag)
{
    int lo, hi, mid;

    lo = 0;
    hi = nrecords - 1;
    while (lo <= hi) {
        mid = (lo + hi) / 2;
        if (records[mid].tag == tag)
            return &records[mid];
        if (records[mid].tag < tag)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return 0;
}

void move_record(int from, int to) { records[to] = records[from]; records[from].len = 0; }

word sum_records(void)
{
    struct rec far *r;
    word n, i;

    n = 0;
    for (i = 0, r = records; i < nrecords; i++, r++)
        if (r->data != 0)
            n += r->len;
    return n;
}

void dispatch(int key, int arg)
{
    struct item *p;

    for (p = items; p < items + nitems && p->key != key; p++)
        ;
    if (p == &items[nitems])
        fail(50);
    else
        (*p->act)(p, arg);
}

int warn_at(int level, char *what)
{
    char line[80];

    if (level > warn_level)
        return 0;
    sprintf(line, "%s %d: %s", level > 2 ? "note" : "warning", line_no, what);
    printf("%s\n", line);
    if (level == 0 && warn_level > 3)
        fail(99);
    return 1;
}

void set_mode(word bits, int on)
{
    if (on)
        mode_bits |= bits;
    else
        mode_bits &= ~bits;
    seen |= bits;
    if ((mode_bits & 0x180) == 0x180)
        mode_bits ^= 0x100;
}

int column(void) { return (int)(total - line_start) % 80 + 1; }
int percent(long part, long whole) { return whole ? (int)(part * 100 / whole) : 0; }
void clear_line(int y) { char far *p; int n; p = screen_ptr + y * 160; for (n = 80; n; n--) { *p++ = ' '; *p++ = 7; } }
word align(word n, word to) { if (n % to) n += to - n % to; return n; }
int log2(word n) { int k; for (k = -1; n; n >>= 1) k++; return k; }

int name_len(char *s)
{
    register char *p = s;

    while (is_name(*p))
        ++p;
    return p - s;
}

int wild(char *pat, char *s)
{
    for (; *pat; pat++, s++) {
        if (*pat == '*') {
            if (pat[1] == 0)
                return 1;
            while (*s)
                if (wild(pat + 1, s++))
                    return 1;
            return 0;
        }
        if (*pat != '?' && *pat != *s || !*s)
            return 0;
    }
    return *s == 0;
}

void wrap(char *s, int width)
{
    char *start, *space;
    int n;

    start = s;
    space = 0;
    for (n = 0; *s; s++) {
        if (*s == ' ')
            space = s;
        if (++n > width && space) {
            flush_line(start, space - start);
            start = space + 1;
            n = s - space;
            space = 0;
        }
    }
    if (s != start)
        flush_line(start, s - start);
}

void sort(int *v, int n)
{
    int i, j, t;

    for (i = 1; i < n; i++) {
        t = v[i];
        for (j = i - 1; j >= 0 && v[j] > t; j--)
            v[j + 1] = v[j];
        v[j + 1] = t;
    }
}

int class_flags(int c) { return c == -1 ? 0 : flags[c & 0xFF] & (byte)~(1 << shift_of[c >> 8]); }

int option(char *s)
{
    int on;

    if (*s != '-' && *s != '/')
        return 0;
    on = s[2] != '-';
    switch (s[1]) {
    case 'w':
        warn_level = on ? s[2] ? s[2] - '0' : 2 : 0;
        break;
    case 'K': set_mode(1, on); break;
    case 'G': set_mode(2, on); break;
    case 'O': set_mode(4, on); break;
    case 'r': set_mode(8, !on); break;
    case 'm':
        if (strchr("tsmclh", s[2]) == 0)
            return -1;
        mode_bits = mode_bits & 0xFF | s[2] << 8;
        break;
    default:
        return -1;
    }
    return 1;
}
