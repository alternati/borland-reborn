/* opts: -mh -G */
/* Longs. l1 to l6: l |= (long)i << 16, whose low half is or [l],0. l7 to l9: with far data a long
   that is only copied and compared with -1L is one because what it is copied from or to is; p1:
   and a pointer stays one. la, lb: two ints side by side are not a long. Of no program. */
/* text l1: << 16; */
/* text l7: long */
/* text p1: char *t; */
extern unsigned long bits; extern long sum, *cell; extern int n1; extern unsigned char tab[];
extern int ask(int); extern long tell(void); extern void show(int);
unsigned long bits; long sum, *cell; int n1; unsigned char tab[9]; struct { int a, b; } two;
void l1(void) { bits |= (unsigned long)ask(0) << 16; }
void l2(void) { long v = tell(); v |= (long)ask(0) << 16; sum = v; }
void l3(void) { bits ^= (unsigned long)n1 << 16; }
void l4(void) { *cell |= (long)tab[n1] << 16; }
void l5(void) { sum &= (long)n1 << 16; }
void l6(int k) { bits |= (unsigned long)(k ? ask(0) : 2) << 16; show(k); }
void l7(void)
{
    long kept = -1L, now;
    int low = 0;
    now = tell();
    show(low);
    if (kept == -1L) tab[2] = low = (int)(kept = now);
    if (now > 9L) show(low);
    now = kept;
    show((int)now);
}
long l8(int k)
{
    long a = tell(), b;
    show(k);
    b = a;
    if (a < sum) a = 4L;
    show(k);
    return b;
}
void l9(void)
{
    long a = sum * 3, b, c;
    b = a;
    ask(1);
    c = b;
    if (c == -1L) ask(2);
    sum = b;
    cell[1] = c;
}
int p1(char *s, int k)
{
    char *a = s, *b;
    show(k);
    b = a;
    if (b == (char *)0) return 1;
    a = b + 1;
    return *a;
}
void la(int i) { two.a |= n1; two.b |= i; two.a |= 4; two.b |= i; }
void lb(int i) { two.a |= 0; two.b |= i; }
