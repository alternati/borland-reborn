/* rscat.c: STRING_APPEND, from tc101/tcc/src/rtl/RSCAT.C (resident, seg043): strcat on far
   strings.  STRING_APPEND_N (strncat) is left out: nothing in TCC calls it.

   Carried from bc20/port/src/rtl/rscat.c, TCC.EXE's code being BCC.EXE's (tools/carrylist.py):
   STRING_APPEND (the source the same); the file's other functions are not translated yet. */
#include "port.h"
#include "protos.h"

farptr STRING_APPEND(farptr destination, farptr source)
{
    RTL_MEMMOVE(fp_add(destination, STRING_LENGTH(destination)), source,
                STRING_LENGTH(source) + 1);
    return destination;
}
