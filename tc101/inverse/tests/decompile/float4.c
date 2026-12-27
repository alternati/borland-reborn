/* opts: -mm -ff- -G -O */
/* -ff-: a cast rounds, by way of the frame */
/* text c2: (float)(d + e) */
extern double d, e; extern float f; extern long double q; extern int i;
extern double g(double);
void a(void) { f = (float)d * f; }
void b(void) { d = (float)d * f; }
void c(void) { f = f * d; }
void c1(void) { d = f * d; }
void c2(void) { d = (float)(d + e); }
void c3(void) { d = (double)(q + e); }
void c4(void) { if ((float)d > f) i = 1; }
void c5(void) { d = (float)i; }
void c6(void) { d = (float)d; }
void c7(void) { d = f = e; }
void c8(void) { d = (float)i * e; }
double n(int c) { return c ? g(e) : f; }
double n1(int c) { if (c) return g(e); return f; }
double n2(int c) { return c ? d : f; }
double n3(int c) { return c ? g(e) : g(d); }
double n4(int c) { if (c) return g(e); return g(d); }
double n5(int c) { return c > 2 ? 1.0 : c < 0 ? 0.5 : 3.0; }
void m(void) { q = (double)q; }
void m1(void) { q = (double)(q + d) * e; }
void m2(void) { q = (float)(q + d) * (float)(e + d); }
void m3(void) { q = (float)(q + d) * (double)(e + d); }
void m4(void) { d = (float)g(d) + (float)1.1; }
void m5(void) { float x; x = d; e = x; f = x; }
void m6(void) { float x; x = d; e = x; }
double g(double);
