/* ownertag.c: from tc101/tcc/src/heap/OWNERTAG.C and HPDEFTAG.C (resident, seg002):
   the owner tag the far heap
   gives new blocks (HEAP_DEFAULT_OWNER_TAG; see the heap's FREE_TAG_NODES, which frees
   every block of a tag).  Callers set a tag from ALLOCATE_OWNER_TAG before building pools
   and put the old one back afterwards.

   Carried from bc20/port/src/heap/ownertag.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): GET_DEFAULT_OWNER_TAG, SET_DEFAULT_OWNER_TAG
   (the source the same); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "protos.h"

void SET_DEFAULT_OWNER_TAG(u8 value)
{
    HEAP_DEFAULT_OWNER_TAG = value;
}

u8 GET_DEFAULT_OWNER_TAG(void)
{
    return HEAP_DEFAULT_OWNER_TAG;
}
