/* asmenc2.c: from tc101/tcc/src/inlasm/ASMENC2.C (overlay ovr085): the C++ front end's twin of asmenc.c: the hooks
   the asm statement scanner (parser/asmstmt.c) calls for C names (ENCODE_ASM_SYMBOL_ALT,
   through ASM_IDENTIFIER_HOOK) and for '.' member selections (PARSE_ASM_MEMBER, through
   ASM_TOKEN_2F_HOOK), and the jump to a C label from asm code (PARSE_ASM_JUMP_LABEL).  They
   read the C++ symbol records (SYMBOL_POOL_SEG, scopes from CURRENT_SCOPE) and leave the
   replacement text in TOKEN_TEXT_BUFFER: "@S"/"@V" coded names for object output (decoded
   by DECODE_ASM_SYMBOL in asmopnd.c), real spellings or the 1Ah marker for assembly output,
   decimal values for enum constants, "+offset" for members.  The _ALT suffixes are the
   other way round from asmenc.c: here the encoder is the _ALT one.

   Carried from bc20/port/src/inlasm/asmenc2.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): PARSE_ASM_JUMP_LABEL (the same but for names
   and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "fields.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

/* a jump in asm code to the C label named in TOKEN_TEXT_BUFFER: appends '@' to the
   statement text, finds the label in LABEL_LIST_HEAD (record 0's name is set to the name
   first, as a sentinel, so the search always stops; stopping at 0 means not found) or
   creates it, and while code is being generated (NO_ERRORS_YET) adds a jump block of jump
   kind kind (flag 100h) to the function's block chain (BCC_PARSE_BUFFER) */
void PARSE_ASM_JUMP_LABEL(u16 kind)
{
    BCC_LEX_SPECIAL(0x40);
    u16 name = BCC_SYMBOL_CREATE(TOKEN_TEXT_BUFFER_P, 0x31);
    LABEL_W(0, LABEL_NAME) = name;
    u16 label = LABEL_LIST_HEAD;
    while (LABEL_W(label, LABEL_NAME) != name)
        label = LABEL_W(label, LABEL_NEXT);
    if (!label) {
        label = ALLOC_LABEL_RECORD();
        LABEL_W(label, LABEL_NAME) = name;
        u16 block = NEW_LABEL_IF_ENABLED();     /* may grow the pool: called first */
        LABEL_W(label, LABEL_BLOCK) = block;
        LABEL_W(label, LABEL_TEMPS) = 0;
        LABEL_W(label, LABEL_SERIAL_LOW) = 0;
        LABEL_W(label, LABEL_SERIAL_HIGH) = 0x7FFF;
    }
    if (NO_ERRORS_YET) {
        u16 node = NEW_JUMP_BLOCK(LABEL_W(label, LABEL_BLOCK), TOKEN_FILE_NODE, TOKEN_LINE, TOKEN_FILE_NODE, TOKEN_LINE);
        CNODE_W(node, CNODE_JUMP_KIND) = kind;
        CNODE_W(node, CNODE_FLAGS) |= 0x100;
        APPEND_BLOCK_CHAIN(BCC_PARSE_BUFFER, node, LOOP_NEST_FACTOR);
    }
}
