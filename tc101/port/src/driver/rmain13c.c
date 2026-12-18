/* rmain13c.c: from tc101/tcc/src/driver/RMAIN13C.C (resident, seg001): LINE_HOOK is where TCC
   stops after a Ctrl-Break (the handler only sets CTRL_BREAK_SEEN; the lexer and two long code
   generator loops test it at points where the data is consistent): the Ctrl-C cleanup
   (RCTRL23), then EXIT(100h), whose low byte 0 is the DOS exit code.  EXIT restores the
   Ctrl-Break vector saved at start-up and ends the program through C0_TERMINATE (DOS 4Ch with
   the status's low byte); unlike the C library's exit it runs no atexit functions and flushes
   nothing.  (bc20/port/src/rtl/rinit.c translates 2.0's RINIT.C and REXIT09F.C.)

   Carried from bc20/port/src/rtl/rinit.c, TCC.EXE's code being BCC.EXE's (tools/carrylist.py):
   LINE_HOOK (the source the same); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EXIT (the same but for names and constants).

   1.01: EXIT sets the vector with RTL_SETVECT: 1.01 has no RVECSET wrapper;
   SAVED_INT1B_VECTOR is TCC's (DS:58A2; bc20/port's C named BCC's 5C9E). */
#include "port.h"
#include "data.h"
#include "protos.h"

void LINE_HOOK(void)
{
    RCTRL23();
    EXIT(0x100);
}


void EXIT(i16 status)
{
    RTL_SETVECT(0x1B, SAVED_INT1B_VECTOR);   /* 1.01: no RVECSET wrapper */
    C0_TERMINATE(status);
}
