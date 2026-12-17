/* simplify.c: from tc101/tcc/src/expr/SIMPLIFY.C (overlay ovr096): the tree simplifier of the
   C++ front end, SIMPLIFY_EXPRESSION, run on analysed expressions before they are kept or
   handed on.  One walk (SIMPLIFY_NODE dispatches by operator) does three jobs: constant
   folding and algebraic identities (constant arithmetic by the FOLD_* functions, reached
   through the *_FN code pointers, with the long double helpers for floating constants);
   removal of unused values (mode 0: the value is discarded, and subtrees without side effects
   go, SIMPLIFY_NODE returning 0); and use tracking for warnings (each symbol leaf ORs flags
   into its SYM_FLAGS: 4 read, 2 assigned; a read before any assignment outside loops gives
   "possible use before definition").  mode: 0 discarded, 1 used, 2 used as an object (an
   lvalue under &, an assignment's target, a callee).  An operator with an error operand
   becomes the error node.  CONSTANT_TRUTH_VALUE: 0 false, 1 true, 2 unknown.  The long
   arithmetic is Borland's (longops.h).  SIMPLIFY_NODE's "out of memory" stack check is
   STACK_CHECK (native/stack.c).

   Carried from bc20/port/src/expr/simplify.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): COMPARE_SIGNED_LONG, COMPARE_UNSIGNED_LONG, FOLD_ADD_SIGNED,
   FOLD_ADD_UNSIGNED, FOLD_AND_LONG, FOLD_DIV_SIGNED, FOLD_DIV_UNSIGNED,
   FOLD_FAR_POINTER_CONSTANT, FOLD_MOD_SIGNED, FOLD_MOD_UNSIGNED, FOLD_MUL_SIGNED,
   FOLD_MUL_UNSIGNED, FOLD_OR_LONG, FOLD_SHIFT_SIGNED, FOLD_SHIFT_UNSIGNED, FOLD_SUB_SIGNED,
   FOLD_SUB_UNSIGNED, FOLD_XOR_LONG, NO_REAL_FOLD (the source the same); SIMPLIFY_AND,
   SIMPLIFY_CONDITIONAL, SIMPLIFY_LOGICAL_AND, SIMPLIFY_LOGICAL_OR, SIMPLIFY_OR, SIMPLIFY_XOR
   (the source the same but for names and constants); the file's other functions are not
   translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "longops.h"
#include "variadic.h"

#define OP(n) EXPR_W((n), EXPR_OP)
#define LEFT(n) EXPR_W((n), EXPR_LEFT)
#define RIGHT(n) EXPR_W((n), EXPR_RIGHT)
#define VALUE(n) EXPR_L((n), EXPR_VALUE)
#define IS_CONST(n) (OP(n) == EOP_CONST || OP(n) == 3)

/* the constant arithmetic, one function per operator and signedness, so that
   APPLY_CONSTANT_OP can be given the pair it needs.  Division and remainder by zero are
   reported by the callers before folding; the shifts shift right for a negative count */
i32 FOLD_ADD_SIGNED(i32 left, i32 right) { return (i32)((u32)left + (u32)right); }

u32 FOLD_ADD_UNSIGNED(u32 left, u32 right) { return left + right; }

i32 FOLD_SUB_SIGNED(i32 left, i32 right) { return (i32)((u32)left - (u32)right); }

u32 FOLD_SUB_UNSIGNED(u32 left, u32 right) { return left - right; }

i32 FOLD_MUL_SIGNED(i32 left, i32 right) { return (i32)((u32)left * (u32)right); }

u32 FOLD_MUL_UNSIGNED(u32 left, u32 right) { return left * right; }

i32 FOLD_DIV_SIGNED(i32 left, i32 right) { return right == 0 ? left : long_div(left, right); }

u32 FOLD_DIV_UNSIGNED(u32 left, u32 right) { return right == 0 ? left : left / right; }

i32 FOLD_MOD_SIGNED(i32 left, i32 right) { return long_mod(left, right); }

u32 FOLD_MOD_UNSIGNED(u32 left, u32 right) { return right == 0 ? 0 : left % right; }

i32 FOLD_AND_LONG(i32 left, i32 right) { return left & right; }

i32 FOLD_OR_LONG(i32 left, i32 right) { return left | right; }

i32 FOLD_XOR_LONG(i32 left, i32 right) { return left ^ right; }

i32 FOLD_SHIFT_SIGNED(i32 value, i32 count)
{
    if (count < 0)
        return long_shr(value, (u8)(0u - (u32)count), 0);
    return long_shl(value, (u8)count);
}

u32 FOLD_SHIFT_UNSIGNED(u32 value, i32 count)
{
    if (count < 0)
        return (u32)long_shr((i32)value, (u8)(0u - (u32)count), 1);
    return (u32)long_shl((i32)value, (u8)count);
}

/* -1, 0 or 1 like strcmp, for folding comparisons of constants */
i16 COMPARE_SIGNED_LONG(i32 left, i32 right) { return left == right ? 0 : left < right ? -1 : 1; }

i16 COMPARE_UNSIGNED_LONG(u32 left, u32 right) { return left == right ? 0 : left < right ? -1 : 1; }

/* the floating operation of operators that have none: the left value stays */
void NO_REAL_FOLD(i32 left, i32 right)
{
    (void)left;
    (void)right;
}

/* segment:offset (operator 2Dh) of two constants as one 32-bit constant */
u16 FOLD_FAR_POINTER_CONSTANT(u16 expr)
{
    if (OP(LEFT(expr)) == EOP_CONST && OP(RIGHT(expr)) == EOP_CONST)
        return REPLACE_WITH_TYPED_CONSTANT((i32)(((u32)LEFT(LEFT(expr)) << 16) + (u32)VALUE(RIGHT(expr))), expr);
    return expr;
}

/* & | ^: constants fold; for & x & 0 is 0 and x & -1 x; for | x | 0 is x and x | -1 -1; for
   ^ x ^ 0 is x and x ^ -1 ~x */
u16 SIMPLIFY_AND(u16 expr)
{
    if (IS_CONST(LEFT(expr)))
        expr = SWAP_OPERANDS(expr);
    if (IS_CONST(LEFT(expr)))
        expr = FOLD_CONSTANT_OPERANDS(expr, FOLD_AND_LONG_FN, FOLD_AND_LONG_FN, NO_REAL_FOLD_FN);
    else if (OP(RIGHT(expr)) == EOP_CONST) {
        if (VALUE(RIGHT(expr)) == 0)
            expr = REPLACE_WITH_TYPED_CONSTANT(0, expr);
        else if (VALUE(RIGHT(expr)) == -1)
            expr = REPLACE_WITH_LEFT(expr);
    }
    return expr;
}

u16 SIMPLIFY_OR(u16 expr)
{
    if (IS_CONST(LEFT(expr)))
        expr = SWAP_OPERANDS(expr);
    if (IS_CONST(LEFT(expr)))
        expr = FOLD_CONSTANT_OPERANDS(expr, FOLD_OR_LONG_FN, FOLD_OR_LONG_FN, NO_REAL_FOLD_FN);
    else if (OP(RIGHT(expr)) == EOP_CONST) {
        if (VALUE(RIGHT(expr)) == 0)
            expr = REPLACE_WITH_LEFT(expr);
        else if (VALUE(RIGHT(expr)) == -1)
            expr = REPLACE_WITH_TYPED_CONSTANT(-1, expr);
    }
    return expr;
}

u16 SIMPLIFY_XOR(u16 expr)
{
    if (IS_CONST(LEFT(expr)))
        expr = SWAP_OPERANDS(expr);
    if (IS_CONST(LEFT(expr)))
        expr = FOLD_CONSTANT_OPERANDS(expr, FOLD_XOR_LONG_FN, FOLD_XOR_LONG_FN, NO_REAL_FOLD_FN);
    else if (OP(RIGHT(expr)) == EOP_CONST) {
        if (VALUE(RIGHT(expr)) == 0)
            expr = REPLACE_WITH_LEFT(expr);
        else if (VALUE(RIGHT(expr)) == -1)
            expr = WRAP_IN_UNARY_NODE(0x2F, REPLACE_WITH_LEFT(expr));
    }
    return expr;
}

/* an error operand of && or ||: it replaces the node */
static u16 take_error(u16 expr, u16 error, u16 other)
{
    FREE_EXPR_TREE(other);
    FREE_EXPR_NODE(expr);
    return error;
}

/* a && b.  A false constant left side makes it 0 (the right side is not even simplified,
   so its symbols do not count as used); two constants fold; x && 0 becomes 0, or (x, 0)
   when x has side effects */
u16 SIMPLIFY_LOGICAL_AND(u16 expr, u16 mode)
{
    u16 flags = mode == 0 ? 0 : 4;
    u16 operand = SIMPLIFY_NODE(LEFT(expr), flags, 1);
    LEFT(expr) = operand;
    if (LEFT(expr) && OP(LEFT(expr)) == 0)
        return take_error(expr, LEFT(expr), RIGHT(expr));
    if (CONSTANT_TRUTH_VALUE(LEFT(expr)) == 0)
        return REPLACE_WITH_INT_CONSTANT(0, expr);
    operand = SIMPLIFY_NODE(RIGHT(expr), flags, mode);
    RIGHT(expr) = operand;
    if (RIGHT(expr) && OP(RIGHT(expr)) == 0)
        return take_error(expr, RIGHT(expr), LEFT(RIGHT(expr)));
    switch (CONSTANT_TRUTH_VALUE(LEFT(expr))) {
    case 1:
        switch (CONSTANT_TRUTH_VALUE(RIGHT(expr))) {
        case 0: expr = REPLACE_WITH_INT_CONSTANT(0, expr); break;
        case 1: expr = REPLACE_WITH_INT_CONSTANT(1, expr); break;
        }
        break;
    case 2:
        if (CONSTANT_TRUTH_VALUE(RIGHT(expr)) == 0) {
            if (IS_SIDE_EFFECT_FREE(LEFT(expr)))
                expr = REPLACE_WITH_INT_CONSTANT(0, expr);
            else {
                EXPR_W(expr, EXPR_OP) = EOP_COMMA;
                u16 zero = REPLACE_WITH_INT_CONSTANT(0, RIGHT(expr));
                RIGHT(expr) = zero;
            }
        }
        break;
    }
    return expr;
}

/* a || b, as a && b with true and false exchanged */
u16 SIMPLIFY_LOGICAL_OR(u16 expr, u16 mode)
{
    u16 flags = mode == 0 ? 0 : 4;
    u16 operand = SIMPLIFY_NODE(LEFT(expr), flags, 1);
    LEFT(expr) = operand;
    if (LEFT(expr) && OP(LEFT(expr)) == 0)
        return take_error(expr, LEFT(expr), RIGHT(expr));
    if (CONSTANT_TRUTH_VALUE(LEFT(expr)) == 1)
        return REPLACE_WITH_INT_CONSTANT(1, expr);
    operand = SIMPLIFY_NODE(RIGHT(expr), flags, mode);
    RIGHT(expr) = operand;
    if (RIGHT(expr) && OP(RIGHT(expr)) == 0)
        return take_error(expr, RIGHT(expr), LEFT(RIGHT(expr)));
    switch (CONSTANT_TRUTH_VALUE(LEFT(expr))) {
    case 0:
        switch (CONSTANT_TRUTH_VALUE(RIGHT(expr))) {
        case 0: expr = REPLACE_WITH_INT_CONSTANT(0, expr); break;
        case 1: expr = REPLACE_WITH_INT_CONSTANT(1, expr); break;
        }
        break;
    case 2:
        if (CONSTANT_TRUTH_VALUE(RIGHT(expr)) == 1) {
            if (IS_SIDE_EFFECT_FREE(LEFT(expr)))
                expr = REPLACE_WITH_INT_CONSTANT(1, expr);
            else {
                EXPR_W(expr, EXPR_OP) = EOP_COMMA;
                u16 one = REPLACE_WITH_INT_CONSTANT(1, RIGHT(expr));
                RIGHT(expr) = one;
            }
        }
        break;
    }
    return expr;
}

/* c ? a : b.  A constant condition keeps only the chosen arm; equal arms make it (c, a);
   discarded, both arms become void.  Any error makes the whole an error node */
u16 SIMPLIFY_CONDITIONAL(u16 expr, u16 mode)
{
    u16 want = mode == 0 ? 0 : 4, old;
    u16 operand = SIMPLIFY_NODE(LEFT(expr), 4, 1);
    LEFT(expr) = operand;
    u8 invalid = OP(LEFT(expr)) == 0;
    u16 arms = RIGHT(expr);
    switch (CONSTANT_TRUTH_VALUE(LEFT(expr))) {
    case 0:
        old = expr;
        expr = SIMPLIFY_NODE(RIGHT(RIGHT(old)), want, mode);
        RIGHT(RIGHT(old)) = 0;
        FREE_EXPR_TREE(old);
        break;
    case 1:
        old = expr;
        expr = SIMPLIFY_NODE(LEFT(RIGHT(old)), want, mode);
        LEFT(RIGHT(old)) = 0;
        FREE_EXPR_TREE(old);
        break;
    case 2:
        if (invalid)
            break;
        operand = SIMPLIFY_NODE(LEFT(arms), want, mode);
        LEFT(arms) = operand;
        if (LEFT(arms))
            invalid = OP(LEFT(arms)) == 0;
        if (!invalid) {
            operand = SIMPLIFY_NODE(RIGHT(arms), want, mode);
            RIGHT(arms) = operand;
            if (RIGHT(arms))
                invalid = OP(RIGHT(arms)) == 0;
        }
        if (!invalid) {
            if (!LEFT(arms)) {
                operand = MAKE_VOID_ZERO_NODE();
                LEFT(arms) = operand;
            }
            if (!RIGHT(arms)) {
                operand = MAKE_VOID_ZERO_NODE();
                RIGHT(arms) = operand;
            }
            if (EXPRESSIONS_EQUAL(LEFT(arms), RIGHT(arms), 1)) {
                old = RIGHT(expr);
                RIGHT(expr) = RIGHT(old);
                RIGHT(old) = 0;
                EXPR_W(expr, EXPR_OP) = EOP_COMMA;
                FREE_EXPR_TREE(old);
                expr = SIMPLIFY_NODE(expr, want, mode);
            } else if (mode == 0) {
                operand = CONVERT_EXPR_TO_TYPE(VOID_TYPE, LEFT(arms), 0);
                LEFT(arms) = operand;
                operand = CONVERT_EXPR_TO_TYPE(VOID_TYPE, RIGHT(arms), 0);
                RIGHT(arms) = operand;
                EXPR_W(expr, EXPR_TYPE) = VOID_TYPE;
            }
        }
        break;
    }
    if (invalid)
        expr = REPORT_EXPR_ERROR_PLAIN(0, expr);
    return expr;
}
