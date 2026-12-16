/* target: seg002_RH1AE0 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* 1.01: Turbo C 2.01 (sub sp,2 with -r-; the _loadds of bc20 is asm here) */
/* Role: far-memory heap: GROW_HEAP_TO grows the heap up to a requested top, used after TASM
   or TLINK has run. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: far entry that grows bank 0 back up after it was shrunk with
   SHRINK_HEAP_TO, probably around running TASM or TLINK: the top is
   raised to the paragraph request, or to HEAP_SAVED_TOP_KEY (the top saved
   by SHRINK_HEAP_TO) when request is 0, by adding free space with
   EXTEND_HEAP.  The DOS memory block itself is probably resized by the
   caller. */
/* Unbuilt complete proposal for resident0094:1AE0..1B1C (60 bytes).
   Scoped void result follows the actual EXECMEM return chain to an AX kill.
   Program WORD default is read before selecting current heap bank DS. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHHEAP.H"
#include "DATA.H"
extern HeapNode near * near pascal EXTEND_HEAP(unsigned int amount);
/* Grows bank 0 back up to paragraph request (or the top saved by SHRINK_HEAP_TO when 0). */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm */
static void far pascal GROW_HEAP_TO(unsigned int request)
{
    unsigned int limit;
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    limit=request;
    if(!limit)
        limit=HEAP_SAVED_TOP_KEY;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    if(ACTIVE_HEAP.chain_tail->key<limit)
        EXTEND_HEAP((_AX=limit)-(_DX=ACTIVE_HEAP.chain_tail->key));     /* 1.01: mov ax,[bp-2];
            mov dx,[bx]; sub ax,dx */
    asm pop ds
}
