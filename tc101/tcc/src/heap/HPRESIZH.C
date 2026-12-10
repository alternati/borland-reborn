/* target: seg002_RH1441 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* Role: far-memory heap: RESIZE_HANDLE_BLOCK changes the size of the block behind a handle.
   Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: shrinks the block behind a handle word to request bytes
   (SHRINK_NODE) when that changes its size in units, and moves overlay_size (the
   total of 400h nodes, probably overlay code) by the difference; the
   unsigned difference is negative when shrinking.  SHRINK_NODE assumes the
   new size is smaller, so callers probably only shrink.  Keeps the caller's
   DS. */
/* Complete zero-build hardware-domain bridge proposal, original0094:1441..148F.
   True NEAR RET6: FAR input handle pointer plus WORD request, not a FAR entry. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TOOLCHAIN.md Experiment 4: only it gives these bytes,
   e.g. the locals in reverse order of declaration); the declarations below are this
   file's own (RHHEAP.H's HeapNode and HeapControl, DATA.H's HEAP_DESCRIPTOR_SEGMENTS),
   since a Turbo C 2.01 source keeps CR LF and cannot include the shared LF headers. */
typedef struct HeapNode HeapNode;
struct HeapNode {
    unsigned int key,size;
    HeapNode near *previous,*next;
    unsigned int request_size,flags;    /* +08h: bytes last asked for; +0Ah: flags */
    unsigned char owner_tag,ring_slot;  /* +0Ch: owner tag (HPOWNTAG.C); +0Dh: handle-ring slot */
    HeapNode near *previous_free,*next_free;
    unsigned char callback_index,bank_bits; /* +12h: far-callback table index (0: none);
                                               +13h: bank in bits 0-2, bank holding a copy in bits 3-7 */
};
typedef void (near pascal *HeapHook)(int request);
typedef unsigned int (near pascal *HeapNodeHook)(HeapNode near *node);
typedef unsigned int (near pascal *HeapWordHook)(unsigned int value);
typedef void (near pascal *HeapMoveCallback)(HeapNode near *node,unsigned int new_key);
struct HeapControl {
    unsigned int leading_fields[2];
    unsigned char bank_number,bank_flags;   /* +04h: bank number; +05h flags: 1 allocating for a 400h node;
                                               2 set with 4, no reader; 4 bank 0; 40h overlay reserve short;
                                               80h swap bank */
    unsigned int round_mask,unit_size,program_segment;  /* +06h: unit_size - 1; +08h: bytes per unit
                                                           (keys and sizes count units) */
    HeapNode near *current;
    HeapNode near *chain_head,*chain_tail;  /* +0Eh/+10h: node chain sentinels */
    HeapNode near *free_head,*head,*end;
    unsigned int free_nodes,free_size;
    HeapNode near *free_cursor;
    unsigned int descriptor_base,bank_adjustment;   /* +1Eh: the descriptor table's offset in
                                                       this bank's DS (node index 0) */
    HeapWordHook hook_22;   /* +22h: near pascal one-word hook (RH_HEAP_DISPATCH op 0; no caller seen) */
    HeapNodeHook hook_24;   /* +24h: near pascal hook taking a node (HPFREETG, RHAPI, RH_HEAP_DISPATCH op 1);
                               returns unsigned only because the dispatcher passes AX back, which
                               every caller ignores */
    HeapHook hook_26;   /* +26h: near pascal hook; HPDESC calls it with -1 */
    HeapMoveCallback hook_28;   /* +28h: near pascal (node, key) hook (RH_HEAP_DISPATCH op 2) */
    HeapMoveCallback hook_2a;   /* +2Ah: near pascal (node, key) hook, as move_node_2c */
    HeapMoveCallback move_node_2c,move_node_2e;
    unsigned int page_segment;
    unsigned int page_size;
    unsigned int overlay_size,overlay_reserve,tagged_size;  /* +34h: size of the nodes flagged 400h
                                                               (overlay code); +36h: the part of it
                                                               kept in reserve (C31_SET_MEMORY_LIMIT) */
    HeapNode near *descriptor_block,*descriptor_head;
    unsigned int descriptor_count;
    unsigned int tracked_nodes,tracked_size;
};
extern struct HeapControl ACTIVE_HEAP;
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
extern unsigned int far HEAP_PROGRAM_DS;
extern unsigned int near pascal BCC_POOL_RESOLVE_WORD(unsigned int handle,
    unsigned int far *offset);
extern unsigned int near pascal RH_ROUND_REQUEST(unsigned int request);
extern void near pascal SHRINK_NODE(HeapNode near *node,unsigned int request);
/* Shrinks the block behind a handle word to request bytes and adjusts overlay_size by the change. */
static void near pascal RESIZE_HANDLE_BLOCK(unsigned int far *handle,unsigned int request)
{
    unsigned int node_offset;
    unsigned int difference;
    asm push ds;
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[
        BCC_POOL_RESOLVE_WORD(*handle,(unsigned int far *)&node_offset)];
    difference=RH_ROUND_REQUEST(request)-
        ((HeapNode near *)node_offset)->size;
    if(difference) {
        SHRINK_NODE((HeapNode near *)node_offset,request);
        ACTIVE_HEAP.overlay_size+=difference;
    }
    asm pop ds;
}
