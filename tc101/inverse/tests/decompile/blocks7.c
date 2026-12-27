/* opts: -ms */
/* The same bytes with a type for each arm. Blocks beside each other share their bytes
   (frame.c:96-100), and each has its own declarations: what is an int in one arm may be a
   pointer, an unsigned or a char in the other. One variable for both needs a cast at every use of
   one of the two, and for some uses no cast gives TCC's code. With the reading `fblock` each arm
   that sets the place first has a variable of its own (cgen.Gen.fplace), and its type is found
   from its own uses. v1: an int and a pointer to char. v2: an int and an unsigned, divided and
   shifted. v3: a long and an unsigned long. v4: a pointer to int and a pointer to long, stepped.
   Of no program. */
extern void note(void *);
extern int ask(void);
extern int width(char *), depth(char *);
extern void draw(int, int), drawl(long), join(char *, char *);
extern int mark; extern char *here, *there; extern long big; extern unsigned most;
extern unsigned long vast; extern int *ints; extern long *longs;
void v1(int k)
{
    int top;
    top = ask(); note(&top);
    if (k == 'a') { int w; w = width(here); note(&w); w >>= 1; draw(w, w * 3); }
    else { char *p; p = here; note(&p); p++; mark = *p; join(p, p + top); }
}
void v2(int k)
{
    int top;
    top = ask(); note(&top);
    if (k == 'a') { int w; w = width(here); note(&w); if (w > top) w /= 2; draw(w, w >> 2); }
    else { unsigned u; u = most; note(&u); if (u > most) u /= 2; draw(u, u >> 2); }
}
void v3(int k)
{
    int top;
    top = ask(); note(&top);
    if (k) { long a; a = big; note(&a); a /= top; drawl(a >> 3); }
    else { unsigned long b; b = vast; note(&b); b /= top; drawl(b >> 3); }
}
void v4(int k)
{
    int top;
    top = ask(); note(&top);
    if (k > top) { int *p; p = ints; note(&p); p++; mark = *p; draw(p[1], p[top]); }
    else { long *q; q = longs; note(&q); q++; big = *q; drawl(q[1] + q[top]); }
}
