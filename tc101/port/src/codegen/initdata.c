/* initdata.c: from tc101/tcc/src/codegen/INITDATA.C (overlay ovr171): writes the bytes of one
   constant initialiser value, for static data.  The value is an already folded expression
   node: an integer or pointer constant (EOP_CONST), a floating constant (EOP_REAL, a 10-byte
   long double in the node from EXPR_LEFT on, narrowed to float or double), or the address of
   a symbol (EOP_ADDR over an EOP_SYMBOL node, possibly under EOP_CAST nodes), which goes out
   through WORD_HOOK (near address) or ALT_HOOK (far address) so the output layer can add a
   fixup.  Anything else is an error.  Bytes go to the data byte pool (EMIT_VALUE) or to
   BYTE_HOOK.  The expression pool is reset at the end.

   Stage 10d writes EMIT_INITIALIZER_VALUE_FAR from 1.01's source, bc20/port's
   src/codegen/initdata.c beside it.  1.01 names the function after its overlay stub entry,
   where 2.0's source has it static as EMIT_INITIALIZER_VALUE (carry.tsv: absent, the name
   being 2.0's; tools/carrylist.py matches by name, so 10c did not reach it).  The statements
   are 2.0's: 1.01 picks the byte writer once through a function pointer, which makes the
   same calls; the value kinds and operators are 1.01's names for 2.0's numbers. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "kind.h"
#include "exprop.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"

static void emit(u16 direct, u8 value)
{
    if (direct != 0)
        EMIT_VALUE((i8)value);
    else
        CALL_FAR(BYTE_HOOK, A16(value));
}

/* emits constant expression node as initialiser bytes, low byte first; direct non-zero
   sends them to the data byte pool (EMIT_VALUE), zero to BYTE_HOOK.  Called by STMTBLK.C and
   CDECL.C */
void EMIT_INITIALIZER_VALUE_FAR(u16 node, u16 direct)
{
    if (EXPR_W(node, EXPR_OP) == EOP_CONST) {
        u32 value = EXPR_UL(node, EXPR_LEFT);
        switch (EXPR_W(node, EXPR_KIND)) {
        case TK_CHAR: case TK_UCHAR:
            emit(direct, EXPR_B(node, EXPR_VALUE));
            break;
        case TK_SHORT: case TK_USHORT: case TK_INT: case TK_UINT: case TK_NEAR_PTR: case TK_SEG_PTR: case TK_ENUM:
            emit(direct, EXPR_B(node, EXPR_VALUE));
            emit(direct, (u8)(value >> 8));
            break;
        case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
            emit(direct, EXPR_B(node, EXPR_VALUE));
            emit(direct, (u8)(value >> 8));
            emit(direct, (u8)(value >> 16));
            emit(direct, (u8)(value >> 24));
            break;
        }
    } else if (EXPR_W(node, EXPR_OP) == EOP_REAL) {
        /* the original frame from BP-1Ch (as 2.0's: the same declarations): extended, wide at
           0Ah, single at 12h */
        u16 mark = scratch_mark();
        farptr v = scratch_alloc(0x1C);
        farptr extended = v, wide = fp_add(v, 0x0A), single = fp_add(v, 0x12);
        switch (EXPR_W(node, EXPR_KIND)) {
        case TK_FLOAT:
            RTL_MEMMOVE(extended, MK_FP(EXPR_POOL_SEG, node + EXPR_LEFT), 10);
            RTL_LDOUBLE_TO_FLOAT(extended, single);
            for (int index = 0; index < 4; index++)
                emit(direct, B(fp_add(single, index)));
            break;
        case TK_DOUBLE:
            RTL_MEMMOVE(extended, MK_FP(EXPR_POOL_SEG, node + EXPR_LEFT), 10);
            RTL_LDOUBLE_TO_DOUBLE(extended, wide);
            for (int index = 0; index < 8; index++)
                emit(direct, B(fp_add(wide, index)));
            break;
        case TK_LDOUBLE:
            for (int index = 0; index < 10; index++)
                emit(direct, EXPR_B(node, EXPR_LEFT + index));
            break;
        }
        scratch_release(mark);
    } else {
        u16 value = node;
        while (EXPR_W(value, EXPR_OP) == EOP_CAST)
            value = EXPR_W(value, EXPR_LEFT);
        if (EXPR_W(value, EXPR_OP) != EOP_ADDR || EXPR_W(EXPR_W(value, EXPR_LEFT), EXPR_OP) != EOP_SYMBOL)
            REPORT_ERROR(MSG_ILLEGAL_INITIALIZATION);
        else {
            value = EXPR_W(value, EXPR_LEFT);
            switch (EXPR_W(node, EXPR_KIND)) {
            case TK_SEG_PTR:
                REPORT_FATAL(MSG_ILLEGAL_INITIALIZATION);
                /* fall through - REPORT_FATAL does not return */
            case TK_SHORT: case TK_USHORT: case TK_INT: case TK_UINT: case TK_NEAR_PTR: case TK_ENUM:
                CALL_FAR(WORD_HOOK, A16(EXPR_W(value, EXPR_LEFT)), A16(EXPR_W(value, EXPR_RIGHT)));
                break;
            case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
                CALL_FAR(ALT_HOOK, A16(EXPR_W(value, EXPR_LEFT)), A16(EXPR_W(value, EXPR_RIGHT)));
                break;
            default:
                REPORT_ERROR(MSG_ILLEGAL_INITIALIZATION);
            }
        }
    }
    CALL_FAR0(RESET_EXPR_POOL_HOOK);
}
