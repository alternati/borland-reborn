/* segnames.c: from tc101/tcc/src/driver/SEGNAMES.C (overlay ovr107): names and set-up that
   depend on the memory model and the -z options, done once per module when the back end
   starts, plus a few small services used later, among them BCC_INTERN_STRING, which copies
   a string into STRING_POOL_SEG.

   Carried from bc20/port/src/driver/segnames.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_INTERN_STRING (1.01's STRING_POOL_SEG a plain word where 2.0's is
   a structure's member); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

#define POOL_TEXT(offset) MK_FP(STRING_POOL_SEG, (offset))

/* copies text into the string pool and returns its offset there */
u16 BCC_INTERN_STRING(farptr text)
{
    u16 offset = POOL_ALLOC(STRING_POOL_SEG_P, STRING_LENGTH(text) + 1);
    STRING_COPY(POOL_TEXT(offset), text);
    return offset;
}
