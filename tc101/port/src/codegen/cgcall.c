/* cgcall.c: from tc101/tcc/src/codegen/CGCALL.C (overlay ovr175): code ops for a function
   call node.  GENERATE_CALL first offers the call to GENERATE_INTRINSIC_CALL; otherwise it
   pushes the arguments, emits the call and the stack clean-up, and returns the result op
   pair.  Arguments come as a left-leaning chain of EXPR_OP 2Bh nodes; each is pushed as whole
   words, and the bytes pushed are counted.

   Carried from bc20/port/src/codegen/cgcall.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): PUSH_ARGUMENT_CHAIN (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"

/* one argument pushed; the bytes it takes, rounded up to whole words */
static u16 push_one(u16 value)
{
    u16 total = ARGUMENT_STACK_SIZE(value);
    PUSH_ARGUMENT(value);
    if (total & 1)
        ++total;
    return total;
}

/* the same in the opposite order (left operand first); arguments whose EXPR_NODE_FLAGS2
   byte is set are skipped */
i16 PUSH_ARGUMENT_CHAIN(u16 value)
{
    if (!value)
        return 0;
    if (EXPR_W(value, EXPR_OP) == 0x2B) {
        u16 result = (u16)PUSH_ARGUMENT_CHAIN(EXPR_W(value, EXPR_LEFT));
        return (i16)(result + (u16)PUSH_ARGUMENT_CHAIN(EXPR_W(value, EXPR_RIGHT)));
    }
    if (EXPR_B(value, EXPR_NODE_FLAGS2) != 0)
        return 0;
    return (i16)push_one(value);
}
