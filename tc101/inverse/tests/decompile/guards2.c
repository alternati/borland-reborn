/* opts: -ms -O */
/* if (d) { S; if (c) goto L; } else T; the test at the end of the then part goes past L's jump to
   what follows the else, so the code is je next; jmp L and the other way round, if (!c) goto
   next; L:, is jne L; jmp next: TCC joins the two only when the first goes just over the second
   (jumpopt.c:107-118). Of no program. */
/* text c1: return -1; */
extern int cur, lim, tab[]; extern void bell(int);
int c1(int n) { int k = 0; if (n) { bell(n); if (cur) return -1; } else if (lim) { if (cur) return n; k = 2; } else k = 4; return k; }
int c2(int n, int m, int *p) { int k = 0; if (cur) { if (m) goto L; } else if (m) p[n] = p[m]; return -1; L: tab[n] += cur; return k; }
int c3(int n) { int k = 0; if (n) { k = tab[n]; if (k == 3) return -1; } else k = cur; bell(k); return k; }
void c4(int n) { while (n--) { if (cur) { bell(n); if (lim) break; } else bell(2); bell(3); } cur = 4; }
int c5(int n, int m) { if (n) { if (cur) return n; } else if (m) { if (lim) return n; } else return n; return m; }
