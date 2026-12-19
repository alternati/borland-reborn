/* cgoper.c: from tc101/tcc/src/codegen/CGOPER.C (overlay ovr172): the table-driven core of
   expression code generation, and the code for conversions.  GENERATE_EXPRESSION handles
   the special shapes itself and sends ordinary operator and leaf nodes here.
   GENERATE_OPERATOR generates the operands (binary operators both, the left one first when
   EXPR_NODE_FLAGS is negative; unary operators the left one), then looks up a rule number
   in OPERATOR_RULES (operator*21+value kind) and builds the code ops for that rule.
   GENERATE_CONVERSION does the same for a cast through CONVERSION_RULES (source kind*17 +
   destination kind).  Results are op pairs packed in a long (low word the value or low
   word, high word the high word or segment, 0 when there is none).  Helper names are near
   pointers into DS (STR_PADD and the others); 1055h and 1040h are probably the registers
   each helper call destroys.

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's
   src/codegen/cgoper.c and cgconv.c beside it (carry.tsv: similar): GENERATE_OPERATOR and
   GENERATE_CONVERSION (a static of the same object in 1.01, a file of its own in 2.0).
   1.01: huge pointer arithmetic always calls a helper (padd@, psub@, psba@, pada@, psbp@;
   2.0 can do it inline with __AHSHIFT); a 32-bit store writes the low word first; the
   byte division forms keep the register copy as the dividend (the CBW's result is not
   used) and zero-extend with OPC_MOV_W_B; 1.01's op numbers. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#include "fields.h"
#include "codeop.h"
#include "backend.h"

#define LOW(pair) ((u16)(pair))
#define HIGH(pair) ((u16)((pair) >> 16))
#define PAIR(low, high) ((u32)(u16)(low) | (u32)(u16)(high) << 16)
#define OPTION_TARGET_CPU B(OPTION_TARGET_CPU_P)
#define LEFT_OF(n) EXPR_W((n), EXPR_LEFT), EXPR_W((n), EXPR_RIGHT), EXPR_B((n), EXPR_QUAL_FLAGS)

static u16 constant(u8 kind, u32 value)
{
    return NEW_CONSTANT_NODE(kind, (u16)(value >> 16), (u16)value);
}

/* the result of a run-time helper: AX and DX */
static u32 helper_result(void)
{
    u16 low = constant(OPC_FROM_AX, 0);
    u16 high = constant(OPC_FROM_DX, 0);
    return PAIR(low, high);
}

/* generates operator or leaf node input (casts go to GENERATE_CONVERSION) and returns its
   result op pair.  Unknown rules report MSG_IRREDUCIBLE_EXPRESSION */
u32 GENERATE_OPERATOR(u16 input)
{
    u16 node = input;
    /* known divergence: 1.01 leaves left and right unset when the operator is in neither
       operand range, and a rule that uses them then takes TCC.EXE's stack garbage (as op
       numbers, so NEW_CODE_NODE marks ops at garbage indices); the compiler builds no such
       node, only injected calls given a non-node reach it (tools/inject.py leaves those
       out: docs/CHECKING.md).  The port starts them at 0 */
    u32 left = 0, right = 0;
    u16 low = 0, high = 0, first, second, item;
    if (EXPR_W(node, EXPR_OP) == EOP_CAST)
        return GENERATE_CONVERSION(node);
    i16 op = (i16)EXPR_W(node, EXPR_OP);
    if (op > EOP_ELLIPSIS && op <= EOP_SEG_OFFSET) {
        if (EXPR_SC(node, EXPR_NODE_FLAGS) < 0) {
            left = GENERATE_EXPRESSION(EXPR_W(node, EXPR_LEFT), 1);
            right = GENERATE_EXPRESSION(EXPR_W(node, EXPR_RIGHT), 1);
        } else {
            right = GENERATE_EXPRESSION(EXPR_W(node, EXPR_RIGHT), 1);
            left = GENERATE_EXPRESSION(EXPR_W(node, EXPR_LEFT), 1);
        }
    } else if (op > EOP_SEG_OFFSET && op <= EOP_ADDR)
        left = GENERATE_EXPRESSION(EXPR_W(node, EXPR_LEFT), 1);
    u16 left_low = LOW(left), left_high = HIGH(left), right_low = LOW(right), right_high = HIGH(right);
    u8 rule = OPERATOR_RULES_AT(EXPR_W(node, EXPR_OP) * 21 + EXPR_W(node, EXPR_KIND));
    switch (rule) {
    default:
        REPORT_FATAL(MSG_IRREDUCIBLE_EXPRESSION);
        /* fall through */
    case 2:                     /* a variable, read indirectly when EXPR_QUAL_FLAGS has 10h */
        if (EXPR_W(node, EXPR_QUAL_FLAGS) & 0x10) {
            first = NEW_VARIABLE_NODE(OPC_ADDR_OFF, LEFT_OF(node));
            second = NEW_VARIABLE_NODE(OPC_ADDR_SEG, EXPR_W(node, EXPR_LEFT), 0, EXPR_B(node, EXPR_QUAL_FLAGS));
            low = NEW_CODE_NODE(LEAF_OPCODE_KIND_OFFSET_AT(EXPR_W(node, EXPR_KIND)) + 0x15, 0, first, second);
        } else
            low = NEW_VARIABLE_NODE((u8)CODE_OP_FOR_NODE(node), LEFT_OF(node));
        break;
    case 3:                     /* a 32-bit variable, two words (the high word at +2) */
        if (EXPR_W(node, EXPR_QUAL_FLAGS) & 0x10) {
            first = NEW_VARIABLE_NODE(OPC_ADDR_OFF, LEFT_OF(node));
            second = NEW_VARIABLE_NODE(OPC_ADDR_SEG, EXPR_W(node, EXPR_LEFT), 0, EXPR_B(node, EXPR_QUAL_FLAGS));
            high = NEW_CODE_NODE(OPC_IND_W_NEXT, 0, first, second);
            low = NEW_CODE_NODE(OPC_IND_W, 0, first, second);
        } else {
            high = NEW_VARIABLE_NODE(OPC_VAR_HIGH_W, EXPR_W(node, EXPR_LEFT), (u16)(EXPR_W(node, EXPR_RIGHT) + 2),
                                     EXPR_B(node, EXPR_QUAL_FLAGS));
            low = NEW_PLAIN_CODE_NODE(OPC_VAR_W, OPND_W(high * 4, OPND_LEFT), EXPR_W(node, EXPR_RIGHT));
        }
        break;
    case 4:                     /* a register pseudo-variable; FFFFh is _FLAGS (PUSHF) */
        first = (u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(EXPR_W(node, EXPR_LEFT)));
        CODEGEN_USED_REG_MASK |= (u16)(1u << ((u8)first & 31));
        if (first == 0xFFFF)
            low = NEW_CODE_NODE(OPC_PUSHF, 0, 0, 0);
        else if ((i16)EXPR_W(node, EXPR_KIND) <= TK_UCHAR)
            low = NEW_CODE_NODE(OPC_REG_B, 0, first, 0);
        else
            low = NEW_CODE_NODE(OPC_REG_W, 0, first, 0);
        break;
    case 5:                     /* the far address of a static */
        low = NEW_VARIABLE_NODE(OPC_ADDR_OFF, LEFT_OF(node));
        high = NEW_VARIABLE_NODE(OPC_ADDR_SEG, EXPR_W(node, EXPR_LEFT), 0, EXPR_B(node, EXPR_QUAL_FLAGS));
        break;
    case 6:
        low = constant((u8)CODE_OP_FOR_NODE(node), EXPR_UL(node, EXPR_VALUE));
        break;
    case 7:
        high = constant(OPC_CONST_W, (u32)(i32)(i16)EXPR_W(node, EXPR_RIGHT));
        low = constant(OPC_CONST_W, EXPR_UL(node, EXPR_VALUE));
        break;
    case 8:
        low = EMIT_FLOAT_CONSTANT(node);
        break;
    case 9:                     /* the far address of a stack variable */
        low = NEW_VARIABLE_NODE(OPC_ADDR_OFF, LEFT_OF(node));
        high = NEW_CODE_NODE(OPC_REG_W, 0, REG_SS, 0);
        break;
    case 10:
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), 0, left_low, right_low);
        break;
    case 11:
        low = NEW_CODE_NODE(OPC_ADD_LOW_W, COPF_PAIR_FIRST, left_low, right_low);
        high = NEW_CODE_NODE(OPC_ADC_W, COPF_PAIR_SECOND, left_high, right_high);
        break;
    case 12:
        low = GEN_FPU_BINARY_OP(node, left_low, right_low);
        break;
    case 13:
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), COPF_IN_PLACE, left_low, right_low);
        break;
    case 14:
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), 0, left_low, right_low);
        high = left_high ? left_high : right_high;
        break;
    case 15: {                  /* huge pointer plus or minus an integer, through a helper */
        u32 pointer, integer;
        if (EXPR_W(EXPR_W(node, EXPR_LEFT), EXPR_KIND) == TK_HUGE_PTR) {
            pointer = left;
            integer = right;
        } else {
            EXPR_SC(node, EXPR_NODE_FLAGS) = (i8)-EXPR_SC(node, EXPR_NODE_FLAGS);
            pointer = right;
            integer = left;
        }
        if (EXPR_SC(node, EXPR_NODE_FLAGS) < 0) {
            NEW_CODE_NODE(OPC_TO_BX_CX, 0, LOW(integer), HIGH(integer));
            NEW_CODE_NODE(OPC_TO_AX_DX, 0, LOW(pointer), HIGH(pointer));
        } else {
            NEW_CODE_NODE(OPC_TO_AX_DX, 0, LOW(pointer), HIGH(pointer));
            NEW_CODE_NODE(OPC_TO_BX_CX, 0, LOW(integer), HIGH(integer));
        }
        EMIT_HELPER_CALL(EXPR_W(node, EXPR_OP) == EOP_ADD ? FP_OFF(STR_PADD_P) : FP_OFF(STR_PSUB_P), 0x1055);
        return helper_result();
    }
    case 16:
        low = NEW_CODE_NODE(OPC_SUB_LOW_W, COPF_PAIR_FIRST, left_low, right_low);
        high = NEW_CODE_NODE(OPC_SBB_W, COPF_PAIR_SECOND, left_high, right_high);
        break;
    case 17:                    /* multiply; on the 8086 the operands swap when the right one
                                   was generated first */
        if (OPTION_TARGET_CPU == 0 && EXPR_SC(node, EXPR_NODE_FLAGS) > 0) {
            first = left_low;
            left_low = right_low;
            right_low = first;
        }
        low = NEW_CODE_NODE(OPC_IMUL_W, 0, left_low, right_low);
        break;
    case 18:                    /* a 32-bit operation through a helper */
        if (EXPR_SC(node, EXPR_NODE_FLAGS) < 0) {
            NEW_CODE_NODE(OPC_TO_AX_DX, 0, right_low, right_high);
            NEW_CODE_NODE(OPC_TO_BX_CX, 0, left_low, left_high);
        } else {
            NEW_CODE_NODE(OPC_TO_AX_DX, 0, left_low, left_high);
            NEW_CODE_NODE(OPC_TO_BX_CX, 0, right_low, right_high);
        }
        EMIT_OPERATOR_HELPER(node);
        return helper_result();
    case 19:                    /* signed division: CWD, then the divide op */
        NEW_CODE_NODE(OPC_CWD, COPF_PAIR_FIRST, left_low, 0);
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), COPF_PAIR_SECOND, left_low, right_low);
        break;
    case 20:                    /* unsigned division and remainder: DX = 0 */
        NEW_CODE_NODE(OPC_TO_AX_DX, COPF_PAIR_FIRST, 0, constant(OPC_CONST_W, 0));
        low = NEW_CODE_NODE(OPC_DIV_W, COPF_PAIR_SECOND, left_low, right_low);
        break;
    case 21:
        NEW_CODE_NODE(OPC_TO_AX_DX, COPF_PAIR_FIRST, 0, constant(OPC_CONST_W, 0));
        low = NEW_CODE_NODE(OPC_DIV_REM_W, COPF_PAIR_SECOND, left_low, right_low);
        break;
    case 22:                    /* 32-bit shift through a helper (count in CL) */
        if (EXPR_SC(node, EXPR_NODE_FLAGS) < 0) {
            NEW_CODE_NODE(OPC_TO_AX_DX, 0, left_low, left_high);
            NEW_CODE_NODE(OPC_TO_CL, 0, right_low, 0);
        } else {
            NEW_CODE_NODE(OPC_TO_CL, 0, right_low, 0);
            NEW_CODE_NODE(OPC_TO_AX_DX, 0, left_low, left_high);
        }
        EMIT_OPERATOR_HELPER(node);
        return helper_result();
    case 23:
        low = NEW_CODE_NODE(OPER_OPCODE_KIND_OFFSET_AT(EXPR_W(node, EXPR_KIND)) + 0x48, 0, left_low, right_low);
        break;
    case 24:
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), 0, left_low, right_low);
        high = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), 0, left_high, right_high);
        break;
    case 25:
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), COPF_IN_PLACE, left_low, right_low);
        break;
    case 26:                    /* a 32-bit store: the low word first */
        low = NEW_CODE_NODE(OPC_MOV_W, COPF_IN_PLACE, left_low, right_low);
        high = NEW_CODE_NODE(OPC_MOV_W, COPF_IN_PLACE, left_high, right_high);
        break;
    case 27:
        low = FPU_STORE_NODE_6C(left_low, right_low);
        break;
    case 28:
        low = NEW_CODE_NODE(OPC_ADD_LOW_W, COPF_PAIR_FIRST | COPF_IN_PLACE, left_low, right_low);
        high = NEW_CODE_NODE(OPC_ADC_W, COPF_PAIR_SECOND | COPF_IN_PLACE, left_high, right_high);
        break;
    case 29:
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), COPF_IN_PLACE, left_low, right_low);
        high = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), COPF_IN_PLACE, left_high, right_high);
        break;
    case 30:
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), COPF_IN_PLACE, left_low, right_low);
        high = left_high;
        break;
    case 31:                    /* huge pointer += and -=, through a helper */
        if (left_high == 0)
            left_high = NEW_CODE_NODE(OPC_REG_W, 0, REG_DS, 0);
        if (EXPR_SC(node, EXPR_NODE_FLAGS) < 0) {
            NEW_CODE_NODE(OPC_TO_BX_CX, 0, right_low, right_high);
            NEW_CODE_NODE(OPC_TO_AX_DX, 0, left_low, left_high);
        } else {
            NEW_CODE_NODE(OPC_TO_AX_DX, 0, left_low, left_high);
            NEW_CODE_NODE(OPC_TO_BX_CX, 0, right_low, right_high);
        }
        EMIT_HELPER_CALL(EXPR_W(node, EXPR_OP) == EOP_SUB_ASSIGN ? FP_OFF(STR_PSBA_P) : FP_OFF(STR_PADA_P), 0x1055);
        return helper_result();
    case 32:
        low = NEW_CODE_NODE(OPC_SUB_LOW_W, COPF_PAIR_FIRST | COPF_IN_PLACE, left_low, right_low);
        high = NEW_CODE_NODE(OPC_SBB_W, COPF_PAIR_SECOND | COPF_IN_PLACE, left_high, right_high);
        break;
    case 33:
    case 34:
    case 35:
    case 36:
    case 37:
    case 38: {
        /* compound assignment on a byte (or word) done in a register: copy the target into a
           register, operate, store back with MOV; the target's written flag (COP_FLAGS 4) is
           cleared.  35 and 36 sign-extend the copy for byte division (CBW, whose own result is
           not used), 37 and 38 zero-extend it (OPC_MOV_W_B) and divide with OPC_DIV_B; 36 and
           38 take the remainder from AH */
        first = NEW_CODE_NODE(rule == 34 ? OPC_COPY_W : OPC_COPY_B, 0, left_low, 0);
        if (rule == 35 || rule == 36)
            NEW_CODE_NODE(OPC_CBW, COPF_PAIR_FIRST, first, 0);
        else if (rule == 37 || rule == 38)
            first = NEW_CODE_NODE(OPC_MOV_W_B, 0, first, 0);
        if (rule == 37 || rule == 38)
            right_low = NEW_CODE_NODE(OPC_DIV_B, 0, first, right_low);
        else
            right_low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), rule == 35 ? COPF_PAIR_SECOND
                                      : rule == 36 ? COPF_PAIR_FIRST | COPF_PAIR_SECOND : 0, first, right_low);
        if (rule == 36 || rule == 38)
            right_low = NEW_CODE_NODE(OPC_REG_B, 0, REG_AH, 0);
        low = NEW_CODE_NODE(rule == 34 ? OPC_MOV_W : OPC_MOV_B, COPF_IN_PLACE, left_low, right_low);
        COP_B(left_low * 4, COP_FLAGS) &= 0xFB;
        break;
    }
    case 39:
        low = NEW_CODE_NODE(OPER_OPCODE_KIND_OFFSET_AT(EXPR_W(node, EXPR_KIND)) + 0x48, COPF_IN_PLACE, left_low, right_low);
        break;
    case 40:
        return left;
    case 41:
        return right;
    case 42:
        low = NEW_CODE_NODE(OPC_SUB_W, 0, left_low, right_low);
        break;
    case 43:                    /* pointer difference: huge pointers through psbp@ */
        if (EXPR_W(EXPR_W(node, EXPR_LEFT), EXPR_KIND) == TK_HUGE_PTR) {
            if (EXPR_SC(node, EXPR_NODE_FLAGS) < 0) {
                NEW_CODE_NODE(OPC_TO_AX_DX, 0, left_low, left_high);
                NEW_CODE_NODE(OPC_TO_BX_CX, 0, right_low, right_high);
            } else {
                NEW_CODE_NODE(OPC_TO_BX_CX, 0, right_low, right_high);
                NEW_CODE_NODE(OPC_TO_AX_DX, 0, left_low, left_high);
            }
            EMIT_HELPER_CALL(FP_OFF(STR_PSBP_P), 0x1055);
            return helper_result();
        }
        first = constant(OPC_CONST_W, 0);
        item = constant(OPC_CONST_W, 0);
        low = NEW_CODE_NODE(OPC_SUB_LOW_W, COPF_PAIR_FIRST, left_low, right_low);
        high = NEW_CODE_NODE(OPC_SBB_W, COPF_PAIR_SECOND, first, item);
        break;
    case 44:                    /* a far pointer from a segment and an offset */
        high = left_low;
        low = right_low;
        break;
    case 45:
        low = NEW_CODE_NODE(CODE_OP_FOR_NODE(node), 0, left_low, 0);
        break;
    case 46:                    /* 32-bit negate */
        second = NEW_CODE_NODE(OPC_NEG_W, 0, left_high, 0);
        low = NEW_CODE_NODE(OPC_NEG_W, COPF_PAIR_FIRST, left_low, 0);
        item = constant(OPC_CONST_W, 0);
        high = NEW_CODE_NODE(OPC_SBB_W, COPF_PAIR_SECOND, second, item);
        break;
    case 47:
        low = NEW_CODE_NODE(OPC_FCHS, 0, left_low, 0);
        break;
    case 48:
        low = NEW_CODE_NODE(OPC_NOT_W, 0, left_low, 0);
        high = NEW_CODE_NODE(OPC_NOT_W, 0, left_high, 0);
        break;
    case 49:                    /* logical not: NEG, SBB x,x, INC; the CBW made for a char is not
                                   used, as in the original */
        if ((i16)EXPR_W(EXPR_W(node, EXPR_LEFT), EXPR_KIND) <= TK_UCHAR)
            NEW_CODE_NODE(OPC_CBW, 0, left_low, 0);
        first = NEW_CODE_NODE(OPC_NEG_W, COPF_PAIR_FIRST, left_low, 0);
        first = NEW_CODE_NODE(OPC_SBB_W, COPF_PAIR_SECOND, first, first);
        low = NEW_CODE_NODE(OPC_INC_W, 0, first, 0);
        break;
    case 50: {                  /* struct copy through a helper that removes its 8 bytes of
                                   arguments itself */
        u16 chain = EXPR_W(node, EXPR_LEFT);
        NEW_CODE_NODE(OPC_PUSH_W, 0, NEW_CODE_NODE(OPC_REG_W, 0, REG_SS, 0), 0);
        u16 child = EXPR_W(chain, EXPR_LEFT);
        left_low = NEW_VARIABLE_NODE(OPC_ADDR_OFF, LEFT_OF(child));
        NEW_CODE_NODE(OPC_PUSH_W, 0, left_low, 0);
        NEW_CODE_NODE(OPC_PUSH_W, 0, NEW_CODE_NODE(OPC_REG_W, 0, REG_DS, 0), 0);
        chain = EXPR_W(chain, EXPR_RIGHT);
        right_low = NEW_VARIABLE_NODE(OPC_ADDR_OFF, LEFT_OF(chain));
        NEW_CODE_NODE(OPC_PUSH_W, 0, right_low, 0);
        first = constant(OPC_CONST_W, EXPR_UL(EXPR_W(node, EXPR_RIGHT), EXPR_VALUE));
        NEW_CODE_NODE(OPC_TO_BX_CX, 0, 0, first);
        EMIT_HELPER_CALL(FP_OFF(STR_SCOPY_2_P), 0x1040);
        constant(OPC_CALLEE_POPPED, 8);
        break;
    }
    case 51:
        REPORT_FATAL(MSG_IRREDUCIBLE_EXPRESSION);
        break;
    }
    return PAIR(low, high);
}

/* the operand's segment register code as a register op */
static u16 segment_of(u16 node)
{
    u16 flags = (u16)CALL_FAR(GET_TYPE_FLAGS_ALT_HOOK, A16(EXPR_W(EXPR_W(node, EXPR_LEFT), EXPR_TYPE)));
    return NEW_CODE_NODE(OPC_REG_W, 0, (u16)(i16)SEGMENT_REGISTER_CODE(flags), 0);
}

/* stores value into the word of the scratch temporary at offset */
static void store_temp(u16 offset, u16 value)
{
    u16 temp = FLOAT_TEMP_NODE(TK_SHORT, offset);
    NEW_CODE_NODE(OPC_MOV_W, COPF_IN_PLACE, temp, value);
}

/* generates conversion node input (its value kind EXPR_KIND, the operand EXPR_LEFT) and
   returns the result op pair.  Rules: plain reuse (1, 9, 15); float narrowing through a
   memory temporary unless OPTION_FAST_FLOAT (2); sign extension with CBW and CWD (3, 4,
   10); zero extension with OPC_MOV_W_B and constant 0 high words (6, 7, 13); integer to
   8087 through FLOAT_TEMP_NODE temporaries and FILD (5, 8, 11, 12, 14, 17, 18, 20); the
   high word only (16); a near pointer made far with its segment register (19); a _seg value
   made far with offset 0 (21); 8087 to integer through the helper named by STR_FTOL (22-24).
   Rule 0, 25 and unknown rules report MSG_IRREDUCIBLE_EXPRESSION */
u32 GENERATE_CONVERSION(u16 input)
{
    u16 node = input;
    u16 destination = EXPR_W(node, EXPR_KIND);
    u16 source = EXPR_W(EXPR_W(node, EXPR_LEFT), EXPR_KIND);
    u32 operand = GENERATE_EXPRESSION(EXPR_W(node, EXPR_LEFT), 1);
    u16 low = 0, high = 0, value;
    switch (CONVERSION_RULES_AT(source * 17 + destination)) {
    default:
        REPORT_FATAL(MSG_IRREDUCIBLE_EXPRESSION);
        /* fall through */
    case 1:
        return operand;
    case 2:
        if (OPTION_FAST_FLOAT)
            return operand;
        NEW_CODE_NODE(EXPR_W(node, EXPR_KIND) + 0x61, COPF_IN_PLACE, FLOAT_TEMP_NODE(EXPR_W(node, EXPR_KIND), 0), LOW(operand));
        low = FLOAT_TEMP_NODE(EXPR_W(node, EXPR_KIND), 0);
        break;
    case 3:
        low = NEW_CODE_NODE(OPC_CBW, 0, LOW(operand), 0);
        break;
    case 4:
        value = NEW_CODE_NODE(OPC_CBW, 0, LOW(operand), 0);
        low = NEW_CODE_NODE(OPC_CWD, COPF_PAIR_FIRST, value, 0);
        high = NEW_CONSTANT_NODE(OPC_FROM_DX, 0, 0);
        break;
    case 5:
        value = NEW_CODE_NODE(OPC_CBW, 0, LOW(operand), 0);
        store_temp(0, value);
        low = NEW_CODE_NODE(OPC_FILD_W, 0, 0, FLOAT_TEMP_NODE(TK_SHORT, 0));
        break;
    case 6:
        low = NEW_CODE_NODE(OPC_MOV_W_B, 0, LOW(operand), 0);
        break;
    case 7:
        value = NEW_CODE_NODE(OPC_MOV_W_B, 0, LOW(operand), 0);
        high = NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0);
        low = value;
        break;
    case 8:
        value = NEW_CODE_NODE(OPC_MOV_W_B, 0, LOW(operand), 0);
        store_temp(0, value);
        low = NEW_CODE_NODE(OPC_FILD_W, 0, 0, FLOAT_TEMP_NODE(TK_SHORT, 0));
        break;
    case 9:
    case 15:
        low = LOW(operand);
        break;
    case 10:
        low = NEW_CODE_NODE(OPC_CWD, COPF_PAIR_FIRST, LOW(operand), 0);
        high = NEW_CONSTANT_NODE(OPC_FROM_DX, 0, 0);
        break;
    case 11:
        store_temp(0, LOW(operand));
        low = NEW_CODE_NODE(OPC_FILD_W, 0, 0, FLOAT_TEMP_NODE(TK_SHORT, 0));
        break;
    case 12:
        store_temp(2, LOW(operand));
        store_temp(0, NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0));
        low = NEW_CODE_NODE(OPC_FILD_DW, 0, 0, FLOAT_TEMP_NODE(TK_LONG, 0));
        break;
    case 13:
        high = NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0);
        low = LOW(operand);
        break;
    case 14:
        store_temp(0, LOW(operand));
        store_temp(2, NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0));
        low = NEW_CODE_NODE(OPC_FILD_DW, 0, 0, FLOAT_TEMP_NODE(TK_LONG, 0));
        break;
    case 16:
        low = HIGH(operand);
        break;
    case 17:
        store_temp(0, LOW(operand));
        store_temp(2, HIGH(operand));
        low = NEW_CODE_NODE(OPC_FILD_DW, 0, 0, FLOAT_TEMP_NODE(TK_LONG, 0));
        break;
    case 18:
        store_temp(0, LOW(operand));
        store_temp(2, HIGH(operand));
        store_temp(4, NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0));
        store_temp(6, NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0));
        low = NEW_CODE_NODE(OPC_FILD_QW, 0, 0, FLOAT_TEMP_NODE(TK_DOUBLE, 0));
        break;
    case 19:
        high = segment_of(node);
        low = LOW(operand);
        break;
    case 20:
        store_temp(0, LOW(operand));
        store_temp(2, segment_of(node));
        store_temp(4, NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0));
        store_temp(6, NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0));
        low = NEW_CODE_NODE(OPC_FILD_QW, 0, 0, FLOAT_TEMP_NODE(TK_DOUBLE, 0));
        break;
    case 21:
        low = NEW_CONSTANT_NODE(OPC_CONST_W, 0, 0);
        high = LOW(operand);
        break;
    case 22:
        NEW_CODE_NODE(OPC_FPU_ARG, 0, LOW(operand), 0);
        EMIT_HELPER_CALL(FP_OFF(STR_FTOL_P), 0x1055);
        low = NEW_CONSTANT_NODE(OPC_FROM_AX, 0, 0);
        break;
    case 23:
        NEW_CODE_NODE(OPC_FPU_ARG, 0, LOW(operand), 0);
        EMIT_HELPER_CALL(FP_OFF(STR_FTOL_P), 0x1055);
        low = NEW_CONSTANT_NODE(OPC_FROM_DX, 0, 0);
        break;
    case 24:
        NEW_CODE_NODE(OPC_FPU_ARG, 0, LOW(operand), 0);
        EMIT_HELPER_CALL(FP_OFF(STR_FTOL_P), 0x1055);
        low = NEW_CONSTANT_NODE(OPC_FROM_AX, 0, 0);
        high = NEW_CONSTANT_NODE(OPC_FROM_DX, 0, 0);
        break;
    case 25:
        REPORT_FATAL(MSG_IRREDUCIBLE_EXPRESSION);
        break;
    }
    return PAIR(low, high);
}
