/* asmenc.c: from tc101/tcc/src/inlasm/ASMENC.C (overlay ovr166): front-end support for asm statements in C
   compiles (the C front end's symbol records in CSYM_POOL_SEG; asmenc2.c does the same
   three jobs for C++).  The asm statement scanner (parser/asmstmt.c) rebuilds each statement
   as text; for a C name it calls ENCODE_ASM_SYMBOL through ASM_IDENTIFIER_HOOK, and for a
   '.' PARSE_ASM_MEMBER_ALT through ASM_TOKEN_2F_HOOK.  Both work on the token text in
   TOKEN_TEXT_BUFFER and leave there what goes into the statement:
   - for object output a coded name the inline assembler resolves later (DECODE_ASM_SYMBOL
     in asmopnd.c): "@S" and 4 letters (a static or global symbol record) or "@V" and 4
     letters (a variable table entry of an auto or parameter), then a size letter; each
     letter is 'a' plus one hex digit;
   - for assembly output the name as the assembler must spell it, or for a local the byte
     1Ah and 4 letters of its variable entry, which EMIT_ASM_STATEMENT (blklayot.c) later
     replaces by the name, register or [bp+n];
   - an enum constant becomes its decimal value; a member selection ".name" becomes
     "+offset".
   PARSE_ASM_JUMP_LABEL_ALT handles a jump from asm code to a C label: it makes the label
   known and adds a jump block to the function's flow graph.

   Carried from bc20/port/src/inlasm/asmenc.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): PARSE_ASM_JUMP_LABEL_ALT (the same but for
   names and constants); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PARSE_ASM_MEMBER_ALT (the same but for names and constants).

   1.01: the assembler's tokens from TOK_ASM_REP on are one lower (75h-80h); the struct test
   reads the C type record's TYPE_C_KIND. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "fields.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "token.h"
#include "variadic.h"
#define BCC_TREE_SPECIAL W(BCC_TREE_SPECIAL_P)
#define LOOP_BLOCK_WEIGHT W(LOOP_BLOCK_WEIGHT_P)

/* a jump in asm code to the C label named in TOKEN_TEXT_BUFFER: appends '@' to the
   statement text, finds or declares the label in the function scope (with a new code
   label), marks it used, and adds a jump block of jump kind kind (flag 100h) at the
   current line to the function's block chain */
void PARSE_ASM_JUMP_LABEL_ALT(u16 kind)
{
    BCC_LEX_SPECIAL(0x40);
    u16 name = BCC_SYMBOL_CREATE(TOKEN_TEXT_BUFFER_P, 0x31);
    u16 symbol = LOOKUP_SYMBOL(name, C_FUNCTION_SCOPE, 1);
    if (symbol == 0) {
        symbol = DECLARE_SYMBOL(name, C_FUNCTION_SCOPE, 1, 3, 0, 0, 0);
        u16 label = NEW_LABEL();        /* NEW_LABEL may grow a pool: called first */
        CSYM_W(symbol, CSYM_LABEL) = label;
    }
    CSYM_W(symbol, CSYM_FLAGS) |= 0x80;
    u16 node = NEW_JUMP_BLOCK(CSYM_W(symbol, CSYM_LABEL), TOKEN_FILE_NODE, TOKEN_LINE, TOKEN_FILE_NODE, TOKEN_LINE);
    CNODE_W(node, CNODE_JUMP_KIND) = kind;
    CNODE_W(node, CNODE_FLAGS) |= 0x100;
    APPEND_BLOCK_CHAIN(BCC_TREE_SPECIAL, node, LOOP_BLOCK_WEIGHT);
}

#define TOKEN_TYPE W(TOKEN_TYPE_P)

#define TOKEN_CONST_VALUE_LOW W(TOKEN_CONST_VALUE_P)

#define TEXT(i) B(fp_add(TOKEN_TEXT_BUFFER_P, (i)))

/* the name text of a name pool entry */
static farptr name_text(u16 name)
{
    return MK_FP(W(DSPTR(NAME_W(name, NAME_TEXT_BANK))), NAME_W(name, NAME_TEXT_OFFSET));
}

/* '.' in an asm operand: ".member" or "(type).member" (token 1 is the '('; the type must
   be a struct or union).  If the name after the dot is a member (of the given type, or in
   the C scopes), TOKEN_TEXT_BUFFER becomes "+offset" (a C member record keeps the offset in
   MEMB_FLAGS).  Otherwise the '.' goes on as an ordinary character (BCC_LEX_SPECIAL).
   Returns 1 when done, 0 at the end of the line or ';' (tokens 7Ch and 7), 2 after a syntax
   error.  Token numbers are the asm scanner's (31h a name, 74h..81h keyword classes) */
i16 PARSE_ASM_MEMBER_ALT(void)
{
    u16 node = 0;
    i16 token = SCAN_ASM_TOKEN();
    if (token == TOK_LPAREN) {
        u16 next;
        if (TOKEN_PUSHED_BACK != 0) {
            TOKEN_PUSHED_BACK = 0;
            next = TOKEN_TYPE;
        } else
            next = (u16)LEX_NEXT_TOKEN();
        if (!TOKEN_STARTS_TYPE(next)) {
            REPORT_ERROR(MSG_EXPRESSION_SYNTAX);
            return 2;
        }
        node = PARSE_TYPE_NAME_PAREN();
        if (!node)
            return 0;
        if (TYPE_B(node, TYPE_C_KIND) != TK_STRUCT && TYPE_B(node, TYPE_C_KIND) != TK_UNION) {
            REPORT_ERROR(MSG_NOT_ALLOWED_TYPE);
            node = 0;
        }
        if (TOKEN_TYPE != TOK_IDENT) {
            REPORT_ERROR(MSG_INVALID_USE_DOT);
            return 2;
        }
        STRING_COPY(TOKEN_TEXT_BUFFER_P, name_text(TOKEN_CONST_VALUE_LOW));
        token = TOK_IDENT;
    }
    switch (token) {
    /* 1.01: the assembler's tokens from TOK_ASM_REP on are one lower than 2.0's (75h-80h;
       2.0 76h-81h) */
    case TOK_IDENT:
    case TOK_ASM_MNEMONIC:
    case TOK_ASM_REP:
    case TOK_ASM_STRING_OP:
    case TOK_ASM_JUMP:
    case TOK_ASM_SIZE:
    case TOK_ASM_REGISTER:
    case TOK_ASM_OTHER:
    case TOK_ASM_EOL:
    case TOK_ASM_LOCK:
    case TOK_ASM_FAR:
    case TOK_ASM_NEAR:
    case TOK_ASM_SHORT:
    case TOK_ASM_PTR: {
        u16 first = BCC_SYMBOL_CREATE(TOKEN_TEXT_BUFFER_P, 49);
        u16 second = LOOKUP_MEMBER(first, C_DECL_SCOPE, node);
        if (second != 0) {
            TEXT(0) = '+';
            RTL_ITOA10((i16)MEMBER_W(second, MEMB_FLAGS), fp_add(TOKEN_TEXT_BUFFER_P, 1));
        } else
            BCC_LEX_SPECIAL('.');
        break;
    }
    default:
        BCC_LEX_SPECIAL('.');
        if (token == TOK_ASM_EOL)
            return 0;
        if (token == TOK_SEMICOLON)
            return 0;
    }
    return 1;
}
