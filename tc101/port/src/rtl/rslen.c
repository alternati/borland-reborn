/* rslen.c: STRING_LENGTH, from tc101/tcc/src/rtl/RSLEN.C (resident, seg033): strlen on a far
   string.

   The original scans with REPNE SCASB from a count of FFFFh, so the offset wraps inside the
   string's segment and the result is the number of bytes before the terminator.

   Carried from bc20/port/src/rtl/rslen.c, TCC.EXE's code being BCC.EXE's (tools/carrylist.py):
   STRING_LENGTH (the source the same). */
#include "port.h"
#include "protos.h"

u16 STRING_LENGTH(farptr string)
{
    u16 n = 0;
    while (B(fp_add(string, n)) != 0)
        n++;
    return n;
}
