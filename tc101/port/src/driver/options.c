/* options.c: from tc101/tcc/src/driver/OPTIONS.C (overlay ovr100): the command-line option
   machinery and the per-file compile entry.  Options: APPLY_OPTION is called for every option
   word (without its '-') from the configuration file and the command line.  It walks
   COMMAND_OPTION_TABLE, a table of 8-byte Option rows (letter, level, near handler, near
   variable, value) kept in the data segment; every row whose letter matches the first
   character and whose level allows the current SESSION_PHASE calls its handler with the rest
   of the word.  Handlers: on/off flags (HANDLE_FLAG_OPTION and its negated twin), fixed
   values, numbers, strings, warning switches (-w), name lists (-T for TASM), -P (C++ and the
   default extension), -l (linker switches), -D/-U macros, -I/-L directories, and
   EMS/extended-memory limits.  A row with HANDLE_SUBTABLE_OPTION points to a second table for
   two-letter options.  The option bytes most rows change lie in OPTION_BLOCK (90h bytes);
   "-x." keeps one of them past the end of the compile (in SAVED_OPTION_BLOCK) and is allowed
   only inside a compile, probably for #pragma option.  The handlers are near code in this
   module, called through the rows.  Compile: COMPILE_ONE_FILE compiles one .c/.cpp file with
   setjmp-style error recovery (C45_SETJUMP on ERROR_JUMP_BUFFER).  Fatal errors and the error
   limit long-jump back with code 2.  Code 3 (MODE_FALLBACK(3), raised when inline assembly or
   a precompiled header needs it) restarts the compile writing assembly and running TASM.
   Options changed during a compile are undone afterwards by copying SAVED_OPTION_BLOCK back.
   Also here: the list of source file names of a compile (RECORD_SOURCE_NAME), the -D macro
   list (ADD/REMOVE_COMMAND_LINE_MACRO, DEFINE_COMMAND_LINE_MACROS) and the include-file search
   (OPEN_INCLUDE_FILE).

   Carried from bc20/port/src/driver/options.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_SET_OPTION_LIBRARY_PATH, DISPATCH_OPTION_TABLE, IGNORE_OPTION,
   MODE_FALLBACK, SET_OPTION_VALUE, UNDEFINE_MACRO_OPTION (the source the same); the file's
   other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "setjump.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#undef INCLUDE_OPTION_TEXT_PTR
#define SESSION_PHASE SW(SESSION_PHASE_P)

/* an option row (a DS offset): letter, level, near handler, near variable, value */
#define ROW_LETTER(o) SB(DSPTR(o))
#define ROW_LEVEL(o) SB(DSPTR((o) + 1))
#define ROW_HANDLER(o) W(DSPTR((o) + 2))
#define ROW_VARIABLE(o) W(DSPTR((o) + 4))
#define ROW_VALUE(o) W(DSPTR((o) + 6))
#define VARIABLE_BYTE(o) SB(DSPTR(ROW_VARIABLE(o)))

/* abandons the current compile: long-jumps to COMPILE_ONE_FILE with code mode (3 to
   restart the compile through the assembler) */
void MODE_FALLBACK(u16 mode)
{
    C45_LONGJUMP(ERROR_JUMP_BUFFER_P, (i16)mode);
}

/* runs every row of the table option whose letter is argument[0] and whose level is at
   least SESSION_PHASE (so options with a low level are refused inside a compile).  Returns
   0 as soon as a handler refuses, else 1 if any row matched, 0 if none did */
i16 DISPATCH_OPTION_TABLE(u16 option, farptr argument)
{
    i16 found = 0;
    for (; ROW_HANDLER(option) != 0; option += 8)
        if (ROW_LETTER(option) == SB(argument) && ROW_LEVEL(option) >= SESSION_PHASE) {
            if (!(i16)CALL_NEAR("OPTIONS", ROW_HANDLER(option), A16(option), A32(fp_add(argument, 1))))
                return 0;
            found = 1;
        }
    return found;
}

/* stores the row's fixed value into its byte variable (for example a memory model) */
i16 SET_OPTION_VALUE(u16 option, farptr argument)
{
    (void)argument;
    VARIABLE_BYTE(option) = (i8)ROW_VALUE(option);
    return 1;
}

i16 IGNORE_OPTION(u16 option, farptr argument)
{
    (void)option;
    (void)argument;
    return 1;
}

/* -Uname: removes name from the -D list */
i16 UNDEFINE_MACRO_OPTION(u16 option, farptr argument)
{
    (void)option;
    REMOVE_COMMAND_LINE_MACRO(argument);
    return 1;
}

/* -L dirs: adds the directories to SEARCH_LIST, used by FIND_FILE */
i16 BCC_SET_OPTION_LIBRARY_PATH(u16 option, farptr argument)
{
    (void)option;
    BCC_ADD_PATHS(argument, SEARCH_LIST_P);
    return 1;
}
