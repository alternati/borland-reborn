/* opts: -mm -N */
/* The names of the headers that this file has for something else: they are not included.  And with
   -N, that nothing declares _stklen shows in the object, as DOS.H would. */
extern int int86(int, void *, void *), strlen(char *);
extern void show(int, int);
int buf, i, count;
int random(int n) { return n * 5 + buf; }
int regs(void) { char r[16]; r[1] = 0; int86(0x16, r, r); return r[0]; }
/* text walk: for (j = 0; j < len; j++) */
void walk(char *s) { int k, n = strlen(s); for (k = 0; k < n; k++) show(s[k], i + count); }
