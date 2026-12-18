/* config.c: from tc101/tcc/src/driver/CONFIG.C (overlay ovr108): READ_CONFIG_AND_ARGS, called
   once from RMAIN13C after @response files are expanded, applies every option TCC will use, in
   this order: 1. Finds the directory TCC.EXE was started from (DOS 3+ stores the program's
   full path after the environment strings) and sets PCH_FILE_NAME, the default precompiled
   header file TCDEF.SYM: in the current directory if it exists there, else in TCC.EXE's
   directory.  2. Pre-scans the leading options: "+file" names another configuration file
   (C53_OPTION_PATH, TURBOC.CFG by default); -I and -L are applied now (pass 65535) so their
   directories come before those of the configuration file.  3. Reads the configuration file
   (current directory, then TCC.EXE's directory; a file named with + must exist) into a pool
   segment and applies each word as an option (pass 1).  BCC_LINE_READ hands out one word at a
   time; ';' starts a comment.  4. Applies the leading command-line options again, all but
   -I/-L (pass 0), so they win over the file.  5. Checks options that appear between file
   names: only -Yo, -Yo-, -v, -v-, -vi and -vi- are allowed there.  A bad option is fatal
   (FILE_FATAL), naming "command line" or "configuration file".  At the end the warning
   switches are saved as the defaults each compile starts from.

   Carried from bc20/port/src/driver/config.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_LINE_READ (the source the same); the file's other functions are
   not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   FILE_FATAL (the source the same). */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#undef PCH_FILE_NAME
#undef C53_OPTION_PATH

/* the next character of the configuration text */
static i16 next_char(void)
{
    return SB(MK_FP(BCC_LINE_SEGMENT, BCC_LINE_OFFSET++));
}

/* copies the next blank-separated word of the configuration text (BCC_LINE_SEGMENT at
   BCC_LINE_OFFSET) into out and returns 1; returns -1 at the end of the text.  A word
   starting with ';' begins a comment to the end of the line.  When the ^Z end mark is read
   the offset is stepped back, so later calls see it again */
i16 BCC_LINE_READ(farptr out)
{
    i16 ch;
    for (;;) {
        do
            ch = next_char();
        while ((CTYPE(ch) & 1) || ch == 13);
        if (ch == 0 || ch == 26)
            return -1;
        if (ch != ';')
            break;
        while (ch && ch != 10 && ch != 26)
            ch = next_char();
        if (ch == 26)
            --BCC_LINE_OFFSET;
    }
    do {
        B(out) = (u8)ch;
        out = fp_add(out, 1);
        ch = next_char();
    } while (!(CTYPE(ch) & 1) && ch && ch != 13 && ch != 26);
    if (ch == 26)
        --BCC_LINE_OFFSET;
    B(out) = 0;
    return 1;
}


/* reports "Incorrect <where> option: <option>" (first = "command line" or "configuration
   file", second = the option) and exits with status 1 */
void FILE_FATAL(farptr first, farptr second)
{
    OPTION_ERROR_LIMIT = 0;
    REPORT_ERROR(MSG_INCORRECT_OPTION, first, second);
    SHUTDOWN_HEAP_BANKS();
    EXIT(1);
}
