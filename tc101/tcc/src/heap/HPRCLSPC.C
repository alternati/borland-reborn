/* target: seg002_RG2A7 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -B -a */
/* 1.01: Turbo C 2.01 -B (sub sp,4 frame with first_round at [bp-1], node at [bp-4]: reverse order) */
/* Role: far-memory heap: RECLAIM_FOR_SPACE walks the nodes, giving up reclaimable ones
   until the needed space is free. Entry points: RECLAIM_FOR_SPACE. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: the heap's last step before an allocation fails: reclaim
   blocks (move them to another bank or discard them, RH_RECLAIM_NODE) until
   RH_AVAILABLE_SPACE reaches the amount needed.  HEAP_ALLOC_NODE, the fixed
   allocators, RESIZE_NODE, SHRINK_HEAP_TO and C31_SET_MEMORY_LIMIT call it on
   bank 0.  Nodes that are free, fixed or locked (flags 4, 8, 10h, 8000h) are
   never taken, and in the first two walks neither are recently used nodes
   (ring entries newer than the tag cursor; see HPRING.C).  Reclaiming a node
   may free and merge descriptors, so after each attempt the walk checks
   whether the node was released (previous 0) and steps on from a live one. */
/* CODE_2:0E22..0F0A, RECLAIM_FOR_SPACE: try to reclaim nodes until RH_AVAILABLE_SPACE
   reaches needed.  It walks the node chain from first to stop, then once
   more from restart to stop, skipping nodes flagged 801Ch and nodes in the
   handle ring that are newer than the HANDLE_RING_TAG_CURSOR cursor.  Then it walks
   the whole handle ring (as HPDESC's RH_RELEASE_FLAGGED does), skipping nodes
   flagged 8018h.  Returns 0 once enough space is free, else 1000h.

   Compiled through TASM (-B).  Inline asm does the ring-age test and the
   ring walk, because the ring is in the program's DS (through ES).
   The age test's "mov al,[bx+0Dh]" reads node->ring_slot through the BX the
   preceding C test left loaded with node, as the original does (0E43).
   Segment set-up: _ES=ACTIVE_HEAP.program_segment (0E46, 0EB8), as in HPALLOCH.
   Documented exception (pseudo-register read): _CX at 0ED2, the ring slot's
   node the asm loaded. */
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
extern unsigned char HANDLE_RING_NEWEST;
extern unsigned char HANDLE_RING_TAG_CURSOR;
extern HeapNode near *HANDLE_RING_NODES[];
extern unsigned int near pascal RH_RECLAIM_NODE(HeapNode near *node);
extern unsigned int near pascal RH_AVAILABLE_SPACE(void);
/* Reclaims bank-0 nodes until needed units are free; returns 0 then, else 1000h. */
unsigned int near pascal RECLAIM_FOR_SPACE(unsigned int needed,HeapNode near *first,
    HeapNode near *restart,HeapNode near *stop)
{
    HeapNode near *node;
    unsigned char first_round;
    /* 1.01: stop and restart are kept in DI and SI as pseudo-registers
       (mov di,[bp+4]; mov si,[bp+6]; cmp ax,di; asm mov [bp-4],si) */
    _DI=(unsigned int)stop;
    _SI=(unsigned int)restart;
    first_round=1;
    node=first;
    for(;;) {
        do {
            if(!(node->flags&0x801c)) {
                if(node->flags&0x1000) {
                    /* skip if (slot - newest) < (tag cursor - newest): a
                       recently used node */
                    asm mov al,[bx+0Dh];
                    _ES=ACTIVE_HEAP.program_segment;
                    asm sub al,es:[offset DGROUP:HANDLE_RING_NEWEST];
                    asm mov ah,es:[offset DGROUP:HANDLE_RING_TAG_CURSOR];
                    asm sub ah,es:[offset DGROUP:HANDLE_RING_NEWEST];
                    asm cmp al,ah;
                    asm jb next;
                }
                if(!RH_RECLAIM_NODE(node) && RH_AVAILABLE_SPACE()>=needed)
                    return 0;
                if(!node->previous) {
                    while(!node->previous) node=node->next;
                    node=node->previous;
                }
            }
        next: ;
        } while((unsigned int)(node=node->next)!=_DI);
        /* 1.01: a continue and a break (their jumps are left dead after the loop) */
        if(first_round) {
            asm mov node,si;
            first_round=0;
            continue;
        }
        break;
    }
    _ES=ACTIVE_HEAP.program_segment;
    /* Last walk: every slot of the handle ring, newest first going back
       round, now including the recent ones. */
    asm mov bl,es:[offset DGROUP:HANDLE_RING_NEWEST];
    asm xor bh,bh;
again:
    asm dec bl;
    asm shl bx,1;
    asm mov cx,es:[bx+offset DGROUP:HANDLE_RING_NODES];
    asm shr bx,1;
    asm jcxz skip;
    asm push es;
    asm push bx;
    asm mov node,cx;     /* 1.01: asm, so the test reloads bx from node (mov bx,[bp-4]) */
    if(!(node->flags&0x8018) && !RH_RECLAIM_NODE(node)
            && RH_AVAILABLE_SPACE()>=needed) {
        asm add sp,4;
        return 0;
    }
    asm pop bx;
    asm pop es;
skip:
    asm cmp bl,es:[offset DGROUP:HANDLE_RING_NEWEST];
    asm jne again;
    return 0x1000;
}
