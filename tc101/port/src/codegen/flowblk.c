/* flowblk.c: from tc101/tcc/src/codegen/FLOWBLK.C (overlay ovr143): the flow graph the back
   end works on.  So far only the two comparison tables' lookups, carried unchanged from
   bc20/port/src/codegen/flowblk.c (TCC.EXE's code is BCC.EXE's, ../tcc/map/carry.tsv); the
   tables are at TCC's offsets (globals.h, from ../tcc/src/include/DATA.H). */
#include "port.h"
#include "data.h"
#include "protos.h"

/* the comparison operator with the opposite result (== for !=) */
u16 INVERT_COMPARE_OP(u16 index)
{
    return INVERT_COMPARE_TABLE_AT(index);
}

/* the comparison operator for swapped operands (> for <) */
u16 MIRROR_COMPARE_OP(u16 index)
{
    return MIRROR_COMPARE_TABLE_AT(index);
}
