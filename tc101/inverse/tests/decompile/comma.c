/* opts: -mc -O */
/* A comma in a test: c is set and then something is asked, so the step is in the same statement and
   the test comes after it (cgexpr.c:425-429). A logical whose value is asked for is a word, 1 or 0,
   that is tested again (cgexpr.c:540-552). Of no program. */
/* text ca1: if (i = cp[5], */
/* text ca3: while (a1 = */
extern char *cp; extern unsigned char ct[]; void g(int); extern int f(int);
struct tr { unsigned table, index; unsigned *blens; };
struct st { int mode; union { unsigned left; struct tr trees; char *codes; } sub; int last; };
void ca1(void) { int c; c = 1; if (c = cp[5], !((ct[c + 1] & 14) || c == 95 || c == 36)) g(c); }
void ca2(void) { int c; c = 1; if ((c = cp[5], !(c == 95 || c == 36))) { cp += 5; g(c); } else g(2); }
void ca3(int a, int b) { while (a = cp[b], a < b + 5) g(b++); }
void ca4(int a, int b) { if (a > 3 && (a = cp[b], a < 5 || a == 9)) g(b); }
int cb1(struct st *s)
{
    unsigned t;
    int i = 0;

    while (t = s->sub.trees.table, s->sub.trees.index < 258 + (t & 0x1f) + ((t >> 5) & 0x1f)) {
        f(i++);
        s->sub.trees.blens[s->sub.trees.index++] = t;
    }
    return i;
}
