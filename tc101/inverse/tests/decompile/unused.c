/* opts: -ms -O -G -Z */
/* A value that nothing uses. TCC makes the code of the whole of an expression statement, and what
   it left in AX or BX is not read: both arms of a ?:, a product, an element. Of no program. */
int row[20], lim; char *text; long far_off; unsigned at;
extern int ask(int); extern void show(int);
/* text u1: ? */
/* text u4: * */
void u1(int n) { n > lim ? row[n] : ask(n); show(1); }
void u2(int n) { while (n--) (void)(lim ? *text++ : ask(2)); }
void u3(int n) { row[n]; show(n); }
void u4(int n) { n * lim; show(n); }
void u5(int n) { *text++; show(n); }
void u6(int n) { text[n]; n + 1; lim; show(n); }
void u7(int n) { n ? *text : 0; show(n); }
void u8(int n) { (n > 3 ? ask(n) : lim); show(n); }
void u9(int n) { far_off; show(n); -lim; }
/* the function's result, and what the next one reads, stay */
int ua(int n) { show(n); return n * lim; }
int ub(int n) { return n > lim ? row[n] : ask(n); }
int uc(int n) { int k = row[n]; show(k); return k; }
