/* opts: -ms -G -O */
/* As init2.c, ++x in the value of a declaration with x in a register: inc si; mov bx,si; mov al,[bx].
   In a statement the step goes in front (constfld.c:91-132), and then it is mov al,[si]. The even
   ones are statements. Of no program. */
/* text p1: char c = *(++p); */
/* text p5: long v1 = text[++i]; */
extern char text[]; extern int row[]; extern int ask(void); extern void show(int); extern void tell(long);
char text[9]; int row[9];
void p1(char *p) { while (ask()) { char c = *++p; show(c); if (c == 5) show(1); } }
void p2(char *p) { char c; while (ask()) { c = *++p; show(c); if (c == 5) show(1); } }
void p3(int *p) { int c = *++p; show(c); show(c); show(*p); }
void p4(int *p) { int c; c = *++p; show(c); show(c); show(*p); }
void p5(int n) { while (n < 9) { long l = text[++n]; tell(l); if (l == 5) show(n); } }
void p6(int n) { long l; while (n < 9) { l = text[++n]; tell(l); if (l == 5) show(n); } }
void p7(int n) { while (ask()) { int k = text[++n] + text[n]; show(k); show(k); } }
void p8(int n) { while (ask()) show(text[++n]); show(n); }
