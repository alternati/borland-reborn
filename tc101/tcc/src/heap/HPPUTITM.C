/* target: seg002_RH03B6 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* 1.01: Turbo C 2.01: locals in reverse order, mov ax,bx reusing the les offset */
/* Role: far-memory heap: returns a handle item to its page and frees the page when it
   empties. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: HEAP_FREE_ITEM gives a handle item back to its page (see
   HPGETITM.C for items and pages).  The page is the item's segment.  When
   its count of items in use drops to 0 the page is taken out of the page
   chain and its block released (its segment is resolved to its node, with
   DS = the program's, and RH_RELEASE_DESCRIPTOR frees it); otherwise the
   item is pushed on the page's free-item list.  Called when a block with
   flag 4000h is freed (FREE_HANDLE_BLOCK, CHANGE_HEAP_NODE_MODE,
   FREE_TAG_NODES, RH_TRY_FLAG40) and by HEAP_ALLOC_HANDLE on failure.  It
   switches DS to bank 0 itself and restores the caller's DS. */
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
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
struct HeapPage { unsigned int next_segment,self_segment,count,free_offset; };
struct HeapItem { unsigned int next_offset; };
union HeapAddress {
    struct HeapPage far *page;
    struct HeapItem far *item;
    struct { unsigned int offset,segment; } words;
};
extern unsigned int far HEAP_PROGRAM_DS;
extern unsigned int near pascal BCC_POOL_RESOLVE_WORD(unsigned int handle,unsigned int far *offset);
extern unsigned int near pascal RH_RELEASE_DESCRIPTOR(HeapNode near *node);
static void near pascal HEAP_FREE_ITEM(struct HeapItem far *item)   /* Gives a handle item back to its page, freeing the page when it empties. */
{
    /* 1.01: declared in this order (TC 2.01 lays locals out in reverse: page [bp-4],
       descriptor [bp-6], previous [bp-0Ah]) */
    union HeapAddress previous;
    unsigned int descriptor;
    union HeapAddress page;
    asm push ds;
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    asm mov ds,word ptr DGROUP:HEAP_DESCRIPTOR_SEGMENTS;     /* DGROUP: gives the fixup DGROUP's frame */
    page.words.segment=FP_SEG(item);
    page.words.offset=0;
    if(--page.page->count==0) {     /* 1.01: dec word [es:bx+4]; mov ax,[es:bx+4] */
        if(page.words.segment==ACTIVE_HEAP.page_segment)
            ACTIVE_HEAP.page_segment=page.page->next_segment;
        else {
            previous.words.segment=ACTIVE_HEAP.page_segment;
            previous.words.offset=0;
            while(previous.page->next_segment!=page.words.segment)
                previous.words.segment=previous.page->next_segment;
            previous.page->next_segment=page.page->next_segment;
        }
        asm push ds;
        asm mov ds,word ptr DGROUP:ACTIVE_HEAP.program_segment;
        BCC_POOL_RESOLVE_WORD(page.words.segment,&descriptor);
        asm pop ds;
        RH_RELEASE_DESCRIPTOR((HeapNode near *)descriptor);
    } else {
        item->next_offset=page.page->free_offset;
        page.page->free_offset=FP_OFF(item);
    }
    asm pop ds;
}
