/* opts: -mc -G */
/* What is on each side of the conditions of TCC that the rules stand for. Invented, of no
   program. */
/* near: mincdec52 margs4 ndead2 ndead6 ndead8 */
/* incomplete: margs20 */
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

int marms50(int q) { int r = q ? (a = 2, b) : c; return r + 1; }

void mlshift10(void) { l = (long)a << 16 | (long)b; }
void mlshift27(void) { if (l << 1) f(1); if (l >> 16) f(2); }
long mlshift31(void) { return (long)f(1) << 16 | (unsigned)f(2); }

void mincdec24(int *q) { (*q)++; ++*q; *q++; }
void mincdec52(int q) { f(q++, q); f(++q, --q); }

void mopassign26(void) { f(a = b); f(ch = dh); f(a += 2); f(uc = 3); }

void mlcmp8(long q) { if (q & 1) f(1); if (q & 0x30000L) f(2); if ((q & 15) == 3) f(3); }
void mlcmp19(void) { l = ~m; a = ~m >> 16; l = -m; l = ~(m + 1); }

void mconsts12(void) { ul = um - 1; ul = um + 1; ul = um - 70000L; ul = um - 0x10000L; ul = um +
    0xFFFFFFFFL; }
int mconsts22(int q) { char v2[8], v3[8]; f(v2, v3); return v2[q - 1] + v3[q + 1]; }
char *mconsts26(char *r, unsigned q) { return r + (q - 1); }

void mshifts3(void) { a <<= 1; a <<= 3; a <<= 4; a >>= 3; a >>= 4; u >>= 3; u >>= 7; }
void mshifts8(int q, int r) { a = q << (r -= 2); a = q << r++; a = q << --r; }

void margs4(int q) { f(&q); f(&t[q]); f(s + q); f(&tab[q].l); f(&ct[q][1]); }
void margs14(int q) { ps(q ? 1 : 2, q); f(a, ps(1, 2)); f(ps(1, 2), a); ps(f(1), f(2)); }
void margs20(int (*far *q)()) { (*q[a])(1, 2); q[1](); }

void mfars8(char *q, char *r) { a = q - r + 1; if (q - r > 5) f(1); f(q - r); f(s + (q - r)); }
int mfars11(int q) { return gp->w[q] + gp[q].w[1] + tab[q].w[b]; }
char mfars16(char *q, int r, int v2) { return q[r * 8 + v2] + *(q + r + v2 + 1); }
void mfars31(int q) { rt[q].v = 3; f(rt[q].n); rt[q].n[a] = 'x'; ch = rp->n[a]; ch = rp[a].n[b]; }

void mbits4(void) { bf.f1 = 3; bf.f2 = 0; bf.f4 = -1; bf.f5 = 1; bf.f6 = 1; bf.f7 = 0; }
void mbits6(struct B *q) { q->f1 = 3; q->f2 = a; if (q->f6) f(1); if (q->f1 == 2) f(2); if
    (!q->f7) f(3); }
void mbits8(void) { bf.f1 += 2; bf.f2 |= 3; bf.f4 -= a; bf.f6 ^= 1; }
void mbits12(int q) { bf.f1 = q ? 1 : 2; bf.f2 = q > 3; bf.f6 = q == 1; }

void mloops2(int q) { for (;;) { while (f(1)) h(2); h(3); } }

void mjumps2(int q) { h(1); if (q) return; }
void mjumps12(int q) { if (f(1)) ; h(1); }
void mjumps14(int q) { if (q < a) { } h(1); while (h(2)) if (q) ; }
void mjumps16(int q) { if (q || 1) h(1); h(2); }
void mjumps27(int q) { x: h(1); if (f(q)) goto x; h(2); }

/* jumpopt: a test whose jump is gone */
void ndead2(int q) { f(q); if (l == m) ; }
void ndead4(int q) { if (q) { a = 1; if (b) return; } }
void ndead6(char *q) { if (*q == 'x') { } else { } f(q); }
void ndead8(int q) { switch (q) { case 1: f(1); if (a) break; } }

/* cgexpr, cgoper: longs */
long nlong2(unsigned q) { return (unsigned long)q << 16 | a; }
int nlong4(void) { return l >> 16 ? 1 : 2; }
void nlong6(void) { if ((l & 0xFF) == 7) f(1); if ((l & 0xF0F0) != m) f(2); }
void nlong8(void) { while ((l = lf(a)) != 0) f(1); }
long nlong10(long q) { while (q -= 2) f(1); return q; }
long nlong12(long q, int r) { a = r; return q % 10; }
long nlong14(int q, int r) { if (q) return l * m; return r; }
void nlong16(unsigned long q) { ul = q - 1; ul = q + 0xFFFFL; l = l - 1; }
void nlong18(void) { l = ~l; a = ~l >> 16; m = -(l + 1); }

/* codepass, emitinsn: shifts, inc and dec of words and bytes */
int nshort1(int q) { return (q << 2 << 2) + (q >> 1 >> 3); }
void nshort3(char q) { ch = q << 1 << 1; uc >>= 1; uc >>= 2; ch <<= 5; }
unsigned nshort5(unsigned q) { return q - 3 + v - 2; }
int nshort7(int q, int r) { a = q << r--; return r; }
void nshort9(int q) { a = b >> (q += 2); c = d << (a &= 7); f(q); }
void nshort11(char *q) { *q *= 3; q[1] = q[2] * q[1]; }

/* cgcall: arguments */
void npush2(int q) { f(++q); f(q += 7); f(q -= b); }
void npush4(void) { f(a, 0); f(0, a); f(l << 16); f(0L); }
int npush6(int q) { return ps(ps(1, 2), ps(q, 3)); }
void npush8(int q) { p3(q ? "yes" : "no", q); f(q ? s : cp); }
void npush10(int q) { p2(q, 0); p2(0, q); p3(cp, 0); }

/* constfld HOIST_SIDE_EFFECTS: initialisers */
int ndecl2(int *q) { int r = *q++ + 1; f(q); return r; }
int ndecl4(char *q) { char r = *q++; f(r); f(r, q); return r; }
void ndecl6(char *q) { char v2[10], *p2 = v2; while ((*p2++ = *q++) != 0) ; f(v2); }
int ndecl8(char *q) { int r = *q++, v2; for (v2 = 0; v2 < 5; v2++) r += *q++; return r; }

/* stmtc: the forms of the loops */
void nloop1(int q) { int r; for (r = 0; r < q; r++) { while (f(r)) ; h(r); } }
void nloop3(int q) { while (q > 0) { do f(q); while (h(q)); q -= 2; } }
void nloop5(int q) { int r; for (r = 0; r < q; r++) { if (f(r)) continue; h(r); } }
void nloop7(int q) { for (; q; q--) if (f(q)) break; h(q); }
void nloop9(int q) { do ; while (f(q)); do ; while (f(q--) > 1); }
void nloop11(struct P *q) { for (; q; q = q->nx) { while (q->i--) f(q); h(q); } }

/* regvars: the 8087 leaves AX free */
void nregs2(double *q, double *r, int v2) { int k2; for (k2 = 0; k2 < v2; k2++) q[k2] += r[k2]; }
void nregs4(float *q, int r) { int k2; for (k2 = r; k2 > 0; k2--) q[k2] = q[k2 - 1]; }
int nregs6(int *q, int r) { int k2, v2 = 0; for (k2 = 0; k2 < r; k2++) v2 += q[k2]; return v2; }

/* storage, frame: whose is a place */
int nplace1(int q) { int v2[8]; f(v2); return v2[q + 1] - v2[q - 1]; }
int nplace3(int q) { int v2[5], v3[5]; f(v2, v3); return v2[q + 1] * v3[q - 1]; }
char nplace5(char *q, int r) { q += r; return q[r - 1] + q[r + 1]; }
char *nplace7(char *q, char *r) { return q + (r - q) / 2; }
void nplace9(char *q) { cp = s + (q - cp); cq += cp - q; }

int nmachine1(int q) { return __abs__(q); }
void nmachine3(int q) { a = __inportb__(q); __outportb__(q, 5); __outportb__(0x3C4, ch); }
void nmachine5(void) { _AX = 3; __int__(0x10); a = _BX; b = _CX; }
void nmachine7(void) { _ES = a; _BX = b; _AX = 0x1130; __int__(0x10); c = _ES; }

/* switch.c, jumpopt.c, crossjmp.c */
void oswitch2(int q) { switch (q) { case 1: case 2: f(1); break; case 3: f(2); case 4: f(3);
    break; default: h(1); } }
int oswitch4(int q) { switch (q) { case 1: return 4; case 2: return f(1); case 3: return q + 1; }
    return 0; }
int oswitch6(int q) { for (;;) { switch (f(q)) { case 1: return 4; case 100: continue; case 1000:
    return 6; } h(1); } }
void oswitch8(int q) { switch (q) { case 10: f(1); break; case 200: f(2); break; case 3000: f(3);
    break; case 4: f(4); break; case 15: f(5); break; case 77: f(6); break; case 78: f(7); break;
    case 79: f(8); break; case 80: f(9); } }
void oswitch10(unsigned q) { switch (q) { case 1: f(1); break; case 40000U: f(2); break; case
    65535U: f(3); break; default: f(4); } }
void oswitch12(long q) { switch (q) { case 1: f(1); break; case 70000L: f(2); break; case 3:
    f(3); break; case 9: f(5); break; case 11: f(6); break; default: f(4); } }
void oswitch14(int q) { if (q > 0 && q < 5) switch (q) { case 1: f(1); break; case 2: f(2);
    break; case 3: f(3); break; case 4: f(4); } }
void oswitch16(int q) { switch (a = f(q)) { case 0: h(a); break; case 1: h(b); } }
void oswitch18(int q) { if (q == 1) f(1); else if (q == 2) f(2); else if (q == 3) f(3); }
int oswitch20(int q) { __int__(0x21); if (_FLAGS & 1) return -1; return _AX; }

/* cgexpr.c NOT, constfld.c, stmtc.c */
int onotx2(int q) { return !q + !a; }
int onotx4(char q) { return !q; }
int onotx6(char *q) { return !q; }
char onotx8(int q) { ch = !q; return !ch; }
char onotx10(int q) { return ch++; }
double onotx12(int q) { return df(q); }
void onotx14(int q) { df(q); }
void onotx16(int q) { a = f(q) ? 1 : 2; b = f(1) + f(2); }
int onotx18(int q) { if (q) return 1; f(2); }

/* regvars.c, frame.c, peephole.c */
int ovol2(int q) { int r; f(&r); return r + q; }
int ovol4(void) { int v2[3] = { 1, 2, 3 }; return f(v2); }
int ovol6(int q) { int v2 = 5; char v3[4] = { 1, 2, 3, 4 }; f(v3, v2); return v2 + q; }
void ovol9(int q) { if (q) l = m; else l = q4; f(l); }
void ovol11(int q) { if (q) { l = 5; } else { l = 6; } }

/* simple forms (cgexpr.c, constfld.c, flowbl */
long optr2(struct P *q, int r) { return q[r].l; }
int optr4(int q, int r) { return tt[q][r]; }
void optr6(int q, int r) { tt[q][r] = tt[q][0]; ct[q][r] = 'a'; }
char optr8(char **q, int r) { return q[r][1] + (*q)[r]; }
void optr10(char *q, char *r) { while (*q++ = *r++) ; }
void optr12(int q) { int v2[5]; while (q) v2[--q] = 1; f(v2); }
int optr14(struct P *q) { return q->nx->nx->i + q->nx->w[1]; }
int optr16(int q) { return fp[q] + fq[q + 1] + *ip4; }

/* what a first form of the mends lost: a saved half back before the jump, a tail copied */
void plost1(int q) { if (q < u * ul) a = q; }
void plost3(struct P *q) { int r; for (r = 0; r < 2; r++) if (f(r)) { h(1); q->i = q->c ? 0 : 1;
    return; } q->i = q->w[1] ? -3 : 0; }
