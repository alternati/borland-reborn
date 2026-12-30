/* opts: -ml -O */
/* if (c) S; else break; against if (!c) break; S. In the second TCC has a label before S and
   forgets there what the registers hold, also when no jump to it is left (jumpopt.c:273,
   peephole.c:142-143), so S loads p again; in the first S uses the ES:BX that c loaded. The
   same tells where S ends: at a load that nothing but a label asks for. n1 to n4: the other
   one, which loads again. Of no program. */
/* text e1: else if (lamp && *p < 9) */
/* text e3: else if (a1 && p-> */
extern int lamp; extern void ring(void), bell(int);
void e1(int n, int m, int *q) { if (n && m) lamp = 1; else if (lamp && *q < 9) *q = *q + 4; else goto out; ring(); out: bell(n); }
void e2(int n, int m, int *q) { if (n && m) lamp = 1; else if (lamp && *q < 9) *q = *q + 4; else return; ring(); }
int e3(int n, int m, int *q) { if (n == 3) lamp = 1; else if (n && *q < 9) *q += 4; else if (m && q[1] < 9) q[1] = 2; else return -1; ring(); return 0; }
void e4(int n, int *q) { if (n) bell(1); else if (*q < 9) *q = *q + 4; else return; ring(); }
void e5(int n, int *q) { while (n) { if (lamp && *q < 9) *q = *q + 4; else break; ring(); } }
void e6(int n, int *q) { while (n) { if (lamp && *q < 9) *q = *q + 4; else return; *q = 5; } ring(); }
int e7(int n, int *q) { for (lamp = 0; lamp < 9; lamp++) { if (n && *q < 9) *q += 4; else continue; q[2] = 7; ring(); } return 0; }
void n1(int n, int *q) { if (n) bell(1); else { if (*q >= 9) return; *q = *q + 4; } ring(); }
void n2(int n, int m, int *q) { if (n && m) lamp = 1; else { if (!lamp || *q >= 9) return; *q = *q + 4; } ring(); }
void n3(int n, int *q) { while (n) { if (!lamp || *q >= 9) break; *q = *q + 4; ring(); } }
int n4(int n, int *q) { do { if (*q == n) return 1; *q = n; ring(); } while (lamp); return 0; }
