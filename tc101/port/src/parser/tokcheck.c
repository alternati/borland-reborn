/* tokcheck.c: from tc101/tcc/src/parser/TASSERT.C (overlay ovr115),
   after bc20/bcc's TCHECK.C, TASSERT.C, TYPSTART.C and TCALL.C: the
   parser's small token helpers, one source file each in the original (each reached through
   an overlay stub under another name: REQUIRE_TOKEN_ELSE_ERROR, BCC_TREE_ASSERT,
   TOKEN_IS_TYPE_START, EXPECT_TOKEN_ELSE_REPORT).  The port keeps them together and calls
   them by their definitions' names.

   Carried from bc20/port/src/parser/tokcheck.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): TREE_ASSERT (the source the same); the file's
   other functions are not translated yet.

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   TOKEN_IS_TYPE_START_BODY (1.01: the name at offset 10 of the token record). */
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

/* ---- stage 10c part 5 ---- */

/* TYPSTART.C: nonzero if the token record starts a type name: an identifier (TOK_IDENT)
   whose name TYPE_LOOKUP finds as a type, a type keyword (TYPE_FLAGS bit 8), or in C++ '~'
   (a destructor name).  The last test is a bitwise & of the flag and the comparison, as in
   the original.  1.01's token record (struct C24Token under -a) has the name at offset 10
   (2.0 9) */
i16 TOKEN_IS_TYPE_START_BODY(farptr node)
{
    u16 token = W(node);
    if (token == TOK_IDENT)
        return TYPE_LOOKUP(W(fp_add(node, 10))) != 0;
    return (TYPE_FLAGS_AT(token) & 8) || (CPP_MODE & (token == TOK_TILDE));
}
