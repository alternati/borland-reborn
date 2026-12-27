/* opts: -ms -O -Z */
/* Near and far pointers mixed, in near data: near data given as an argument, assigned and in
   initialisers, and near pointers made far. */
extern int arr[4], one, n;
extern char ch[];
extern int near *np;
extern int far *fp;
extern int *dp;
void near_use(int near *p);
void far_use(int far *p);
void two_use(char near *p, char far *q);
int near *nget(void);
int far *fget(void);
int near *a = arr;
int far *b = arr;
int far *t[2] = { arr, arr + 2 };
static int st[3];
int near *c = st;

void alone(void) { near_use(arr); }
void args(void) { near_use(&one); far_use(arr); far_use(&one); }
void more_args(void) { two_use(ch, ch); near_use(arr + 1); far_use(arr + 2); two_use("ab", "cd"); }
int params(int near *p, int far *q) { near_use(p); far_use(p); far_use(q); return *p + *q; }
int widened(int near *p, int far *q) { q = p; *q = 3; return p[2]; }
int in_frame(void)
{
    int a[4];
    int near *p = (int near *)a;
    int far *q = a;
    near_use((int near *)a);
    far_use(a);
    return *p + *q;
}
int results(void) { int near *p = nget(); int far *q = fget(); q = p; far_use(q); return p[1]; }
void assigned(void) { np = arr; fp = arr; dp = arr; }
void passed(void) { fp = np; near_use(np); far_use(np); far_use(fp); }
int indexed(int i) { np = &arr[i]; fp = &arr[i]; return np[1] + fp[i]; }
int stepped(void) { np++; fp++; *np = 1; *fp = 2; return np == arr; }
void initial(void) { near_use(a); far_use(b); far_use(t[1]); near_use(c); }
int statics(int i)
{
    int near *p = st;
    int far *q = st;
    p[i] = 1;
    q[i] = 2;
    near_use(p);
    far_use(q);
    return a[i] + b[i];
}
