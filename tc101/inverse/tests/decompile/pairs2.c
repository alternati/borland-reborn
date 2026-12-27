/* opts: -mc -G -O */
/* The same where the code does not show it: the likelier reading, a pointer and then an int. */
/* text first: put(fmt, arg_4->p_0, arg_4->i_4) */
/* text global: put(fmt, gs.p_0, gs.i_4) */
/* text second: put(fmt, arg_4->p_2, arg_4->i_0) */
/* text used: put(fmt, arg_4->p_2, arg_4->i_0) */
/* text both: four(arg_4->p_0, arg_4->i_4, arg_8->p_0, arg_8->i_4) */
extern int put(char *, char *, int), four(char *, int, char *, int);
extern void mid(int, char *, int), two(int, int, char *);
extern char fmt[], *gp;
extern int gn;
struct s { char *p; int n; int m; char *q; };
struct t { int n; char *p; };
extern struct s gs;

int first(struct s *q) { return put(fmt, q->p, q->n); }
int apart(struct s *q) { return put(q->p, q->q, q->m); }
int global(void) { return put(fmt, gs.p, gs.n); }
int indexed(struct s *q, int n) { return put(fmt, q[n].p, q[n].n); }
int second(struct t *q) { return put(fmt, q->p, q->n); }
int used(struct t *q) { q->p++; return put(fmt, q->p, q->n); }
int both(struct s *q, struct s *r) { return four(q->p, q->n, r->p, r->n); }
int other(struct s *q) { put(gp, gp, gn); return put(fmt, q->p, q->n); }
int mine(char *a, int n, char *b, int m) { return put(a, b, n) + put(b, a, m); }
