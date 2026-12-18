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
   file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_PARSE_LINE, DIRECTIVE_INCLUDE, PARSE_STARTUP_EXIT, SAVE_LINE_MARKER, BCC_PARSE_MACRO,
   PARSE_CONDITIONAL, PARSE_ELIF, PARSE_ELSE, PARSE_ENDIF, PARSE_IFDEF_DIRECTIVE,
   PARSE_IFNDEF_DIRECTIVE, PARSE_PRAGMA, PARSE_UNDEF, SCAN_TOKEN (the source the same);
   SCAN_NEXT (the same but for names and constants).

   1.01: SCAN_FINISH is a near function of the overlay (2.0 calls its far entry
   BCC_SCAN_FINISH_FAR). */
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

#define INCLUDE_OPTION_TEXT_PTR D(INCLUDE_OPTION_TEXT_PTR_P)   /* char far * */
#define STRING_POOL_SEG W(STRING_POOL_SEG_P)
#define CHAR_CLASS_AT(c) SB(fp_add(CHAR_CLASS_P, (c) + 1))
#define NAME_TEXT FP_OFF(NAME_BUFFER_P)

static int alpha(i16 c) { return CTYPE(c) & 12; }

/* #pragma startup name [priority] (mode 0) or #pragma exit (mode 1): the function is
   looked up through PRAGMA_FUNC_LOOKUP_HOOK (-1 undefined, already reported; 0 not a
   suitable function; else the symbol); the priority defaults to 100 */
i16 PARSE_STARTUP_EXIT(i16 input, u16 mode)
{
    i16 value = input;
    if (!alpha(value) && value != '_') {
        REPORT_PRAGMA_ERROR(MSG_UNKNOWN_PREPROCESSOR, STR_MISSING_FUNCTION_P);
        return value;
    }
    value = SCAN_TOKEN(value);
    i16 found = (i16)CALL_FAR(PRAGMA_FUNC_LOOKUP_HOOK, A16(0));
    if (found == -1)
        return value;
    if (!found) {
        REPORT_PRAGMA_ERROR(MSG_NOT_ALLOWED_TYPE, 0);
        return value;
    }
    i16 number;
    value = SCAN_NEXT(value);
    if (CTYPE(value) & 2) {
        number = 0;
        while (CTYPE(value) & 2) {
            number = (i16)(number * 10 + value - '0');
            value = getbyte();
        }
        value = SCAN_NEXT(value);
    } else
        number = 100;
    if (!line_end(value)) {
        REPORT_PRAGMA_ERROR(MSG_UNKNOWN_PREPROCESSOR, STR_PRAGMA_P);
        return value;
    }
    if (mode)
        ADD_EXIT_ENTRY((u16)found, (u16)number);
    else
        ADD_STARTUP_ENTRY((u16)found, (u16)number);
    return value;
}

/* #include "file" or <file>, or #include NAME with NAME a macro expanding to one of those.
   A "file" name, a name with a drive or a leading slash, or any name when no -I directories
   are given is tried as it stands first; otherwise, or if that fails, the include
   directories are searched.  The file becomes the new input, and its name is recorded for
   the dependency list. */
void DIRECTIVE_INCLUDE(i16 value)
{
    i16 delimiter;
    TOKEN_PTR = TOKEN_TEXT;
    if (value == 60 || value == 34) {
        TOKEN_TEXT_BUFFER_AT(0) = 0;
        delimiter = value == 60 ? 62 : 34;
        do {
            SCAN_EMIT_FAR((i8)value);
            value = getbyte();
        } while (!line_end(value) && value != delimiter);
        if (value == delimiter) {
            SCAN_EMIT_FAR((i8)value);
            value = 32;
        }
        TOKEN_PTR = TOKEN_TEXT;
        CHECK_DIRECTIVE_END(value);
    } else {
        --INPUT_INDEX;
        LEX_READ(0, 1);
    }
    u16 text = TOKEN_TRIM();
    u16 end = text + STRING_LENGTH(DS(text)) - 1;
    if (SB(DS(text)) != 34 && SB(DS(text)) != 60) {
        REPORT_ERROR(MSG_BAD_FILE_NAME_FORMAT);
        return;
    }
    if ((SB(DS(text)) == 34 && SB(DS(end)) != 34) || (SB(DS(text)) == 60 && SB(DS(end)) != 62)) {
        REPORT_ERROR(MSG_NO_FILE_NAME_ENDING);
        return;
    }
    delimiter = SB(DS(text));
    B(DS(end)) = 0;
    ++text;
    i16 length = (i16)STRING_LENGTH(DS(text));
    if (length > 80) {
        REPORT_ERROR(MSG_FILE_NAME_TOO_LONG);
        return;
    }
    u16 path = NAME_TEXT - (length + 1);   /* just before NAME_BUFFER, as the original */
    STRING_COPY(DS(path), DS(text));
    STRING_COPY(TOKEN_TEXT_BUFFER_P, DS(path));
    if (delimiter == 34 || SB(DS(path + 1)) == 58 || SB(DS(path)) == 47 || SB(DS(path)) == 92 ||
        SB(INCLUDE_OPTION_TEXT_PTR) == 0) {
        if (OPEN_SOURCE_FILE(DS(path))) {
            RECORD_SOURCE_NAME();
            return;
        }
    }
    if (!OPEN_INCLUDE_FILE(DS(path)))
        REPORT_ERROR(MSG_UNABLE_OPEN_INCLUDE, DS(path));
    RECORD_SOURCE_NAME();
}

/* push a conditional record: state value and the current line */
void SAVE_LINE_MARKER(i16 value)
{
    u16 offset = POOL_ALLOC(LINE_POOL_P, 4);
    W(MK_FP(LINE_POOL, offset)) = (u16)value;
    W(MK_FP(LINE_POOL, offset + 2)) = CURRENT_LINE;
    LINE_RECORD = offset + 4;
}

/* #line number ["file"], read with macros expanded: the next line is number, and the file
   name, if given and different, becomes CURRENT_FILE_NAME */
void BCC_PARSE_LINE(i16 input)
{
    (void)input;
    TOKEN_PTR = TOKEN_TEXT;
    --INPUT_INDEX;
    LEX_READ(0, 1);
    TOKEN_PTR = TOKEN_TEXT;
    u16 text = TOKEN_TRIM();
    i16 line = 0;
    if (!(CTYPE(SB(DS(text))) & 2)) {
        REPORT_ERROR(MSG_UNKNOWN_PREPROCESSOR, STR_LINE_P);
        return;
    }
    while (CTYPE(SB(DS(text))) & 2) {
        line = (i16)(line * 10 + SB(DS(text)) - 48);
        ++text;
    }
    while (SB(DS(text)) == 32)
        ++text;
    if (SB(DS(text)) != 0) {
        u16 end = text + STRING_LENGTH(DS(text)) - 1;
        if (SB(DS(text)) != 34 || SB(DS(end)) != 34) {
            REPORT_ERROR(MSG_BAD_FILE_NAME_FORMAT);
            return;
        }
        ++text;
        B(DS(end)) = 0;
        if (STRING_COMPARE(MK_FP(STRING_POOL_SEG, CURRENT_FILE_NAME), DS(text)) != 0) {
            u16 name = POOL_ALLOC(STRING_POOL_SEG_P, STRING_LENGTH(DS(text)) + 1);
            CURRENT_FILE_NAME = name;
            STRING_COPY(MK_FP(STRING_POOL_SEG, CURRENT_FILE_NAME), DS(text));
        }
    }
    LOGICAL_LINE = CURRENT_LINE = (u16)(line - 1);
}

/* skip blanks, comments and line splices starting at value, and return the first other
   character (consumed); a '/' or backslash that starts neither is returned as itself */
i16 SCAN_NEXT(i16 value)
{
    for (;;) {
        if (value == 47) {
            value = getbyte();
            if (value == 42)
                COMMENT_BLOCK();
            else if (LANGUAGE_MODE != 1 && value == 47)
                COMMENT_LINE();
            else {
                INPUT_INDEX--;
                return 47;
            }
        } else if (value == 92) {
            value = getbyte();
            if (CHAR_CLASS_AT(value) == -20)
                LEX_NEWLINE((i8)value);
            else {
                INPUT_INDEX--;
                return 92;
            }
        } else if (CHAR_CLASS_AT(value) != -9)
            return value;
        value = getbyte();
    }
}

#define TOKEN_CONST_VALUE D(TOKEN_CONST_VALUE_P)
#define NAME_LIMIT SB(NAME_LIMIT_P)

/* #pragma: reads the name and calls its handler from PRAGMA_TABLE; unknown pragmas are
   ignored; the rest of the line is skipped */
void PARSE_PRAGMA(i16 value)
{
    if (alpha(value)) {
        value = SCAN_NEXT(SCAN_TOKEN(value));
        for (u16 entry = FP_OFF(PRAGMA_TABLE_P); W(DS(entry + 2)) != 0; entry += 4)
            if (COMPARE_NAME(NAME_BUFFER_P, DS(W(DS(entry + 2)))) == 0) {
                value = (i16)CALL_NEAR("PREPROC", W(DS(entry)), A16(value));
                break;
            }
    }
    SCAN_FINISH(value);
}

/* #define: the name (the predefined names refused), an optional parameter list (names
   collected in POOL_A from start, duplicates reported) and the body read with LEX_READ,
   which turns each parameter into 80h + its number.  Checks that # is followed by a
   parameter and that ## is at neither end, appends FBh, and stores the macro (POOL_A is
   released afterwards). */
void BCC_PARSE_MACRO(i16 input)
{
    i16 value = input, parameters = -1;
    if (!alpha(value) && value != 95) {
        REPORT_ERROR(MSG_DEFINE_DIRECTIVE_NEEDS);
        SCAN_FINISH(value);
        return;
    }
    value = SCAN_TOKEN(value);
    if (NAME_VALIDATE(NAME_BUFFER_P))
        REPORT_ERROR(MSG_DEFINE_DIRECTIVE_NEEDS);
    u16 mark = scratch_mark();
    farptr name = scratch_alloc(34);
    STRING_COPY(name, NAME_BUFFER_P);
    u16 start = POOL_ALLOC(POOL_A_P, 0);
    if (value != 40) {
        --INPUT_INDEX;
        LEX_READ(0, 0);
        goto trim;
    }
    parameters = 0;
    value = SCAN_NEXT(32);
    if (value == 41) {
        LEX_READ(0, 0);
        goto trim;
    }
    for (;;) {
        if (!alpha(value) && value != 95) {
            REPORT_ERROR(MSG_MACRO_ARGUMENT_SYNTAX);
            SCAN_FINISH(value);
            scratch_release(mark);
            return;
        }
        value = SCAN_TOKEN(value);
        for (u16 parameter = start; parameter < POOL_A_UNIT;
             parameter += STRING_LENGTH(MK_FP(POOL_A, parameter)) + 1)
            if (COMPARE_NAME(MK_FP(POOL_A, parameter), NAME_BUFFER_P) == 0) {
                REPORT_ERROR(MSG_MULTIPLE_DECLARATION, NAME_BUFFER_P);
                break;
            }
        u16 parameter = POOL_ALLOC(POOL_A_P, STRING_LENGTH(NAME_BUFFER_P) + 1);
        STRING_COPY(MK_FP(POOL_A, parameter), NAME_BUFFER_P);
        ++parameters;
        value = SCAN_NEXT(value);
        if (value == 41)
            break;
        if (value != 44) {
            REPORT_ERROR(MSG_INVALID_MACRO_ARGUMENT);
            SCAN_FINISH(value);
            scratch_release(mark);
            return;
        }
        value = SCAN_NEXT(32);
    }
    value = SCAN_NEXT(32);
    --INPUT_INDEX;
    TOKEN_PTR = TOKEN_TEXT;
    B(DS(TOKEN_PTR)) = 0;
    {
        u16 last = POOL_ALLOC(POOL_A_P, 1);
        B(MK_FP(POOL_A, last)) = 0;
    }
    LEX_READ((i16)start, 0);
    for (farptr text = TOKEN_TEXT_BUFFER_P; SB(text); text = fp_add(text, 1))
        if (SB(text) == -3 && ((B(fp_add(text, 1)) & 128) == 0 || B(fp_add(text, 1)) >= 251)) {
            REPORT_ERROR(MSG_UNKNOWN_PREPROCESSOR, STR_DEFINE_P);
            break;
        }
trim: {
    farptr text = DS(TOKEN_TRIM());
    farptr end = fp_add(text, STRING_LENGTH(text));
    if (FP_OFF(text) + 1 < FP_OFF(end) && SB(fp_add(end, -1)) == -2)
        REPORT_ERROR(MSG_UNKNOWN_PREPROCESSOR, STR_DEFINE_P);
    else if (SB(text) == -2)
        REPORT_ERROR(MSG_UNKNOWN_PREPROCESSOR, STR_DEFINE_P);
    B(end) = 251;
    end = fp_add(end, 1);
    B(end) = 0;
    MACRO_DEFINE(name, text, (i8)parameters, start);
    }
    POOL_A_USED = 0;
    POOL_A_UNIT = start;
    scratch_release(mark);
}

/* #undef name (the predefined names cannot be undefined) */
void PARSE_UNDEF(i16 value)
{
    if (!alpha(value) && value != 95) {
        REPORT_ERROR(MSG_BAD_UNDEF_DIRECTIVE);
        SCAN_FINISH(value);
        return;
    }
    CHECK_DIRECTIVE_END(SCAN_TOKEN(value));
    if (NAME_VALIDATE(NAME_BUFFER_P) != 0)
        REPORT_ERROR(MSG_BAD_UNDEF_DIRECTIVE);
    MACRO_REMOVE(NAME_BUFFER_P);
}

/* the hook is PARSE_PP_IF_EXPRESSION (C) or EVAL_CONSTANT_CONDITION (C++) */
static i16 eval_expression(void)
{
    return (i16)CALL_FAR0(EVAL_EXPRESSION);
}

/* #if: a valid nonzero expression compiles the group (state 1); otherwise its lines are
   skipped up to a true #elif (state 1), an #else (state 2) or the #endif (nothing pushed) */
void PARSE_CONDITIONAL(i16 value)
{
    INPUT_INDEX--;
    value = eval_expression();
    INPUT_INDEX--;
    if (value != 0 && TOKEN_CONST_VALUE != 0) {
        SAVE_LINE_MARKER(1);
        return;
    }
    CONDITIONAL_SCAN(1, 0);
    if (DIRECTIVE_MODE == 8)
        SAVE_LINE_MARKER(2);
    else if (DIRECTIVE_MODE == 10)
        SAVE_LINE_MARKER(1);
}

void PARSE_IFDEF_DIRECTIVE(i16 value) { PARSE_IFDEF(value, 1); }
void PARSE_IFNDEF_DIRECTIVE(i16 value) { PARSE_IFDEF(value, 0); }

static int in_taken_branch(void)
{
    return LINE_RECORD != 0 && SW(MK_FP(LINE_POOL, LINE_RECORD - 4)) == 1;
}

static void pop_conditional(void)
{
    LINE_RECORD -= 4;
    CONDITION_STATE = 0;
    CONDITION_MARK = LINE_RECORD;
}

/* #else in a taken branch: skip to the matching #endif and pop; anywhere else misplaced */
void PARSE_ELSE(i16 value)
{
    if (in_taken_branch()) {
        CHECK_DIRECTIVE_END(value);
        CONDITIONAL_SCAN(0, 0);
        pop_conditional();
    } else {
        SCAN_FINISH(value);
        REPORT_ERROR(MSG_MISPLACED_ELSE);
    }
}

/* #elif in a taken branch: every later group is skipped to the #endif, and the record
   popped */
void PARSE_ELIF(i16 value)
{
    if (in_taken_branch()) {
        SCAN_FINISH(value);
        do
            CONDITIONAL_SCAN(1, 1);
        while (DIRECTIVE_MODE == 10 || DIRECTIVE_MODE == 8);
        pop_conditional();
    } else {
        SCAN_FINISH(value);
        REPORT_ERROR(MSG_MISPLACED_ELIF);
    }
}

/* #endif: pop the innermost conditional record */
void PARSE_ENDIF(i16 value)
{
    if (LINE_RECORD != 0)
        pop_conditional();
    else
        REPORT_ERROR(MSG_MISPLACED_ENDIF);
    CHECK_DIRECTIVE_END(value);
}

/* a name starting with value into NAME_BUFFER (letters, digits, '_', cut to NAME_LIMIT
   characters); the first character after it is returned */
i16 SCAN_TOKEN(i16 value)
{
    farptr p = NAME_BUFFER_P;
    while (alnum_(value)) {
        if (FP_OFF(p) < (u16)(NAME_TEXT + NAME_LIMIT)) {
            B(p) = (u8)value;
            p = fp_add(p, 1);
        }
        value = getbyte();
    }
    B(p) = 0;
    return value;
}
