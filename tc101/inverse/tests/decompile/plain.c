/* opts: -ms */
/* No optimiser, small model: how TCC compiles by default. */
extern int g, h, v[];
extern char *s;
extern void act(int);
extern int test(int, int);

int max(int a, int b) { if (a > b) return a; return b; }
void count(int n) { int i; for (i = 0; i < n; i++) { if (v[i] == 0) continue; act(v[i]); } }
int sum(int *p, int n) { int t; t = 0; while (n-- > 0) t += *p++; return t; }
void pick(int c)
{
    switch (c) {
    case 1: act(1); break;
    case 2: act(5); break;
    case 3: g = 1; break;
    case 4: h = g; break;
    default: act(0);
    }
}
int both(int a) { if (a && test(a, 3)) g = 2; else g = 4; return g + a; }
int gcd(int a, int b) { int t; while (b) { t = a % b; a = b; b = t; } return a; }
