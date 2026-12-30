/* opts: -ms -k- */
/* ka: int p[2] of a block is an array: it stays in the frame though registers are free
   (regvars.c:192-247). kb: if (!s) goto bad; right before a loop, whose jump to the test comes after
   it (jumpopt.c:147-150). kc: (s->left -= n) != 0 of an unsigned loads it again to test it, of an
   int it does not (cgexpr.c:118-142). kd: a static table copied by whole elements and read by
   members is one table;
   four bytes below its start is 0FFFCh, 16 bits. Of no program. */
/* text ka1: volatile int */
/* text kd1: [i - 1] = */
extern int z, x; void k(int); extern void fp(char *);
struct st { int mode; union { unsigned left; struct { char *a; int b; } d; } u; int last; };
static int nx = 0; static struct pt { int org, nw; } table[10];
int ka1(int d) { int r; if (d > 1) { int p[2]; p[0] = d; p[1] = 4; r = p[0] * d; if (r) p[1]++; x = p[1]; } else { z = 2; r = d; } return r; }
int kb1(char *s) { int n = 0; if (!s) goto bad; while (*s) n += *s++; return n; bad: z = 9; return -1; }
void kc1(struct st *s, int n) { fp(s->u.d.a); if ((s->u.left -= n) != 0) k(2); s->mode = 1; }
void kd1(int p) { int n; for (n = 0; n < nx; n++) { if (p != table[n].nw) continue; k(table[n].org); while (++n < nx) table[n - 1] = table[n]; nx--; return; } }
