/* opts: -mm -G -O -Z -p -Y */
/* Text, tables, lists, buffers and far blocks under the medium model with pascal names. */
typedef unsigned char byte;
typedef unsigned int word;
typedef unsigned long dword;
struct entry { struct entry *link; word hash; byte kind; byte len; char text[1]; };
struct block { struct block far *next; word paras; word used; };
struct src { char *cur, *end; int fd; int line; struct src *outer; char buf[128]; };
union mix { long l; int i[2]; byte b[4]; };
extern struct entry *buckets[64], *spare;
extern struct block far *blocks;
extern struct src *input;
extern byte class_of[256];
extern char word_buf[33], *put_at, *put_end;
extern int depth, skipping, errors_seen, if_stack[20];
extern long number_value;
extern int token, prev_token;
extern dword bytes_total;
extern void far *dos_alloc(word paras);
extern void far *move_far(void far *to, void far *from, word n);
extern int cdecl message(int n, ...);
extern void *take(word n);
extern int fill(struct src *s);
extern void out_char(int c), out_word(char *s, int n), stop_all(void);
extern int cdecl strcmp(char *, char *), cdecl strlen(char *);
extern char *cdecl strcpy(char *, char *);
extern void copy_near(char *to, char *from, word n);
static int line_open;
static char digits[] = "0123456789ABCDEF";

int next_char(void)
{
    if (input->cur < input->end)
        return (byte)*input->cur++;
    if (input->outer && !fill(input)) {
        input = input->outer;
        return '\n';
    }
    return -1;
}

void back_up(void) { if (input->cur > input->buf) input->cur--; }

int peek_char(void)
{
    int c;

    if ((c = next_char()) != -1)
        back_up();
    return c;
}

word hash_of(char *s, int n)
{
    word h;

    h = 0;
    while (n--)
        h = h * 33 + (byte)*s++;
    return h;
}

struct entry *find(char *s, int n, word h)
{
    struct entry *e;

    for (e = buckets[h & 63]; e != 0; e = e->link)
        if (e->hash == h && e->len == n && strcmp(e->text, s) == 0)
            return e;
    return 0;
}

struct entry *enter(char *s, byte kind)
{
    struct entry *e, **where;
    int n;
    word h;

    n = strlen(s);
    h = hash_of(s, n);
    if ((e = find(s, n, h)) != 0)
        return e;
    if (spare != 0) {
        e = spare;
        spare = spare->link;
    } else
        e = take(n + sizeof(struct entry));
    e->hash = h;
    e->kind = kind;
    e->len = n;
    strcpy(e->text, s);
    where = &buckets[h & 63];
    e->link = *where;
    *where = e;
    return e;
}

int drop(struct entry *old)
{
    struct entry **p;

    for (p = &buckets[old->hash % 64]; *p; p = &(*p)->link)
        if (*p == old) {
            *p = old->link;
            old->link = spare;
            spare = old;
            return 1;
        }
    return 0;
}

void read_name(int c)
{
    char *p;

    p = word_buf;
    do {
        if (p < &word_buf[32])
            *p++ = c;
        c = next_char();
    } while (c != -1 && class_of[c] & 3);
    *p = 0;
    back_up();
}

int read_number(int c)
{
    int base, d;

    number_value = 0;
    base = 10;
    if (c == '0') {
        c = next_char();
        if (c == 'x' || c == 'X') {
            base = 16;
            c = next_char();
        } else
            base = 8;
    }
    for (;;) {
        if (c >= '0' && c <= '9')
            d = c - '0';
        else if (c >= 'a' && c <= 'f')
            d = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F')
            d = c - 'A' + 10;
        else
            break;
        if (d >= base) {
            message(12, c, base);
            break;
        }
        number_value = number_value * base + d;
        c = next_char();
    }
    back_up();
    return number_value > 0x7FFFL ? 2 : 1;
}

void skip_blanks(void)
{
    int c;

    while ((c = next_char()) == ' ' || c == '\t' || c == '\f')
        ;
    if (c != -1)
        back_up();
}

int escape(void)
{
    int c, n, v;

    switch (c = next_char()) {
    case 'n': return '\n';
    case 't': return '\t';
    case 'b': return '\b';
    case 'r': return '\r';
    case 'a': return 7;
    case '0': case '1': case '2': case '3':
        v = c - '0';
        for (n = 0; n < 2; n++) {
            c = next_char();
            if (c < '0' || c > '7') {
                back_up();
                break;
            }
            v = v * 8 + c - '0';
        }
        return v;
    case -1:
        message(3);
        return 0;
    default:
        return c;
    }
}

int next_token(void)
{
    int c;

    prev_token = token;
again:
    skip_blanks();
    c = next_char();
    switch (c < 0 ? 0 : class_of[c]) {
    case 0:
        token = 0;
        break;
    case 1:
        read_name(c);
        token = 256;
        break;
    case 2:
        token = 256 + read_number(c);
        break;
    case 4:
        input->line++;
        if (!line_open)
            goto again;
        line_open = 0;
        token = '\n';
        break;
    case 5:
        if (peek_char() == c) {
            next_char();
            token = c + 128;
        } else
            token = c;
        break;
    default:
        message(4, c);
        goto again;
    }
    return token;
}

void open_if(int yes)
{
    if (depth >= 20) {
        message(20);
        stop_all();
    }
    if_stack[depth++] = skipping;
    if (skipping == 0 && !yes)
        skipping = 1;
}

void close_if(void)
{
    if (depth == 0) {
        message(21);
        errors_seen++;
        return;
    }
    skipping = if_stack[--depth];
}

void emit(byte b)
{
    if (put_at >= put_end)
        stop_all();
    *put_at++ = b;
    bytes_total++;
}

void emit_word(word w) { emit(w); emit(w >> 8); }
void emit_long(dword d) { emit_word((word)d); emit_word((word)(d >> 16)); }

void hex_byte(byte b)
{
    out_char(digits[b >> 4]);
    out_char(digits[b & 15]);
}

struct block far *new_block(word size)
{
    struct block far *b;
    word paras;

    paras = (size + 15) / 16 + 1;
    if (paras < 64)
        paras = 64;
    b = dos_alloc(paras);
    if (b == 0) {
        message(1, size);
        stop_all();
    }
    b->next = blocks;
    b->paras = paras;
    b->used = sizeof(struct block);
    return blocks = b;
}

void far *far_take(word size)
{
    struct block far *b;
    char far *p;

    size = (size + 1) & ~1;
    for (b = blocks; b; b = b->next)
        if (b->paras * 16 - b->used >= size)
            break;
    if (!b)
        b = new_block(size);
    p = (char far *)b + b->used;
    b->used += size;
    return p;
}

char far *far_copy(char *s)
{
    word n;
    char far *p;

    n = strlen(s) + 1;
    p = far_take(n);
    return move_far(p, s, n);
}

dword free_bytes(void)
{
    struct block far *b;
    dword sum;

    sum = 0;
    for (b = blocks; b != 0; b = b->next)
        sum += (dword)b->paras * 16 - b->used;
    return sum;
}

int is_same(char far *a, char *b)
{
    while (*a == *b) {
        if (*a == 0)
            return 1;
        a++, b++;
    }
    return 0;
}

int split(union mix *m, int which)
{
    if (which == 4) return (int)(m->l >> 8);
    return which < 2 ? m->i[which] : m->b[which - 2];
}

void show_number(long n)
{
    char tmp[12];
    char *p;

    if (n < 0) {
        out_char('-');
        n = -n;
    }
    p = &tmp[11];
    *p = 0;
    do {
        *--p = n % 10 + '0';
        n /= 10;
    } while (n != 0);
    out_word(p, tmp + 11 - p);
}

int max3(int a, int b, int c) { if (a < b) a = b; return a > c ? a : c; }

void shift_down(int at, int n)
{
    register int i;

    for (i = at; i < depth - n; i++)
        if_stack[i] = if_stack[i + n];
    depth -= n;
}

int quoted(char *to, int end)
{
    int c, n;

    n = 0;
    while ((c = next_char()) != end) {
        if (c == '\n' || c == -1) {
            message(5, end);
            back_up();
            break;
        }
        if (c == '\\')
            c = escape();
        if (n < 127)
            to[n++] = c;
        else if (n == 127) {
            message(6);
            n++;
        }
    }
    to[n > 127 ? 127 : n] = '\0';
    return n;
}

void close_input(void)
{
    struct src *s;

    s = input;
    if ((input = s->outer) == 0)
        token = 0;
    s->outer = 0;
    s->cur = s->end = s->buf;
}

int all_blank(char *s)
{
    for (; *s; s++)
        if (*s != ' ' && *s != '\t')
            return 0;
    return 1;
}

char *base_name(char *path)
{
    char *p, *last;

    last = path;
    for (p = path; *p != '\0'; p++)
        if (*p == '\\' || *p == '/' || *p == ':')
            last = p + 1;
    return last;
}

void add_ext(char *to, char *from, char *ext)
{
    char c;

    while ((c = *from++) != 0 && c != '.')
        *to++ = c;
    *to++ = '.';
    strcpy(to, ext);
}
