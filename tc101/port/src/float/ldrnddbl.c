/* ldrnddbl.c: from tc101/tcc/src/float/LDRNDDBL.ASM (resident, seg008): (Borland run-time
   library, hand-written assembly): rounds the long double at value to double precision (53
   mantissa bits), to nearest even, in place: the low 11 bits are cleared after adding half a
   unit when the bits below the unit are above half, or exactly half with the unit's bit set.

   The carry of that addition out of bytes 1-2 is lost: the original clears BX with `sub
   BX,BX` between the `add AX,4` and the `adc` chain into bytes 3-7, and the subtraction
   clears the carry flag, so the chain adds nothing, its `jnc` is always taken, and the
   exponent increment and the infinity case after it are never reached.  A mantissa whose
   bits 11-26 are all set (bytes 1-2 FFF8h or more, rounded up) comes out with bytes 0-2
   cleared and bytes 3-9 as they were: cfront's GREATEST, 1.701411834604692293e38, gives
   FFFFFFFFFF000000h with exponent 407Dh in TCC.EXE, not 2^127 (lib/complex/complex/abs.C).

   Carried from bc20/port/src/float/ldrnddbl.c (TASM in the original), TCC.EXE's code being
   BCC.EXE's (tools/carrylist.py): RTL_LDOUBLE_ROUND_TO_DOUBLE (the source the same); the carry
   into bytes 3-7, which bc20/port's C made, taken out (stage 10, found by recording abs.C's calls; FROM-BC20.md). */
#include "port.h"
#include "protos.h"
#include "ldouble.h"

void RTL_LDOUBLE_ROUND_TO_DOUBLE(farptr value)
{
    u16 ax = W(fp_add(value, 1));
    u8 sticky = (u8)((ax & 3) | B(value));
    if (sticky != 0 || (ax & 8))
        ax = (u16)(ax + 4);          /* a carry out is lost (sub BX,BX clears it) */
    B(value) = 0;
    W(fp_add(value, 1)) = ax & 0xFFF8;
}
