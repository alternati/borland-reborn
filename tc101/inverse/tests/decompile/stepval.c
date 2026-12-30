/* opts: -ms -O */
/* What p++ adds says what p points to, also where only its old value is used (cgexpr.c:977-1015):
   v1 to v7. And --n leaves its flags for a test of it (cgexpr.c:117, :585-607), so a test that
   looks at n again is of another statement, n--; if (n): s1 to s6. Of no program. */
/* text s1: if (p) */
/* text s2: --p) */
extern int cur, *next(void); struct box { int a, b, c; }; extern unsigned char wet; extern void bell(int);
int *v1(int *q) { return q++; }
void v2(int *q) { int *x = q++; cur = (int)x; }
struct box *v3(struct box *q) { return q++; }
void v4(int *q, int **z) { *z = --q; }
long *v5(long *q) { return q--; }
void v6(int **q, int **z) { *z = (*q)++; }
int v7(int *q) { return *q++; }
void s1(int n, int m) { if (!m) { n--; if (n) bell(n); } cur = n; }
void s2(int n, int m) { if (!m && --n) bell(n); cur = n; }
void s3(int n, int m) { if (!m) { n -= 3; if (n) bell(n); } cur = n; }
void s4(int n, int m) { if (!m) { n--; if (n > 0) bell(n); } cur = n; }
void s5(int n, int m) { if (!m) { cur--; if (cur) bell(n); } cur = n; }
void s6(int n, int m) { if (!m && --cur) bell(n); cur = n; }
