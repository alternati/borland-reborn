/* modtest: -ml */
/* The functions 1.01 writes in line: __int__, __abs__, __emit__ and the port functions, with
   constants, variables and expressions as arguments. */
#include <dos.h>
#include <stdlib.h>
#undef abs
#undef inportb
#undef outportb
unsigned __inportw__(int port); void __outportw__(int port, unsigned value);   /* not in DOS.H */
int value; unsigned port; unsigned char byte;
void in_line(int v, int *p)
{
    __int__(0x21); __emit__(0x90, 0xB8, 0x1234); __emit__((char)0x90);
    value = __abs__(v); value = __abs__(*p + 3); value = __abs__(-5);
    byte = __inportb__(0x60); byte = __inportb__(port); value = __inportw__(port + 1); value = __inportw__(0x3F8);
    __outportb__(0x61, 3); __outportb__(port, byte); __outportb__(port + 2, *p);
    __outportw__(0x300, 0x1234); __outportw__(port, value); __outportw__(port, v + *p);
    disable(); enable(); geninterrupt(5);
    _AX = v; _DX = _AX; __int__(0x10); v = _AX;
}
