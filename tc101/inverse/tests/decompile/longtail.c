/* opts: -ml -O */
/* p = q; at the end of a loop, with the same store as the p = q + 2; before the loop: TCC keeps it
   once, and the loop jumps back into it (crossjmp.c:109-151).  Both halves are loaded before it,
   at a higher address, and they are one long or far pointer. Of no program. */
/* text t1: p = here */
/* text t2: = total; */
extern char *here; extern long total, sums[]; extern int cur; extern void bell(int); extern char *next(int);
void t1(char *p) { p = here + 2; for (;;) { if (*p == 3) return; if (*p == 10) { bell(1); p = here; } else p++; } }
void t2(void) { long m; m = total + 2; for (;;) { if (m == 3) return; if (m == 10) { bell(1); m = total; } else m++; } }
char *t3(int n) { char *p; if (n) p = here + 2; else p = here; bell(*p); return p; }
void t4(int n) { if (n == 1) { bell(1); total = sums[n]; } else if (n == 2) total = 5; else { bell(4); total = sums[2]; } cur = 1; }
void t5(int n) { char *p; p = next(0); while (*p) { bell(*p); p = next(n); } }
