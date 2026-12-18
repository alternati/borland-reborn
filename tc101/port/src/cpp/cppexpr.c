/* cppexpr.c: from tc101/tcc/src/cpp/CPPEXPR.C (overlay ovr072): the C++ parts of the expression parser (OPPREC.C
   calls these while reading an expression): the member name after '.' or '->', names
   qualified with '::', T(args) for a type T, and new expressions.  They only parse and
   build nodes; the meaning is worked out later by expression analysis.  Member names are
   member-name nodes made by MAKE_MEMBER_NAME_NODE(name, kind) with kind 0 identifier, 1
   operator function, 2 conversion function (its target type in EXPR_SCOPE_CLASS), 4
   destructor; EXPR_RIGHT holds the qualifying class of X::name.  Declaration specifiers
   inside these constructs must be plain types.  The locals passed by address live in the
   scratch area in the original frame's layout.

   Carried from bc20/port/src/cpp/cppexpr.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): PARSE_TYPE_CONSTRUCTOR_CALL (the same but for
   names and constants); the file's other functions are not translated yet.

   1.01: the "no token" check is TOK_NONE, 81h (2.0: 82h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

/* the plain-type check after the declaration specifiers of these constructs */
static void check_specifiers(farptr code, farptr first, farptr second)
{
    if (W(code) != TOK_NONE || B(first) || B(second))     /* 1.01: 81h (2.0: 82h) */
        REPORT_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258,
                          (i32)(B(first) ? STR_FRIEND_2_P : B(second) ? STR_VIRTUAL_2_P : NAME_TEXT_COPY(TOKEN_NAMES_AT(W(code)))), 0);
}

/* T(args), a type name used like a function: a temporary-object node (op 37h, EXPR_TYPE
   T, EXPR_RIGHT the arguments); with exactly one argument a cast (op 35h) of that argument
   instead */
u16 PARSE_TYPE_CONSTRUCTOR_CALL(void)
{
    /* the original frame from BP-0Ch */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x0C);
    farptr third = fp_add(v, 1), second = fp_add(v, 2), first = fp_add(v, 3), spec = fp_add(v, 4);
    farptr context = fp_add(v, 8), code = fp_add(v, 0x0A);
    W(context) = INT_TYPE;
    PARSE_DECL_SPECIFIERS(3, code, first, second, context, spec, third);
    check_specifiers(code, first, second);
    u16 initializer = PARSE_ARGUMENT_LIST(0);
    u16 expression = MAKE_BINARY_NODE(1, 0, initializer);
    EXPR_W(expression, EXPR_OP) = 0x37;
    EXPR_W(expression, EXPR_TYPE) = W(context);
    if (initializer && EXPR_W(initializer, EXPR_LEFT) == 0) {
        EXPR_W(expression, EXPR_OP) = 0x35;
        EXPR_W(expression, EXPR_LEFT) = EXPR_W(initializer, EXPR_RIGHT);
        EXPR_W(expression, EXPR_RIGHT) = 0;
        FREE_EXPR_NODE(initializer);
    }
    scratch_release(mark);
    return expression;
}
