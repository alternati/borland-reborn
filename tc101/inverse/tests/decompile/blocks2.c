/* opts: -ms */
/* Two blocks that are not one inside the other, each with a variable of its own in the same
   register, of two types (regvars.c:157, :192-247): the register is set anew and no jump takes
   its value from one to the other. Invented, of no program. */
/* text x6: int v1; */
extern int f(int); extern void h(int);
extern int g, g2; extern char gc;

/* two blocks in a row */
void x6(int a, char *p, int *q) { { char *v; v = p + a; gc = *v; *v = 1; gc = v[2]; } { int w; w = q[0]; w += w; q[1] = w; g = w; } h(1); }
/* the arms of an if */
void x1(int a, char *p, int *q) { if (a > g) { char *v; v = p + a; gc = *v; *v = 1; v[1] = 2; gc = *v; } else { int w; w = g; *p = w; w += w; q[1] = w; } q[a] = f(a); }
void x7(int a, char *p, int *q) { if (a) { int *r; r = q + a; g = *r; *r = 1; g2 = r[2]; } else { char *v; v = p + g; gc = *v; *v = 1; gc = v[2]; } h(1); }
/* two ifs */
void x3(int a, char *p, int *q) { if (g) { char *v; v = p + a; gc = *v; *v = 1; gc = v[2]; } if (g2) { int w; w = q[0]; w += w; q[1] = w; g = w; } h(a); }
/* in a loop */
void x5(int a, char *p, int *q) { while (a--) { if (g) { char *v; v = p + a; gc = *v; *v = 1; gc = v[2]; } else { int w; w = q[a]; w += w; q[1] = w; g = w; } } h(1); }
