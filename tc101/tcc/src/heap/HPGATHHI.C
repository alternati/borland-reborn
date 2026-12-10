/* target: seg002_RH0F0A */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -B -a */
/* 1.01: Turbo C 2.01 -B without -r- (jmp short; nop at 0D87 from TASM, as in HPGATHLO.C);
   space and key volatile to keep them on the stack */
/* Role: far-memory heap: GATHER_FREE_AT_HIGH_END moves nodes to collect a free block of the
   needed size at the high end of the heap. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: compaction toward the low end (see HEAPMAIN.C's overview for
   nodes and the movable area).  Starting at start and walking back toward
   stop, it adds up free space until needed units are found (or stop is
   reached).  Then, from that point up to start, it slides every used block
   down over the gaps (move_node_2c, which rewrites its handle), deletes the
   free nodes, and makes one free node of the total just below start, which
   also becomes current and free_cursor.  head is stepped back and forward
   around the change, probably so it stays valid if the node it named is
   deleted.  Returns the free node when it is big enough, else 0 (the
   compaction is done anyway).  The callers pass (needed, head, end) to
   compact the whole movable area. */
/* Unbuilt ordinary-C caller proposal; foreign move callbacks may rebase DS. */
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
extern void near pascal RHUNLINK(HeapNode near *node);
struct PoolNode;
extern void near pascal UNLINK_HEAP_NODE(struct PoolNode near *node);
extern HeapNode near * near pascal RNEWNODE(void);
extern void near pascal RHLINK(HeapNode near *after,HeapNode near *node);
extern void near pascal ADD_FREE_NODE(HeapNode near *node);
static HeapNode near * near pascal GATHER_FREE_AT_HIGH_END(unsigned int needed,   /* Slides used blocks down to collect free space into one node below start; returns it when needed units were found, else 0. */
    HeapNode near *stop,HeapNode near *start)
{
    HeapNode near *cursor=start;
    volatile unsigned int space=0;
    while(cursor!=stop && space<needed) {
        cursor=cursor->previous;
        if(cursor->flags&4)
            space+=cursor->size;
    }
    if(space) {
        /* 1.01: space and key stay at [bp-2] and [bp-4] in TCC.EXE (next takes DI); Turbo C
           2.01 gives DI to one of them unless both are volatile */
        volatile unsigned int key=cursor->key;
        HeapNode near *next=cursor;
        ACTIVE_HEAP.head=ACTIVE_HEAP.head->previous;
        while(cursor!=start) {
            if(cursor->flags&4) {
                next=cursor->next;
                RHUNLINK(cursor);
                UNLINK_HEAP_NODE((struct PoolNode near *)cursor);
                cursor=next;
            } else {
                if(cursor->key!=key)
                    ACTIVE_HEAP.move_node_2c(cursor,key);
                key+=cursor->size;
                cursor=cursor->next;
            }
        }
        RHLINK(cursor->previous,RNEWNODE());
        cursor=cursor->previous;
        cursor->size=space;
        cursor->key=key;
        ADD_FREE_NODE(cursor);
        ACTIVE_HEAP.current=cursor;
        ACTIVE_HEAP.free_cursor=cursor;
        ACTIVE_HEAP.head=ACTIVE_HEAP.head->next;
    }
    if(space<needed)
        return 0;
    return cursor;
}
