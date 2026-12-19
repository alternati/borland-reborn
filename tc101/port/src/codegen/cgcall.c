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

   1.01: OPC_PUSH_B 92h (2.0: 93h).

   Stage 10c part 9 writes from 1.01's source, bc20/port's C read beside it:
   SPLIT_ARG_LIST_BY_COUNT. GENERATE_CALL is left for stage 10d: it calls four
   register-argument helpers that 2.0 does not have (COUNT_REGISTER_ARGUMENTS,
   NEXT_REGISTER_ARGUMENT, GENERATE_REGISTER_ARGUMENT, LOAD_REGISTER_ARGUMENT).

   Stage 10d writes from 1.01's source, bc20/port's GENERATE_CALL read beside it:
   GENERATE_CALL and the four register-argument helpers, 1.01's own (no bc20/port
   counterpart). The file is now whole. */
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
#include "codeop.h"
#include "backend.h"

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


/* Stage 10c part 8, written from 1.01's source (bc20/port's C beside it): near statics of
   1.01's CGCALL.C. */

/* pushes the arguments of chain value right operand first (the last argument first, as C
   wants) and returns the number of bytes pushed */
i16 PUSH_ARGUMENT_LIST(u16 value)
{
    if (!value)
        return 0;
    if (EXPR_W(value, EXPR_OP) == EOP_LIST) {
        u16 total = (u16)PUSH_ARGUMENT_LIST(EXPR_W(value, EXPR_RIGHT));
        return (i16)(total + (u16)PUSH_ARGUMENT_LIST(EXPR_W(value, EXPR_LEFT)));
    }
    return (i16)push_one(value);
}

/* the size of argument node's type, rounded up to an even number of bytes */
u16 ARGUMENT_STACK_SIZE(u16 node)
{
    return (u16)(((u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(EXPR_W(node, EXPR_TYPE))) + 1) & 0xFFFE);
}

/* emits the call itself for function expression value and returns the call op; mask is the
   call's register mask.  A call through a pointer (EOP_DEREF): a near pointer to a far
   function gets PUSH CS and a near indirect call; a far pointer gets OPC_CALL_IND_FAR.  A
   direct call names the function symbol in a near or far call op (FLAG_HOOK bit 1: far).
   1.01: the mask is a parameter (2.0: the constant 1055h), and a far pointer held in a
   variable is not forced to memory (2.0 sets its VAR_FLAGS 4); the ops are 1.01's: OPC_PUSHF
   73h, OPC_CALL_REGS 5, OPC_CALL_IND_NEAR 74h, OPC_CALL_IND_FAR 75h, OPC_CALL_NEAR 76h,
   OPC_CALL_FAR 77h (2.0: 73h, 5, 75h, 76h, 77h, 78h) */
u16 EMIT_CALL_INSTRUCTION(u16 value, u16 mask)
{
    u16 size = (u16)CALL_FAR(CALL_KIND_HOOK, A16(EXPR_W(value, EXPR_TYPE)));
    u16 flag = (u16)CALL_FAR(FLAG_HOOK, A16(EXPR_W(value, EXPR_TYPE))) & 1;
    if (EXPR_W(value, EXPR_OP) != EOP_DEREF) {
        if (size == 4)
            NEW_CODE_NODE(OPC_PUSHF, 0, 0, 0);
        return NEW_VARIABLE_NODE(flag ? OPC_CALL_FAR : OPC_CALL_NEAR, EXPR_W(value, EXPR_LEFT), mask, EXPR_B(value, EXPR_QUAL_FLAGS));
    }
    value = EXPR_W(value, EXPR_LEFT);
    constant(OPC_CALL_REGS, mask);
    u32 operand = GENERATE_EXPRESSION(value, 1);
    if (size == 4)
        NEW_CODE_NODE(OPC_PUSHF, 0, 0, 0);
    if (EXPR_W(value, EXPR_KIND) == TK_NEAR_PTR) {
        if (flag)
            push(NEW_CODE_NODE(OPC_REG_W, 0, REG_CS, 0));
        return NEW_CODE_NODE(OPC_CALL_IND_NEAR, 0, LOW(operand), 0);
    }
    if (!flag)
        return NEW_CODE_NODE(OPC_CALL_IND_NEAR, 0, LOW(operand), 0);
    return NEW_CODE_NODE(OPC_CALL_IND_FAR, 0, LOW(operand), HIGH(operand));
}

/* ---- stage 10c part 9, from 1.01's source (carry.tsv: absent) ---- */

/* walks down the left spine of argument chain node, counting CALL_ARG_SPLIT_COUNT down once
   per argument from the innermost one outwards, and returns the chain node where the count
   runs out (or the innermost result once it is negative); GENERATE_CALL splits the list
   there (1.01: a static near function) */
u16 SPLIT_ARG_LIST_BY_COUNT(u16 node)
{
    if (EXPR_W(node, EXPR_OP) == EOP_LIST) {
        u16 result = SPLIT_ARG_LIST_BY_COUNT(EXPR_W(node, EXPR_LEFT));
        if (CALL_ARG_SPLIT_COUNT >= 0) {
            CALL_ARG_SPLIT_COUNT--;
            return node;
        }
        return result;
    }
    CALL_ARG_SPLIT_COUNT--;
    return node;
}

/* ---- stage 10d, from 1.01's source: GENERATE_CALL and 1.01's own register arguments ---- */

/* numbers the arguments of chain node that go in registers, from the innermost (first) one
   outwards, storing each one's first register number + 1 in its EXPR_NODE_FLAGS2 byte; a
   word takes one register, a long or far pointer two; floats and structs never, and the
   count stops at four.  Returns the registers used (1.01 only: 2.0 has no register calls) */
i16 COUNT_REGISTER_ARGUMENTS(u16 node)
{
    i16 count;
    if (EXPR_W(node, EXPR_OP) == EOP_LIST) {
        count = COUNT_REGISTER_ARGUMENTS(EXPR_W(node, EXPR_LEFT));
        node = EXPR_W(node, EXPR_RIGHT);
    } else
        count = 0;
    if (count > 3)
        return count;
    switch (EXPR_W(node, EXPR_KIND)) {
    default:
        EXPR_B(node, EXPR_NODE_FLAGS2) = (u8)(count + 1);
        return (i16)(count + 1);
    case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
        if (count > 2)
            return count;
        EXPR_B(node, EXPR_NODE_FLAGS2) = (u8)(count + 1);
        return (i16)(count + 2);
    case TK_FLOAT: case TK_DOUBLE: case TK_LDOUBLE: case TK_STRUCT: case TK_UNION:
        break;
    }
    return count;
}

/* the argument of chain node still to be done (EXPR_NODE_FLAGS2 positive) with the largest
   register need (EXPR_NODE_FLAGS, sign dropped), or 0 (1.01 only) */
u16 NEXT_REGISTER_ARGUMENT(u16 node)
{
    u16 found;
    if (!node)
        return 0;
    if (EXPR_W(node, EXPR_OP) == EOP_LIST) {
        found = NEXT_REGISTER_ARGUMENT(EXPR_W(node, EXPR_LEFT));
        node = EXPR_W(node, EXPR_RIGHT);
    } else
        found = 0;
    if ((i8)EXPR_B(node, EXPR_NODE_FLAGS2) <= 0)
        return found;
    if (!found)
        return node;
    i16 need = (i8)EXPR_B(node, EXPR_NODE_FLAGS), other = (i8)EXPR_B(found, EXPR_NODE_FLAGS);
    if ((need < 0 ? -need : need) > (other < 0 ? -other : other))
        return node;
    return found;
}

/* generates register argument node (marking it done by negating its EXPR_NODE_FLAGS2
   number) and keeps its result op pair in the node's operand words (1.01 only) */
void GENERATE_REGISTER_ARGUMENT(u16 node)
{
    EXPR_B(node, EXPR_NODE_FLAGS2) = (u8)-EXPR_B(node, EXPR_NODE_FLAGS2);
    u32 operand = GENERATE_EXPRESSION(node, 1);
    EXPR_W(node, EXPR_LEFT) = LOW(operand);
    EXPR_W(node, EXPR_RIGHT) = HIGH(operand);
}

/* loads the result op pair GENERATE_REGISTER_ARGUMENT kept in node into its registers
   (number EXPR_NODE_FLAGS2, and the next one for the high word), with the load ops of
   REGISTER_ARGUMENT_LOAD_OPS (1.01 only) */
void LOAD_REGISTER_ARGUMENT(u16 node)
{
    i16 reg = (i8)EXPR_B(node, EXPR_NODE_FLAGS2);
    EXPR_B(node, EXPR_NODE_FLAGS2) = (u8)-EXPR_B(node, EXPR_NODE_FLAGS2);
    if (EXPR_W(node, EXPR_RIGHT))
        NEW_CODE_NODE(REGISTER_ARGUMENT_LOAD_OPS_AT(reg + 1), 0, EXPR_W(node, EXPR_RIGHT), 0);
    NEW_CODE_NODE(REGISTER_ARGUMENT_LOAD_OPS_AT(reg), 0, EXPR_W(node, EXPR_LEFT), 0);
}

#define CC_CDECL 1                  /* SYMKIND.H */
#define CC_REGISTER 3

/* generates call node input (EXPR_LEFT the function, EXPR_RIGHT the argument chain) and
   returns its result op pair; other is passed on to the intrinsic generator.  1.01: public
   (2.0 static); the intrinsic generator is called through its overlay stub
   GENERATE_INTRINSIC_CALL_STUB, whose body the port calls (the recorder names a call by the
   definition it reaches, as in stage 10c part 8); FLAG_HOOK is asked too, its value unused;
   the call's register mask is 1055h, or for a register call (CC_REGISTER, a kind 2.0
   dropped) the registers the arguments use (REGISTER_ARGUMENT_MASKS) and those the result
   needs, and its OPC_LOST_REGS constant comes after the split; EMIT_CALL_INSTRUCTION takes
   the mask; code ops in 1.01's numbering (OPC_FROM_DX C2h, OPC_FPU_RESULT B2h,
   OPC_CALLEE_POPPED ADh, OPC_ADD_SP ACh; 2.0: C3h, B3h, AEh, ADh) */
i32 GENERATE_CALL(u16 input, u16 other)
{
    i32 result = GENERATE_INTRINSIC_CALL(input, other);
    if (LOW(result) != 0)
        return result;
    i16 kind = (i16)CALL_FAR(CALL_KIND_HOOK, A16(EXPR_W(EXPR_W(input, EXPR_LEFT), EXPR_TYPE)));
    CALL_FAR(FLAG_HOOK, A16(EXPR_W(EXPR_W(input, EXPR_LEFT), EXPR_TYPE)));
    CALL_ARG_SPLIT_COUNT = (i16)CALL_FAR(CALL_ARG_SPLIT_HOOK, A16(EXPR_W(EXPR_W(input, EXPR_LEFT), EXPR_TYPE)));
    i16 count1 = 0, count2 = 0;
    u16 value = EXPR_W(input, EXPR_RIGHT), child = 0, mask;
    if (EXPR_W(input, EXPR_RIGHT) != 0) {
        if (kind != CC_CDECL) {
            child = SPLIT_ARG_LIST_BY_COUNT(value);
            if (CALL_ARG_SPLIT_COUNT < 0) {
                if (EXPR_W(child, EXPR_OP) == EOP_LIST) {
                    u16 saved = child;
                    child = EXPR_W(saved, EXPR_LEFT);
                    EXPR_W(saved, EXPR_LEFT) = 0;
                } else
                    child = 0;
            } else
                value = 0;
        }
        if (kind == CC_REGISTER) {
            i16 count = COUNT_REGISTER_ARGUMENTS(child);
            mask = 0;
            while (count > 0)
                mask |= REGISTER_ARGUMENT_MASKS_AT(--count);
            switch (EXPR_W(input, EXPR_KIND)) {
            case TK_STRUCT: case TK_UNION: {
                u16 size = (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(EXPR_W(input, EXPR_TYPE)));
                if (size == 4)
                    mask |= 5;
                else if (size <= 2)
                    mask |= 1;
                break;
            }
            default:
                mask |= 1;
                break;
            case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
                mask |= 5;
                break;
            }
            constant(OPC_LOST_REGS, mask);
            count1 = (i16)(count1 + PUSH_ARGUMENT_LIST(value));
            count2 = (i16)(count2 + PUSH_ARGUMENT_CHAIN(child));
            u16 arg;
            while ((arg = NEXT_REGISTER_ARGUMENT(child)) != 0)
                GENERATE_REGISTER_ARGUMENT(arg);
            for (arg = child; arg && EXPR_W(arg, EXPR_OP) == EOP_LIST; arg = EXPR_W(arg, EXPR_LEFT))
                EXPR_B(EXPR_W(arg, EXPR_RIGHT), EXPR_NODE_FLAGS2) = (u8)-EXPR_B(EXPR_W(arg, EXPR_RIGHT), EXPR_NODE_FLAGS2);
            if (arg)
                EXPR_B(arg, EXPR_NODE_FLAGS2) = (u8)-EXPR_B(arg, EXPR_NODE_FLAGS2);
            while ((arg = NEXT_REGISTER_ARGUMENT(child)) != 0)
                LOAD_REGISTER_ARGUMENT(arg);
        } else {
            mask = 0x1055;
            constant(OPC_LOST_REGS, mask);
            count1 = (i16)(count1 + PUSH_ARGUMENT_LIST(value));
            count2 = (i16)(count2 + PUSH_ARGUMENT_CHAIN(child));
        }
    } else {
        mask = kind != CC_REGISTER ? 0x1055 : 0;
        constant(OPC_LOST_REGS, mask);
    }
    u16 low = EMIT_CALL_INSTRUCTION(EXPR_W(input, EXPR_LEFT), mask), high = 0;
    switch (EXPR_W(input, EXPR_KIND)) {
    case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
        high = constant(OPC_FROM_DX, 0);
        break;
    case TK_FLOAT: case TK_DOUBLE: case TK_LDOUBLE:
        low = NEW_CODE_NODE(OPC_FPU_RESULT, 0, 0, 0);
        break;
    }
    if (count2)
        constant(OPC_CALLEE_POPPED, count2);
    if (count1)
        constant(OPC_ADD_SP, count1);
    return (i32)((u32)low | (u32)high << 16);
}
