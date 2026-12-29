/* opts: -ms */
/* An unsigned index with a constant, in an array with a name: t[i - 1] takes 1 from i first, for the
   constant is not of i's type and stays (constfld.c:340-343); (t - 1)[i] has it in the address.
   Of no program. */
/* text ub1: (t - 1)[i] */
/* text ub4: (p - 1)[i] */
/* text ub5: (t + i - 4)[g + i] */
struct s { int a, b, c; }; extern int t[], grid[][7], g; extern struct s arr[]; extern long lt[]; struct h { int n; int v[8]; }; extern struct h hh; extern char ct[];
int ua1(unsigned i) { return *(t + i - 1); }
int ua2(unsigned i) { return t[i - 1]; }
int ua3(unsigned i) { return (arr + i - 2)->b; }
int ua4(unsigned i) { return arr[i - 2].b; }
int ua5(unsigned i) { return *(hh.v + i + 1); }
int ua6(unsigned i) { return hh.v[i + 1]; }
int ua7(unsigned i) { return grid[2][i]; }
int ua8(unsigned i, unsigned j) { return *(t + i + j - 3) + (i > 9); }
int ua9(unsigned i) { return t[i / 3] + *(t + i - 4); }
int ub1(unsigned i) { if (i > 7) return *(t + i - 1); return t[i + 2]; }
int ub2(unsigned i) { return ct[i - 2] + (i > 6); }
int ub3(unsigned i) { int z[9]; z[i] = i > 5; return *(z + i - 1); }
int ub4(int *p, unsigned i) { return i > 4 ? p[i - 1] : *(p + i - 1); }
int ub5(unsigned i) { return (t + i - 4)[g + i] + (i > 9); }
