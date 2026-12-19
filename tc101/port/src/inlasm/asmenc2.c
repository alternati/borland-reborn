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
   and constants); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   FIND_ASM_MEMBER, PARSE_ASM_MEMBER (1.01's source says it in other statements).

   1.01: PARSE_ASM_MEMBER's assembler tokens one lower; FIND_ASM_MEMBER searches enum tags
   too (2.0 left them out).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   ENCODE_ASM_SYMBOL_ALT (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "fields.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"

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


/* finds a data member called name for ".name" without a type: first in the struct tags of
   every scope from CURRENT_SCOPE out to (not including) the global scope, then in the type
   of every symbol of the whole name table whose name-space kind is 2 (tags) and which is
   not an enum.  Returns the member record or 0 */
u16 FIND_ASM_MEMBER(u16 name)
{
    for (u16 scope = CURRENT_SCOPE; scope != GLOBAL_SCOPE; scope = SCOPE_W(scope, SCOPE_PARENT))
        for (u16 entry = SCOPE_W(scope, SCOPE_TAGS); entry; entry = SYM_W(entry, SYM_NEXT)) {
            u16 result = FIND_MEMBER_BY_NAME(name, SYM_W(entry, SYM_TYPE));
            if (result)
                return result;
        }
    for (i16 bucket = 0; bucket < 0x400; bucket++)
        for (u16 chain = NAME_HASH_TABLE_AT(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 entry = NAME_W(chain, NAME_SYMBOLS); entry; entry = SYM_W(entry, SYM_NEXT))
                if ((SYM_B(entry, SYM_STORAGE_CLASS) & 7) == 2) {   /* 1.01: enum tags not left out */
                    u16 result = FIND_MEMBER_BY_NAME(name, SYM_W(entry, SYM_TYPE));
                    if (result)
                        return result;
                }
    return 0;
}

#define TOKEN_TYPE W(TOKEN_TYPE_P)

#define TOKEN_CONST_VALUE_LOW W(TOKEN_CONST_VALUE_P)

#define TEXT(i) B(fp_add(TOKEN_TEXT_BUFFER_P, (i)))

static farptr name_text(u16 name)
{
    return MK_FP(W(DSPTR(NAME_W(name, NAME_TEXT_BANK))), NAME_W(name, NAME_TEXT_OFFSET));
}

/* '.' in an asm operand: ".member" or "(type).member" (the type must be a struct).  A data
   member (MEMB_FLAGS kind 0) found in the type, or by FIND_ASM_MEMBER, turns
   TOKEN_TEXT_BUFFER into "+offset" (MEMB_VALUE); otherwise the '.' goes on as an ordinary
   character.  Returns 1 when done, 0 at the end of the line or ';', 2 after an error */
i16 PARSE_ASM_MEMBER(void)
{
    u16 node = 0;
    i16 token = SCAN_ASM_TOKEN();
    if (token == 1) {
        ADVANCE_TOKEN();
        if (!TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P)) {
            REPORT_CURRENT_TOKEN(MSG_EXPRESSION_SYNTAX);
            return 2;
        }
        node = PARSE_TYPE_NAME(3);
        LEX_NEXT_TOKEN();
        if (!node)
            return 0;
        if (TYPE_W(node, TYPE_KIND) != 0x13) {
            REPORT_CURRENT_TOKEN(MSG_NOT_ALLOWED_TYPE);
            node = 0;
        }
        if (TOKEN_TYPE != 0x31) {
            REPORT_CURRENT_TOKEN(MSG_INVALID_USE_DOT);
            return 2;
        }
        STRING_COPY(TOKEN_TEXT_BUFFER_P, name_text(TOKEN_CONST_VALUE_LOW));
        token = 0x31;
    }
    switch (token) {
    case 0x31:
    case 0x74:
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
        u16 name = BCC_SYMBOL_CREATE(TOKEN_TEXT_BUFFER_P, 0x31);
        u16 member = node == 0 ? FIND_ASM_MEMBER(name) : FIND_MEMBER_BY_NAME(name, node);
        if (member && (MEMBER_B(member, MEMB_FLAGS) & 3) == 0) {
            TEXT(0) = '+';
            RTL_ITOA10((i16)MEMBER_W(member, MEMB_VALUE), fp_add(TOKEN_TEXT_BUFFER_P, 1));
        } else
            BCC_LEX_SPECIAL('.');
        break;
    }
    default:
        BCC_LEX_SPECIAL('.');
        if (token == TOK_ASM_EOL)
            return 0;
        if (token == 7)
            return 0;
    }
    return 1;
}

/* ---- stage 10c part 6 ---- */

#ifndef OPTION_UNDERSCORES
#define OPTION_UNDERSCORES B(OPTION_UNDERSCORES_P)
#endif
#ifndef STRING_POOL_SEG
#define STRING_POOL_SEG W(STRING_POOL_SEG_P)
#endif
#define HEX_LETTER(n, s) ((u8)((u8)((n) >> (s) & 15) + 'a'))

/* the C++ form of ENCODE_ASM_SYMBOL (symbols of the C++ front end): a global or external
   by its public name (pascal upper case, '_' before with -u), a static (after the data
   group and ':') or local by 1Ah and the four letters of its variable entry, a constant by
   its value.  1.01: only the assembly-output form; the 1Ah marker is stored before the
   variable entry is made */
void ENCODE_ASM_SYMBOL_ALT(void)
{
    u16 symbol = BCC_SYMBOL_CREATE(TOKEN_TEXT_BUFFER_P, 0x31);
    u16 node = LOOKUP_NAME(symbol);
    if (node == 0)
        return;
    SYM_B(node, SYM_FLAGS) |= 4;                        /* SYF_USED */
    if (TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND) != TK_FUNCTION)
        SYM_B(node, SYM_FLAGS) |= 2;                    /* SYF_ASSIGNED */
    TEXT(0) = 0;
    farptr dest = TOKEN_TEXT_BUFFER_P;
    switch (SYM_B(node, SYM_STORAGE_CLASS) >> 3) {
    case 1:                                             /* SC_GLOBAL */
        if (TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND) != TK_FUNCTION && DATA_GROUP_NAME) {
            STRING_COPY(TOKEN_TEXT_BUFFER_P, MK_FP(STRING_POOL_SEG, DATA_GROUP_NAME));
            STRING_APPEND(TOKEN_TEXT_BUFFER_P, STR_COLON_P);
        }
        /* then written as an external */
        /* fall through */
    case 2: {                                           /* SC_EXTERN */
        dest = fp_add(TOKEN_TEXT_BUFFER_P, STRING_LENGTH(TOKEN_TEXT_BUFFER_P));
        farptr p = name_text(SYM_W(node, SYM_NAME));
        if (SYM_B(node, SYM_FLAGS) & 0x40) {            /* SYF_PASCAL */
            while (SB(p)) {
                B(dest) = (u8)RTL_TOUPPER(SB(p));
                dest = fp_add(dest, 1);
                p = fp_add(p, 1);
            }
            B(dest) = 0;
        } else {
            if (OPTION_UNDERSCORES) {
                B(dest) = '_';
                dest = fp_add(dest, 1);
            }
            STRING_COPY(dest, p);
        }
        break;
    }
    case 3:                                             /* SC_STATIC */
        if (TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND) != TK_FUNCTION && DATA_GROUP_NAME) {
            STRING_COPY(dest, MK_FP(STRING_POOL_SEG, DATA_GROUP_NAME));
            STRING_APPEND(dest, STR_COLON_P);
            dest = fp_add(dest, STRING_LENGTH(dest));
        }
        /* then the marker after the prefix */
        /* fall through */
    case 4:
    case 5:
    case 6: {
        B(dest) = 0x1A;
        u16 prepared = PREPARE_SYMBOL(node);
        u16 flags = GET_PREPARED_FLAGS(PREPARE_SYMBOL(node));
        u16 entry = FIND_OR_ADD_VARIABLE(prepared, 0, flags);
        ++VAR_W(entry, VAR_USE_COUNT);
        VAR_B(entry, VAR_FLAGS) |= 4;                   /* VARF_IN_MEMORY */
        B(fp_add(dest, 1)) = HEX_LETTER((u32)entry, 12);
        B(fp_add(dest, 2)) = HEX_LETTER((u32)entry, 8);
        B(fp_add(dest, 3)) = HEX_LETTER((u32)entry, 4);
        B(fp_add(dest, 4)) = HEX_LETTER((u32)entry, 0);
        B(fp_add(dest, 5)) = 0;
        break;
    }
    case 9:                                             /* SC_CONSTANT */
        RTL_ITOA10((i16)SYM_W(node, SYM_STORAGE), TOKEN_TEXT_BUFFER_P);
        break;
    default:
        REPORT_ERROR(MSG_IMPROPER_USE_TYPEDEF);
    }
}
