/* opts: -mm -G -O -Z -p -Y */
#define MK_FP(s,o) ((void far *)(((unsigned long)(s) << 16) | (unsigned)(o)))
#define MK2(s,o) ((void far *)(((unsigned long)(s) << 16) + (unsigned)(o)))
#define FP_SEG(fp) ((unsigned)(void _seg *)(void far *)(fp))
#define FP_OFF(fp) ((unsigned)(fp))
extern unsigned seg(void); extern unsigned u, v; extern char far *g; extern void take(char far *);
void a(void) { g = MK_FP(0xB800, u * 160); }
void b(unsigned s, unsigned o) { g = MK_FP(s, o); }
void c(void) { g = MK_FP(seg(), 0); }
void d(unsigned s) { char far *p; p = MK2(s, 0); *p = 1; p[2] = 3; }
void e(void) { take(MK_FP(u, v)); }
char f(void) { return *(char far *)MK_FP(0x40, 0x17); }
void h(void) { *(int far *)MK_FP(0x40, 0x1A) = *(int far *)MK_FP(0x40, 0x1C); }
void i(char far *p) { u = FP_SEG(p); v = FP_OFF(p); }
void j(void) { u = FP_SEG(g); v = FP_OFF(g) + 3; }
int k(int x) { return *(int far *)MK_FP(u, x * 2); }
