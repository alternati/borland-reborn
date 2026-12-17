/* pools.c: from tc101/tcc/src/heap/POOLS.C (overlay ovr121): growable pools of small records
   in one heap block.  So far only POOL_FREE_ITEM, carried unchanged from
   bc20/port/src/heap/pools.c (TCC.EXE's code is BCC.EXE's, ../tcc/map/carry.tsv).

   A pool is four words, normally a global in DGROUP: [0] the block's segment, [1] its
   capacity in bytes, [2] the bytes used, [3] the head of a list of freed items.  An item is a
   byte offset in the segment; a freed item's first word links to the next. */
#include "port.h"
#include "protos.h"

#define POOL(p, i) W(fp_add((p), 2 * (i)))

/* put item on the pool's free list */
void POOL_FREE_ITEM(farptr pool, u16 item)
{
    W(MK_FP(POOL(pool, 0), item)) = POOL(pool, 3);
    POOL(pool, 3) = item;
}
