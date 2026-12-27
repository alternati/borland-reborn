/* opts: -mc -O -Z -G -a */
/* Bit-fields of more than a byte. Invented, of no program. */
struct A { unsigned a:3; unsigned b:9; unsigned c:4; } s, w, v[4];
struct B { char n; unsigned a:7; unsigned b:9; int z; } bs;
struct C { unsigned a:12; unsigned b:4; unsigned c:1; unsigned d:14; } cs;
struct D { int a:3; int b:9; int c:4; } ds;
struct E { int n; unsigned a:3; unsigned b:9; unsigned c:6; unsigned d:7; int e; struct E *next; };
int h; unsigned n; extern int fi(int);

/* a field across a byte's edge is a word (bitfield.c:53-79, :86-140) */
void word1(int a) { s.b = a; h = s.b + s.c; }
void word2(int a) { ds.b = a; h = ds.b + ds.c; }
void word3(struct A *p) { p->b = h; if (p->b == 5) p->a = 1; }
void word4(struct A *p) { p->b++; p->c += 2; }
void word5(int a) { bs.b = 300; bs.a = a; h = bs.b; }
int word6(struct B *p, int i) { p += i; return p->b + p->a; }
void word7(void) { if (s.b) h = s.b; s.b = s.c; }
void word8(int a) { cs.a = 4000; cs.d = a; cs.c = 1; }
int word9(int a) { return s.b = a; }
void word10(void) { h = ++s.b; s.b -= 3; }
void word11(int i) { v[i].b = fi(i); v[i].c = v[i + 1].b; }
void word12(struct E *p) { while (p) { if (p->b > 300 && p->d) p->b = 0; p = p->next; } }
void word13(struct E *p, int a) { p->d = a; p->c = a; p->b = h; h = p->e; }
void word14(int a) { if (s.c) s.c = 0; else s.b |= a; }
void word15(void) { s = w; s.b = w.b; }
void word16(struct A *p, int a) { struct A k; k.a = a; k.b = p->b; k.c = 1; *p = k; }
/* an unsigned does the same, but for where v & k is */
void plain1(int a) { n &= 0xF007; n |= (a & 511) << 3; h = n; }
int plain2(void) { return n >> 3 & 511; }
