/* opts: -ml */
/* Numbers of the 8087: structs, arrays, parameters and locals, a static that is kept as no
   constant is, a cast that only the order shows. */
/* text stat: data_0 */
/* text order: (float)vals.d_8 * f */
double sqrt(double), fabs(double), atof(char *), sin(double), cos(double), tan(double),
    exp(double), pow(double, double);
struct v { double x, y; float w[3]; int n; };
struct v tab[10], *cur; extern struct v near *np; static double st = 2.5, stw;
    static float sf[4] = { 1.5, 2.5, 3.5, 4.5 };
extern double vals[], mat[4][5]; extern float far *fp; extern int cnt; extern long tot;
extern unsigned uu; extern char *s;
int printf(const char *, ...);
double dist(struct v *a, struct v *b) { double dx = a->x - b->x, dy = a->y - b->y;
    return sqrt(dx * dx + dy * dy); }
double mean(double *p, int n) { double s = 0; int i; for (i = 0; i < n; i++) s += p[i];
    return n ? s / n : 0.0; }
float maxf(float *p, int n) { float m = p[0]; while (--n > 0) if (p[n] > m) m = p[n]; return m; }
void scale(double k) { int i, j; for (i = 0; i < 4; i++) for (j = 0; j < 5; j++) mat[i][j] *= k; }
int sgn(double x) { if (x < 0) return -1; if (x > 0) return 1; return 0; }
double poly(double x) { return ((3.0 * x + 2.0) * x - 1.5) * x + 0.25; }
double root(double a, double b, double c) { double t = b * b - 4 * a * c;
    if (t < 0.0) return -1.0; return (-b + sqrt(t)) / (2 * a); }
void show(void) { int i; for (i = 0; i < cnt; i++) printf("%d %f %g\n", i, vals[i], tab[i].w[1]);
    printf("%Lf\n", (long double)stw); }
double stat(void) { stw += st; return stw * st; }
int near2(double a, double b) { return fabs(a - b) < 1e-6; }
unsigned conv(double d) { uu = d; tot = d * 100 + .5; return (unsigned)d; }
double conv2(unsigned u, long l, unsigned long ul, char c, unsigned char b) {
    return u + l * 2.0 + ul / 3.0 + c - b; }
void upd(int i) { tab[i].x += 1.0; tab[i].n = tab[i].y; tab[i].w[2] -= sf[i];
    cur->y = np->x * np->w[0]; fp[i] = -fp[i]; }
double pw(double x, int n) { double r = 1.0; for (; n; n >>= 1) { if (n & 1) r *= x; x *= x; }
    return r; }
double expr(double a, double b, double c, double d) {
    return (a + b) * (c + d) / ((a - b) * (c - d)) - (a / (b +
    c) - d / (a + c)) * (b - (c - (d - a))); }
int cmp(const void *a, const void *b) { double x = *(double *)a - *(double *)b;
    return x < 0 ? -1 : x > 0; }
long double lng(long double a, float b) { long double t; t = a * b; a = t - 1; return a / t; }
double inp(void) { char b[80]; double r; do { r = atof(s); } while (r <= 0.0 || r >= 100.0);
    return r; }
double loc(int n) { double a[4]; float b[3]; a[n] = 1.0; b[n] = a[n]; a[0] = a[1] + b[2];
    return a[n] * b[0]; }
void both(double a) { if (a > 1.0 && a < 5.0 || a == 10.0) cnt = 1; else if (a != 3.5) cnt = 2;
    while (a) { a = a - 1; cnt++; } if (!a) cnt = 0; }
double nest(double x) { return sin(cos(x) * 2.0) + pow(x, tan(x)) * exp(-x); }
double inita(int i) { static double t[3] = { 1.5, 2.5, 3.5 }; double u[2] = { 7.0, 8.0 };
    float g = 2; return t[i] + u[i] * g; }
extern double e; extern float f; extern int i; extern long double q;
void order(void) { vals[0] = (float)vals[1] * f; vals[2] = f * vals[1]; }
void order2(void) { e = (float)e - i; e -= (double)q; e /= (double)(q * f); if (q > i + e) i = 1;
    }
double arms(int c) { return c ? sin(e) : f; }
double arms2(int c) { if (c) return sin(e); return f; }
int early(double x) { return x; }
long wide(float x) { return x * 2; }
float narrow(int k) { return k; }
