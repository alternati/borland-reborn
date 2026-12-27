/* opts: -mc -G -O */
/* A long moved by one bit; a switch whose table goes to the end; cases that share an fstp. */
extern long l, m; extern unsigned long ul; extern int i;
void a(void) { l = m * 2; }
void b(void) { l = m << 1; }
void c(void) { l *= 2; }
void c1(void) { l <<= 1; }
void c2(void) { ul = ul / 2; }
void c3(void) { l = m >> 1; }
void c4(void) { ul >>= 1; }
void c5(void) { l = m * 4; }
void c6(void) { l = (long)i * 2; }
void c7(long *p) { *p = *p * 2; p[1] *= 2; p[2] <<= 1; }
void c8(void) { long t = l; t *= 2; l = t; i = l * 2; }
extern int g(void); extern int e, k; extern double d;
void s(void) { switch (g()) { case 1: e = 1; break; case 2: e = 2; break; case 5: e = 0; break;
    case 7: k = 0; } }
void s2(void) { switch (g()) { case 1: d = 1; break; case 2: d = 2; break; case 5: d = 0; break;
    case 7: k = 0; } }
void s3(int i) { if (i == 1) d = 2; else if (i == 2) d = 0; else if (i > 7) d = 5; }
