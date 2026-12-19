/* specmemb.c: from tc101/tcc/src/cpp/SPECMEMB.C (overlay ovr163): the bodies of the special
   members the compiler declares for a class (IMPLMEMB.C declares them; CPPFINAL.C compiles
   them when needed).  BUILD_SPECIAL_MEMBER_BODY returns, by SYM_SPECIAL_KIND, the expression
   forming the whole body: 0 operator= (assign each base and data member from the argument, by
   its own operator= where it has one, arrays of such classes element by element); 1 copy
   constructor (virtual bases, bases and members initialised from the argument's, then the
   virtual table pointers); 2 default constructor (virtual bases, bases, members default
   constructed, then the virtual table pointers); 3 destructor (BUILD_DESTRUCTOR_BODY).  The
   parameters are found by name in the current scope: this first, then the virtual-base flag of
   a constructor of a class with virtual bases, then the argument.  Constructors and the
   assignment end in &this.  INIT_VECTOR_ELEMENTS builds the run-time call that default
   constructs every element of an array.  Kept: for an array member CHECK_MEMBER_CLASS_
   CALLABLE fails even when the element's member is found, so an implicit copy of a class with
   such an array member fails.

   Carried from bc20/port/src/cpp/specmemb.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): MAKE_MEMBER_ACCESS (the source the same but for names and constants);
   the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   CHECK_MEMBER_CLASS_CALLABLE (the same but for names and constants).

   1.01: MSG_NOT_ACCESSIBLE B5h (2.0: B6h).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   BUILD_IMPLICIT_DESTRUCTOR, BUILD_DEFAULT_CTOR_BODY (1.01's differences in the comment above
   each). */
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

/* second.member, where second is a symbol (a parameter) and first a member record */
u16 MAKE_MEMBER_ACCESS(u16 first, u16 second)
{
    u16 object = MAKE_SYMBOL_NODE(second);
    u16 field = MAKE_FIELD_REF_NODE(first);
    return MAKE_BINARY_NODE(0x2F, object, field);
}

/* for a base or member of type node that needs a constructor: query (FIND_COPY_CTOR or
   FIND_COPY_ASSIGN, a code address) must find an accessible member; mode (5 or 11) names it
   in the report.  1 when all is well; for an array 0 always (see the file comment) */
u8 CHECK_MEMBER_CLASS_CALLABLE(u16 node, u16 mode, farptr query)
{
    if (!(TYPE_B(node, TYPE_ATTRS) & 4))
        return 1;
    if (TYPE_W(node, TYPE_KIND) == TK_ARRAY) {
        while (TYPE_W(node, TYPE_KIND) == TK_ARRAY)
            node = TYPE_W(node, TYPE_TARGET);
        u16 result = (u16)CALL_FAR(query, A16(node), A16(1));
        if (!result)
            REPORT_DIAGNOSTIC(MSG_CANNOT_FIND_COPY, FORMAT_SPECIAL_MEMBER(mode, 1, node), 0);
        return 0;
    }
    u16 result = (u16)CALL_FAR(query, A16(node), A16(0));
    if (result == 0)
        return 1;
    if (!SYMBOL_ACCESSIBLE(result, CURRENT_CLASS_TYPE)) {
        REPORT_DIAGNOSTIC(MSG_NOT_ACCESSIBLE, (i32)FORMAT_SYMBOL(result), 0);
        return 0;
    }
    return 1;
}

/* ---- stage 10c part 6 ---- */

/* the body of the implicit destructor of class first: BUILD_DESTRUCTOR_BODY with this
   and the flags parameter, guarded by this != 0 */
u16 BUILD_IMPLICIT_DESTRUCTOR(u16 first, u16 second)
{
    u16 node = TYPE_W(second, TYPE_PARAMS);
    u16 value1 = FIND_NAME_IN_LIST(FORMAL_W(node, FORMAL_NAME), SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
    u16 value2 = FIND_NAME_IN_LIST(FORMAL_W(FORMAL_W(node, FORMAL_NEXT), FORMAL_NAME), SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
    return BUILD_DESTRUCTOR_BODY(first, value1, 1, value2);
}

#define TOK_OP_SELECT_101 0x6B
#define TOK_OP_ADDRESS_101 0x1D

/* the body of the implicit default constructor of class node: virtual bases (guarded by
   the flag parameter second), bases and members by their default constructors, then the
   vptr stores.  1.01: the class flags a byte of the record */
u16 BUILD_DEFAULT_CTOR_BODY(u16 node, u16 other)
{
    u16 link = TYPE_W(other, TYPE_PARAMS);
    u16 first = FIND_NAME_IN_LIST(FORMAL_W(link, FORMAL_NAME), SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES)), second;
    if (TYPE_B(node, TAG_CLASS_FLAGS) & 4)
        second = FIND_NAME_IN_LIST(FORMAL_W(FORMAL_W(link, FORMAL_NEXT), FORMAL_NAME), SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
    else
        second = 0;
    u16 result = BUILD_VBASE_INITS(second, 0);
    if (result) {
        u16 test = MAKE_SYMBOL_NODE(second);
        u16 zero = MAKE_INT_CONSTANT(INT_TYPE, 0);
        result = MAKE_CONDITIONAL_NODE(TOK_OP_SELECT_101, test, zero, result);
    }
    result = JOIN_COMMA_EXPR(result, BUILD_BASE_INITS(0, 0));
    result = JOIN_COMMA_EXPR(result, BUILD_MEMBER_INITS(0));
    result = JOIN_COMMA_EXPR(result, BUILD_VPTR_INITS(first, node));
    return JOIN_COMMA_EXPR(result, MAKE_UNARY_NODE(TOK_OP_ADDRESS_101, MAKE_SYMBOL_NODE(first)));
}
