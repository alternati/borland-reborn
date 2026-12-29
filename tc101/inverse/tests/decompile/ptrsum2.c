/* opts: -mc */
/* The sum of two words that are both known as pointers. C adds none: one is cast, and what is left is
   a pointer (exprpars.c:897-902) or, of things of more than a byte, a sum of ints.  Of no program. */
extern struct pair { int a, b, c; } *stock, all[]; extern int *spot, room[], got; extern int show(int), two(int, int);
struct pair *stock, all[4]; int *spot, room[9], got;
void t1(int i, char *s)
{
    for (i = 0; i < 9; i++) {
        { int z = &room[2] - spot; got = room[z]; show((s + z) - s); }
        { struct pair *w = all; two(w - w, 2); w->c -= stock->b; }
    }
}
void t2(int *s, struct pair *w) { two(w->a, w->b); show((int)s + (int)w); two(s[0], s[1]); }
void t3(char *s, struct pair *w) { two(w->a, w->b); show((int)(s + (int)w)); two(s[0], s[1]); }
int t4(char *s, struct pair *w) { two(w->a, w->b); two(s[0], s[1]); return s[(int)w]; }
int t5(int *s, struct pair *w) { two(w->a, w->b); two(s[0], s[1]); return (int)s + (int)w - 3; }
