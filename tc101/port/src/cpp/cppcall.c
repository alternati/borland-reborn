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
   names and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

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
