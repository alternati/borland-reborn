/* exprchk.c: from tc101/tcc/src/expr/EXPRCHK.C (overlay ovr057): the checkers for binary
   operators, assignments, initialisation, return values, subscripts and member selection.
   ANALYZE_EXPRESSION calls the CHECK_* function for a node; it analyses both operands,
   converts them, sets the node's type and returns the node, a rewritten tree or an error node
   (message 0: already reported).  PREPARE_BINARY_OPERANDS is the common first step.  Its
   parameters, and those of the checkers that pass them on: mode is ANALYZE_EXPRESSION's
   context passed through, scope (type, kind) the wanted result type, mask (hint) the
   EXPR_FLAGS mask of operand types the operator takes (1 integral, 3 arithmetic, 7 scalar, 17h
   scalar or pointer).  Pointer arithmetic is made explicit: p + i becomes p + i * sizeof(*p),
   p - q (p - q) / sizeof(*p), a[i] *(a + i); operator 2Dh adds an offset to a _seg pointer,
   giving a far pointer.  In C++ each checker first tries a user-defined operator and the
   conversion functions of class operands, and assignment, initialisation and return go to
   their C++ versions.

   Carried from bc20/port/src/expr/exprchk.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): ELIDE_COPY_ASSIGN (the source the same but for names and constants);
   the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"

#define OP(n) EXPR_W((n), EXPR_OP)
#define LEFT(n) EXPR_W((n), EXPR_LEFT)
#define RIGHT(n) EXPR_W((n), EXPR_RIGHT)

/* a useless copy removed: when the right side of the assignment-like node *output is a
   comma expression whose value is the left side itself (perhaps as *&x and through
   casts), probably a constructor call that already built the object in place, the
   assignment goes and *output becomes the right side.  1 when it did so */
u8 ELIDE_COPY_ASSIGN(farptr output)
{
    if (!LEFT(W(output)) || !RIGHT(W(output)))
        return 0;
    u16 node = RIGHT(W(output));
    u8 wrapped = 0, chain = 0;
    if (OP(node) == EOP_DEREF) {
        for (node = LEFT(node); OP(node) == 0x35; node = LEFT(node))
            ;
        wrapped = 1;
    }
    if (node && OP(node) == EOP_COMMA) {
        chain = 1;
        node = RIGHT(node);
        while (OP(node) == 0x35)
            node = LEFT(node);
    }
    if (wrapped && node) {
        if (OP(node) != EOP_ADDR)
            return 0;
        node = LEFT(node);
    }
    if (chain && EXPRESSIONS_EQUAL(LEFT(W(output)), node, 0)) {
        u16 previous = W(output);
        W(output) = RIGHT(W(output));
        RIGHT(previous) = 0;
        FREE_EXPR_TREE(previous);
        return 1;
    }
    return 0;
}
