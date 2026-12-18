/* cgcall.c: from tc101/tcc/src/codegen/CGCALL.C (overlay ovr175): code ops for a function
   call node.  GENERATE_CALL first offers the call to GENERATE_INTRINSIC_CALL; otherwise it
   pushes the arguments, emits the call and the stack clean-up, and returns the result op
   pair.  Arguments come as a left-leaning chain of EXPR_OP 2Bh nodes; each is pushed as whole
   words, and the bytes pushed are counted.

   Carried from bc20/port/src/codegen/cgcall.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): PUSH_ARGUMENT_CHAIN (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PUSH_ADDRESS_ARGUMENT (the same but for names and constants).

   1.01: the push op is OPC_PUSH_W, 93h in 1.01's numbering of code ops (2.0: 94h). */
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


static u16 constant(u8 kind, i32 value)
{
    return NEW_CONSTANT_NODE(kind, (u16)((u32)value >> 16), (u16)value);
}

static void push(u16 value)
{
    NEW_CODE_NODE(0x93, 0, value, 0);       /* 1.01: OPC_PUSH_W is 93h (2.0: 94h) */
}

/* pushes the far address of object input: for a global symbol (op 1) its segment (op 12)
   and offset (op 13); for others SS (register 15) and the offset of the object (op 13), or
   for expression op 7 the parameter-area address (op 14) */
void PUSH_ADDRESS_ARGUMENT(u16 input)
{
    u16 result;
    if (EXPR_W(input, EXPR_OP) == 1) {
        result = NEW_VARIABLE_NODE(12, EXPR_W(input, EXPR_LEFT), 0, EXPR_B(input, EXPR_QUAL_FLAGS));
        push(result);
        result = NEW_VARIABLE_NODE(13, EXPR_W(input, EXPR_LEFT), EXPR_W(input, EXPR_RIGHT), EXPR_B(input, EXPR_QUAL_FLAGS));
    } else if (EXPR_W(input, EXPR_OP) == 7) {
        push(NEW_CODE_NODE(8, 0, 15, 0));
        result = constant(14, 0);
    } else {
        push(NEW_CODE_NODE(8, 0, 15, 0));
        result = NEW_VARIABLE_NODE(13, EXPR_W(input, EXPR_LEFT), EXPR_W(input, EXPR_RIGHT), EXPR_B(input, EXPR_QUAL_FLAGS));
    }
    push(result);
}
