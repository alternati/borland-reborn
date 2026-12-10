/* target: seg002_RG2A2 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -B -a */
/* 1.01: Turbo C 2.01 -B: push si/push di around inline asm, locals in reverse order */
/* Role: far-memory heap: RH_NEWPAGE allocates a heap node of the active heap's page size.
   Entry points: RH_NEWPAGE. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: makes a new page of handle items (see HPGETITM.C for items and
   pages) and puts it at the front of the page chain
   (ACTIVE_HEAP.page_segment).  The page is a bank-0 block fixed at the low
   end and locked (8008h), so items never move and a far pointer to an item
   stays valid.  The page's own segment word (+2) is its handle word, so the
   heap's segment updates land in the page itself.  Called by INIT_MAIN_HEAP
   for the first page and by HEAP_ALLOC_ITEM when all pages are full. */
/* CODE_2:02B1..0349, RH_NEWPAGE: allocate a heap node of ACTIVE_HEAP.page_size
   bytes and format it as a page of 4-byte items (HEAP_ALLOC_ITEM hands them out).
   The page header gets the node's segment at +2, and the node's output
   pointer is aimed there.  The items are 4 bytes from +0Ah; each item's
   first word links to the next item, and the last link is 0.  Returns the
   page segment, or 0.

   Compiled through TASM (-B): "jmp short; nop" at 02C8.  The item loop is
   inline asm (stosw with lea), not BCC output.
   Documented exception (pseudo-register read): return _ES at 033E, the page
   segment the asm loop leaves in ES. */
#include <dos.h>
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
/* Unowned allocated-descriptor facet: actual LES in2E80 reads
   a FAR pointer to a WORD from node+0E. No storage/full-node-size claim. */
struct HeapOutputNodeView {
    unsigned char preceding_observed_fields[0x0e];
    unsigned int far *output;
};
/* Existing program-status WORD; RHHOOK.H declares the caller view. */
extern unsigned int HEAP_STATUS;
struct HeapPage { unsigned int next_segment,self_segment,count,free_offset; };
union HeapAddress {
    struct HeapPage far *page;
    struct { unsigned int offset,segment; } words;
};
extern HeapNode near * near pascal ALLOC_FIXED_LOW(unsigned int request);
extern unsigned int near pascal RH_UPDATE_NODE_ADDRESS(HeapNode near *node,
    unsigned char mode);
/* Makes a new locked page of handle items at the front of the page chain; returns its segment, or 0. */
unsigned int near pascal RH_NEWPAGE(void)
{
    HeapNode near *node;
    union HeapAddress page;
    node=ALLOC_FIXED_LOW(ACTIVE_HEAP.page_size);
    if(node) {
        node->flags|=0x8008;
        page.words.segment=node->key;
        node->owner_tag=0;
        page.words.offset=0;
        page.page->self_segment=page.words.segment;
        ((struct HeapOutputNodeView near *)node)->output=&page.page->self_segment;
        RH_UPDATE_NODE_ADDRESS(node,0);
        page.page->count=0;
        page.page->next_segment=ACTIVE_HEAP.page_segment;
        ACTIVE_HEAP.page_segment=page.words.segment;
        page.page->free_offset=10;
        /* Chain the items, 4 bytes each from offset 0Ah.  Each round stores
           a 0 (the word at 8 the first time, then the previous item's second
           word) and then, as the first word of the item at DI, the offset of
           the next item (lea ax,[di+4]).  The loop stops at page_size and the
           last link is set to 0. */
        asm push di;
        asm les di,page;
        asm mov dx,word ptr DGROUP:ACTIVE_HEAP.page_size;
        _DI+=8;     /* 1.01: C (mov ax,di; add ax,8; mov di,ax), not asm */
        asm cld;
    link:
        asm xor ax,ax;
        asm stosw;
        asm lea ax,[di+4];
        asm stosw;
        asm cmp di,dx;
        asm jb link;
        asm mov word ptr es:[di-2],0;
        asm pop di;
        return _ES;
    }
    return 0;
}
