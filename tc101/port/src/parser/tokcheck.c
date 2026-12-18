/* tokcheck.c: from tc101/tcc/src/parser/TASSERT.C (overlay ovr115),
   after bc20/bcc's TCHECK.C, TASSERT.C, TYPSTART.C and TCALL.C: the
   parser's small token helpers, one source file each in the original (each reached through
   an overlay stub under another name: REQUIRE_TOKEN_ELSE_ERROR, BCC_TREE_ASSERT,
   TOKEN_IS_TYPE_START, EXPECT_TOKEN_ELSE_REPORT).  The port keeps them together and calls
   them by their definitions' names.

   Carried from bc20/port/src/parser/tokcheck.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): TREE_ASSERT (the source the same); the file's
   other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "msg.h"
#include "token.h"
#include "protos.h"

/* TASSERT.C: a list separator: a comma consumed; unless context (the token that closes
   the list, left for the caller) is current, ", expected" reported */
void TREE_ASSERT(u16 context)
{
    if (CURRENT_TOKEN == TOK_COMMA)
        ADVANCE_TOKEN();
    else if (CURRENT_TOKEN != context)
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);
}
