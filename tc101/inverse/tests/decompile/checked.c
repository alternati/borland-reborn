/* opts: -mc -N -G -O */
/* Parameters that go to a register before the stack is checked; and SI borrowed as an index. */
extern char tab[];
extern int g;

char low(int k) { if (k > 0 && k < 256) return (char)k; return 0; }
int three(int a, int b, int c) { g = a; if (a > b) return a + c; return a * b + c; }
void hex(unsigned v, char *p) { p[0] = tab[(v >> 4) & 15]; p[1] = tab[v & 15]; }
char byte(char c) { if (c >= 'a' && c <= 'z') c -= 32; return c; }
