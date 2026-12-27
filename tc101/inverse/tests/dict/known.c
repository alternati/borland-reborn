/* Hand-written functions for `make dictcheck` (tools/dictcheck.py): the dictionary should
   explain much of their bodies.  The first ones are probes (P-015, P-003, P-050).
   A comment `want C` is C that must be among what the cover proposes for that function
   (arg_1st: its first parameter). */
struct S { int a, b, c; };
struct S *rec;
struct S far *fp;
int g;
long total;
unsigned char flags;
int fi();
void fv();

void tie(void) { int a, b; a = g; b = g; g = a + b; g = a + b; }
void more(void) { int a, b; a = g; b = g; g = a + b; g = a + b; g = a; }
void stores(void) { rec->a = 1; rec->b = 2; rec->c = 3; }
void farstores(void) { fp->a = 1; fp->b = 2; fp->c = 3; }
void cond(void) { if (rec->a) rec->b = 1; rec->a = 2; }

int sum(int n, int far *p)
{
    int i, s;
    s = 0;
    for (i = 0; i < n; i++)
        s += p[i];
    return s;
}

void update(int k, long d)
{
    total += d;
    flags |= 4;
    if (k > 3) fv();
    g = fi(k, g);
    total = total * 3;
}

int pick(int a, int b)
{
    if (a < b) fv();
    g = a - b;
    return a & 7;
}

/* a register reused from the statement before, a struct with members the grammar has not */
struct V { char pad[18]; int h, w; unsigned char tag; };
extern struct V far *vp;
extern unsigned char ch, tab[40];
extern unsigned char far *bytes;
extern char far *msg;
extern int num;
void fc(char);

void live(int n)
{
    vp->h = 3;                           /* want vp->i_18 = 3; */
    vp->w = n;                           /* want vp->i_20 = arg_1st; */
    vp->tag |= 64;
}

void hold(int n)
{
    int k;
    k = fi(n, num);                        /* want si = f1_i(arg_1st, num); */
    if (k == 700) fv();                  /* want if (si == 700) { */
    bytes[ch] = tab[ch];
}

void args(int n)
{
    fv(n + 11, bytes, 77);               /* want f1_v(arg_1st + 11, bytes, 77); */
    fc(ch);                              /* want f1_v(ch); */
    fv(num > 9 ? 21 : 34);                 /* want f1_v(num > 9 ? 21 : 34); */
}

void loops(int n)
{
    do {
        fv();
        n -= 6;                          /* want si -= 6; */
    } while (n > 9 && ch != 7);
    if (n == 12 || num < 40) fv();
    else ch = 9;                         /* want ch = 9; */
    msg = "text";
}

void sw(int n)
{
    switch (n) {
    case 3: num = 1; break;
    case 4: num = 5; break;
    case 5: num = 9; break;                /* want num = 9; */
    case 6: fv(); break;
    case 7: num = 2; break;
    }
}
