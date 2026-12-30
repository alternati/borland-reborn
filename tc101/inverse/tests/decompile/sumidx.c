/* opts: -ms */
/* cp[i + j]: i + j is made first and cp added to it (flowblk.c:528-588), so what the sum begins
   with is an index, in a register or not; (cp + i)[n] begins with cp, but so does no less p[n + i]
   with n, and mov bx,[x]; add bx,si; [bx+di] is one and the other. Of no program. */
/* text i1: cp[j + j] */
/* text i2: cp[i + j] */
struct q { int a; int *p; unsigned char *r; };
extern unsigned char *cp, ub[]; extern char *names; extern int *ip, t[], g; extern struct q *sq;
void i1(struct q *s, int n) { register int i = 0, j = n; int *q = s->p; j = s->a; cp[i + i] = (unsigned char)((unsigned)q & 15); *(ub + j + j) = (unsigned char)*(t + n + 64); g = i + j; }
void i2(int n) { register int i = n, j = g; i++; j -= 3; cp[i + j] = 7; g = i * j; }
void i3(struct q *s, int n) { register int i = 0, j = n; j = s->a; cp[n + i] = 1; g = i + j; t[i] = j; }
void i4(struct q *s, int n) { register int i; for (i = 0; i < n; i++) s->r[i + i + n] = (unsigned char)i; g = i; }
int i6(char *p, int n) { register int i = g, j = n; i++; j--; return p[i + j] + p[i + i] + i - j; }
int i7(int n) { register int i = n, j = g; i++; j++; return ip[i + j] + ip[i + i] + names[i + j + j] - j; }
int i5(struct q *s, int n) { register int i = n; i += g; return s->r[i + g] + i; }
void i8(int n) { register int i; for (i = g; i < n; i++) sq->r[i + n] = 3; }
int i9(int n, int m) { register int i = m, j = g; i++; j++; return names[i + j + n] - i; }
