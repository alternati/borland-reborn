/* target: seg002_RH1B1C */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -a */
/* 1.01: Turbo C 2.01 without -r- (node in SI; mov si,ax; mov ax,si) */
/* Role: far-memory heap: POOL_INIT allocates a pool's bank-0 block and keeps its segment in
   the pool's handle word. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: far entry that allocates a bank-0 block of request bytes for a
   pool whose handle word is *output (for example &MALLOC_POOL_SEG): the
   block's segment is written there and kept up to date by the heap when the
   block moves.  It does not fill in a pool record's
   capacity, used or free-list words; POOLS.C does that.  It first makes sure
   there are spare descriptors.  When there is no room the status hook is
   called with (1, 100h) and the allocation retried if it frees memory;
   otherwise HEAP_STATUS is set to 1000h, the hook called with (1, 1000h) and
   1000h returned.  Returns 0 on success. */
/* Complete126-byte resident0094:1B1C..1B9A reconstruction.
   The scoped bounded-prefix verifier proves the genuine late CS load's
   reference. Hardware segment selection remains explicit below. */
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
/* Unowned invocation view of the runtime slot at programDS:5EA8.
   This describes the CALLER'S physical protocol, not the C declaration of
   the installed callback: push domain then status, no caller argument pop.
   A handler that returns normally must restore the pre-argument stack.
   The known installed CDECL handler instead terminates/unwinds nonlocally.
   Keep its actual CDECL declaration unchanged; no compatible ordinary
   returning function-pointer conversion is claimed by this target-C view. */
typedef void (far pascal *HeapHookCallsite)(unsigned int domain,
                                         unsigned int status);
/* Proposed neutral unowned identity only. A future control must infer
   DS:5EA8 from the original operand and reconcile storage/installer views.
   No object is defined or initialized by this declaration. */
extern HeapHookCallsite HEAP_HOOK_CALLSITE;
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
extern unsigned int MALLOC_POOL_SEG;
extern unsigned int far HEAP_PROGRAM_DS;
/* Existing real program-data byte supplies only its fixed segment here;
   this body neither reads it nor depends on its value or offset. */
extern unsigned char far SWAP_GROW_FILE_ALLOWED;
/* Descriptive identity for the genuine near no-argument0138 body.
   It is not the unrelated RHCYCLE entry at000F; no address seed is added. */
extern unsigned int near pascal RH_PREPARE_DESCRIPTORS(void);
extern HeapNode near * near pascal HEAP_ALLOC_NODE(unsigned int request);
extern unsigned int near pascal RH_UPDATE_NODE_ADDRESS(HeapNode near *node,
    unsigned char mode);
/* Allocates a bank-0 block of request bytes whose segment the heap keeps in *output; returns 0, or 1000h. */
/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and both
   exits leave the result in AX for it */
static unsigned int far pascal POOL_INIT(unsigned int far *output,
    unsigned int request)
{
    HeapNode near *node;
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    if(RH_PREPARE_DESCRIPTORS())
        goto failed;
retry:
    HEAP_STATUS=0;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    if((node=HEAP_ALLOC_NODE(request))) {
        ((struct HeapOutputNodeView near *)node)->output=output;
        RH_UPDATE_NODE_ADDRESS(node,1);
        _AX=0;
        goto done;
    }
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    HEAP_HOOK_CALLSITE(1,0x100);
    if(HEAP_STATUS==0)
        goto retry;
failed:
    asm mov ax,DGROUP
    asm mov ds,ax
    HEAP_STATUS=0x1000;
    HEAP_HOOK_CALLSITE(1,0x1000);
    _AX=0x1000;
done:
    asm pop ds
    return _AX;
}
