/* cdecl.c: from tc101/tcc/src/parser/CDECL.C (overlay ovr124): declarations in the C front end
   (COMPILE_C_SOURCE, for .c files).  BCC_STATEMENT_MAIN is the top of the C parse: it reads
   external declarations until the end of the input.  A declaration is specifiers
   (BCC_STMT_BUILD: storage class, type keywords, struct/union/enum bodies, typedef names,
   modifiers), then a list of declarators (BCC_STMT_PARSE_NEXT), each declared with
   DECLARE_SYMBOL and perhaps initialised (STINIT for static data written as bytes,
   BCC_STMT_FINISH_NEAR for locals initialised by code).  A function declarator followed by '{'
   is a definition (BCC_STMT_MEMBER_NEAR), whose body goes to PARSE_BLOCK_BODY (STMTC.C).
   Local declarations at the start of a block come through BCC_STMT_DECL_PARSE.

   Tokens come straight from the lexer (next_token, one token of push-back); names and constant
   values are in TOKEN_CONST_VALUE.  Symbols are C symbol records (CSYM_*) in the scopes
   C_GLOBAL_SCOPE, C_FUNCTION_SCOPE and the block scope C_DECL_SCOPE.  C symbol classes: 1
   global definition, 2 extern, 3 static, 4 static in a block, 5 auto, 6 parameter, 7
   pseudo-register, 8 typedef, 9 enumerator, 10 intrinsic, 11 tag, 13 register.  Types use the
   C layout of the type pool (TYPE_C_* fields).

   The original keeps values in register pseudo-variables (SI the symbol, DI the type or the
   flag word passed to DECLARE_SYMBOL); here they are ordinary locals.  Kept on purpose: a
   bitfield of width 16 is stored as width 0, so its static initializer is masked to 0
   (BCC_STMT_BITFIELD_NEAR).

   Carried from bc20/port/src/parser/cdecl.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_STMT_OUTPUT_NEAR, STBEGIN (the source the same);
   BCC_STMT_DECL_PARSE (the source the same but for names and constants); REPORT_AND_SKIP
   (1.01's source reading tokens through FRONTEND.H's C_NEXT_TOKEN where 2.0's has a NEXT of
   its own: the same macro, LEX_NEXT_TOKEN unless a token is pushed back); the file's other
   functions are not translated yet.  Stage 10b left REPORT_AND_SKIP out, its replay having
   met LEX_NEWLINE where the translation calls LEX_NEXT_TOKEN: the recorder did not stop at
   LEX_NEXT_TOKEN, since the call graph (tools/ready.py) did not see the call inside the
   macro, and recorded the lexer's own calls instead.  ready.py now reads through
   function-like macros. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"

#define TOKEN_TYPE W(TOKEN_TYPE_P)

static void stream(u16 segment) { CALL_FAR(STREAM_HOOK, A16(segment)); }

static void byte_out(u8 value) { CALL_FAR(BYTE_HOOK, A16(value)); }

/* one local declaration (no storage class means auto) */
void BCC_STMT_DECL_PARSE(void)
{
    u16 node = BCC_STMT_BUILD();
    if (node) {
        if (C_DECL_STORAGE_CLASS == 0)
            C_DECL_STORAGE_CLASS = 5;
        if (TOKEN_TYPE != 7)
            BCC_STMT_PARSE_NEXT(C_DECL_STORAGE_CLASS, node, 0);
    }
}

/* gives every old-style parameter that was never declared the type int */
void STBEGIN(u16 node)
{
    while (node != 0) {
        if (CPARM_W(node, CPARM_TYPE) == 0)
            CPARM_W(node, CPARM_TYPE) = PLAIN_INT_TYPE;
        node = CPARM_W(node, CPARM_NEXT);
    }
}

/* one byte of initialised data to the data segment */
void BCC_STMT_OUTPUT_NEAR(u8 value)
{
    stream(DATA_SEGMENT_ID);
    byte_out(value);
}

/* the next token: the pushed-back one, or a new one from the lexer */
static u16 next_token(void)
{
    if (TOKEN_PUSHED_BACK) {
        TOKEN_PUSHED_BACK = 0;
        return TOKEN_TYPE;
    }
    return (u16)LEX_NEXT_TOKEN();
}

/* reports error (with text) and recovers: skips tokens up to ';' or a '}' (left pushed
   back), stepping over whole brace groups and draining the characters of string literals.
   In MACRO_MODE (inside #if) it skips to the end of the line instead */
void REPORT_AND_SKIP(u16 error, farptr text)
{
    i16 token, depth;
    LOGICAL_LINE = CURRENT_LINE;
    token = TOKEN_TYPE;
    REPORT_ERROR((i16)error, text);
    if (MACRO_MODE) {
        while (token && token != 10)
            token = next_token();
    } else {
        if (token == 6)
            TOKEN_PUSHED_BACK = 1;
        else {
            while (token && token != 7 && token != 6) {
                if (token == 5) {
                    depth = 1;
                    for (;;) {
                        token = next_token();
                        LOGICAL_LINE = CURRENT_LINE;
                        if (!token)
                            return;
                        if (token == 6) {
                            depth--;
                            if (depth <= 0)
                                break;
                        } else if (token == 5)
                            depth++;
                        else if (token == 52)
                            BCC_LEX_RESTORE(0);
                    }
                } else if (token == 52)
                    BCC_LEX_RESTORE(0);
                token = next_token();
                LOGICAL_LINE = CURRENT_LINE;
            }
            if (token == 6)
                TOKEN_PUSHED_BACK = 1;
        }
    }
}
