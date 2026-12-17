/* rslen.c: STRING_LENGTH, from tc101/tcc/src/rtl/RSLEN.C: strlen on a far string.
   Carried unchanged from bc20/port/src/rtl/rslen.c: TCC.EXE's code is BCC.EXE's
   (../tcc/map/carry.tsv: same).

   The original scans with REPNE SCASB from a count of FFFFh, so the offset wraps inside the
   string's segment and the result is the number of bytes before the terminator. */
#include "port.h"
#include "protos.h"

u16 STRING_LENGTH(farptr string)
{
    u16 n = 0;
    while (B(fp_add(string, n)) != 0)
        n++;
    return n;
}
