/* lowerexp.c: from tc101/tcc/src/expr/LOWEREXP.C (overlay ovr095).

   Carried from bc20/port/src/expr/lowerexp.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   MAKE_STEP_CONSTANT (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#include "stack.h"
#include "fields.h"
#include "token.h"

#define REAL_ONE_P DSPTR(0x09B7)      /* the 10-byte real 1.0 (symbols.tsv) */

/* what ++ and -- add: 1.0 for floating types, the target's size for pointers (a long for
   huge pointers), 1 otherwise */
u16 MAKE_STEP_CONSTANT(u16 type)
{
    if (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & 2)
        return MAKE_REAL_CONSTANT(type, REAL_ONE_P);
    if (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & 0x14)
        return MAKE_INT_CONSTANT(TYPE_W(type, TYPE_KIND) == TK_HUGE_PTR ? LONG_TYPE : INT_TYPE,
                                 TYPE_SIZE(TYPE_W(type, TYPE_TARGET)));
    return MAKE_INT_CONSTANT(type, 1);
}
