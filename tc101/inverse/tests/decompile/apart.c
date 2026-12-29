/* opts: -ms -G -O */
/* p[a + i] multiplies the sum by the size of what p points to; (p + a)[i] multiplies each and adds
   them one by one, for TCC does not open the product (constfld.c:712-720). i5: an index with its
   own product; i7: an array of arrays, which is the same as (p + a * 6)[i]. Of no program. */
/* text i1: (list + i)[j] */
/* text i2: list[a1 + a2] */
struct item { int kind; long size; }; struct name { char c[6]; };
extern struct item list[], *some; extern struct name *names; extern int row[], *cells, grid[10][6], got; extern long *big;
struct item list[9], *some; struct name *names; int row[60], *cells, grid[10][6], got; long *big;
void i1(int a, int i) { got = (list + a)[i].kind; }
void i2(int a, int i) { got = list[a + i].kind; }
void i3(int a, int b, int n) { int i; for (i = 0; i < n; i++) *(some + a + i) = *(some + b + i); }
void i4(int a, int n) { int i; for (i = 0; i < n; i++) (names + a)[i].c[0] = 1; }
void i5(int a, int i) { got = (row + a * 6)[i]; got = row[a * 6 + i]; }
void i6(int a, int i) { got = (cells + a)[i + 2]; got = cells[a + i + 2]; }
void i7(int a, int i) { got = grid[a][i]; got = (*(grid + a))[i]; }
void i8(int a, int i, int j) { got = (row + a + i)[j]; }
void i9(int a, int i) { (big + a)[i] = 0; big[a + i]++; }
int ia(int a, int i) { int t[20]; t[a] = i; got = t[a + i]; return (t + a)[i]; }
