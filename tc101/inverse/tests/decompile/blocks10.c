/* opts: -ms -O -Z */
/* As blocks9.c, with -O -Z. n1: c is not declared at the top of the arm, whose code uses DX for
   the call before it, but in braces of its own (regvars.c:89-94, codepass.c:161-164). n2: n is
   set anew from another variable of the block, and only the C without it shows which value is a
   variable. n3: what looked like registers of the function are variables of its blocks. n4: a
   value more is a variable, beside others found before. n5: what the text of n2 still lacks is
   mended from there first. n6: as m7 of blocks9.c, where the stores leave the value in AL. n7: c
   = c + d of chars in memory is not c += d (exprchk.c:439-444). n8: c is named by its two stores,
   so the first may stand inside the next statement. Of no program. */
extern int near_, far_, sum, tab[];
extern char mark, line[];
extern int next(int), count(void), pick(int, int);
extern char *text(int);
void n1(char k, int n)
{
    if (k <= far_ && sum) {
        unsigned u;
        u = count();
        {
            char c;
            c = u ^ near_;
            mark -= c;
        }
    }
}
int n2(int k)
{
    near_ = next(far_ - k);
    if (k > sum) {
        int n = 7 * k;
        int m = line[k];
        n = m;
        if (n) sum++;
    }
    return k;
}
void n3(int k)
{
    char c = near_ ^ k;
    int n = line[k];
    k = near_;
    far_ = c;
    sum = n + k;
}
int n4(unsigned u)
{
    char c = (near_ * sum) ^ near_;
    int n;
    n = c;
    u &= n;
    {
        int m;
        m = near_;
        sum = 7;
        far_ = m;
    }
    if (n < 10) {
        char *p = line + c;
        near_ += *p;
    }
    u &= n;
    return u;
}
int n5(int k)
{
    if (k > sum) {
        int n = 7 * k;
        int m = line[k];
        n = m;
        if (n) sum++;
    }
    if (k != sum) {
        char *p = text(k);
        char c = far_;
        c -= 3;
        *p = c;
    }
    return k;
}
void n6(int a, int b)
{
    int n = near_;
    char k;
    int m = a;
    k = (n - a) - b;
    while (!a) {
        a += k;
        {
            char c = 1;
            mark = c;
            c = mark;
        }
    }
}
int n7(char c, int a, int r)
{
    int n = pick(sum + near_, a);
    if (c != far_) {
        char k = near_ - n;
        mark |= r;
        k &= a;
    }
    if (n) {
        int v = r * n;
        far_ = v;
    }
    return r;
}
void n8(int k)
{
    long s = near_ - k;
    if (s >= sum) {
        far_ = next(k);
    } else {
        char c = sum;
        sum |= c;
        c = near_;
    }
    far_ += k;
}
