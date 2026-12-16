#ifndef RHHEAP_H
#define RHHEAP_H
/* Observed leading layout views, not complete historical allocation sizes.
   Near links and ACTIVE_HEAP use the caller-selected heap DS. This extern
   neither allocates storage nor identifies it with main-program DS offset0.
   Extended fields describe current-DS heap and shared descriptor-bank views;
   DS selection determines the bank. This is not a historical full-size claim. */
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
/* Descriptor-bank entry view: 22 bytes (the grow loop's stride); only the
   free-chain link at +10h, the same place as HeapNode.next_free, is used. */
typedef struct HeapDescriptor HeapDescriptor;
struct HeapDescriptor {
    unsigned char leading_fields[0x10];
    HeapDescriptor near *next_free;
    unsigned char trailing_fields[4];
};
/* A page of handle items (HPGETITM.C) and an item; the page and item are reached by far
   pointers whose halves the code also sets one by one. */
struct HeapPage { unsigned int next_segment,self_segment,count,free_offset; };
struct HeapItem { unsigned int next_offset; };
union HeapAddress {
    struct HeapPage far *page;
    struct HeapItem far *item;
    struct { unsigned int offset,segment; } words;
};
/* HeapNode.flags (HEAPMAIN.C, overview). */
#define HNF_FREE 4
#define HNF_FIXED_LOW 8      /* fixed at the low end */
#define HNF_FIXED_HIGH 0x10  /* fixed at the high end */
#define HNF_FIXED 0x18       /* either */
#define HNF_MOVES_OUT 0x20   /* may be moved to another bank */
#define HNF_DISCARDS 0x40    /* may be discarded */
#define HNF_RECLAIMS 0x60    /* either */
#define HNF_COPY 0x80        /* a copy kept in another bank */
#define HNF_DISCARDED 0x100  /* a discarded copy, in bank 5 */
#define HNF_KEEP_COPY 0x200  /* the other bank's copy stays when the block returns */
#define HNF_OVERLAY 0x400    /* overlay code (probably) */
#define HNF_TAGGED 0x800
#define HNF_IN_RING 0x1000   /* in the handle ring */
#define HNF_HAS_COPY 0x2000  /* has a copy in another bank */
#define HNF_ITEM 0x4000      /* the handle is a heap item */
#define HNF_LOCKED 0x8000
/* HEAP_STATUS and the status the heap functions return (0 when all went well). */
#define HEAP_SHORT 0x100            /* no room yet: the hook may free some and the request
                                       is repeated */
#define HEAP_NO_ROOM 0x1000
#define HEAP_NO_DESCRIPTORS 0x1001
#define HEAP_INVALID 0x1002         /* a bad handle, or a file that cannot be made */
#endif
