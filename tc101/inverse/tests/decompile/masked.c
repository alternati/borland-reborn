/* opts: -ms -O -Z */
/* & | ^ >> and * refuse a pointer (exprpars.c:1125, :504-515), so what they give, and what is given
   to a function with them, is a number, though a pointer is in it. Of no program. */
/* text k1: one((unsigned)s & 7) */
/* text k2: one((unsigned)s & a2) */
/* text k3: one((unsigned)at & 0xF) */
/* text k4: one((unsigned)p ^ a2) */
/* text k5: one((unsigned)p >> 4) */
extern void one(int); extern char *at;
char *at;
int k1(char *t) { one((unsigned)t & 7); return *t; }
int k2(char *t, unsigned n) { one((unsigned)t & n); return *t; }
void k3(void) { one((unsigned)at & 15); *at = 1; }
void k4(int *t, unsigned n) { one((unsigned)t ^ n); *t = 0; }
void k5(int *t) { one((unsigned)t >> 4); *t = 0; }
