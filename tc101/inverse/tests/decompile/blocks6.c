/* opts: -mc -G -O -Z */
/* A place of the frame that is a variable of each arm. Blocks beside each other start where the
   scope around them ended (frame.c:96-100), so a variable of one arm and a variable of the other
   have the same bytes; but they are two entries of TCC's table. With -O two equal tails are
   joined only where their operands are the same entry (crossjmp.c:82-84), so the tails of two
   arms that push each its own variable stay apart, and with one variable for both they would be
   joined. The bytes of the frame do not tell it: the reading `fblock` gives each arm that sets
   the place first a variable of its own, and all below that place with it. u1: two arms. u2:
   three, one with a second variable. u3: the cases of a switch. u4: set in one arm and read in
   another, in a loop: one variable, of the function. Of no program. */
extern void note(void *);
extern int ask(void);
extern int width(char *), depth(char *);
extern void draw(int, int), drawl(long);
extern int mark; extern char *here, *there; extern long big;
void u1(int k)
{
    int top;
    top = ask(); note(&top);
    if (k == 'a') { int w; int d; w = width(here); d = depth(here); note(&w); note(&d); draw(w, d); }
    else if (k == 'b') { int w; w = depth(there); note(&w); draw(w, top); }
}
void u2(int k)
{
    int top;
    top = ask(); note(&top);
    if (k < 0) { int w; w = depth(here); note(&w); draw(w, top); }
    else if (k == 0) { int w; int d; d = ask(); w = depth(there); note(&w); note(&d); draw(w, d); }
    else if (k == 9) { int w; int d; w = width(here); d = depth(there); note(&w); note(&d); draw(w, d); }
    else mark = top;
}
void u3(int k)
{
    int top;
    top = ask(); note(&top);
    switch (k) {
    case 3: { int w; long q; w = depth(here); q = big; note(&w); note(&q); drawl(q + w); break; }
    case 5: { long r; int d; r = big; d = depth(there); note(&r); note(&d); drawl(r - d); break; }
    default: mark = top;
    }
}
void u4(int k)
{
    int held;
    for (;;) {
        k = ask();
        if (k == 1) { held = depth(here); note(&held); }
        else if (k == 2) { draw(held, k); }
        else break;
    }
}
