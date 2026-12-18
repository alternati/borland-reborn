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
   the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   CHECK_RETURN_VALUE (the same but for names and constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   CHECK_DOT_MEMBER, CHECK_OPERAND_KINDS (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "fields.h"
#include "token.h"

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

#define TYPE_OF(n) EXPR_W((n), EXPR_TYPE)

static u8 elide(u16 *node)
{
    u16 mark = scratch_mark();
    farptr p = scratch_alloc(2);
    W(p) = *node;
    u8 done = ELIDE_COPY_ASSIGN(p);
    *node = W(p);
    scratch_release(mark);
    return done;
}

/* a return value (operator 46h: EXPR_TYPE the function's return type, EXPR_RIGHT the
   value, EXPR_LEFT an optional destination such as the hidden return slot), checked
   against the return type and converted; with no destination the node is replaced by the
   value, else it becomes an assignment to the destination */
u16 CHECK_RETURN_VALUE(u16 node)
{
    u16 type = TYPE_OF(node);
    u16 scope = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
    u16 operand;
    if (LEFT(node)) {
        operand = ANALYZE_EXPRESSION(LEFT(node), type, 0);
        LEFT(node) = operand;
    }
    operand = ANALYZE_EXPRESSION(RIGHT(node), type, LEFT(node));
    RIGHT(node) = operand;
    if (OP(RIGHT(node)) == 0)
        return REPORT_EXPR_ERROR_PLAIN(0, node);
    operand = NULL_CONSTANT_TO_POINTER(type, RIGHT(node));
    RIGHT(node) = operand;
    u16 right_type = TYPE_OF(RIGHT(node));
    if (TYPE_W(right_type, TYPE_KIND) == TK_VOID)
        return REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT, node);
    if (CPP_MODE)
        return CHECK_CPP_RETURN_VALUE(node, scope);
    if (elide(&node))
        return node;
    operand = CONVERT_TO_RVALUE(RIGHT(node));
    RIGHT(node) = operand;
    right_type = TYPE_OF(RIGHT(node));
    if (TYPE_W(type, TYPE_KIND) != TK_VOID) {
        if (!C7_TYPE_COMPAT(type, right_type, NOT_ANSI_FLAG))
            return REPORT_EXPR_ERROR_PLAIN(MSG_EXPRESSION_TYPE_DOES, node);
        operand = CONVERT_EXPR_TO_TYPE(type, RIGHT(node), LEFT(node));
        RIGHT(node) = operand;
    }
    if (!LEFT(node)) {
        u16 old = node;
        node = RIGHT(node);
        FREE_EXPR_NODE(old);
    } else
        EXPR_W(node, EXPR_OP) = EOP_ASSIGN;
    return node;
}

#define FLAGS(t) EXPR_FLAGS_AT(TYPE_W((t), TYPE_KIND))

#define FLAGS_OF(n) FLAGS(TYPE_OF(n))

/* object.member: the left side a struct or union; C++ goes to ANALYZE_MEMBER_SELECT (mode
   passed on), C to BUILD_MEMBER_ACCESS */
u16 CHECK_DOT_MEMBER(u16 node, u8 mode)
{
    u16 child = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(LEFT(node), 0, 0));
    LEFT(node) = child;
    if (OP(child) == 0)
        return REPORT_EXPR_ERROR_PLAIN(0, node);
    if (!(FLAGS_OF(child) & 0x40))
        return REPORT_EXPR_ERROR_PLAIN(MSG_LEFT_SIDE_MUST, node);
    if (CPP_MODE)
        return ANALYZE_MEMBER_SELECT(node, mode);
    return BUILD_MEMBER_ACCESS(node);
}

#define KIND_OF(n) TYPE_W(TYPE_OF(n), TYPE_KIND)

/* the error for an operand outside the mask: "illegal use of pointer" (19), "illegal use
   of floating point" (47), else message 106 */
static void report_kind(u16 node, u16 kind)
{
    i16 code = (EXPR_FLAGS_AT(kind) & 0x14) ? 0x13 : (EXPR_FLAGS_AT(kind) & 2) ? 0x2F : 0x6A;
    REPORT_DIAGNOSTIC_AT(code, 0, 0, EXPR_W(node, EXPR_SRC_LINE), 0);
}

/* 1 when both operand types are in the mask; else each bad operand is reported */
u8 CHECK_OPERAND_KINDS(u16 node, u16 mask)
{
    u16 left = KIND_OF(LEFT(node)), right = KIND_OF(RIGHT(node));
    if ((EXPR_FLAGS_AT(left) & mask) && (EXPR_FLAGS_AT(right) & mask))
        return 1;
    if (!(EXPR_FLAGS_AT(left) & mask))
        report_kind(node, left);
    if (!(EXPR_FLAGS_AT(right) & mask))
        report_kind(node, right);
    return 0;
}
