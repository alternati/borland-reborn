/* lookahd.c: from tc101/tcc/src/parser/LOOKAHD.C (overlay ovr083): lookahead for the C++ front end's hardest
   question, whether the text ahead declares something or is an expression ("T (x);",
   "(T)(x)").  These functions read the tokens with ADVANCE_TOKEN and return 1 when they
   have the shape of a declaration or type name; they run inside a recording
   (BCC_PARSE_PUSH, undone by BCC_PARSE_POP) so that the real parser can read the tokens
   again.  TYPE_FLAGS bits: 8 type keywords, 4 probably other declaration specifiers,
   2000h probably modifiers (near, far, cdecl), 10h tokens that can follow '(' in a
   declarator, 800h and 1000h tokens allowed inside a bracketed or parenthesised group.
   Token 67h is '::'; a name followed by it is a qualifier, not a type name.

   Carried from bc20/port/src/parser/lookahd.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): SKIP_BALANCED_TOKENS (the source the same);
   SCAN_TYPE_SPECIFIERS (the same but for names and constants); the file's other functions
   are not translated yet. */
#include "port.h"
#include "data.h"
#include "token.h"
#include "protos.h"

#define FLAGS(token) TYPE_FLAGS_AT(token)

static u16 peek_kind(void)
{
    PEEK_TOKEN();
    return W(TOKEN_TYPE_P);
}

static int type_start(void) { return TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P) != 0; }

/* the declaration specifiers skipped (type keywords, modifiers, a struct/union/class/enum
   head, or one type name).  A second plain identifier after a type is the declarator and
   ends the scan with 1; a struct head followed by '{' skips the whole body.  0 when a
   struct keyword has no name after it */
u8 SCAN_TYPE_SPECIFIERS(void)
{
    u8 seen = 0;
    while (type_start() && peek_kind() != 0x67) {
        while (type_start() && peek_kind() != 0x67) {
            if (CURRENT_TOKEN == TOK_STRUCT || CURRENT_TOKEN == TOK_UNION || CURRENT_TOKEN == TOK_CLASS || CURRENT_TOKEN == TOK_ENUM) {
                seen = 1;
                ADVANCE_TOKEN();
                if (CURRENT_TOKEN == TOK_IDENT && peek_kind() == 5) {
                    ADVANCE_TOKEN();
                    return SKIP_BALANCED_TOKENS(0xFFFF, 5, 6);
                }
                if (CURRENT_TOKEN != TOK_IDENT)
                    return 0;
            } else if (FLAGS(CURRENT_TOKEN) & 4)
                seen = 1;
            else if (CURRENT_TOKEN == TOK_IDENT) {
                if (seen)
                    return 1;
                seen = 1;
            }
            ADVANCE_TOKEN();
        }
    }
    return 1;
}


/* a group starting at the current token opening ('(' 1, '[' 3, '{' 5) skipped up to and
   with its matching closing token, with only commas, nested groups and tokens with a
   TYPE_FLAGS bit of mask inside.  1 if the group was closed, 0 if a token not allowed
   came first */
u8 SKIP_BALANCED_TOKENS(u16 mask, u16 opening, u16 closing)
{
    u16 depth = 0;
    do {
        while ((CURRENT_TOKEN == TOK_COMMA || ((FLAGS(CURRENT_TOKEN) & mask) && CURRENT_TOKEN != opening && CURRENT_TOKEN != closing)) &&
               depth > 0)
            ADVANCE_TOKEN();
        if (CURRENT_TOKEN == opening) {
            ++depth;
            ADVANCE_TOKEN();
        } else if (CURRENT_TOKEN == closing && depth > 0) {
            --depth;
            ADVANCE_TOKEN();
        }
    } while (depth > 0 && ((FLAGS(CURRENT_TOKEN) & mask) || CURRENT_TOKEN == opening || CURRENT_TOKEN == closing ||
                           CURRENT_TOKEN == TOK_COMMA));
    return depth == 0;
}
