/* opts: -ml -G -O -N */
/* Variables of inner blocks in the frame, below a temporary. A scope's variables go down from
   where the scope around it ended, and each scope inside starts again where its parent ended
   (frame.c:68-103, cgdriver.c:59-60); a temporary is the outer scope's (regvars.c:117) and is
   made after the function's declarations: by a switch that searches a table (switch.c:121), by
   the 8087 (saveregs.c:388, :404). So what is below a temporary, ten bytes or less, is a block's:
   no declaration at the top puts it there. t1: the 8087's temporary. t2, t3: a long switch's, one
   and two. t4: braces of their own, and an array of the function below all. t5: a block in a
   block. t6: blocks in cases. t7: one arm lower than the other. t8: used in the loop, declared in
   the arm. t9: arrays of ten bytes and less, and more. Of no program. */
extern void note(void *);
extern int ask(void);
extern int width(char *), depth(char *);
extern void draw(int, int), drawl(long), join(char *, char *);
extern int mark; extern char *here, *there; extern long big; extern double ratio;
void t1(int k)
{
    int top;
    top = ask(); note(&top);
    if (k) { int b; b = depth(here); note(&b); ratio = k; draw(b, top); }
    ratio = big;
    draw(top, k);
}
void t2(int k)
{
    int top; int mid;
    top = ask(); note(&top); mid = ask(); note(&mid);
    if (k == 'V') {
        int n;
        n = width(here); note(&n); draw(n, top);
        switch (big) { case 1L: mark = 1; break; case 100L: mark = 2; break;
                       case 1000L: mark = 3; break; case 5000L: mark = 4; break;
                       case 9000L: mark = 7; break; }
    }
    draw(mid, top);
}
void t3(int k)
{
    int top;
    top = ask(); note(&top);
    switch (big) { case 1L: mark = 1; break; case 100L: mark = 2; break; case 1000L: mark = 3; break;
                   case 5000L: mark = 4; break; case 9000L: mark = 7; break; }
    if (k) { long w; w = big + top; note(&w); drawl(w); }
    switch (big + 1) { case 1L: mark = 11; break; case 100L: mark = 12; break;
                       case 1000L: mark = 13; break; case 5000L: mark = 14; break;
                       case 9000L: mark = 17; break; }
}
void t4(int k)
{
    char name[20]; int top;
    top = width(name); note(&top);
    {
        int n; n = depth(name); note(&n); draw(n, top);
    }
    ask();
    switch (big) { case 1L: mark = 1; break; case 100L: mark = 2; break; case 1000L: mark = 3; break;
                   case 5000L: mark = 4; break; case 9000L: mark = 7; break; }
    {
        long m; m = big; note(&m); drawl(m);
    }
}
void t5(int k)
{
    int top;
    top = ask(); note(&top);
    while (k--) {
        int a;
        a = depth(here); note(&a);
        if (a > top) { int b; char c; b = width(there); c = *here; note(&b); note(&c); draw(b, c); }
        else { long d; d = big; note(&d); drawl(d + a); }
        ratio = a;
    }
}
void t6(int k)
{
    int top;
    top = ask(); note(&top);
    switch (k) {
    case 1: { int n; n = depth(here); note(&n); draw(n, top); } break;
    case 2: { char *p; p = there; note(&p); join(p, p + 1); break; }
    case 3: ratio = top; break;
    }
}
void t7(int k)
{
    int top;
    top = ask(); note(&top);
    if (k > 3) {
        int x;
        x = depth(here); note(&x);
        while (x--) { int y; y = width(there); note(&y); draw(y, x); ratio = y; }
    } else { long z; z = big; note(&z); drawl(z + top); }
}
void t8(int k)
{
    int top;
    top = ask(); note(&top);
    if (k > 3) {
        int x; int y;
        y = width(there); note(&y);
        while (y--) { x = depth(here); note(&x); draw(y, x); ratio = x; }
        draw(y, top);
    }
}
void t9(int k)
{
    int top;
    top = ask(); note(&top);
    if (k) { char a[8]; int n; n = width(a); note(&n); draw(n, a[3]); ratio = n; }
    else { char b[24]; long m; m = depth(b); note(&m); drawl(m + b[5]); }
}
