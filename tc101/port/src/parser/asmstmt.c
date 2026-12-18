/* asmstmt.c: from tc101/tcc/src/parser/ASMSTMT.C (overlay ovr114): the asm statement ("asm mov
   ax,1" or "asm { ... }"), used by both front ends.  The parser calls PARSE_ASM_STATEMENT with
   the asm keyword as current token.  Assembly text is not tokenised as C: this file reads the
   characters straight from the input buffer with its own scanner SCAN_ASM_TOKEN, which knows
   mnemonics and register names from ASM_KEYWORD_TABLE (245 sorted four-byte entries: near
   name, token, flags; found by binary search).  Each statement is rebuilt as text in
   ASM_STATEMENT_BUFFER (BCC_LEX_SPECIAL appends a character; ASM_STATEMENT_CURSOR, a far
   pointer, is the end) and then stored: inside a function as an asm block in the function's
   code (NEW_ASM_STATEMENT_BLOCK), at file level written at once to the data segment through
   EMIT_ASM_STATEMENT.  C names in operands go to ASM_IDENTIFIER_HOOK and member selections
   ('.') to ASM_TOKEN_2F_HOOK, both set by the front end; a register name marks that register
   used (CODEGEN_USED_REG_MASK).  The token codes are the asm scanner's own (5 '{', 6 '}', 7
   ';', 31h name, 32h number, 7Ch end of line, 74h to 80h classes of keywords from the table,
   7Bh any other character).  In C (CPP_MODE clear) some problems are only warnings.

   Carried from bc20/port/src/parser/asmstmt.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_LEX_SKIP, BCC_NAME_COMPARE (the source the same); BCC_LEX_ADVANCE
   (the source the same but for names and constants); the file's other functions are not
   translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_LEX_SPECIAL (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#undef ASM_STATEMENT_CURSOR
#define TOKEN_TEXT FP_OFF(TOKEN_TEXT_BUFFER_P)

static i16 getbyte(void)
{
    return INPUT_INDEX >= INPUT_LIMIT ? INPUT_REFILL() : B(MK_FP(W(DSPTR(INPUT_BUFFER)), INPUT_INDEX++));
}

/* the comparison for the binary search of ASM_KEYWORD_TABLE: entry points at a table entry
   whose first word is the keyword's text */
i16 BCC_NAME_COMPARE(farptr name, farptr entry)
{
    return STRING_COMPARE(name, DSPTR(W(entry)));
}

/* appends the current asm token's text (TOKEN_TEXT_BUFFER) to the statement */
void BCC_LEX_ADVANCE(void)
{
    for (u16 cursor = TOKEN_TEXT; SB(DSPTR(cursor)); cursor++)
        BCC_LEX_SPECIAL(SB(DSPTR(cursor)));
}

/* skips the rest of an asm statement: up to a line end or ';' (consumed), stepping over
   quoted text and comments */
void BCC_LEX_SKIP(void)
{
    for (;;) {
        u16 ch = getbyte();
        if (ch == 13)
            return;
        if (ch == 10)
            return;
        if (ch == ';')
            return;
        if (ch == '\'') {
            do
                ch = getbyte();
            while (ch != '\'');
        } else if (ch == '/') {
            ch = getbyte();
            if (ch == '*')
                COMMENT_BLOCK();
            else if (ch == '/')
                COMMENT_LINE();
            else
                --INPUT_INDEX;
        }
    }
}

#define ASM_STATEMENT_CURSOR D(ASM_STATEMENT_CURSOR_P)         /* char far * */

/* one character onto ASM_STATEMENT_BUFFER (at most 1E0h characters).  Overflow is
   reported when the closing 0 is appended */
void BCC_LEX_SPECIAL(i8 value)
{
    if (FP_OFF(ASM_STATEMENT_CURSOR) < (u16)(FP_OFF(ASM_STATEMENT_BUFFER_P) + 0x1E0)) {
        farptr cursor = ASM_STATEMENT_CURSOR;
        SB(cursor) = value;
        ASM_STATEMENT_CURSOR = fp_add(cursor, 1);
    } else if (value == 0)
        BCC_NODE_ERROR(MSG_ASSEMBLER_STATEMENT);
}
