/* opts: -mc -G */
/* Near addresses of data in a model where data is far: of a table that other functions read, and
   the end of an array, which is also where the next variable begins. */
/* text choose: near_use(&tab, */
/* text add_up: < &tab */
struct ct { int a; char *b; };
struct ct near tab[20]; int near w[4]; int near after; int sum; int far_w[5]; long next;
extern int near_use(struct ct near *, int), done(int), near_of(int (*)(int));
int choose(int n) { return near_use(tab, n); }
int read_it(void) { return tab[3].a + after; }
void add_up(void) { int near *p; for (p = w; p < w + 4; p++) sum += *p; }
int all(void) { int *p; int k = 0; for (p = far_w; p != far_w + 5; p++) k += *p; return k; }
long after_all(void) { return next; }
int called(int n) { return done(n) + near_of(done); }
