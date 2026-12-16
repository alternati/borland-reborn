/* modtest: */
/* #pragma inline after code that is already compiled: the compile starts again, this time
   through the assembler. */
int before(int a) { return a * 2; }
#pragma inline
int after(int a) { asm mov ax,a; asm add ax,1; return _AX; }
