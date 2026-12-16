/* target: seg002_RH2C7B */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* 1.01: Turbo C 2.01 -r- (sub sp,2) */
/* Role: far-memory heap: HANDLE_IN_BANK_5 tells whether a handle's node currently lives in
   bank 5. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: far entry: nonzero when the block behind a handle word is in
   bank 5, that is, discarded or not yet loaded (only its descriptor
   exists). */
/* Complete reconstruction, original0094:2C7B..2CA7/full44. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHHEAP.H"
extern unsigned int near pascal BCC_POOL_RESOLVE_WORD(unsigned int handle,
    unsigned int far *node_offset);
/* Returns nonzero when the block behind a handle word is in bank 5 (discarded). */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and the
   result is left in AX for it */
static unsigned int far pascal HANDLE_IN_BANK_5(unsigned int far *handle)
{
    HeapNode near *node;
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    _AX=BCC_POOL_RESOLVE_WORD(*handle,(unsigned int far *)&node)==5;
    asm pop ds
    return _AX;
}
