/* target: seg002_RH1A2F */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (sub sp,2, node in SI; the _loadds of bc20 is asm here) */
/* Role: far-memory heap: shrinks the heap to a given size (SHRINK_HEAP_TO). Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: far entry that lowers the top of bank 0 by up to limit
   paragraphs, probably before TASM or TLINK is run (no C caller names it),
   so that DOS memory can be given back; GROW_HEAP_TO undoes it.  The
   current top is saved in HEAP_SAVED_TOP_KEY (a program-DS word, written
   through ES).  Only when no block is fixed at the high end: blocks are
   reclaimed if needed, free space
   is gathered at the top, and the top free node is cut down (at least one
   paragraph is kept).  Returns the new top paragraph. */
/* Unbuilt complete proposal for resident0094:1A2F..1AE0, 177 bytes.
   Real program/bank DS and program ES domains; no source-state fabrication. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHHEAP.H"
#include "DATA.H"
/* Unowned program-DGROUP WORD at06C4. Only its linked offset is used
   while selected-bank DS is active; the actual store uses selected ES. */
extern unsigned int near pascal RH_AVAILABLE_SPACE(void);
extern unsigned int near pascal RECLAIM_FOR_SPACE(unsigned int needed,
    HeapNode near *first,HeapNode near *restart,HeapNode near *stop);
extern HeapNode near * near pascal GATHER_FREE_AT_HIGH_END(unsigned int needed,
    HeapNode near *stop,HeapNode near *start);
/* Lowers the top of bank 0 by up to limit paragraphs; returns the new top paragraph. */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and the
   result is left in AX for it */
static unsigned int far pascal SHRINK_HEAP_TO(unsigned int limit)
{
    HeapNode near *node;
    volatile unsigned int amount;     /* 1.01: on the stack, see HPFIXLO.C */
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    amount=limit;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    _ES=ACTIVE_HEAP.program_segment;
    _AX=ACTIVE_HEAP.chain_tail->key;
    asm mov es:[offset DGROUP:HEAP_SAVED_TOP_KEY],ax
    if(ACTIVE_HEAP.end==ACTIVE_HEAP.chain_tail) {
        if(RH_AVAILABLE_SPACE()<amount &&
           RECLAIM_FOR_SPACE(amount,ACTIVE_HEAP.current,ACTIVE_HEAP.head,ACTIVE_HEAP.end))
            amount=RH_AVAILABLE_SPACE();
        GATHER_FREE_AT_HIGH_END(amount,ACTIVE_HEAP.head,ACTIVE_HEAP.end);
        node=ACTIVE_HEAP.chain_tail->previous;
        if(node->flags&HNF_FREE) {
            if(node->size<=amount)
                amount=node->size-1;
            ACTIVE_HEAP.free_size-=amount;
            node->size-=amount;
            ACTIVE_HEAP.chain_tail->key=
                node->key+node->size;
            ACTIVE_HEAP.leading_fields[1]=
                ACTIVE_HEAP.chain_tail->key-
                ACTIVE_HEAP.leading_fields[0];
        }
    }
    _AX=ACTIVE_HEAP.leading_fields[0]+ACTIVE_HEAP.leading_fields[1];
    asm pop ds
    return _AX;
}
