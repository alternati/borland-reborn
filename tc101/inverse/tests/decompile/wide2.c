/* opts: -ml -O -Z -G */
/* wa: | 0 and ^ 0 are no operation (constfld.c:359-367), so a word or'ed with 0 is the high half of
   a long. wb: a long set to an unsigned: the value is worked out before the pointer that both
   halves are stored through. wc: a compare of longs after another test; test is for words
   (cgexpr.c:606), so h & 1 || g & 1 are two of them. wd: f(i + 1, i) are two ints, not a far
   pointer: that has its segment pushed after the sum. Of no program. */
/* text wa1: la[i] |= 1 */
/* text wa3: la[i] ^= 4 */
/* text wb2: ra[i].l_2 = u */
/* text wc1: & 1) || */
/* text wd1: + 1, */
extern long l, la[]; extern unsigned u; extern unsigned char uc; extern int g, h, v[]; extern int f(int); extern int f2(int, int);
struct w { int n; long s; }; extern struct w *W, ra[];
void wa1(int i) { la[i] |= 1; }
void wa2(int i) { la[i] |= u; }
void wa3(int i) { la[i] ^= 4; }
void wa4(struct w *r) { r->s |= 1; }
void wb1(void) { W->s = u; }
void wb2(int i) { ra[i].s = u; }
void wb3(int i) { la[i] = uc; }
void wc1(void) { if (h & 1 || g & 1) f(1); }
void wc2(int i) { if (v[i] & 1 || v[1] & 3) return; f(1); }
void wc3(int i) { if (g || ra[i].s != 1000L) return; f(3); }
void wc4(void) { if (g && W->s == u) return; f(3); }
void wc5(int n) { if ((l & 0xff) == n) f(n); }
void wd1(void) { int m = f(0); f2(m + 1, m); }
void wd2(void) { int m = f(0); f2(m >> 5, m); }
