/* target: seg002_RH180E */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (push si only, node in SI; TCC 1.01 differs) */
/* Role: far-memory heap: EXTEND_HEAP grows the heap by an amount and returns the new free
   node. Entry points: EXTEND_HEAP. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: EXTEND_HEAP adds amount units at the top of the active bank:
   a new node from the old top, the chain_tail sentinel and the bank size
   (leading_fields[1]) move up.  With no blocks fixed at the high end
   (end == chain_tail) the new space joins the free list and merges with free
   space below it; otherwise it merges outside the movable area.  Returns the
   free node now at the top.  Used by GROW_HEAP_TO and by the swap banks after
   growing their file (HEAP_ALLOC_NODE, SWAP_MAKE_ROOM). */
/* Unbuilt ordinary-C proposal for original resident0094:180E..1893.
   Canonical observed unowned current-DS views; no new storage or layout. */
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
extern HeapNode near * near pascal RNEWNODE(void);
extern void near pascal RHLINK(HeapNode near *after,HeapNode near *node);
extern void near pascal ADD_FREE_NODE(HeapNode near *node);
extern void near pascal RH_COALESCE_FREE(HeapNode near *node);
extern void near pascal RH_MARK_FREE_AND_MERGE(HeapNode near *node);
/* Adds amount units at the top of the active bank; returns the free node now at the top. */
HeapNode near * near pascal EXTEND_HEAP(volatile unsigned int amount)   /* 1.01: amount stays at [bp+4] (TCC.EXE pushes no DI);
    Turbo C 2.01 puts it in DI unless it is volatile */
{
    HeapNode near *node=RNEWNODE();
    node->key=ACTIVE_HEAP.chain_tail->key;
    node->size=amount;
    RHLINK(ACTIVE_HEAP.chain_tail->previous,node);
    ACTIVE_HEAP.leading_fields[1]+=amount;
    ACTIVE_HEAP.chain_tail->key+=amount;
    if(ACTIVE_HEAP.end==ACTIVE_HEAP.chain_tail) {
        ADD_FREE_NODE(node);
        RH_COALESCE_FREE(node);
        node=ACTIVE_HEAP.chain_tail->previous;
        if(node->size>ACTIVE_HEAP.free_cursor->size)
            ACTIVE_HEAP.free_cursor=node;
    } else {
        RH_MARK_FREE_AND_MERGE(node);
        node=ACTIVE_HEAP.chain_tail->previous;
    }
    return node;
}
