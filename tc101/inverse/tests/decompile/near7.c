/* opts: -mm -G -O -Z -p -Y */
/* Blocks of memory reached through far pointers and segments, buffers that wrap, text scanned
   with several states, records of mixed sizes, flags in words and bytes. */
typedef unsigned char uchar;
typedef unsigned int uint;
typedef unsigned long ulong;
#define FAR_PTR(s, o) ((void far *)(((ulong)(s) << 16) | (uint)(o)))
struct chunk { uint size; uint prev; uchar busy; uchar owner; uint next; };
struct file { char *name; int fd; long size; uint time, date; struct file *outer; uchar *at, *end; int line; };
struct def { struct def *link; uchar kind, nargs; uint hash; char far *body; char name[1]; };
struct cond { uchar state; uchar seen_else; int line; };
struct mark { uint chunk; int level; };
struct opt { char letter; uchar kind; uint *where; uint value; };
extern uint first_chunk, last_chunk, free_paras, base_seg, peak;
extern struct file *cur_file, file_stack[], *files;
extern struct def *buckets[64], *hot;
extern struct cond conds[32], *cond_top;
extern struct mark marks[], *mark_top;
extern struct opt opts[];
extern uchar far *pool_ptr, far *pool_end, char_kind[], look[8];
extern int look_head, look_tail, in_comment, skipping, errors, lines_done, cur_char;
extern char token_text[], *token_end, line_text[];
extern uint token_len, token_hash, flags;
extern long value, total_lines;
extern int cdecl memcmp(void *, void *, uint), cdecl strcmp(char *, char *);
extern void *cdecl memset(void *, int, uint);
extern int cdecl open(char *, int, ...), cdecl close(int);
extern void far *cdecl farmalloc(ulong);
extern void movedata(uint, uint, uint, uint, uint), error(int), fatal(int, ...), warning(int, char *);
extern int getch(void), peek(void), lookup(char *, uint);
extern char *cdecl strchr(char *, int);
extern struct def *find(uint);
static struct def *last_def;
static uint saved_seg, alloc_count;
static char *keywords[] = { "if", "else", "endif", "define", "undef", "include", 0 };

uint alloc_chunk(uint paras)
{
    struct chunk far *c, far *n;
    uint s;

    for (s = first_chunk; s; s = c->next) {
        c = FAR_PTR(s, 0);
        if (c->busy == 0 && c->size >= paras) {
            if (c->size > paras + 1) {
                n = FAR_PTR(s + paras, 0);
                n->size = c->size - paras;
                n->busy = 0;
                n->prev = s;
                n->next = c->next;
                c->next = s + paras;
                c->size = paras;
            }
            c->busy = 1;
            free_paras -= paras;
            alloc_count++;
            return s;
        }
    }
    return 0;
}

void free_chunk(uint s)
{
    struct chunk far *c, far *n;

    c = FAR_PTR(s, 0);
    c->busy = 0;
    free_paras += c->size;
    if (c->next) {
        n = FAR_PTR(c->next, 0);
        if (!n->busy) {
            c->size += n->size;
            c->next = n->next;
        }
    }
    if (s == last_chunk)
        last_chunk = c->prev;
}

char far *keep(char *s, uint n)
{
    char far *p;

    if ((uint)pool_end - (uint)pool_ptr < n) {
        pool_ptr = farmalloc(8192L);
        if (pool_ptr == 0)
            fatal(8, n);
        pool_end = pool_ptr + 8192;
    }
    p = (char far *)pool_ptr;
    while (n--)
        *pool_ptr++ = *s++;
    return p;
}

int far_same(char far *a, char far *b, int n)
{
    while (n-- > 0)
        if (*a++ != *b++)
            return 0;
    return 1;
}

uint far_len(char far *s) { char far *p; for (p = s; *p; p++) ; return p - s; }

void push_back(int c)
{
    look[look_head] = c;
    look_head = (look_head + 1) & 7;
    if (look_head == look_tail)
        fatal(9);
}

int take(void)
{
    int c;

    if (look_head != look_tail) {
        c = look[look_tail];
        look_tail = look_tail + 1 & 7;
        return c;
    }
    if (cur_file->at >= cur_file->end)
        return -1;
    c = *cur_file->at++;
    if (c == '\n')
        cur_file->line++, total_lines++;
    return c;
}

int skip_space(void)
{
    int c, n;

    n = 0;
    for (;;) {
        c = take();
        switch (c) {
        case ' ':
        case '\t':
        case '\f':
            n++;
            continue;
        case '/':
            if ((c = take()) == '*') {
                in_comment = 1;
                do {
                    while ((c = take()) != '*')
                        if (c == -1) {
                            error(20);
                            return n;
                        }
                    while ((c = take()) == '*')
                        ;
                } while (c != '/');
                in_comment = 0;
                n++;
                continue;
            }
            push_back(c);
            push_back('/');
            return n;
        }
        break;
    }
    push_back(c);
    return n;
}

int read_word(void)
{
    char *p;
    uint h;

    p = token_text;
    h = 0;
    while (char_kind[cur_char] & 0x12) {
        if (p < token_text + 32) {
            *p++ = cur_char;
            h += cur_char;
        }
        cur_char = take();
    }
    *p = 0;
    token_end = p;
    token_len = p - token_text;
    token_hash = (h + token_len) & 63;
    return token_len != 0;
}

int keyword_index(void)
{
    char **k;

    for (k = keywords; *k; k++)
        if (**k == token_text[0] && strcmp(*k, token_text) == 0)
            return k - keywords;
    return -1;
}

struct def *find_def(void)
{
    struct def *d;

    if (hot && hot->hash == token_hash && !strcmp(hot->name, token_text))
        return hot;
    for (d = buckets[token_hash & 63]; d; d = d->link)
        if (d->hash == token_hash && memcmp(d->name, token_text, token_len + 1) == 0) {
            hot = d;
            return d;
        }
    return 0;
}

int undefine(char *name, uint h)
{
    struct def *d, **back;

    for (back = &buckets[h]; (d = *back) != 0; back = &d->link)
        if (strcmp(d->name, name) == 0) {
            *back = d->link;
            if (d == hot)
                hot = 0;
            if (d == last_def)
                last_def = 0;
            return 1;
        }
    return 0;
}

void begin_if(int yes)
{
    if (cond_top == &conds[31])
        fatal(21, 32);
    ++cond_top;
    cond_top->state = skipping ? 2 : yes ? 1 : 0;
    cond_top->seen_else = 0;
    cond_top->line = cur_file->line;
    skipping = cond_top->state != 1;
}

void do_else(void)
{
    if (cond_top == conds || cond_top->seen_else) {
        error(22);
        return;
    }
    cond_top->seen_else = 1;
    if (cond_top->state != 2) {
        cond_top->state ^= 1;
        skipping = !cond_top->state;
    }
}

void end_if(void)
{
    if (cond_top == conds)
        error(23);
    else {
        cond_top--;
        skipping = cond_top != conds && cond_top->state != 1;
    }
}

int open_file(char *name, int from)
{
    struct file *f;
    int fd;

    if ((fd = open(name, 0x8001)) < 0) {
        fatal(24, name, from);
        return -1;
    }
    f = &file_stack[from];
    memset(f, 0, sizeof(struct file));
    f->name = name;
    f->fd = fd;
    f->outer = cur_file;
    f->line = 1;
    cur_file = f;
    return fd;
}

int close_file(void)
{
    struct file *f = cur_file;

    close(f->fd);
    lines_done += f->line - 1;
    if ((cur_file = f->outer) == 0)
        return 0;
    if (cond_top > conds && cond_top->line > cur_file->line)
        warning(25, f->name);
    return 1;
}

int escape(int quote)
{
    int c, n, v;

    if ((c = take()) != '\\')
        return c == quote ? -1 : c;
    c = take();
    if (c >= '0' && c <= '7') {
        for (v = 0, n = 3; n && c >= '0' && c <= '7'; n--) {
            v = (v << 3) + c - '0';
            c = take();
        }
        push_back(c);
        if (v > 255)
            error(26);
        return v & 0xFF;
    }
    switch (c) {
    case 'n': return '\n';
    case 't': return '\t';
    case 'r': return '\r';
    case 'a': return 7;
    case 'b': return '\b';
    }
    return c;
}

int number(char *s)
{
    int base, d;
    long old;

    base = 10;
    if (*s == '0')
        if ((*++s | 0x20) == 'x') {
            base = 16;
            s++;
        } else
            base = 8;
    for (value = 0; *s; s++) {
        d = *s <= '9' ? *s - '0' : (*s | 0x20) - 'a' + 10;
        if (d < 0 || d >= base)
            break;
        old = value;
        value = value * base + d;
        if ((ulong)value < (ulong)old)
            error(27);
    }
    if (*s == 'L' || *s == 'l')
        return 2;
    return value > 32767L || value < -32768L ? 2 : 1;
}

void release_to(int level)
{
    while (mark_top > marks && mark_top->level > level) {
        free_chunk(mark_top->chunk);
        mark_top--;
    }
}

int set_option(char *s)
{
    struct opt *o;

    for (o = opts; o->letter; o++) {
        if (o->letter != *s)
            continue;
        switch (o->kind) {
        case 0: *o->where = o->value; return 1;
        case 1: *o->where = s[1] == '-' ? 0 : o->value; return 1;
        case 2: *o->where |= o->value; return 1;
        case 3: number(s + 1); *o->where = (uint)value; return 1;
        }
        fatal(28, *s);
    }
    return 0;
}

void copy_line(uint seg, uint off, int n) { movedata(seg, off, 0x1234, (uint)line_text, n); line_text[n] = 0; if (n > peak) peak = n; }
uint paras(ulong bytes) { return (uint)((bytes + 15) >> 4); }
ulong linear(void far *p) { return ((ulong)((ulong)p >> 16) << 4) + (uint)p; }
uchar far_peek(uint off) { return *(uchar far *)FAR_PTR(base_seg, off); }
void far_poke(uint off, int v) { *(int far *)FAR_PTR(base_seg, off) = v; }
int test_flags(uint need, uint not) { return (flags & need) == need && !(flags & not); }
int is_blank(char *s) { while (*s == ' ' || *s == '\t') s++; return *s == 0 || *s == '\n'; }
