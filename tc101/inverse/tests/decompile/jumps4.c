/* opts: -ms -O */
/* With -O a jump to a jump goes straight there (jumpopt.c:147-149): a test before a while goes to
   the loop's test, not to the jmp it starts with; a switch whose default is the function's end.
   Of no program. */
int g, g2;
extern int f(int); extern void h(int);

/* the || of an if around a while */
void en1(int a, int b) { if (a || g) { while (b) b = f(1); h(2); } h(3); }
/* the end of an if before a while, in an if with an else: the loop's && leaves by a jump too */
void en2(int a, int b) {
    if (a > 1) { if (b) h(3); while (a < b && g) { g = 6; b = f(7); } } else h(4);
    h(22);
}
/* a while of an || first in an if of the same */
int en3(int a, int b) {
    while (a < b && g) { if (a || g) { while (a || g) h(14); break; } }
    return 21;
}
/* the else of an if is a while */
void en4(int a, int b) { if (a) h(1); else while (b) b = f(2); h(3); }
/* a searched switch in a loop: its default and two cases are the function's end */
void en5(int a, int b) {
    int i;
    for (i = 0; i < a; i++) {
        switch (b) { case 0: a++; break; case 1: return; case 5: h(4); case 20: h(8); break;
        case 300: return; }
        h(14);
    }
}
