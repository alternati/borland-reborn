/* target: seg002_RH0845 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (sub sp,2; node in SI); result volatile to keep it at [bp-2] */
/* Role: far-memory heap: RH_RELEASE_DESCRIPTOR frees a node: drops its bank copy and ring
   entry, unfixes it, and returns it to the free list. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: RH_RELEASE_DESCRIPTOR frees a used block in the active bank; it
   is every bank's default release hook (hook_24) and is called directly for
   handle pages.  Despite the name it frees the block, not just the
   descriptor.  It takes the node out of the tracked totals (bank 0), releases
   the copy kept in another bank (flag 2000h), clears its ring slot, releases
   a fixed-low or fixed-high fix, then puts the space on the free list and
   merges it when it lies in the movable area, or merges it outside the list
   when it lies in a fixed region.  Returns 0. */
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHHEAP.H"
extern unsigned int near cdecl RH_HEAP_DISPATCH(unsigned int bank,unsigned int operation,...);
extern void near pascal RH_CLEAR_TAG_ENTRY(HeapNode near *node);
extern unsigned int near pascal RH_RELEASE_SPECIAL(HeapNode near *node);
extern void near pascal ADD_FREE_NODE(HeapNode near *node);
extern void near pascal RH_COALESCE_FREE(HeapNode near *node);
extern void near pascal RH_MARK_FREE_AND_MERGE(HeapNode near *node);
static unsigned int near pascal RH_RELEASE_DESCRIPTOR(HeapNode near *node)   /* Frees a used node in the active bank (the default release hook); returns 0. */
{
    /* 1.01: result stays at [bp-2] in TCC.EXE (no DI); Turbo C 2.01 puts it in DI unless
       it is volatile */
    volatile unsigned int result=1;
    if((ACTIVE_HEAP.bank_flags&4) && (node->flags&HNF_RECLAIMS)) {
        --ACTIVE_HEAP.tracked_nodes;
        ACTIVE_HEAP.tracked_size-=node->size;
    }
    if(node->flags&HNF_HAS_COPY)
        RH_HEAP_DISPATCH(node->bank_bits>>3,1,
                         ((struct HeapReleaseNode near *)node)->bank_handle);
    if(node->flags&HNF_IN_RING)
        RH_CLEAR_TAG_ENTRY(node);
    if(node->flags&HNF_FIXED)
        result=RH_RELEASE_SPECIAL(node);
    if(result && node->key>=ACTIVE_HEAP.head->key && node->key<ACTIVE_HEAP.end->key) {
        ADD_FREE_NODE(node);
        RH_COALESCE_FREE(node);
    } else
        RH_MARK_FREE_AND_MERGE(node);
    return 0;
}
