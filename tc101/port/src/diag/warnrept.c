/* warnrept.c: from tc101/tcc/src/diag/WARNREPT.C (resident seg004): REPORT_WARNING prints a
   warning like REPORT_ERROR prints an error, but only when that warning is switched on
   (WARNING_SWITCH_STATE: one signed byte for each warning number from 310 on).  Warnings
   count in DIAGNOSTIC_COUNT only, so DIAGNOSTIC_COUNT minus ERROR_COUNT is the number of
   warnings.  When a warning limit is set (OPTION_WARNING_LIMIT, the -g option) and reached,
   message 60 "Too many error or warning messages" is printed as an error and the compile of
   the file ends through a long jump with code 2 to ERROR_JUMP_BUFFER.  The printf arguments
   are the block at arguments (variadic.h).

   Stage 10e carries it from bc20/port/src/diag/warnrept.c, TCC.EXE's code being close to
   BCC.EXE's (carry.tsv: similar).

   1.01: the switch states are read 310 bytes before WARNING_SWITCH_STATE, indexed by the
   message number (2.0's WARNING_ENABLED_TABLE starts 333 lower: 1.01's warnings are numbered
   23 lower); the message is 60 (2.0: 61). */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "msg.h"
#include "variadic.h"

#define ERROR_COUNT SW(ERROR_COUNT_P)
#define DIAGNOSTIC_COUNT SW(DIAGNOSTIC_COUNT_P)

void REPORT_WARNING_ARGS(u16 error, farptr arguments)
{
    if (!SB(fp_add(WARNING_SWITCH_STATE_P, (i16)(error - 310))))
        return;
    BCC_FORMAT_DIAGNOSTIC(STR_WARNING_P, arguments, error);
    ++DIAGNOSTIC_COUNT;
    if (OPTION_WARNING_LIMIT && (i16)OPTION_WARNING_LIMIT <= (i16)(DIAGNOSTIC_COUNT - ERROR_COUNT)) {
        BCC_FORMAT_DIAGNOSTIC(STR_ERROR_P, arguments, MSG_TOO_MANY_MESSAGES);
        ++ERROR_COUNT;
        C45_LONGJUMP(ERROR_JUMP_BUFFER_P, 2);
    }
}

void report_warning_v(u16 error, const DosArg *args)
{
    u16 mark = scratch_mark();
    REPORT_WARNING_ARGS(error, dos_argument_block(args));
    scratch_release(mark);
}
