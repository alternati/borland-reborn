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
   names and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "fields.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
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
