/* opts: -mc -G -O -Z */
/* seams.c with far data, -G and -Z.  Of no program. */
extern int lamp(int); extern void ring(int), bell(int, int);
extern int sum, low, pile[], *shelf[];

int m1(int w) { int *q; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    if (w < 6) { bell(1, 1); low += *q; } else { ring(8); q--; low += *q; }
    return s - t + *q; }
int m2(int w) { int *q; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    if (w < 6) { q = shelf[t]; sum ^= q[2]; } else { ring(4); sum ^= q[2]; }
    return s + t + q[2]; }
int m3(int w) { int *q; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    if (w < 6) { ring(1); low += *q; } else if (w > 60) { ring(7); low += *q; } else { bell(2, 3); low += *q; }
    return s - t + *q; }
int once(int w) { int *q; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    if (w < 6) bell(1, 1); else { ring(8); q--; }
    low += *q;
    return s - t + *q; }
