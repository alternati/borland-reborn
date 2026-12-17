/* rmset.c: RTL_MEMSET, from tc101/tcc/src/rtl/RMSET.C (resident, seg039): memset on a far
   pointer, returning it.

   Carried from bc20/port/src/rtl/rmset.c, TCC.EXE's code being BCC.EXE's (tools/carrylist.py):
   RTL_MEMSET (the source the same). */
#include "port.h"
#include "protos.h"

farptr RTL_MEMSET(farptr destination, i16 c, u16 count)
{
    for (u16 i = 0; i < count; i++)
        B(fp_add(destination, i)) = (u8)c;
    return destination;
}
