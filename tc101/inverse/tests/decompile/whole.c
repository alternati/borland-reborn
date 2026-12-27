/* opts: -mc -G -O */
/* The data of a file (docs/DECOMPILER.md, "The whole file"): values, order, statics, _BSS. */
struct pt { int x, y; long d; };
extern void show(char *);
extern int get(int, long);
extern double real(double);
int first = 5;
static int second = 6;
long third = 70000L;
static char mark = 65;
struct pt corner = { 1, 2, 3 };
int table[5] = { 10, 20, 30, 40, 50 };
char *names[3] = { "north", "south", "east" };
double ratio = 1.5;
int zeroed = 0;
static unsigned counts[4];
char buffer[20];
static long total;
int last;
void add(int n) { total += n; counts[n & 3]++; last = n; }
static int twice(int n) { return n * 2; }
int look(int i) { return table[i] + twice(i) + second; }
void put(int i) { buffer[i] = mark; show(names[i]); show("done"); }
int (*jump[2])(int) = { look, twice };
long sum(void) { return third + corner.d + corner.x + first + zeroed; }
int go(int i) { return jump[i](i) + get(i, 3L); }
double mean(double a) { return real(a * ratio) + 2.5; }
int once(void) { static int calls; static int left = 3; if (left) left--; return ++calls; }
void both(void) { show("both"); second = corner.y; mark++; }
