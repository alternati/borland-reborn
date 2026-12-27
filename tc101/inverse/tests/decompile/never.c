/* opts: -ms */
/* A constant on the left of && or ||: it decides when compiling, and the test at its right is
   written all the same, after a jmp over it (flowblk.c:212-216, 257-260).  Only 0 && x here: the
   5 of 5 || x could be any number but 0, which the bytes do not tell.  Of no program. */
extern int f(int); extern void h(int); extern int g(void);
int ga;

void nv1(void) { f(0 && g()); }
void nv2(int a) { if (0 && a) h(1); h(2); }
void nv3(int a) { ga = 0 && f(a); }
void nv4(int a, int b) { if (0 && a && b) h(1); else h(2); }
void nv5(int a) { while (0 && g()) h(a); h(3); }
