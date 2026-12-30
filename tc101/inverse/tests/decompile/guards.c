/* opts: -ms -O */
/* if (!c) goto L; S; L: and if (!c) return; S against if (c) S. Before S, in the first two, TCC has
   a label, so S loads again what a register held (jumpopt.c:273, peephole.c:142-143); and a
   char widened to be compared with 0 had a ! on it (R-116). g4, g6: it comes after another
   test, so the jump is in an inner if. h1, h2: !! widens it too. Of no program. */
/* text g1: goto */
/* text g4: if (!hot) */
/* text h1: while (!!wet) */
extern int cur, lim, tab[]; extern unsigned char wet, dry; extern char hot; extern void ring(void), bell(int); extern int more(void);
void f1(int *p) { if (!dry) goto L; p[1] = 3; L: wet = 0; }
void f2(int n, int *p) { while (n) { bell(n); if (!dry) continue; p[1] = 3; } }
void f3(int n, int *p) { switch (n) { case 1: bell(1); break; case 2: bell(2); if (!dry) break; p[1] = 3; } cur = 1; }
void f4(int n, int *p) { if (*p) goto L; n = *p; L: n--; cur = n; }
int f5(int n, char *s) { if (n) { if (!*s) goto out; bell(n); } else cur++; out: bell(2); return cur; }
void f6(int n, int *p) { switch (n) { case 1: bell(1); break; case 2: if (*p == 3) break; *p = n; } cur = 1; }
void f7(int n, char *s) { if (!*s || n) goto L; bell(1); L: bell(2); }
int g1(int n, int m) { int k = 0; if (m <= cur) goto L; n--; lim = m; L: return k; }
int g2(int n, char *s) { int k = 0; if (!*s) goto L; do { n--; } while (cur); L: return k; }
int g3(int *p) { int k = 0; if (!hot) goto L; do { *p = 4; } while (cur); L: return k; }
void g4(int n) { if (wet) { if (!hot) return; n--; } }
void g5(int n) { if (n) { cur++; if (!wet) return; } bell(n); }
void g6(int n) { if (wet) { if (!hot) return; bell(n); } }
void g7(int n, int *p) { if (cur) { bell(n); if (!*p) goto L; } cur = *p; L: lim = 2; }
void h1(int n) { while (!!wet) bell(n); }
int h2(int n, char *s) { if (wet) { if (!!*s) return n; } return 0; }
