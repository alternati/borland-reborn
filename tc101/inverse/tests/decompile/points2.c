/* opts: -ml -O -G */
/* Which term of p[i + 2] is the pointer. Invented, of no program. */
extern int ga[], g;
int h();
void point1(int a, int b, char *p) { ga[b] = p[a - 1]; }
void point2(int a, int b, char *p) { ga[b] = *(p + a - 1); }
void point3(int a, int b, char *p) { ga[b] = *(p + a); }
void point4(char *p, int a) { g = p[a - 1]; }
void point5(char *p, int a) { g = *(p + a - 1); }
void point6(int a, char *p) { p[a + 2] = g; }
void point7(int a, char *p) { *(p + a - 3) = g; }
void point8(int a, char *p) { p[a + 12] = g; g = p[a]; }
void point9(char *q, int a, char *p) { q[a] = p[a]; }
void point10(char *p, int a, char *q) { q[a] = p[a - 1]; }
int point11(int a, unsigned char *p, int b) { return p[a - 1] == b; }
void point12(int b, int a, int *p) { ga[b] = p[a - 1]; }
void point13(int a, char *p) { while (p[a - 1] != g) a++; }
void point14(unsigned a, char *p) { g = p[a - 3]; }
void point15(char *p, unsigned a) { g = *(p + a + 1); }
