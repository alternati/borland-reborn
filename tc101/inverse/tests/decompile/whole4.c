/* opts: -mm -G- -O -Z -p -Y -a */
/* Under -Y a static function that is called before it is defined has a name in the object. */
struct item { long key; int kind; };
extern int store(int, long);
static int early(int);
int before(int a) { return early(a) + 1; }
static int early(int a) { return a * 3; }
static void late(long key, int kind) { store(kind, key); }
void pass(struct item *p, int kind) { late(p->key, kind); }
int after(int a) { return early(a) - 1; }
