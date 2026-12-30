/* opts: -ms -O */
/* A long given to a function reached through a pointer: it pushes both words unless a prototype
   says that the parameter is an int (callchk.c:252-253, exprpars.c:1019). Of no
   program. */
/* text h1: (*hook)(int) */
extern void (*hook)(int); extern void (*pair)(int, int); extern void (*wide)(long); extern long total, size(int);
void h1(int n) { long r = size(n); (*hook)(70000L % r); }
void h2(int n) { long r = size(n); if (n) (*hook)(n); (*hook)(total % r); }
void h3(int n) { long r = size(n); (*pair)(n, total + r); }
void h4(int n) { long r = size(n); (*wide)(total % r); }
