/* target: seg002_RH1A2F */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (sub sp,2, node in SI; the _loadds of bc20 is asm here) */
/* Role: far-memory heap: shrinks the heap to a given size (SHRINK_HEAP_TO). Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: far entry that lowers the top of bank 0 by up to limit
   paragraphs, probably before TASM or TLINK is run (no C caller names it),
   so that DOS memory can be given back; GROW_HEAP_TO undoes it.  The
   current top is saved in HEAP_SAVED_TOP_KEY (a program-DS word, written
   through ES).  Only when no block is fixed at the high end: blocks are
   reclaimed if needed, free space
   is gathered at the top, and the top free node is cut down (at least one
   paragraph is kept).  Returns the new top paragraph. */
/* Unbuilt complete proposal for resident0094:1A2F..1AE0, 177 bytes.
   Real program/bank DS and program ES domains; no source-state fabrication. */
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
extern unsigned int HEAP_SAVED_TOP_KEY;
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
/* Unowned program-DGROUP WORD at06C4. Only its linked offset is used
   while selected-bank DS is active; the actual store uses selected ES. */
extern unsigned int near pascal RH_AVAILABLE_SPACE(void);
extern unsigned int near pascal RECLAIM_FOR_SPACE(unsigned int needed,
    HeapNode near *first,HeapNode near *restart,HeapNode near *stop);
extern HeapNode near * near pascal GATHER_FREE_AT_HIGH_END(unsigned int needed,
    HeapNode near *stop,HeapNode near *start);
/* Lowers the top of bank 0 by up to limit paragraphs; returns the new top paragraph. */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and the
   result is left in AX for it */
static unsigned int far pascal SHRINK_HEAP_TO(unsigned int limit)
{
    HeapNode near *node;
    volatile unsigned int amount;     /* 1.01: on the stack, see HPFIXLO.C */
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    amount=limit;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    _ES=ACTIVE_HEAP.program_segment;
    _AX=ACTIVE_HEAP.chain_tail->key;
    asm mov es:[offset DGROUP:HEAP_SAVED_TOP_KEY],ax
    if(ACTIVE_HEAP.end==ACTIVE_HEAP.chain_tail) {
        if(RH_AVAILABLE_SPACE()<amount &&
           RECLAIM_FOR_SPACE(amount,ACTIVE_HEAP.current,ACTIVE_HEAP.head,ACTIVE_HEAP.end))
            amount=RH_AVAILABLE_SPACE();
        GATHER_FREE_AT_HIGH_END(amount,ACTIVE_HEAP.head,ACTIVE_HEAP.end);
        node=ACTIVE_HEAP.chain_tail->previous;
        if(node->flags&4) {
            if(node->size<=amount)
                amount=node->size-1;
            ACTIVE_HEAP.free_size-=amount;
            node->size-=amount;
            ACTIVE_HEAP.chain_tail->key=
                node->key+node->size;
            ACTIVE_HEAP.leading_fields[1]=
                ACTIVE_HEAP.chain_tail->key-
                ACTIVE_HEAP.leading_fields[0];
        }
    }
    _AX=ACTIVE_HEAP.leading_fields[0]+ACTIVE_HEAP.leading_fields[1];
    asm pop ds
    return _AX;
}
