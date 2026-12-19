/* classdef.c: from tc101/tcc/src/cpp/CLASSDEF.C (overlay ovr117).

   Carried from bc20/port/src/cpp/classdef.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   TYPE_SCOPE (the same but for names and constants).

   Stage 10c part 4 carries TYPE_APPLY (the source the same; set aside in part 3, the
   recorder having lost its DECLARE_TYPEDEF calls: tools/record.py's stub lookup).

   Stage 10c part 5: DECLARE_TYPEDEF takes its attribute structure's high word whole (the
   qualifier and the pad byte 1.01 copies into the symbol).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it: PARSE_STATE_CHECK,
   BCC_TYPE_RESOLVE_NAME, TYPE_BASE (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "fields.h"
#include "exprop.h"

#define SPEC_LOW(p) (u16)(B(p) | (B(fp_add((p), 1)) << 8))

#define SPEC_THIRD(p) B(fp_add((p), 2))
#define TOKEN_TYPE W(TOKEN_TYPE_P)

/* an access specifier followed by ':' sets SCOPE_STATE (not allowed in a union) */
void TYPE_SCOPE(void)
{
    if (CLASS_KEY_TOKEN == 0x43)
        REPORT_CURRENT_TOKEN(MSG_ACCESS_SPECIFIER_FOUND);
    if (CURRENT_TOKEN == TOK_PRIVATE)
        SCOPE_STATE = 2;
    else if (CURRENT_TOKEN == TOK_PROTECTED)
        SCOPE_STATE = 1;
    else
        SCOPE_STATE = 0;
    PEEK_TOKEN();
    if (TOKEN_TYPE != 0x21)
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_AFTER);
    else
        ADVANCE_TOKEN();
    ADVANCE_TOKEN();
}

/* a typedef in a class body: the declarator's name gets the type; not for a special
   member's declarator */
void TYPE_APPLY(void)
{
    if (SPECIAL_MEMBER_KIND != 0) {
        REPORT_CURRENT_TOKEN(MSG_NEED_IDENTIFIER);
        return;
    }
    DECLARE_TYPEDEF(TYPE_EXPR, W(fp_add(MEMBER_DECL_ATTRIBUTES_P, 2)), SPEC_LOW(MEMBER_DECL_ATTRIBUTES_P), CURRENT_DECLARATOR_NAME);
}

/* ---- stage 10c part 6 ---- */

/* after "X(" inside class X: a trial parse that answers whether the parenthesis starts a
   constructor's parameter list rather than a declarator of a member of type X */
u8 PARSE_STATE_CHECK(void)
{
    u8 result = 0;
    if (BCC_PARSE_BEGIN(1)) {
        BCC_PARSE_PUSH(1);
        if (CURRENT_TOKEN == TOK_LPAREN)
            result = BCC_PARSE_QUERY();
        BCC_PARSE_POP(1);
    }
    return result;
}

#define CURRENT_TOKEN_VALUE W(CURRENT_TOKEN_VALUE_P)
#define SC_TAG_101 11
#define SC_TYPEDEF_101 8
#define KF_STRUCT_101 0x40

/* the class type named by the current identifier, as used before '::': a tag or typedef
   of a class type, else an error and 0.  Does not advance */
u16 BCC_TYPE_RESOLVE_NAME(void)
{
    u16 node = BCC_TYPE_PRIMARY(CURRENT_TOKEN_VALUE);
    if (!node)
        node = LOOKUP_NAME(CURRENT_TOKEN_VALUE);
    if (!node) {
        REPORT_CURRENT_TOKEN(MSG_UNDEFINED_SYMBOL);
        return 0;
    }
    if (((SYM_B(node, SYM_STORAGE_CLASS) >> 3) == SC_TAG_101 || (SYM_B(node, SYM_STORAGE_CLASS) >> 3) == SC_TYPEDEF_101)
        && SYM_W(node, SYM_TYPE) && (EXPR_FLAGS_AT(TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND)) & KF_STRUCT_101))
        return SYM_W(node, SYM_TYPE);
    REPORT_NAME_DIAGNOSTIC(MSG_TYPE_QUALIFIER_MUST, SYM_W(node, SYM_NAME));
    return 0;
}

#define TOK_CLASS_101 0x68
#define TOK_UNION_101 0x43

/* start of a class body: the default access (private for class), CLASS_VTABLE_SIZE reset,
   an optional base clause (not for a union), the bases laid out, and TAG_THIS_TYPE made.
   1.01: TAG_THIS_TYPE in the class record itself */
void TYPE_BASE(void)
{
    u16 list = 0;
    SCOPE_STATE = CLASS_KEY_TOKEN == TOK_CLASS_101 ? 2 : 0;
    CLASS_VTABLE_SIZE = 0;
    EXPR_OFFSET2 = 0;
    if (CURRENT_TOKEN == TOK_COLON) {
        if (CLASS_KEY_TOKEN == TOK_UNION_101)
            REPORT_CURRENT_TOKEN(MSG_UNION_CANNOT_HAVE_BASE);
        list = LIST_PARSE();
        if (CURRENT_TOKEN != TOK_LBRACE)
            REPORT_CURRENT_TOKEN(MSG_CANNOT_SPECIFY_BASE);
    }
    LIST_FINISH(list);
    u16 type = MAKE_POINTER_TYPE(STRUCT_BODY_TYPE, 0, 1);
    TYPE_W(STRUCT_BODY_TYPE, TAG_THIS_TYPE) = type;
}
