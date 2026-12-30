/* opts: -mc -O -Z -G */
/* return p->n; return q->n; with -O the ends that are equal are kept once (crossjmp.c:99-151), and
   they begin where p or q is in BX already. A ?: leaves its value in AX or DX:AX
   (regalloc.c:444-471), so those are two statements. qb: that ?:. Of no program. */
/* text qa1: if (g) */
/* text qb1: ? */
struct a { int n, m; struct a *next; long l; char c; }; extern struct a *T, *R; extern int g, h, *ip; extern int f(int);
int qa1(void) { if (g) return T->n; return R->n; }
int qa2(void) { if (g) return T->m; if (h) return ip[1]; return R->m; }
int qa3(int i) { if (g) return *ip; return ip[i]; }
int qa4(struct a *p) { if (g) return p->n; return p->next->n; }
void qa5(int i) { if (g) T->n = i; else R->n = i; f(2); }
void qa6(void) { if (g) T->n++; else R->n++; f(2); }
long qa7(void) { if (g) return T->l; return R->l; }
int qa8(void) { int k; if (g) k = T->n; else k = R->n; f(k); return k; }
int qb1(void) { return (g ? T : R)->m; }
