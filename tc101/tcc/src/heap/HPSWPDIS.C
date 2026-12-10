/* target: seg002_RH38C7 */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* Role: far-memory heap: DISCARD_SWAP_BANK closes and deletes a swap-file bank. Entry
   points: DISCARD_SWAP_BANK. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: closes a swap-file bank's file and deletes it.  A swap bank's
   record keeps the file handle in page_segment and the far pointer to the
   file's path at +34h (where other banks have overlay_size/overlay_reserve), set by
   INIT_SWAP_BANK.  Called by SWAP_PREPARE_FILE when the file cannot be grown
   and by SHUTDOWN_HEAP_BANKS.  The caller clears the bank's
   HEAP_DESCRIPTOR_SEGMENTS entry when needed. */
/* Complete reconstruction of original0094:38C7..38FB/full52.
   Only the actual DS save/select/restore uses hardware interoperation. */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TOOLCHAIN.md Experiment 4: only it gives these bytes,
   e.g. the locals in reverse order of declaration); the declarations below are this
   file's own (RHHEAP.H's HeapNode and HeapControl, DATA.H's HEAP_DESCRIPTOR_SEGMENTS),
   since a Turbo C 2.01 source keeps CR LF and cannot include the shared LF headers. */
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
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];
typedef void far *CleanupAddress;
extern void near pascal RH_DOS_CLOSE(unsigned int handle);
extern void near pascal RH_DOS_DELETE(CleanupAddress address);
/* Closes and deletes the file of swap-file bank bank. */
void near pascal DISCARD_SWAP_BANK(unsigned int bank)
{
    CleanupAddress address;
    asm push ds;
    _DS=HEAP_DESCRIPTOR_SEGMENTS[bank];
    address=*(CleanupAddress near *)&ACTIVE_HEAP.overlay_size;
    RH_DOS_CLOSE(ACTIVE_HEAP.page_segment);
    asm pop ds;
    RH_DOS_DELETE(address);
}
