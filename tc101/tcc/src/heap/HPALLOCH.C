/* target: seg002_RH1B9A */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -B -a */
/* 1.01: Turbo C 2.01 -B without -r- (sub sp,4 for the far item, node in SI; mov si,ax; mov ax,si) */
/* Role: far-memory heap: the far allocation entry: allocates a node and a handle item
   pointing at it. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: HEAP_ALLOC_HANDLE, the far allocation entry for blocks that get
   a heap-owned handle (see HPGETITM.C for handle items).  It makes sure
   there are spare descriptors, takes a handle item, allocates a bank-0 node
   of request bytes (HEAP_ALLOC_NODE), points the node's output at the item,
   writes the block's segment into it and flags the node 4000h.  It returns
   the item's far address, which the caller keeps (for example OBJSEGS.C's
   object segment buffers).  When there is no room the status hook is
   called with (1, 100h); if it frees memory (HEAP_STATUS back to 0) the
   allocation is retried, else the item is given back, HEAP_STATUS is set to
   1000h, the hook is called with (1, 1000h) and 0 is returned. */
/* Complete181-byte reconstruction for resident0094:1B9A..1C4F.
   Both genuine CS-to-DS loads remain explicit hardware interop. The hook
   declaration describes its physical caller protocol, not a universal
   ordinary-returning ABI of the installed CDECL/nonlocal handler. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHOUT.H"
#include "RHHOOK.H"
#include "DATA.H"
extern unsigned int far HEAP_PROGRAM_DS;
extern unsigned char far SWAP_GROW_FILE_ALLOWED;
struct HeapItem;
extern struct HeapItem far * near pascal HEAP_ALLOC_ITEM(void);
extern void near pascal HEAP_FREE_ITEM(struct HeapItem far *item);
extern unsigned int near pascal RH_PREPARE_DESCRIPTORS(void);
extern HeapNode near * near pascal HEAP_ALLOC_NODE(unsigned int request);
extern unsigned int near pascal RH_UPDATE_NODE_ADDRESS(HeapNode near *node,
    unsigned char mode);
/* Allocates a bank-0 block of request bytes with a heap-owned handle item; returns the item, or 0. */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and both
   exits leave the far result in DX:AX for it.  1.01 has no clean-up of the handle item
   when the retry gives up: a nonzero HEAP_STATUS jumps straight to failed (jne 1828) */
static unsigned int far * far pascal HEAP_ALLOC_HANDLE(unsigned int request)
{
    HeapNode near *node;
    struct HeapItem far *item;
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    if(RH_PREPARE_DESCRIPTORS())
        goto failed;
    HEAP_STATUS=0;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    item=HEAP_ALLOC_ITEM();
    asm or ax,dx        /* 1.01: or ax,dx on the returned pointer */
    asm je failed
retry:
    if((node=HEAP_ALLOC_NODE(request))) {
        ((struct HeapOutputNodeView near *)node)->output=(unsigned int far *)item;
        RH_UPDATE_NODE_ADDRESS(node,1);
        node->flags|=HNF_ITEM;
        _DX=FP_SEG(item);
        _AX=FP_OFF(item);
        goto done;
    }
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    HEAP_HOOK_CALLSITE(1,HEAP_SHORT);
    if(HEAP_STATUS==0) {
        _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
        goto retry;
    }
failed:
    asm mov ax,DGROUP
    asm mov ds,ax
    HEAP_STATUS=HEAP_NO_ROOM;
    HEAP_HOOK_CALLSITE(1,HEAP_NO_ROOM);
    _DX=0;
    _AX=_DX;
done:
    asm pop ds
}
