/* target: seg002_RHSETCUR */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* Role: far-memory heap: moves the active bank's roving cursor past the node just
   allocated. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: RHSETCUR moves the active bank's roving cursor
   (ACTIVE_HEAP.current, where reclaim walks start) to the node after the
   one just allocated, or back to head when that node is outside the
   movable area (head to end). */
/* 1.01: compiled by Turbo C 2.01 (TOOLCHAIN.md Experiment 4: only it gives these bytes,
   e.g. the locals in reverse order of declaration) */
#include "RHHEAP.H"
static void near pascal RHSETCUR(HeapNode near *node)   /* Moves the roving cursor to the node after node, or to head when that is outside the movable area. */
{
    ACTIVE_HEAP.current=node->next;
    if (ACTIVE_HEAP.current->key < ACTIVE_HEAP.head->key ||
        ACTIVE_HEAP.current->key >= ACTIVE_HEAP.end->key)
        ACTIVE_HEAP.current=ACTIVE_HEAP.head;
}
