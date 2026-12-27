/* opts: -ms */
/* A variable of an inner block in DX, BX or CX in one stretch of code. m1: a value put in DL and
   taken from it again while AL still has it: the code never does that by itself
   (regalloc.c:121-161), so it is a variable, and one that is set twice. m2: a parameter in BL
   that is loaded before anything else is the function's (frame.c:406-419), and c in DL the
   block's. m3: the same function's result taken for a char and given to another as it came, with
   no cbw: it returns an int (cgoper.c:405-407). m4: SI set at the end and never read is the
   parameter again: a variable named once gets no register (regvars.c:77, :169, :243). m5: two of
   one block named as often: the one declared later chooses first (regvars.c:169). m6: SI and DI
   one variable after another, each of a block, beside n in DX. m7: a variable's last value, that
   nothing reads, is no other variable (regvars.c:77, :169, :243). m8: BX is no variable where t +
   *p is made, and the reading without it keeps DI by blocks. Of no program. */
extern int near_, far_, sum, tab[];
extern char mark, line[];
extern long big;
extern int next(int), pick(int, int);
extern void show(int);
extern char *text(int);
extern char far *open(int);
void m1(unsigned n)
{
    char far *p = open(n);
    while (n > far_ && near_ > 3) {
        char c = 7;
        c &= 5;
        far_ = c;
    }
    mark = *p;
}
void m2(char k)
{
    char c = near_;
    mark = (k - c) >> 2;
    k--;
}
void m3(int k)
{
    mark = next(k);
    show(next(k + 1));
}
void m4(char *p, int k)
{
    if (near_ < sum) {
        int n;
        n = line[k] * k;
        if (n) sum++;
    }
    if (near_) {
        char c = k;
        far_ = (mark ^ c) & (*p);
    } else {
        unsigned u;
        u = sum;
        p += u;
    }
    p = line + k;
}
int m5(unsigned a, unsigned k)
{
    char *p = text(a);
    int r = 0;
    if (k) {
        int n = line[k];
        if (k > 1) {
            int u = a;
            char c = 10;
            int v = n + c;
            far_ = k + u;
            if (v) sum++;
        } else r = pick(*p, n);
    }
    return r;
}
int m6(int k, char c)
{
    if (k > sum || sum) {
        char *p;
        int *q = tab + k;
        p = line + near_;
        if (k) {
            int n = c;
            c = k | c;
            tab[n] = 0;
        }
        near_ += *p;
        *q = 0;
    } else {
        int j;
        for (j = 0; j < far_; j++) { int n = k + j; sum += n; }
    }
    for (k = 0; k < far_; k++) near_ -= k;
    return (near_ & c) ^ far_;
}
void m7(char *p, int k)
{
    {
        char c = 0;
        c = mark;
    }
    show(next(k) + *p);
}
void m8(int a, int b, char far *p)
{
    unsigned n = next(b);
    do {
        char c = sum;
        unsigned u = (7 - c) >> 2;
        char d = (c >> 2) ^ *p;
        near_ += u;
        mark = d;
    } while (a != far_);
    {
        char k = n;
        if (k < far_) {
            long t = big - n;
            int *q = tab + n;
            long s = t + *p;
            big += s;
            b += a;
            near_ += *q;
        } else {
            if (b < far_) sum++;
        }
    }
    sum = line[b];
}
