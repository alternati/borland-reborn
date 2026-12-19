/* bitfield.c: from tc101/tcc/src/codegen/BITFIELD.C (overlay ovr174): code for bit-field
   accesses, called from GENERATE_EXPRESSION for a bit-field node (EXPR_OP 33h: EXPR_LEFT the
   containing storage unit, EXPR_BIT_SHIFT the bit offset, EXPR_BIT_WIDTH the width).  A field
   that fits in the low byte (shift+width <= 8) is accessed as a char, otherwise as an int.
   Loading extracts the field with shifts (signed: left to the top, then arithmetic right) or
   shift and mask (unsigned kinds, EXPR_FLAGS 20h).  Storing clears the field with AND and sets
   it with OR; increments read, add, mask and merge.  Results are an op pair packed in a long
   (low word the value's op; high word 0).  Code ops: 45h SHL, 47h SHR, 49h SAR, 4Ah/4Bh AND
   byte/word, 4Ch/4Dh OR byte/word, 1Fh ADD, 28h SUB, 98h a copy into a register, constants 9
   (byte, also shift counts) and 10 (word).  COP_FLAGS 2 on an AND/OR means it works on its
   left operand in place.

   Carried from bc20/port/src/codegen/bitfield.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): GENERATE_BITFIELD_OP_ASSIGN (the source the same).

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's C beside it
   (carry.tsv: similar): GENERATE_BITFIELD_LOAD (a static far function in 1.01),
   GENERATE_BITFIELD_STORE, GENERATE_BITFIELD_INC_DEC, NEW_SHIFT_NODE.  1.01: the copy into a
   register is OPC_COPY_W, 97h (2.0: 98h); TREE_HAS_SIDE_EFFECTS_HOOK's result tested as an
   int.  Without keep the result's low word is whatever TCC.EXE's stack held (UNSET_RETURN,
   as in bc20/port). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "exprop.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "codeop.h"
#include "backend.h"

/* compound assignment to a bit-field: rewritten into field = field op value and generated
   normally; second is the keep-result flag */
u32 GENERATE_BITFIELD_OP_ASSIGN(u16 first, u16 second)
{
    u16 node = (u16)CALL_FAR(EXPAND_COMPOUND_ASSIGN_HOOK, A16(first));
    return UNSET_PASS(GENERATE_EXPRESSION(node, second));
}

#define LOW(pair) ((u16)(pair))
#define WITH_LOW(pair, low) (((pair) & 0xFFFF0000u) | (u16)(low))

/* a constant op of kind holding value (sign-extended to a long as the int it is) */
static u16 constant(u8 kind, i32 value)
{
    return NEW_CONSTANT_NODE(kind, (u16)((u32)value >> 16), (u16)value);
}

/* the value of bit-field node input.  Retypes the storage-unit node to char or int first,
   then generates it and isolates the field */
i32 GENERATE_BITFIELD_LOAD(u16 input)
{
    i16 shift = EXPR_SC(input, EXPR_BIT_SHIFT), width = EXPR_SC(input, EXPR_BIT_WIDTH), mask;
    u16 node = EXPR_W(input, EXPR_LEFT);
    if (shift + width <= 8) {
        EXPR_W(node, EXPR_KIND) = TK_CHAR;
        mask = 255;
    } else {
        EXPR_W(node, EXPR_KIND) = TK_INT;
        mask = -1;
    }
    u32 value = GENERATE_EXPRESSION(node, 1);
    if (!(EXPR_FLAGS_AT(EXPR_W(input, EXPR_KIND)) & KF_UNSIGNED)) {
        i16 amount = (i16)(16 - (shift + width));
        if (amount)
            value = WITH_LOW(value, NEW_SHIFT_NODE(LOW(value), OPC_SHL_W, amount));
        amount = (i16)(16 - width);
        if (amount)
            value = WITH_LOW(value, NEW_SHIFT_NODE(LOW(value), OPC_SAR_W, amount));
    } else {
        i16 amount = (i16)((1 << width) - 1);
        if (shift)
            value = WITH_LOW(value, NEW_SHIFT_NODE(LOW(value), OPC_SHR_W, shift));
        u16 c = constant(OPC_CONST_W, (i16)(amount & mask));
        value = WITH_LOW(value, NEW_CODE_NODE(OPC_AND_W, 0, LOW(value), c));
    }
    return (i32)value;
}

/* dest = source for bit-field node dest; keep non-zero means the assigned value is needed
   as the result (it is then returned, masked to the field width; otherwise the result's
   low word is whatever the original's stack held).  A one-bit field set from a constant
   becomes a single OR or AND; a constant source is shifted at compile time; other sources
   are masked, shifted into place and ORed in after the field is cleared */
u32 GENERATE_BITFIELD_STORE(u16 dest, u16 source, u16 keep)
{
    i16 width = EXPR_SC(dest, EXPR_BIT_WIDTH), shift = EXPR_SC(dest, EXPR_BIT_SHIFT);
    i16 mask = (i16)((1 << width) - 1), clear = (i16)~(mask << shift);
    u8 type, orop, andop;
    u16 result = 0, first = 0;
    u8 result_set = 0;
    if (shift + width <= 8) {
        EXPR_W(EXPR_W(dest, EXPR_LEFT), EXPR_KIND) = TK_CHAR;
        type = OPC_CONST_B;
        orop = OPC_OR_B;
        andop = OPC_AND_B;
        clear &= 0xFF;
        mask &= 0xFF;
    } else {
        type = OPC_CONST_W;
        orop = OPC_OR_W;
        andop = OPC_AND_W;
    }
    if (width == 1 && EXPR_W(source, EXPR_OP) == EOP_CONST) {
        u16 second = LOW(GENERATE_EXPRESSION(EXPR_W(dest, EXPR_LEFT), 1));
        EXPR_L(source, EXPR_VALUE) &= 1;
        if (EXPR_L(source, EXPR_VALUE)) {
            u16 temp = constant(type, (i16)(1 << shift));
            NEW_CODE_NODE(orop, COPF_IN_PLACE, second, temp);
        } else {
            u16 temp = constant(type, clear);
            NEW_CODE_NODE(andop, COPF_IN_PLACE, second, temp);
        }
        result = constant(OPC_CONST_W, EXPR_L(source, EXPR_VALUE));
        result_set = 1;
    } else {
        if (EXPR_W(source, EXPR_OP) != EOP_CONST) {
            first = LOW(GENERATE_EXPRESSION(source, 1));
            first = NEW_CODE_NODE(OPC_AND_W, 0, first, constant(OPC_CONST_W, mask));
        }
        u16 second = LOW(GENERATE_EXPRESSION(EXPR_W(dest, EXPR_LEFT), 1));
        u16 temp = constant(type, clear);
        NEW_CODE_NODE(andop, COPF_IN_PLACE, second, temp);
        if (EXPR_W(source, EXPR_OP) == EOP_CONST) {
            EXPR_L(source, EXPR_VALUE) &= (i32)mask;
            i16 bits = (i16)(EXPR_W(source, EXPR_LEFT) << shift);
            if (bits) {
                first = constant(type, bits);
                NEW_CODE_NODE(orop, COPF_IN_PLACE, second, first);
            }
            if (keep) {
                result = constant(OPC_CONST_W, EXPR_L(source, EXPR_VALUE));
                result_set = 1;
            }
        } else {
            if (keep) {
                result = NEW_CODE_NODE(OPC_COPY_W, 0, first, 0);
                result_set = 1;
            }
            first = NEW_SHIFT_NODE(first, OPC_SHL_W, shift);
            NEW_CODE_NODE(orop, COPF_IN_PLACE, second, first);
        }
    }
    if (!result_set)
        UNSET_RETURN(1);
    return result;
}

/* x++ or x-- (EOP_POSTINC, EOP_POSTDEC; EOP_ADD_ASSIGN and EOP_SUB_ASSIGN are += and -=) on a
   bit-field.  When the storage unit's address has side effects the node is rewritten
   through the hooks instead, so the address is evaluated once.  Otherwise: copy the unit,
   add or subtract 1<<shift, mask to the field, clear the field in memory, OR the new bits
   in.  With keep, the result is the old value (postfix) or the new one, extracted as
   GENERATE_BITFIELD_LOAD does (without keep the result's low word is whatever the
   original's stack held) */
u32 GENERATE_BITFIELD_INC_DEC(u16 node, u16 keep)
{
    u16 field = EXPR_W(node, EXPR_LEFT);
    u16 child = EXPR_W(field, EXPR_LEFT);
    if ((u16)CALL_FAR(TREE_HAS_SIDE_EFFECTS_HOOK, A16(child))) {
        u16 rewritten;
        if (EXPR_W(node, EXPR_OP) == EOP_ADD_ASSIGN || EXPR_W(node, EXPR_OP) == EOP_SUB_ASSIGN)
            rewritten = (u16)CALL_FAR(EXPAND_COMPOUND_ASSIGN_HOOK, A16(node));
        else
            rewritten = (u16)CALL_FAR(EXPAND_INC_DEC_HOOK, A16(node));
        return GENERATE_EXPRESSION(rewritten, keep);
    }
    i16 value = (i16)(1 << EXPR_SC(field, EXPR_BIT_SHIFT));
    u16 operand = LOW(GENERATE_EXPRESSION(child, 1));
    u16 mask = (u16)(((1 << EXPR_SC(field, EXPR_BIT_WIDTH)) - 1) << EXPR_SC(field, EXPR_BIT_SHIFT));
    u16 result = 0;
    u16 temp = NEW_CODE_NODE(OPC_COPY_W, 0, operand, 0);
    if (keep && (i16)EXPR_W(node, EXPR_OP) > EOP_SUB_ASSIGN)
        result = NEW_CODE_NODE(OPC_COPY_W, 0, temp, 0);
    u16 op = EXPR_W(node, EXPR_OP) == EOP_POSTINC || EXPR_W(node, EXPR_OP) == EOP_ADD_ASSIGN
             ? OPC_ADD_W : OPC_SUB_W;
    temp = NEW_CODE_NODE(op, 0, temp, constant(OPC_CONST_W, value));
    temp = NEW_CODE_NODE(OPC_AND_W, 0, temp, constant(OPC_CONST_W, (i32)mask));
    operand = LOW(GENERATE_EXPRESSION(child, 1));
    NEW_CODE_NODE(OPC_AND_W, COPF_IN_PLACE, operand, constant(OPC_CONST_W, (i32)(u16)~mask));
    operand = LOW(GENERATE_EXPRESSION(child, 1));
    NEW_CODE_NODE(OPC_OR_W, COPF_IN_PLACE, operand, temp);
    if (!keep) {
        UNSET_RETURN(1);
        return 0;
    }
    if ((i16)EXPR_W(node, EXPR_OP) <= EOP_SUB_ASSIGN)
        result = temp;
    if (EXPR_FLAGS_AT(EXPR_W(field, EXPR_KIND)) & KF_UNSIGNED) {
        value = (i16)((1 << EXPR_SC(field, EXPR_BIT_WIDTH)) - 1);
        result = NEW_SHIFT_NODE(result, OPC_SHR_W, EXPR_SC(field, EXPR_BIT_SHIFT));
        result = NEW_CODE_NODE(OPC_AND_W, 0, result, constant(OPC_CONST_W, value));
    } else {
        value = (i16)(16 - (EXPR_SC(field, EXPR_BIT_SHIFT) + EXPR_SC(field, EXPR_BIT_WIDTH)));
        result = NEW_SHIFT_NODE(result, OPC_SHL_W, value);
        value = (i16)(16 - EXPR_SC(field, EXPR_BIT_WIDTH));
        result = NEW_SHIFT_NODE(result, OPC_SAR_W, value);
    }
    return result;
}

/* op start shifted by shift op value (OPC_SHL_W, OPC_SHR_W or OPC_SAR_W) by flag bits, or
   start itself when flag is 0 */
u16 NEW_SHIFT_NODE(u16 start, u16 value, i16 flag)
{
    if (flag == 0)
        return start;
    return NEW_CODE_NODE(value, 0, start, constant(OPC_CONST_B, flag));
}
