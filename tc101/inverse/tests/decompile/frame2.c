/* opts: -mm -O -a */
/* Structs in the frame. Invented, of no program. */
struct O { char c; int n; }; struct T { char c; int n; int m; };
struct U { int c; char n; int m; }; struct V { char a; char b; char c; int n; };
struct W { char c; long n; char d; }; int h; long lh;
extern int po(struct O *), pu(struct U *), pv(struct V *), pw(struct W *), pc(char *);
extern int two(char *, int *), pi(int *);

/* everything but a char is at an even place (frame.c:63-66, :88-91): a word at an odd one, or a
   byte with a hole above it, is a member */
void odd1(int a) { struct O s; s.c = 1; s.n = a; po(&s); h = s.n; }
void odd2(int a) { struct T s; s.c = 1; s.n = a; s.m = a * 2; h = s.n + s.c + s.m; }
void odd3(int a) { char k; struct O s; k = a; s.c = k; s.n = a; po(&s); h = s.n + k; }
void odd4(int a) { struct V s; int i; s.a = 1; s.n = a; i = pv(&s); h = s.n + i + s.c; }
void odd5(int a) { char c[2]; int n; c[0] = a; n = pc(c); h = n * h; pc(c); h = n; }
/* and the parameters are words (frame.c:345-376) */
void par1(struct O s) { h = s.n + s.c; }
void par2(struct O s, int k) { h = s.n + s.c; s.n = k; po(&s); }
void par3(int k, struct W s) { lh = s.n + s.d; s.n = k; pw(&s); }
void par4(int a, struct U t) { struct U s; s = t; s.m = a; pu(&s); h = t.m; }
/* no struct */
void own1(int a) { char c; int n; char d; c = a; n = 3; d = c + 1; two(&c, &n); h = d + n; }
/* a variable of a block has the place of its neighbour's (frame.c:95-103) */
void blk1(int a) { if (a) { int k; k = 3; pi(&k); h = k; } else { int m[4]; m[1] = 2; pi(m); h = m[1]; } }
void blk2(void) { { char k[5]; pc(k); h = k[1]; } { char m[8]; pc(m); h = m[1]; } }
