/* convert.c: from tc101/tcc/src/expr/CONVERT.C (overlay ovr060): the conversions every checker
   uses: building * and & nodes, decaying arrays and functions to pointers, reading a value out
   of a reference (CONVERT_TO_RVALUE), the implicit conversion of a value to a type with its
   portability warnings (CONVERT_EXPR_TO_TYPE), the check of an explicit cast (CHECK_CAST) and
   bringing the operands of a binary operator to a common type (USUAL_ARITHMETIC_CONVERSIONS,
   BALANCE_BINARY_OPERANDS).  Conversions are cast nodes (MAKE_CAST_NODE, operator 35h) that
   ANALYZE_EXPRESSION then checks; a conversion that changes nothing just retypes the operand.
   MAKE_UNARY_NODE takes token codes: 18h *, 1Bh &, 16h +, 1Dh the & of a plain function.
   RANK(k) is byte 0 of the kind's KIND_SIZE_TABLE row, its size in bytes.  Nodes made here
   copy the source position (6 bytes at node + 14h) of the node they are made from.

   Carried from bc20/port/src/expr/convert.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): MAKE_ADDRESS_OF (the source the same); IS_BIT_FIELD_NODE (the source
   the same but for names and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"

#define TYPE_OF(node) EXPR_W((node), EXPR_TYPE)
#define RIGHT(node) EXPR_W((node), EXPR_RIGHT)

/* &node, with node's own type as the target */
u16 MAKE_ADDRESS_OF(u16 node)
{
    return C7CHAIN(node, TYPE_OF(node));
}

/* 1 for object.member where the member is a bitfield (flag 4) */
u8 IS_BIT_FIELD_NODE(u16 node)
{
    if (EXPR_W(node, EXPR_OP) != EOP_DOT)
        return 0;
    return (EXPR_B(RIGHT(node), EXPR_NODE_FLAGS) & 4) != 0;
}
