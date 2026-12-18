/* cppexpck.c: from tc101/tcc/src/cpp/CPPEXPCK.C (overlay ovr074): C++ checks of expression
   analysis, called by the C checks in expr/ when a class, reference or pointer to member is
   involved.  - CHECK_CPP_ASSIGNMENT, CHECK_CPP_INITIALIZATION (operator 47h, T x = y) and
   CHECK_CPP_RETURN_VALUE convert the right side to the target type: derived to base,
   conversion functions, constructors, reference binding (to the object itself or to a
   temporary), and run temporaries' destructors after a return value is computed.  -
   ANALYZE_MEMBER_SELECT resolves the member name of a '.' node in the object's class and its
   bases, with access checks; ANALYZE_DOT_STAR handles .* with a pointer to member.  -
   COMPARE_MEMBER_POINTERS compares pointers to members field by field.  -
   ANALYZE_NEW_EXPRESSION and ANALYZE_DELETE_EXPRESSION expand new and delete into calls of
   operator new/delete, constructors, destructors and the run-time vector helpers.  Expression
   operators met here: 1 symbol, 36h call, 47h initialization, 48h pointer-to-member constant,
   4Ah member node.  Token codes used to build nodes: 5 initialization, 0Bh '=', 17h '-', 18h
   '*', 1Dh '&', 23h '&&', 24h '==', 2Ah '!', 2Fh '.'; MAKE_CONDITIONAL_NODE(6Bh, c, a, b) is c
   ? a : b.  A pointer to data member is the member offset plus 1 (0 is the null pointer); a
   pointer to member function is the struct MEMBER_PTR_CLASS_TYPE (delta, vindex, offset, pad).
   A node handed to ELIDE_COPY_ASSIGN, TRY_BINARY_OPERATOR_CALL or SAVE_EXPR_IN_TEMP by address
   lives in the scratch area in the original's frame layout.

   Carried from bc20/port/src/cpp/cppexpck.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): IS_NULL_MEMBER_PTR (the source the same but for names and constants);
   the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BUILD_ALLOC_CALL, COMPARE_MEMBER_POINTERS (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"

#define E(n, o) EXPR_W((n), (o))

/* 1 for a member pointer constant (op 48h) with all parts 0 */
u8 IS_NULL_MEMBER_PTR(u16 node)
{
    if (E(node, EXPR_OP) == 0x48)
        return E(node, EXPR_LEFT) == 0 && E(node, EXPR_RIGHT) == 0 && E(node, EXPR_SCOPE_CLASS) == 0;
    return 0;
}


/* left.field == right.field, on copies of the two trees when copy is set */
static u16 compare_field(u16 left, u16 right, u16 field, u8 copy)
{
    if (copy)
        left = COPY_EXPR_TREE(left);
    u16 a = MAKE_BINARY_NODE(0x2F, left, MAKE_FIELD_REF_NODE(field));
    if (copy)
        right = COPY_EXPR_TREE(right);
    u16 b = MAKE_BINARY_NODE(0x2F, right, MAKE_FIELD_REF_NODE(field));
    return MAKE_BINARY_NODE(0x24, a, b);
}

/* == or != between pointers to members (other operators are an error).  Against a null
   constant it becomes a test of the value (negated with ! for ==).  Otherwise both sides
   are saved in temporaries and all four fields of the struct are compared and joined,
   negated for != */
u16 COMPARE_MEMBER_POINTERS(u16 node)
{
    if (E(node, EXPR_OP) != EOP_EQ && E(node, EXPR_OP) != EOP_NE)
        return REPORT_EXPR_ERROR_PLAIN(MSG_OPERANDS_ARE_DIFFERING, node);
    if (IS_NULL_MEMBER_PTR(E(node, EXPR_LEFT)))
        node = SWAP_OPERANDS(node);
    if (IS_NULL_MEMBER_PTR(E(node, EXPR_RIGHT))) {
        u16 result = CONVERT_CLASS_TO_SCALAR(E(node, EXPR_LEFT));
        if (E(node, EXPR_OP) == EOP_EQ)
            result = ANALYZE_EXPRESSION(MAKE_UNARY_NODE(0x2A, result), 0, 0);
        FREE_EXPR_NODE(E(node, EXPR_RIGHT));
        FREE_EXPR_NODE(node);
        return result;
    }
    /* the original frame from BP-8: side, right at 2, left at 4, result at 6 */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(8);
    farptr side = v, right = fp_add(v, 2), left = fp_add(v, 4), saved = fp_add(v, 6);
    W(left) = E(node, EXPR_LEFT);
    E(W(left), EXPR_TYPE) = MEMBER_PTR_CLASS_TYPE;
    SAVE_EXPR_IN_TEMP(left, side);
    W(right) = E(node, EXPR_RIGHT);
    E(W(right), EXPR_TYPE) = MEMBER_PTR_CLASS_TYPE;
    SAVE_EXPR_IN_TEMP(right, saved);
    u16 sides = JOIN_COMMA_EXPR(W(side), W(saved));
    u16 l = W(left), r = W(right);
    scratch_release(mark);
    u16 result = compare_field(l, r, MEMBER_PTR_PAD_MEMBER, 1);
    u16 part = compare_field(l, r, MEMBER_PTR_OFFSET_MEMBER, 1);
    result = MAKE_BINARY_NODE(0x23, part, result);
    part = compare_field(l, r, MEMBER_PTR_VINDEX_MEMBER, 1);
    result = MAKE_BINARY_NODE(0x23, part, result);
    part = compare_field(l, r, MEMBER_PTR_DELTA_MEMBER, 0);
    result = MAKE_BINARY_NODE(0x23, part, result);
    if (E(node, EXPR_OP) == EOP_NE)
        result = MAKE_UNARY_NODE(0x2A, result);
    result = JOIN_COMMA_EXPR(sides, result);
    FREE_EXPR_NODE(node);
    return ANALYZE_EXPRESSION(result, 0, 0);
}

/* (type)operator new(size * sizeof element, placement args) where symbol is the operator
   new to call (0: the global one) and object the placement argument list.  When neither
   force nor placement arguments are given the result is (type)0 instead: the allocation is
   then left to the constructor, which allocates when this is 0.  A member operator new is
   called qualified by its class */
u16 BUILD_ALLOC_CALL(u16 symbol, u16 object, u16 type, u16 size, u8 force)
{
    u16 result;
    if (force || object) {
        u16 copy = COPY_EXPR_TREE(size);                                /* pascal: left to right */
        u16 base = MAKE_BINARY_NODE(0x18, copy, MAKE_INT_CONSTANT(SIZE_T_TYPE, TYPE_SIZE(TYPE_W(type, TYPE_TARGET))));
        if (!symbol)
            symbol = NEW_OPERATOR_SYMBOL;
        u16 callee = MAKE_SYMBOL_NODE(symbol);
        result = MAKE_BINARY_NODE(1, callee, MAKE_LIST_NODE(base, object));
        if (SYM_B(symbol, SYM_FLAGS) & 0x10)
            E(E(result, EXPR_LEFT), EXPR_SCOPE_CLASS) = SYM_W(SYM_W(symbol, SYM_OWNER_CLASS), SYM_TYPE);
    } else
        result = MAKE_INT_CONSTANT(INT_TYPE, 0);
    return MAKE_CAST_NODE(type, result);
}
