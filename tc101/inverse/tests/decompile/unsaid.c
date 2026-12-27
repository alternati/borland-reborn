/* opts: -mm -O */
/* The address of a function without a prototype. Invented, of no program. */
extern void h(int (*)()), k(int (*)()); int g; int (*w)();

/* h(f) has push cs; mov ax,offset f if no prototype of f was read, seg f and offset f with one */
static int a(int x) { return x; }
void b(void) { h(a); }
int c(int n) { return n + a(3); }
int d(int x);
int e(int x) { return d(x); }
int d(int x) { return x + 1; }
void i(void) { h(d); k(a); w = a; }
