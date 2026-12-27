/* opts: -mh -O */
/* The huge model. All the data of a file is in one segment of its own name; what was declared
   extern before it was defined is reached by its segment, the rest by DS. Invented, of no
   program. */
extern char *p; char *p;
extern int late; int late = 7;
extern char name[]; char name[24];
extern int steps[]; int steps[5] = {3, 1, 4, 1, 5};
extern long sum; long sum;
int own = 5; char *text; int row[6]; static int kept;
extern int far1; extern char *far2; extern int tab[];
extern int near n1; extern char * near n2; extern int near n3[];
extern void show(char *); extern void both(int, int); extern void use(int *);
extern struct { int a; long b; char c[4]; } out;

/* one's own, declared extern before: by its segment (cdecl.c:1513, csymtab.c DECLARE_SYMBOL) */
int seg1(void) { return *p; }
void seg2(void) { late++; own = late; }
/* text seg3: extern char *p */
char *seg3(void) { p = text; return p; }

/* one's own, defined and no more: by DS */
int ds1(void) { return own + row[2]; }
void ds2(int i) { row[i] = own; text = 0; }
void ds3(void) { use(row); use(&own); }

/* externals: far, but for those with near */
int ext1(void) { return far1 + tab[3]; }
int ext2(int i) { return *far2 + tab[i]; }
/* text ext3: *near n2 */
int ext3(void) { return *n2 + n1; }
void ext4(int i) { n3[i] = n1; n3[1] = 2; use(n3); }
void ext5(void) { use(&far1); use(tab + 2); use(&n1); }
void ext6(void) { out.a = 1; out.b += 3; show(out.c); }

/* strings and constants are in the same segment, after the variables */
/* text str1: show("one") */
void str1(void) { show("one"); }
/* text str2: "two %d" */
void str2(int i) { show(i ? "two %d" : ""); }
/* text str3: "-"[0] */
int str3(char *s) { return *s == "-"[0]; }
void str4(void) { show("after"); show("-"); }
/* text str5: "late" */
void str5(void) { late = 0; show("late"); show(name); }

/* an array of the file, declared extern before: t[i] goes by DS all the same (constfld.c:629) */
void arr1(int i) { show(name); name[i] = 0; }
void arr2(register int i) { for (i = 0; i < 5; i++) { use(steps); steps[i] = i; } }
int arr3(int i) { return steps[i] + steps[2]; }

/* a static after a variable that is reached by its segment is another variable */
void next1(void) { kept = 3; sum = 0; }
int next2(void) { return kept++; }

/* the address of a static function: nothing says DGROUP in this model */
static int low(int a) { return a + own; }
int (*hook)(int);
void set(void) { hook = low; }
int call(int a) { return (*hook)(low(a)); }

/* a table defined after a function that uses it: t[i] by its segment there, by DS afterwards */
extern unsigned later[]; extern char *known_as[];
unsigned late1(int i) { return later[i] + 1; }
char *late2(int i) { return known_as[i]; }
unsigned later[] = {1, 2, 3, 4};
char *known_as[] = {"ab", "bcd"};
unsigned late3(int i) { return later[i + 1]; }
