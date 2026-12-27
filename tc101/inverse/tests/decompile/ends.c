/* opts: -ms -O */
/* With -O the blocks that go on at one place are compared from their last operations back, and
   what is the same operation on the same entries of TCC's table is kept once (crossjmp.c:76-90,
   :109-151, :219-268). A variable declared in each arm is an entry of each (cdecl.c:1570) at one
   place of the frame (frame.c:96-100): the ends that use it are the same bytes and stay apart,
   and the statement they begin is each arm's own. Of no program. */
extern int lamp(int); extern void ring(int), bell(int, int);
extern int sum, low, pile[], *shelf[]; extern long tally, heap[]; extern char letters[];

/* each arm pushes its own q, and the call after it is kept once */
int e1(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { int q; q = pile[s]; ring(q); bell(q, 4); } else { int q; q = pile[t]; bell(q, 1); bell(q, 4); }
    return s - t; }
/* a whole statement alike, on each arm's own variable */
int e2(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { int q; q = pile[s]; bell(q, 6); sum -= q; } else { int q; q = pile[t]; ring(q); sum -= q; }
    return s - t; }
/* three arms */
int e3(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { int q; q = pile[s]; bell(q, 6); low |= q; }
    else if (w == 20) { int q; q = pile[t]; ring(q); low |= q; }
    else { int q; q = pile[w]; ring(q + 1); low |= q; }
    return s - t; }
/* a long of each arm, a char of each arm, a pointer of each arm */
int e4(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { long z; z = heap[s]; ring(3); tally -= z; } else { long z; z = heap[t]; ring(5); tally -= z; }
    return s - t; }
int e5(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { char c; c = letters[s]; ring(3); sum ^= c; } else { char c; c = letters[t]; ring(5); sum ^= c; }
    return s - t; }
int e6(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { int *r; r = shelf[s]; ring(3); *r = w; } else { int *r; r = shelf[t]; ring(5); *r = w; }
    return s - t; }
/* the cases of a switch */
int e7(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    switch (w) {
    case 4: { int q; q = pile[s]; bell(q, 6); sum -= q; } break;
    case 6: { int q; q = pile[t]; ring(q); sum -= q; } break;
    case 9: low = 1; break;
    }
    return s - t; }
/* the arms return */
int e8(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { int q; q = pile[s]; ring(q); return q - s; }
    { int q; q = pile[t]; bell(q, 2); return q - s; } }
/* a block after the two arms has a variable of its own at the same place */
int e9(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { int q; q = pile[s]; bell(q, 6); sum -= q; }
    else { t--; { int q; q = pile[t]; bell(q, 7); sum -= q; } }
    { int q; q = pile[w]; bell(q, 8); sum -= q; }
    return s - t; }
/* one variable for both arms: the statement is kept once, whole */
int one(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    { int q; if (w < 9) { q = pile[s]; bell(q, 6); sum -= q; } else { q = pile[t]; ring(q); sum -= q; } }
    return s - t; }
/* an arm's own and the function's, at two places */
int two(int w) { int s, t, m; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    m = pile[w];
    if (w < 9) { int q; q = pile[s]; bell(q, 6); sum -= q; } else { ring(m); sum -= m; }
    return s - t + m; }
