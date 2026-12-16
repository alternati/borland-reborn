/* modtest: */
/* Errors on purpose in declarations: types that are not allowed, members without a type, a
   register's address, bit fields, and arguments that do not convert. */
int table[3](int);
int get(void)[4];
void nothing[2];
struct bad { int f(void); static int s; wrong; int b : 20; float c : 2; int : 3; void v; } x;
struct good { int a; } g; int take(int, struct good *); void none(void);
#pragma inline
int use(register int r) { int *p = &r; take(none(), &g); take(g, 1.5); g.missing = 1; return p->a + r.a + g; }
