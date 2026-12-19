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
   BUILD_ALLOC_CALL, COMPARE_MEMBER_POINTERS (the same but for names and constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ANALYZE_DELETE_EXPRESSION, ANALYZE_DOT_STAR, CHECK_CPP_ASSIGNMENT,
   RESOLVE_CONVERSION_MEMBER (the same but for names and constants).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   FIND_DELETE_OPERATOR (1.01's differences in the comment above each). */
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

#define KIND(type) TYPE_W((type), TYPE_KIND)

#define KIND_FLAGS(type) EXPR_FLAGS_AT(KIND(type))

/* finishes delete: EXPR_RIGHT the pointer, EXPR_LEFT the count.  A class with a destructor
   is destroyed by BUILD_DESTRUCTOR_CALL with flags 3 (destroy and free), or flags 2
   followed by the global operator delete when ::delete is used on a class that has its own
   operator delete.  A virtual destructor is called through a temporary pointer and only if
   it is not 0.  Other types call operator delete directly (the class's own one only for a
   single object), adding count * size when it takes a size parameter */
u16 ANALYZE_DELETE_EXPRESSION(u16 node)
{
    u16 result;
    /* the original frame from BP-10h: list at 2, expr at 0Eh */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x10);
    farptr list = fp_add(v, 2), expr = fp_add(v, 0x0E);
    W(expr) = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(E(node, EXPR_RIGHT), 0, 0));
    if (!(KIND_FLAGS(E(W(expr), EXPR_TYPE)) & 0x14)) {
        u16 e = W(expr);
        scratch_release(mark);
        return REPORT_EXPR_ERROR_PLAIN(MSG_INVALID_INDIRECTION, e);
    }
    u16 target = TYPE_W(E(W(expr), EXPR_TYPE), TYPE_TARGET);
    u16 symbol = FIND_DELETE_OPERATOR(target);
    u8 global = symbol && !(EXPR_B(node, EXPR_NODE_FLAGS) & 0x20);
    u16 count = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(E(node, EXPR_LEFT), 0, 0));
    u8 single = E(count, EXPR_OP) == EOP_CONST && EXPR_L(count, EXPR_VALUE) == 1;
    if (TYPE_B(target, TYPE_ATTRS) & 8) {
        u16 member = FIND_MEMBER_BY_NAME(DTOR_NAME, target);
        u8 destroy = member && SYM_W(MEMBER_W(member, MEMB_VALUE), SYM_VIRTUAL_INDEX);
        W(list) = 0;
        if (destroy || global)
            SAVE_EXPR_IN_TEMP(expr, list);
        W(expr) = ANALYZE_EXPRESSION(W(expr), 0, 0);
        u16 object = MAKE_DEREFERENCE(COPY_EXPR_TREE(W(expr)));
        result = BUILD_DESTRUCTOR_CALL(object, target, count, global ? 2 : 3);
        if (global) {
            u16 callee = MAKE_SYMBOL_NODE(DELETE_OPERATOR_SYMBOL);       /* pascal: left to right */
            u16 call = MAKE_CALL_NODE(callee, COPY_EXPR_TREE(W(expr)), 0, 0, 0, 0);
            result = JOIN_COMMA_EXPR(result, call);
        }
        if (destroy) {
            u16 test = COPY_EXPR_TREE(W(expr));                          /* pascal: left to right */
            result = MAKE_CONDITIONAL_NODE(0x6B, test, result, MAKE_CAST_NODE(VOID_TYPE, MAKE_INT_CONSTANT(INT_TYPE, 0)));
            result = JOIN_COMMA_EXPR(W(list), result);
        }
    } else {
        if (!single || global || !symbol)
            symbol = DELETE_OPERATOR_SYMBOL;
        if (FORMAL_W(TYPE_W(SYM_W(symbol, SYM_TYPE), TYPE_PARAMS), FORMAL_NEXT))
            count = MAKE_BINARY_NODE(0x18, count, MAKE_INT_CONSTANT(SIZE_T_TYPE, TYPE_SIZE(E(W(expr), EXPR_TYPE))));
        else
            count = 0;
        u16 callee = MAKE_SYMBOL_NODE(symbol);
        result = MAKE_CALL_NODE(callee, W(expr), count, 0, 0, 0);
        if (SYM_B(symbol, SYM_FLAGS) & 0x10)
            E(E(result, EXPR_LEFT), EXPR_SCOPE_CLASS) = SYM_W(SYM_W(symbol, SYM_OWNER_CLASS), SYM_TYPE);
    }
    scratch_release(mark);
    return ANALYZE_EXPRESSION(result, 0, 0);
}

/* finishes object .* member pointer.  The object must be a class whose base is the member
   pointer's class (it is converted to that class); a class on the right may be converted
   with a conversion function (mask 80h).  A pointer to data member becomes
   *(T *)((char *)&object + (int)pm - 1); a pointer to member function is left for the
   call code (LOWER_MEMBER_POINTER_CALL in CPPCALL.C) */
u16 ANALYZE_DOT_STAR(u16 node)
{
    u16 target = 0, value;
    value = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(E(node, EXPR_LEFT), 0, 0));
    E(node, EXPR_LEFT) = value;
    if (E(E(node, EXPR_LEFT), EXPR_OP) == 0)
        return REPORT_EXPR_ERROR_PLAIN(0, node);
    if (!(KIND_FLAGS(E(E(node, EXPR_LEFT), EXPR_TYPE)) & 0x40))
        node = REPORT_EXPR_ERROR_PLAIN(MSG_LEFT_SIDE_MUST, node);
    u16 right = ANALYZE_EXPRESSION(E(node, EXPR_RIGHT), 0, 0);
    right = APPLY_CONVERSION_FUNCTION(right, 0x80, 0);
    E(node, EXPR_RIGHT) = right;
    if (KIND(E(right, EXPR_TYPE)) != TK_NEAR_PTR || TYPE_B(E(right, EXPR_TYPE), TYPE_PTR_MODE) != 0x0B)
        return REPORT_EXPR_ERROR_PLAIN(MSG_RIGHT_SIDE_NOT_MEMBER, node);
    if (KIND_FLAGS(E(right, EXPR_TYPE)) & 0x14) {
        target = TYPE_W(E(right, EXPR_TYPE), TYPE_TARGET);
        if (!IS_BASE_CLASS(TYPE_W(target, TYPE_MEMBER_CLASS), E(E(node, EXPR_LEFT), EXPR_TYPE), 1))
            return REPORT_EXPR_ERROR_PLAIN(MSG_OPERANDS_DO_NOT_MATCH, node);
        if (TYPE_W(target, TYPE_MEMBER_CLASS) != E(E(node, EXPR_LEFT), EXPR_TYPE)) {
            u16 temp = MAKE_ADDRESS_OF(E(node, EXPR_LEFT));
            temp = CONVERT_EXPR_TO_TYPE(MAKE_POINTER_TYPE(TYPE_W(target, TYPE_MEMBER_CLASS), 0, 0), temp, 0);
            value = MAKE_DEREFERENCE(temp);
            E(node, EXPR_LEFT) = value;
        }
    }
    if (!((KIND_FLAGS(E(right, EXPR_TYPE)) & 0x14) && KIND(TYPE_W(E(right, EXPR_TYPE), TYPE_TARGET)) == TK_FUNCTION)) {
        u16 offset = MAKE_CAST_NODE(INT_TYPE, right);                   /* pascal: left to right */
        right = MAKE_BINARY_NODE(0x17, offset, MAKE_INT_CONSTANT(INT_TYPE, 1));
        E(node, EXPR_RIGHT) = right;
        value = MAKE_CAST_NODE(CHAR_POINTER_TYPE, MAKE_ADDRESS_OF(E(node, EXPR_LEFT)));
        E(node, EXPR_LEFT) = value;
        E(node, EXPR_OP) = EOP_ADD;
        node = ANALYZE_EXPRESSION(MAKE_CAST_NODE(MAKE_POINTER_TYPE(target, 0, 0), node), 0, 0);
        node = MAKE_DEREFERENCE(node);
    }
    return node;
}

/* *&value converted from derived class from to base class to */
static u16 to_base(u16 value, u16 from, u16 to)
{
    u16 temporary = MAKE_ADDRESS_OF(value);
    temporary = CONVERT_DERIVED_TO_BASE(temporary, from, 0, to, 0, 0);
    return MAKE_DEREFERENCE(ANALYZE_EXPRESSION(temporary, 0, 0));
}

/* an error naming two types; pascal: the first is formatted first */
static u16 error_types(u16 message, u16 first, u16 second, u16 node)
{
    i32 a = FORMAT_TYPE(first);
    return REPORT_EXPR_ERROR(message, (farptr)a, FORMAT_TYPE(second), node);
}

static void warning_types(i16 message, u16 first, u16 second, u16 line, u16 word3)
{
    i32 a = FORMAT_TYPE(first);
    REPORT_DIAGNOSTIC_AT(message, a, FORMAT_TYPE(second), line, word3);
}

/* ELIDE_COPY_ASSIGN on *node, the node passed by address from the original's frame
   (frame bytes below BP, the parameter at offset place from the frame's start) */
static u8 elide(u16 *node, u16 frame, u16 place)
{
    u16 mark = scratch_mark();
    farptr slot = fp_add(scratch_alloc(frame), place);
    W(slot) = *node;
    u8 result = ELIDE_COPY_ASSIGN(slot);
    *node = W(slot);
    scratch_release(mark);
    return result;
}

/* finishes assignment node (EXPR_TYPE the left side's type): converts a derived class
   object on the right to the base on the left, applies a conversion function when a
   scalar is assigned from a class (mask 7), checks compatibility and warns when an enum
   gets another type.  The right side is converted to the left's type (passing the left
   side as target unless the class has a destructor or operator=), and ELIDE_COPY_ASSIGN
   may rewrite the whole node.  In an old-style constructor that assigns to this, an
   assignment to this is noted and the saved member initializations are run after it if
   this is not 0: (this = e, this ? init : 0, this) */
u16 CHECK_CPP_ASSIGNMENT(u16 node)
{
    u16 type = E(node, EXPR_TYPE);
    u16 rtype = E(E(node, EXPR_RIGHT), EXPR_TYPE);
    u16 value;
    if (IS_BASE_CLASS(type, rtype, 1) && !TYPES_COMPATIBLE(type, rtype, 1)) {
        value = to_base(E(node, EXPR_RIGHT), rtype, type);
        E(node, EXPR_RIGHT) = value;
    }
    if ((KIND_FLAGS(type) & 7) && (KIND_FLAGS(rtype) & 0x40)) {
        value = APPLY_CONVERSION_FUNCTION(E(node, EXPR_RIGHT), 7, type);
        E(node, EXPR_RIGHT) = value;
        rtype = E(E(node, EXPR_RIGHT), EXPR_TYPE);
    }
    if (!(KIND_FLAGS(type) & 0x40) && !C7_TYPE_COMPAT(type, rtype, 0))
        return error_types(MSG_CANNOT_ASSIGN, rtype, type, node);
    if (KIND(type) == TK_ENUM && !TYPES_COMPATIBLE(type, rtype, 1))
        warning_types(MSG_ASSIGNING, rtype, type, E(node, EXPR_SRC_LINE), E(node, EXPR_SRC_WORD3));
    u16 target = E(node, EXPR_LEFT);
    if ((TYPE_B(type, TYPE_ATTRS) & 8) || (TYPE_B(type, TYPE_ATTRS) & 0x10))
        target = 0;
    value = CONVERT_EXPR_TO_TYPE(type, E(node, EXPR_RIGHT), target);
    E(node, EXPR_RIGHT) = value;
    /* the original frame from BP-4 to the parameter node at BP+6 */
    if (elide(&node, 0x0C, 0x0A))
        return node;
    u16 left = E(node, EXPR_LEFT);
    if (CTOR_CHECK_THIS_ASSIGN && E(left, EXPR_OP) == 1 && E(left, EXPR_LEFT) == CTOR_THIS_SYMBOL) {
        if (!(EXPR_B(node, EXPR_NODE_FLAGS) & 0x10))
            REPORT_DIAGNOSTIC_AT(MSG_ASSIGNMENT_THIS, 0, 0, E(left, EXPR_SRC_LINE), 0);
        CTOR_THIS_ASSIGNED = 1;
        if (PACKED_INIT_EXPR) {
            u16 init = UNPACK_EXPR_TREE(PACKED_INIT_EXPR);
            if (init) {
                u16 test = BUILD_THIS_NODE(CTOR_THIS_SYMBOL);          /* pascal: left to right */
                init = MAKE_CONDITIONAL_NODE(0x6B, test, init, MAKE_INT_CONSTANT(INT_TYPE, 0));
            }
            node = JOIN_COMMA_EXPR(node, init);
            node = JOIN_COMMA_EXPR(node, MAKE_SYMBOL_NODE(CTOR_THIS_SYMBOL));
            CTOR_CHECK_THIS_ASSIGN = 0;
            node = ANALYZE_EXPRESSION(node, 0, 0);
            CTOR_CHECK_THIS_ASSIGN = 1;
        }
    }
    return node;
}

static void copy_location(u16 to, u16 from)
{
    for (int i = 0; i < 6; i += 2)
        E(to, EXPR_SRC_FILE + i) = E(from, EXPR_SRC_FILE + i);
}

/* object.operator T: the member name node (name kind 2) names a conversion function.
   Finds it with FIND_USER_CONVERSION from the class (EXPR_SCOPE_CLASS of the name node) to
   T (EXPR_RIGHT of the name node, else the left side's type) and puts a symbol node for it
   on the right of node; an error when there is none */
u16 RESOLVE_CONVERSION_MEMBER(u16 node)
{
    u16 right = E(node, EXPR_RIGHT);
    u16 type = E(right, EXPR_RIGHT) == 0 ? E(E(node, EXPR_LEFT), EXPR_TYPE) : E(right, EXPR_RIGHT);
    u16 item = FIND_USER_CONVERSION(E(right, EXPR_SCOPE_CLASS), type, 1, E(right, EXPR_SRC_LINE), E(right, EXPR_SRC_WORD3));
    if (!item || SYM_W(item, SYM_FUNC_KIND) != 2) {
        u16 pointer = CREATE_TYPE(TK_FUNCTION);
        TYPE_W(pointer, TYPE_TARGET) = E(right, EXPR_SCOPE_CLASS);
        farptr name = FORMAT_MEMBER_NAME(E(right, EXPR_LEFT), E(right, EXPR_NAME_KIND), pointer, type);   /* pascal: left to right */
        return REPORT_EXPR_ERROR(MSG_NOT_MEMBER, name, CLASS_NAME_OF_TYPE(type), node);
    }
    u16 result = MAKE_SYMBOL_NODE(item);
    copy_location(result, right);
    E(result, EXPR_TYPE) = SYM_W(item, SYM_TYPE);
    E(result, EXPR_SCOPE_CLASS) = E(right, EXPR_RIGHT);
    EXPR_B(result, EXPR_NODE_FLAGS) |= 1;
    FREE_EXPR_NODE(right);
    E(node, EXPR_RIGHT) = result;
    return node;
}

/* ---- stage 10c part 6 ---- */

/* the class's own operator delete, preferring the overload with a second (size)
   parameter; 0 for a non-class or a class without one */
u16 FIND_DELETE_OPERATOR(u16 type)
{
    if (!(EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & 0x40))
        return 0;
    u16 member = FIND_MEMBER_REPORT(OPERATOR_DELETE_NAME, type);
    if (!member)
        return 0;
    u16 symbol = MEMBER_W(member, MEMB_VALUE);
    if (SYM_W(symbol, SYM_NEXT_OVERLOAD) && FORMAL_W(TYPE_W(SYM_W(symbol, SYM_TYPE), TYPE_PARAMS), FORMAL_NEXT) == 0)
        symbol = SYM_W(symbol, SYM_NEXT_OVERLOAD);
    return symbol;
}
