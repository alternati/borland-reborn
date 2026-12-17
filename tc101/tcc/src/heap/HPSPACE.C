/* target: seg002_R36F7 */
/* opts: -mm -G -O -Z -p -r- -B -a */
/* 1.01: Turbo C++ 1.01 (_loadds), through TASM with its default SMART mode, not
   -TjNOSMART: TCC.EXE has the short and dx,0Fh (83 E2 0F); NOSMART gives 81 E2 0F 00,
   from asm and from C (_DX&=0x0F) alike.  HPOWNTAG.C needs NOSMART for its lea. */
/* Role: far-memory heap: HEAP_SPACE_BELOW_LIMIT returns the heap space still available
   below the limit. Entry points: HEAP_SPACE_BELOW_LIMIT. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: far entry for the compiler: how many bytes of bank 0 are free or
   could be freed by moving out or discarding reclaimable (tracked) blocks,
   less the 400h reserve overlay_reserve. */
/* seg002:2818, 0x27 bytes, HEAP_SPACE_BELOW_LIMIT: the heap space still available below the
   memory limit, in bytes: (free_size + tracked_size - overlay_reserve) * 16 as a long.  The
   paragraphs-to-bytes conversion is inline asm (rol by 4, then split into DX:AX), not the
   compiler's long-shift helper, so the value is left in DX:AX by asm: a documented
   exception (fall-off-end).  DS is bank 0 (HEAP_DESCRIPTOR_SEGMENTS[0]) there, so the
   DGROUP: overrides only give the field offsets.  Callers declare it long (FLOWBLK,
   SYMSCANC). */
#include "RHHEAP.H"
#include "DATA.H"
/* Returns, in bytes, the bank-0 space free or reclaimable, less the 400h reserve. */
long far pascal _loadds HEAP_SPACE_BELOW_LIMIT(void)
{
    _DS=HEAP_DESCRIPTOR_SEGMENTS[0];
    asm mov ax,word ptr DGROUP:ACTIVE_HEAP.free_size;
    asm add ax,word ptr DGROUP:ACTIVE_HEAP.tracked_size;
    asm sub ax,word ptr DGROUP:ACTIVE_HEAP.overlay_reserve;
    asm mov cl,4;
    asm rol ax,cl;
    asm mov dx,ax;
    asm and ax,0FFF0h;
    asm and dx,0Fh;
}
