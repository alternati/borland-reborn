/* opts: -mc -O -Z -G */
/* As blocks9.c and blocks10.c, compact with -O -Z -G. o1: a value set and never read again: its
   assignment is a statement and not a part of the next one, where it would be named once and get
   no register (regvars.c:77, :169, :243-246). o2: an int whose register keeps it over one store.
   o3: a variable set twice in one arm. Of no program. */
extern int near_, far_, sum, tab[];
extern char mark, line[];
extern int count(void);
extern void show(int);
int o1(int k)
{
    int n = count();
    if (near_) {
        int a = (far_ | k) + k;
        int b;
        b = a | k;
    }
    n++;
    return k + n;
}
void o2(unsigned k, char *p)
{
    int n = k;
    int m = line[near_];
    do {
        int u = m;
        mark = u;
    } while (near_ > 10);
    show(n);
    *p = n;
}
void o3(char far *p)
{
    if (near_) {
        p = p + mark;
        if (far_) {
            char c = line[near_] - (*p);
            c &= 3;
            if (c) sum++;
        }
        mark = *p;
    }
}
