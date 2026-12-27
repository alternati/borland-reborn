/* opts: -ms -f287 -N */
/* fnstsw ax, the stack check, old style parameters, constants of the three sizes. */
/* near: under */
/* text ten: 0.1L */
/* text four: 0.1f */
extern double d, e; extern float f; extern int i; extern long l; extern unsigned u;
extern unsigned long ul; extern unsigned char uc; extern char c; double g(double);
void a1(void) { double x; int k; long m; x = d * 2; k = x; m = ul; d = m + g(x) * g(e) + ul;
    if (d > x) d = k + g(d) * u; }
void a2(void) { d = ul; d = l; d = u; d = uc; d = c; d = i + 1; d = (long)i; d = 3; }
void a3(int k) { int x; x = i; d = x; d = k; d = x * f; }
void a4(void) { d = f++ * 2; d = f++; d = (e = f) + 1; d = d++ + e; }
void a5(void) { long double x; x = g(d); d = x + g(e); }
void a6(void) { ul = d; uc = d; c = d; u = d; ul += d; uc += d; ul = ul * d; if (ul > d) i = 1; }
float a7(double x) { return x; }
double b1(double x) { return g(x); }
void b2(double x) { g(x); }
double b3(double x) { return x > 0 ? x : -x; }
double b4(int c) { d = c ? g(d) : g(e); return c ? g(e) : f; }
double b5(int c) { return d * (c ? e : f); }
double b6(int c) { return g(d) * (c ? g(e) : f); }
int b7(int c) { return c && d > 1 ? i : 3; }
void b8(void) { d = d * 1.0; d = d + 1.0; d = 1.0 * d; d = 2.0 * d; d = d * 2; d = f + 2;
    d = f + 2.5; d = 2 + f; d = d - 1; d = 1 - d; d = f - 1; d = 1 / d; d = i + 1.5; d = i * 2.0;
    d = i - 0.5; d = 0.5 - i;}
extern long double q; extern double ten4(double);
float kr(x, y) float x; double y; { return x + y; }
void old(void) { kr(f, d); kr(1, 2); }
void ten(void) { q = 0.1; q = 0.1L; q = q * 0.1L; q = 2.5L; q = 1.0L; q = 1e4000L; }
void four(void) { d = 0.1f; f = 0.1; d = 16777216.0; d = 16777217.0; d = -1.0; d = -0.0;
    d = 1e39; }
void eight(void) { d = 1e300; d = 1e-300; d = 0.1; d = 1.7976931348623157e308; d = 1e309; }
/* a constant too small, that no decimal gives: TCC reads it as 0, but works it out */
void under(void) { d = 1e-300 * 1e-20; }
