/* opts: -mc -G -O */
/* whole: FUNCTIONS externals */
/* Locals that stay in the frame beside interrupts: the function uses SI or DI itself, or a
   register is free and something that leaves no code kept them there. */
/* text held: volatile int loc_2; */
/* text shown: volatile int loc_2; */
/* text both: int loc_4; */
void __int__(int); void __emit__(); 
#define geninterrupt(n) __int__(n)
#define disable() __emit__((char)0xFA)
extern int g, h; extern void use(int), use2(int *); extern int get(void);
int held(void) { volatile int x = g; geninterrupt(0x21); return x + h; }
int shown(void) { int x = g; if (0) use2(&x); geninterrupt(0x21); return x + h; }
int member(void) { struct { int k; } x; x.k = g; _AX = x.k; geninterrupt(0x21); return x.k + h; }
int one(void) { int x = g, y = h; _DI = x; geninterrupt(0x21); use(y); return x + y; }
int both(void) { int x = g, y = h; _SI = x; _DI = y; geninterrupt(0x21); use(y); return x + y; }
int neither(void) { int x = g, y = h; _ES = x; geninterrupt(0x21); use(y); return x + y; }
int saved(void) { register int s = _SI, d = _DI; geninterrupt(0x21); use(d); use(s);
    return s + d; }
