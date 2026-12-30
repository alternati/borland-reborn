/* opts: -mm -O -Z -p -u- */
/* With -u- the name of a cdecl function is written as it is, and STOP looks like a pascal one: but
   the caller takes off the stack all that it pushed, and a pascal function leaves it at most
   what stands for the dots of (int, ...) (cgcall.c:343-355). Of no program. */
/* text f1: cdecl STOP(int) */
/* text f1: STOP(a1) */
extern void far cdecl STOP(int); extern int far cdecl PAIR(int, int); extern void far say(int, int); extern int cur;
void f1(int a) { say(27, a); STOP(a); }
void f2(void) { say(1, 2); STOP(0); }
int f3(int a) { return PAIR(a, 3) + cur; }
void f4(int a) { if (a) STOP(a); say(a, 1); cur = PAIR(1, 2); }
extern int far cdecl NONE(void);
void f5(int a) { if (NONE()) STOP(a); say(a, 1); }
int f6(void) { return NONE() + cur; }
