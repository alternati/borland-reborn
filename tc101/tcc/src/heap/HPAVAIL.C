/* target: seg002_RH0D8E */
/* compiler: TC201 */
/* opts: -mm -G -O -Z -p -r- -a */
/* 1.01: Turbo C 2.01 with -r- (sub sp,2; difference at [bp-2]) */
/* Role: far-memory heap: RH_AVAILABLE_SPACE returns the free space in the active heap,
   probably less a reserve kept for overlay code nodes. Entry points: RH_AVAILABLE_SPACE.
   Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: RH_AVAILABLE_SPACE returns the free space of the active bank in
   units, as the allocators and RECLAIM_FOR_SPACE judge it.  overlay_size is the
   total size of nodes flagged 400h (probably overlay code) and overlay_reserve the
   reserve kept for them (C31_SET_MEMORY_LIMIT).  While they use less than the
   reserve, the shortfall is held back from other allocations and bank_flags &
   40h is set; an allocation for a 400h node (bank_flags & 1, set by
   ALLOC_BANK0_NODE) may use it all. */
/* 1.01: compiled by Turbo C 2.01 (TC201-only bytes: see the notes in the code) */
#include "RHHEAP.H"
unsigned int near pascal RH_AVAILABLE_SPACE(void)   /* Returns the active bank's free space in units, less any reserve held back for 400h nodes. */
{
    int difference=ACTIVE_HEAP.overlay_size-ACTIVE_HEAP.overlay_reserve;
    if(difference<0) {
        /* 1.01: |= and &= (or byte [5],40h; and byte [5],0BFh), and a reserve-held
           bank falls through to the common return (test byte [5],1; jne) */
        ACTIVE_HEAP.bank_flags|=0x40;
        if(!(ACTIVE_HEAP.bank_flags&1))
            return ACTIVE_HEAP.free_size+difference;
    } else
        ACTIVE_HEAP.bank_flags&=~0x40;
    return ACTIVE_HEAP.free_size;
}
