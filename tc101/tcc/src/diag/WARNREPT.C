/* target: seg004_R5BED */
/* opts: -mm -G- -O -Z -p -a */
/* Role: diagnostics: REPORT_WARNING prints a warning when that warning is enabled, counts
   it, and stops the compile when the warning limit is reached. Entry points:
   REPORT_WARNING. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: REPORT_WARNING prints "Warning file line: message" for message number
   error, but only when that warning is switched on (WARNING_ENABLED_TABLE, indexed by
   message number). Warnings count in DIAGNOSTIC_COUNT only, so DIAGNOSTIC_COUNT minus
   ERROR_COUNT is the number of warnings. When a warning limit is set
   (OPTION_WARNING_LIMIT, the -g option) and reached, message 61 "Too many error or
   warning messages" is printed as an error and the compile of the file ends through a
   long jump with code 2 to ERROR_JUMP_BUFFER (COMPILE_ONE_FILE in OPTIONS.C). */
/* 1.01: compiled without -u-: TCC.EXE's callers (RTL.H's cdecl prototype, built with
   underscores) call _REPORT_WARNING.  Message 61 is 60 in 1.01 (mov ax,3Ch).  The
   enabled test reads [si+5ECAh], which is WARNING_SWITCH_STATE (DS:6000) minus 310
   (bc20: 643Ah - 333, its WARNING_ENABLED_TABLE at 62EDh; 1.01's warnings are 23
   lower): the switch states indexed by message number, as signed chars (cbw). */
#include "DATA.H"
#include "MSG.H"
extern int DIAGNOSTIC_COUNT,ERROR_COUNT;
extern unsigned char ERROR_JUMP_BUFFER[];
extern void near pascal BCC_FORMAT_DIAGNOSTIC(char far *,void far *,unsigned int);
extern void far pascal C45_LONGJUMP(void far *,int);
void far cdecl REPORT_WARNING(unsigned int error,...)   /* prints and counts an enabled warning */
{
    char far *arguments;
    register unsigned int code=error;
    /* 1.01: see above; match: [code-310] compiles to more code */
    if(!((signed char *)WARNING_SWITCH_STATE-310)[code]) return;
    arguments=(char far *)&error+sizeof(error);
    BCC_FORMAT_DIAGNOSTIC(STR_WARNING,arguments,code);
    ++DIAGNOSTIC_COUNT;
    if(OPTION_WARNING_LIMIT && (int)OPTION_WARNING_LIMIT<=DIAGNOSTIC_COUNT-ERROR_COUNT) {
        BCC_FORMAT_DIAGNOSTIC(STR_ERROR,arguments,MSG_TOO_MANY_MESSAGES);
        ++ERROR_COUNT;
        C45_LONGJUMP(ERROR_JUMP_BUFFER,2);
    }
}
