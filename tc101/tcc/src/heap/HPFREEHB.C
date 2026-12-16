/* target: seg002_RH1C4F */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* 1.01: Turbo C 2.01 -r- (sub sp,4; node_offset [bp-4], bank [bp-2]) */
/* Role: far-memory heap: frees a handle's block (FREE_HANDLE_BLOCK). Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: far entry that frees the block behind a handle word: the handle
   item is given back (flag 4000h) or the word cleared, and the node released
   through its bank's release hook (hook_24, seen here through the
   HEAP_ENTRY_BANK view).  Returns 0, or 1002h for a bad handle, which also
   goes to the status hook.  Callers free whole pools this way (OOMHAND.C,
   CONFIG.C, RFILEIO.C). */
/* Unbuilt complete proposal for resident0094:1C4F..1CBF (112 bytes).
   Hook declaration is the limited physical CALLER protocol view, not a
   compatible ordinary-returning declaration of the installed CDECL body. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHENTRY.H"
#include "RHHOOK.H"
#include "DATA.H"
extern unsigned int HEAP_STATUS;
extern unsigned int near pascal BCC_POOL_RESOLVE_WORD(unsigned int handle,
    unsigned int far *node_offset);
struct HeapItem;
extern void near pascal HEAP_FREE_ITEM(struct HeapItem far *item);
/* Frees the block behind a handle word; returns 0, or 1002h for a bad handle. */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and the
   result is left in AX for it */
static unsigned int far pascal FREE_HANDLE_BLOCK(unsigned int far *handle)
{
    unsigned int node_offset;
    int bank;
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    bank=(int)BCC_POOL_RESOLVE_WORD(*handle,
                                     (unsigned int far *)&node_offset);
    if(bank<6) {
        _DS=HEAP_DESCRIPTOR_SEGMENTS[bank];
        if(((HeapNode near *)node_offset)->flags&0x4000)
            HEAP_FREE_ITEM((struct HeapItem far *)handle);
        else
            *handle=0;
        HEAP_ENTRY_BANK->release24((HeapNode near *)node_offset);
        _AX=0;
    } else {
        HEAP_STATUS=HEAP_INVALID;
        HEAP_HOOK_CALLSITE(1,HEAP_INVALID);
        _AX=0x1002;
    }
    asm pop ds
    return _AX;
}
