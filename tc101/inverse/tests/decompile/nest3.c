/* opts: -mc -O -Z -G */
/* ?: inside ?:, steps, sums, longs. Invented, of no program. */
int g, h, t[20], *q; long l, m; unsigned u; unsigned char gb;
struct P { char c; int n; struct P *nx; } *top;
extern int fi(int), fj(void); extern long fl(long); extern int two(int, int);

/* a ?: in an arm, in the test, in both (cgexpr.c:350-357) */
int arm1(int a, int b, int c) { return a ? b : c ? a + 1 : b - 1; }
int arm2(int a, int b, int c) { return a ? b ? c : 2 : 3; }
int arm3(int a, int b, int c) { return (a ? b : c) ? a : b; }
int arm4(int a, int b, int c) { return (a > b ? a : b) > c ? (a > b ? a : b) : c; }
void arm5(int a, int b, int c) { g = a ? b ? 1 : 2 : c ? 3 : 4; }
void arm6(int a, int b, int c) { two(a ? b : c ? 5 : 6, b); }
void arm7(int a, long x, long y) { l = a ? x : a > 3 ? y : m; }
char *arm8(char *p, char *r, int a) { return a ? p : r ? r : p + 1; }
int arm9(int a, int b, int c) { return a + (b ? c ? b : a : 7) * 2; }
void arm10(int a, char c, char d) { gb = a ? c : d ? 'x' : 'y'; }

/* a call whose value waits for a ?: or a test */
void wait1(int a, int b) { g = fi(a) - (b && a); }
void wait2(int a, int b) { g = fi(a) + (b ? a : 3); }
int wait3(int a, int b) { if (fi(a) == (b > a)) g = 1; return 0; }

/* a step whose old or new value is used; the register keeps it (peephole.c:135-223) */
int step1(int i, int b) { return (i += b) - t[i]; }
int step2(int i, unsigned char b) { return (i += b) - t[i]; }
int step3(int i) { return t[i] + (i += 3); }
int step4(int i, int b) { return t[i] - (i = b); }
void step5(int i, int b) { fi((i += b) - t[i]); }
void step6(int i, int b) { if ((i += b) == t[i]) g = i; }
int step7(int *p) { return *++p - t[*p]; }
int step8(int *p) { return *p++ - *p; }
void step9(int *p, int n) { while (n--) *q++ = *p++; g = *q; }
int step10(int i, int b) { return (g -= i) & (t[1] + gb); }

/* i + (j + k): one sum unless the second is converted (constfld.c:340-345, :663-685) */
void sum1(unsigned a, int *p, unsigned char b, int i) { g = (a + b) + (p[i] + *p); }
void sum2(int *p, unsigned char *r, int i) { g = (h + r[i]) + (p[i] + (unsigned)*p); }
void sum3(unsigned a, int b, int c, int d) { g = (a + b) + (c + d); }
/* the p of p[i] is loaded first (flowblk.c:528-588) */
int ptr1(void) { return q[g]; }

/* longs */
int long1(int a) { return l == (long)a; }
int long2(void) { return l < -5L; }
int long3(unsigned a) { return m > 70000L || l >= (long)a; }
void long4(void) { m = l - 100000L; l = -70000L; }
void long5(int i, char c) { l = 7L ^ c; m = i | 0x40L; }
int long6(char c) { return (int)fl(7L | c); }
void long7(int i, char c, char *p) { l = c && *p ? i | 1L : m ^ 1L; }
void long8(int j) { l = m | j; m = l ^ j; }
void long9(int a, int b, int c) { l = a ? (long)b : (long)c; }
void long10(int j) { l = (long)(j + 1) << 16; }
