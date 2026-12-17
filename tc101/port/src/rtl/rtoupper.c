/* rtoupper.c: RTL_TOUPPER, from tc101/tcc/src/rtl/RTOUPPER.C (resident, seg034): toupper
   through the ctype table.

   Carried from bc20/port/src/rtl/rtoupper.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): RTL_TOUPPER (the source the same). */
#include "port.h"
#include "data.h"
#include "protos.h"

u16 RTL_TOUPPER(i16 value)
{
    u8 c = (u8)value;
    if (CTYPE(c) & 8)
        return (u16)(c - 32);
    return c;
}
