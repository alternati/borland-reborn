/* opts: -ms -O */
/* s + (p - q): p - q is made first and added to s, which is loaded after it.  Of an int and a
   pointer TCC adds to the pointer, so p - q there is a number and not a pointer less an int.
   a4, a5: the other order. Of no program. */
/* text a1: + (cp - base) */
extern char *cp, *base, *copy(void); extern int *ip, *jp, line, cur; extern void free(void *), stop(int, char *, char *);
void a1(void) { int at = line; char *s = copy(); char *t = s + (cp - base); if (*cp) stop(at, s, t); free(s); }
void a2(void) { char *p; int at = line; char *s = copy(); char *t = s + (cp - base); p = cp + 2; for (;;) { if (*p == 42) { cp = p + 2; free(s); return; } if (*p == 10) { cur++; if (base == 0) stop(at, s, t); p = cp; } else ++p; } }
int a3(int n) { if (*cp) n++; return n + (cp - base); }
int a4(int n) { if (*cp) n++; return (cp - base) + n; }
char *a5(int n) { if (*cp) n++; return cp - cur + n; }
char *a6(char *s) { if (*s) cur = *cp; return s + (cp - base); }
int *a7(int *s) { if (*s) cur = *ip; return s + (ip - jp); }
int a8(int n) { if (*ip) n++; return n + (ip - jp); }
