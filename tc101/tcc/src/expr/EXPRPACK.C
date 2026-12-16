/* target: ovr097_C42UNIT */
/* Role: expressions: packs expression trees into compact records in a separate pool and
   rebuilds them; used for inline bodies and default arguments, with pool mark/reset. Entry
   points: PACK_EXPR_TREE, UNPACK_EXPR_TREE, EXPR_BANK_MARK, EXPR_BANK_RESET. Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: expression nodes (EXPR_POOL_SEG) live only until the pool is reset, but
   some trees must be kept longer: default arguments of C++ functions, inline function
   bodies (expr/INLINEXP.C) and the deferred initialisers of expr/LOWEREXP.C. This file
   copies such a tree into PACKED_EXPR_POOL_SEG in a compact form, and copies it back
   into fresh expression nodes when it is needed (UNPACK_EXPR_TREE, each time, so every
   use gets its own nodes). A packed record has a header (byte 0 operator, byte 1 node
   flags, word 2 type, words 4..9 the source position, struct C42StoredHeader) followed
   from offset 10 (PEXPR_OPERANDS) by what the operator needs: the long value of a
   constant, the 10-byte long double of a floating constant (operator 3), the operand
   words of a leaf (operators 1 and 7 symbols, 0x48, 0x38 member names, 0x4A, 0x39
   members), or for every other operator the packed records of its two operands.
   Leaves are therefore 14 to 20 bytes instead of a full 0x1A-byte node. Error nodes and
   empty trees pack to 0. EXPR_BANK_MARK / EXPR_BANK_RESET let a caller free everything
   packed after a mark. */
/* Compact expression records and their reconstruction. */
/* opts: -mm -G- -O -Z -p -Y -a */
#include <dos.h>
#include "EXPRPACK.H"
#include "POOL.H"
#include "POOL.H"
#include "FIELDS.H"
#define RECORD(r) (*(struct C42StoredHeader far *)MK_FP(PACKED_EXPR_POOL_SEG,(r)))
#define LOCATION(s,o) (*(struct C42Location far *)MK_FP((s),(o)))
#define BANK (*(struct C42PoolState near *)&PACKED_EXPR_POOL_SEG)
/* PACK_EXPR_TREE: packs expression (recursively) and returns the packed record, or 0
   for a null tree or an error node. The source tree is left as it is. */
unsigned int far pascal PACK_EXPR_TREE(unsigned int expression)
{
    register unsigned int record;
    if(!expression||!EXPR_W(expression,EXPR_OP)) return 0;
    switch(EXPR_W(expression,EXPR_OP)) {
    case EOP_CONST:
        record=POOL_ALLOC(&PACKED_EXPR_POOL_SEG,14);
        PEXPR_L(record,PEXPR_VALUE)=EXPR_L(expression,EXPR_VALUE);
        break;
    case EOP_REAL:
        record=POOL_ALLOC(&PACKED_EXPR_POOL_SEG,20);
        RTL_MEMMOVE(MK_FP(PACKED_EXPR_POOL_SEG,record+PEXPR_OPERANDS),MK_FP(EXPR_POOL_SEG,expression+EXPR_LEFT),10);
        break;
    case EOP_MEMBER_PTR:
        record=POOL_ALLOC(&PACKED_EXPR_POOL_SEG,16);
        PEXPR_W(record,PEXPR_LEFT)=EXPR_W(expression,EXPR_LEFT);
        PEXPR_W(record,PEXPR_RIGHT)=EXPR_W(expression,EXPR_RIGHT);
        PEXPR_W(record,PEXPR_SCOPE_CLASS)=EXPR_W(expression,EXPR_SCOPE_CLASS);
        break;
    case EOP_SYMBOL:case EOP_ELLIPSIS:
        record=POOL_ALLOC(&PACKED_EXPR_POOL_SEG,16);
        PEXPR_W(record,PEXPR_LEFT)=EXPR_W(expression,EXPR_LEFT);
        PEXPR_W(record,PEXPR_RIGHT)=EXPR_W(expression,EXPR_RIGHT);
        PEXPR_W(record,PEXPR_SCOPE_CLASS)=EXPR_W(expression,EXPR_SCOPE_CLASS);
        break;
    case EOP_MEMBER_NAME:
        record=POOL_ALLOC(&PACKED_EXPR_POOL_SEG,18);
        PEXPR_W(record,PEXPR_LEFT)=EXPR_W(expression,EXPR_LEFT);
        PEXPR_W(record,PEXPR_RIGHT)=EXPR_W(expression,EXPR_RIGHT);
        PEXPR_W(record,PEXPR_SCOPE_CLASS)=EXPR_W(expression,EXPR_SCOPE_CLASS);
        PEXPR_W(record,PEXPR_NAME_KIND)=EXPR_W(expression,EXPR_NAME_KIND);
        break;
    case EOP_FIELD_REF:
        record=POOL_ALLOC(&PACKED_EXPR_POOL_SEG,14);
        PEXPR_W(record,PEXPR_LEFT)=EXPR_W(expression,EXPR_LEFT);
        PEXPR_W(record,PEXPR_RIGHT)=EXPR_W(expression,EXPR_RIGHT);
        break;
    case EOP_MEMBER:
        record=POOL_ALLOC(&PACKED_EXPR_POOL_SEG,14);
        PEXPR_W(record,PEXPR_LEFT)=EXPR_W(expression,EXPR_LEFT);
        PEXPR_B(record,PEXPR_BIT_WIDTH)=EXPR_B(expression,EXPR_BIT_WIDTH);
        PEXPR_B(record,PEXPR_BIT_SHIFT)=EXPR_B(expression,EXPR_BIT_SHIFT);
        break;
    default:
        record=POOL_ALLOC(&PACKED_EXPR_POOL_SEG,14);
        PEXPR_W(record,PEXPR_LEFT)=PACK_EXPR_TREE(EXPR_W(expression,EXPR_LEFT));
        PEXPR_W(record,PEXPR_RIGHT)=PACK_EXPR_TREE(EXPR_W(expression,EXPR_RIGHT));
        break;
    }
    RECORD(record).kind=EXPR_B(expression,EXPR_OP);
    RECORD(record).flags=EXPR_B(expression,EXPR_NODE_FLAGS);
    RECORD(record).type=EXPR_W(expression,EXPR_TYPE);
    RECORD(record).location=LOCATION(EXPR_POOL_SEG,expression+EXPR_SRC_FILE);
    return record;
}
/* UNPACK_EXPR_TREE: rebuilds a tree of new expression nodes from a packed record
   (0 gives 0). */
unsigned int far pascal UNPACK_EXPR_TREE(register unsigned int record)
{
    register unsigned int expression;
    if(!record) return 0;
    expression=ALLOC_EXPR_NODE();
    EXPR_W(expression,EXPR_OP)=PEXPR_B(record,PEXPR_OP);
    EXPR_B(expression,EXPR_NODE_FLAGS)=PEXPR_B(record,PEXPR_NODE_FLAGS);
    EXPR_W(expression,EXPR_TYPE)=PEXPR_W(record,PEXPR_TYPE);
    LOCATION(EXPR_POOL_SEG,expression+EXPR_SRC_FILE)=RECORD(record).location;
    switch(PEXPR_B(record,PEXPR_OP)) {
    case EOP_CONST:
        EXPR_L(expression,EXPR_VALUE)=PEXPR_L(record,PEXPR_VALUE);
        break;
    case EOP_REAL:
        RTL_MEMMOVE(MK_FP(EXPR_POOL_SEG,expression+EXPR_LEFT),MK_FP(PACKED_EXPR_POOL_SEG,record+PEXPR_OPERANDS),10);
        break;
    case EOP_MEMBER_PTR:
        EXPR_W(expression,EXPR_LEFT)=PEXPR_W(record,PEXPR_LEFT);
        EXPR_W(expression,EXPR_RIGHT)=PEXPR_W(record,PEXPR_RIGHT);
        EXPR_W(expression,EXPR_SCOPE_CLASS)=PEXPR_W(record,PEXPR_SCOPE_CLASS);
        break;
    case EOP_SYMBOL:case EOP_ELLIPSIS:
        EXPR_W(expression,EXPR_LEFT)=PEXPR_W(record,PEXPR_LEFT);
        EXPR_W(expression,EXPR_RIGHT)=PEXPR_W(record,PEXPR_RIGHT);
        EXPR_W(expression,EXPR_SCOPE_CLASS)=PEXPR_W(record,PEXPR_SCOPE_CLASS);
        break;
    case EOP_MEMBER_NAME:
        EXPR_W(expression,EXPR_LEFT)=PEXPR_W(record,PEXPR_LEFT);
        EXPR_W(expression,EXPR_RIGHT)=PEXPR_W(record,PEXPR_RIGHT);
        EXPR_W(expression,EXPR_SCOPE_CLASS)=PEXPR_W(record,PEXPR_SCOPE_CLASS);
        EXPR_W(expression,EXPR_NAME_KIND)=PEXPR_W(record,PEXPR_NAME_KIND);
        break;
    case EOP_FIELD_REF:
        EXPR_W(expression,EXPR_LEFT)=PEXPR_W(record,PEXPR_LEFT);
        EXPR_W(expression,EXPR_RIGHT)=PEXPR_W(record,PEXPR_RIGHT);
        break;
    case EOP_MEMBER:
        EXPR_W(expression,EXPR_LEFT)=PEXPR_W(record,PEXPR_LEFT);
        EXPR_B(expression,EXPR_BIT_WIDTH)=PEXPR_B(record,PEXPR_BIT_WIDTH);
        EXPR_B(expression,EXPR_BIT_SHIFT)=PEXPR_B(record,PEXPR_BIT_SHIFT);
        break;
    default:
        EXPR_W(expression,EXPR_LEFT)=UNPACK_EXPR_TREE(PEXPR_W(record,PEXPR_LEFT));
        EXPR_W(expression,EXPR_RIGHT)=UNPACK_EXPR_TREE(PEXPR_W(record,PEXPR_RIGHT));
        break;
    }
    return expression;
}
/* EXPR_BANK_MARK: the current fill position of the packed pool, for EXPR_BANK_RESET. */
unsigned int far pascal EXPR_BANK_MARK(void)
{
    return BANK.used;
}
/* EXPR_BANK_RESET: frees every packed record allocated after position (a value from
   EXPR_BANK_MARK). */
void far pascal EXPR_BANK_RESET(unsigned int position)
{
    BANK.word6=0;
    BANK.used=position;
}
