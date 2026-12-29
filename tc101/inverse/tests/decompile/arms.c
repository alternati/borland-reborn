/* opts: -ms -O */
/* An arm of a ?: that steps a variable: the value of ++i goes to AX (inc si; mov ax,si), where an
   if with i++; got = i; stores SI itself. s1 to sa: the ?:; t1 to t7: ifs; t5: in (i = n) * 5 it
   is the register n came in that is used, not SI. Of no program. */
/* text s1: ? ++a2 : 0 */
/* text s4: ? 0 : ++a2 */
/* text s5: ? (a2 = 7) : 0 */
/* text t5: a2 = last; */
extern int got, last, row[]; extern char kind; extern void show(int); extern int ask(void);
int got, last, row[9]; char kind;
int s1(int c, int i) { got = c ? ++i : 0; return i; }
int s2(int c, int i) { row[++last] = c ? ++i : 0; return i; }
int s3(int c, int i) { show(c ? i -= 4 : 1); return i; }
int s4(int c, int i) { got = c ? 0 : ++i; return i; }
int s5(int c, int i) { got = c ? (i = 7) : 0; return i; }
int s6(int c, int i) { kind = c > 5 ? ++i : c > 3 ? --i : 0; return i; }
int s7(int c) { int i = ask(), k = c ? ++i : 0; show(k); show(k + i); return i; }
int s8(int c, int i) { while (c--) { got = i > 5 ? ++i * 3 : 0; show(i); } return i; }
int s9(int c, int i) { got = c ? row[i * 2 + --i] : 0; return i; }
int sa(int c, int i) { got = c ? i * 6 + --i * 6 : 0; return i; }
int t1(int c, int i) { if (c) { i++; got = i; } else got = 0; return i; }
int t2(int c, int i) { if (c) { i++; got = i; } else got = last; return i; }
int t3(int c, int i) { if (c) { i++; return i; } return 0; }
int t4(int c, int i) { if (c) { i--; got = i & 7; } else got = last; return i; }
int t5(int c, int i) { if (c) { i = last; got = i * 5; } else got = last; return i; }
int t6(int c, int i) { if (c) { i++; show(i); } else show(0); return i; }
int t7(int c, int i) { switch (c) { case 1: i++; got = i * 3; break; case 2: i--; got = i * 3; break; default: got = 0; } return i; }
