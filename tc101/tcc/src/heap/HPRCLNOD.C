/* target: seg002_RH0DCB */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (register variables), code unchanged */
/* Role: far-memory heap: RH_RECLAIM_NODE decides whether a node can be given up to make
   room, moving it to another bank (flag 20h) or discarding it (flag 40h). Entry points:
   RH_RECLAIM_NODE. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: one step of reclaiming bank-0 space (called by
   RECLAIM_FOR_SPACE in HPRCLSPC.C).  A node flagged 20h is first moved to
   another bank (RH_TRY_FLAG20); failing that, a node flagged 40h is
   discarded (RH_TRY_FLAG40); see HPEVICT.C.  Nodes flagged 400h (probably
   overlay code) are spared while such nodes use less than their reserve
   overlay_reserve (bank_flags & 40h, set by RH_AVAILABLE_SPACE) unless the allocation
   may use the reserve (bank_flags & 1).  Returns 0 when the node was given up,
   else 1002h. */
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
extern unsigned int near pascal RH_TRY_FLAG20(HeapNode near *node);
extern unsigned int near pascal RH_TRY_FLAG40(HeapNode near *node);
unsigned int near pascal RH_RECLAIM_NODE(HeapNode near *node)   /* Tries to give up node by moving it to another bank or discarding it; returns 0 on success, else 1002h. */
{
    if((ACTIVE_HEAP.bank_flags&0x40) && (node->flags&0x400)
       && !(ACTIVE_HEAP.bank_flags&1))
        return 0x1002;
    if((node->flags&0x20) && !RH_TRY_FLAG20(node))
        return 0;
    if((node->flags&0x40) && !RH_TRY_FLAG40(node))
        return 0;
    return 0x1002;
}
