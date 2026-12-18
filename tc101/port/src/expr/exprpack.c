/* exprpack.c: from tc101/tcc/src/expr/EXPRPACK.C (overlay ovr097): expression trees packed
   into PACKED_EXPR_POOL_SEG and unpacked again (for inline function bodies and default
   arguments kept past the statement that made them).  A packed record has a 10-byte header
   (kind byte, flags byte, type, the 6-byte source position) and then, by kind, the constant's
   long, the operand words, or the packed operands.  The pool's descriptor words are segment,
   capacity, used, and a word cleared on reset.

   Carried from bc20/port/src/expr/exprpack.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): EXPR_BANK_MARK, EXPR_BANK_RESET (the source the same); the file's
   other functions are not translated yet.

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PACK_EXPR_TREE, UNPACK_EXPR_TREE (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "exprop.h"
#include "protos.h"
#include "fields.h"
#define BANK_USED W(fp_add(PACKED_EXPR_POOL_SEG_P, 4))
#define BANK_WORD6 W(fp_add(PACKED_EXPR_POOL_SEG_P, 6))

/* the packed pool's fill position, for EXPR_BANK_RESET */
u16 EXPR_BANK_MARK(void) { return BANK_USED; }

/* free every packed record allocated after position */
void EXPR_BANK_RESET(u16 position)
{
    BANK_WORD6 = 0;
    BANK_USED = position;
}

/* ---- stage 10c part 5: PACK_EXPR_TREE, UNPACK_EXPR_TREE ---- */

#define RW(r, o) AT_W(PACKED_EXPR_POOL_SEG, (r) + (o))
#define RB(r, o) AT_B(PACKED_EXPR_POOL_SEG, (r) + (o))
#define RL(r, o) AT_L(PACKED_EXPR_POOL_SEG, (r) + (o))

static u16 alloc_record(u16 size) { return POOL_ALLOC(PACKED_EXPR_POOL_SEG_P, size); }

/* the packed record of expression (recursively), or 0 for a null tree or an error node.
   The packed record: operator byte, node flags, type, the source location (6 bytes), then
   the operands from PEXPR_OPERANDS */
u16 PACK_EXPR_TREE(u16 expression)
{
    if (!expression || EXPR_W(expression, EXPR_OP) == EOP_ERROR)
        return 0;
    u16 record;
    switch (EXPR_W(expression, EXPR_OP)) {
    case EOP_CONST:
        record = alloc_record(14);
        RL(record, PEXPR_VALUE) = EXPR_L(expression, EXPR_VALUE);
        break;
    case EOP_REAL:
        record = alloc_record(20);
        RTL_MEMMOVE(MK_FP(PACKED_EXPR_POOL_SEG, record + PEXPR_OPERANDS), MK_FP(EXPR_POOL_SEG, expression + EXPR_LEFT), 10);
        break;
    case EOP_MEMBER_PTR:
    case EOP_SYMBOL:
    case EOP_ELLIPSIS:
        record = alloc_record(16);
        RW(record, PEXPR_LEFT) = EXPR_W(expression, EXPR_LEFT);
        RW(record, PEXPR_RIGHT) = EXPR_W(expression, EXPR_RIGHT);
        RW(record, PEXPR_SCOPE_CLASS) = EXPR_W(expression, EXPR_SCOPE_CLASS);
        break;
    case EOP_MEMBER_NAME:
        record = alloc_record(18);
        RW(record, PEXPR_LEFT) = EXPR_W(expression, EXPR_LEFT);
        RW(record, PEXPR_RIGHT) = EXPR_W(expression, EXPR_RIGHT);
        RW(record, PEXPR_SCOPE_CLASS) = EXPR_W(expression, EXPR_SCOPE_CLASS);
        RW(record, PEXPR_NAME_KIND) = EXPR_W(expression, EXPR_NAME_KIND);
        break;
    case EOP_FIELD_REF:
        record = alloc_record(14);
        RW(record, PEXPR_LEFT) = EXPR_W(expression, EXPR_LEFT);
        RW(record, PEXPR_RIGHT) = EXPR_W(expression, EXPR_RIGHT);
        break;
    case EOP_MEMBER:
        record = alloc_record(14);
        RW(record, PEXPR_LEFT) = EXPR_W(expression, EXPR_LEFT);
        RB(record, PEXPR_BIT_WIDTH) = EXPR_B(expression, EXPR_BIT_WIDTH);
        RB(record, PEXPR_BIT_SHIFT) = EXPR_B(expression, EXPR_BIT_SHIFT);
        break;
    default: {
        record = alloc_record(14);
        u16 left = PACK_EXPR_TREE(EXPR_W(expression, EXPR_LEFT));
        RW(record, PEXPR_LEFT) = left;
        u16 right = PACK_EXPR_TREE(EXPR_W(expression, EXPR_RIGHT));
        RW(record, PEXPR_RIGHT) = right;
        break;
    }
    }
    RB(record, PEXPR_OP) = EXPR_B(expression, EXPR_OP);
    RB(record, PEXPR_NODE_FLAGS) = EXPR_B(expression, EXPR_NODE_FLAGS);
    RW(record, PEXPR_TYPE) = EXPR_W(expression, EXPR_TYPE);
    for (int i = 0; i < 6; i++)
        RB(record, 4 + i) = AT_B(EXPR_POOL_SEG, expression + EXPR_SRC_FILE + i);
    return record;
}

/* a tree of new expression nodes rebuilt from a packed record (0 gives 0) */
u16 UNPACK_EXPR_TREE(u16 record)
{
    if (!record)
        return 0;
    u16 expression = ALLOC_EXPR_NODE();
    EXPR_W(expression, EXPR_OP) = RB(record, PEXPR_OP);
    EXPR_B(expression, EXPR_NODE_FLAGS) = RB(record, PEXPR_NODE_FLAGS);
    EXPR_W(expression, EXPR_TYPE) = RW(record, PEXPR_TYPE);
    for (int i = 0; i < 6; i++)
        AT_B(EXPR_POOL_SEG, expression + EXPR_SRC_FILE + i) = RB(record, 4 + i);
    switch (RB(record, PEXPR_OP)) {
    case EOP_CONST:
        EXPR_L(expression, EXPR_VALUE) = RL(record, PEXPR_VALUE);
        break;
    case EOP_REAL:
        RTL_MEMMOVE(MK_FP(EXPR_POOL_SEG, expression + EXPR_LEFT), MK_FP(PACKED_EXPR_POOL_SEG, record + PEXPR_OPERANDS), 10);
        break;
    case EOP_MEMBER_PTR:
    case EOP_SYMBOL:
    case EOP_ELLIPSIS:
        EXPR_W(expression, EXPR_LEFT) = RW(record, PEXPR_LEFT);
        EXPR_W(expression, EXPR_RIGHT) = RW(record, PEXPR_RIGHT);
        EXPR_W(expression, EXPR_SCOPE_CLASS) = RW(record, PEXPR_SCOPE_CLASS);
        break;
    case EOP_MEMBER_NAME:
        EXPR_W(expression, EXPR_LEFT) = RW(record, PEXPR_LEFT);
        EXPR_W(expression, EXPR_RIGHT) = RW(record, PEXPR_RIGHT);
        EXPR_W(expression, EXPR_SCOPE_CLASS) = RW(record, PEXPR_SCOPE_CLASS);
        EXPR_W(expression, EXPR_NAME_KIND) = RW(record, PEXPR_NAME_KIND);
        break;
    case EOP_FIELD_REF:
        EXPR_W(expression, EXPR_LEFT) = RW(record, PEXPR_LEFT);
        EXPR_W(expression, EXPR_RIGHT) = RW(record, PEXPR_RIGHT);
        break;
    case EOP_MEMBER:
        EXPR_W(expression, EXPR_LEFT) = RW(record, PEXPR_LEFT);
        EXPR_B(expression, EXPR_BIT_WIDTH) = RB(record, PEXPR_BIT_WIDTH);
        EXPR_B(expression, EXPR_BIT_SHIFT) = RB(record, PEXPR_BIT_SHIFT);
        break;
    default: {
        u16 left = UNPACK_EXPR_TREE(RW(record, PEXPR_LEFT));
        EXPR_W(expression, EXPR_LEFT) = left;
        u16 right = UNPACK_EXPR_TREE(RW(record, PEXPR_RIGHT));
        EXPR_W(expression, EXPR_RIGHT) = right;
        break;
    }
    }
    return expression;
}
