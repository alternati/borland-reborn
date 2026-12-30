/* opts: -ms */
/* i <= m compares without sign with one of the two unsigned (exprpool.c:739).  Of t[m + 1] in an
   array with a name the 1 is in the address, so m is the int: an unsigned one would take it first
   (constfld.c:340-343).  Of no program. */
/* text oa1: tab[n + 1] */
/* text oa1: oa1(int n) */
/* text oa2: w[i + 1] */
/* text oa3: w[i - 1] */
/* text oa4: (w - 1)[i] */
/* text oa5: oa5(unsigned i */
extern int w[], g; extern void use(int *);
int oa1(int m) { unsigned i; int v[9]; for (i = 1; i <= 8; i++) v[i] = v[i + 1] + i; for (i = 2; i <= m; i++) v[i] = 0; use(v); return v[m + 1]; }
int oa2(int m) { unsigned i; for (i = 0; i < 40000; i++) g++; if (i < m) g = 0; return w[m + 1]; }
int oa3(int m, unsigned u) { if (u / 3 > 5 && u >= m) return w[m - 1]; return u > 7; }
int oa4(unsigned m, unsigned u) { if (u > 7 && u < m) return *(w + m - 1); return m / 3; }
int oa5(unsigned m, unsigned u) { if (u > 7 && u < m) return w[m]; return 0; }
