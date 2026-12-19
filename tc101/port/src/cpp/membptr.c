/* membptr.c: from tc101/tcc/src/cpp/MEMBPTR.C (overlay ovr076).

   Carried from bc20/port/src/cpp/membptr.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   MAKE_MEMBER_POINTER (the same but for names and constants).

   1.01: MSG_NOT_ACCESSIBLE B5h; SYM_VIRTUAL_INDEX 14h, TYPE_MEMBER_CLASS 6, TYPE_PTR_MODE
   0Eh by name.

   Stage 10c part 7 writes from 1.01's source, bc20/port's C read beside it:
   MAKE_INITIALIZED_TEMP (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"
#include "variadic.h"

#define E(n, o) EXPR_W((n), (o))

#define EB(n, o) EXPR_B((n), (o))

#define T(n, o) TYPE_W((n), (o))

#define TB(n, o) TYPE_B((n), (o))

#define S(n, o) SYM_W((n), (o))

#define M(n, o) MEMBER_W((n), (o))

/* expression is an & node over a symbol node of a function.  When the function belongs to
   a class and fresh is 0, checks access from CURRENT_CLASS_TYPE and that the name was
   qualified, then frees both nodes and returns a new member-pointer constant.  In C, for a
   non-member function, or with fresh set, the & node comes back unchanged.  In C++ the
   function symbol always goes to QUEUE_DEFERRED_SYMBOL, since its address is now taken */
u16 MAKE_MEMBER_POINTER(u16 expression, u8 fresh)
{
    if (!CPP_MODE)
        return expression;
    u16 child = E(expression, EXPR_LEFT);
    u16 symbol = E(child, EXPR_LEFT);
    if (CPP_MODE)
        QUEUE_DEFERRED_SYMBOL(symbol);
    if (fresh || !T(E(child, EXPR_TYPE), TYPE_MEMBER_CLASS))
        return expression;
    if (!SYMBOL_ACCESSIBLE(symbol, CURRENT_CLASS_TYPE))
        return REPORT_EXPR_ERROR(MSG_NOT_ACCESSIBLE, FORMAT_SYMBOL(symbol), 0, expression);
    if (!E(child, EXPR_SCOPE_CLASS))
        return REPORT_EXPR_ERROR_PLAIN(MSG_USE_TAKE_ADDRESS, expression);
    u16 result = ALLOC_EXPR_NODE();
    E(result, EXPR_OP) = 0x48;
    u16 type = MAKE_POINTER_TYPE(E(child, EXPR_TYPE), 0x0D, 0);
    E(result, EXPR_TYPE) = type;
    TB(E(result, EXPR_TYPE), TYPE_PTR_MODE) = 0x0B;
    E(result, EXPR_SCOPE_CLASS) = symbol;
    type = S(S(symbol, SYM_OWNER_CLASS), SYM_TYPE);
    u16 offset = GET_BASE_OFFSET(E(child, EXPR_SCOPE_CLASS), type);
    E(result, EXPR_LEFT) = offset;
    if (S(symbol, SYM_VIRTUAL_INDEX)) {
        u16 member = BCC_MEMBER_LOOKUP(type);
        E(result, EXPR_RIGHT) = M(member, MEMB_VALUE);
    } else
        E(result, EXPR_RIGHT) = 0;
    EB(result, EXPR_NODE_FLAGS) |= 1;
    FREE_EXPR_NODE(expression);
    FREE_EXPR_NODE(child);
    return result;
}

/* ---- stage 10c part 7 ---- */

/* a temporary holding expression, for a constant member pointer that must be addressable:
   a temporary symbol whose initializer, when code is still being made or at global scope,
   is queued packed on PENDING_INIT_LIST.  Returns the analysed symbol node */
u16 MAKE_INITIALIZED_TEMP(u16 expression)
{
    u16 symbol = CREATE_TEMP_SYMBOL(E(expression, EXPR_TYPE), 1);
    if (NO_ERRORS_YET || CURRENT_SCOPE == GLOBAL_SCOPE) {
        u16 record = POOL_ALLOC_REUSE(INIT_RECORD_POOL_SEG_P, MINIT_RECSIZE);
        MINIT_W(record, MINIT_NEXT) = PENDING_INIT_LIST;
        PENDING_INIT_LIST = record;
        MINIT_W(record, MINIT_TARGET) = symbol;
        expression = MAKE_LIST_NODE(expression, 0);
        u16 packed = PACK_EXPR_TREE(expression);
        MINIT_W(record, MINIT_EXPR) = packed;
    }
    FREE_EXPR_TREE(expression);
    return ANALYZE_EXPRESSION(MAKE_SYMBOL_NODE(symbol), 0, 0);
}
