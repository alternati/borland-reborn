/* opts: -mc -O -Z -G */
/* Variants of what each general rule stands for, written from TCC's source before the rule. Of no
   program. */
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
int minus2(char *p, int q){ return *(int *)(p - q + 4); }
void minus4(char *p, int q){ *(int *)(p - q) = 5; }
int minus6(int q){ return *(int *)(s + 10 - q); }
void minus8(char *p, int q, int r){ h((int *)(p - (q + r))); *(int *)(p - (q + r)) += 3; }

/* both halves of c ? x : y (cgexpr.c:324-343) */
void pick1(void){ l = a ? 5L : 7L; }
void pick3(void){ l = a > b ? 0L : 1L; }
void pick5(void){ l = a ? m : 5L; }
long pick7(int q){ return q ? 1L : 2L; }
void pick9(void){ l = a ? 1L : b ? 2L : 3L; }
void pick11(void){ ul = (unsigned)(a ? 5 : 7); f((unsigned long)(unsigned)(b ? 1 : 2)); }
void pick13(void){ l = a ? 5 : 7; f((long)(b ? 1 : 2)); }

/* a constant stored through a pointer (cgoper.c:210-227, peephole.c) */
void longk2(void){ l = 0; m = 0x10002L; }
void longk4(void){ lt[a] = 0; lt[2] = 7; }
void longk6(char far * far *p){ *p = 0; fp = 0; }
void longk8(int *p){ p[0] = 1; p[1] = 2; a = 0; b = 0; }
struct Hlongk10 { int n; int m; int t[4]; }; void longk10(struct Hlongk10 far *p, int q){ p->n =
    0; p->m = 573; while (p->n < 2) p->t[++p->n] = q; p->t[--p->m] = 1; }

/* statements in a loop's test */
void head1(void){ while (a=f(1), b=f(2), c=f(3), a<c) h(b); }
void head3(void){ while (a=f(1), b=f(2), c=f(3), d=f(4), i=f(5), a<d && b) { h(b); h(c); } }
void head5(int q){ register int r; while (r=f(q), a=r, b=r+1, c=r+2, d=r+3, r != q) if (h(r))
    break; }

/* p + (n + k) and p + n + k (flowblk.c:537-588) */
char *sum2(char *p, int n){ return p + (n+1); }
char *sum4(char *p, int n, int m){ return p + (n+m); }
char *sum6(char *p, int n){ return p + n - 1; }
char *sum8(char *p){ return p + (a*2 + b); }
int sum10(char *p, int n){ return p[n-1] + *(p + (n+1)); }
char *sum12(int n){ return s + (n - 1); }
struct P *sum14(struct P *p, int n){ return p + (n-1); }
void sum16(char *p){ cp = p + f(1) + 2; cp = p + (f(1) + 2); }
struct Qsum18 { char a[6]; }; extern struct Qsum18 *qp18; struct Qsum18 *sum18(int n){ return
    qp18 + n - 1; }

/* l >> 16 (cgexpr.c:371-377) */
void upper1(void){ if ((l >> 16) & 7) h(1); }
void upper3(void){ a = ul >> 16; u = ul >> 16; }
void upper5(void){ m = l >> 16; m = ul >> 16; }
void upper7(void){ f((int)(l >> 16)); f(l >> 16, a); }
void upper9(void){ ch = l >> 16; a = (l >> 16) & 0x8000; }
void upper11(void){ if ((ul >> 16) & 7) h(1); a = (int)(ul >> 16) & b; }

/* bit-fields (bitfield.c:64-70) */
void field2(void){ a = bf.f5; }
void field4(void){ if (bf.f4 == -2) h(1); }
void field6(void){ a = bw.w4; b = bw.w5; }
void field8(void){ h(bf.f4, wp->w3); }
void field10(void){ a = (bf.f4); }
struct S { int p:3; int q:5; unsigned r:8; } qs; int field12(struct S *o){ return qs.p + o->q; }
void field14(void){ a = (b << 8) >> 12; a = (b << 10) >> 12; c = (ch << 10) >> 13; }

/* the value of a bit-field's assignment (bitfield.c:137-140) */
void setf2(void){ a = bf.f2 = b; }
void setf4(void){ bw.w2 = 600; bf.f3 = 0; bf.f3 = 1023; }
void setf6(void){ bf.f4 = a; bf.f5 = -1; bw.w5 = 1; }

/* a pointer or index stepped inside an expression (constfld.c:91-135) */
int step2(int q){ return f(gp++, q); }
void step4(void){ f(--i, a); f(i++, a); }
void step6(char *p){ f(--p, a); f(p); }
int step8(void){ return *--cp; }
void step10(void){ --i; f(t[i], a); i++; }
void step12(void){ a = t[--i] + 1; s[++j] = a; }

/* break, continue and return, with jumps that stay without -O (stmtc.c:764) */
void jump4(void){ for (i = 0; i < n; i++) continue; }
void jump6(void){ do { h(1); if (a) continue; h(2); } while (f(2)); }
void jump8(void){ for (;;) { if (f(1)) break; h(1); continue; } }
void jump12(void){ do continue; while (f(1)); }
int jump14(int q){ for (;;) { switch (q) { case 1: h(1); break; case 2: return 1; case 3: return
    3; default: return -2; } } }

/* an object whose address is taken, and its parts */
int whole1(char *p, int q){ struct P o; int r; o.i = q; o.c = 1; o.l = 0; r = f(&o, 3,
    sizeof(o)); if (r) return r; h(o.w[2]); return f(&o); }
void whole3(void){ struct { char *a; int b; long c; int d[9]; } o; o.a = s; o.b = 5; o.c = 0;
    f(&o); while (o.b) { o.b--; e(&o); } h(o.d[1]); }
void whole5(void){ struct P o; int r; f(&r, &o); h(o.i, o.c, r); }
int whole7(void){ long r; long o = l; f(&o); r = lf(1); o += r; f(&o, r); return 0; }
void whole9(void){ char q[6]; q[0] = f(); q[1] = 1; q[5] = 0; h(q); }
void whole11(int n){ long r[3]; r[2] = l; f(r, n); m = r[1]; }
void whole13(char *p, int r, int o){ struct P x; char c = 5; x.i = r; f(&c, &x, 12); h(c, o); }
void whole15(int n){ int k[9]; int i; k[1] = 0; for (i = 1; i < n; i++) k[i + 1] = k[i] + f(i);
    if (k[8]) h(1); }
int whole17(int n){ int m, k[6]; k[5] = 1; m = f(n); return k[n] + m; }

/* far pointers compared in order (cgexpr.c:647-757) */
void order1(char *p, char *q){ char *r; for (r = p; r < q; ++r) h(*r); }
int order3(int *p){ while (*p) { if (p >= ip) return 1; p++; } return 0; }
void order5(struct P *p, struct P *q){ p->i = 1; if (p > q) h(p); if (gp <= p) h(1); }
int order7(char *p, char *q){ register char *r = p; while (r < q && *r) r++; return *r; }

/* the end of an arm merged with a loop's body (crossjmp.c:99-151) */
void tail2(void){ if (a) { h(1); d = i; e(3, a); } while (f(2)) { h(2); d = i; e(3, a); } }
void tail4(void){ if (a) { h(1); a = b; } else h(3); for (i = 0; i < n; i++) { h(2); if (t[i]) {
    h(1); a = b; } } }

/* two statements that end alike */
void twice1(char *p, int q){ if (a) h(p[q + 1]); else h(s[q + 1]); }
void twice3(int q){ h((a ? s : cp)[q]); }
void twice5(int q){ t[q] = a ? c : d; }

/* jumps that nothing reaches */
void left1(struct P *p){ int r; for (r = 0; r < 2; r++) if (f(r)) { h(1); p->i = p->c ? 0 : 1;
    return; } p->i = p->w[1] ? -3 : 0; }

/* an arm that leaves no code (jumpopt.c:371-386) */
void idle1(int q){ switch (q) { case 1: if (a) { h(1); h(7); } b = 0; e(3, 4); break; case 2:
    h(5); b = 0; e(3, 4); break; case 3: h(9); } }
void idle3(int q){ q ? (void)0 : (void)f(1); }
void idle5(int q){ q ? (void)f(1) : (void)h(2); }
void idle7(int q){ q ? (void)(a = 3) : (void)0; }
void idle9(int q){ (q) ? (void)0 : (h(1), f(2)); }
