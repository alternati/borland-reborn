/* opts: -mm -G -O -Z -p -Y */
/* Bit-fields, unions, structs by value, tables of functions, chars as numbers, pointers stepping
   through packed data, shared exits, longs in switches and shifts. */
typedef unsigned char uchar;
typedef unsigned int uint;
typedef unsigned long ulong;
struct bits { uint used : 1; uint kind : 3; uint size : 4; uint rest : 8; };
struct node { uchar op; uchar flags; struct bits b; union { struct node *kid[2]; long num; char *name; } u; };
struct span { int lo, hi; };
struct entry { uchar len; uchar tag; char text[14]; };
struct table { struct entry *rows; int used, room; int (*compare)(struct entry *, struct entry *); };
struct patch { uint at; uint value; struct patch *next; };
struct seg { uchar *base; uint pos, limit; struct patch *patches; uchar align; };
extern struct node *free_nodes, *stack_nodes[], root;
extern struct table names, tables[4];
extern struct seg segs[], *cur_seg;
extern struct span spans[8], whole;
extern int (*handlers[16])(struct node *);
extern int depth, nerrors, nspans, line, column, grid[10][20];
extern uint sizes[], hash_size, *hash_table;
extern ulong seed, clock_ticks;
extern long limits[2][3];
extern uchar map[256], *in_ptr, *in_end, order[];
extern char out_text[], *out_ptr;
extern void *cdecl malloc(uint);
extern void cdecl free(void *), cdecl exit(int);
extern int cdecl printf(char *, ...), cdecl strcmp(char *, char *), cdecl strlen(char *);
extern char *cdecl strcpy(char *, char *);
extern void *cdecl memcpy(void *, void *, uint);
extern void oops(int), emit(int), emit2(uint), warn(int, char *);
extern int refill(void);
extern long eval(struct node *);
static int level, last_op;
static uchar widths[8] = { 1, 1, 2, 2, 4, 4, 8, 10 };

struct node *new_node(int op, struct node *a, struct node *b)
{
    struct node *n;

    if ((n = free_nodes) != 0)
        free_nodes = n->u.kid[0];
    else if ((n = malloc(sizeof *n)) == 0) {
        oops(1);
        exit(3);
    }
    n->op = op;
    n->flags = 0;
    n->b.used = 1;
    n->b.kind = a ? a->b.kind : 0;
    n->b.size = 2;
    n->u.kid[0] = a;
    n->u.kid[1] = b;
    return n;
}

void drop_tree(struct node *n)
{
    if (!n)
        return;
    if (n->op >= 16) {
        drop_tree(n->u.kid[0]);
        if (n->op >= 48)
            drop_tree(n->u.kid[1]);
    }
    n->b.used = 0;
    n->u.kid[0] = free_nodes;
    free_nodes = n;
}

int same_tree(struct node *a, struct node *b)
{
    if (a == b)
        return 1;
    if (a->op != b->op || a->b.kind != b->b.kind)
        return 0;
    if (a->op < 16)
        return a->u.num == b->u.num;
    return same_tree(a->u.kid[0], b->u.kid[0]) && (a->op < 48 || same_tree(a->u.kid[1], b->u.kid[1]));
}

int weight(struct node *n)
{
    int l, r;

    if (n->op < 16)
        return n->flags & 2 ? 0 : 1;
    l = weight(n->u.kid[0]);
    if (n->op < 48)
        return l;
    r = weight(n->u.kid[1]);
    return l == r ? l + 1 : l > r ? l : r;
}

int fold(struct node *n)
{
    long a, b;

    if (n->u.kid[0]->op != 1 || n->u.kid[1]->op != 1)
        return 0;
    a = n->u.kid[0]->u.num;
    b = n->u.kid[1]->u.num;
    switch (n->op) {
    case 48: a += b; break;
    case 49: a -= b; break;
    case 50: a *= b; break;
    case 51: if (b == 0) return 0; a /= b; break;
    case 52: a <<= (int)b; break;
    case 53: a >>= (int)b; break;
    case 54: a = a > b; break;
    case 55: a &= b; break;
    default: return 0;
    }
    n->op = 1;
    n->u.num = a;
    return 1;
}

int handle(struct node *n)
{
    int r;

    depth++;
    last_op = n->op;
    r = handlers[n->op >> 4] ? (*handlers[n->op >> 4])(n) : -1;
    if (--depth < 0)
        oops(2);
    return r;
}

void put_word(struct seg *s, uint v)
{
    if (s->pos + 2 > s->limit) {
        oops(4);
        return;
    }
    s->base[s->pos++] = v;
    s->base[s->pos++] = v >> 8;
}

uint get_word(struct seg *s, uint at) { return s->base[at] | s->base[at + 1] << 8; }

void add_patch(uint value)
{
    struct patch *p;

    p = malloc(sizeof(struct patch));
    p->at = cur_seg->pos;
    p->value = value;
    p->next = cur_seg->patches;
    cur_seg->patches = p;
    put_word(cur_seg, 0);
}

int fix_patches(struct seg *s, int delta)
{
    struct patch *p, *next;
    int n = 0;

    for (p = s->patches; p; p = next) {
        next = p->next;
        *(uint *)(s->base + p->at) += p->value + delta;
        free(p);
        n++;
    }
    s->patches = 0;
    return n;
}

void align_seg(int k)
{
    struct seg *s = &segs[k];

    while (s->pos & s->align - 1)
        s->base[s->pos++] = 0x90;
}

struct span join_spans(struct span a, struct span b)
{
    if (b.lo < a.lo)
        a.lo = b.lo;
    if (b.hi > a.hi)
        a.hi = b.hi;
    return a;
}

int find_span(int x)
{
    int i;

    for (i = nspans - 1; i >= 0; --i)
        if (x >= spans[i].lo && x < spans[i].hi)
            return i;
    if (x < whole.lo || x >= whole.hi)
        return -2;
    return -1;
}

int add_entry(struct table *t, char *s)
{
    struct entry *e;
    int i;

    for (i = 0, e = t->rows; i < t->used; i++, e++)
        if (e->len == strlen(s) && strcmp(e->text, s) == 0)
            return i;
    if (t->used == t->room)
        return -1;
    e->len = strlen(s);
    e->tag = 0;
    strcpy(e->text, s);
    return t->used++;
}

void sort_table(struct table *t)
{
    struct entry tmp;
    int i, swapped;

    do {
        swapped = 0;
        for (i = 1; i < t->used; i++)
            if ((*t->compare)(&t->rows[i - 1], &t->rows[i]) > 0) {
                tmp = t->rows[i];
                t->rows[i] = t->rows[i - 1];
                t->rows[i - 1] = tmp;
                swapped = 1;
            }
    } while (swapped);
}

int next_byte(void)
{
    if (in_ptr >= in_end && !refill())
        return -1;
    if (*in_ptr == '\n') {
        line++;
        column = 0;
    } else
        column++;
    return *in_ptr++;
}

uint read_packed(void)
{
    uint v, c;
    int shift;

    v = shift = 0;
    do {
        c = next_byte();
        v |= (c & 0x7F) << shift;
        shift += 7;
    } while (c & 0x80);
    return v;
}

int hex_digit(int c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    c |= 0x20;
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return -1;
}

void put_number(long n, int base)
{
    char digits[34];
    char *p;

    p = digits + 33;
    *p = 0;
    if (n < 0 && base == 10) {
        *out_ptr++ = '-';
        n = -n;
    }
    do {
        *--p = "0123456789ABCDEF"[(uint)((ulong)n % base)];
        n = (ulong)n / base;
    } while (n != 0);
    while ((*out_ptr = *p++) != 0)
        out_ptr++;
}

uint hash(char *s)
{
    uint h;

    for (h = 5381; *s; s++)
        h = (h << 5) + h ^ (uchar)*s;
    return h % hash_size;
}

int probe(uint key)
{
    uint i, step;

    i = key % hash_size;
    step = key / hash_size | 1;
    while (hash_table[i] != 0xFFFF) {
        if (hash_table[i] == key)
            return i;
        i += step;
        if (i >= hash_size)
            i -= hash_size;
    }
    return -(int)i - 1;
}

int random(int n) { seed = seed * 1103515245L + 12345; return (int)(seed >> 16 & 0x7FFF) % n; }
int in_range(long v, int row) { return v >= limits[row][0] && v <= limits[row][1] || v == limits[row][2]; }
int size_index(uint n) { int i; for (i = 0; i < 8; i++) if (widths[i] >= n) return i; return 7; }
void fill_grid(int v) { int r, c; for (r = 0; r < 10; r++) for (c = 0; c < 20; c++) grid[r][c] = r == c ? v : 0; }
void invert(void) { uchar tmp[256]; int i; for (i = 0; i < 256; i++) tmp[map[i]] = i; memcpy(map, tmp, 256); }
int elapsed(ulong since) { return (int)((clock_ticks - since) * 10 / 182); }

int operand(struct node *n, int side)
{
    struct node *k = n->u.kid[side];

    switch (k->op) {
    case 1:
        if (k->u.num >= -128 && k->u.num < 128) {
            emit(0x6A);
            emit((int)k->u.num);
        } else {
            emit(0x68);
            emit2((uint)k->u.num);
        }
        break;
    case 2:
    case 3:
        emit(k->op == 2 ? 0xFF : 0x8B);
        emit(0x36 | side << 3);
        add_patch((uint)k->u.name);
        break;
    default:
        if (handle(k) < 0)
            goto bad;
        emit(0x50 + order[side]);
    }
    return k->b.size;
bad:
    warn(12, "operand");
    ++nerrors;
    return 0;
}
