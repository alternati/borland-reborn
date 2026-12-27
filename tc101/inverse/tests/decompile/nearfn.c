/* opts: -mm -O -Z -p -Y -y -a */
/* near functions in a far model, segments held in integers, pascal calls inside calls */
#define MK_FP(seg, off) ((void _seg *)(seg) + (void near *)(off))
#define AT(seg, off) (*(int far *)MK_FP(seg, off))
#define AT_C(seg, off) (*(unsigned char far *)MK_FP(seg, off))
#define AT_L(seg, off) (*(long far *)MK_FP(seg, off))

struct cell { int kind; int next; int left, right; unsigned char flags; long size; };
#define CELL(p) ((struct cell far *)MK_FP(cell_seg, p))

extern unsigned cell_seg, text_seg, free_cells, live;
extern int depth;
extern unsigned char quiet;

extern int make(int kind, int left, int right);
extern int one(int);
extern void say(int code, char far *text, long where);
extern char far *name_of(int);
extern void cdecl note(int, ...);
extern int near shared(int);
extern int near cdecl plain_c(int, int);
extern unsigned char far has(int, int);

static int near twice(int n)
{
    return n + n;
}

static void near nothing(void)
{
}

static int near cdecl third(int a, int b, int c)
{
    return c - a * b;
}

static void near push(int p)
{
    CELL(p)->next = free_cells;
    free_cells = p;
    live--;
}

int near open_near(int a, long b, char c)
{
    int t;

    t = twice(a) + (int)b;
    if (c)
        t += shared(t);
    return t;
}

static int near length(int p)
{
    register int n;

    for (n = 0; p; p = CELL(p)->next)
        n++;
    return n;
}

int use(int a)
{
    push(a);
    nothing();
    return third(a, length(a), 3) + plain_c(1, a) + open_near(a, 7L, 'x');
}

void drop(register int p)
{
    register int q;

    while (p) {
        q = AT(cell_seg, p + 2);
        AT(cell_seg, p + 2) = free_cells;
        free_cells = p;
        p = q;
    }
}

int swap(int p)
{
    int old;

    old = CELL(p)->left;
    CELL(p)->left = CELL(p)->right;
    CELL(p)->right = old;
    AT_C(cell_seg, p + 8) |= 4;
    return CELL(p)->flags & 0x10 ? one(old) : p;
}

int nest(int p)
{
    return make(5, one(CELL(p)->left), make(6, p, one(CELL(p)->right)));
}

int nest2(int p, int q)
{
    int t;

    t = make(1, p, q);
    t = one(t);
    return make(t, one(one(q)), 0);
}

void warn(int p)
{
    if (CELL(p)->kind == 3) {
        say(12, name_of(p), 0L);
        return;
    }
    say(12, "none", AT_L(cell_seg, p + 10));
}

int first(int seg, int at)
{
    while (AT_C(seg, at) == ' ' || AT_C(seg, at) == '\t')
        at++;
    if (AT_C(seg, at) == 0)
        return -1;
    return at;
}

int copy_text(int from, int to, int n)
{
    int k;

    for (k = 0; k < n; k++) {
        AT_C(text_seg, to + k) = AT_C(text_seg, from + k);
        if (AT_C(text_seg, from + k) == '\n')
            break;
    }
    return k;
}

void cells(int p, int q)
{
    *CELL(p) = *CELL(q);
    CELL(p)->size += 4;
    CELL(p)->next = 0;
}

int both(int p)
{
    if (!p)
        return 0;
    if (has(p, 1) && !has(p, 2)) {
        depth++;
        p = one(p);
        depth--;
    } else if (quiet)
        note(4, p);
    return p;
}

int pick(int p)
{
    switch (CELL(p)->kind) {
    case 1:
    case 2:
        return CELL(p)->left;
    case 7:
        p = CELL(p)->right;
        break;
    case 9:
        return pick(CELL(p)->left);
    default:
        note(9, p, 1);
        return 0;
    }
    return one(p);
}

int far _loadds entry(int a)
{
    return a + depth;
}

int far cdecl _loadds entry_c(int a, int b)
{
    note(a, b);
    return twice(b);
}
