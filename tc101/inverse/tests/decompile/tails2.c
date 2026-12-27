/* opts: -ml -G -O -N */
/* With -O, jcc over a jmp: a block that only jumped would have gone into the jcc
   (jumpopt.c:105-117, :209-212), so the jmp is what a later pass left, of a tail joined to
   another (cgdriver.c:50-53, crossjmp.c:99) or of a switch's default (cgdriver.c:38), and no jump
   went through it: the tests before it are a nest, not an ||. Of no program. */
extern int g, h2; extern int k(int); extern int k2(int, int); extern void h(int); extern char *cp;

/* two returns alike: the inner one is left as a jmp to the other's code */
int f2(int a, int b) { if (a) { if (g == 3) return k(b); h(5); } return k(b); }
int u2(int a, int b) { a += 1; if ((a = k(2)) != 0) { if (cp[a] == 3) return k(b); h(5); } return k(b); }
int f4(int a, int b) { if (a < b) { if (g) return k2(a, b); h(1); if (b) return k2(a, b); h(2); } return k2(a, b); }
void f5(int a, int b) { if (a) { if (b) { h(5); return; } g = 2; } h(5); }
int f6(int a, int b) { if (a) { if (g == 3) return k(b); h(5); } else h(1); return k(b); }
/* a switch's default, a jmp after its last test */
void f3(int a, int b) { if (a) { if (k(2)) return; } switch (k(5)) { case 3: if (k(3)) break; if (a > 4) break; break; case 4: break; } }
void u3(int a, int b) { if (a < b && k(1)) { if (a < b && k(2)) return; } switch (k(5)) { case 3: if (k(3)) break; if (a > 4) break; break; case 4:   break; }  }
void f7(int a, int b) { if (a) { if (b) return; h(1); } switch (g) { case 1: h(2); break; case 7: h(3); } }
/* neither: the nest stays a nest */
void ok(int a, int b) { if (a < b && k(1)) { if (a < b && k(2)) return; } h(1); }
