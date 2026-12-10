/* target: seg002_RG2A1 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -B -a */
/* 1.01: Turbo C 2.01 -B without -r- (sub sp,2 in RHSLICE); RH_COALESCE_FREE and
   RH_MARK_FREE_AND_MERGE have no else arm, and RH_MARK_FREE_AND_MERGE's next is register */
/* Role: far-memory heap: RHSLICE splits a free node to a requested size; RH_COALESCE_FREE
   and RH_MARK_FREE_AND_MERGE merge free neighbours. Entry points: RHSLICE,
   RH_COALESCE_FREE, RH_MARK_FREE_AND_MERGE. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: cutting and merging nodes within the active bank (see
   HEAPMAIN.C's overview for nodes, the address-ordered chain and the free
   list).  Every allocator ends in RHSLICE: it takes a free node, cuts it to
   the size wanted and makes it a used node owned by the default owner tag
   (HEAP_DEFAULT_OWNER_TAG, see HPOWNTAG.C) in this bank.  mode 0 means the
   node is on the free list and the leftover goes back on it; the fixed
   allocators pass 18h for free nodes outside the movable area, which are
   not on the free list.  Releasing goes the other way: RH_COALESCE_FREE
   merges a free node on the free list with free neighbours (keeping
   free_size, current and free_cursor right), and RH_MARK_FREE_AND_MERGE does
   the same for space outside the movable area, which is not on the list.
   Merged-away nodes give their descriptors back (RRETNDES, which callers
   name UNLINK_HEAP_NODE). */
/* CODE_2:05D5..077F: splitting and merging heap nodes.
   RHSLICE cuts a node to size bytes, putting the rest in a new free node,
   and returns that node (or the original node when nothing was left over);
   RH_COALESCE_FREE and RH_MARK_FREE_AND_MERGE merge a node with free
   (flag 4) neighbours.

   Compiled through TASM (-B), because RHSLICE reads the program's
   HEAP_DEFAULT_OWNER_TAG through ES with inline asm.  That asm is why BCC reloads BX
   at 066F and does not share the two "mov [1Ch],ax" tails (0647, 065C);
   plain C gives neither: a far pointer from MK_FP, and an _es pointer
   (as in HPSHRINK) both let BCC keep BX and merge the tails.
   Documented exceptions:
   - _ES=ACTIVE_HEAP.program_segment at 0667: segment set-up, as in HPALLOCH.
   - _AL at 0672 (pseudo-register read): the byte the asm loaded.
   - In both merge functions, "else (void)0;" (dummy statement) keeps the
     then-arm's jmp at 06A3/0738 ahead of the goto's own jmp (06A5/073A).
   - Shape gotos: the loop test is written as statements after a label
     (goto test / goto merge) because the original stores next and reloads
     it before the test.  A while condition gives "mov bx,ax"; the comma
     form while(next=node->next,next->flags&4) gives and/or instead of test. */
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
extern unsigned char HEAP_DEFAULT_OWNER_TAG;
extern HeapNode near * near pascal RNEWNODE(void);
extern void near pascal UNLINK_HEAP_NODE(HeapNode near *node);
extern void near pascal ADD_FREE_NODE(HeapNode near *node);
extern void near pascal RHUNLINK(HeapNode near *node);
extern void near pascal RHLINK(HeapNode near *after,HeapNode near *node);

/* Cut node to size units.  Returns the new free node holding the rest, or
   node itself when nothing is left over (the fixed allocators compare the
   two).  The used node gets flags 0, the default owner tag, this bank in
   bank_bits and no callback. */
HeapNode near * near pascal RHSLICE(HeapNode near *node,unsigned int size,
    unsigned char mode)
{
    unsigned int remaining;
    HeapNode near *rest;
    remaining=node->size-size;
    rest=node;              /* returned as is when nothing is split off */
    if(!mode) RHUNLINK(node);
    if(remaining>0) {
        rest=RNEWNODE();
        rest->size=remaining;
        node->size=size;
        rest->key=node->key+size;
        RHLINK(node,rest);
        rest->flags=4;
        if(!mode) {
            ADD_FREE_NODE(rest);
            ACTIVE_HEAP.free_cursor=rest;
        }
    } else if(!mode)
        ACTIVE_HEAP.free_cursor=ACTIVE_HEAP.free_head->next_free;
    node->flags=0;
    _ES=ACTIVE_HEAP.program_segment;
    asm mov al,es:[offset DGROUP:HEAP_DEFAULT_OWNER_TAG];
    node->owner_tag=_AL;
    node->bank_bits=ACTIVE_HEAP.bank_number;
    node->callback_index=0;
    return rest;
}

/* Merge a free node (on the free list) with the free node before it and all
   free nodes after it; the merged ones leave the free list and the chain
   and their descriptors are returned. */
void near pascal RH_COALESCE_FREE(HeapNode near *node)
{
    HeapNode near *next;
    /* 1.01: no else arm (je straight to the test) */
    if(node->previous->flags&4) node=node->previous;
    goto test;              /* shape goto: test at the bottom, see header */
merge:
    RHUNLINK(next);
    node->next=next->next;
    next->next->previous=node;
    node->size+=next->size;
    ACTIVE_HEAP.free_size+=next->size;
    if(next==ACTIVE_HEAP.current) ACTIVE_HEAP.current=node;
    if(next==ACTIVE_HEAP.free_cursor) ACTIVE_HEAP.free_cursor=node;
    UNLINK_HEAP_NODE(next);
test:
    next=node->next;
    if(next->flags&4) goto merge;
}

/* Mark node free and merge it with free neighbours, without touching the
   free list or free_size: for space outside the movable area (fixed
   regions), which the allocators do not search. */
void near pascal RH_MARK_FREE_AND_MERGE(HeapNode near *node)
{
    /* 1.01: next takes SI and node DI in TCC.EXE, as in RH_COALESCE_FREE; Turbo C 2.01
       swaps them unless next is declared register */
    register HeapNode near *next;
    node->flags=4;
    /* 1.01: no else arm (je straight to the test) */
    if(node->previous->flags&4) node=node->previous;
    goto test;              /* shape goto: test at the bottom, see header */
merge:
    node->next=next->next;
    next->next->previous=node;
    node->size+=next->size;
    UNLINK_HEAP_NODE(next);
test:
    next=node->next;
    if(next->flags&4) goto merge;
}
