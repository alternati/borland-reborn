/* target: seg005_R5SETBLK */
/* opts: -mm -G -O -Z -p -Y -B -TjNOSMART -a */
/* Role: run-time library: SET_PROGRAM_TOP resizes BCC's memory block (DOS 4Ah, or the DOS
   extender's call) so the program ends at a paragraph. Entry points: SET_PROGRAM_TOP. Map
   of all sources: docs/SOURCE-MAP.md. */
/* Overview: SET_PROGRAM_TOP is the memory-resize step behind EXECMEM.C,
   roughly the C library's setblock on BCC's own block.  top is an absolute
   paragraph address; the DOS path turns it into a size from PROGRAM_PSP,
   the extender path into a byte count from EXTENDER_BASE.  A failed resize
   is how callers find out how much memory there is: RESTORE_MEMORY_AFTER_EXEC
   asks for top FFFFh on purpose and uses the answer. */
/* Segment 05C5:0170..01D1 (CODE_5, through CODE_6:0001), BCC's own C with
   inline assembly (BC 2.0, -Y like the overlay modules: hence the
   inc bp / dec bp around the frame), called near by EXECMEM.C:
     unsigned near pascal SET_PROGRAM_TOP(unsigned top)
   Resizes the program's memory so it ends at paragraph top.  Under DOS (the
   byte at DS:001A is not 8) it uses DOS 4Ah on the PSP and on failure
   returns the largest possible top (PSP + the size DOS offers).  Under the
   DOS extender it uses int 21h AX=E905h (handle DS:001B, size in bytes in
   CX:DX from the base paragraph DS:001D) and on failure returns the size it
   offers in paragraphs.  0 means success; both successes share one
   `xor ax,ax` through -O's tail merging. */
#include "DATA.H"
#pragma inline
/* Resizes BCC's memory block to end at paragraph top; returns 0, or on failure how much memory is on offer. */
unsigned int near pascal SET_PROGRAM_TOP(unsigned int top)
{
    /* 1.01: no DOS extender: only the DOS 4Ah path, with no DOS_HOST_MODE
       test before it; the function ends after its return 0 (ret 2 at 0174h). */
    asm mov es,word ptr DGROUP:PROGRAM_PSP
    asm mov ax,top
    asm sub ax,word ptr DGROUP:PROGRAM_PSP
    asm mov bx,ax
    asm mov ah,4Ah
    asm int 21h
    asm jnc dos_ok
    return _BX+PROGRAM_PSP; /* DOS offers BX paragraphs (documented pseudo-register read) */
dos_ok:
    return 0;
}
