/* intrins.c: from tc101/tcc/src/codegen/INTRINS.C (overlay ovr178): inline code for calls of intrinsic functions
   (symbols of kind 10, numbered by SYMBOL_INDEX_HOOK) and for __emit__.
   GENERATE_INTRINSIC_CALL checks the call against the intrinsic's INTRINSIC_TABLE entry (10
   bytes: result kind at 2, argument count at 4, argument kinds from 5 on, indexed from 0),
   generates the arguments in register-need order and builds the code ops.  Intrinsic
   numbers: 0 interrupt call (INT n for a constant n below 256, otherwise PUSHF and a far call
   through the vector at 0:n*4), 1 abs (CWD, XOR, SUB), 2 to 5 single string-instruction ops
   (6Eh, 70h, 6Fh, 71h), 6 __emit__, whose arguments become raw bytes in the code (code ops
   7Ah byte and 79h word).  CHECK_EMIT_ARGUMENTS is the front end's check of __emit__
   arguments.  Any mismatch is a fatal error.

   Carried from bc20/port/src/codegen/intrins.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): GENERATE_INTRINSIC_CALL (the same but for names
   and constants); the file's other functions are not translated yet.

   1.01: these code ops are numbered one less than in 2.0 (1.01's CODEOP.H):
   GENERATE_INTRINSIC_CALL builds OPC_CWD ABh, OPC_CLI A5h, OPC_CALL_IND_FAR 75h,
   OPC_FROM_AX C1h, OPC_FROM_ES C6h (2.0: ACh, A6h, 76h, C2h, C7h).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   CHECK_EMIT_ARGUMENTS (the source the same).

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's C beside it
   (carry.tsv: similar; near statics in 1.01): GENERATE_ARGUMENTS_BY_WEIGHT,
   EMIT_INLINE_ARGUMENTS, CHECK_EMIT_ARGUMENT_LIST.  1.01: __emit__'s &auto or &parameter
   makes no variable entry and lays out no frame (2.0 calls FIND_OR_ADD_VARIABLE and
   ASSIGN_LOCAL_OFFSETS or ASSIGN_PARAM_OFFSETS): the address node's offset word is emitted
   as a code op, a byte when the variable node's offset fits in a signed byte, else a word;
   the raw-byte ops are OPC_DB 79h and OPC_DW 78h, the address parts OPC_DW_OFF 7Bh and
   OPC_DW_SEG 7Ah (2.0: 7Ah, 79h, 7Ch, 7Bh). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "exprop.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
#include "kind.h"
#include "codeop.h"
#define ENTRY(i) fp_add(INTRINSIC_TABLE_P, (i) * 10)
#define ENTRY_RESULT(e) SB(fp_add((e), 2))
#define ENTRY_COUNT(e) SB(fp_add((e), 4))
#define ENTRY_TYPE(e, i) SB(fp_add((e), 5 + (i)))

static u16 constant(u8 kind, i32 value)
{
    return NEW_CONSTANT_NODE(kind, (u16)((u32)value >> 16), (u16)value);
}

#define SCORE(n) EXPR_SC((n), EXPR_NODE_FLAGS)

/* generates the count argument expressions in nodes, the one with the largest register need
   first (SCORE, whose sign is dropped), storing each result op pair in results at the
   argument's own index */
void GENERATE_ARGUMENTS_BY_WEIGHT(i16 count, farptr nodes, farptr results)
{
    u16 best = 0;
    for (i16 i = 0; i < count; ++i) {
        W(fp_add(results, i * 4)) = W(fp_add(results, i * 4 + 2)) = 0;
        i16 score = SCORE(W(fp_add(nodes, i * 2)));
        SCORE(W(fp_add(nodes, i * 2))) = (i8)(score < 0 ? -score : score);
    }
    for (;;) {
        i16 score = -1;
        for (i16 i = 0; i < count; ++i)
            if (W(fp_add(results, i * 4)) == 0 && SCORE(W(fp_add(nodes, i * 2))) > score) {
                score = SCORE(W(fp_add(nodes, i * 2)));
                best = (u16)i;
            }
        if (score < 0)
            break;
        u32 value = GENERATE_EXPRESSION(W(fp_add(nodes, best * 2)), 1);
        D(fp_add(results, best * 4)) = value;
    }
}

/* turns the __emit__ argument list value (EOP_LIST chain, handled left to right by
   recursion) into raw-byte code ops.  An int or short constant from 0 to 255 counts as a
   byte.  Accepted: &auto or &parameter, whose offset is emitted as a byte or a word (the size
   chosen from the variable's node, the value read from the address node above it); the
   address of a global as its offset, segment or both, by pointer kind; constants as a byte, a
   word, or two words for longs and far pointers (which, as written, then also report an
   error) */
void EMIT_INLINE_ARGUMENTS(u16 value)
{
    if (EXPR_W(value, EXPR_OP) == EOP_LIST) {
        EMIT_INLINE_ARGUMENTS(EXPR_W(value, EXPR_LEFT));
        value = EXPR_W(value, EXPR_RIGHT);
    }
    u8 type;
    if ((EXPR_W(value, EXPR_KIND) == TK_SHORT || EXPR_W(value, EXPR_KIND) == TK_INT) && EXPR_W(value, EXPR_OP) == EOP_CONST
        && EXPR_L(value, EXPR_LEFT) >= 0 && EXPR_L(value, EXPR_LEFT) <= 255)
        type = TK_CHAR;
    else
        type = EXPR_B(value, EXPR_KIND);
    switch (EXPR_W(value, EXPR_OP)) {
    case EOP_ADDR: {
        u16 target = EXPR_W(value, EXPR_LEFT);
        if (EXPR_W(target, EXPR_OP) == EOP_AUTO || EXPR_W(target, EXPR_OP) == EOP_PARAM) {
            u16 kind = (i16)EXPR_W(target, EXPR_RIGHT) < -128 || (i16)EXPR_W(target, EXPR_RIGHT) > 127 ? OPC_DW : OPC_DB;
            NEW_CODE_NODE(kind, 0, 0, EXPR_W(value, EXPR_RIGHT));
            return;
        }
        switch (type) {
        case TK_NEAR_PTR:
            NEW_VARIABLE_NODE(OPC_DW_OFF, EXPR_W(target, EXPR_LEFT), EXPR_W(target, EXPR_RIGHT), EXPR_B(target, EXPR_QUAL_FLAGS));
            break;
        case TK_SEG_PTR:
            NEW_VARIABLE_NODE(OPC_DW_SEG, EXPR_W(target, EXPR_LEFT), 0, EXPR_B(target, EXPR_QUAL_FLAGS));
            break;
        case TK_FAR_PTR:
        case TK_HUGE_PTR:
            NEW_VARIABLE_NODE(OPC_DW_OFF, EXPR_W(target, EXPR_LEFT), EXPR_W(target, EXPR_RIGHT), EXPR_B(target, EXPR_QUAL_FLAGS));
            NEW_VARIABLE_NODE(OPC_DW_SEG, EXPR_W(target, EXPR_LEFT), 0, EXPR_B(target, EXPR_QUAL_FLAGS));
            break;
        default:
            REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
        }
        return;
    }
    case EOP_CONST:
        switch (type) {
        case TK_CHAR:
        case TK_UCHAR:
            constant(OPC_DB, EXPR_W(value, EXPR_LEFT) & 0xFF);
            return;
        case TK_LONG:
        case TK_ULONG:
        case TK_FAR_PTR:
        case TK_HUGE_PTR:
            constant(OPC_DW, EXPR_W(value, EXPR_LEFT));
            constant(OPC_DW, (i16)EXPR_W(value, EXPR_RIGHT));
            break;
        default:
            constant(OPC_DW, EXPR_W(value, EXPR_LEFT));
            return;
        }
        /* as written, the long and far cases also report the error */
        /* fall through */
    default:
        REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
    }
}

/* checks each argument of the EOP_LIST chain value: constants (EOP_CONST, EOP_REAL) and
   addresses (EOP_ADDR) pass, casts (EOP_CAST) are looked through.  After the error the loop
   runs again on the same node, so it repeats the error until the error limit stops the
   compile, as the original does */
void CHECK_EMIT_ARGUMENT_LIST(u16 value)
{
    if (EXPR_W(value, EXPR_OP) == EOP_LIST) {
        CHECK_EMIT_ARGUMENT_LIST(EXPR_W(value, EXPR_LEFT));
        value = EXPR_W(value, EXPR_RIGHT);
    }
    for (;;) {
        switch ((i16)EXPR_W(value, EXPR_OP)) {
        case EOP_ADDR:
        case EOP_CONST:
        case EOP_REAL:
            return;
        case EOP_CAST:
            value = EXPR_W(value, EXPR_LEFT);
            break;
        default:
            REPORT_ERROR(MSG_ILLEGAL_PARAMETER_EMIT);
            break;
        }
    }
}

/* generates call node input when it calls an intrinsic; the result op pair (0 when the
   callee is not an intrinsic, so the caller makes a normal call).  The argument nodes are
   collected into args[] from the last to the first */
i32 GENERATE_INTRINSIC_CALL(u16 input, u16 unused)
{
    (void)unused;
    if (EXPR_W(EXPR_W(input, EXPR_LEFT), EXPR_OP) != 1)
        return 0;
    u16 symbol = EXPR_W(EXPR_W(input, EXPR_LEFT), EXPR_LEFT);
    if ((u16)CALL_FAR(GET_SYMBOL_KIND_HOOK, A16(symbol)) != 10)
        return 0;
    farptr description = ENTRY((u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(symbol)));
    u16 cursor = EXPR_W(input, EXPR_RIGHT);
    i16 count = ENTRY_COUNT(description);
    if (B(fp_add(KIND_INFO_TABLE_P, EXPR_W(input, EXPR_KIND) * 4)) != B(fp_add(KIND_INFO_TABLE_P, ENTRY_RESULT(description) * 4))) {
        REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
        return 0;
    }
    /* the original frame from BP-32h: values, args at 28h */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x32);
    farptr values = v, args = fp_add(v, 0x28);
#define ARG(i) W(fp_add(args, (i) * 2))
#define VALUE_LOW(i) W(fp_add(values, (i) * 4))
#define VALUE_HIGH(i) W(fp_add(values, (i) * 4 + 2))
    if (cursor != 0 && count >= 0) {
        i16 index = count;
        while (EXPR_W(cursor, EXPR_OP) == 0x2B) {
            if (index <= 0 || EXPR_W(EXPR_W(cursor, EXPR_RIGHT), EXPR_KIND) != (u16)(i16)ENTRY_TYPE(description, index)) {
                REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
                scratch_release(mark);
                return 0;
            }
            ARG(index - 1) = EXPR_W(cursor, EXPR_RIGHT);
            index--;
            cursor = EXPR_W(cursor, EXPR_LEFT);
        }
        if (index != 1 || EXPR_W(cursor, EXPR_KIND) != (u16)(i16)ENTRY_TYPE(description, 1)) {
            REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
            scratch_release(mark);
            return 0;
        }
        ARG(0) = cursor;
    } else if (count > 0) {
        REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
        scratch_release(mark);
        return 0;
    }
    GENERATE_ARGUMENTS_BY_WEIGHT(count, args, values);
    u16 low = 0, high = 0;
    switch ((u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(symbol))) {
    case 1: {
        u16 value = NEW_CODE_NODE(0xAB, 0, VALUE_LOW(0), 0);      /* 1.01: OPC_CWD ABh (2.0: ACh) */
        u16 sign = NEW_CODE_NODE(8, 0, 2, 0);
        value = NEW_CODE_NODE(0x4F, 0, value, sign);
        low = NEW_CODE_NODE(0x28, 0, value, sign);
        break;
    }
    case 2:
        low = NEW_CODE_NODE(0x6E, 0, VALUE_LOW(0), VALUE_LOW(1));
        break;
    case 3:
        NEW_CODE_NODE(0x70, 0, NEW_CODE_NODE(8, 0, 0, 0), VALUE_LOW(0));
        low = constant(0xC1, 0);       /* 1.01: OPC_FROM_AX C1h (2.0: C2h) */
        break;
    case 4:
        low = NEW_CODE_NODE(0x6F, 0, VALUE_LOW(0), VALUE_LOW(1));
        break;
    case 5:
        NEW_CODE_NODE(0x71, 0, NEW_CODE_NODE(8, 0, 0, 0), VALUE_LOW(0));
        low = constant(0xC1, 0);       /* 1.01: OPC_FROM_AX C1h (2.0: C2h) */
        break;
    case 0:
        if (EXPR_W(ARG(0), EXPR_OP) == EOP_CONST) {
            if (EXPR_W(ARG(0), EXPR_LEFT) > 255) {
                REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
                scratch_release(mark);
                return 0;
            }
            low = constant(0x72, EXPR_W(ARG(0), EXPR_LEFT) & 255);
        } else {
            u16 value1 = VALUE_LOW(0);
            value1 = NEW_CODE_NODE(0x45, 0, value1, constant(9, 1));
            value1 = NEW_CODE_NODE(0x45, 0, value1, constant(9, 1));
            NEW_CODE_NODE(0x73, 0, 0, 0);
            NEW_CODE_NODE(0xA5, 0, 0, 0);       /* 1.01: OPC_CLI A5h (2.0: A6h) */
            u16 value3 = constant(10, 0);
            u16 value2 = NEW_CODE_NODE(0x1B, 0, value1, value3);
            value1 = NEW_CODE_NODE(0x16, 0, value1, value3);
            low = NEW_CODE_NODE(0x75, 0, value1, value2);       /* 1.01: OPC_CALL_IND_FAR 75h (2.0: 76h) */
        }
        break;
    case 6:
        EMIT_INLINE_ARGUMENTS(cursor);
        low = 1;
        break;
    default:
        REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
    }
#undef ARG
#undef VALUE_LOW
#undef VALUE_HIGH
    scratch_release(mark);
    if (ENTRY_RESULT(description) == 15)
        high = constant(0xC6, 0);      /* 1.01: OPC_FROM_ES C6h (2.0: C7h) */
    return (i32)((u32)low | (u32)high << 16);
}

/* for intrinsic number kind 6 (__emit__) checks the argument list value: at least one
   argument, and each a constant or an address, possibly cast */
void CHECK_EMIT_ARGUMENTS(u16 kind, u16 value)
{
    if (kind == 6) {
        if (value == 0)
            REPORT_ERROR(MSG_TOO_FEW_PARAMETERS_46, STR_EMIT_P);
        CHECK_EMIT_ARGUMENT_LIST(value);
    }
}
