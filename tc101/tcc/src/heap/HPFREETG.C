/* target: seg002_R25FF */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -B -a */
/* 1.01: Turbo C 2.01 -B without -r- (locals in reverse order: tag [bp-3], bank [bp-2]; the
   for loop's first jmp is TASM's jmp short; nop at 18DC, which TCC 1.01 writes short);
   huge for 2.0's _loadds; a direct jcxz to the end of the loop body */
/* Role: far-memory heap: FREE_TAG_NODES releases every heap node owned by a given tag.
   Entry points: FREE_TAG_NODES. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: frees, in one call, every heap block that belongs to an owner
   tag (see HPOWNTAG.C for tags); FREE_OWNER_TAG calls it before it clears
   the tag.  It walks the node chain of each bank that is set up and releases
   each used node whose owner_tag is the tag through the bank's release hook
   (hook_24), after freeing its handle item (flag 4000h) or clearing its
   handle word, so the owner sees a zero handle.  A release returns the
   node's descriptor (RRETNDES clears its previous link but keeps next), so
   the walk then steps along next to a live node and continues from there. */
/* CODE_2:1CBF..1D7F, FREE_TAG_NODES: release every heap node owned by tag
   (owner, or HEAP_DEFAULT_OWNER_TAG when owner is 0) in all six descriptor banks.
   Each released node's metadata is dropped (HEAP_FREE_ITEM for item-backed nodes,
   else its word is cleared) and it is handed to ACTIVE_HEAP.hook_24.

   Compiled through TASM (-B).  The bank switch is inline asm.  The original
   steps around its jcxz (jcxz over a jmp short, 1CED) although a direct
   jcxz would have reached; its continue is a forward jmp TASM shortened ("jmp short; nop" at 1CF1),
   which BCC writes only when asm lies between the jump and its target, here
   the asm DS restore to DGROUP at 1D67.  _loadds gives the push ds / DGROUP
   load / pop ds frame. */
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
/* Unowned allocated-descriptor facet: actual LES in2E80 reads
   a FAR pointer to a WORD from node+0E. No storage/full-node-size claim. */
struct HeapOutputNodeView {
    unsigned char preceding_observed_fields[0x0e];
    unsigned int far *output;
};
/* Existing program-status WORD; RHHOOK.H declares the caller view. */
extern unsigned int HEAP_STATUS;
extern unsigned char HEAP_DEFAULT_OWNER_TAG;
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
struct HeapItem;
extern void near pascal HEAP_FREE_ITEM(struct HeapItem far *item);
/* Frees every heap block in every bank that belongs to owner tag owner (0 means the default tag). */
/* 1.01: huge, Turbo C 2.01's way of loading DS on entry (push ds; mov ax,seg _DATA;
   mov ds,ax, and pop ds in the epilogue), where 2.0 has _loadds */
void huge pascal FREE_TAG_NODES(unsigned char owner)
{
    unsigned char tag;
    int bank;
    HeapNode near *node;
    tag=owner==0?HEAP_DEFAULT_OWNER_TAG:owner;
    for(bank=0;bank<6;bank++) {
        asm mov bx,bank;
        asm shl bx,1;
        asm mov cx,word ptr DGROUP:HEAP_DESCRIPTOR_SEGMENTS[bx];
        /* 1.01: a direct jcxz to the end of the loop body (TCC.EXE 18E8: jcxz 1945) */
        asm jcxz empty;
        asm mov ds,cx;
        for(node=ACTIVE_HEAP.chain_head->next;node!=ACTIVE_HEAP.chain_tail;
                node=node->next) {
            if(!(node->flags&4) && node->owner_tag==tag) {
                if(node->flags&0x4000)
                    HEAP_FREE_ITEM((struct HeapItem far *)((struct HeapOutputNodeView near *)node)->output);
                else *((struct HeapOutputNodeView near *)node)->output=0;
                ACTIVE_HEAP.hook_24(node);
                if(!node->previous) {
                    while(!node->previous) node=node->next;
                    node=node->previous;
                }
            }
        }
        asm mov ax,DGROUP;      /* back to the program's DS */
        asm mov ds,ax;
    empty: ;
    }
}
