/* opts: -mc -O */
/* Halves: the segment still in AX, the high half of a long cut to a byte, a bit of a long, the
   count of a shift, the two bytes of an array of which one is only set. */
/* text parts: ((char *)arg_4 + */
/* text bits: 0x8000L */
/* text bytes: >> 16) & */
/* text shifts: >>= 3; */
struct hs { int k[50]; int *a, *b, *c; char *n; int z; };
struct ht { int a; struct ht *n; };
struct hl { int a; long l; };
extern int d1[]; extern int f(int), g(char *, int), start(struct hs *);
extern struct ht *get(int);
extern unsigned long ts; extern int i, m; extern unsigned char *b;
void parts(struct hs *p)
{
    p->a = p->k + 3; p->n = (char *)d1; p->b = p->k + 20; p->z = 0; p->c = p->k + 30;
    start(p);
}
void chain(struct ht **t)
{
    struct ht *q;

    q = get(0);
    *t = q + 1;
    *(t = &(q->n)) = (struct ht *)0;
    start((struct hs *)q);
}
void bits(struct hl *p)
{
    if (p->l & 0x8000L) f(1);
    if (!(p->l & 2L) && p->a) f(3);
}
void bytes(void)
{
    b[i++] = (unsigned char)((unsigned)(ts >> 16) & 0xff);
    b[i++] = (unsigned char)((unsigned)(ts >> 16) >> 8);
}
void shifts(unsigned t)
{
    unsigned long l;

    l = ts; l >>= 3; f((int)l & 7); l >>= t; f((int)l); l = l >> 5; ts = l;
}
int magic(int a)
{
    char c[2]; int k;

    if (a) { c[0] = (char)f(1); c[1] = (char)f(2); }
    else { c[0] = (char)f(3); c[1] = (char)f(4); }
    k = g(c, 2);
    if (g(c, 3)) return k;
    return 0;
}
