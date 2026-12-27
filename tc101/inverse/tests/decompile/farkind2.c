/* opts: -mh -Y -G -O -Z */
/* Under -Y the offset of a far function has a fixup of its own kind, and that of a variable or of
   a near function has not (omfwrite.c:491-496). The same in huge. Invented, of no program. */
extern void far go(void); extern void near step(void);
extern char far area[]; extern char near spot[];
extern void show(void far *); extern void clear(void far *, int, int);
void mine(void) { }
void near mine2(void) { }
/* text fun1: extern int go(); */
void fun1(void) { show(go); }
/* text fun2: extern void near step(void); */
void fun2(void) { show(step); step(); }
/* text fun3: extern int mine(); */
void fun3(void) { show(mine); }
/* text fun4: extern int near mine2(); */
void fun4(void) { show(mine2); }
/* text var1: area[]; */
void var1(void) { show(area); }
/* text var2: area[]; */
void var2(void) { clear(area, 0, 68); }
void var3(void) { show(spot); }
int var4(void) { show(area); return area[2]; }
void (*tab[1])(void) = { go };
