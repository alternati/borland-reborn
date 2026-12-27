/* opts: -mc -O -Z -G */
/* Blocks whose reading the search has to find. r2: two blocks beside each other, an int of each
   in DX: the register is free again in the block beside (regvars.c:66-100, :192-247), and one
   variable in braces around both is not the same code in a small model: Lifter.parts cuts where
   DX is set anew and the cut reading is tried. x2, x3: DX is the high word of a long in one
   block, and looks like a variable of that block; the reading with the chars of the other block
   alone is the right one, tried after the whole ones (regvars.c:157). s1: a char of a case's
   braces, declared in braces of its own. Reduced from blocks made at random. Of no program. */
extern int f(int); extern int g, g2; extern char gc; extern long gl; extern void h(int);
void r2(int a, char *p, int *q)
{
    if (f(1)) {
        do { int v3 = a; g2 = v3 + a; q[v3] = a + v3; *p = v3; } while (--a);
    } else {
        do { int v6; v6 = q[a]; q[a] = q[a + 1]; q[a + 1] = v6; } while (--a);
    }
}
void x2(int a, char *p, int *q)
{
    if (a == 1) {
        long t1;
        t1 = a | a;
        t1++;
        gl = t1;
        t1++;
    } else {
        char t2;
        t2 = a;
        if (a == 3) {
            char t3;
            t3 = p[0];
            p[0] = p[1];
            p[1] = t3;
        }
        gc = t2;
    }
    h(a);
}
void x3(int a, char *p, int *q)
{
    if (a == 1) {
        long t1;
        t1 = a;
        gl = t1;
    } else {
        char t2;
        t2 = a;
        if (a == 3) {
            char t3;
            t3 = p[0];
            p[0] = p[1];
            p[1] = t3;
        }
        gc = t2;
    }
    h(a);
}
void s1(int a, char *p)
{
    switch (a) {
    case 1:
        break;
    case 2: {
            char t1;
            char t2[5];
            t1 = a & a;
            gc = t2[a & 3];
            g = t1;
            if (a == 3) {
                char t3;
                t3 = p[0];
                p[0] = p[1];
                p[1] = t3;
            }
        break; }
    default: g = 0;
    }
    h(a);
}
