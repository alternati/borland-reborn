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
   and constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   GENERATE_TEMP_NAME, APPEND_TEMP_DESTRUCTORS (the source the same); EXPR_HAS_ERROR,
   IS_NAMED_OBJECT_EXPR (the same but for names and constants). */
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

#define TYPE_OF(n) EXPR_W((n), EXPR_TYPE)
#define OP_FLAGS(n) EXPR_OP_FLAGS_AT(OP(n))
#define STORAGE(sym) (SYM_B((sym), SYM_STORAGE_CLASS) >> 3)

/* the next temporary's name, "_$" and TEMP_NAME_COUNTER in base 26 as letters (A, B...,
   least significant first), as a name record */
u16 GENERATE_TEMP_NAME(void)
{
    u16 mark = scratch_mark();
    farptr name = scratch_alloc(20);
    farptr p = name;
    u16 count = TEMP_NAME_COUNTER++;
    B(p) = '_';
    p = fp_add(p, 1);
    B(p) = '$';
    p = fp_add(p, 1);
    do {
        B(p) = (u8)(count % 26 + 'A');
        p = fp_add(p, 1);
        count /= 26;
    } while (count);
    B(p) = 0;
    u16 record = BCC_SYMBOL_CREATE(name, 0);
    scratch_release(mark);
    return record;
}

/* 1 when the tree contains an error node (operator 0) */
u8 EXPR_HAS_ERROR(u16 node)
{
    if (!node)
        return 0;
    if (OP(node) == 0)
        return 1;
    if (OP_FLAGS(node) & 4)
        return 0;
    return EXPR_HAS_ERROR(LEFT(node)) || EXPR_HAS_ERROR(RIGHT(node));
}

/* 1 when the tree, with cancelling & and * pairs and the left parts of commas taken away,
   is a symbol (SYM_FLAGS 20h, not class 6) of the whole expression's type, which can be
   reused instead of copied to a temporary */
u8 IS_NAMED_OBJECT_EXPR(u16 expression)
{
    i16 depth = 0;
    u16 operation = 0x32;
    if (!expression || OP(expression) == 0)
        return 0;
    u16 type = TYPE_OF(expression);
    for (;;) {
        if (OP(expression) == EOP_DEREF || OP(expression) == 0x42 || OP(expression) == EOP_ADDR) {
            operation = OP(expression);
            depth += OP(expression) == EOP_DEREF ? 1 : -1;
            expression = LEFT(expression);
        } else if (OP(expression) == EOP_COMMA)
            expression = RIGHT(expression);
        else
            break;
    }
    return OP(expression) == 1 && (SYM_B(LEFT(expression), SYM_FLAGS) & 0x20) && STORAGE(LEFT(expression)) != 6 &&
           depth == 0 && operation == 0x32 && SYM_W(LEFT(expression), SYM_TYPE) == type;
}


/* at the end of a full expression, the destructor calls for the temporaries made since
   the scope's SCOPE_TEMPS stood at scope appended, their entries freed, and expression,
   list returned so that the whole keeps the expression's value (saved in a temporary
   when it is not void) */
u16 APPEND_TEMP_DESTRUCTORS(u16 expression, u16 scope)
{
    u16 list = BUILD_TEMP_DESTRUCTORS(SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS), scope);
    while (SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) != scope) {
        u16 entry = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
        SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) = TDTOR_W(entry, TDTOR_NEXT);
        FREE_TEMP_ENTRY(entry);
    }
    if (!list)
        return expression;
    if (TYPE_SIZE(TYPE_OF(expression)) == 0)
        return ANALYZE_EXPRESSION(JOIN_COMMA_EXPR(expression, list), 0, 0);
    u16 mark = scratch_mark();
    farptr slots = scratch_alloc(4);    /* expression, extra */
    W(slots) = expression;
    W(fp_add(slots, 2)) = 0;
    SAVE_EXPR_IN_TEMP(slots, fp_add(slots, 2));
    expression = W(slots);
    u16 extra = W(fp_add(slots, 2));
    scratch_release(mark);
    return ANALYZE_EXPRESSION(JOIN_COMMA_EXPR(JOIN_COMMA_EXPR(extra, list), expression), 0, 0);
}
