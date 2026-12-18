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
   translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   FOLD_CONSTANT_OPERANDS, POWER_OF_TWO_SHIFT, WRAP_IN_UNARY_NODE (the source the same);
   CONSTANT_TRUTH_VALUE, SIMPLIFY_ADD, SIMPLIFY_COMPARISON, SIMPLIFY_MODULO, SIMPLIFY_NOT,
   SIMPLIFY_SUBTRACT (the same but for names and constants).

   1.01: the 10-byte real constants are at TCC's DS:0956 (bc20/port named BCC's 09AD).
   POWER_OF_TWO_SHIFT is a stand-in here: its recording lists the flag byte it stores among
   the bytes it read (TCC.EXE's stack garbage), so power_of_two marks it UNSET_BYTES. */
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

#define TYPE_OF(n) EXPR_W((n), EXPR_TYPE)
#define FLAGS(t) EXPR_FLAGS_AT(TYPE_W((t), TYPE_KIND))
#define FLAGS_OF(n) FLAGS(TYPE_OF(n))
#define REAL_ZERO_P DSPTR(0x0956)       /* the 10-byte reals 0.0, 1.0, -1.0 (../tcc/symbols.tsv: TCC's DS:0956; BCC's 09AD) */

/* the truth value when known now: 0 a zero constant, 1 a nonzero one or the address of a
   symbol, 2 unknown */
u16 CONSTANT_TRUTH_VALUE(u16 expr)
{
    if (expr) {
        if (OP(expr) == EOP_CONST)
            return VALUE(expr) != 0;
        if (OP(expr) == 3) {
            u16 mark = scratch_mark();
            farptr value = scratch_alloc(10);
            RTL_MEMMOVE(value, MK_FP(EXPR_POOL_SEG, expr + EXPR_LEFT), 10);
            i16 compare = RTL_LDOUBLE_COMPARE(value, REAL_ZERO_P);
            scratch_release(mark);
            return compare != 0;
        }
        if (OP(expr) == EOP_ADDR && OP(LEFT(expr)) == 1)
            return 1;
    }
    return 2;
}

/* !constant becomes 0 or 1; !(a op b) for a comparison the opposite comparison
   (COMPARE_NEGATION_TABLE), and !(x != 0) for x smaller than long !x */
u16 SIMPLIFY_NOT(u16 expr)
{
    u16 child = LEFT(expr);
    switch (CONSTANT_TRUTH_VALUE(child)) {
    case 0: return REPLACE_WITH_INT_CONSTANT(1, expr);
    case 1: return REPLACE_WITH_INT_CONSTANT(0, expr);
    }
    i16 kind = (i16)OP(child);
    if (kind >= 0x1D && kind <= 0x22) {
        if (kind == 0x1E && (i16)TYPE_W(TYPE_OF(LEFT(child)), TYPE_KIND) < TK_LONG &&
            OP(RIGHT(child)) == EOP_CONST && VALUE(RIGHT(child)) == 0) {
            LEFT(expr) = LEFT(child);
            FREE_EXPR_NODE(RIGHT(child));
            FREE_EXPR_NODE(child);
        } else {
            FREE_EXPR_NODE(expr);
            EXPR_W(child, EXPR_OP) = COMPARE_NEGATION_TABLE_AT(OP(child));
            expr = child;
        }
    }
    return expr;
}

/* POWER_OF_TWO_SHIFT with its outputs in the scratch area */
static u8 power_of_two(i32 value, i16 *shift)
{
    u16 mark = scratch_mark();
    farptr out = scratch_alloc(4);
    UNSET_BYTES(out, 1);    /* the stand-in's recording lists the flag byte it stores among those it read */
    POWER_OF_TWO_SHIFT(value, out, fp_add(out, 2));
    u8 single = B(out);
    *shift = (i16)W(fp_add(out, 2));
    scratch_release(mark);
    return single;
}

/* remainder by a constant: zero an error; constants fold; x % 1 is 0; unsigned x % 2^n
   becomes x & (2^n - 1) */
u16 SIMPLIFY_MODULO(u16 expr)
{
    u16 right = RIGHT(expr);
    if (!IS_CONST(right))
        return expr;
    if (CONSTANT_TRUTH_VALUE(right) == 0)
        expr = REPORT_EXPR_ERROR_PLAIN(MSG_DIVISION_ZERO, expr);
    else if (IS_CONST(LEFT(expr)))
        expr = FOLD_CONSTANT_OPERANDS(expr, FOLD_MOD_UNSIGNED_FN, FOLD_MOD_SIGNED_FN, NO_REAL_FOLD_FN);
    else if (OP(RIGHT(expr)) == EOP_CONST) {
        if (VALUE(right) == 1)
            expr = REPLACE_WITH_TYPED_CONSTANT(0, expr);
        else if (FLAGS_OF(expr) & 0x20) {
            i16 shift;
            if (power_of_two(VALUE(right), &shift)) {
                EXPR_W(expr, EXPR_OP) = EOP_AND;
                VALUE(right) = (i32)((u32)VALUE(right) - 1);
            }
        }
    }
    return expr;
}

/* an operand of the form x + c or c - x with an integer constant of the result's size */
static u8 offset_form(u16 operand, u16 size)
{
    u16 constant;
    if (OP(operand) == EOP_ADD)
        constant = RIGHT(operand);
    else if (OP(operand) == EOP_SUB)
        constant = LEFT(operand);
    else
        return 0;
    return IS_CONST(constant) && (FLAGS_OF(constant) & 1) && (u16)TYPE_SIZE(TYPE_OF(constant)) == size;
}

/* constants moved right; two constants fold; x + 0 is x; &v + c moves c into v's offset.
   Constants of x + c and c - x operands are gathered: (x + c1) + c2 = x + (c1 + c2),
   (x + c) + y = (x + y) + c, (x + c1) + (y + c2) = (x + y) + (c1 + c2) */
u16 SIMPLIFY_ADD(u16 expr)
{
    if (IS_CONST(LEFT(expr)))
        expr = SWAP_OPERANDS(expr);
    u16 left = LEFT(expr), right = RIGHT(expr);
    u16 type = TYPE_OF(expr);
    u16 size = (u16)TYPE_SIZE(type);
    u8 left_offset = 0, right_offset = 0;
    if (FLAGS(type) & 1) {
        left_offset = offset_form(left, size);
        right_offset = offset_form(right, size);
    }
    if (BOTH_SAME_KIND_CONSTANT(left, right)) {
        FREE_EXPR_NODE(expr);
        return APPLY_CONSTANT_OP(left, right, type, FOLD_ADD_UNSIGNED_FN, FOLD_ADD_SIGNED_FN, REAL_ADD_FN);
    }
    if (IS_CONST(right)) {
        if (CONSTANT_TRUTH_VALUE(right) == 0)
            return REPLACE_WITH_LEFT(expr);
        if (left_offset) {
            if (OP(left) == EOP_ADD) {
                if (BOTH_SAME_KIND_CONSTANT(RIGHT(left), right)) {
                    u16 sum = APPLY_CONSTANT_OP(RIGHT(left), right, type, FOLD_ADD_UNSIGNED_FN, FOLD_ADD_SIGNED_FN, REAL_ADD_FN);
                    RIGHT(left) = sum;
                    FREE_EXPR_NODE(expr);
                    expr = left;
                }
            } else if (BOTH_SAME_KIND_CONSTANT(LEFT(left), right)) {
                u16 sum = APPLY_CONSTANT_OP(LEFT(left), right, type, FOLD_ADD_UNSIGNED_FN, FOLD_ADD_SIGNED_FN, REAL_ADD_FN);
                LEFT(left) = sum;
                FREE_EXPR_NODE(expr);
                expr = left;
            }
        } else if (OP(left) == EOP_ADDR && OP(LEFT(left)) == 1) {
            RIGHT(LEFT(left)) += LEFT(right);
            FREE_EXPR_NODE(expr);
            FREE_EXPR_NODE(right);
            expr = left;
        }
    } else if (left_offset != right_offset) {
        if (right_offset)
            expr = SWAP_OPERANDS(expr);
        u16 temp = RIGHT(expr);
        if (OP(LEFT(expr)) == EOP_ADD) {
            RIGHT(expr) = RIGHT(LEFT(expr));
            RIGHT(LEFT(expr)) = temp;
        } else {
            RIGHT(expr) = LEFT(LEFT(expr));
            LEFT(LEFT(expr)) = temp;
        }
    } else if (left_offset && right_offset) {
        u16 first = OP(left) == EOP_SUB ? LEFT(left) : RIGHT(left);
        u16 second = OP(right) == EOP_SUB ? LEFT(right) : RIGHT(right);
        if (BOTH_SAME_KIND_CONSTANT(first, second)) {
            u16 temp = APPLY_CONSTANT_OP(first, second, PICK_WIDER_TYPE(TYPE_OF(first), TYPE_OF(second)),
                                         FOLD_ADD_UNSIGNED_FN, FOLD_ADD_SIGNED_FN, REAL_ADD_FN);
            if (OP(left) == EOP_SUB && OP(right) == EOP_SUB) {
                LEFT(right) = RIGHT(left);
                EXPR_W(right, EXPR_OP) = EOP_ADD;
                FREE_EXPR_NODE(LEFT(expr));
                LEFT(expr) = temp;
                EXPR_W(expr, EXPR_OP) = EOP_SUB;
            } else {
                if (OP(left) == EOP_ADD) {
                    RIGHT(left) = OP(right) == EOP_ADD ? LEFT(right) : RIGHT(right);
                    EXPR_W(left, EXPR_OP) = OP(right);
                } else
                    LEFT(left) = LEFT(right);
                FREE_EXPR_NODE(right);
                RIGHT(expr) = temp;
            }
        }
    }
    return expr;
}

/* x - c becomes x + (-c) for SIMPLIFY_ADD; constants of x + c and c - x operands are
   pulled out as there; c - (x + c2) folds to (c - c2) - x; 0 - x becomes -x */
u16 SIMPLIFY_SUBTRACT(u16 expr)
{
    u16 left = LEFT(expr), right = RIGHT(expr), temp;
    u8 left_const = IS_CONST(left), right_const = IS_CONST(right);
    u16 size = (u16)TYPE_SIZE(TYPE_OF(expr));
    u8 left_offset = 0, right_offset = 0;
    if ((FLAGS_OF(expr) & 1) && (FLAGS_OF(left) & 1) && (FLAGS_OF(right) & 1)) {
        left_offset = offset_form(left, size);
        right_offset = offset_form(right, size);
    }
    if ((right_offset && !left_const) || (left_offset && !right_const)) {
        if (right_offset) {
            if (OP(right) == EOP_SUB) {
                temp = LEFT(right);
                LEFT(right) = left;
                EXPR_W(right, EXPR_OP) = EOP_ADD;
            } else {
                temp = RIGHT(right);
                RIGHT(right) = left;
                EXPR_W(right, EXPR_OP) = EOP_SUB;
                u16 swapped = SWAP_OPERANDS(right);
                RIGHT(expr) = swapped;
            }
            u16 simplified = SIMPLIFY_NODE(RIGHT(expr), 0, 1);
            RIGHT(expr) = simplified;
            LEFT(expr) = temp;
            expr = SWAP_OPERANDS(expr);
            right_const = 1;
            right_offset = 0;
            NEGATE_CONSTANT(temp);
            EXPR_W(expr, EXPR_OP) = EOP_ADD;
        } else {
            if (OP(left) == EOP_SUB) {
                temp = LEFT(left);
                LEFT(left) = right;
                EXPR_W(left, EXPR_OP) = EOP_ADD;
                RIGHT(expr) = temp;
                expr = SWAP_OPERANDS(expr);
            } else {
                temp = RIGHT(left);
                RIGHT(left) = right;
                EXPR_W(left, EXPR_OP) = EOP_SUB;
                RIGHT(expr) = temp;
                EXPR_W(expr, EXPR_OP) = EOP_ADD;
                right_const = 1;
            }
            left_offset = 0;
        }
    } else if (right_const) {
        NEGATE_CONSTANT(right);
        EXPR_W(expr, EXPR_OP) = EOP_ADD;
    }
    if (right_const && OP(expr) == EOP_ADD)
        expr = SIMPLIFY_ADD(expr);
    else if (left_const) {
        if (right_offset) {
            u16 right_part;
            if (OP(right) == EOP_ADD) {
                right_part = RIGHT(right);
                RIGHT(expr) = LEFT(right);
            } else {
                right_part = LEFT(right);
                RIGHT(expr) = RIGHT(right);
                EXPR_W(expr, EXPR_OP) = EOP_ADD;
            }
            u16 difference = APPLY_CONSTANT_OP(left, right_part, PICK_WIDER_TYPE(TYPE_OF(left), TYPE_OF(right_part)),
                                               FOLD_SUB_UNSIGNED_FN, FOLD_SUB_SIGNED_FN, REAL_SUB_FN);
            LEFT(expr) = difference;
            FREE_EXPR_NODE(right);
            if (OP(expr) == EOP_ADD)
                expr = SWAP_OPERANDS(expr);
        } else if (CONSTANT_TRUTH_VALUE(left) == 0) {
            FREE_EXPR_NODE(left);
            FREE_EXPR_NODE(expr);
            expr = WRAP_IN_UNARY_NODE(0x2E, right);
        }
    } else if (left_offset && right_offset) {
        u16 left_part = OP(left) == EOP_SUB ? LEFT(left) : RIGHT(left);
        u16 right_part = OP(right) == EOP_SUB ? LEFT(right) : RIGHT(right);
        if (BOTH_SAME_KIND_CONSTANT(left_part, right_part)) {
            temp = APPLY_CONSTANT_OP(left_part, right_part, PICK_WIDER_TYPE(TYPE_OF(left_part), TYPE_OF(right_part)),
                                     FOLD_SUB_UNSIGNED_FN, FOLD_SUB_SIGNED_FN, REAL_SUB_FN);
            if (OP(left) == EOP_SUB) {
                if (OP(right) == EOP_ADD)
                    RIGHT(right) = RIGHT(left);
                else
                    LEFT(right) = RIGHT(left);
                FREE_EXPR_NODE(left);
                LEFT(expr) = temp;
            } else {
                EXPR_W(expr, EXPR_OP) = EOP_ADD;
                if (OP(right) == EOP_ADD) {
                    RIGHT(left) = LEFT(right);
                    EXPR_W(left, EXPR_OP) = EOP_SUB;
                } else
                    RIGHT(left) = RIGHT(right);
                NEGATE_CONSTANT(temp);
            }
            FREE_EXPR_NODE(right);
            RIGHT(expr) = temp;
        }
    }
    return expr;
}

/* equal 1 when the comparison holds for equal operands (==, <=, >=); sign the COMPARE_*
   result that makes it true (-1 for <, 1 for >, 0 for == and !=).  The constant range is
   checked, and comparisons of identical side-effect-free operands and of two constants
   fold */
u16 SIMPLIFY_COMPARISON(u16 expr, u8 equal, i16 sign)
{
    u16 left = LEFT(expr), right = RIGHT(expr);
    if (OP(left) == EOP_CONST || OP(right) == EOP_CONST)
        CHECK_COMPARE_RANGE(expr);
    if (EXPRESSIONS_EQUAL(left, right, 0))
        return REPLACE_WITH_INT_CONSTANT((i32)(i16)equal, expr);
    if (IS_CONST(left) && OP(left) == OP(right)) {
        i16 result;
        if (OP(left) == EOP_CONST) {
            if ((FLAGS_OF(left) & 0x20) || (FLAGS_OF(right) & 0x20))
                result = COMPARE_UNSIGNED_LONG((u32)VALUE(left), (u32)VALUE(right));
            else
                result = COMPARE_SIGNED_LONG(VALUE(left), VALUE(right));
        } else {
            u16 mark = scratch_mark();
            farptr left_value = scratch_alloc(10), right_value = scratch_alloc(10);
            RTL_MEMMOVE(left_value, MK_FP(EXPR_POOL_SEG, left + EXPR_LEFT), 10);
            RTL_MEMMOVE(right_value, MK_FP(EXPR_POOL_SEG, right + EXPR_LEFT), 10);
            result = RTL_LDOUBLE_COMPARE(left_value, right_value);
            scratch_release(mark);
        }
        if (sign == 0 && !equal)
            expr = REPLACE_WITH_INT_CONSTANT(result != 0, expr);
        else
            expr = REPLACE_WITH_INT_CONSTANT(result == sign || (result == 0 && equal), expr);
    }
    return expr;
}


/* *single 1 when value (> 0) is a power of two, *shift its exponent */
void POWER_OF_TWO_SHIFT(i32 value, farptr single, farptr shift)
{
    i16 count;
    for (count = 0; value > 0 && !(value & 1); count++)
        value >>= 1;
    B(single) = value == 1;
    W(shift) = (u16)count;
}

/* a new node with operator op (2Eh negation, 2Fh complement) over expr, with expr's type
   and source position */
u16 WRAP_IN_UNARY_NODE(u16 op, u16 expr)
{
    u16 node = ALLOC_EXPR_NODE();
    for (int i = 0; i < 26; i++)
        EXPR_B(node, i) = EXPR_B(expr, i);
    EXPR_W(node, EXPR_OP) = op;
    LEFT(node) = expr;
    RIGHT(node) = 0;
    return node;
}

/* when both operands are constants of the same sort, expr replaced by the folded
   constant */
u16 FOLD_CONSTANT_OPERANDS(u16 expr, farptr unsigned_op, farptr signed_op, farptr real_op)
{
    u16 left = LEFT(expr), right = RIGHT(expr);
    if (OP(left) == OP(right)) {
        u16 old = expr;
        expr = APPLY_CONSTANT_OP(left, right, TYPE_OF(expr), unsigned_op, signed_op, real_op);
        FREE_EXPR_NODE(old);
    }
    return expr;
}
