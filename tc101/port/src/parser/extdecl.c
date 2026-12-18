/* extdecl.c: from tc101/tcc/src/parser/EXTDECL.C (overlay ovr053): the top level of the C++
   front end's parse (which also compiles C when CPP_MODE is clear).  C0RELINK moves a
   block-scope extern's symbol from its name's head list into the current scope's list.

   Carried from bc20/port/src/parser/extdecl.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): C0RELINK (1.01's source naming fields and constants that 2.0's wrote
   as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PARSE_EXTERNAL_DECLARATIONS (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

#define HEAD(n) NAME_W((n), 0)

/* moves symbol input from the head list of its name into the current scope's name list,
   unless the current scope is the file scope; also sets its name-space kind to 1.  Used
   in C when a block-scope extern refers to a symbol found elsewhere */
void C0RELINK(u16 input)
{
    u16 record = input;
    SYM_B(record, SYM_STORAGE_CLASS) = (SYM_B(record, SYM_STORAGE_CLASS) & 0xF8) | 1;
    if (SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES) != GLOBAL_SCOPE_NAMES) {
        u16 current = HEAD(SYM_W(record, SYM_NAME));
        u16 previous = 0;
        while (current != record) {
            previous = current;
            current = SYM_W(current, SYM_NEXT);
        }
        if (!previous)
            HEAD(SYM_W(record, SYM_NAME)) = SYM_W(record, SYM_NEXT);
        else
            SYM_W(previous, SYM_NEXT) = SYM_W(record, SYM_NEXT);
        SYM_W(record, SYM_NEXT) = SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES);
        SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES) = record;
    }
}


#define TOKEN_TYPE W(TOKEN_TYPE_P)

static u16 peek_kind(void)
{
    PEEK_TOKEN();
    return TOKEN_TYPE;
}

/* the whole compilation unit.  An empty file is an error unless checks are relaxed; stray
   semicolons are skipped */
void PARSE_EXTERNAL_DECLARATIONS(void)
{
    INIT_PARSER();
    if (CURRENT_TOKEN == 0 && !NOT_ANSI_FLAG)
        REPORT_CURRENT_TOKEN(MSG_FILE_MUST_CONTAIN);
    while (CURRENT_TOKEN != 0) {
        while ((NOT_ANSI_FLAG || CPP_MODE) && CURRENT_TOKEN == TOK_SEMICOLON)
            ADVANCE_TOKEN();
        if (CURRENT_TOKEN == 0)
            break;
        if (CURRENT_TOKEN == TOK_EXTERN && peek_kind() == 0x34) {
            ADVANCE_TOKEN();
            C0LINKAGE();
            if (CURRENT_TOKEN == TOK_LBRACE)
                ADVANCE_TOKEN();
            else {
                if (CURRENT_TOKEN != TOK_LBRACE && CURRENT_TOKEN != 0)
                    C0DECL();
                C0UNLINK();
            }
        } else if (CURRENT_TOKEN == TOK_RBRACE) {
            C0UNLINK();
            ADVANCE_TOKEN();
        } else if (CURRENT_TOKEN != TOK_LBRACE && CURRENT_TOKEN != 0)
            C0DECL();
        else {
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
            IN_ERROR_RECOVERY = 1;
            ADVANCE_TOKEN();
            SKIP_TO_SYNC_TOKEN(TOK_EXTERN);
        }
    }
    if (CPP_MODE)
        PROCESS_DEFERRED_DECLS();
    CHECK_FILE_SYMBOLS();
}
