/* opts: -ms -O */
/* p[i + 1] with an unsigned i, elements of a byte: the constant is added to i by itself (inc ax;
   add bx,ax), TCC does not turn the sum round (constfld.c:344-345, :713-722), and what has a
   constant of its own is the index. Of no program. */
extern int g; extern char tb[];
char i1(char *p, unsigned i) { return p[i + 1]; }
char i2(char *p, unsigned i) { return p[i - 1]; }
void i3(char *p, unsigned i) { p[i + 1] = 0; p[i + 2] = 1; }
char i4(char *p, unsigned i, unsigned j) { return p[i + 1] + p[j - 2]; }
int i5(char *p, unsigned i) { return p[i + 1] == p[i]; }
void i6(char *p, unsigned i) { while (p[i + 1]) i++; g = i; }
char i7(char *p, int i) { return p[i + 1]; }
char i8(unsigned i) { return tb[i + 1]; }
unsigned i9(unsigned char *p, unsigned i) { return p[i + 1] | p[i + 2] << 8; }
void ia(char *p, char *q, unsigned i) { do { p[i + 1] = q[i - 1]; } while (--i); }
void ib(char *p, unsigned n) { unsigned i; for (i = 0; i < n; i++) p[i + 1] = p[i]; }
