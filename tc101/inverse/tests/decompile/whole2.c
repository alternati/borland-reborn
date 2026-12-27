/* opts: -ms -a -d */
/* The same with even addresses and equal strings once; a static function that comes later. */
struct rec { char tag; int n; char *name; };
extern void show(char *);
extern int size(struct rec *);
static char c1 = 1;
int i1 = 2;
static char c2 = 3;
char c3 = 4;
struct rec recs[2] = { { 7, 1, "one" }, { 8, 2, "two" } };
static char odd[3];
int one;
static int two;
long four;
static int later(int);
int f1(int i) { odd[i] = c1; one = c2; two = i1; return later(i) + c3; }
void f2(void) { show("one"); show("two"); show("three"); }
static int later(int i) { return recs[i].n + recs[i].tag; }
int f3(int i) { four += i; show(recs[i].name); show("three"); return size(recs) + two; }
