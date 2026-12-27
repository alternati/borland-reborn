/* opts: -mc -O -Z -G */
/* Two chars compared as unsigned ones where no type says they are (exprpars.c:1378-1382), and an
   int made long for a shift by 16, which leaves its cwd (cgexpr.c:373). sm3 is the shape of
   zlib's pqdownheap; the rest is invented, of no program. */
/* text s1: (long)seg << 16 */
/* text sm1: (unsigned char) */
extern int f(int);
extern int seg; char far *fp; long gl;
struct tr { int n; int heap[20]; unsigned char depth[20]; int last; };
struct tq { unsigned fc; unsigned dl; };

int sm1(struct tr *s, int n, int m) { return s->depth[s->heap[n]] <= s->depth[s->heap[m]]; }
void sm3(struct tr *s, struct tq *t, int k) { int v = s->heap[k]; int j = k << 1; while (j <= s->last) { if (j < s->last && (t[s->heap[j + 1]].fc < t[s->heap[j]].fc || (t[s->heap[j + 1]].fc == t[s->heap[j]].fc && s->depth[s->heap[j + 1]] <= s->depth[s->heap[j]]))) j++; if (t[v].fc < t[s->heap[j]].fc || (t[v].fc == t[s->heap[j]].fc && s->depth[v] <= s->depth[s->heap[j]])) break; s->heap[k] = s->heap[j]; k = j; j <<= 1; } s->heap[k] = v; }
int sm4(struct tr *s, int n) { return s->depth[s->heap[n]] > s->depth[n]; }
int sm5(struct tr *s, int n, int m) { if (s->depth[s->heap[n]] < s->depth[s->heap[m + 1]]) return 1; return s->heap[n]; }
/* chars that a type says are unsigned, or signed, need no cast */
int u1(char *p, char *q) { return (unsigned char)*p < (unsigned char)*q; }
int u3(char c) { return (unsigned char)c > 10; }
int u7(char *p, char *q) { return *p < *q; }
int u11(unsigned char a, unsigned char b) { return (char)a < (char)b; }

void s1(void) { fp = (char far *)((long)seg << 16); }
void s2(void) { gl = (long)seg << 16; }
void s3(int a) { char far *r; for (r = (char far *)((long)a << 16); *r; r++) ; fp = r; }
long s4(int a) { return (long)a << 16; }
void s5(int a) { long l; l = (long)f(a) << 16; gl = l + 1; }
void s6(unsigned a) { gl = (long)a << 16; }
void s7(int a) { fp = (char far *)(((unsigned long)a << 16) | 4); }
