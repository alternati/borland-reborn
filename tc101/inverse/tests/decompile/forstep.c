/* opts: -ms -O */
/* An expression that is a statement, and a for's first one, have their steps taken out and done
   beside them (stmtc.c:507, :871; constfld.c:91-132); a for's third expression has not
   (stmtc.c:565). So in `v = *++q` as the third expression ++q is one operation with its value in
   a register, and after it q is not read again: with -O that end is not the same operation as the
   first expression's `v = *q` (crossjmp.c:76-80) and both keep their load, the same bytes; with q
   in a register it is `mov bx,si`. Of no program. */
extern int lamp(int);
extern int sum, low, *shelf[]; extern char *words[];

/* q and v in registers */
void n1(int w) { int *q; int v; q = shelf[w]; for (v = *q; v > 0; v = *++q) sum += v; }
/* in the frame */
int n2(int w) { int *q; int v; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    for (v = *q; v != 7; v = *--q) low ^= v;
    return s + t; }
/* a char pointer */
int n3(int w) { char *p; int c; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    p = words[w];
    for (c = *p; c; c = *++p) sum += c;
    return s + t; }
/* a step of more than one */
int n4(int w) { int *q; int v; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    for (v = *q; v > 0; v = *(q += 4)) low ^= v;
    return s + t; }
/* the step and the read as two expressions: the read is joined to the first one's */
int two(int w) { int *q; int v; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    for (v = *q; v != 7; q--, v = *q) low ^= v;
    return s + t; }
/* a while, the step inside a statement: taken out, and joined too */
int three(int w) { int *q; int v; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    q = shelf[w];
    v = *q;
    while (v != 7) { low ^= v; v = *--q; }
    return s + t; }
