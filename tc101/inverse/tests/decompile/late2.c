/* opts: -ml -O -Z -G */
/* g = *ip++; if (ip[g]): what is stored just before is the index, so it is worked out first and is
   not written inside the index, where it would be loaded after the pointer (flowblk.c:529-590).
   la: such indices; lb: x |= u & v of a long, whose high half is or'ed with 0
   (codepass.c:597-658), and x |= d - x, that takes its own half back; lc: a compare of longs that
   leaves a loop: with -O its jumps go straight to the end (jumpopt.c:147-150). Of no program. */
/* text lb2: l |= a1 - l; */
extern int g, h, *ip, v[], m[][8]; extern unsigned char *bp, cls[]; extern unsigned u; int f(int);
extern long l, la[]; extern unsigned long ul;
struct tab { int n; long total; unsigned flags; int **rows; unsigned char *bytes; }; extern struct tab tb, *T;
void la1(void) { g = *ip++; if (ip[g]) h = 1; }
void la2(char *s) { int c; while ((c = *s++) != 0) if (s[c] == 3) f(c); }
void la3(int i, int j) { j = ip[i]; m[i][j] = 1; }
void la4(struct tab *s, int i) { for (i = 0; i < 5; i++) tb.bytes[i] = i; s->rows[g][i] = *bp++; }
void lb1(void) { l |= ul & u; }
void lb2(long d) { l |= d - l; h++; }
void lb3(struct tab *s) { if (s->total < s->flags) g = 1; }
void lc1(void) { while (g) { if (h) { if (la[2] >= tb.total) break; } else if (u) break; f(g); } }
void lc2(void) { for (g = 0; g < 9; g++) { if (h) { if (l != la[2]) continue; } else f(g); h--; } }
int lc3(int i, int j) { if (g) { if (h) { if (cls[g] <= j) return u; } else return 0; } cls[j] = i; return 1; }
