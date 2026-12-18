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

   1.01: the push op is OPC_PUSH_W, 93h in 1.01's numbering of code ops (2.0: 94h).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PUSH_ARGUMENT (the same but for names and constants).

   1.01: OPC_PUSH_B 92h (2.0: 93h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "msg.h"
#include "token.h"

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

#define LOW(pair) ((u16)(pair))

#define HIGH(pair) ((u16)((pair) >> 16))

/* generates argument value and pushes it.  For 32-bit values: &x as a far pointer pushes
   segment and offset of x without computing it; op 2Dh (a segment:offset pair) pushes both
   parts; a near pointer cast to far (op 35h) pushes the segment register its type implies,
   then the offset; a _seg value cast to far pushes it and offset 0.  A struct argument that
   PUSH_STRUCT_VALUE reports as fitting a scalar is pushed again as that scalar.  Taking the
   address of a floating object sets CODE_OUTPUT_FLAGS bit 2 */
void PUSH_ARGUMENT(u16 value)
{
    u32 operand;
    if (EXPR_W(value, EXPR_OP) == EOP_ADDR && (EXPR_FLAGS_AT(EXPR_W(EXPR_W(value, EXPR_LEFT), EXPR_KIND)) & 2))
        CODE_OUTPUT_FLAGS |= 2;
    for (;;) {
        switch (EXPR_W(value, EXPR_KIND)) {
        case TK_FAR_PTR:
        case TK_HUGE_PTR:
            if (EXPR_W(value, EXPR_OP) == EOP_ADDR) {
                PUSH_ADDRESS_ARGUMENT(EXPR_W(value, EXPR_LEFT));
                return;
            }
            if (EXPR_W(value, EXPR_OP) == 45) {
                PUSH_ARGUMENT(EXPR_W(value, EXPR_LEFT));
                PUSH_ARGUMENT(EXPR_W(value, EXPR_RIGHT));
                return;
            }
            /* fall through */
        case TK_LONG:
        case TK_ULONG:
            if (EXPR_W(value, EXPR_OP) == 53 && EXPR_W(EXPR_W(value, EXPR_LEFT), EXPR_KIND) == TK_NEAR_PTR) {
                value = EXPR_W(value, EXPR_LEFT);
                u16 flags = (u16)CALL_FAR(GET_TYPE_FLAGS_ALT_HOOK, A16(EXPR_W(value, EXPR_TYPE)));
                i8 reg = SEGMENT_REGISTER_CODE(flags);
                push(NEW_CODE_NODE(8, 0, (u16)(i16)reg, 0));
                operand = GENERATE_EXPRESSION(value, 1);
                push(LOW(operand));
            } else if (EXPR_W(value, EXPR_OP) == 53 && EXPR_W(EXPR_W(value, EXPR_LEFT), EXPR_KIND) == TK_SEG_PTR) {
                operand = GENERATE_EXPRESSION(EXPR_W(value, EXPR_LEFT), 1);
                push(LOW(operand));
                push(constant(10, 0));
            } else {
                operand = GENERATE_EXPRESSION(value, 1);
                push(HIGH(operand));
                push(LOW(operand));
            }
            return;
        case TK_SHORT: case TK_USHORT: case TK_INT: case TK_UINT: case TK_NEAR_PTR: case TK_SEG_PTR:
            operand = GENERATE_EXPRESSION(value, 1);
            push(LOW(operand));
            return;
        case TK_CHAR:
        case TK_UCHAR:
            operand = GENERATE_EXPRESSION(value, 1);
            NEW_CODE_NODE(0x92 /* 1.01: OPC_PUSH_B (2.0: 93h) */, 0, LOW(operand), 0);
            return;
        case TK_FLOAT: case TK_DOUBLE: case TK_LDOUBLE:
            PUSH_FLOAT_ARGUMENT(value);
            return;
        case TK_STRUCT:
        case TK_UNION:
            if (PUSH_STRUCT_VALUE(value))
                continue;
            return;
        default:
            return;
        }
    }
}
