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
   the file's other functions are not translated yet. */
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
