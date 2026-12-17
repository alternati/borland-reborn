/* target: seg005_R5SETBLK */
/* opts: -mm -G -O -Z -p -Y -B -TjNOSMART -a */
/* Role: run-time library: SET_PROGRAM_TOP resizes TCC's memory block (DOS 4Ah) so the
   program ends at a paragraph. Entry points: SET_PROGRAM_TOP. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: SET_PROGRAM_TOP is the memory-resize step behind EXECMEM.C, roughly the C
   library's setblock on TCC's own block.  top is an absolute paragraph address, turned into
   a size from PROGRAM_PSP.  A failed resize is how callers find out how much memory there
   is: RESTORE_MEMORY_AFTER_EXEC asks for top FFFFh on purpose and uses the answer. */
/* seg005:0151, 0x26 bytes, TCC's own C with inline assembly (Turbo C++ 1.01, -Y like the
   overlay modules: hence the inc bp / dec bp around the frame), called near by EXECMEM.C:
   unsigned near pascal SET_PROGRAM_TOP(unsigned top) Resizes the program's memory so it
   ends at paragraph top, with DOS 4Ah on the PSP.  Returns 0, or on failure the largest
   possible top (PSP + the size DOS offers). */
#include "DATA.H"
#pragma inline
/* Resizes TCC's memory block to end at paragraph top; returns 0, or on failure how much
   memory is on offer. */
unsigned int near pascal SET_PROGRAM_TOP(unsigned int top)
{
    /* 1.01: only DOS 4Ah; 2.0 has a second path here for its DOS extender. */
    asm mov es,word ptr DGROUP:PROGRAM_PSP
    asm mov ax,top
    asm sub ax,word ptr DGROUP:PROGRAM_PSP
    asm mov bx,ax
    asm mov ah,4Ah
    asm int 21h
    asm jnc dos_ok
    return _BX+PROGRAM_PSP; /* DOS offers BX paragraphs (a pseudo-register read) */
dos_ok:
    return 0;
}
