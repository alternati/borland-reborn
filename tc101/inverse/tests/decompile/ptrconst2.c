/* opts: -mc */
/* As ptrconst.c with far pointers. A constant added to a pointer that is loaded is a displacement, [bx-2], when it is the pointer's
   (constfld.c:712-720); in the index, p[i - 1], TCC takes it from the index first, in a dec. In a named
   array both are in the address. Of no program. */
/* text n1: (p - 1)[i] */
/* text n3: (p + i - 1)[j] */
/* text n4: room[i - 1] */
/* text n8: - 1] */
/* text na: ->a_2[i] */
/* text nd: (p++ + i)[j] */
/* text nc: ))[ */
struct item { int kind, size, *places; }; struct set { int n, spots[8]; };
extern int room[], got; extern struct item *stock;
int n1(int *p, int i) { return *(p + i - 1); }
int n2(struct set *s, int i) { return *(s->spots + i - 1); }
int n3(int *p, int row, int i) { return *(p + row + i - 1); }
int n4(int i) { return *(room + i - 1); }
int n5(int i) { return (stock + i - 2)->size; }
int n6(struct item *p, int row, int i) { return (p + row + i + 1)->kind; }
void n7(long *p, int row, int i) { *(p + row + i - 1) = 0; got = *(p + i - 2) == 1; }
int n8(int *p, int i) { return p[i - 1]; }
int na(struct set *s, int i) { return s->spots[i]; }
int nb(int *p, int *q, int i) { *q = 1; return *(p + (q - stock->places) + i); }
int nc(int *p, int a, int b, int i) { return *(p + (a - b) + i); }
int n9(int row, int i) { int z[9]; z[row] = 1; return *(z + row + i - 1); }
int nd(struct item *p, int row, int i) { return (p++ + row)[i].size; }
int ne(int *p, int i) { while (*p++) i++; return *(p + 2 + i); }
