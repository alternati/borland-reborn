/* opts: -ms */
/* The difference of two pointers is divided by the size of what they point to (exprpars.c:1281-1297), so
   what is taken from a pointer and then divided is a pointer to the same: base, first, items, sums
   and b, which nothing else shows. In p - n of a number, n is multiplied (:897-902). Of no program. */
/* text e1: p - base */
/* text e4: p - q->p_2 */
/* text e8: show(p - q) */
/* text e9: p - all.p_4 */
/* text eh: - 8 */
/* text eg: (int)p - a2 */
struct item { int kind, size, place; }; struct set { int n; int *first; struct item *items; };
extern int got, *base, room[]; extern struct set all; extern struct item *stock; extern char *text; extern long *sums;
extern void show(int);
int got, *base, room[9]; struct set all; struct item *stock; char *text; long *sums;
void e1(int *q, int i, int n) { (q + i)[n] = 1; got = q - base; }
void e2(int *q, int i, int n) { q[i + n] = 1; got = q - base; }
void e3(int *q, int i) { *q = 1; got = q + i - base; }
void e4(int *q, struct set *s) { *q = 1; got = q - s->first; }
void e5(int *q) { *q = 1; got = base - q; }
void e6(int *q) { *q = 1; got = q++ - base; *q = 2; }
void e7(int *q) { *q = 1; if (q - base > 5) got = 1; }
void e8(int *q, int *b) { *q = 1; show(q - b); }
void e9(struct item *q, int n) { q[n].place = 1; got = q - all.items; }
void ea(long *q, int n) { q[n] = 1; got = q - sums; }
void eb(char *q, char *b) { q[1] = 1; got = q - b; }
void ec(int *q) { int *b; b = base; *q = 1; show(1); got = q - b; }
void ed(struct item *q, int n) { while (n--) q++->kind = 0; got += q - stock; }
int ee(int *q, int i) { *q = 1; return q + i - 3 - base; }
void ef(int *q) { *q = 1; got = q - room; }
void eg(int *q, int n) { *q = 1; got = (int)q - n; }
int eh(int i) { text[1] = 1; return got + i - (int)(text + i) - 8; }
void ei(char *q) { q[1] = 1; if (q - 2 - (text - 1) <= 0) got = 1; }
void ej(struct item *q, int i) { base = &room[i - 3] + (q + 3 - q); }
