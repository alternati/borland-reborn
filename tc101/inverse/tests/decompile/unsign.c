/* opts: -ms */
/* i * 3 * u: of operands of one type TCC moves the 3 to the end (constfld.c:340-343, :714-741). If it is
   multiplied first, i * 3 was converted: i is an int and the other side unsigned. The same for & | ^.
   Of no program. */
/* text w1: * 3 * */
/* text w5: & 7 & */
/* text w9: * 3 */
/* text wc: unsigned i_2; */
extern int got, *spot, room[]; extern unsigned mass;
int got, *spot, room[9]; unsigned mass;
int w1(int i, unsigned n) { return i * 3 * n; }
int w2(int i, unsigned n) { return i * 5 * (n * got); }
int w3(int i, unsigned n) { return spot[i] * 3 * (n * got); }
int w4(int i, unsigned n) { return room[i] * 7 * n + 1; }
int w5(int i, unsigned n) { return (i & 7) & n; }
int w6(int i, unsigned n) { return (i | 8) | (n | got); }
int w7(int i) { return (i ^ 5) ^ mass; }
int w8(int *p, unsigned *q) { return *p * 3 * (*q * got); }
int w9(int i, int n) { return i * 3 * n; }
int wa(int i, unsigned n) { got = n + (i + 4); return n > 5; }
struct row { char *tag; unsigned mark; }; extern struct row rows[];
struct row rows[8];
int wb(int k, int i) { return rows[k].mark + (i + 4); }
int wc(int k) { return rows[k].mark; }
