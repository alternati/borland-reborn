/* target: seg002_RH0349 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* 1.01: Turbo C 2.01 -r-, code unchanged (Turbo C++ 1.01 does not give these bytes) */
/* Role: far-memory heap: takes a free handle item from the first heap page with room,
   adding a page when needed. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: handle items.  A block allocated through HEAP_ALLOC_HANDLE
   (HPALLOCH.C) has no handle word of its own owner; instead the heap gives
   it a 4-byte item, and the item's first word becomes the block's handle
   (the node's output pointer points at it, and the node gets flag 4000h).
   Items live in pages: bank-0 blocks fixed at the low end, made by
   RH_NEWPAGE (HPNEWPG.C) and chained from ACTIVE_HEAP.page_segment through
   each page's first word.  A page header (struct HeapPage) holds the next
   page's segment, the page's own segment, the count of items in use and the
   offset of the first free item; free items are chained through their first
   word.  HEAP_ALLOC_ITEM here takes an item from the first page that has
   one (adding a page when none has), HEAP_FREE_ITEM (HPPUTITM.C) gives it
   back.  Returns a far pointer to the item, or 0.  Runs with DS = bank 0. */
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
struct HeapPage {
    unsigned int next_segment,self_segment,count,free_offset;
};
struct HeapItem {
    unsigned int next_offset;
};
union HeapAddress {
    struct HeapPage far *page;
    struct HeapItem far *item;
    struct { unsigned int offset,segment; } words;
};
extern unsigned int near pascal RH_NEWPAGE(void);
static struct HeapItem far *near pascal HEAP_ALLOC_ITEM(void)   /* Takes a free handle item from the first page with room, adding a page when needed; returns it, or 0. */
{
    union HeapAddress page,item;
    page.words.offset=0;
    for(page.words.segment=ACTIVE_HEAP.page_segment;page.words.segment;
        page.words.segment=page.page->next_segment) {
        if(page.page->free_offset)
            goto available;
    }
    if(!(page.words.segment=RH_NEWPAGE()))
        return 0;
available:
    ++page.page->count;
    item.words.segment=page.words.segment;
    item.words.offset=page.page->free_offset;
    page.page->free_offset=item.item->next_offset;
    item.item->next_offset=0;
    return item.item;
}
