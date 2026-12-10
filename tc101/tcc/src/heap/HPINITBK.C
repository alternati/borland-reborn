/* target: seg002_RH1893 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (mov si,ax; mov ax,si for the chained assignments; node in SI) */
/* Role: far-memory heap: INIT_BANK builds the descriptor table and free list of a newly
   set-up bank. Entry points: INIT_BANK. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: INIT_BANK sets up a bank's control record (see HEAPMAIN.C's
   overview): its range (leading_fields[0] first key, [1] size in units),
   its number (bank_number), unit (unit_size) and rounding (round_mask), where the shared
   descriptor table appears in its DS (descriptor_base = (6 - bank) * 50h, and
   bank_adjustment), the default allocate and release hooks, and its first
   nodes: the free-list sentinel, the chain_head sentinel, one free node
   covering the whole range (head, current and free_cursor) and the
   chain_tail sentinel at the top (end = chain_tail: nothing fixed high).
   For a bank other than 0 it also sets HEAP_DESCRIPTOR_SEGMENTS[bank] and
   leaves DS at the new bank; callers rely on that to fill in the rest of
   the record.  Called by INIT_MAIN_HEAP, INIT_SWAP_BANK, INIT_EMS_BANK,
   INIT_EXT_BANK and INIT_NULL_BANK. */
/* Unbuilt complete proposal for original resident0094:1893..19BD.
   One genuine DS-domain selection; all initialization remains typed C. */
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
/* Unowned two-slot view of actual initializer stores at22/24.
   No storage, common-layout rewrite or historical full-size assertion. */
typedef HeapNode near * (near pascal *HeapAllocateEntry)(unsigned int request);
typedef unsigned int (near pascal *HeapReleaseEntry)(HeapNode near *node);
struct HeapEntryBankView {
    unsigned char preceding_observed_control[0x22];
    HeapAllocateEntry allocate22;
    HeapReleaseEntry release24;
};
#define HEAP_ENTRY_BANK ((struct HeapEntryBankView near *)&ACTIVE_HEAP)
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
/* Existing real far program byte supplies only its fixed DGROUP segment.
   Its value/offset play no algorithmic role in this initializer. */
extern unsigned char far SWAP_GROW_FILE_ALLOWED;
extern HeapNode near * near pascal HEAP_ALLOC_NODE(unsigned int request);
extern unsigned int near pascal RH_RELEASE_DESCRIPTOR(HeapNode near *node);
extern HeapNode near * near pascal RNEWNODE(void);
extern void near pascal RHLINK(HeapNode near *after,HeapNode near *node);
extern void near pascal ADD_FREE_NODE(HeapNode near *node);
/* Fills in a new bank's control record and its first nodes: sentinels and one free node over the whole range. */
void near pascal INIT_BANK(unsigned int first_key,unsigned int size,
    int bank,unsigned int round_mask,unsigned int unit_size)
{
    HeapNode near *node;
    if(bank) {
        HEAP_DESCRIPTOR_SEGMENTS[bank]=HEAP_DESCRIPTOR_SEGMENTS[0]+bank*5;
        _DS=HEAP_DESCRIPTOR_SEGMENTS[bank];
    }
    ACTIVE_HEAP.descriptor_base=(6-bank)*0x50;
    ACTIVE_HEAP.bank_adjustment=bank*0x50;
    ACTIVE_HEAP.leading_fields[0]=first_key;
    ACTIVE_HEAP.leading_fields[1]=size;
    ACTIVE_HEAP.bank_number=(unsigned char)bank;
    ACTIVE_HEAP.round_mask=round_mask;
    ACTIVE_HEAP.unit_size=unit_size;
    HEAP_ENTRY_BANK->allocate22=HEAP_ALLOC_NODE;
    HEAP_ENTRY_BANK->release24=RH_RELEASE_DESCRIPTOR;
    /* 1.01: DGROUP as an immediate (mov word [0Ah],DGROUP): Turbo C 2.01 has no
       immediate segment of a variable in C */
    asm mov word ptr DGROUP:ACTIVE_HEAP.program_segment,DGROUP

    /* 1.01: chained assignments (mov si,ax; mov ax,si; mov [12h],ax) */
    ACTIVE_HEAP.free_head=node=RNEWNODE();
    node->key=ACTIVE_HEAP.leading_fields[0];
    node->flags=0x8004;
    node->next=node->previous=node;
    node->next_free=node->previous_free=node;
    node->size=0;

    ACTIVE_HEAP.chain_head=node=RNEWNODE();
    node->key=ACTIVE_HEAP.leading_fields[0];
    node->flags=0x8000;
    node->next=node->previous=node;
    node->size=0;

    node=RNEWNODE();
    ACTIVE_HEAP.head=ACTIVE_HEAP.current=node;
    node->key=ACTIVE_HEAP.leading_fields[0];
    node->size=ACTIVE_HEAP.leading_fields[1];
    RHLINK(ACTIVE_HEAP.chain_head,node);
    ADD_FREE_NODE(node);
    ACTIVE_HEAP.free_cursor=node;
    RHLINK(node,RNEWNODE());
    node=node->next;
    ACTIVE_HEAP.end=ACTIVE_HEAP.chain_tail=node;
    node->key=ACTIVE_HEAP.leading_fields[0]+ACTIVE_HEAP.leading_fields[1];
    node->size=0;
    node->flags=0x8000;
}
