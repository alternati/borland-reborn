/* target: seg002_RH2C48 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* 1.01: Turbo C 2.01 -r- (sub sp,4; node [bp-4], bank [bp-2]) */
/* Role: far-memory heap: HANDLE_BLOCK_SIZE returns the size of the block behind a handle.
   Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: far entry that returns the byte size last asked for (request_size) of
   the block behind a handle word, in whatever bank it is. */
/* Complete reconstruction, original0094:2C48..2C7B/full51.
   Current-bank near view; no owned storage or observed-caller claim. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHHEAP.H"
#include "DATA.H"
extern unsigned int near pascal BCC_POOL_RESOLVE_WORD(unsigned int handle,
    unsigned int far *node_offset);
/* Returns the requested byte size (request_size) of the block behind a handle word. */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and the
   result is left in AX for it */
static unsigned int far pascal HANDLE_BLOCK_SIZE(unsigned int far *handle)
{
    HeapNode near *node;
    unsigned int bank;
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    bank=BCC_POOL_RESOLVE_WORD(*handle,(unsigned int far *)&node);
    _DS=HEAP_DESCRIPTOR_SEGMENTS[bank];
    _AX=node->request_size;
    asm pop ds
    return _AX;
}
