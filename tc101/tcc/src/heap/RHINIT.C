/* target: seg002_RHINIT */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -B -a */
/* 1.01: Turbo C 2.01 -B (les bx for the far hook copy, mov dx,2; xor ax,ax for 20000h, xor ax,ax pushed twice for the null far pointer) */
/* Role: far-memory heap: INIT_HEAP, the heap's start-up entry (banks, handle-item pages,
   hooks). Entry points: INIT_HEAP. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: INIT_HEAP is the far entry that INIT_MEMORY_MANAGER (MEMINIT.C)
   calls once at start-up; see HEAPMAIN.C's overview for the heap itself.
   start_seg..end_seg are the paragraphs given to bank 0, count the size of a
   handle-item page, hook the status hook (OUT_OF_MEMORY_HANDLER), and extra,
   when not 0, the path of a swap file for bank 1.  60 (3Ch) descriptors are
   made to begin with.  The detailed notes follow; the routines at 32F0,
   3911, 37C2 and 469F that they mention are now source: INIT_MAIN_HEAP and
   INIT_SWAP_BANK (HEAPMAIN.C), INIT_NULL_BANK (EMSBANK.C), and __OVRINIT,
   which starts the overlay manager. */
/* CODE_2:2CAF..2D67 (no listing; the old linkgroup gap LG003),
   INIT_HEAP: heap start-up.  It clears HEAP_DEFAULT_OWNER_TAG, installs the
   caller's status hook (HEAP_HOOK_CALLSITE), records the CPU type in
   HEAP_CPU_TYPE, then sets up the heap in the paragraphs start_seg..end_seg
   through the CODE_2 routines at 32F0, 3911, 37C2 and 469F (__OVRINIT),
   not yet source.  Returns 0, or 1002h on failure.

   CPU probe (inline asm): 1 = 8086/88, 80186/188 or V20/V30 (push sp
   pushes the new SP), 2 = 286, 3 = 386 or later.  A 286 is told from a 386 by running "mov eax,ebx"
   with the invalid-opcode vector (int 6) pointed at trap; there, "add sp,6"
   drops the interrupt frame.  On a 386 the instruction runs, CPU_TYPE is
   raised again and "sub sp,6" balances the same add.  DS is CS while the
   handler is installed; the 386 path reloads it from cs:HEAP_PROGRAM_DS,
   the 286 path gets it back from the final pop ds.  The vector is restored
   either way.  The store of 1 is in asm: TASM gives it the nop that follows
   at 2CCF (a forward-referenced extern whose size it does not yet know). */
#include <dos.h>
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code); the
   declarations below are this file's own (from RHHEAP.H and DATA.H), since a Turbo C
   2.01 source keeps CR LF and cannot include the shared LF headers. */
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
extern unsigned char HEAP_CPU_TYPE;
extern unsigned int far HEAP_PROGRAM_DS;
extern unsigned int near pascal INIT_MAIN_HEAP(unsigned int start_seg,
    unsigned int end_seg,unsigned int descriptors,unsigned int count);
extern void near pascal INIT_NULL_BANK(void);
extern void near pascal INIT_SWAP_BANK(unsigned int bank,unsigned long size,
    void far *area);
extern unsigned int far pascal __OVRINIT(unsigned int start_seg,
    unsigned int end_seg,void far *table);   /* table 0: its default */

/* 1.01: no _loadds (Turbo C 2.01 has none): DS is loaded and restored in asm, and the
   result is left in AX for it */
unsigned int far pascal INIT_HEAP(unsigned int start_seg,
    unsigned int end_seg,unsigned int count,HeapHookCallsite hook,void far *extra)
{
    asm push ds
    asm mov ax,DGROUP
    asm mov ds,ax
    HEAP_DEFAULT_OWNER_TAG=0;
    HEAP_HOOK_CALLSITE=hook;
    asm mov DGROUP:HEAP_CPU_TYPE,1;
    asm push sp;
    asm pop ax;
    asm cmp ax,sp;
    asm jne probed;
    asm inc byte ptr DGROUP:HEAP_CPU_TYPE;
    asm push ds;
    asm mov ax,3506h;
    asm int 21h;
    asm push es;
    asm push bx;
    asm push cs;
    asm pop ds;
    asm mov dx,offset trap;
    asm mov ax,2506h;
    asm int 21h;
    asm pushf;
    asm .386;               /* for the probe instruction only */
    asm mov eax,ebx;
    asm .8086;
    asm mov ds,word ptr cs:HEAP_PROGRAM_DS;
    asm inc byte ptr DGROUP:HEAP_CPU_TYPE;
    asm sub sp,6;
    asm trap label near;
    asm add sp,6;
    asm popf;
    asm pop dx;
    asm pop ds;
    asm mov ax,2506h;
    asm int 21h;
    asm pop ds;
probed:
    HEAP_STATUS=0x1002;
    if(INIT_MAIN_HEAP(start_seg,end_seg,0x3c,count)) goto failed;
    INIT_NULL_BANK();
    if(extra) INIT_SWAP_BANK(1,0x20000UL,extra);
    if(__OVRINIT(start_seg,end_seg,(void far *)0)) {
failed:
        _AX=0x1002;
    } else
        _AX=0;
    asm pop ds
}
