/* rstrupr.c: RTL_STRUPR, from tc101/tcc/src/rtl/RSTRUPR.C (resident, seg001): strupr on a far
   string (a null pointer, segment and offset both zero, is left alone).

   Carried from bc20/port/src/rtl/rstrlow.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): RTL_STRUPR (the source the same). */
#include "port.h"
#include "protos.h"

void RTL_STRUPR(farptr text)
{
    if (!text)
        return;
    while (SB(text)) {
        B(text) = (u8)RTL_TOUPPER(SB(text));
        text = fp_add(text, 1);
    }
}
