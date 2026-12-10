/* target: seg002_RG2A */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -B -a */
/* 1.01: Turbo C 2.01 -B: push si/push di around inline asm, sub sp,2, locals in reverse order */
/* Role: far-memory heap: the descriptor table: grow it, release flagged entries, prepare it
   for a request. Entry points: RH_GROW_DESCRIPTORS, RH_PREPARE_DESCRIPTORS. Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: management of the heap's descriptor table, the array of 22-byte
   node descriptors (HeapNode) that every bank shares; HEAPMAIN.C's overview
   explains banks, nodes and handles.  The table is itself a block in bank 0
   (ACTIVE_HEAP.descriptor_block, entries from offset 1E0h); unused entries
   form a list from ACTIVE_HEAP.descriptor_head through next_free, and
   ACTIVE_HEAP.descriptor_count counts them (despite its name, it is the
   number of free entries: RNEWNODE decrements it, RRETNDES increments it).
   All bookkeeping is in bank 0's record, so these functions run with DS =
   HEAP_DESCRIPTOR_SEGMENTS[0].
   Before any operation that may need new descriptors (an allocation, a mode
   change, a new bank), callers run RH_PREPARE_DESCRIPTORS.  It wants 8 more
   free entries than there are reclaimable (tracked) nodes, probably so that
   every node that may be moved out to another bank can get a descriptor
   there.  It first grows the table, then compacts every bank (merging free
   nodes gives descriptors back), then discards overlay-code nodes. */
/* CODE_2:0017..0233, the heap's descriptor-bank management: growing the
   bank, freeing flagged handles, and RH_PREPARE_DESCRIPTORS, which makes room
   for eight more descriptors before an allocation (called by POOL_INIT in
   POOLINIT and by HPALLOCH).  Returns 0, or 1001h when no room could be made.

   Compiled C with inline asm, through TASM (-B): the original has TASM's
   "jmp short; nop" for a forward jump at 0051, which BCC's own code
   generator never emits.  The asm here is where the original's code is not
   BCC output: the CS-relative DS loads, the indexed bank load into DS, the
   mul/add size computation, the bl handle loop and rep stosb.  Plain segment
   loads are C assignments to _DS/_ES, as in HPALLOCH.

   Documented exceptions (pseudo-register reads):
   - _FLAGS&1 at 0038: the carry test (jae over a near jmp) on the size
     computation, which is asm (mul and add) so that end is stored only
     after the test;
   - _AX at 003D: the end offset that computation leaves in AX;
   - _CX at 00FE: the handle's node offset loaded by the asm loop. */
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
extern unsigned char HANDLE_RING_NEWEST;
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
/* Descriptor-bank entry view: 22 bytes (the grow loop's stride); only the
   free-chain link at +10h, the same place as HeapNode.next_free, is used. */
typedef struct HeapDescriptor HeapDescriptor;
struct HeapDescriptor {
    unsigned char leading_fields[0x10];
    HeapDescriptor near *next_free;
    unsigned char trailing_fields[4];
};
extern unsigned int far HEAP_PROGRAM_DS;
extern unsigned char far SWAP_GROW_FILE_ALLOWED;
extern unsigned char far SWAP_EXCHANGE_ALLOWED;
/* Program-DS handle table, read through ES = ACTIVE_HEAP.program_segment. */
extern HeapNode near *HANDLE_RING_NODES[];
extern HeapNode near * near pascal RESIZE_NODE(HeapNode near *block,
    unsigned int end);
extern unsigned int near pascal RH_TRY_FLAG40(HeapNode near *node);

/* Grow the descriptor bank by count entries: resize its block, add the new
   entries to the end of the free chain, zero them and link them in order. */
unsigned int near pascal RH_GROW_DESCRIPTORS(unsigned int count)
{
    HeapDescriptor near *old_end;
    HeapDescriptor near *end;
    HeapDescriptor near *entry;
    unsigned int result;
    result=0;
    old_end=(HeapDescriptor near *)ACTIVE_HEAP.descriptor_block->request_size;
    asm mov ax,count;
    asm mov dx,22;  /* sizeof(HeapDescriptor) */
    asm mul dx;
    asm add ax,old_end;
    if(_FLAGS&1) goto fail;
    end=(HeapDescriptor near *)_AX;
    if((entry=(HeapDescriptor near *)RESIZE_NODE(ACTIVE_HEAP.descriptor_block,
            (unsigned int)end))!=0) {
        ACTIVE_HEAP.descriptor_block=(HeapNode near *)entry;
        entry=(HeapDescriptor near *)ACTIVE_HEAP.descriptor_head;
        if(entry) {
            while(entry->next_free) entry=entry->next_free;
            entry->next_free=old_end;
        } else ACTIVE_HEAP.descriptor_head=(HeapNode near *)old_end;
        /* Clear the new entries, then chain them into the free list. */
        entry=old_end;
        asm push ds;
        asm pop es;
        asm push di;
        asm mov cx,end;
        asm sub cx,entry;
        asm mov di,old_end;
        asm xor ax,ax;
        asm cld;
        asm rep stosb;
        asm pop di;
        for(;entry<end;entry++) entry->next_free=entry+1;
        entry--;
        entry->next_free=0;
        ACTIVE_HEAP.descriptor_count+=count;
    } else {
fail:
        result=0x1001;
    }
    return result;
}

/* Walk the program's handle table (byte index in bl), calling RH_TRY_FLAG40
   on each node flagged 400h until count of them have been tried, then call
   ACTIVE_HEAP.hook_26(-1).  bl starts at HANDLE_RING_NEWEST, is decremented
   before each slot, wraps through 0 to FFh, and the walk ends when it is
   back at HANDLE_RING_NEWEST, so all 256 slots are visited unless the count
   runs out first; empty slots are skipped.
   The first load reads HEAP_DESCRIPTOR_SEGMENTS[0] through the DS it was
   entered with.  The only caller (RH_PREPARE_DESCRIPTORS, at 0215) has
   already set DS to descriptor bank 0, so this assumes bank 0's copy of
   that offset holds the same value as the program's; DGROUP below only
   names the symbol.  DS is not restored here; the caller does it. */
static void near pascal RH_RELEASE_FLAGGED(unsigned int count)
{
    HeapNode near *node;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    _ES=ACTIVE_HEAP.program_segment;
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
    asm mov node,cx;     /* 1.01: asm, so the test reloads bx from node (mov bx,[bp-2]) */
    if(node->flags&0x400) {
        RH_TRY_FLAG40(node);
        if(--count==0) {     /* 1.01: dec word [bp+4]; mov ax,[bp+4] */
            asm add sp,4;     /* drop the saved es and bx */
            goto out;
        }
    }
    asm pop bx;
    asm pop es;
skip:
    asm cmp bl,es:[offset DGROUP:HANDLE_RING_NEWEST];
    asm jne again;
out:
    ACTIVE_HEAP.hook_26(-1);
}

/* Make room for 8 more descriptors than are tracked: pass 0 grows the bank,
   pass 1 calls hook_26(-1) in banks 0-4 whose segment is nonzero (bank 5 is
   skipped; banks 1 and 2 run with SWAP_GROW_FILE_ALLOWED/06FC set to 0/1), pass 2 frees
   flagged handles.  Five passes; passes 3 and 4 only recheck.  What the
   hook does with -1 is not known from this module. */
unsigned int near pascal RH_PREPARE_DESCRIPTORS(void)
{
    /* 1.01: declared in this order (TC 2.01 lays locals out in reverse order:
       pass [bp-1], bank [bp-4], saved_exchange_allowed [bp-5], saved_grow_allowed [bp-6]) */
    unsigned char saved_grow_allowed,saved_exchange_allowed;
    int bank;
    unsigned char pass;
    /* hook_26 is each bank's find-free-space hook (CONV_FIND_FREE_NODE,
       SWAP_MAKE_ROOM, EMS_FIND_FREE_NODE, EXT_FIND_FREE_NODE, a no-op in
       bank 5).  Called with -1, i.e. a request of FFFFh units, they compact
       the whole bank, which merges its free nodes and frees their
       descriptors.  Pass 2 discards nodes flagged 400h (probably overlay
       code) to bank 5 through RH_TRY_FLAG40. */
    pass=0;
    asm push ds;
    while(pass<5) {
        asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
        _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
        if(ACTIVE_HEAP.tracked_nodes+8>ACTIVE_HEAP.descriptor_count) {
            if(pass==0) RH_GROW_DESCRIPTORS(20);
            else if(pass==1) {
                for(bank=0;bank<6;bank++) {
                    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
                    asm mov bx,bank;
                    asm shl bx,1;
                    asm mov cx,word ptr DGROUP:HEAP_DESCRIPTOR_SEGMENTS[bx];
                    asm jcxz next;
                    asm mov ds,cx;
                    if(bank==5) continue;
                    if(bank==1 || bank==2) {
                        saved_grow_allowed=SWAP_GROW_FILE_ALLOWED;
                        saved_exchange_allowed=SWAP_EXCHANGE_ALLOWED;
                        SWAP_GROW_FILE_ALLOWED=0;
                        SWAP_EXCHANGE_ALLOWED=1;
                        ACTIVE_HEAP.hook_26(-1);
                        SWAP_GROW_FILE_ALLOWED=saved_grow_allowed;
                        SWAP_EXCHANGE_ALLOWED=saved_exchange_allowed;
                    } else ACTIVE_HEAP.hook_26(-1);
                next: ;
                }
            } else if(pass==2) RH_RELEASE_FLAGGED(20);
            pass++;
        } else {
            asm pop ds;
            return 0;
        }
    }
    asm pop ds;
    return 0x1001;
}
