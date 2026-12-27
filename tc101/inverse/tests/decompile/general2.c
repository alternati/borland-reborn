/* opts: -ml -O */
/* Variants of what each general rule stands for, written from TCC's source before the rule. Of no
   program. */
/* near: upper10 jump11 */
int a, b, c, d, i, j, k, n;
long l, m;
unsigned u, v;
unsigned long ul;
char ch, s[40];
unsigned char uc;
int t[20];
float x, y;
double dx, dy;
struct P { int i; char c;
long l; int w[3]; } g, *gp, tab[5];
struct B { unsigned f1:3;
unsigned f2:5;
unsigned f3:10; int f4:4; int f5:2; } bf, *bp;
struct W { unsigned w1:4;
unsigned w2:9; int w3:3; int w4:12; int w5:1;
unsigned w6:3; } bw, *wp;
long lt[6]; char far *fp; char *cp, *cq; int *ip;
extern int f(), h(), e(); extern long lf(); extern char *sf();

/* a pointer minus an index (cgoper.c, constfld.c) */
int minus1(char *p, int q){ return *(int *)(p - q); }
long minus3(char *p, int q, int r){ return *(long *)(p + r - q); }
void minus5(char *p, int q){ *(char **)(p - q - 2) = p; }
int minus7(char *p, int q){ return *(int *)(p + -q); }
int minus9(char *p, int q){ return p[-q]; }

/* both halves of c ? x : y (cgexpr.c:324-343) */
void pick2(void){ l = a ? 0x50003L : -1L; }
void pick4(void){ l = a ? 5L : m; }
void pick6(void){ f(a ? 5L : 7L); }
void pick8(int q){ long r; r = q ? 100000L : 70000L; f(r); }
void pick10(struct P *p){ p->l = a && b ? 10L : 20L; }
unsigned long pick12(void){ return (unsigned)(a ? 5 : 7); }

/* a constant stored through a pointer (cgoper.c:210-227, peephole.c) */
void longk1(struct P *p){ p->l = 0; p->l = 0x10002L; gp->l = 1; }
void longk3(void){ long q; q = 5L; f(&q); q = -1L; f(q); }
void longk5(long *p){ *p = 0x20001L; p[1] = 3; p[a] = 4; }
void longk7(void){ gp->l = 0; gp->i = 0; gp->c = 1; }
void longk9(struct P *p){ p[a].l = 3L; }
struct Hlongk11 { int n; int m; }; void longk11(struct Hlongk11 far *p){ p->n = 5; p->m = 6;
    h(p->n); h(p->m); }

/* statements in a loop's test */
void head2(void){ while (a=f(1), b=f(2), c=f(3), d=f(4), a<d) h(b); }
void head4(void){ while (a=f(1), h(2), h(3), h(4), h(5), a) h(b); }

/* p + (n + k) and p + n + k (flowblk.c:537-588) */
char *sum1(char *p, int n){ return p + (n-1); }
int *sum3(int *p, int n){ return p + (n-1); }
char *sum5(char *p, int n, int m){ return p + (n-m); }
void sum7(char *p, int n){ cp = p + (n-1); h(p + (n+2)); }
char *sum9(char *p, int n){ return p + (n-1) - 3; }
char *sum11(char *p, int n){ return n + p - 1; }
char *sum13(char **p, int n){ return p[1] + (n - 1); }
void sum15(char far *p, char far *q){ e(p + f(1) + 2, q + (f(2) + 2)); }
void sum17(char far *p, int n){ char far *q; q = p + n + 2; h(*q); q = p + (n + 2); h(*q); }
struct Qsum19 { char a[6]; }; extern struct Qsum19 *qp19; struct Qsum19 *sum19(int n){ return
    qp19 + (n - 1); }
struct Qsum21 { int a; long b; char c[5]; }; void sum21(struct Qsum21 *p, int n){ gp = p + n + 1;
    gp = p + (n + 1); }

/* l >> 16 (cgexpr.c:371-377) */
void upper2(void){ a = l >> 16; }
int upper4(long q){ return (q >> 16) & 255; }
int upper6(long q){ return (int)(q >> 16) + 1; }
void upper8(void){ a = (int)(l >> 16) == b; if ((int)(l >> 16) == 3) h(1); }
void upper10(void){ a = l << 16 >> 16; m = l << 16; }

/* bit-fields (bitfield.c:64-70) */
void field1(void){ a = bf.f4; }
void field3(void){ a = bp->f4 + 1; }
void field5(void){ a = bw.w3; }
void field7(void){ if (bf.f4) h(1); if (bw.w5) h(2); }
int field9(struct B *p){ return p->f5 * p->f4; }
void field11(void){ a = bf.f1; b = bf.f3; u = bp->f2; }
struct S { int p:3; int q:5; unsigned r:8; } qs; void field13(void){ qs.p = qs.q; a = qs.r; b =
    qs.p; }

/* the value of a bit-field's assignment (bitfield.c:137-140) */
void setf1(void){ bf.f3 = a; }
void setf7(void){ bf.f1 = a + b; bf.f2 = f(1); }
void setf9(void){ a = bf.f1 = 3; }

/* a pointer or index stepped inside an expression (constfld.c:91-135) */
int step1(int q){ return f(--gp, q); }
void step3(void){ t[n] = *--ip; }
void step5(void){ f(a, --i); f(a, *++cp); }
void step7(void){ register char *p = cp; f(--p, a); f(*--p); a = *--p; f(p); }
void step9(void){ --cp; f(cp, a); }
void step11(void){ if (*--cp == 3) h(1); if (--i) h(i); }
void step13(void){ gp -= 2; f(gp, a); f(gp += 2, a); }

/* a function without calls */
void noreg2(void){ { register int q; for (q = 0; q < 10; q++) t[q] = q; } { register char *p; for
    (p = s; *p; p++) *p = 0; } }

/* break, continue and return, with jumps that stay without -O (stmtc.c:764) */
void jump1(char *p, char *q){ while ((*q++ = *p++) != 10) continue; }
void jump3(void){ while (f(1)) ; }
void jump5(void){ while (f(1)) { h(1); continue; } }
void jump7(void){ switch (a) { case 1: h(1); break; case 3: break; case 4: break; case 5: h(3); }
    }
void jump9(void){ switch (a) { case 1: h(1); break; case 2: h(2); break; default: break; } }
void jump11(void){ while (a) { h(1); break; } h(2); }
void jump13(void){ if (a) { h(1); } else ; while (f(2)) { if (b) continue; h(2); } }

/* an object whose address is taken, and its parts */
int whole2(int q){ struct P o; o.i = q; o.w[1] = 3; f(&o); return o.w[2]; }
int whole4(void){ char q[40]; int r; r = f(a, q, 40); return r + q[3]; }
void whole6(void){ int r, o; f(&r); o = a; f(&o); h(r + o); }
void whole8(void){ char q[2]; q[0] = f(); q[1] = 0; h(q); }
void whole10(void){ int q[2]; q[0] = f(); q[1] = 0; h(q); }
int whole12(void){ struct P o; int r = f(&o); int w = h(1); f(&r, w); return o.i; }
void whole14(void){ char b[8]; int i; for (i = 0; i < 8; i++) b[i] = f(i); h(b[7] | b[3] << 8); }
int whole16(int n){ int k[6], m; for (m = 0; m < n; m++) k[m] = m; m = f(n); return k[5] + m; }
int whole18(int n){ long k[4]; int i; for (i = 0; i < n; i++) k[i] = i; h((int)k[3]); return
    (int)k[2]; }

/* far pointers compared in order (cgexpr.c:647-757) */
int order2(char *p, char *q){ return p < q; }
void order4(char *p, unsigned q){ while (*p) p++; if (q < u) h(1); if ((unsigned)p > q) h(2); }
void order6(char *p){ cp = p; if (*cp && cp < cq) h(*cp++); }

/* the end of an arm merged with a loop's body (crossjmp.c:99-151) */
int tail1(void){ if (a) { h(1); b = c; } else { h(2); b = 10; } while ((c = f(1)) != 0) { h(c); b
    = c; } return b; }
void tail3(void){ if (f(1)) { h(4); a = 1; } else { while (f(2)) { h(3); a = 1; } h(5); } }
int tail5(int q){ if (q) { h(1); h(9); } else { e(1); a = 3; } do { h(7); if (f(1)) { h(9); } }
    while (f(2)); return q; }

/* two statements that end alike */
void twice2(int q){ if (a > b) t[q] = c; else t[q] = d; }
void twice4(struct P *p, int q){ if (q) p->w[q] = 1; else gp->w[q] = 1; }
void twice6(void){ if (a) f(l, 3); else f(m, 3); f(a ? l : m, 3); }

/* jumps that nothing reaches */
void left4(void){ switch (a) { case 1: h(1); b = c ? 3 : 4; break; case 2: b = d ? 1 : 9; break;
    case 3: h(3); b = 7; } }

/* an arm that leaves no code (jumpopt.c:371-386) */
void idle2(int q){ q ? (void)f(1) : (void)0; }
void idle4(int q){ q > 3 ? (void)f(1) : (void)0; h(2); }
void idle6(int q){ q && a ? (void)f(1) : (void)0; q || b ? (void)0 : (void)h(1); }
void idle8(int q){ if (q) f(1); else ; h(1); }
int idle10(int q){ q ? (void)f(1) : (void)0; return q; }
