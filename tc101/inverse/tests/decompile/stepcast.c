/* opts: -ms -O */
/* ++x whose value is used, where x is a number in the C of a place that is also a pointer: the
   register of a pointer and of a number of two blocks, one after the other. Of no program. */
extern int got; extern void show(int), take(int *);
int got;
void h1(int *q, int c) { { int *p = q; take(p); *p = 1; } { int z = c; show(z); got = c ? ++z : 1; show(z); } }
void h2(int *q, int c) { { int *p = q; take(p); *p = 1; } { int z = c; show(z); got = c ? --z : 1; show(z); } }
void h3(int *q, int c) { int *p; { p = q; take(p); take(p + 1); } { int z; for (z = 0; z < 9; z++) { got = c ? --z : 0; show(z); } } }
