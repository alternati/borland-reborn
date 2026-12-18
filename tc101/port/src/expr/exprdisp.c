/* exprdisp.c: from tc101/tcc/src/expr/EXPRDISP.C (overlay ovr056).

   Carried from bc20/port/src/expr/exprdisp.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ANALYZE_AND_DECAY (the source the same); RESOLVE_SYMBOL_REFERENCE (the same but for names
   and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#include "stack.h"
#include "fields.h"
#include "token.h"

/* ANALYZE_EXPRESSION, then CONVERT_TO_RVALUE unless the value is discarded (type
   VOID_TYPE): the usual entry when a value is needed */
u16 ANALYZE_AND_DECAY(u16 expression, u16 type)
{
    u16 result = ANALYZE_EXPRESSION(expression, type, 0);
    if (type != VOID_TYPE)
        result = CONVERT_TO_RVALUE(result);
    return result;
}

#define LEFT(node) EXPR_W((node), EXPR_LEFT)

/* a symbol leaf (operator 1): its type becomes the symbol's.  In C++ RESOLVE_SYMBOL_NODE
   does the work (overloads, members, the wanted type); in C a symbol of storage class 0Fh
   (probably an enumerator) becomes an int constant of its value.  A leaf with no symbol
   comes back as it is */
u16 RESOLVE_SYMBOL_REFERENCE(u16 expression, u16 type)
{
    if ((EXPR_B(expression, EXPR_NODE_FLAGS) & 1) || !LEFT(expression))
        return expression;
    u16 symbol = LEFT(expression);
    EXPR_W(expression, EXPR_TYPE) = SYM_W(symbol, SYM_TYPE);
    if (CPP_MODE)
        return RESOLVE_SYMBOL_NODE(expression, type);
    if ((SYM_B(symbol, SYM_STORAGE_CLASS) >> 3) == 0x0F) {
        FREE_EXPR_NODE(expression);
        expression = MAKE_INT_CONSTANT(SYM_W(symbol, SYM_TYPE), (i32)(i16)SYM_W(symbol, SYM_CONST_VALUE));
    }
    EXPR_B(expression, EXPR_NODE_FLAGS) |= 1;
    return expression;
}
