/* tcheck.c: from tc101/tcc/src/parser/TCHECK.C (overlay ovr115): the parser's small token
   helpers, one source file each in the original (each reached through an overlay stub under
   another name: REQUIRE_TOKEN_ELSE_ERROR, BCC_TREE_ASSERT, TOKEN_IS_TYPE_START,
   EXPECT_TOKEN_ELSE_REPORT).  The port keeps them together and calls them by their
   definitions' names.  (bc20/port/src/parser/tokcheck.c translates 2.0's TCHECK.C, TASSERT.C,
   TYPSTART.C and TCALL.C.)

   Carried from bc20/port/src/parser/tokcheck.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): REQUIRE_TOKEN_BODY (the source the same). */
#include "port.h"
#include "data.h"
#include "msg.h"
#include "token.h"
#include "protos.h"

/* TCHECK.C: the current token consumed if it is the expected one (context), else error
   reported against it; the token is not skipped on error */
void REQUIRE_TOKEN_BODY(u16 context, i16 error)
{
    if (CURRENT_TOKEN == context)
        ADVANCE_TOKEN();
    else
        REPORT_CURRENT_TOKEN(error);
}
