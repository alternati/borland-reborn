/* opts: -ms -O */
/* A block that a jump went to when the jumps were resolved has its registers forgotten
   (jumpopt.c:273, peephole.c:142-143), and stays so when the ends of the blocks before it are
   found alike and kept once, in a block of their own that the jumps now go to
   (crossjmp.c:160-176). So a variable loaded in the joined end and loaded again after it, with
   nothing between that could have changed it (peephole.c:55-80), tells where the arms ended: the
   statements before that load were written in each arm. Of no program. */
extern int lamp(int); extern void ring(int), bell(int, int);
extern int sum, low, pile[], *shelf[];

/* the arms end alike and the return reads through q again */
int m1(int w) { int *q; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w; s ^= t; t -= s; s += t;
    q = shelf[w];
    if (w > 2) { ring(1); sum -= *q; } else { bell(2, 3); q++; sum -= *q; }
    return s + t + *q; }
/* an arm sets q anew */
int m2(int w) { int *q; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w; s ^= t; t -= s; s += t;
    q = shelf[w];
    if (w > 2) { q = shelf[s]; low |= q[1]; } else { ring(4); low |= q[1]; }
    return s - t - q[1]; }
/* three arms */
int m3(int w) { int *q; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w; s ^= t; t -= s; s += t;
    q = shelf[w];
    if (w > 2) { ring(1); sum -= *q; } else if (w < -2) { ring(7); sum -= *q; } else { bell(2, 3); sum -= *q; }
    return s + t + *q; }
/* a plain variable: an index */
int m4(int w) { int n; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w; s ^= t; t -= s; s += t;
    n = pile[w];
    if (w > 2) { ring(1); sum = pile[n]; } else { bell(2, 3); sum = pile[n]; }
    return pile[n] + s + t; }
/* written once after the if: nothing is loaded again */
int once(int w) { int *q; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w; s ^= t; t -= s; s += t;
    q = shelf[w];
    if (w > 2) ring(1); else { bell(2, 3); q++; }
    sum -= *q;
    return s + t + *q; }
