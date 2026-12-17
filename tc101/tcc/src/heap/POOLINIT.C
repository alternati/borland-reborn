/* target: seg002_RH1B1C */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (node in SI; mov si,ax; mov ax,si) */
/* Role: far-memory heap: POOL_INIT allocates a pool's bank-0 block and keeps its segment in
   the pool's handle word. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: far entry that allocates a bank-0 block of request bytes for a
   pool whose handle word is *output (for example &MALLOC_POOL_SEG): the
   block's segment is written there and kept up to date by the heap when the
   block moves.  It does not fill in a pool record's
   capacity, used or free-list words; POOLS.C does that.  It first makes sure
   there are spare descriptors.  When there is no room the status hook is
   called with (1, 100h) and the allocation retried if it frees memory;
   otherwise HEAP_STATUS is set to 1000h, the hook called with (1, 1000h) and
   1000h returned.  Returns 0 on success. */
/* seg002:1739, 0x78 bytes. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHOUT.H"
#include "RHHOOK.H"
#include "DATA.H"
extern unsigned int far HEAP_PROGRAM_DS;
/* A byte of the program's data, named here only for its segment (DGROUP). */
extern unsigned char far SWAP_GROW_FILE_ALLOWED;
extern unsigned int near pascal RH_PREPARE_DESCRIPTORS(void);
extern HeapNode near * near pascal HEAP_ALLOC_NODE(unsigned int request);
extern unsigned int near pascal RH_UPDATE_NODE_ADDRESS(HeapNode near *node,
    unsigned char mode);
/* Allocates a bank-0 block of request bytes whose segment the heap keeps in *output; returns 0, or 1000h. */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and both
   exits leave the result in AX for it */
static unsigned int far pascal POOL_INIT(unsigned int far *output,
    unsigned int request)
{
    HeapNode near *node;
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    if(RH_PREPARE_DESCRIPTORS())
        goto failed;
retry:
    HEAP_STATUS=0;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    if((node=HEAP_ALLOC_NODE(request))) {
        ((struct HeapOutputNodeView near *)node)->output=output;
        RH_UPDATE_NODE_ADDRESS(node,1);
        _AX=0;
        goto done;
    }
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    HEAP_HOOK_CALLSITE(1,HEAP_SHORT);
    if(HEAP_STATUS==0)
        goto retry;
failed:
    asm mov ax,DGROUP
    asm mov ds,ax
    HEAP_STATUS=HEAP_NO_ROOM;
    HEAP_HOOK_CALLSITE(1,HEAP_NO_ROOM);
    _AX=0x1000;
done:
    asm pop ds
    return _AX;
}
