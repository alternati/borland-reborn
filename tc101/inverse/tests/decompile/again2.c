/* opts: -ms -Z */
/* A place set twice in a statement. aa: q[j] and j in DX beside b[i * 8 + j], and --j or j += 2 in
   an arm of ?:, whose value is what the register has and not what j was before. ab: a = a is read
   and moved back, and the comparison is of the register (regalloc.c:444-471): it is no comma,
   whose value is tested against 0 (cgexpr.c:425-429, :540-552). Of no program. */
/* text aa2: ? --j : i */
/* text ab1: = a1) != 7 */
struct q { int a; int *p; unsigned char *r; long l; int v[8]; struct q *n; unsigned char **rows; };
struct s { char x; char d; char y; }; extern struct s *sp; extern int gi, ga[], *fi;
extern int g; extern unsigned char *cp, ub[], uc; extern unsigned w1; extern unsigned long ul;
void aa1(struct q *s, int n, int c) { register int i = 0, j = n; int *q = s->p; unsigned char *b = s->r; b[(n << 3) + j] |= (ub[i++] ^ q[j]); g = i + j; }
int aa2(struct q *s, int n, int c) { register int i = 0, j = n; int *q = s->p; unsigned char *b = s->rows[n]; s->a += (i & 1 ? --j : n); g = (((int)w1 - (s->p[j] ^ q[j])) + (b + n < cp ? j += 2 : n)); i += i; g = i + j; }
void ab1(int a, int b, char *p, int *q, long l, long m) { int t = (l <= ul ? a : t); uc = (sp->y << 3); if (((a = a) != 7) != 7) gi = -ga[b]; if (!b) fi[b] -= (uc * t); }
