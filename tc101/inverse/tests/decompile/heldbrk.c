/* opts: -ms -O */
/* if (c) S; break; where S uses what the test left in a register, so that S is the then part and
   nothing jumped over it: no else break; after it. Of no program. */
extern int g, h, t[]; extern void bell(int); extern int f(int);
int m1(int n) { unsigned v; switch (n) { case 1: case 2: v = t[n]; if (!v) { bell(3); t[n] = 1; } break; default: v = h; } return v * n; }
void m2(int n) { while (n--) { bell(n); if (g == 3) { h = g; bell(2); } else if (h) continue; g++; } }
int m3(int n) { int k = 0; switch (n) { case 1: if (g) { h = g; k = 2; } break; case 2: k = f(n); if (k) { bell(k); } break; case 5: bell(1); } bell(k); return k; }
