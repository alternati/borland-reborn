/* stmtblk.c: from tc101/tcc/src/codegen/STMTBLK.C (overlay ovr055): the calls the statement
   parsers make to build a function for the back end.  Each takes front-end trees and source
   locations and turns them into flow blocks, appending them to the current function's block
   list with the current LOOP_NEST_FACTOR as the blocks' loop weight.  All of them do nothing
   (and release the expression pool) once an error has stopped code generation (NO_ERRORS_YET
   clear).  Expressions go through LOWER_EXPRESSION first.  A record argument is a source
   location (file, line, word; passed as its three words, last first): file and line, with the
   current token's, become the line-mark ops at the start of the new block.  The MAKE_*
   functions return the new block without appending it; the APPEND_* ones append it at once.

   Carried from bc20/port/src/codegen/stmtblk.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): APPEND_SCOPE_ENTER_BLOCK, APPEND_SCOPE_EXIT_BLOCK,
   APPEND_SWITCH_BLOCK, EMIT_BYTE_IF_ENABLED, FINISH_FUNCTION_STATE, NEW_LABEL_IF_ENABLED,
   SET_STREAM, SET_SWITCH_INFO_IF_ENABLED, SPLICE_STATEMENT_CHAIN (the source the same); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"

static void append(u16 block)
{
    APPEND_BLOCK_CHAIN(BCC_PARSE_BUFFER, block, LOOP_NEST_FACTOR);
}

/* a new label block, or 0 while code generation is off */
u16 NEW_LABEL_IF_ENABLED(void)
{
    if (NO_ERRORS_YET)
        return NEW_LABEL();
    return 0;
}

/* closes the function: the return label is appended and the code generated, with the
   current token's file and line as the closing position */
void FINISH_FUNCTION_STATE(void)
{
    if (NO_ERRORS_YET)
        FINISH_FUNCTION_BLOCKS(BCC_PARSE_BUFFER, CURRENT_TOKEN_FILE, CURRENT_TOKEN_LINE);
}

/* the scope entry block of CURRENT_SCOPE, linked under the parent scope's entry block,
   stored in SCOPE_ENTER_BLOCK and appended; 0 while code generation is off */
void APPEND_SCOPE_ENTER_BLOCK(void)
{
    if (NO_ERRORS_YET) {
        u16 block = NEW_SCOPE_ENTER_BLOCK(CURRENT_SCOPE, SCOPE_W(SCOPE_W(CURRENT_SCOPE, SCOPE_PARENT), SCOPE_ENTER_BLOCK));
        SCOPE_W(CURRENT_SCOPE, SCOPE_ENTER_BLOCK) = block;
        append(SCOPE_W(CURRENT_SCOPE, SCOPE_ENTER_BLOCK));
    } else
        SCOPE_W(CURRENT_SCOPE, SCOPE_ENTER_BLOCK) = 0;
}

/* appends the scope exit block matching CURRENT_SCOPE's entry block */
void APPEND_SCOPE_EXIT_BLOCK(void)
{
    if (NO_ERRORS_YET)
        append(NEW_SCOPE_EXIT_BLOCK(SCOPE_W(CURRENT_SCOPE, SCOPE_ENTER_BLOCK)));
}

/* switch statement head: a switch block evaluating selector value, completed later by
   SET_SWITCH_INFO_IF_ENABLED */
u16 APPEND_SWITCH_BLOCK(u16 value, u16 third, u16 second, u16 first)
{
    (void)third;
    if (!NO_ERRORS_YET) {
        RESET_EXPR_POOL_ALT();
        return 0;
    }
    u16 result = NEW_SWITCH_BLOCK(LOWER_EXPRESSION(value), first, second, CURRENT_TOKEN_FILE, CURRENT_TOKEN_LINE);
    append(result);
    return result;
}

/* the default target (value1) and case list (value2) of the first switch block of the
   chain at start */
void SET_SWITCH_INFO_IF_ENABLED(u16 start, u16 value1, u16 value2)
{
    if (NO_ERRORS_YET)
        SET_SWITCH_BLOCK_INFO(start, value1, value2);
}

/* inserts the block chain chain (made earlier by a MAKE_* function) after block parent */
void SPLICE_STATEMENT_CHAIN(u16 chain, u16 parent)
{
    if (NO_ERRORS_YET)
        SPLICE_BLOCK_CHAIN(parent, chain, LOOP_NEST_FACTOR);
}

/* switches output to segment value */
void SET_STREAM(u16 value)
{
    if (NO_ERRORS_YET)
        CALL_FAR(STREAM_HOOK, A16(value));
}

/* emits one byte to the current output */
void EMIT_BYTE_IF_ENABLED(u8 code)
{
    if (NO_ERRORS_YET)
        CALL_FAR(BYTE_HOOK, A16(code));
    else
        RESET_EXPR_POOL_ALT();
}
