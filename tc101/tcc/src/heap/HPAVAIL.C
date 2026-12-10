/* target: seg002_RH0D8E */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* 1.01: Turbo C 2.01 with -r- (sub sp,2; difference at [bp-2]) */
/* Role: far-memory heap: RH_AVAILABLE_SPACE returns the free space in the active heap,
   probably less a reserve kept for overlay code nodes. Entry points: RH_AVAILABLE_SPACE.
   Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: RH_AVAILABLE_SPACE returns the free space of the active bank in
   units, as the allocators and RECLAIM_FOR_SPACE judge it.  overlay_size is the
   total size of nodes flagged 400h (probably overlay code) and overlay_reserve the
   reserve kept for them (C31_SET_MEMORY_LIMIT).  While they use less than the
   reserve, the shortfall is held back from other allocations and bank_flags &
   40h is set; an allocation for a 400h node (bank_flags & 1, set by
   ALLOC_BANK0_NODE) may use it all. */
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
unsigned int near pascal RH_AVAILABLE_SPACE(void)   /* Returns the active bank's free space in units, less any reserve held back for 400h nodes. */
{
    int difference=ACTIVE_HEAP.overlay_size-ACTIVE_HEAP.overlay_reserve;
    if(difference<0) {
        /* 1.01: |= and &= (or byte [5],40h; and byte [5],0BFh), and a reserve-held
           bank falls through to the common return (test byte [5],1; jne) */
        ACTIVE_HEAP.bank_flags|=0x40;
        if(!(ACTIVE_HEAP.bank_flags&1))
            return ACTIVE_HEAP.free_size+difference;
    } else
        ACTIVE_HEAP.bank_flags&=~0x40;
    return ACTIVE_HEAP.free_size;
}
