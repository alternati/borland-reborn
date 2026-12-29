/* opts: -mc -G -O -Z */
/* Bytes joined into a long with | and ^. (long)c has a 0 above and w << 16 a 0 below, and with -O
   x | 0 is left out (codepass.c:597-658): each half has only some of the terms. Two, three and
   four bytes, in any order, by a pointer, an index or a struct, with signs, shifted, compared.
   Of no program. */
/* text j2: | ((long)raw.c_2 << 16) */
/* text j9: >> (c & 7) */
/* text jh: | 0x120000L */
extern unsigned char raw[], *from; extern char text[]; extern long sum, mask; extern unsigned long bits;
extern int low, n1; extern unsigned word; extern void take(long); extern void show(int);
unsigned char raw[9], *from; char text[9]; long sum, mask; unsigned long bits; int low, n1; unsigned word;
struct { unsigned char b[4]; int hi; unsigned lo; } rec;
void j1(void) { sum = raw[0] | (long)raw[1] << 8; }
void j2(void) { sum = raw[0] | (long)raw[1] << 8 | (long)raw[2] << 16; }
void j3(void) { sum = raw[0] | (long)raw[1] << 8 | (long)raw[2] << 16 | (long)raw[3] << 24; }
void j4(unsigned char *p) { sum = (long)p[0] << 16 | (long)p[1] << 8 | p[2]; }
void j5(unsigned char *p) { bits = (unsigned long)p[0] << 24 | (unsigned long)p[1] << 16 | (unsigned)p[2] << 8 | p[3]; }
void j6(char *p) { sum = p[0] | (long)p[1] << 8 | (long)p[2] << 16; }
long j7(int k) { return text[k] | (long)text[k + 1] << 8 | (long)text[k + 2] << 16; }
void j8(void) { sum = *from++; sum = sum | (long)*from++ << 8 | (long)*from++ << 16; }
void j9(unsigned char *p, int k, int m) { low = ((p[0] | (long)p[1] << 8 | (long)p[2] << 16) >> (k & 7)) & m; }
int ja(unsigned char *p) { return (p[0] | (long)p[1] << 8 | (long)p[2] << 16) == mask; }
void jb(void) { sum = rec.hi | (long)rec.lo << 16; }
void jc(void) { sum |= (long)rec.b[1] << 8 | (long)rec.b[2] << 16; }
void jd(void) { sum = mask ^ (long)rec.hi << 16; }
void je(void) { sum = mask | rec.b[0] | (long)rec.b[2] << 16; }
void jf(int k) { sum = (mask << k) | raw[0] | (long)raw[1] << 16; }
void jg(void) { sum = raw[0] | raw[1] << 8 | (long)raw[2] << 16; }
void jh(void) { sum = raw[0] | (long)raw[1] << 8 | 0x120000L; }
void ji(void) { take((raw[0] ^ (long)raw[1] << 8 ^ (long)raw[2] << 16) + 1); }
void jj(void) { sum = raw[0] + ((long)raw[1] << 8) + ((long)raw[2] << 16) + ((long)raw[3] << 24); }
void jk(int k) { sum |= (long)raw[k] << n1; n1 += 8; }
void jl(void) { sum = mask | (long)low << 16; show(low); }
