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
   BCC_STMT_DECL_PARSE (the source the same but for names and constants); the file's other
   functions are not translated yet.  REPORT_AND_SKIP is not carried: where 2.0's source
   reads the next token through NEXT, 1.01's calls C_NEXT_TOKEN, and replay showed TCC.EXE
   calling another function there than bc20/port's LEX_NEXT_TOKEN (stage 10c). */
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
