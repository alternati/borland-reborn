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
   file's other functions are not translated yet. */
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
