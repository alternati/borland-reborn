/* opts: -ms -O */
/* x - K stays a subtraction only where it is unsigned: of an int it is made x + -K
   (constfld.c:384-387). So `sub dx,16` on a variable that is compared as an int is the int less
   an unsigned number, n - 16U. With a variable in each arm at one place of the frame, and the
   ends joined by -O, no single variable's type mends the text. Of no program. */
extern int lamp(int); extern void ring(int), bell(int, int);
extern int sum, low, pile[];

/* three arms, each its n */
int k1(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 3) { int n; n = pile[s]; if (low > 16 - n) ring(n); sum = sum + (n - 16U); }
    else if (w < 9) { int n; n = 3; if (low > 16 - n) ring(n); sum = sum + (n - 16U); }
    else { int n; n = 7; if (low > 16 - n) ring(n); sum = sum + (n - 16U); }
    return s + t; }
/* two arms, both set to a number */
int k2(int w) { int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    if (w < 9) { int n; n = 5; if (low > 12 - n) ring(n); low = low + (n - 12U); }
    else { int n; n = 9; if (low > 12 - n) bell(n, 1); low = low + (n - 12U); }
    return s + t; }
/* one variable */
int k3(int w) { int n; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    n = pile[s]; if (sum > 20 - n) ring(n); sum = sum + (n - 20U);
    return s + t; }
/* signed: an add */
int k4(int w) { int n; int s, t; s = lamp(w); t = lamp(s); s += w; t ^= s; s -= t; t += w;
    n = pile[s]; if (sum > 20 - n) ring(n); sum = sum + (n - 20);
    return s + t; }
/* text k1: 16U */
/* text k2: 12U */
