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
   and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"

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
