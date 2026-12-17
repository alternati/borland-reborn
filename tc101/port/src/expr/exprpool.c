/* exprpool.c: from tc101/tcc/src/expr/EXPRPOOL.C (overlay ovr088): the toolkit for expression
   trees of the C++ front end (the C front end has EXPRMAKE.C): 1Ah-byte nodes in
   EXPR_POOL_SEG, allocated and freed here, the common node shapes (constants, symbol leaves,
   unary, binary, cast, call and list nodes), compiler temporaries, and questions about trees
   (an lvalue? free of side effects? a constant? a link-time constant? two trees equal?), and
   tree copies.  MAKE_UNARY_NODE, MAKE_BINARY_NODE and MAKE_CONDITIONAL_NODE take a token code
   (TOKEN.H), turned into an operator by TOKEN_TO_OPERATOR; their nodes get flag 20h, "not
   analysed, may be an overloaded operator".  Operators without a name: 0 an error node, 1 a
   symbol leaf, 3 a long double constant, 7 probably the "..." leaf, 2Bh an argument-list cell,
   35h a cast, 36h a call, 38h a member name, 39h a member, 4Ah a field reference.
   EXPR_OP_FLAGS[op]: 4 a leaf (its operand words are data), 1 a side effect, 2 commutative.

   Carried from bc20/port/src/expr/exprpool.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): RESET_EXPR_POOL_ALT (the source the same); ALLOC_EXPR_NODE,
   CHECK_NULL_CONSTANT, FIND_BASE_SYMBOL, MAKE_REAL_CONSTANT (the source the same but for names
   and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"

#define OP(n) EXPR_W((n), EXPR_OP)
#define LEFT(n) EXPR_W((n), EXPR_LEFT)
#define RIGHT(n) EXPR_W((n), EXPR_RIGHT)

/* a new zeroed node with the current token's source position */
u16 ALLOC_EXPR_NODE(void)
{
    u16 node = POOL_ALLOC_REUSE(EXPR_POOL_SEG_P, 0x1A);
    RTL_MEMSET(MK_FP(EXPR_POOL_SEG, node), 0, 0x1A);
    EXPR_W(node, EXPR_SRC_FILE) = CURRENT_TOKEN_FILE;
    EXPR_W(node, EXPR_SRC_LINE) = CURRENT_TOKEN_LINE;
    EXPR_W(node, EXPR_SRC_WORD3) = CURRENT_TOKEN_LOC_WORD3;
    return node;
}

/* the whole pool emptied at once (RESET_EXPR_POOL's body) */
void RESET_EXPR_POOL_ALT(void)
{
    EXPR_POOL_USED = 0;
    EXPR_POOL_UNIT = 2;
}

/* a floating constant (operator 3) holding the 10-byte long double at value */
u16 MAKE_REAL_CONSTANT(u16 type, farptr value)
{
    u16 node = ALLOC_EXPR_NODE();
    EXPR_W(node, EXPR_OP) = 3;
    EXPR_W(node, EXPR_TYPE) = type;
    EXPR_B(node, EXPR_NODE_FLAGS) = 1;
    RTL_MEMMOVE(MK_FP(EXPR_POOL_SEG, node + EXPR_LEFT), value, 10);
    return node;
}

/* expression simplified when it is a constant expression, *zero set when it is the integer
   0, a null pointer constant */
u16 CHECK_NULL_CONSTANT(u16 expression, farptr zero)
{
    B(zero) = 0;
    if (IS_LINK_TIME_CONSTANT(expression)) {
        if (OP(expression) != EOP_CONST && OP(expression) != 3)
            expression = SIMPLIFY_EXPRESSION(expression, 0);
        if (OP(expression) == EOP_CONST)
            B(zero) = EXPR_L(expression, EXPR_VALUE) == 0;
    }
    return expression;
}

/* the symbol under a chain of &, * and 42h nodes (the right side of commas), or 0 */
u16 FIND_BASE_SYMBOL(u16 expression)
{
    while (expression) {
        if (OP(expression) == EOP_ADDR || OP(expression) == 0x42 || OP(expression) == EOP_DEREF)
            expression = LEFT(expression);
        else if (OP(expression) == EOP_COMMA)
            expression = RIGHT(expression);
        else if (OP(expression) == 1)
            return LEFT(expression);
        else
            return 0;
    }
    return 0;
}
