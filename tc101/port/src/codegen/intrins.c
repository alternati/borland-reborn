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
   CHECK_EMIT_ARGUMENTS (the source the same). */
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
#define ENTRY(i) fp_add(INTRINSIC_TABLE_P, (i) * 10)
#define ENTRY_RESULT(e) SB(fp_add((e), 2))
#define ENTRY_COUNT(e) SB(fp_add((e), 4))
#define ENTRY_TYPE(e, i) SB(fp_add((e), 5 + (i)))

static u16 constant(u8 kind, i32 value)
{
    return NEW_CONSTANT_NODE(kind, (u16)((u32)value >> 16), (u16)value);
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
