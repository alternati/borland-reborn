/* ulong2ld.c: from tc101/tcc/src/float/ULONG2LD.ASM (resident, seg009): (Borland run-time
   library, hand-written assembly): an unsigned long to a long double at target, zero-extended
   to 64 bits and converted by RTL_INT64_TO_LDOUBLE.

   Carried from bc20/port/src/float/ulong2ld.c (TASM in the original), TCC.EXE's code being
   BCC.EXE's (tools/carrylist.py): RTL_ULONG_TO_LDOUBLE (the source the same). */
#include "port.h"
#include "protos.h"
#include "ldouble.h"

void RTL_ULONG_TO_LDOUBLE(u32 value, farptr target)
{
    u16 mark = scratch_mark();
    farptr wide = scratch_alloc(8);
    ld_write64(wide, value);
    RTL_INT64_TO_LDOUBLE(wide, target);
    scratch_release(mark);
}
