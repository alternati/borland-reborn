/* clsmemb.c: from tc101/tcc/src/cpp/CLSMEMB.C (overlay ovr118): the body of a struct, union
   or class: the member declarations between the braces, their layout, and enum bodies.
   Members are declared newest first; TYPE_REVERSE puts a member list in order.

   Carried from bc20/port/src/cpp/clsmemb.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): TYPE_REVERSE (1.01's source naming fields and constants that 2.0's
   wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   TYPE_SKIP2 (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

/* reverses a member list in place (members are declared newest first) and returns the new
   head */
u16 TYPE_REVERSE(u16 member)
{
    u16 previous = 0;
    while (member != 0) {
        u16 next = W(MK_FP(MEMBER_SEGMENT, member));
        W(MK_FP(MEMBER_SEGMENT, member)) = previous;
        previous = member;
        member = next;
    }
    return previous;
}


/* reports and skips extra ';' between member declarations */
void TYPE_SKIP2(void)
{
    if (CURRENT_TOKEN == TOK_SEMICOLON) {
        REPORT_CURRENT_TOKEN(MSG_DECLARATION_TERMINATED);
        while (CURRENT_TOKEN == TOK_SEMICOLON)
            ADVANCE_TOKEN();
    }
}
