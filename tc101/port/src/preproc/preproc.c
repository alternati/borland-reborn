/* preproc.c: from tc101/tcc/src/preproc/PREPROC.C (overlay ovr102): skipping comments in the
   input buffer.

   The original is hand-written assembly inside a C file.  The input buffer is the segment in
   the handle word that INPUT_BUFFER points to; INPUT_INDEX and INPUT_LIMIT are offsets in it.
   When the buffer runs out, INPUT_REFILL refills it and returns the next character, and
   scanning goes on with that character.  An end-of-file byte (1Ah) inside a comment is error
   41, "Unexpected end of file in comment started on line %d", with the line the comment began
   on; the input position is then left as it was before the comment.

   Carried from bc20/port/src/lexer/comment.c, bc20/port/src/preproc/preproc.c, TCC.EXE's code
   being BCC.EXE's (tools/carrylist.py): PARSE_ERROR_DIRECTIVE, PRAGMA_ARGSUSED, PRAGMA_EXIT,
   PRAGMA_NORETVAL, PRAGMA_SAVEREGS, PRAGMA_STARTUP, SCAN_ALNUM, SCAN_EMPTY, SCAN_WRITE (the
   source the same); REPORT_PRAGMA_ERROR (the source the same but for names and constants); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "variadic.h"
#include "pool.h"
#include "msg.h"
#include "calls.h"
#undef INCLUDE_OPTION_TEXT_PTR

/* does nothing: a scanner hook that needs no work */
void SCAN_EMPTY(i16 value)
{
    (void)value;
}

/* globals as this file declares them */
#define LANGUAGE_MODE SB(LANGUAGE_MODE_P)
#define PRAGMA_SAVEREGS_PENDING SB(PRAGMA_SAVEREGS_PENDING_P)
#define PRAGMA_ARGSUSED_PENDING SB(PRAGMA_ARGSUSED_PENDING_P)
#define PRAGMA_NORETVAL_PENDING SB(PRAGMA_NORETVAL_PENDING_P)

#define DS(o) DSPTR(o)
#define TOKEN_TEXT FP_OFF(TOKEN_TEXT_BUFFER_P)
#define TOKEN_END FP_OFF(TOKEN_LIMIT_P)

static i16 getbyte(void)
{
    return INPUT_INDEX >= INPUT_LIMIT ? INPUT_REFILL() : B(MK_FP(W(DS(INPUT_BUFFER)), INPUT_INDEX++));
}

               /* a letter */
static int alnum_(i16 c) { return (CTYPE(c) & 14) || c == '_'; }

 /* a letter, digit or _ */
static int line_end(i16 c) { return c == 10 || c == 13 || c == 26; }

/* an error in a #pragma, except in strict ANSI mode, where pragmas are silently ignored */
void REPORT_PRAGMA_ERROR(u16 error, farptr name)
{
    if (LANGUAGE_MODE != 1)
        REPORT_ERROR((i16)error, name);
}

i16 PRAGMA_STARTUP(i16 input) { return PARSE_STARTUP_EXIT(input, 0); }

i16 PRAGMA_EXIT(i16 input) { return PARSE_STARTUP_EXIT(input, 1); }

/* #pragma saveregs: the next function gets the _saveregs treatment */
i16 PRAGMA_SAVEREGS(i16 value)
{
    PRAGMA_SAVEREGS_PENDING = 1;
    return value;
}

/* #pragma argsused: no "parameter never used" warnings for the next function */
i16 PRAGMA_ARGSUSED(i16 value)
{
    PRAGMA_ARGSUSED_PENDING = 1;
    return value;
}

/* probably suppresses "function should return a value" for the next function */
i16 PRAGMA_NORETVAL(i16 value)
{
    PRAGMA_NORETVAL_PENDING = 1;
    return value;
}

/* copy a run of letters, digits and '_' starting with value into the token buffer; the
   first other character is returned */
i16 SCAN_ALNUM(i16 value)
{
    while (alnum_(value)) {
        SCAN_EMIT_FAR((i8)value);
        value = getbyte();
    }
    return value;
}

/* #error: the rest of the line (splices joined) stops the compile with a fatal error */
void PARSE_ERROR_DIRECTIVE(i16 value)
{
    TOKEN_PTR = TOKEN_TEXT;
    B(DS(TOKEN_PTR)) = 0;
    while (!line_end(value)) {
        SCAN_EMIT_FAR((i8)value);
        value = getbyte();
        if (value == 92) {
            value = getbyte();
            if (value == 10 || value == 13) {
                LEX_NEWLINE((i8)value);
                value = getbyte();
            } else
                SCAN_EMIT_FAR(92);
        }
    }
    REPORT_FATAL(MSG_ERROR_DIRECTIVE, TOKEN_TEXT_BUFFER_P);
}

/* append a byte to the token buffer unchanged (marker bytes), keeping it terminated */
void SCAN_WRITE(i8 value)
{
    if (TOKEN_PTR < TOKEN_END)
        B(DS(TOKEN_PTR++)) = (u8)value;
    B(DS(TOKEN_PTR)) = 0;
}
