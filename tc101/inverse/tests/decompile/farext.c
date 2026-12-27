/* opts: -ml -O */
/* Variables of another file declared far: their address, and longs. Invented, of no program. */
extern int far fi; extern long far fl; extern char far fs[]; extern int far ft[];
extern unsigned long far fu; extern struct { int a; long b; char c[6]; } far fr;
extern int far * far fp; int gl; long nl;
extern int h(int *); extern int k(char *); extern int m(long *);

/* text adr1: extern char far fi */
int *adr1(void) { return &fi; }
int adr2(void) { return h(&fi) + fi; }
int adr3(void) { return k(fs); }
int adr4(void) { return k(fs + 3) + fs[1]; }
int adr5(int i) { return h(&ft[2]) + h(&ft[i]); }
int adr6(void) { return m(&fr.b) + k(fr.c); }
char *adr7(void) { return fr.c + 2; }
int adr8(void) { int *p; p = &fi; *p = 3; return h(p); }
int adr9(void) { int *p; for (p = ft; p < ft + 9; p++) if (*p) return h(p); return 0; }

/* text add1: fl += 9L */
void add1(void) { fl += 9; }
void add2(void) { fl += gl; fl -= nl; }
void add3(int a, long b) { fl += a; fl += b; }
long add4(void) { fl++; return ++fl; }
void add5(void) { fr.b += 70000L; fu /= 10; }
/* text add6: fl |= 0x10001L */
void add6(void) { fl |= 0x10001L; }
void add7(void) { fl <<= 2; fl *= 3; fl ^= nl; }
/* text put1: fl = (unsigned)gl */
void put1(void) { fl = gl; fl = (unsigned)gl; fl = 0; fl = 70000L; }
int cmp1(void) { return fl > 9L || fl == nl; }
int ptr1(void) { fp++; *fp++ = 4; return fp[2] + *fp; }
