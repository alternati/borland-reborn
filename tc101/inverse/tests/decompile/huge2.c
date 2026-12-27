/* opts: -mh -G -O -Z */
/* A value of two words in another segment is reached with one load of ES (cgoper.c:223-226), and
   each value loads its own. Invented, of no program. */
extern long total; extern char *line; extern unsigned count; extern int c1;
extern struct { int a, b; } two; extern unsigned long mask;
extern void sink(char *, int); extern void pair(int, int); extern void wide(long, long);
struct pal { char head[35]; unsigned char map[64]; }; extern struct pal *pal;
extern unsigned char order[]; unsigned char order[16] = {0, 5, 9, 14, 2, 2, 7};
extern char *words[]; char *words[3] = {"a", "bc", "def"};

/* text whole1: total = count */
void whole1(void) { total = count; }
/* text whole2: total = -1L */
void whole2(void) { total = -1; }
/* text whole3: line = NULL */
void whole3(void) { line = 0; }
/* text whole4: 0x10001L */
void whole4(void) { mask |= 0x10001L; }
/* text whole5: &= */
void whole5(void) { mask &= 0xFFFFL; }
/* text whole6: total = c1 = 0 */
void whole6(void) { total = c1 = 0; }
void half1(void) { two.a = 0; two.b = 0; }
void half2(void) { two.a = count; two.b = 0; }

/* text pass1: sink(line, 3) */
void pass1(void) { sink(line, 3); }
void pass2(void) { pair(two.a, two.b); }
/* text pass3: wide(total, mask) */
void pass3(void) { wide(total, mask); }

/* t[i] by DS of a table declared extern before: what is loaded first says so (flowblk.c:543) */
void turn(int n)
{
    int k; unsigned char i;
    k = n; pair(k, n); pair(k, k);
    for (i = 0; i < 16; i++) pal->map[i] = order[i];
}
char *word(int i) { return words[i]; }

/* ++p read as a value takes its high word with its own ES (cgoper.c:238-241), p one les */
extern int *ip; extern long *lp;
int next1(void) { return *++line; }
int next2(void) { line++; return *line; }
int next3(void) { int c; while ((c = *++line) != 0) if (c == 3) return 1; return 0; }
long next4(void) { return *++lp; }
int next5(char **p) { return *++*p; }
int next6(void) { return *--ip; }

/* the segment of the records kept in a variable: loaded again for each value, once for a long */
extern unsigned pool;
struct rec { int kind; long size; int left, right; };
#define REC(o) ((struct rec far *)((void _seg *)pool + (void near *)(o)))
void rec1(int o) { REC(o)->kind = 0; REC(o)->left = 0; REC(o)->right = 0; }
/* text rec2: = 0L */
void rec2(int o) { REC(o)->size = 0; }
void rec3(int o) { pair(REC(o)->left, REC(o)->right); wide(REC(o)->size, 1L); }

/* the step's value where the loop goes on, and two words that are a long in one call only */
extern int blanks; extern void say(char *, ...);
int next7(void)
{
    int c;
    for (c = *line; c == 1 || c == 2; c = *++line) blanks = 0;
    return c;
}
void pass4(int n, int k) { say("%d %d", n, k + 1); say("%ld", total); }
