/* opts: -ml -G -O */
/* A function that gives a pointer to a function: what it takes goes inside, void (*f(int, int))().
   With it outside nothing of the text compiled, and every other readable form was left out with it.
   Of no program. */
/* text fa: swap_hook(int, int))() */
/* text fa: 0x7F */
/* text fc: swap_hook(int, int))() */
extern void (*swap_hook(int, int))();
extern void (*old)();
extern int count, put(char, int);
void fa(int n) { old = swap_hook(n, 1); if (n) (*old)(); put('x', n & 0x7F); }
void fc(int n) { if (swap_hook(n, 3) != old) count = 0; }
