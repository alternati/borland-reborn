/* opts: -mh */
/* As unused.c, with far data: the address of what is read and not used goes through ES. */
extern int row[], lim; extern char *text; int row[20]; int lim; char *text;
extern int ask(int); extern void show(int);
void u1(int n) { n > lim ? row[n] : ask(n); show(1); }
void u2(int n) { while (n--) (void)(lim ? *text++ : ask(2)); }
void u3(int n) { row[n]; show(n); }
void u4(int n) { n * lim; show(n); }
void u7(int n) { n ? *text : 0; show(n); }
int ub(int n) { return n > lim ? row[n] : ask(n); }
