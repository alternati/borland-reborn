/* rputs.c: from tc101/tcc/src/rtl/RPUTS.C (resident, seg001): a 0-terminated string to DOS
   handle 1 (standard output) with RTL_WRITE, no newline added, errors ignored; roughly
   fputs(text, stdout) without buffering.  Used for the banner, the usage text and driver
   messages.

   Carried from bc20/port/src/rtl/rputs.c, TCC.EXE's code being BCC.EXE's (tools/carrylist.py):
   WRITE_STDOUT_STRING (the source the same); the file's other functions are not translated
   yet. */
#include "port.h"
#include "protos.h"

void WRITE_STDOUT_STRING(farptr text)
{
    RTL_WRITE(1, text, STRING_LENGTH(text));
}
