/* opts: -mc -G -O */
/* Numbers of the 8087: globals, statements, tests, calls, conversions, tables. */
extern double sqrt(double), g(double), h2(double, double); extern double d, e; extern float f;
extern int i, j; extern long l; extern unsigned long ul; extern unsigned u; extern char c;
extern unsigned char uc; extern double v[]; extern float fv[][3];
extern int printf(char *, ...); extern void useint(int); extern void uselong(long);
extern float ff(float); extern long double ld; extern long double lg(long double);
extern int atoi(char *);
struct pt { int id; double pos[3]; long n; float w; char name[10]; }; extern struct pt pts[];
extern struct pt *cur, *next;
void a1(void) { while ((d = g(e)) > 0.0) e += d; }
void a2(void) { d = e = 1.0; f = d = 0.5; v[0] = v[1] = v[2] = 0; }
void a3(void) { i = d < e; j = d >= 2.5 || !e; i = d == 0; u = !d; }
void a4(int k) { d = k ? e : 2.0; e = (k > 2 ? d : e) * 3.0; h2(k ? d : 1.0, e); }
void a5(void) { useint(d); uselong(d); uselong(e * 2.0); useint(g(d));
    printf("%d %ld %c\n", (int)d, (long)e, (char)f); }
void a6(void) { if (g(d)) i = 1; if (!g(d)) i = 2; while (g(e)) i++; }
void a7(void) { d = i++; d = -i; d = i & 7; d = c; d = uc * 2; d = (l + 1) * 2; d = u >> 2;
    d = u / 3; }
void a8(void) { i *= 2.5; c += d; uc -= 0.5; l += d; u = u * 1.5; ul = ul + 0.5; i += 0.5;
    l *= 1.1; }
void a9(void) { d = sqrt(d) + sqrt(e); e = h2(sqrt(d), sqrt(e)) - g(d) / g(e); }
void b1(void) { switch ((int)d) { case 1: e = 1; break; case 2: e = 2; break; case 5: e = 0;
    break; case 7: d = 0; } }
void b2(int k) { cur->pos[k] = pts[k].pos[0] + pts[i].w; pts[k].n = pts[k].w; next->w += cur->w;
    cur++; }
void b3(void) { register int k; double s = 0.0, t = 1.0; for (k = 0; k < 100; k++) { s += t;
    t /= k + 1; if (t < 1e-9) break; } d = s; }
void b4(void) { double t; t = d; d = e; e = t; }
void b5(int m, int n) { int r, k; for (r = 0; r < m; r++) for (k = 0; k < 3;
    k++) fv[r][k] = r == k ? 1.0 : 0.0; }
void b6(void) { f = ff(f); f = ff(1.5); d = ff(d) + f; }
void b7(void) { ld = lg(ld) * 2; d = lg(d); lg(1.0L); ld = -ld; ld += 1; }
double b8(double x) { return x < 0 ? -x : x; }
double b9(double x, double y) { return x > y ? x : y; }
double c1(double x) { if (x <= 1.0) return 1.0; return x * c1(x - 1.0); }
void c2(double *p, double *q, int n) { while (n--) *p++ = *q++; }
void c3(double *p, int n) { double *q = p + n; while (p < q) *p++ *= 0.5; }
int c4(double *p, int n) { int k, b = 0; for (k = 1; k < n; k++) if (p[k] > p[b]) b = k;
    return b; }
void c5(void) { printf("%5.2f %e %g\n", d, f * 2, d / e);
    printf("%d %f %s\n", i, (double)i / j, "x"); }
double c6(char *s) { double r = 0, k = 1;
    while (*s >= '0' && *s <= '9') r = r * 10 + (*s++ - '0'); if (*s == '.') while (*++s) {
    k /= 10; r += (*s - '0') * k; } return r; }
void c7(void) { long t = l; d = t; t = t / 2; e = t * d; }
void c8(void) { d = (double)i / (double)j; d = i / j; d = i * j * 0.5; f = i; f = i / 2.0; }
int c9(double a, double b) { return a < b ? -1 : a > b ? 1 : 0; }
int e1(double a) { return (int)(a + 0.5); }
long e2(double a) { return a < 0 ? (long)(a - 0.5) : (long)(a + 0.5); }
void e3(double a, double b, double c, double *x1, double *x2) { double t;
    t = b * b - 4.0 * a * c; if (t >= 0.0) { t = sqrt(t); *x1 = (-b + t) / (2.0 * a);
    *x2 = (-b - t) / (2.0 * a); } }
double e4(int n, ...) { double s = 0; double *p = (double *)(&n + 1); while (n-- > 0) s += *p++;
    return s; }
void e5(void) { d += 1; d -= 1; ++d; --f; d = d++; e = d-- * 2; e = ++d + f++; v[i++] = d;
    v[i] += e; v[i]++; }
void e6(void) { double m[3][3]; int r, k; for (r = 0; r < 3; r++) for (k = 0; k < 3;
    k++) m[r][k] = r + k; d = m[1][2]; h2(m[0][0], m[2][2]); }
void e7(void) { if (d != e && f > 2 && i) d = e; else if (f == 1.0f || d < i) e = d; }
void e8(void) { d = 3.14159265358979; e = 2.718281828459045; f = 3.14159; d = 1.0 / 3;
    d = 180 / 3.14159; d = 100; d = 1e6; d = 65536.0; d = 32767; d = 12345678.9; }
