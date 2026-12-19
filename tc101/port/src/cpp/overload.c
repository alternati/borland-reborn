/* overload.c: from tc101/tcc/src/cpp/OVERLOAD.C (overlay ovr094).

   Carried from bc20/port/src/cpp/overload.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   FIND_MATCHING_OVERLOAD, IS_STANDARD_CONVERSION, MATCH_RANK, NEEDS_REFERENCE_TEMP,
   PICK_BEST_CANDIDATE (the same but for names and constants).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   ARGS_CONVERT_FOR_CANDIDATE, SELECT_OVERLOAD, APPLY_CONVERSION_FUNCTION (1.01's differences
   in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "variadic.h"

#define F(t) EXPR_FLAGS_AT(TYPE_W((t), TYPE_KIND))

/* the overload in chain head whose type is compatible with function type type (or with
   the target of a function pointer type), or 0 (symbol record 0 ends the chain) */
u16 FIND_MATCHING_OVERLOAD(u16 head, u16 type)
{
    if (F(type) & 0x14)
        type = TYPE_W(type, TYPE_TARGET);
    SYM_W(0, SYM_TYPE) = type;
    while (!TYPES_COMPATIBLE(SYM_W(head, SYM_TYPE), type, 2))
        head = SYM_W(head, SYM_NEXT_OVERLOAD);
    return head;
}

#define IS_REF(t) ((F(t) & 0x14) && (TYPE_B((t), TYPE_ATTRS) & 0x20))

/* 1 if a value of type right converts to type left by a standard conversion: arithmetic
   to arithmetic; to a reference of a compatible type or of a base class; a null constant
   to any pointer; a pointer to void * (or, in C, from void *) or to a pointer to a base
   class.  With strict 0 the base must also be unique and accessible */
u8 IS_STANDARD_CONVERSION(u16 left, u16 right, u8 zero, u8 strict)
{
    if ((F(left) & 3) && (F(right) & 3))
        return 1;
    if (IS_REF(left)) {
        if (C7_TYPE_COMPAT(TYPE_W(left, TYPE_TARGET), right, 0))
            return 1;
        if (F(right) & 0x40)
            return IS_BASE_CLASS(TYPE_W(left, TYPE_TARGET), right, !strict);
        return 0;
    }
    if (zero && (F(left) & 0x14))
        return 1;
    if ((F(left) & 0x14) && (F(right) & 0x14)) {
        if (((F(left) & 0x14) && TYPE_W(TYPE_W(left, TYPE_TARGET), TYPE_KIND) == TK_VOID) ||
            ((F(right) & 0x14) && TYPE_W(TYPE_W(right, TYPE_TARGET), TYPE_KIND) == TK_VOID && !CPP_MODE))
            return 1;
        return IS_BASE_CLASS(TYPE_W(left, TYPE_TARGET), TYPE_W(right, TYPE_TARGET), !strict);
    }
    return 0;
}

/* 7 when left and right are the same type (a reference on one side, or pointers on both,
   are compared by their targets), 6 when the targets differ only in const/volatile and
   left adds qualifiers (any difference with strict), else 0 */
u16 MATCH_RANK(u16 left, u16 right, u8 strict)
{
    u8 adjusted = 0;
    if (IS_REF(left) && !IS_REF(right)) {
        adjusted = 1;
        left = TYPE_W(left, TYPE_TARGET);
    } else if (IS_REF(right) && !IS_REF(left))
        right = TYPE_W(right, TYPE_TARGET);
    else if ((F(left) & 0x14) && (F(right) & 0x14)) {
        adjusted = 1;
        left = TYPE_W(left, TYPE_TARGET);
        right = TYPE_W(right, TYPE_TARGET);
    }
    if (adjusted) {
        if (TYPES_COMPATIBLE(left, right, 1)) {
            u16 a = TYPE_B(left, TYPE_ATTRS) & 3, b = TYPE_B(right, TYPE_ATTRS) & 3;
            if (a == b)
                return 7;
            if (strict || ((a & ~b) == a))
                return 6;
            return 0;
        }
        return 0;
    }
    return TYPES_COMPATIBLE(left, right, 1) ? 7 : 0;
}

/* 1 when desired is a reference that cannot be bound directly to expression: the value is
   not an object, would lose const or volatile, or is of a type that is neither the same
   nor a derived class */
u8 NEEDS_REFERENCE_TEMP(u16 expression, u16 desired)
{
    if (!IS_REF(desired) || C7_TYPE_COMPAT(desired, EXPR_W(expression, EXPR_TYPE), 0))
        return 0;
    if (!(IS_LVALUE(expression) || IS_OBJECT_RVALUE(expression)))
        return 1;
    u16 left = TYPE_W(desired, TYPE_TARGET), right = EXPR_W(expression, EXPR_TYPE);
    if ((TYPE_B(left, TYPE_ATTRS) & 1) < (TYPE_B(right, TYPE_ATTRS) & 1) || (TYPE_B(left, TYPE_ATTRS) & 2) < (TYPE_B(right, TYPE_ATTRS) & 2))
        return 1;
    if (TYPES_COMPATIBLE(left, right, 1))
        return 0;
    if ((F(left) & 0x40) && (F(right) & 0x40))
        return !IS_BASE_CLASS(left, right, 1);
    return 1;
}

/* ranks every candidate in chain first, then in chain second, against the call node
   expression and returns the best (0 if none matches).  Reports an ambiguity (when the node
   has a source line) when two candidates are equally good, or when a single operator
   candidate competes with the built-in operator.  "variadic" is set for a member function
   (SYM_FLAGS 10h) and "has_defaults" for a function with an ellipsis; "object" means the
   call's first argument is the object for a member function.  A non-static member function
   without an object argument cannot be chosen, and a static one skips the object */
u16 PICK_BEST_CANDIDATE(u16 expression, u16 first, u16 second, u16 mask, u8 user)
{
    u16 best = 0, count = 0, other = 0;
    if (!first) {
        first = second;
        second = 0;
    }
    u16 symbol = first;
    while (symbol) {
        i16 rank = 7;
        u16 type = SYM_W(symbol, SYM_TYPE);
        u8 variadic = (SYM_B(symbol, SYM_FLAGS) & 0x10) != 0;
        u8 has_defaults = (TYPE_B(type, TYPE_FUNC_FLAGS) & 4) != 0;
        u16 parameter = TYPE_W(type, TYPE_PARAMS), arguments = EXPR_W(expression, EXPR_RIGHT);
        u8 object = variadic && (EXPR_B(arguments, EXPR_NODE_FLAGS) & 0x40);
        if (object && (SYM_W(symbol, SYM_FUNC_FLAGS) & 0x40)) {
            arguments = EXPR_W(arguments, EXPR_LEFT);
            object = 0;
        }
        if (variadic && !object && !(SYM_W(symbol, SYM_FUNC_FLAGS) & 0x40))
            rank = 0;
        else {
            /* the worst rank of the arguments; extra arguments need an ellipsis (rank 1,
               only in the second pass) */
            while (rank > 1 && arguments) {
                if (!parameter)
                    rank = has_defaults && user ? 1 : 0;
                else {
                    i16 current = RANK_CONVERSION(FORMAL_W(parameter, FORMAL_TYPE), EXPR_W(arguments, EXPR_RIGHT), user, object);
                    if (current < rank)
                        rank = current;
                    parameter = FORMAL_W(parameter, FORMAL_NEXT);
                }
                arguments = EXPR_W(arguments, EXPR_LEFT);
                object = 0;
            }
            if (parameter && !FORMAL_W(parameter, FORMAL_DEFAULT_ARG))
                rank = 0;
        }
        if (rank > 0) {
            ++count;
            if (!best)
                best = symbol;
            else {
                u16 selected = PREFER_CANDIDATE(EXPR_W(expression, EXPR_RIGHT), user, symbol, best);
                if (!selected)
                    other = symbol;
                else {
                    best = selected;
                    count = 1;
                }
            }
        }
        symbol = SYM_W(symbol, SYM_NEXT_OVERLOAD);
        if (!symbol) {
            symbol = second;
            second = 0;
        }
    }
    /* two equally good candidates, or one operator function the built-in operator could
       replace: ambiguous */
    if (EXPR_W(expression, EXPR_SRC_LINE) &&
        (count > 1 || (count == 1 && mask && user && ARGS_CONVERT_FOR_CANDIDATE(EXPR_W(expression, EXPR_RIGHT), best, mask)))) {
        farptr first_name = count == 1 ? NAME_TEXT_COPY(SYM_W(best, SYM_NAME)) : FORMAT_SYMBOL(other);   /* pascal */
        farptr second_name = FORMAT_SYMBOL(best);
        REPORT_DIAGNOSTIC_AT(MSG_AMBIGUITY_BETWEEN, (i32)first_name, (i32)second_name, EXPR_W(expression, EXPR_SRC_LINE),
                             EXPR_W(expression, EXPR_SRC_WORD3));
    }
    return best;
}

/* ---- stage 10c part 6 ---- */

#define SYF_MEMBER_101 0x10

/* for a non-member operator function found only through user conversions: 1 if every
   argument that needed a user conversion could also be converted to the built-in kind
   mask; then the call is ambiguous.  Member functions give 0.  The original frame from
   BP-6: reported at 0 */
u8 ARGS_CONVERT_FOR_CANDIDATE(u16 arguments, u16 symbol, u16 mask)
{
    if (SYM_B(symbol, SYM_FLAGS) & SYF_MEMBER_101)
        return 0;
    u16 parameter = TYPE_W(SYM_W(symbol, SYM_TYPE), TYPE_PARAMS);
    u16 frame = scratch_mark();
    farptr reported = scratch_alloc(6);
    u8 acceptable = 1;
    while (arguments && acceptable) {
        u16 desired = FORMAL_W(parameter, FORMAL_TYPE), actual = EXPR_W(EXPR_W(arguments, EXPR_RIGHT), EXPR_TYPE);
        if ((i16)RANK_CONVERSION(desired, EXPR_W(arguments, EXPR_RIGHT), 1, 0) <= 2) {
            acceptable = (EXPR_FLAGS_AT(TYPE_W(actual, TYPE_KIND)) & mask)
                         || FIND_CONVERSION_FUNCTION(0, actual, 0, mask, 0, 0, reported);
            arguments = EXPR_W(arguments, EXPR_LEFT);
            parameter = FORMAL_W(parameter, FORMAL_NEXT);
        } else
            acceptable = 0;
    }
    scratch_release(frame);
    return acceptable;
}

/* the best overload for call node expression among chains first and second; mask the
   built-in operator kind for operator calls, 0 for ordinary calls */
u16 SELECT_OVERLOAD(u16 expression, u16 first, u16 second, u16 mask)
{
    u16 found = PICK_BEST_CANDIDATE(expression, first, second, 0, 0);
    if (found)
        return found;
    return PICK_BEST_CANDIDATE(expression, first, second, mask, 1);
}

#define FK_CONVERSION_101 2
#define TOK_DOT_101 0x2F

/* if expression is a class value and a conversion function to desired (or to a type of
   kind mask) exists, the analysed call expression.operator T(); otherwise expression
   unchanged.  1.01: no test of desired and mask.  The original frame from BP-4: reported
   at 1 */
u16 APPLY_CONVERSION_FUNCTION(u16 expression, u16 mask, u16 desired)
{
    if (!(F(EXPR_W(expression, EXPR_TYPE)) & 0x40))
        return expression;
    u16 frame = scratch_mark();
    farptr v = scratch_alloc(4);
    u16 symbol = FIND_CONVERSION_FUNCTION(desired, EXPR_W(expression, EXPR_TYPE), 0, mask, EXPR_W(expression, EXPR_SRC_LINE),
                                          EXPR_W(expression, EXPR_SRC_WORD3), fp_add(v, 1));
    scratch_release(frame);
    if (symbol) {
        u16 callee = MAKE_SYMBOL_NODE(symbol);
        if (SYM_W(symbol, SYM_FUNC_KIND) != FK_CONVERSION_101)
            EXPR_W(callee, EXPR_SCOPE_CLASS) = SYM_W(SYM_W(symbol, SYM_OWNER_CLASS), SYM_TYPE);
        expression = MAKE_CALL_NODE(MAKE_BINARY_NODE(TOK_DOT_101, expression, callee), 0, 0, 0, 0, 0);
        expression = ANALYZE_EXPRESSION(expression, 0, 0);
    }
    return expression;
}
