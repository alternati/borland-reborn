/* opts: -ms -O -Z */
/* Rules that also did harm: each condition narrowed to what TCC does, with the function the rule
   was written for beside the one it spoiled. An initialised array is copied whole
   (cdecl.c:417-434); a long is stored with its address loaded once (cgoper.c:223-226); an int
   used three times has a register (regvars.c:155-180, :240-246); an index is multiplied whole
   (exprpars.c:897-902); a pointer steps by its element (exprchk.c:288-300); n - 1 + 2 is n + 1
   (constfld.c:343-346). Of no program. */
extern void use(char *); extern long get(char *); extern void put(void *); extern void two(int, int);
extern void lng(long); extern void farfree(char far *); extern int f(int); extern unsigned g;
struct rec { char n[10]; int k; };
struct ob { int tag; long v; };
struct fr { int n; struct ob *base; struct ob *top; };
struct st { struct st *a, *b; int n, m, k; int items[1]; };
struct two { long l; int a, b; };
extern struct ob *top; extern struct ob tab[]; extern struct fr gf; extern int gi[];
extern struct st **stab; extern struct st *mk(int);
extern int far *fp2; extern long far *lp; extern struct two far *tp; extern int tt[4][9]; extern int fl[];

/* an initialised object ends where its copy ends */
void in1(void) { char name[12] = "ab"; long k; use(name); if (get(name) == k) use(0); }
void in2(void) { char name[12] = "ab"; int k; use(name); if (k) use(name + 1); }
void in3(void) { struct rec s = { "ab" }; put(&s); if (s.k) use(0); }
void in4(void) { char name[12]; use(name); if (name[11]) use(0); }
void in5(void) { int t[4] = { 1, 2 }; int k; put(t); k += 2; put(t); }

/* two words stored one after the other, the address loaded again or not */
void wd1(void) { fp2[0] = 0; fp2[1] = 0; fp2[2] = 0; }
void wd2(void) { lp[0] = 0; lp[1] = 5; }
void wd3(void) { tp->l = 0; tp->a = 0; tp->b = 0; }
void wd4(int far *p) { p[0] = 0; p[1] = 0; p[3] = 0; p[4] = 0; }

/* halves set one by one, of a pointer or a long that had no register */
void hf1(char far *p) { *((unsigned *)&p + 1) -= (g + 15) >> 4; *(unsigned *)&p = g; farfree(p); }
void hf2(int a, int b) { b = 1; a = g; two(a, b); }
void hf3(long l) { ((int *)&l)[1] += g; ((int *)&l)[1] -= 2; ((int *)&l)[0] = 4; lng(l); }
void hf4(void) { long l; ((int *)&l)[1] = g; ((int *)&l)[1] += 2; ((int *)&l)[0] = 4; lng(l); }
void hf5(int a, int b) { int c, d; c = b; d = g; two(c, d); two(a, 1); two(a, 2); two(a, 3); two(b, b); }

/* two indexes, each with its scale, or one index */
int ix1(int i, int j) { return tt[i][j]; }
int ix2(int i, int j) { return fl[i * 2 + 1] + fl[j]; }
int ix3(void) { int t[2][9]; int i, j; for (i = 0; i < 2; i++) for (j = 0; j < 9; j++) t[i][j] = f(i); return t[1][3]; }
int ix4(int i, int j) { return fl[i * 9 + j]; }

/* q + 14 that is the address of a member */
int mb1(struct st *q, int *p, int *e) { int *r; int ok = 1; if (q->k == 3) { r = q->items; while (ok && p < e) if (*p++ != *r++) ok = 0; } return ok; }
int mb3(struct st *q) { struct st *r; r = q + 1; return r->k + q->k; }
int mb4(struct st *q, int *p) { int *r; r = q->items; q = q->b; *p = *r++; return *r + q->k; }
int mb5(int i, int *p, int *e) { struct st *q; int *r; int ok; q = stab[i]; ok = 0; while (!ok) { if (q->k == 3) { ok = 1; r = q->items; while (ok && p < e) if (*p++ != *r++) ok = 0; } if (!ok) { if (q->b) q = q->b; else { q = q->b = mk(i); ok = 1; } } } return q->m; }

/* (p + 2)[n - 1], and p[n + 1] */
void sm1(struct ob *q, int n) { *((q + 2) + (n - 1)) = *top; }
void sm2(struct ob *q, int n) { q[n + 1] = *top; }
int sm3(int *p, int n) { return *((p + 2) + (n - 1)); }
int sm4(int *p, int n) { return p[n + 1] + p[n - 1]; }
void sm5(int n) { *((tab + 2) + (n - 1)) = *top; }
int sm6(int n) { return *((gi + 3) + (n + 1)) + gf.base[n - 1].tag; }
long sm7(struct fr *q, int n) { return ((q->base + 2) + (n - 1))->v; }
