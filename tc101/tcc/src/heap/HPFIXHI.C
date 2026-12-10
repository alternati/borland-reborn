/* target: seg002_RH12D3 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (sub sp,2; node in SI, split in DI); needed volatile */
/* Role: far-memory heap: ALLOC_FIXED_HIGH allocates a node fixed at the high end of the
   heap, reclaiming and gathering free space as needed. Entry points: ALLOC_FIXED_HIGH. Map
   of all sources: docs/SOURCE-MAP.md. */
/* Overview: ALLOC_FIXED_HIGH, the counterpart of ALLOC_FIXED_LOW at the high
   end of bank 0 (fixed-high blocks lie from end to chain_tail).  A free hole
   among them is used first; otherwise free space is gathered at the top of
   the movable area, the used part is swapped above the leftover (RHSWAP) so
   it sits at the very top, and end moves down to it.  The caller sets flag
   10h.  Used by ALLOC_BANK0_NODE.  Returns the node, or 0. */
/* Complete zero-build proposal for original resident0094:12D3..1399.
   Caller-selected heap DS; observed views, not owned storage or full sizes. */
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code); the
   declarations below are this file's own (from RHHEAP.H and DATA.H), since a Turbo C
   2.01 source keeps CR LF and cannot include the shared LF headers. */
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
/* Observed word at +14h beyond the common 20-byte node prefix: the node's
   handle in another bank (HPRELND, RHAPI). */
struct HeapReleaseNode { HeapNode prefix; unsigned int bank_handle; };
extern unsigned int near pascal RH_ROUND_REQUEST(unsigned int request);
extern unsigned int near pascal RH_AVAILABLE_SPACE(void);
extern unsigned int near pascal RECLAIM_FOR_SPACE(unsigned int needed,
    HeapNode near *first,HeapNode near *restart,HeapNode near *stop);
extern HeapNode near * near pascal GATHER_FREE_AT_HIGH_END(unsigned int needed,
    HeapNode near *stop,HeapNode near *start);
extern HeapNode near * near pascal RHSLICE(HeapNode near *node,
    unsigned int size,unsigned char mode);
extern void near pascal RHSWAP(HeapNode near *node);
extern void near pascal RHSETCUR(HeapNode near *node);
/* Allocates a node fixed at the high end of bank 0; returns it, or 0. */
HeapNode near * near pascal ALLOC_FIXED_HIGH(unsigned int request)
{
    HeapNode near *node=ACTIVE_HEAP.chain_tail;
    /* 1.01: needed stays at [bp-2] in TCC.EXE (split takes DI); Turbo C 2.01 gives DI to
       needed unless it is volatile */
    volatile unsigned int needed=RH_ROUND_REQUEST(request);
    HeapNode near *split;
    while(node!=ACTIVE_HEAP.end) {
        node=node->previous;
        if((node->flags&4) && node->size>=needed) {
            RHSLICE(node,needed,0x18);
            goto allocated;
        }
    }
    if(RH_AVAILABLE_SPACE()<needed &&
       RECLAIM_FOR_SPACE(needed,ACTIVE_HEAP.head,ACTIVE_HEAP.head,ACTIVE_HEAP.end))
        return 0;
    if((node=GATHER_FREE_AT_HIGH_END(needed,ACTIVE_HEAP.head,ACTIVE_HEAP.end))) {
        split=RHSLICE(node,needed,0);
        if(split!=node) {
            RHSWAP(node);
            if(ACTIVE_HEAP.head==node)
                ACTIVE_HEAP.head=split;
        }
        ACTIVE_HEAP.end=node;
allocated:
        node->request_size=request;
        RHSETCUR(node);
    }
    return node;
}
