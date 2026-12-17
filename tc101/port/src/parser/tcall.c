/* tcall.c: from tc101/tcc/src/parser/TCALL.C (overlay ovr115): the parser's small token
   helpers, one source file each in the original (each reached through an overlay stub under
   another name: REQUIRE_TOKEN_ELSE_ERROR, BCC_TREE_ASSERT, TOKEN_IS_TYPE_START,
   EXPECT_TOKEN_ELSE_REPORT).  The port keeps them together and calls them by their
   definitions' names.  (bc20/port/src/parser/tokcheck.c translates 2.0's TCHECK.C, TASSERT.C,
   TYPSTART.C and TCALL.C.)

   Carried from bc20/port/src/parser/tokcheck.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): TREE_INVOKE (the source the same). */
#include "port.h"
#include "data.h"
#include "msg.h"
#include "token.h"
#include "protos.h"

/* TCALL.C: as REQUIRE_TOKEN_BODY, but the message (first) has a far pointer argument
   given as its high (second) and low (third) words, and an error starts error recovery */
void TREE_INVOKE(u16 context, u16 first, u16 second, u16 third)
{
    if (CURRENT_TOKEN == context)
        ADVANCE_TOKEN();
    else {
        REPORT_DIAGNOSTIC((i16)first, (i32)((u32)second << 16 | third), 0);
        IN_ERROR_RECOVERY = 1;
    }
}
