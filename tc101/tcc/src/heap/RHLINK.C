/* target: seg002_RHLINK */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (register variables), code unchanged */
/* Role: far-memory heap: inserts a node into the active bank's address-ordered node chain.
   Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: RHLINK inserts node into the active bank's address-ordered node
   chain right after `after' (see HEAPMAIN.C's overview).  It does not set
   the node's key or size and does not touch the free list. */
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHHEAP.H"
static void near pascal RHLINK(HeapNode near *after, HeapNode near *node)   /* Inserts node into the address chain right after after. */
{
    node->next=after->next;
    node->previous=after;
    node->next->previous=node;
    after->next=node;
}
