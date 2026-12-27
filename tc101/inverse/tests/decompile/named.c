/* opts: -mc -O -Z */
/* Names by use; far pointers told from two words by what the other functions show of them. */
struct item { int n; struct item *next; };
extern void put(char *, int), pair(int, int), lost(void);
extern int table[];
/* text total: long total(int *p, int n) */
long total(int *v, int n) { long t = 0; while (n--) t += *v++; return t; }
/* text find: for (i = 0; i < n; i++) */
/* text find: int find(int a1, int n) */
int find(int k, int n) { int i; for (i = 0; i < n; i++) if (table[i] == k) return i; return -1; }
/* text next: return ++p; */
char *next(char *q) { return ++q; }
/* text there: char *there(char *p) */
char *there(char *q) { while (*q == ' ') q++; put(q, 2); return q; }
/* text hand: void hand(char *s) */
void hand(char *s) { put(s, 1); }
/* text two: pair(v1, v2); */
void two(char c, char d) { int x, y; x = c << 3; y = (d << 3) + 7; pair(x, y); lost(); pair(y, x); }
/* text walk: p = p->p_2 */
int walk(struct item *p) { int k = 0; while (p) { k += p->n; p = p->next; } return k; }
