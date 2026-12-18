/* cppcall.c: from tc101/tcc/src/cpp/CPPCALL.C (overlay ovr071): the C++ side of function
   calls, used by expression analysis (CALLCHK.C and the operator checks).  A call node has the
   callee in EXPR_LEFT and a chain of list nodes in EXPR_RIGHT (each list node: EXPR_LEFT next,
   EXPR_RIGHT the argument).  For a member function the object becomes the first argument, and
   node flag 40h on the first list node marks that.  - PREPARE_CALL runs first on every call:
   it applies operator() to class objects, rewrites obj.f(...) and obj.*pf(...) into calls with
   the object as first argument, resolves overloaded names and converts the object to the
   function's own class.  - LOWER_VIRTUAL_CALL turns a call of a virtual function through an
   object that is not exactly known into an indirect call through the virtual table.  -
   TRY_UNARY_OPERATOR_CALL and TRY_BINARY_OPERATOR_CALL replace an operator applied to class
   operands by a call of the chosen operator function.  - CONVERT_ARGUMENT converts each
   argument to its parameter type and DEFAULT_ARGUMENT supplies default arguments.  Nodes are
   built with token codes (16h '+', 17h '-', 18h unary '*', 1Dh unary '&', 2Fh '.', 30h '->', 5
   initialization); expression operators 3Bh and 3Ch are '.' and '.*'.  Calls nested in a
   call's arguments are made one by one in the original's order (pascal: left to right).

   Carried from bc20/port/src/cpp/cppcall.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): DEFAULT_ARGUMENT, FIND_CALL_OPERATOR (the source the same but for
   names and constants); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ADJUST_THIS_ARGUMENT (the same but for names and constants).

   1.01: MSG_NOT_ACCESSIBLE B5h (2.0: B6h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "exprop.h"

#define E(n, o) EXPR_W((n), (o))

/* a node's source position, three words at 14h */
static void copy_location(u16 to, u16 from)
{
    for (int i = 0; i < 6; i += 2)
        E(to, EXPR_SRC_FILE + i) = E(from, EXPR_SRC_FILE + i);
}

/* object(args) on a class object: if the class has operator(), the callee becomes
   object.operator() */
u16 FIND_CALL_OPERATOR(u16 expression)
{
    u16 member = FIND_MEMBER_REPORT(TOKEN_NAMES_AT(TOK_LPAREN), E(expression, EXPR_TYPE));
    if (member) {
        expression = ANALYZE_EXPRESSION(MAKE_BINARY_NODE(0x2F, expression, MAKE_FIELD_REF_NODE(member)), 0, 0);
        copy_location(expression, E(expression, EXPR_LEFT));
    }
    return expression;
}

/* a list node holding a fresh copy of formal's default argument, or 0 when it has none */
u16 DEFAULT_ARGUMENT(u16 formal)
{
    if (formal && FORMAL_W(formal, FORMAL_DEFAULT_ARG))
        return MAKE_LIST_NODE(UNPACK_EXPR_TREE(FORMAL_W(formal, FORMAL_DEFAULT_ARG)), 0);
    return 0;
}

#define EB(n, o) EXPR_B((n), (o))

#define KIND(type) TYPE_W((type), TYPE_KIND)

#define KIND_FLAGS(type) EXPR_FLAGS_AT(KIND(type))

#define OP_SYMBOL 1

#define MEMBER_ARGUMENT 0x40

/* for a call of a member function with the object as first argument, checks that the
   function is accessible through the object's class, converts the object to the class
   that declares the function when it is a derived class, and drops the object argument
   for a static member function.  type is the object's class (0 or a non-class means no
   object).  Calls without an object are only access-checked against CURRENT_CLASS_TYPE */
u16 ADJUST_THIS_ARGUMENT(u16 expression, u16 type)
{
    u16 callee = E(expression, EXPR_LEFT);
    u8 direct = !(KIND_FLAGS(type) & 0x40) || E(callee, EXPR_OP) != OP_SYMBOL || KIND(E(callee, EXPR_TYPE)) != TK_FUNCTION
                || ((SYM_W(E(callee, EXPR_LEFT), SYM_FUNC_FLAGS) & 0x40) && !(EB(E(expression, EXPR_RIGHT), EXPR_NODE_FLAGS) & MEMBER_ARGUMENT))
                || !(SYM_B(E(callee, EXPR_LEFT), SYM_FLAGS) & 0x10);
    u16 context = direct ? CURRENT_CLASS_TYPE : E(E(E(expression, EXPR_RIGHT), EXPR_RIGHT), EXPR_TYPE);
    if (E(callee, EXPR_OP) == OP_SYMBOL && KIND(E(callee, EXPR_TYPE)) == TK_FUNCTION
        && (SYM_B(E(callee, EXPR_LEFT), SYM_FLAGS) & 0x10) && !SYMBOL_ACCESSIBLE(E(callee, EXPR_LEFT), context))
        return REPORT_EXPR_ERROR(MSG_NOT_ACCESSIBLE, FORMAT_SYMBOL(E(callee, EXPR_LEFT)), 0, expression);
    if (direct == 0) {
        u16 target = SYM_W(SYM_W(E(callee, EXPR_LEFT), SYM_OWNER_CLASS), SYM_TYPE);
        if (!TYPES_COMPATIBLE(context, target, 1)) {
            u16 temporary = MAKE_ADDRESS_OF(E(E(expression, EXPR_RIGHT), EXPR_RIGHT));
            temporary = CONVERT_DERIVED_TO_BASE(temporary, type, E(callee, EXPR_SCOPE_CLASS), target, 0, 0);
            temporary = MAKE_DEREFERENCE(temporary);
            E(E(expression, EXPR_RIGHT), EXPR_RIGHT) = temporary;
        }
        if ((SYM_W(E(callee, EXPR_LEFT), SYM_FUNC_FLAGS) & 0x40) && (EB(E(expression, EXPR_RIGHT), EXPR_NODE_FLAGS) & MEMBER_ARGUMENT)) {
            u16 temporary = E(expression, EXPR_RIGHT);
            E(expression, EXPR_RIGHT) = E(temporary, EXPR_LEFT);
            E(temporary, EXPR_LEFT) = 0;
            FREE_EXPR_TREE(temporary);
        }
    }
    return expression;
}
