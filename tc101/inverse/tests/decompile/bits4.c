/* opts: -ml -O -G */
/* The value of a stepped bit-field, a field made less, a struct with fields copied whole
   (bitfield.c:36-40, :155-205). Invented, of no program. */
/* text st1: s.b_3++ */
/* text st5: ds.b_3++ */
/* text m3: ds.b_3 -= 2 */
/* text m6: - 2 */
struct A { unsigned a:3; unsigned b:9; unsigned c:4; } s, v[4];
struct D { int a:3; int b:9; int c:4; } ds;
struct F { unsigned a:1; unsigned b:2; unsigned c:5; } fs;
struct H { unsigned a:3; unsigned b:9; int z; } hx, hy, hv[3];
struct R { unsigned lo:4; unsigned hi:4; unsigned char k; } rs, rt, *rp;
struct E { int n; unsigned a:3; unsigned b:9; struct E *next; } *ep;
int h; unsigned n; extern void hh(int);

/* h = s.b++: the unit is copied, stepped in words, and the field taken out of the copy */
void st1(void) { h = s.b++; }
void st2(void) { h = s.a--; }
void st5(void) { h = ds.b++; }
void st7(struct A *p) { h = p->a++; }
int st8(void) { return s.c++; }
void st9(void) { if (s.a++) h = 1; }
void t1(void) { h = s.b++ + 1; }
void t2(int i) { h = v[i].b++; }
void t3(void) { hh(s.a++); }
void t4(void) { while (s.c--) hh(1); }
int t5(struct D *p) { return p->b--; }
void t6(void) { h = ds.c++; n = ds.a--; }
void t7(void) { if (ds.b++ < 0) h = 1; }
void t8(void) { h = fs.b++; }
void t9(void) { h = ep->b++; ep = ep->next; }
void t11(void) { h = s.b++; s.c = h; }
void t12(void) { n = s.b--; if (n) s.a = 1; }
/* x.b -= 2 is a sub; x.b = x.b - 2 adds -2 */
void m1(void) { s.b -= 2; }
void m2(void) { s.a -= 3; s.c -= 1; }
void m3(void) { ds.b -= 2; ds.a -= 1; }
void m4(struct A *p, int a) { p->b -= 5; p->c -= a; }
void m5(void) { s.b = s.b - 2; }
void m6(void) { ds.c = ds.c - 2; ds.a = ds.a - 1; }
void m7(int i) { v[i].b -= 100; }
void st11(void) { ds.c -= 2; ds.a++; }
/* two or four bytes copied whole, a field read in them */
void cp2(void) { hx = hy; h = hx.a; }
void cp3(struct H *p) { hx = *p; hx.a = 1; }
void cp4(void) { struct H k; k = hy; k.b = h; hx = k; }
void c1(void) { rs = rt; h = rs.lo; }
void c2(void) { rs = *rp; rs.hi = 2; rs.k = 1; }
void c3(int i) { hx = hv[i]; hx.a = i; }
void c4(void) { hx = hy; if (hx.a) hx.z = 1; }
void c5(struct H *p) { struct H k; k = *p; if (k.a == 2) h = k.z; }
void c6(void) { hy = hx; h = hx.a + hy.a; }
