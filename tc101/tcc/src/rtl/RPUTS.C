/* target: seg001_RPUTS */
/* opts: -mm -G -O -Z -p -a -u- */
/* Role: run-time library. Entry points: WRITE_STDOUT_STRING, PRINT_USAGE_AND_EXIT. Map of
   all sources: docs/SOURCE-MAP.md. */
/* Overview: WRITE_STDOUT_STRING writes a NUL-terminated string to DOS
   handle 1 (standard output) with RTL_WRITE, adding no newline and
   ignoring errors; roughly fputs(text,stdout) without buffering.  Used for
   the version banner (COMPILER_MAIN_ENTRY), the usage text (PRINT_USAGE_AND_EXIT
   below) and driver messages (DRVLINK).
   1.01: bc20's driver/USAGE.C is the end of this file: PRINT_USAGE_AND_EXIT calls
   WRITE_STDOUT_STRING with push cs; call near (seg001:0481), the compiler's call to a
   far function of the same file. -u- keeps C0.ASM's name C0_TERMINATE for the cdecl
   call (no other cdecl name is in this file). */
#include "DATA.H"
extern unsigned int far pascal STRING_LENGTH(char far *);
extern int far pascal RTL_WRITE(unsigned int,char far *,unsigned int);
void far pascal WRITE_STDOUT_STRING(char far *text)   /* Writes a string to standard output. */
{
    RTL_WRITE(1,text,STRING_LENGTH(text));
}

/* ---- bc20's driver/USAGE.C ---- */
/* Called from COMPILER_MAIN_ENTRY when BCC is started with no arguments. It prints the
   long usage text that begins "Syntax is: TCC [ options ] file[s]" (one string,
   STR_SYNTAX_IS_BCC_OPTIONS) and ends the program with exit status 0 through
   C0_TERMINATE. Nothing else in BCC calls it. 1.01: public (COMPILER_MAIN_ENTRY, in
   another object, calls it far: 9A at seg001:012C). */
#pragma option -G-
extern void far cdecl C0_TERMINATE(int status);
void far pascal PRINT_USAGE_AND_EXIT(void)   /* prints the usage text and exits */
{
    WRITE_STDOUT_STRING(STR_SYNTAX_IS_BCC_OPTIONS);
    C0_TERMINATE(0);
}
