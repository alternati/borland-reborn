/* target: seg002_RH110A */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -B -a */
/* 1.01: Turbo C 2.01 -B without -r- (sub sp,2; jmp short; nop at 0F31); one RHSLICE call
   for every search path, the return 0 last, two ifs for the reclaim test, needed volatile */
/* Role: far-memory heap: HEAP_ALLOC_NODE allocates a node: rounds the request, reclaims or
   extends space, first fit on the free list, then the request bank. Entry points:
   HEAP_ALLOC_NODE. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: HEAP_ALLOC_NODE, the general allocator of the active bank: it
   returns a used node of at least request bytes in the movable area, or 0
   (see HEAPMAIN.C's overview for banks and nodes).  It is every bank's
   hook_22, and is called directly for bank 0 by HEAP_ALLOC_HANDLE,
   POOL_INIT, ALLOC_BANK0_NODE and RESIZE_NODE.  Steps: round the request to
   units; make sure there is enough free space (bank 0, bank_flags & 4: reclaim
   other blocks with RECLAIM_FOR_SPACE; a swap bank, bank_flags & 80h: grow the
   file by 64K when SWAP_GROW_FILE_ALLOWED; other banks just fail); try the
   free cursor (the largest free node seen), then first fit on the free list
   (remembering the largest node passed as the new cursor), then the bank's
   hook_26, which compacts free space; cut the node found (RHSLICE), record
   the byte size in request_size and move the roving cursor past it (RHSETCUR). */
/* Complete zero-build proposal; no codegen/match/admission claim.
   Original native PUBLIC HEAP_ALLOC_NODE = resident0094:110A.
   Selected heap DS, near links and domain-qualified request26 contract. */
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
/* One physical slot, different documented manager-bank contracts.
   This facet allocates no storage and changes no shared HeapControl type.
   Only the allocator-capable selected banks use allocate; bank5's known
   notification target stays void and its dispatcher22 bypasses HPALLOC. */
typedef HeapNode near * (near pascal *HeapAllocateRequest)(unsigned int request);
typedef void (near pascal *HeapNotifyRequest)(unsigned int request);
union HeapRequestSlot {
    HeapAllocateRequest allocate;
    HeapNotifyRequest notify;
};
struct HeapRequestBankView {
    unsigned char preceding_observed_control[0x26];
    union HeapRequestSlot request26;
};
#define HEAP_REQUEST_BANK ((struct HeapRequestBankView near *)&ACTIVE_HEAP)
extern unsigned int near pascal RH_ROUND_REQUEST(unsigned int request);
extern unsigned int near pascal RH_AVAILABLE_SPACE(void);
extern unsigned int near pascal RECLAIM_FOR_SPACE(unsigned int needed,
    HeapNode near *first,HeapNode near *restart,HeapNode near *stop);
extern unsigned int near pascal SWAP_EXTEND_FILE(unsigned long amount);
extern HeapNode near * near pascal EXTEND_HEAP(unsigned int amount);
extern HeapNode near * near pascal RHSLICE(HeapNode near *node,
    unsigned int size,unsigned char mode);
extern void near pascal RHSETCUR(HeapNode near *node);
/* Main-program DGROUP byte, independent of selected heap DS.
   Neutral new identity; original MZ SEGMENT16 field proves paragraph0DEF. */
extern unsigned char far SWAP_GROW_FILE_ALLOWED;
HeapNode near * near pascal HEAP_ALLOC_NODE(unsigned int request)   /* Allocates a used node of at least request bytes in the active bank's movable area; returns it, or 0. */
{
    HeapNode near *node=0;
    /* 1.01: needed stays at [bp-2] in TCC.EXE; Turbo C 2.01 puts it in DI unless it is
       volatile */
    volatile unsigned int needed=RH_ROUND_REQUEST(request);
    if(ACTIVE_HEAP.bank_flags&4) {
        /* 1.01: two ifs (the reclaim test's je lands on the jmp over the else arm) */
        if(RH_AVAILABLE_SPACE()<needed)
            if(RECLAIM_FOR_SPACE(needed,ACTIVE_HEAP.current,ACTIVE_HEAP.head,
                  ACTIVE_HEAP.end))
                return 0;
    } else if(ACTIVE_HEAP.free_size<needed) {
        if((ACTIVE_HEAP.bank_flags&0x80) && SWAP_GROW_FILE_ALLOWED) {
            if(!SWAP_EXTEND_FILE(0x10000UL))
                EXTEND_HEAP(0x80);
            else
                return 0;
        } else
            return 0;
    }
    /* 1.01: one RHSLICE call that every search path jumps to (one call at +B8) */
    node=ACTIVE_HEAP.free_cursor;
    if(node->size>=needed)
        goto found;
    for(node=ACTIVE_HEAP.free_head->next_free;
        node!=ACTIVE_HEAP.free_head;node=node->next_free) {
        if(node->size>=needed)
            goto found;
        if(node->size>ACTIVE_HEAP.free_cursor->size)
            ACTIVE_HEAP.free_cursor=node;
    }
    if((node=HEAP_REQUEST_BANK->request26.allocate(needed))) {
found:
        RHSLICE(node,needed,0);
        node->request_size=request;
        RHSETCUR(node);
        return node;
    }
    return 0;
}
