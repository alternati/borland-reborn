/* opts: -ml -O -Z -G */
/* The initialiser of a declaration keeps a step inside the value: int n = i += 2; leaves it in AX,
   and n is moved from there. In a statement the step goes in front (constfld.c:91-132, stmtc.c:507)
   and n is set from i's own place. sa: declarations; sb: statements; sc: a step in an arm of ?:,
   also inc si; inc si. Of no program. */
/* text sa1: = a1 += 2; */
/* text sa4: = (a1 += 2) + 5 */
/* text sc3: += 2) : */
extern int g, h, *ip; extern void k(int); extern int f(int);
int sa1(int i, int j) { int z = i += 2; k(j); k(j); return z + i; }
int sa2(int i) { int z = ++i; k(3); return z; }
int sa3(int i, int j) { int z = g += 2; k(j); k(j); return z; }
int sa4(int i, int j) { int z = (i += 2) + 5; k(j); k(j); return z; }
int sa5(int i, int j) { int z = ip[i += 4]; k(j); k(j); return z; }
int sa6(int i, int j) { k(j); { int z = g += j; k(i); return z; } }
int sb1(int i) { int z; z = i += 2; k(i); return z; }
int sb2(int i, int j) { int z; g += 2; z = g; k(j); return z; }
int sc1(int c, int n) { int i = 0, x; for (; i < n; i++) k(i); x = c ? i++ : n; k(i); return x; }
int sc2(int c, int n) { int i = 0; for (; i < n; i++) k(i); g = c ? --i : 0; k(i); return g; }
int sc3(int c, int n) { int i = 0; for (; i < n; i++) k(i); g = c ? i += 2 : n; k(i); return g; }
