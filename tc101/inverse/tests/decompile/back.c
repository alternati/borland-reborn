/* opts: -mc -G */
/* Without -O: `if (c) goto top;` far from a label at the top of a loop, and `continue`.
   `continue` goes to the place after the body, before the step and the jump back
   (stmtc.c:586-594), and without -O no jump is followed to where the next one goes, so a jump
   straight to the loop's top was written as a goto: the test is too far for a short jump, `je`
   over a `jmp`, which is read as one jump. k6: in a switch in for (;;). k7: the same with
   continue. k8, k9: both in while and do. Of no program. */
extern int next(void); extern void use(int, int, int, int); extern void bad(void); extern int g, h;
void k6(int a)
{
    for (;;) {
    again:
        a = next();
        switch (a) {
        case 1:
            use(a, 1, 2, 3); use(a, 2, 3, 4); use(a, 3, 4, 5); use(a, 4, 5, 6); use(a, 5, 6, 7);
            use(a, 1, 2, 3); use(a, 2, 3, 4); use(a, 3, 4, 5); use(a, 4, 5, 6); use(a, 5, 6, 7);
            if (g) goto again;
            bad();
        case 2:
            h = a;
            goto again;
        case 3:
            bad();
            break;
        }
        use(a, 0, 0, 0);
        if (h) return;
    }
}
void k7(int a)
{
    for (;;) {
        a = next();
        switch (a) {
        case 1:
            use(a, 1, 2, 3); use(a, 2, 3, 4); use(a, 3, 4, 5); use(a, 4, 5, 6); use(a, 5, 6, 7);
            use(a, 1, 2, 3); use(a, 2, 3, 4); use(a, 3, 4, 5); use(a, 4, 5, 6); use(a, 5, 6, 7);
            if (g) continue;
            bad();
        case 2:
            h = a;
            continue;
        case 3:
            bad();
            break;
        }
        use(a, 0, 0, 0);
        if (h) return;
    }
}
void k8(int a)
{
    while (a) {
    again:
        a = next();
        if (a == 1) {
            use(a, 1, 2, 3); use(a, 2, 3, 4); use(a, 3, 4, 5); use(a, 4, 5, 6); use(a, 5, 6, 7);
            use(a, 1, 2, 3); use(a, 2, 3, 4); use(a, 3, 4, 5); use(a, 4, 5, 6); use(a, 5, 6, 7);
            if (g) goto again;
            if (h) continue;
            bad();
        }
        use(a, 0, 0, 0);
    }
}
void k9(int a)
{
    do {
    again:
        a = next();
        if (a == 1) {
            use(a, 1, 2, 3); use(a, 2, 3, 4); use(a, 3, 4, 5); use(a, 4, 5, 6); use(a, 5, 6, 7);
            use(a, 1, 2, 3); use(a, 2, 3, 4); use(a, 3, 4, 5); use(a, 4, 5, 6); use(a, 5, 6, 7);
            if (g) goto again;
            if (h) continue;
            bad();
        }
        use(a, 0, 0, 0);
    } while (a);
}
