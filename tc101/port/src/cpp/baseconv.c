/* baseconv.c: from tc101/tcc/src/cpp/BASECONV.C (overlay ovr162): expression rewrites the
   C++ front end needs for references, class hierarchies and temporaries.  Base class
   conversion adds up subobject offsets; each virtual base on the path adds a read of the
   virtual base pointer to a chain, built inside out by BUILD_BASE_ADJUST_EXPR.  Pointer
   offsets are added as (char *)p + n with token-coded nodes (16h '+').

   Carried from bc20/port/src/cpp/baseconv.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BUILD_BASE_ADJUST_EXPR (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   MAKE_REFERENCE, MAKE_VBASE_POINTER_EXPR (the same but for names and constants).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it: GET_BASE_OFFSET,
   IS_OBJECT_RVALUE (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "token.h"

#define E(n, o) EXPR_W((n), (o))
#define OP_CAST 0x35

/* (char *)third + value (no addition when value is 0).  If node, a chain of virtual base
   pointer reads, is given, the result is stored in the chain's innermost empty cast and
   the chain is returned, so the new expression becomes the address the deepest read
   starts from */
u16 BUILD_BASE_ADJUST_EXPR(u16 node, i16 value, u16 third)
{
    third = MAKE_CAST_NODE(CHAR_POINTER_TYPE, third);
    if (value)
        third = MAKE_BINARY_NODE(0x16, third, MAKE_INT_CONSTANT(INT_TYPE, value));
    if (node == 0)
        return third;
    u16 original = node;
    while (E(node, EXPR_OP) != OP_CAST || E(node, EXPR_LEFT) != 0)
        node = E(node, EXPR_LEFT);
    E(node, EXPR_LEFT) = third;
    return original;
}

#define KIND(type) TYPE_W((type), TYPE_KIND)

#define KIND_FLAGS(type) EXPR_FLAGS_AT(KIND(type))

/* if node value has a (non-reference) pointer type, retypes it in place as a reference to
   the same target, keeping the pointer mode and word 9 */
u16 MAKE_REFERENCE(u16 value)
{
    if ((KIND_FLAGS(E(value, EXPR_TYPE)) & 0x14) && !(TYPE_B(E(value, EXPR_TYPE), TYPE_ATTRS) & 0x20)) {
        u16 type = E(value, EXPR_TYPE);
        u16 reference = MAKE_POINTER_TYPE(TYPE_W(type, TYPE_TARGET), KIND(type), 1);
        E(value, EXPR_TYPE) = reference;
        TYPE_B(E(value, EXPR_TYPE), TYPE_PTR_MODE) = TYPE_B(type, TYPE_PTR_MODE);
        TYPE_W(E(value, EXPR_TYPE), TYPE_PARAMS) = TYPE_W(type, TYPE_PARAMS);
    }
    return value;
}

/* *(value **)<hole>: reads a virtual base pointer of class value.  The cast's operand is
   left 0; BUILD_BASE_ADJUST_EXPR fills it in */
u16 MAKE_VBASE_POINTER_EXPR(u16 value)
{
    u16 intermediate = MAKE_POINTER_TYPE(MAKE_POINTER_TYPE(value, 0, 0), 0, 0);
    return MAKE_UNARY_NODE(0x18, MAKE_CAST_NODE(intermediate, 0));
}

/* ---- stage 10c part 6 ---- */

/* the offset of base class left inside class right as a constant: 0 when left is not a
   base of right; through a virtual base, left's offset in COLLECT_VBASES(right) (0 if
   left is not one of them).  1.01: the base's type compared with left itself */
u16 GET_BASE_OFFSET(u16 left, u16 right)
{
    /* the original frame from BP-8: state at 3, second at 4, first at 6 */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(8);
    farptr state = fp_add(v, 3), second = fp_add(v, 4), first = fp_add(v, 6);
    W(first) = 0;
    W(second) = 0;
    B(state) = 0;
    ACCUMULATE_BASE_OFFSET(left, right, first, second, state);
    u8 found = B(state);
    u16 offset = W(first), chain = W(second);
    scratch_release(mark);
    if (!found)
        return 0;
    if (chain == 0)
        return offset;
    FREE_EXPR_TREE(chain);
    u16 cursor = COLLECT_VBASES(right), result = 0;
    while (cursor) {
        if (BASE_W(cursor, BASE_TYPE) == left)
            result = BASE_W(cursor, BASE_OFFSET);
        u16 entry = cursor;
        cursor = BASE_W(cursor, BASE_NEXT);
        FREE_PARAM_ITEM(entry);
    }
    return result;
}

#define ENF_POSTFIX_101 2

/* whether node yields an object in C++ although not a plain lvalue: an assignment or
   compound assignment, a prefix ++ or --, a comma whose right side is such an object, or
   a ?: whose two arms both are */
u8 IS_OBJECT_RVALUE(u16 node)
{
    switch (EXPR_W(node, EXPR_OP)) {
    case EOP_INC:
    case EOP_DEC:
        return !(EXPR_B(node, EXPR_NODE_FLAGS) & ENF_POSTFIX_101);
    case EOP_COMMA:
        return IS_LVALUE(EXPR_W(node, EXPR_RIGHT)) || IS_OBJECT_RVALUE(EXPR_W(node, EXPR_RIGHT));
    case EOP_QUESTION: {
        u16 child = EXPR_W(node, EXPR_RIGHT);
        return (IS_LVALUE(EXPR_W(child, EXPR_LEFT)) || IS_OBJECT_RVALUE(EXPR_W(child, EXPR_LEFT)))
               && (IS_LVALUE(EXPR_W(child, EXPR_RIGHT)) || IS_OBJECT_RVALUE(EXPR_W(child, EXPR_RIGHT)));
    }
    case EOP_ASSIGN: case EOP_ADD_ASSIGN: case EOP_SUB_ASSIGN: case EOP_MUL_ASSIGN:
    case EOP_DIV_ASSIGN: case EOP_MOD_ASSIGN: case EOP_SHL_ASSIGN: case EOP_SHR_ASSIGN:
    case EOP_AND_ASSIGN: case EOP_OR_ASSIGN: case EOP_XOR_ASSIGN:
        return 1;
    default:
        return 0;
    }
}
