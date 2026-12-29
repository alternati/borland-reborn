/* opts: -mc -G -O */
/* The difference of two far pointers is that of their offsets, unsigned, made long (exprpars.c:
   1288-1295, cgoper.c:307-313), whatever is added to the pointers and whatever takes it. d1 to d9:
   in a sum, assigned inside it or not, of bytes and of structs; da to dd: as a long, where long -
   unsigned leaves the same code unless something is loaded before; de: that one; df to dh: an
   index with a constant of its own and one added to the pointer are two sums, for the product is
   not opened (constfld.c:343-346, :712-720). Of no program. */
/* text d2: end + 20 - at */
/* text d3: end + step - at */
/* text da: (end - at) */
/* text df: + (a2 - 1) * 6 + 12 */
struct item { int kind; long size; };
extern char *end, *at, room[]; extern struct item *top, *base; extern int step, left; extern long far_off; extern unsigned word;
extern void show(int); extern void put(char *, int);
char *end, *at, room[200]; struct item *top, *base; int step, left; long far_off; unsigned word;
void d1(int k) { if (k + (left = end - at) > 9) show(k); }
void d2(int k) { if (k + (left = end + 20 - at) > 9) show(k); }
void d3(int k) { if (k + (left = end + step - at) > 9) show(k); }
void d4(int k) { if ((left = at - (end + 20)) + k > 9) show(k); }
void d5(int k) { if (k + (left = top + 4 - base) > 9) show(k); }
void d6(char *p)
{
    int m;
    if (step + (m = end + 100 - p) >= 100) {
        do {
            if (m > 100 - step) m = 100 - step;
            put(p, m);
            p += m;
        } while ((m = end + 100 - p) > 0);
    } else
        put(p, m);
}
void d7(void) { while ((left = room + 100 - at) > 0) { put(at, left); at += left; } }
void d8(int k) { left = left + ((top - base) - k); }
void d9(int k) { if (k != 255 && top - (base + step) != k) show(k); }
void da(void) { far_off = step + (end - at); }
void db(char *p) { far_off = step - (end - p); }
void dc(void) { far_off = step + (top - base); }
void dd(void) { if (word < end - at) show(1); }
void de(unsigned a, unsigned b) { far_off = step + ((long)a - b); }
struct item *df(struct item *p, int n) { return p + (n - 1) + 2; }
int dg(struct item *p, struct item *q, unsigned n) { return (int)((p + (n + 5) - 2) - q) + 1; }
int dh(struct item *p, int n) { if (p + (n - 1) + 2 < top) return 1; return 5; }
