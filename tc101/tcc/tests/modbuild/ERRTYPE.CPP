// modtest: -ml
// Errors on purpose, about the linkage of a name and the type an operator needs.
extern "C" int twice(int);
extern "Pascal" int other(int);
int twice(int, int);
extern "C" int twice(long);
extern "C++" int plain(int);
extern "C" int plain(int);
struct S { int a; } s; int *p; double d;
int use() { return *d + ~p + (s && 1) + (p * 2) + !s + (d % 2) + p[p] + (s ? 1 : 2) + -s; }
void sw() { switch (d) { case 1: break; } while (s) ; }
