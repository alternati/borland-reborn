/* target: seg002_RG2A6 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -B -a */
/* 1.01: Turbo C 2.01 -B without -r- (node in SI, copy in DI; sub sp,2; locals in reverse order). The module starts at 07C3 with RH_TRY_FLAG20 (targets/seg002_RG2A6.tsv widened from 0923); RH_CLEAR_TAG_ENTRY reads the slot in C (mov bl,[si+0Dh]) */
/* Role: far-memory heap: moves a node's contents out to another bank (RH_TRY_FLAG20) or to
   bank 5 (RH_TRY_FLAG40) and frees its place; clears ring entries. Entry points:
   RH_TRY_FLAG20, RH_TRY_FLAG40, RH_CLEAR_TAG_ENTRY. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: eviction, the way the heap frees conventional memory (bank 0)
   when an allocation does not fit (see HEAPMAIN.C's overview for banks,
   nodes, handles and flags).  RH_RECLAIM_NODE (HPRCLNOD.C) picks one of the
   two routines here by the node's flags.  A node flagged 20h is moved: its
   contents are written into another bank (EMS, extended memory or a swap
   file) and its descriptor goes with it, flagged 80h.  A node flagged 40h
   is discarded: only its descriptor is kept, in bank 5, flagged 100h, and
   its callback (callback_index, through RH_DISPATCH_NODE) is told so it can rebuild
   the contents later.  Either way the bank-0 space becomes free and the
   owner's handle is switched to the descriptor-index form; a later
   CHANGE_HEAP_NODE_MODE on the block brings it back into bank 0.
   Both keep the tracked totals (tracked_nodes, tracked_size: reclaimable
   nodes) and the tagged total (tagged_size) in step: when less than a
   quarter of the tracked size is tagged, RING_ADVANCE_CURSOR tags one more
   ring entry.  NODE_METADATA rebuilds a node's output pointer from its two
   words at +0Eh. */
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
/* Observed word at +14h beyond the common 20-byte node prefix: the node's
   handle in another bank (HPRELND, RHAPI). */
struct HeapReleaseNode { HeapNode prefix; unsigned int bank_handle; };
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
struct HeapItem;
extern unsigned int far HEAP_PROGRAM_DS;
extern HeapNode near *HANDLE_RING_NODES[];
extern unsigned int near cdecl RH_HEAP_DISPATCH(unsigned int bank,unsigned int operation,...);
extern unsigned int near pascal RH_DISPATCH_NODE(HeapNode near *node,
    unsigned int operation,void far *metadata,unsigned int option);
extern unsigned int near pascal RH_UPDATE_NODE_ADDRESS(HeapNode near *node,
    unsigned char mode);
extern HeapNode near * near pascal RH_COPY_DESCRIPTOR(unsigned int source_bank,
    unsigned int target_bank,HeapNode near *source,HeapNode near *target);
extern void near pascal RING_ADVANCE_CURSOR(void);
extern void near pascal ADD_FREE_NODE(HeapNode near *node);
extern void near pascal RH_COALESCE_FREE(HeapNode near *node);
extern void near pascal RH_MARK_FREE_AND_MERGE(HeapNode near *node);
extern void near pascal HEAP_FREE_ITEM(struct HeapItem far *item);
extern unsigned int near pascal RH_RELEASE_DESCRIPTOR(HeapNode near *node);
extern unsigned int near pascal OVR_IMAGE_SIZE(void far *metadata);
/* 1.01: the metadata is read as the far pointer at +0Eh (push word [si+10h]; push word
   [si+0Eh]; les bx,[si+0Eh]), not built with MK_FP (Turbo C 2.01 builds that through DX:AX) */
#define NODE_METADATA(n) (*(void far * near *)&(n)->previous_free)

void near pascal RH_CLEAR_TAG_ENTRY(HeapNode near *node);

/* Move a bank-0 node out to another bank.  When the node already has a
   valid copy there (flag 2000h) that copy is reused and only the callback
   is told (operation 4).  Otherwise banks 4 down to (flags & 3) + 1 are
   tried: allocate a copy of request_size bytes there (operation 0), tell the
   callback, write the contents in (operation 2).  Then the bank-0 node is
   freed and the copy takes over the descriptor data and the handle (index
   form).  Returns 0, or 1000h when no bank had room.  DS is bank 0 on
   return. */
unsigned int near pascal RH_TRY_FLAG20(HeapNode near *node)
{
    int bank;
    int low;
    HeapNode near *copy;
    if(node->flags&0x2000) {
        low=0;
        bank=node->bank_bits>>3;
        copy=(HeapNode near *)((struct HeapReleaseNode near *)node)->bank_handle;
        RH_DISPATCH_NODE(node,4,NODE_METADATA(node),node->flags&0x400);
    } else {
        low=(node->flags&3)+1;
        for(bank=4;bank>=low;bank--) {
            if((copy=(HeapNode near *)RH_HEAP_DISPATCH(bank,0,node->request_size))!=0) {
                if(node->callback_index) {
                    RH_UPDATE_NODE_ADDRESS(node,4);
                    RH_DISPATCH_NODE(node,4,NODE_METADATA(node),node->flags&0x400);
                    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
                    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
                }
                RH_HEAP_DISPATCH(bank,2,copy,node->key);
                break;
            }
        }
        if(bank<low) goto fail;
    }
    if(node->flags&0x60) {
        --ACTIVE_HEAP.tracked_nodes;
        ACTIVE_HEAP.tracked_size-=node->size;
    }
    if((ACTIVE_HEAP.tracked_size>>2)>ACTIVE_HEAP.tagged_size) RING_ADVANCE_CURSOR();
    if(node->flags&0x1000) RH_CLEAR_TAG_ENTRY(node);
    RH_COPY_DESCRIPTOR(0,bank,node,copy);
    if(node->flags&0x400) ACTIVE_HEAP.overlay_size-=node->size;
    if(node->key>=ACTIVE_HEAP.head->key && node->key<ACTIVE_HEAP.end->key) {
        ADD_FREE_NODE(node);
        RH_COALESCE_FREE(node);
    } else
        RH_MARK_FREE_AND_MERGE(node);
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    asm mov bx,bank;
    asm shl bx,1;
    asm mov ds,word ptr DGROUP:HEAP_DESCRIPTOR_SEGMENTS[bx];
    copy->bank_bits=ACTIVE_HEAP.bank_number;
    copy->flags&=~0x2000;
    copy->flags|=0x80;
    RH_UPDATE_NODE_ADDRESS(copy,2);
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    return 0;
fail:
    return 0x1000;
}

/* Discard a bank-0 node.  Any copy in another bank is released and the
   callback is asked first (operation 1).  If it returns 0, the descriptor is
   moved to a new bank-5 node (flag 100h; for a 400h node request_size becomes the
   overlay image size, OVR_IMAGE_SIZE) and the bank-0 space freed; 1000h is
   returned when bank 5 has no descriptor.  If the callback returns nonzero,
   the block is dropped for good: its handle is freed or cleared and the
   node released.  Returns 0 on success. */
unsigned int near pascal RH_TRY_FLAG40(HeapNode near *node)
{
    HeapNode near *copy;
    unsigned int result;
    result=0;
    RH_UPDATE_NODE_ADDRESS(node,4);
    if(node->flags&0x2000) {
        RH_HEAP_DISPATCH(node->bank_bits>>3,1,
            ((struct HeapReleaseNode near *)node)->bank_handle);
        node->flags&=~0x2000;
    }
    if((ACTIVE_HEAP.tracked_size>>2)>ACTIVE_HEAP.tagged_size) RING_ADVANCE_CURSOR();
    if(node->callback_index) result=RH_DISPATCH_NODE(node,1,NODE_METADATA(node),0);
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    if(result==0) {
        if((copy=(HeapNode near *)RH_HEAP_DISPATCH(5,0,node->request_size))!=0) {
            if(node->flags&0x1000) RH_CLEAR_TAG_ENTRY(node);
            RH_COPY_DESCRIPTOR(0,5,node,copy);
            if(node->flags&0x400) ACTIVE_HEAP.overlay_size-=node->size;
            asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
            _DS=HEAP_DESCRIPTOR_SEGMENTS[5];
            copy->flags|=0x100;
            copy->bank_bits=ACTIVE_HEAP.bank_number;
            if(copy->flags&0x400) copy->request_size=OVR_IMAGE_SIZE(NODE_METADATA(copy));
            RH_UPDATE_NODE_ADDRESS(copy,2);
            asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
            _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
            if(node->flags&0x60) {
                --ACTIVE_HEAP.tracked_nodes;
                ACTIVE_HEAP.tracked_size-=node->size;
            }
            if(node->key>=ACTIVE_HEAP.head->key && node->key<ACTIVE_HEAP.end->key) {
                ADD_FREE_NODE(node);
                RH_COALESCE_FREE(node);
            } else
                RH_MARK_FREE_AND_MERGE(node);
            return 0;
        }
        return 0x1000;      /* early-return style: these returns leave the
                               original's two dead jumps at 0BD4/0BD6 */
    }
    if(node->flags&0x4000) HEAP_FREE_ITEM((struct HeapItem far *)NODE_METADATA(node));
    else *(unsigned int far *)NODE_METADATA(node)=0;
    RH_RELEASE_DESCRIPTOR(node);
    return 0;
}

/* Take a node out of the handle ring: clear its slot (ring_slot) in
   HANDLE_RING_NODES, take it out of tagged_size when tagged, and clear
   flags 800h and 1000h.  The ring lives in the program's DS, reached
   through ES = ACTIVE_HEAP.program_segment. */
void near pascal RH_CLEAR_TAG_ENTRY(HeapNode near *node)
{
    _ES=ACTIVE_HEAP.program_segment;
    _BL=node->ring_slot;     /* 1.01: C, mov bl,[si+0Dh] (node in SI) */
    asm xor bh,bh;
    asm shl bx,1;
    asm mov word ptr es:[bx+offset DGROUP:HANDLE_RING_NODES],0;
    if(node->flags&0x800) ACTIVE_HEAP.tagged_size-=node->size;
    node->flags&=0xe7ff;
}
