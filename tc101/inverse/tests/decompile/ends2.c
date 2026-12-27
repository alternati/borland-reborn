/* opts: -ml -G -O -N */
/* ends.c in the large model and with -G, where only the block that falls in is compared with
   each that jumps (crossjmp.c:253-268).  Of no program. */
extern int lamp(int); extern void ring(int), bell(int, int);
extern int sum, low, pile[], *shelf[]; extern long tally, heap[]; extern char letters[];

int e1(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w > 30) { int q; q = pile[t]; bell(q, 2); bell(3, q); } else { int q; q = pile[s]; ring(q); bell(3, q); }
    return s + t; }
int e2(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w > 30) { int q; q = pile[t]; ring(q); low += q; } else { int q; q = pile[s]; bell(q, q); low += q; }
    return s + t; }
int e3(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w > 30) { int q; q = pile[t]; ring(q); sum &= q; }
    else if (w < 2) { int q; q = pile[s]; bell(q, 5); sum &= q; }
    else { int q; q = pile[3]; bell(5, q); sum &= q; }
    return s + t; }
int e4(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w > 30) { long z; z = heap[t]; ring(1); tally += z; } else { long z; z = heap[s]; ring(2); tally += z; }
    return s + t; }
int e5(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w > 30) { int *r; r = shelf[t]; ring(1); *r = 9; } else { int *r; r = shelf[s]; ring(2); *r = 9; }
    return s + t; }
int e6(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    switch (w) {
    case 2: { int q; q = pile[t]; ring(q); low += q; } break;
    case 3: { int q; q = pile[s]; bell(q, q); low += q; } break;
    case 8: sum = 0; break;
    }
    return s + t; }
int e7(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w > 30) { int q; q = pile[t]; ring(q); low += q; }
    else { s++; { int q; q = pile[s]; ring(q + 2); low += q; } }
    { int q; q = pile[w]; ring(q + 4); low += q; }
    return s + t; }
int one(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    { int q; if (w > 30) { q = pile[t]; ring(q); low += q; } else { q = pile[s]; bell(q, q); low += q; } }
    return s + t; }
