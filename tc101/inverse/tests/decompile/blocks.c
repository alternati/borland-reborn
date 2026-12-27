/* opts: -mc -G */
/* Variables of an inner block (stmtc.c:290-335, frame.c:68-103, regvars.c:66-180): one that TCC
   keeps in DX, BX, CX or AX while its block lasts, in a function with calls; two blocks with the
   same register. Of no program. */
extern int f(int); extern void h(int); extern void h2(int, int);
extern int g, g2; extern char gc;

/* a char in DL */
void bk1(char *p) { if (f(1)) { char q; q = p[0]; p[0] = p[1]; p[1] = q; } h(2); }
/* a char in a loop's block */
void bk2(char *p, int n) { while (n--) { char c; c = *p; if (c == 10) { *p = 13; } p++; gc = c; } h(1); }
/* an int in DX */
void bk3(int *p, int n) { int i; for (i = 0; i < n; i++) { int t; t = p[i]; p[i] = p[i + 1]; p[i + 1] = t; } h(n); }
/* an int in AX, SI and DI taken */
void bk4(int a, int b) { int x, y; x = f(a); y = f(b); if (x > y) { int t; t = x; x = y; y = t; } h2(x, y); }
/* two blocks, one register */
void bk5(unsigned char *p) { if (g) { unsigned char t; t = p[0]; p[0] = p[2]; p[2] = t; } if (g2) { unsigned char u; u = p[1]; p[1] = p[3]; p[3] = u; } h(1); }
/* an int in BX */
void bk6(int a) { int i, j; for (i = 0; i < a; i++) for (j = 0; j < a; j++) { int k; k = i * j; if (k > g) g = k; } h(g); }
