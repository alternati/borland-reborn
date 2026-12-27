/* opts: -ms -O */
/* What is on each side of the conditions of TCC that the rules stand for. Invented, of no
   program. */
/* near: mconsts29 margs7 nlong15 */
int a, b, c, d, i, j, k, n; long l, m, q4; unsigned u, v, w; unsigned long ul, um; char ch, dh,
    s[40]; unsigned char uc, ud;
int t[20], tt[6][4]; float x, y; double dx, dy, dz; long double lx; struct P { int i; char c;
    long l; int w[3]; struct P *nx; } g, *gp, tab[5];
struct B { unsigned f1:3; unsigned f2:5; int f4:4; int f5:2; unsigned f6:1; unsigned f7:1; } bf,
    *bp; struct R { char n[14]; int v; } rec, *rp, rt[4];
long lt[6]; char far *fp, far *fq; int far *ip4; char *cp, *cq; int *ip, *iq; struct P far *gf;
    char ct[5][8]; double dt[6]; char *names[4];
union U { long l; int i[2]; char c[4]; } un, *up;
extern int f(), h(), e(); extern long lf(); extern char *sf(); extern double df(); extern int
    p1(int), p2(int, long), p3(char *, int); extern void pv(char *); extern char far *ff();
extern int pascal ps(int, int); extern long pascal pl(long);
int __abs__(int); void __int__(int); unsigned char __inportb__(int); void __outportb__(int,
    unsigned char); void __emit__();

void marms45(int q) { f(q ? "a" : "b"); }

void mlshift9(void) { l = (long)a << 16 | u; }
long mlshift22(long q, int r) { return q << r + 1; }
void mlshift28(void) { f(l << 16, l >> 16); }

void mincdec8(void) { if (--l) f(1); if (l++) f(2); }
int mincdec47(char *q) { int r = *q++; return r + *q; }
long mincdec54(long *q) { return *q++ + *++q; }

void mopassign28(void) { l = m = 0; l = m = a; a = l = m; }

void mlcmp12(void) { if ((l = m) == 5) f(1); if ((l = lf(1)) != 0) f(2); if ((l = m) < q4) f(3); }

void mconsts7(void) { u = v + 3 - 1; u = v - 1 + 3; u = v - 1 - 2; }
int mconsts21(int q) { int v2[8]; f(v2); return v2[q - 1] + v2[q + 1] + v2[2]; }
int mconsts23(int q, int r) { return tt[q][r] + tt[q - 1][r + 1] + tt[2][q] + tt[q][2]; }
int mconsts29(int *r, int q) { return r[-1] + r[q - 1] + *(r - q) + *(r + q + 1); }

void mshifts4(void) { ch <<= 3; ch <<= 4; uc >>= 3; uc >>= 4; ch = dh << 2; ch = dh >> 5; }

void margs3(void) { f(&a); f(&l, a); f(s); f(s + 3, a); f(&t[2], &g.l); f(&g); }
void margs7(int q) { f(q ? cp : cq, 0); f(0, q ? cp : cq); f(q ? l : m); f(q ? a : b, q ? 1 : 2);
    }
void margs19(int (*q)()) { q(1); (*q)(a, b); f(q); f(margs19); f((*q)()); }
void margs21(void) { f(g); f(bf); f(rec); f(un); f(*gp, a); }

void mfars9(char *q, char *r) { cp += q - r; cp -= a; cp = cp + (q - r); }
int mfars14(int (*q)[4], int r) { return q[r][1] + q[1][r] + q[r][r]; }
void mfars29(int q) { l = q; f(q); lt[q] = q; gp->l = q; gp->l = (unsigned)q; }

double mfps9(double *q, int r) { double v2 = 0; int k2; for (k2 = 0; k2 < r; k2++) v2 += q[k2] *
    q[k2]; return v2; }

void mbits5(void) { bf.f1 = a; bf.f2 = b; bf.f4 = a; bf.f5 = b; bf.f6 = a; }
void mbits7(void) { bf.f1++; bf.f2--; ++bf.f4; }
void mbits9(void) { bf.f1 = bf.f2; bf.f4 = bf.f5; bp->f1 = bf.f1; bf.f6 = !bf.f7; }

int mframe7(void) { struct P q; q.i = 1; q.l = 5; return q.i; }

void mloops3(int q) { while (f(1)) ; do ; while (f(2)); for (; f(3); ) ; }

void mjumps10(int q) { if (q) ; h(1); }
void mjumps13(int q) { if (q && f(1)) ; h(1); }
void mjumps15(int q) { if (q && 0) h(1); h(2); }
void mjumps20(int q) { if (q) { if (a) h(1); else h(2); } else h(3); }

/* jumpopt: a test whose jump is gone */
void ndead1(int q) { if (q > 3) ; a = 1; }
void ndead3(int q) { while (f(q)) { if (q & 4) ; h(1); } }
void ndead5(int q) { if (q && a) ; f(2); }
int ndead7(int q) { if (u < v) ; return q; }

/* cgexpr, cgoper: longs */
long nlong1(int q) { return (long)q << 16; }
void nlong3(int q) { l = l << 16; m = (l >> 16) + q; }
void nlong5(void) { if (ul >> 16) f(1); a = ul >> 16; }
void nlong7(void) { if ((l = lf(1)) > 5) f(2); }
void nlong9(void) { if ((l += m) < 0) f(1); if (--ul) f(2); }
long nlong11(long q, long r) { return q / r; }
unsigned long nlong13(unsigned long q) { return q * 3; }
void nlong15(unsigned q) { gp->l = q; *(unsigned long *)ip = q; }
void nlong17(unsigned long q) { um = q + 0xFFFFFFFFL; um = q - 70000L; }
void nlong19(int q) { a += l; b -= m * 2; q += l + m; f(q); }

/* codepass, emitinsn: shifts, inc and dec of words and bytes */
void nshort2(int q) { a <<= 2; a <<= 1; b >>= 3; b >>= 1; u >>= 4; f(q); }
int nshort4(int q) { return q - 1 - 1; }
void nshort6(int q) { ch++; ch++; uc -= 2; a -= 3; b += 2; q += 3; f(q); }
int nshort8(int *q) { return 1 << (*q)++; }
void nshort10(char q) { ch *= q; uc = uc * 3; ch = q * dh; }

/* cgcall: arguments */
void npush1(void) { f(a += 3); f(b -= 1, 2); f(--c); }
void npush3(char *q) { f(*++q); f(*q++, *q); f(q += 2); }
void npush5(long q) { f(q >> 16); f((int)q, (int)(q >> 16)); }
void npush7(int q) { h(q, ps(a, pl(q))); ps(1, q); }
void npush9(int q) { f(npush9, h); f(q ? npush9 : f); }

/* constfld HOIST_SIDE_EFFECTS: initialisers */
int ndecl1(char *q) { int r = *q++; int v2 = *q++; return r * v2 + *q; }
int ndecl3(int q) { int r = q++, v2 = q--; return r + v2 + q; }
long ndecl5(long *q) { long r = *q++; f(q, r); return r; }
void ndecl7(int q) { int r = t[q++]; int v2[4]; v2[0] = r; f(v2, q); }
int ndecl9(char *q) { int r; r = *q++; f(r); return *q; }

/* stmtc: the forms of the loops */
void nloop2(int q) { int r; for (r = 0; r < q; r++) { int v2; for (v2 = 0; v2 < 3; v2++) f(v2);
    h(r, 1); } }
void nloop4(int q) { int r = 0; while (r < q) { if (f(r)) continue; h(r); r++; } }
void nloop6(char *q) { while (*q) { while (*q == ' ') q++; f(q); h(1); } }
void nloop8(int q) { do { if (!f(q)) continue; h(q); } while (--q); }
int nloop10(int q) { while (1) { if (f(q)) return 1; if (h(q)) break; } return 0; }

/* regvars: the 8087 leaves AX free */
double nregs1(double *q, int r) { double v2 = 1; while (r--) v2 *= *q++; return v2; }
double nregs3(int q) { double v2 = 0; int k2; for (k2 = 0; k2 < q; k2++) v2 += dt[k2] * dt[k2];
    return v2; }
double nregs5(double *q, int r, int v2) { return q[r] * q[v2] - q[r + 1]; }
int nregs7(int q, int r) { int v2 = q; while (r) { int k2 = v2 % r; v2 = r; r = k2; } return v2; }

/* storage, frame: whose is a place */
int nplace2(int q) { char v2[20]; sf(v2); return v2[q + 3]; }
void nplace4(int q) { int v2[6]; int r; for (r = 1; r < 6; r++) v2[r] = v2[r - 1] + q; f(v2); }
int nplace6(struct P *q, int r) { return q->w[r] + q[r].w[0]; }
int nplace8(char *q, char *r) { return r - q > 10 ? 1 : 0; }
int nplace10(int *q, int *r) { return r - q; }

void nmachine2(int q) { a = __abs__(q - b); f(__abs__(a)); if (__abs__(q) > 3) f(1); }
int nmachine4(void) { _AH = 9; _DX = a; __int__(0x21); return _AX; }
void nmachine6(void) { __emit__((char)0xFA); a++; __emit__((char)0xFB); }

/* switch.c, jumpopt.c, crossjmp.c */
void oswitch1(int q) { switch (q) { case 1: f(1); break; case 2: break; case 9: h(3); break; } }
void oswitch3(int q) { switch (q) { case 1: f(1); break; case 5: default: h(1); break; case 7:
    f(2); } }
int oswitch5(int q) { switch (q) { case 1: return 4; case 100: return 5; case 1000: return 6;
    case -5: return 7; default: return 0; } }
void oswitch7(int q) { switch (q) { case 10: f(1); break; case 11: f(2); break; case 12: f(3);
    break; case 13: f(4); break; case 14: f(5); } }
void oswitch9(char q) { switch (q) { case 'a': f(1); break; case 'b': case 'z': f(2); break; case
    '0': f(3); } }
void oswitch11(long q) { switch (q) { case 1: f(1); break; case 40000L: f(2); break; case 3:
    f(3); } }
void oswitch13(int q) { while (f(q)) switch (q) { case 1: f(1); break; case 2: continue; case 3:
    return; } }
void oswitch15(int q) { switch (q & 3) { case 0: a++; case 1: a++; case 2: a++; case 3: a++; } }
void oswitch17(int q) { switch (q) { case 1: if (a) { f(1); break; } f(2); break; case 2: if (b)
    break; f(3); } h(1); }
void oswitch19(int q) { if (q == 1 || q == 2 || q == 7) f(1); else f(2); }

/* cgexpr.c NOT, constfld.c, stmtc.c */
int onotx1(int q) { return !q; }
int onotx3(int q) { a = !q; b = !!q; return !(q - 1); }
int onotx5(long q) { return !q; }
int onotx7(double q) { return !q; }
void onotx9(int q) { f(!q, !a); if (!q == a) f(1); }
void onotx11(char *q) { *q++; q++; f(*q); }
double onotx13(int q) { if (q) return df(q); return 0; }
int onotx15(int q) { if (q) return f(q); }
int onotx17(int q) { return f(f(q)) || f(2); }

/* regvars.c, frame.c, peephole.c */
int ovol1(int q) { volatile int r = q; f(1); return r; }
void ovol3(int q) { volatile int r; for (r = 0; r < 9; r++) f(q); }
int ovol5(int q) { char v2[] = "abc"; struct P v3 = { 1, 'c', 5L }; f(v2, &v3); return v3.i; }
void ovol8(q, r) float q, r; { x = q; y = r; }
void ovol10(int q) { l = q ? m : 0; gp->l = q ? 0 : l; }

/* simple forms (cgexpr.c, constfld.c, flowbl */
int optr1(struct P *q, int r) { return q[r].i + q[r].w[2]; }
void optr3(struct P *q, int r) { q->w[r] = 1; q->w[r + 1] = 2; q->w[r - 1] = q->w[0]; }
int optr5(int q, int r) { return tt[q][r] + tt[q + 1][r]; }
char optr7(int q) { return names[q][0] + *names[q + 1]; }
void optr9(char **q) { while (*q) f(*q++); }
void optr11(char *q, int r) { while (r-- > 0) *q++ = 0; }
void optr13(int q) { int v2[5], r = 0; do v2[r++] = q; while (r < 5); f(v2); }
void optr15(struct P *q) { q->nx->i++; q->i += q->nx->i; *q->w = 3; }
void optr17(int q) { fp += q; *fp++ = 1; ip4[q] = 2; gf->i = gf->w[q]; }

/* what a first form of the mends lost: a saved half back before the jump, a tail copied */
void plost2(int q) { if (l * ch >= q) a = q; }
