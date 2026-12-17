/* regalloc.c: from tc101/tcc/src/codegen/REGALLOC.C (overlay ovr154): the register
   allocator.  So far only its leaf HIGH_BIT_INDEX, carried unchanged from
   bc20/port/src/codegen/regalloc.c (TCC.EXE's code is BCC.EXE's, ../tcc/map/carry.tsv). */
#include "port.h"
#include "protos.h"

/* the number of the highest set bit of value; FFh for 0 */
u8 HIGH_BIT_INDEX(u16 value)
{
    u8 result = 0xFF;
    for (; value != 0; value >>= 1)
        result++;
    return result;
}
