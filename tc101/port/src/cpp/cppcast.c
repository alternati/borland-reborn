/* cppcast.c: from tc101/tcc/src/cpp/CPPCAST.C (overlay ovr073): C++ hooks of expression analysis.  EXPRDISP.C
   calls these in C++ mode for symbol references, temporary-object nodes and casts; the
   statement parser and the operator checks call the two CONVERT_CLASS_TO_* functions where
   a condition or an integer is required.  RESOLVE_SYMBOL_NODE finishes a symbol node by
   storage class (enumerators and constants become constant nodes, an overloaded function
   name is resolved against the wanted type, a member alias becomes object.member);
   CAST_EXPRESSION handles the C++ cases of (type)expr and returns 0 for an ordinary C
   cast; CONVERT_CLASS_TO_* apply a conversion function to a class value, and turn a
   pointer to member into something testable.  Storage classes seen here: 1-5 objects and
   functions, 6 a parameter, 9 a constant with a stored value, 14 a member alias, 15 an int
   enumerator.  A pointer to member is a TK_NEAR_PTR with pointer mode 0Bh.  The locals
   whose addresses are passed live in the scratch area in the original frame's layout.

   Carried from bc20/port/src/cpp/cppcast.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): CONVERT_CLASS_TO_SCALAR (the same but for names
   and constants); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ANALYZE_TEMP_OBJECT_NODE (the source the same); CONVERT_CLASS_TO_INTEGRAL,
   RESOLVE_SYMBOL_NODE (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
#include "exprop.h"

#define E(n, o) EXPR_W((n), (o))
#define KIND(t) TYPE_W((t), TYPE_KIND)
#define IS_MEMBER_POINTER(t) (KIND(t) == TK_NEAR_PTR && TYPE_B((t), TYPE_PTR_MODE) == 0x0B)

/* member.field of the saved member pointer */
static u16 part(u16 object, u16 member)
{
    u16 field = MAKE_FIELD_REF_NODE(member);
    return MAKE_BINARY_NODE(0x2F, object, field);
}

/* an expression used as a condition or operand of !, && and ||.  A class value goes
   through a conversion function (mask 7).  A pointer to member is saved in a temporary and
   replaced by delta | vindex | offset | pad of its struct, which is nonzero exactly when
   the member pointer is not null */
u16 CONVERT_CLASS_TO_SCALAR(u16 input)
{
    /* the original frame from BP-2 (offset) to the parameter at BP+6 (expression) */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(10);
    farptr offset = v, expression = fp_add(v, 8);
    W(expression) = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(input, 0, 0));
    if (CPP_MODE) {
        u16 type = E(W(expression), EXPR_TYPE);
        if (EXPR_FLAGS_AT(KIND(type)) & 0x40)
            W(expression) = APPLY_CONVERSION_FUNCTION(W(expression), 7, 0);
        else if (IS_MEMBER_POINTER(type)) {
            SAVE_EXPR_IN_TEMP(expression, offset);
            E(W(expression), EXPR_TYPE) = MEMBER_PTR_CLASS_TYPE;
            u16 tree = part(W(expression), MEMBER_PTR_DELTA_MEMBER);
            u16 p = part(COPY_EXPR_TREE(W(expression)), MEMBER_PTR_VINDEX_MEMBER);
            tree = MAKE_BINARY_NODE(0x1C, tree, p);
            p = part(COPY_EXPR_TREE(W(expression)), MEMBER_PTR_OFFSET_MEMBER);
            tree = MAKE_BINARY_NODE(0x1C, tree, p);
            p = part(COPY_EXPR_TREE(W(expression)), MEMBER_PTR_PAD_MEMBER);
            tree = MAKE_BINARY_NODE(0x1C, tree, p);
            W(expression) = ANALYZE_EXPRESSION(JOIN_COMMA_EXPR(W(offset), tree), 0, 0);
        }
    }
    u16 result = W(expression);
    scratch_release(mark);
    return result;
}

/* a node standing for type(args) (EXPR_TYPE the class, EXPR_RIGHT the arguments) becomes a
   constructed temporary; context is the object to construct into if it fits */
u16 ANALYZE_TEMP_OBJECT_NODE(u16 expression, u16 context)
{
    u16 result = CONSTRUCT_TEMP_OBJECT(E(expression, EXPR_TYPE), E(expression, EXPR_RIGHT), context);
    FREE_EXPR_NODE(expression);
    return result;
}

/* an expression wanted as an int; a class value is converted with a conversion function
   (APPLY_CONVERSION_FUNCTION mask 1, integral types).  Used for switch selectors */
u16 CONVERT_CLASS_TO_INTEGRAL(u16 expression)
{
    expression = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(expression, INT_TYPE, 0));
    if (CPP_MODE && (EXPR_FLAGS_AT(KIND(E(expression, EXPR_TYPE))) & 0x40))
        expression = APPLY_CONVERSION_FUNCTION(expression, 1, 0);
    return expression;
}

#define IS_POINTER(t) (EXPR_FLAGS_AT(KIND(t)) & 0x14)

#define TO_FUNCTION(t) (IS_POINTER(t) && KIND(TYPE_W((t), TYPE_TARGET)) == TK_FUNCTION)

/* finishes symbol node expression (EXPR_LEFT is the symbol); type is the type the value is
   wanted as, or 0.  A parameter of a class with constructors gets a reference type.  An
   overloaded function name is resolved with FIND_MATCHING_OVERLOAD when type is a function
   or pointer to function; without such a type the name is ambiguous.  Marks the result with
   node flag 1 */
u16 RESOLVE_SYMBOL_NODE(u16 expression, u16 type)
{
    u16 symbol = E(expression, EXPR_LEFT);
    u16 base = SYM_W(symbol, SYM_TYPE);
    switch (SYM_B(symbol, SYM_STORAGE_CLASS) >> 3) {
    case 6:
        if ((EXPR_FLAGS_AT(KIND(base)) & 0x40) && (TYPE_B(base, TYPE_ATTRS) & 4)) {
            u16 reference = MAKE_POINTER_TYPE(base, 0, 1);
            E(expression, EXPR_TYPE) = reference;
        }
        break;
    case 15:
        expression = MAKE_INT_CONSTANT(base, (i16)SYM_W(symbol, SYM_CONST_VALUE));
        break;
    case 9:
        FREE_EXPR_NODE(expression);
        if (EXPR_FLAGS_AT(KIND(base)) & 1)
            expression = MAKE_INT_CONSTANT(base, SYM_L(symbol, SYM_CONST_VALUE));
        else {
            u16 mark = scratch_mark();
            farptr real = scratch_alloc(10);
            RTL_MEMMOVE(real, MK_FP(SYMBOL_POOL_SEG, symbol + SYM_CONST_VALUE), 10);
            expression = MAKE_REAL_CONSTANT(base, real);
            scratch_release(mark);
        }
        break;
    case 1: case 2: case 3: case 4: case 5:
        if (KIND(SYM_W(symbol, SYM_TYPE)) == TK_FUNCTION && SYM_W(symbol, SYM_NEXT_OVERLOAD) && type) {
            if (TO_FUNCTION(type) || KIND(type) == TK_FUNCTION) {
                symbol = FIND_MATCHING_OVERLOAD(E(expression, EXPR_LEFT), type);
                if (!symbol)
                    expression = REPORT_EXPR_ERROR(MSG_COULD_NOT_FIND_MATCH, (farptr)FORMAT_TYPE(type), 0, expression);
                else {
                    E(expression, EXPR_LEFT) = symbol;
                    E(expression, EXPR_TYPE) = SYM_W(symbol, SYM_TYPE);
                }
            } else {
                farptr first = FORMAT_SYMBOL(symbol);       /* pascal: left to right */
                farptr second = FORMAT_SYMBOL(SYM_W(symbol, SYM_NEXT_OVERLOAD));
                expression = REPORT_EXPR_ERROR(MSG_AMBIGUITY_BETWEEN, first, (i32)second, expression);
            }
        }
        break;
    case 14: {
        E(expression, EXPR_LEFT) = SYM_W(symbol, SYM_ALIAS_OBJECT);
        u16 field = MAKE_FIELD_REF_NODE(SYM_W(symbol, SYM_ALIAS_MEMBER));
        expression = MAKE_BINARY_NODE(0x2F, expression, field);
        return ANALYZE_EXPRESSION(expression, 0, 0);
    }
    }
    EXPR_B(expression, EXPR_NODE_FLAGS) |= 1;
    return expression;
}
