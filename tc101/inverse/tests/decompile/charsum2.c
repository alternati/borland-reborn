/* opts: -mc */
/* Of chars, (p + i)[j] takes the pointer first and adds the indexes to it; p[i + j] is the sum of
   the indexes, and the pointer is added last (constfld.c:712-743). Of no program. */
/* text ca1: + i + j)[i] */
/* text ca2: [i + j + i] */
extern char *q; extern int g; struct h { int a; char *c; }; extern struct h *hp;
int ca1(char *p, int i, int n) { return (p + i + n)[i]; }
int ca2(char *p, int i, int n) { return p[i + n + i]; }
int ca3(char *p, int i, int n) { return (p + i)[n]; }
int ca4(char *p, int i, int n) { return p[i + n]; }
int ca5(int i, int n) { return (hp->c + i + n)[i]; }
int ca6(int i, int n) { return hp->c[i + n + i]; }
int ca7(int i) { return (q + i)[i]; }
int ca8(int i) { return q[i + i]; }
int ca9(char *p, int i, int n) { return (p + i)[n + i]; }
void cb1(char *p, int i, int n) { (p + i + n)[i] = 1; }
void cb2(char *p, int i, int n) { p[i + n + i] = 1; }
int cb3(char *p, int i, int n) { return (p + i - 1)[n]; }
int cb4(char *p, int i, int n) { return p[i + n - 1]; }
int cb5(char *p, int i, int n) { return (p + i * 3)[n]; }
int cc1(int i, unsigned n) { return hp->c[i + n] + (n > 5); }
int cc2(char *p, int i, unsigned n) { return p[i + n + 4] + (n > 5); }
extern struct trio { int a, b, c; } *trio; extern struct hold { int n; int *p; struct trio *s; char *c; } hold; extern int *mark, left;
int cd1(int i, struct trio *r) { int m = hold.c[i + i]; struct trio *x = r + m; left--; return ((mark + left) - hold.p) * mark[3]; }
