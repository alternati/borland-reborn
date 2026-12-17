/* drvlink.c: from tc101/tcc/src/driver/DRVLINK.C (overlay ovr106): the resident-side driver
   that turns TCC's command line into work, used by RMAIN13C after all options are read.  -
   EXPAND_RESPONSE_FILES (start-up) replaces each @file argument by the words in that file
   (blank-separated; a ';' starts a comment to the end of the line).  The file is read whole
   into one MALLOC block, words are cut out in place (BCC_READ_FILE counts them) and a new argv
   vector is built.  - PROCESS_FILE_ARGUMENT is called for each file argument.  It adds the
   default source extension when the name has none, expands wildcards (EXPAND_WILDCARDS) and
   calls LG0A1 for every matching file, which prints "name:" and compiles the file (.c/.cpp) or
   assembles it (.asm, PATH_PROCESS); .obj files are only noted.  The first file also gives the
   name of the .exe (LINK_OUTPUT_NAME) unless one is already set.  - PATH_PROCESS builds a TASM
   command line from the memory model, calling convention, float and debug options and every -T
   argument (ARGUMENT_LIST), and runs TASM.  - RUN_LINKER writes the TLINK response file
   TURBOC.$LN through the buffered output file: start-up object, object files with /o and /v
   switches where -Yo or -v change between files, the .exe name, the linker switches collected
   from -l options, then the libraries, and runs "tlink @turboc.$ln".  Errors here set
   COMPILE_FAILED, which makes RUN_LINKER skip the link and TCC exit with status 1.  The
   wildcard walk takes a near function pointer to its callback (LG0A1, FILE_APPEND_CALLBACK,
   C51_EMIT_PATH_CALLBACK: their offsets in this module).

   Carried from bc20/port/src/driver/drvlink.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): FATAL_EXIT, NESTING_CHECK, PUT_PATH, PUT_STRING, SLASH_FIX,
   STRIP_EXTENSION (the source the same); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "setjump.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#undef OPTION_OUTPUT_DIR
#undef OPTION_OBJECT_NAME
#undef LINK_OUTPUT_NAME
#undef TASM_PROGRAM_NAME

/* writes text to the open output file (here the TLINK response file) */
void PUT_STRING(farptr text)
{
    for (; SB(text) != 0; text = fp_add(text, 1))
        OUTPUT_CHAR(SB(text));
}

/* turns every '/' of path into '\' */
void SLASH_FIX(farptr path)
{
    for (; SB(path) != 0; path = fp_add(path, 1))
        if (SB(path) == '/')
            B(path) = '\\';
}

/* writes a file name with '/' turned into '\' */
void PUT_PATH(farptr path)
{
    SLASH_FIX(path);
    PUT_STRING(path);
}

/* removes the extension of path in place by writing 0 over the first '.', if the name has
   an extension (a '.' in a directory name would cut there) */
void STRIP_EXTENSION(farptr path)
{
    if (FNSPLIT(path, 0, 0, 0, 0) & 2)
        B(STRING_FIND_CHAR(path, '.')) = 0;
}

/* reports message number error (limits set to 0 so it always shows) and exits with 1 */
void FATAL_EXIT(i16 error)
{
    OPTION_ERROR_LIMIT = 0;
    OPTION_WARNING_LIMIT = 0;
    REPORT_ERROR(error);
    EXIT(1);
}

/* counts calls; every 200th call makes a DOS "check input status" call (int 21h, AH=0Bh),
   which lets DOS see Ctrl-C/Ctrl-Break during long work */
void NESTING_CHECK(void)
{
    BREAK_POLL_COUNTER++;
    if (BREAK_POLL_COUNTER > 200) {
        DOS_CALL_AH(11, 0, 0);
        BREAK_POLL_COUNTER = 0;
    }
}
