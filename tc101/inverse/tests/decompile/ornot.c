/* opts: -ms -O */
/* Only a ! on it makes a char an int to compare it with 0 (RULES.md, R-116): where a || b has
   such a char that is not 0, the C is !(!a && !b). Of no program. */
/* text n1: if (!(a1 && !c)) */
/* text n4: return !(a1 && !c); */
/* text n5: if (a1 || c) */
/* text n5: if (a1 || !c) */
extern char c, d; extern unsigned char u; extern int g, h; extern int f(int);
int n1(int i) { if (!(i && !c)) return 3; f(i); return i; }
void n2(int i, char *s) { if (!(*s && !u)) f(i); h = i; }
int n3(int i, char *s) { while (!(*s && !u)) f(i); return h; }
int n4(int i) { return !(i && !c); }
int n5(int i) { if (i || c) f(i); if (i || !c) f(2); return h; }
int n6(int i) { if (!(i && !c && !d)) return 3; if (!(i && !(c || !d))) return 4; return f(i); }
int n7(int i) { if (!i && !c) goto L; f(i); h = 3; L: return f(2); }
int n8(int i) { if (i || !!c) g = 3; if (!(!i && !c)) h = 3; return 0; }
