/* input.c: from tc101/tcc/src/lexer/INPUT.C (overlay ovr104): the input stack under the lexer.

   The lexer reads bytes from one buffer: INPUT_BUFFER holds the near address of a variable
   that holds the buffer's segment, INPUT_INDEX and INPUT_LIMIT are offsets in it, and
   INPUT_REFILL is called when INPUT_INDEX reaches INPUT_LIMIT.  What the buffer holds depends
   on the context on top of the stack (CONTEXT_PTR, a record in CONTEXT_SEG, CTX_* fields,
   CTX_PREV the outer one).  CTX_KIND is a DOS file handle for a source or include file (read
   4096 bytes at a time into a buffer after the record; at its end the buffer becomes
   EOF_BUFFER_TEXT, a line end and the end-of-input byte 26), 202 for a macro expansion (the
   macro's text in POOL_E or POOL_F, by the parity of its offset, or an argument's text in
   POOL_A or TOKEN_POOL), or 201 for a string pushed back into the input.

   A macro's text is fed to the lexer a chunk at a time, each chunk ending at a marker byte
   (80h or above: a parameter, the # or ## operator, a no-expand mark), on which INPUT_REFILL
   then acts.  While a macro expands, its name's HLINK_MACRO is cleared so it cannot expand
   itself, and put back when its context is popped.  MACRO_EXPANSION_DEPTH counts open
   expansions; at 0 the argument pools are emptied.  Popped macro contexts are kept on
   FREE_MACRO_CONTEXT_LIST for reuse.  SEEK_ECHO_FILE, DUMP_SOURCE_LINES and their helpers read
   source lines again through the file handle to copy them into -S output.

   RETURN_MINUS_ONE_STUB of the original is left out: nothing calls it.

   Carried from bc20/port/src/lexer/input.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_INPUT_BYTE, BCC_INPUT_GET, BCC_INPUT_POP, BCC_INPUT_PUSH,
   INPUT_UNGET, RESTORE_ECHO_POSITION (the source the same); BCC_INPUT_STRING,
   BCC_INPUT_STRING_PTR (the source the same but for names and constants); INPUT_POSITION
   (1.01's source naming fields and constants that 2.0's wrote as offsets and numbers); the
   file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   COPY_STRING_LITERAL, DUMP_SOURCE_LINES (the source the same); PUSH_ARGUMENT_TEXT,
   PUSH_ARGUMENT_TOKENS (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#define SEGMENT_OF(w) W(DSPTR(w))                 /* the segment in the variable at DS:w */
#define NEAR(p) FP_OFF(p)                          /* a global's near address */
#define C(o, n) FAR_W(CONTEXT_SEG, (o), (n))

/* pop the input stack: the outer context becomes current, its read position reloaded (the
   caller releases the popped record) */
void BCC_INPUT_POP(void)
{
    u16 cursor = CTX_W(CONTEXT_PTR, CTX_PREV);
    CONTEXT_PTR = cursor;
    INPUT_BUFFER = CTX_W(cursor, CTX_BUFFER_SEG_VAR);
    INPUT_INDEX = CTX_W(cursor, CTX_BUFFER_BASE) + CTX_W(cursor, CTX_READ_POS);
    INPUT_LIMIT = CTX_W(cursor, CTX_BUFFER_BASE) + CTX_W(cursor, CTX_LENGTH);
}

/* push context: save the read position in the old top, link the new record to it and make
   its buffer current */
void BCC_INPUT_PUSH(u16 context)
{
    if (CONTEXT_PTR != 0)
        CTX_W(CONTEXT_PTR, CTX_READ_POS) = INPUT_INDEX - CTX_W(CONTEXT_PTR, CTX_BUFFER_BASE);
    CTX_W(context, CTX_PREV) = CONTEXT_PTR;
    CONTEXT_PTR = context;
    INPUT_BUFFER = CTX_W(context, CTX_BUFFER_SEG_VAR);
    INPUT_INDEX = CTX_W(context, CTX_BUFFER_BASE) + CTX_W(context, CTX_READ_POS);
    INPUT_LIMIT = CTX_W(context, CTX_BUFFER_BASE) + CTX_W(context, CTX_LENGTH);
}

/* the byte of macro text at offset (POOL_F if odd, POOL_E if even) */
u8 BCC_INPUT_BYTE(u16 offset)
{
    return B(MK_FP((offset & 1) ? POOL_F : POOL_E, offset));
}

/* push a string as input (kind 201), read next: the line end before each file, the digits
   of __LINE__, the quote that starts a stringized argument.  Its segment is kept in
   STRING_DATA, so only one far string can be pushed at a time. */
void BCC_INPUT_STRING(farptr text)
{
    STRING_DATA = FP_SEG(text);
    u16 node = POOL_ALLOC(CONTEXT_SEG_P, 12);
    CTX_W(node, CTX_KIND) = 201;
    CTX_W(node, CTX_BUFFER_SEG_VAR) = NEAR(STRING_DATA_P);
    CTX_W(node, CTX_BUFFER_BASE) = FP_OFF(text);
    CTX_W(node, CTX_READ_POS) = 0;
    CTX_W(node, CTX_LENGTH) = STRING_LENGTH(text);
    BCC_INPUT_PUSH(node);
}

/* as BCC_INPUT_STRING, the string given as the near address of a variable holding its
   segment (as pools are) and an offset */
void BCC_INPUT_STRING_PTR(u16 segment_word, u16 offset)
{
    u16 context = POOL_ALLOC(CONTEXT_SEG_P, 12);
    CTX_W(context, CTX_KIND) = 201;
    CTX_W(context, CTX_BUFFER_SEG_VAR) = segment_word;
    CTX_W(context, CTX_BUFFER_BASE) = offset;
    CTX_W(context, CTX_READ_POS) = 0;
    CTX_W(context, CTX_LENGTH) = STRING_LENGTH(MK_FP(SEGMENT_OF(segment_word), offset));
    BCC_INPUT_PUSH(context);
}

/* one byte for the echo, or one put back by INPUT_UNGET; 26 at the end of the file */
i16 BCC_INPUT_GET(void)
{
    if (INPUT_UNGET_FLAG) {
        INPUT_UNGET_FLAG = 0;
        return (i16)INPUT_UNGET_CHAR;
    }
    u16 mark = scratch_mark();
    farptr value = scratch_alloc(2);
    i16 result = RTL_READ((i16)INPUT_ACTIVE, value, 1) == 1 ? (i16)(W(value) & 255) : 26;
    scratch_release(mark);
    return result;
}

void INPUT_UNGET(i16 c)
{
    INPUT_UNGET_FLAG = 1;
    INPUT_UNGET_CHAR = (u16)c;
}

/* put the file handle back where the lexer left it */
void RESTORE_ECHO_POSITION(void)
{
    if (INPUT_ACTIVE)
        RTL_LSEEK((i16)INPUT_ACTIVE, (i32)INPUT_FILE_POS, 0);
}

/* the byte position in the current file: the buffer's file position plus the read
   position (16 bits, zero-extended) */
u32 INPUT_POSITION(void)
{
    u16 pos = CTX_W(CURRENT_FILE_CONTEXT, CTX_FILE_POS) +
              (CONTEXT_PTR == CURRENT_FILE_CONTEXT ? INPUT_INDEX - C(CURRENT_FILE_CONTEXT, 8)
                                                   : C(CURRENT_FILE_CONTEXT, 4));
    return pos;
}

#define BUFFER_SEGMENT SEGMENT_OF(INPUT_BUFFER)
#define MACRO_EXPANSION_DEPTH W(MACRO_EXPANSION_DEPTH_P)

/* a macro context from the free list, or a new one */
static u16 macro_context(void)
{
    u16 context;
    if (FREE_MACRO_CONTEXT_LIST) {
        context = FREE_MACRO_CONTEXT_LIST;
        FREE_MACRO_CONTEXT_LIST = C(context, 10);
    } else {
        context = POOL_ALLOC(CONTEXT_SEG_P, 18);
        C(context, 0) = 202;
    }
    return context;
}

/* bytes up to the first marker (80h or above) or the end */
static u16 chunk_length(farptr cursor)
{
    u16 length = 0;
    while (B(cursor) != 0 && (B(cursor) & 0x80) == 0) {
        cursor = fp_add(cursor, 1);
        ++length;
    }
    return length;
}

/* push an expansion context over argument text in POOL_A */
void PUSH_ARGUMENT_TEXT(u16 offset)
{
    u16 context = macro_context();
    CTX_W(context, CTX_READ_POS) = 0;
    CTX_W(context, CTX_LENGTH) = chunk_length(MK_FP(POOL_A, offset));
    CTX_W(context, CTX_MACRO_HLINK) = 0;
    CTX_W(context, CTX_MACRO_DEF) = 0;
    CTX_W(context, CTX_MACRO_ARGS) = 0;
    CTX_W(context, CTX_BUFFER_SEG_VAR) = NEAR(POOL_A_P);
    CTX_W(context, CTX_BUFFER_BASE) = offset;
    ++MACRO_EXPANSION_DEPTH;
    BCC_INPUT_PUSH(context);
}

/* push an expansion context over an argument's value in TOKEN_POOL (up to a marker, the
   end, or an end-of-input byte) */
void PUSH_ARGUMENT_TOKENS(u16 offset)
{
    u16 context = macro_context();
    CTX_W(context, CTX_READ_POS) = 0;
    farptr cursor = MK_FP(TOKEN_POOL, offset);
    u16 length = 0;
    while (B(cursor) != 0 && !(B(cursor) & 0x80) && B(cursor) != 26) {
        cursor = fp_add(cursor, 1);
        ++length;
    }
    CTX_W(context, CTX_LENGTH) = length;
    CTX_W(context, CTX_MACRO_HLINK) = 0;
    CTX_W(context, CTX_MACRO_DEF) = 0;
    CTX_W(context, CTX_MACRO_ARGS) = 0;
    CTX_W(context, CTX_BUFFER_SEG_VAR) = NEAR(TOKEN_POOL_P);
    CTX_W(context, CTX_BUFFER_BASE) = offset;
    ++MACRO_EXPANSION_DEPTH;
    BCC_INPUT_PUSH(context);
}

static i16 next_input(void)
{
    return INPUT_INDEX >= INPUT_LIMIT ? INPUT_REFILL() : AT_B(BUFFER_SEGMENT, INPUT_INDEX++);
}

/* copy a quoted string or character constant, its opening quote read, through emit (a far
   code pointer to a function taking a signed char), quotes included and escapes left as written.  With
   PENDING_STRING_TEXT set the text comes from TOKEN_POOL instead (a stringized macro
   argument: quotes and backslashes in it are escaped).  1 when the closing quote was found,
   0 at a line end or end of input (an "unterminated string" error if diagnose is set). */
i16 COPY_STRING_LITERAL(i8 quote, farptr emit, u16 diagnose)
{
#define out(c) CALL_FAR(emit, A16((i8)(c)))
    out(quote);
    if (PENDING_STRING_TEXT) {
        for (u16 cursor = PENDING_STRING_TEXT; AT_B(TOKEN_POOL, cursor) != 0; ++cursor) {
            u8 b = AT_B(TOKEN_POOL, cursor);
            if (b == 26)
                break;
            if (b == '"' || b == '\\')
                out('\\');
            else if (b == 252 || b == 251)
                continue;
            else if (b == 255)
                ++cursor;
            out((i8)AT_B(TOKEN_POOL, cursor));
        }
        out(quote);
        PENDING_STRING_TEXT = 0;
        return 1;
    }
    i16 value;
    while ((value = next_input()) != 26 && value != 10 && value != 13) {
        if (value == '\\') {
            value = next_input();
            if (value != 13 && value != 10)
                out('\\');
            else {
                LEX_NEWLINE((i8)value);
                continue;
            }
        } else if (value == quote) {
            out((i8)value);
            return 1;
        }
        out((i8)value);
    }
    if (diagnose) {
        REPORT_ERROR(MSG_UNTERMINATED_STRING);
        out(quote);
    }
    --INPUT_INDEX;
    return 0;
#undef out
}


/* copy source lines up to, not including, line limit into the output, each indented as a
   comment and cut to 128 characters, with a blank comment line before and after */
void DUMP_SOURCE_LINES(u16 limit)
{
    if (INPUT_ACTIVE == 0 || ECHO_NEXT_LINE >= limit)
        return;
    BCC_OUTPUT_STRING(STR_BLANK_COMMENT_LINE_P);
    while (ECHO_NEXT_LINE < limit) {
        i16 count = 0;
        BCC_OUTPUT_STRING(STR_COMMENT_INDENT_P);
        for (;;) {
            i16 value = BCC_INPUT_GET();
            if (value == 13) {
                value = BCC_INPUT_GET();
                if (value != 10)
                    INPUT_UNGET(value);
                break;
            } else if (value == 10) {
                value = BCC_INPUT_GET();
                if (value != 13)
                    INPUT_UNGET(value);
                break;
            } else if (value == 26) {
                ECHO_NEXT_LINE = limit - 1;
                break;
            } else if (count < 128) {
                OUTPUT_CHAR((i8)value);
                count++;
            }
        }
        BCC_OUTPUT_STRING(STR_CRLF_ECHO_P);
        ECHO_NEXT_LINE++;
    }
    BCC_OUTPUT_STRING(STR_BLANK_COMMENT_LINE_P);
}
