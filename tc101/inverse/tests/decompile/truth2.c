/* opts: -ml -G -O -N */
/* return c, or two returns: the arms of a comparison's value (cgexpr.c:547) are not the
   operations of a return, so -O joins a return 1 elsewhere with one of two returns and never with
   an arm (crossjmp.c:71-90, :99). And the value of a comparison kept in a char: 1 and 0 are
   loaded as words, where a ?: with the arms written loads bytes. Of no program. */
extern int g(void); extern int gg, hh; extern char gc; extern void use(int); extern char *sp, *sq;
/* return c, or two returns of which another return took one */
int t1(int a, int b) { while (g()) { if (a) return 1; } return a < b; }
int t2(int a, int b) { while (g()) { if (a) return 1; } if (a < b) return 1; return 0; }
int t3(int a, int b) { while (g()) { if (a) return 0; } return a < b; }
int t4(int a, int b) { while (g()) { if (a) return 0; } if (a < b) return 1; return 0; }
int t5(int a, int b) { g(); return a < b; }
int t6(int a, int b) { g(); if (a < b) return 1; return 0; }
int t7(void) { while (*sp) { if (*sp < *sq) return -1; if (*sp > *sq) return 1; sp++; sq++; } if (*sq > 0) return -1; if (*sq < 0) return 1; return 0; }
int t8(int a, int b) { while (g()) { if (a) return 1; } return a < b && b; }
int t9(int a, int b) { while (g()) { if (a) return 0; } return a < b || b; }
int ta(int a, int b) { if (a == 3) return 1; if (a == b) return 0; if (a < b) return 1; return 0; }
int tb(int a, int b) { if (a == 3) return 1; if (a == b) return 0; return a < b; }
/* a comparison's value stored in a char, and a ?: with char arms */
void b1(int a, int b) { char v; v = (gg & 4) && b == 5; use(a); gc = v; }
void b2(int a, int b) { char v; v = a < b; use(a); gc = v; }
void b3(int a, int b) { char v; v = a < b ? 1 : 0; use(a); gc = v; }
void b4(int a, int b) { char v; v = a < b ? 0 : 1; use(a); gc = v; }
void b5(int a, int b) { gc = a == b; }
void b6(int a, int b) { gc = a == b ? 1 : 0; }
void b7(int a, int b) { gc = !a; hh = !b; }
int b8(int a, int b) { return a >= b; }
int b9(int a, int b) { return a >= b ? 1 : 0; }
/* a jmp to the instruction after it is a joined tail's, not an && (jumpopt.c:179-189) */
void tj(int a, int b) { if ((a = g()) != 0) { if (a < b && g()) { if (gg == 3) { gg = 2; gg = 2; } return; } gg = 2; } gg = 2; }
void tk(int a, int b) { if ((a = g()) != 0) { if (a < b && g() && gg != 3) return; gg = 2; } gg = 2; }
