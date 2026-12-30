/* opts: -ms */
/* if (!on) return; S at the end of a function and if (on) { S } are the same jumps, but only a !
   makes the char an int to compare it with 0: the first is what has cbw. Of no program. */
/* text d1: if (!on) */
/* text d1: return; */
/* text d2: if (on) { */
/* text d3: if (!on) */
/* text d3: continue; */
extern char on; extern int cur, tab[]; extern void bell(int);
void d1(int n) { cur = n; if (!on) return; bell(n); tab[n] = 0; }
void d2(int n) { cur = n; if (on) { bell(n); tab[n] = 0; } }
void d3(int n) { while (n--) { bell(n); if (!on) continue; tab[n] = cur; bell(2); } }
