/* constfld.c: from tc101/tcc/src/expr/CONSTFLD.C (overlay ovr127): tree simplification and
   constant folding for the C front end.  FOLD_STATEMENT_EXPR first moves x += c and x++ on
   simple variables out of a statement's expression (HOIST_SIDE_EFFECTS), then folds the tree
   (FOLD_EXPRESSION).

   Carried from bc20/port/src/expr/constfld.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): FOLD_STATEMENT_EXPR (1.01's source calling FOLD_EXPRESSION where 2.0's
   names the in-overlay FOLD_EXPRESSION_BODY); the file's other functions are not translated
   yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   LOG2_POWER_OF_TWO, REPORT_CONSTANT_TOO_LARGE (the source the same); FOLD_ADDRESS_OFFSET,
   HOIST_SIDE_EFFECTS (the same but for names and constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   NARROW_FAR_POINTER (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "overflow.h"
#include "longops.h"
#include "fields.h"
#include "token.h"

#define KIND(n) EXPR_W((n), EXPR_KIND)

/* simplifies the expression of an expression statement (its value unused): side effects
   moved out, then the tree folded */
u16 FOLD_STATEMENT_EXPR(u16 node)
{
    if (!node || KIND(node) == 0)
        return node;
    u16 mark = scratch_mark();
    farptr slot = scratch_alloc(2);
    W(slot) = node;
    HOIST_SIDE_EFFECTS(slot, slot, node, 3);
    node = W(slot);
    scratch_release(mark);
    return FOLD_EXPRESSION(node);
}


#define OP(n) EXPR_W((n), EXPR_OP)
#define LEFT(n) EXPR_W((n), EXPR_LEFT)
#define RIGHT(n) EXPR_W((n), EXPR_RIGHT)
#define VALUE(n) EXPR_L((n), EXPR_VALUE)
static u16 new_node(u16 op, u16 type, u16 left, u16 right)
{
    return (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(op), A16(type), A16(left), A16(right));
}

static void copy_node(u16 to, u16 from)
{
    for (int i = 0; i < 20; i++)
        EXPR_B(to, i) = EXPR_B(from, i);
}

/* HOIST_SIDE_EFFECTS on an operand: child is its own slot, as the original's local */
static u16 hoist_operand(farptr root, u16 operand, u16 flags, int own_root)
{
    u16 mark = scratch_mark();
    farptr child = scratch_alloc(2);
    W(child) = operand;
    HOIST_SIDE_EFFECTS(own_root ? child : root, child, operand, flags);
    u16 result = W(child);
    scratch_release(mark);
    return result;
}

/* in the statement tree *root, x += c, x -= c, x++ and x-- on a simple variable (leaf
   operator up to 7) below the root are replaced by a copy of x (*output) and the update
   goes next to the root: x += c before it ((x += c), root), x++ after it (sequence 41 with
   the update on its right, through POST_TO_ASSIGN_OP).  flags 1 allows moving updates
   before, 2 after.  ?:, &&, || and calls, whose operands may not all be evaluated, are not
   entered; for a comma only the right side keeps "after", and the left side is a
   statement of its own */
void HOIST_SIDE_EFFECTS(farptr root, farptr output, u16 node, u16 flags)
{
    u16 child = (u16)EXPR_I(node, EXPR_LEFT), temporary;
    switch (EXPR_I(node, EXPR_OP)) {
    case EOP_ADD_ASSIGN: case EOP_SUB_ASSIGN:
        if (W(root) == node || !(flags & 1) || EXPR_I(child, EXPR_OP) > 7)
            goto descend;
        temporary = new_node((u16)EXPR_I(node, EXPR_OP), (u16)EXPR_I(node, EXPR_TYPE), child, (u16)EXPR_I(node, EXPR_RIGHT));
        W(output) = POOL_ALLOC(EXPR_POOL_SEG_P, 20);
        copy_node(W(output), child);
        W(root) = new_node(42, (u16)EXPR_I(W(root), EXPR_TYPE), temporary, W(root));
        break;
    case EOP_POSTINC: case EOP_POSTDEC:
        if (W(root) == node || !(flags & 2) || EXPR_I(child, EXPR_OP) > 7)
            goto descend;
        temporary = new_node((u16)(i16)POST_TO_ASSIGN_OP_AT(EXPR_I(node, EXPR_OP)), (u16)EXPR_I(node, EXPR_TYPE), child,
                             (u16)EXPR_I(node, EXPR_RIGHT));
        W(output) = POOL_ALLOC(EXPR_POOL_SEG_P, 20);
        copy_node(W(output), child);
        W(root) = new_node(41, (u16)EXPR_I(W(root), EXPR_TYPE), W(root), temporary);
        break;
    case 51:
        child = hoist_operand(root, (u16)EXPR_I(node, EXPR_LEFT), flags, 0);
        EXPR_I(node, EXPR_LEFT) = (i16)child;
        break;
    case EOP_COMMA:
        if (flags & 2) {
            child = hoist_operand(root, (u16)EXPR_I(node, EXPR_RIGHT), 2, 0);
            EXPR_I(node, EXPR_RIGHT) = (i16)child;
        }
        child = hoist_operand(root, (u16)EXPR_I(node, EXPR_LEFT), 3, 1);
        EXPR_I(node, EXPR_LEFT) = (i16)child;
        break;
    case 1: case EOP_CONST: case 3: case 4: case 5: case 6: case 7:
    case EOP_QUESTION: case EOP_ANDAND: case EOP_OROR: case 54:
        break;
    default:
    descend:
        if (EXPR_I(node, EXPR_RIGHT)) {
            child = hoist_operand(root, (u16)EXPR_I(node, EXPR_RIGHT), flags, 0);
            EXPR_I(node, EXPR_RIGHT) = (i16)child;
        }
        if (EXPR_I(node, EXPR_LEFT)) {
            child = hoist_operand(root, (u16)EXPR_I(node, EXPR_LEFT), flags, 0);
            EXPR_I(node, EXPR_LEFT) = (i16)child;
        }
        break;
    }
}

/* target is &variable (leaf operator 1 or 5) and expr an index added to it: the constant
   parts of (i + c) * k and (i + c) << n go into the variable's offset (c * k), leaving
   i * k; through + recursively */
void FOLD_ADDRESS_OFFSET(u16 target, u16 expr)
{
    if (OP(target) != EOP_ADDR)
        return;
    if (OP(LEFT(target)) != 1 && OP(LEFT(target)) != 5)
        return;
    i32 multiplier;
    switch (OP(expr)) {
    case EOP_ADD:
        FOLD_ADDRESS_OFFSET(target, LEFT(expr));
        FOLD_ADDRESS_OFFSET(target, RIGHT(expr));
        return;
    case EOP_MUL:
        if (OP(RIGHT(expr)) != EOP_CONST)
            return;
        multiplier = VALUE(RIGHT(expr));
        break;
    case EOP_SHL:
        if (OP(RIGHT(expr)) != EOP_CONST)
            return;
        multiplier = (i16)shl16(1, EXPR_B(RIGHT(expr), EXPR_VALUE));
        break;
    default:
        return;
    }
    u16 product = LEFT(expr);
    if (OP(product) != EOP_ADD || OP(RIGHT(product)) != EOP_CONST)
        return;
    RIGHT(LEFT(target)) = RIGHT(LEFT(target)) + (u16)((u32)multiplier * (u32)VALUE(RIGHT(product)));
    LEFT(expr) = LEFT(product);
}


/* "numeric constant too large", for an overflow while folding */
void REPORT_CONSTANT_TOO_LARGE(void)
{
    REPORT_ERROR(MSG_NUMERIC_CONSTANT_TOO);
}

/* n when value is 2 to the n, else -1 (also for 0) */
i16 LOG2_POWER_OF_TWO(u32 value)
{
    if (!value)
        return -1;
    i16 bit = 0;
    while (!(value & 1)) {
        value >>= 1;
        ++bit;
    }
    value >>= 1;
    if (value)
        return -1;
    return bit;
}

#define TYPE_OF(n) EXPR_W((n), EXPR_TYPE)

/* when every value the far pointer expression can have lies in one known segment
   (FAR_POINTER_NARROW_MASK gives its near pointer mode), the tree retyped to a near
   pointer of that mode and folded again; not when DATA and BSS are in different groups */
u16 NARROW_FAR_POINTER(u16 node)
{
    if (DATA_BSS_GROUPS_DIFFER)
        return node;
    i16 mask = FAR_POINTER_NARROW_MASK(node);
    if (mask) {
        u16 near_type = NEW_POINTER_TYPE(TYPE_W(TYPE_OF(node), TYPE_C_TARGET), 13, 0, 0, mask);
        RETYPE_POINTER_TREE(node, near_type);
        node = FOLD_EXPRESSION(node);
    }
    return node;
}
