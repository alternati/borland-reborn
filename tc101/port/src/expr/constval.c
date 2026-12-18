/* constval.c: from tc101/tcc/src/expr/CONSTVAL.C (overlay ovr115): CONST_EXPR_VALUE_BODY,
   the value of a constant expression into *result (left unchanged after an error; 1 for an
   error node).  type goes to PARSE_ASSIGNMENT_EXPR; a constant node keeps its long at
   EXPR_LEFT.

   Carried from bc20/port/src/expr/constval.c (stage 10c part 5), TCC.EXE's code being close
   to BCC.EXE's (carry.tsv: similar): 1.01's source names the operator and value fields
   2.0's wrote as raw offsets; the statements are the same. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "fields.h"
#include "exprop.h"

void CONST_EXPR_VALUE_BODY(u16 type, farptr result)
{
    u16 node = PARSE_ASSIGNMENT_EXPR(type);
    node = SIMPLIFY_EXPRESSION(ANALYZE_AND_DECAY(node, INT_TYPE), 0);
    if (EXPR_W(node, EXPR_OP) == EOP_ERROR)
        SD(result) = 1;
    else if (IS_CONSTANT_EXPR(node))
        SD(result) = EXPR_L(node, EXPR_LEFT);
    else
        REPORT_CURRENT_TOKEN(MSG_CONSTANT_EXPRESSION);
    FREE_EXPR_TREE(node);
}
