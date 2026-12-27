/* opts: -mc -G -O */
/* A function that is only a ret: nothing is lifted for it, and the readings of blocks have
   nothing to look at (decompile.Decompiler.blocks). -k- for one function is not found out, so it
   stays NEAR. Of no program. */
/* near: e1 */
extern void h(int);
void e0(int a) { h(a); }
#pragma option -k-
void e1(void) { }
#pragma option -k
void e2(int a) { h(a + 1); }
