/* tolower.c: TOLOWER, from tc101/tcc/src/rtl/TOLOWER.C (resident, seg034): tolower through
   Turbo C's ctype table.  The argument is taken as an unsigned char, so EOF (-1) becomes 255.

   Carried from bc20/port/src/rtl/tolower.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): TOLOWER (the source the same). */
#include "port.h"
#include "data.h"
#include "protos.h"

u16 TOLOWER(i16 value)
{
    u8 c = (u8)value;
    if (CTYPE(c) & 4)
        return c + 32;
    return c;
}
