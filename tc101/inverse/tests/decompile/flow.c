/* opts: -mc -G -O -Z -N */
/* One function for each way control flows. */
extern int g, h, done;
extern unsigned u;
extern char name[], *text;
extern int next(void), test(int);
extern void act(int), pair(int, int), stop(void);

void if_only(int a) { if (a > 3) act(a); g = a; }
void if_else(int a) { if (a) act(1); else { g = 2; act(a); } h++; }
int early(int a) { if (a < 0) return -1; if (a == 0) return 0; act(a); return 1; }
void ladder(int a)
{
    if (a == 1)
        g = 5;
    else if (a > 7)
        g = h;
    else if (test(a))
        act(3);
    else
        stop();
}
void and_or(int a, int b) { if ((a && b) || g) act(a); if (a > 1 && (b < 2 || h)) act(b); }
int as_value(int a, int b) { return a && b; }
int compared(int a, unsigned b) { g = a > 3; h = b >= u; return !a; }
void loop_while(void) { while (next()) act(g); }
void loop_for(int n) { int i; for (i = 0; i < n; i++) act(i); }
void loop_two(int n)
{
    int i, j;
    for (i = 0; i < n; i++)
        for (j = i; j > 0; j--)
            pair(i, j);
}
void loop_do(void) { do { act(g); g--; } while (g > 0); }
void loop_ever(void) { for (;;) { if (next()) break; act(1); } stop(); }
void loop_cont(int n)
{
    int i;
    for (i = 0; i < n; i++) {
        if (test(i))
            continue;
        if (i == 9)
            break;
        act(i);
    }
    done = i;
}
int choose(int a) { return a > 2 ? g : h; }
void choose_arg(int a) { act(a ? 3 : 4); }
int sw_table(int a)
{
    switch (a) {
    case 1: act(1); break;
    case 2: g = 3;
    case 3: act(4); break;
    case 5: return 8;
    case 6: h = 1; break;
    default: stop();
    }
    return g;
}
void sw_chain(int a)
{
    switch (a) {
    case 'a': g = 1; break;
    case 'x': act(2); break;
    default: h = 4;
    }
    done = 1;
}
void sw_sparse(int a)
{
    switch (a) {
    case 10: g = 1; break;
    case 200: g = 7; break;
    case 3000: act(2); break;
    case 77: act(6); break;
    case 415: stop(); break;
    case 9000: h = 3; break;
    }
}
void comma(void) { int c; while ((c = next()) != 0 && c != 13) act(c); }
void copy(char *d, char *s) { while ((*d++ = *s++) != 0) ; }
int length(char *s) { int n; n = 0; while (*s) { s++; n++; } return n; }
