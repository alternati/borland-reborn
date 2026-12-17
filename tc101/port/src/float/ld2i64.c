/* ld2i64.c: from tc101/tcc/src/float/LD2I64.ASM (resident, seg009): (Borland run-time library,
   hand-written assembly): the long double at source truncated toward zero to a 64-bit signed
   integer at target.  A magnitude below 1 gives 0; an exponent too large for 63 bits gives
   8000000000000000h (without the sign applied).

   Carried from bc20/port/src/float/ld2i64.c (TASM in the original): RTL_LDOUBLE_TO_INT64,
   which the carried RTL_LDOUBLE_TO_LONG and RTL_LDOUBLE_TO_ULONG call.  ../tcc/map/carry.tsv
   has no row for it, but its TASM source is 2.0's token for token (tools/carrylist.py), so
   its code is too.  No C header declares it, so it has no adapter of its own (as in
   bc20/port): replay checks it inside its callers' calls. */
#include "port.h"
#include "ldouble.h"

void RTL_LDOUBLE_TO_INT64(farptr source, farptr target)
{
    i16 exponent = (i16)((ld_exponent_word(source) & 0x7FFF) - 0x3FFE);
    u64 value;
    if (exponent > 0x3F)
        value = (u64)1 << 63;
    else if (exponent < 0)
        value = 0;
    else {
        value = exponent == 0 ? 0 : ld_mantissa(source) >> (64 - exponent);
        if (B(fp_add(source, 9)) & 0x80)
            value = 0 - value;
    }
    ld_write64(target, value);
}
