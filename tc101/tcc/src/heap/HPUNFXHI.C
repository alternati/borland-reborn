/* target: seg002_RH07D4 */
/* opts: -mm -G -O -Z -p -B -a */
/* 1.01: Turbo C++ 1.01 -B without -r-, code unchanged: no asm, but TASM's SMART mode gives the short and word [si+0Ah],imm8 (83 /4) that the direct compile writes long (81 /4); Turbo C 2.01 -B gives the same bytes */
/* Role: far-memory heap: UNFIX_HIGH_NODE releases a node that was fixed at the high end of
   the heap. Entry points: UNFIX_HIGH_NODE. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: UNFIX_HIGH_NODE, the mirror of UNFIX_LOW_NODE: clears flag 10h;
   when the node is the innermost fixed-high block (it is end), end moves up
   past it and any free or unfixed nodes above, the free ones going on the
   free list; returns 1, else 0. */
#include "RHHEAP.H"
extern void near pascal ADD_FREE_NODE(HeapNode near *node);
unsigned int near pascal UNFIX_HIGH_NODE(HeapNode near *node)   /* Clears a node's fixed-high flag; returns 1 when end moved up past it, else 0. */
{
    node->flags &= ~HNF_FIXED_HIGH;
    if(node==ACTIVE_HEAP.end) {
        while(node!=ACTIVE_HEAP.chain_tail
            && !(node->flags&HNF_FIXED)) {
            if(node->flags&HNF_FREE)
                ADD_FREE_NODE(node);
            node=node->next;
        }
        ACTIVE_HEAP.end=node;
        return 1;
    }
    return 0;
}
