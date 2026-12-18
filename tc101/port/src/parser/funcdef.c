/* funcdef.c: from tc101/tcc/src/parser/FUNCDEF.C (overlay ovr080).

   Carried from bc20/port/src/parser/funcdef.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   DECLARE_HIDDEN_RETURN_PARAM, END_FUNCTION_BODY (the same but for names and constants).

   1.01: the type fields by 1.01's names (TYPE_KIND 2, TYPE_ATTRS 4, TYPE_TARGET 8,
   TYPE_PTR_MODE 0Eh). */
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
#include "variadic.h"

#define T(n, o) TYPE_W((n), (o))

#define TB(n, o) TYPE_B((n), (o))

#define SB_(n, o) SYM_B((n), (o))

#define P(n, o) W(MK_FP(FORMAL_POOL_SEG, (n) + (o)))

#define CW(n, o) W(MK_FP(SCOPE_POOL_SEG, (n) + (o)))

/* a function returning a struct gets a hidden first parameter, a far pointer to where the
   result goes, unless the struct is 1, 2 or 4 bytes without a copy constructor (returned
   in registers).  A member pointer counts as the class MEMBER_PTR_CLASS_TYPE */
void DECLARE_HIDDEN_RETURN_PARAM(u16 type, u8 existing)
{
    if (T(type, TYPE_KIND) == 0x0D && TB(type, TYPE_PTR_MODE) == 0x0B)
        type = MEMBER_PTR_CLASS_TYPE;
    u16 size = (u16)TYPE_SIZE(T(type, TYPE_TARGET));
    if ((size == 1 || size == 2 || size == 4) && !(TB(T(type, TYPE_TARGET), TYPE_ATTRS) & 4))
        return;
    u16 pointer = MAKE_POINTER_TYPE(T(type, TYPE_TARGET), 0x0F, 0);
    P(HIDDEN_RETURN_PARAM_RECORD, 2) = pointer;
    DECLARE_PARAMETERS(HIDDEN_RETURN_PARAM_RECORD, existing);
    SB_(CW(CURRENT_SCOPE, 4), SYM_FLAGS) |= 4;
}

#define FUNCTION_NAME_TEXT D(FUNCTION_NAME_TEXT_P)

#define FUNCTION_BODY_DEPTH W(FUNCTION_BODY_DEPTH_P)

#define TREE_ROOT W(BCC_TREE_SPECIAL_P)         /* BCC_TREE_SPECIAL's first word: the function */

/* a function body finished: in C++ destructors for the outer scope's objects and pending
   static initialisers, the body block closed, the function finished
   (FINISH_FUNCTION_STATE), the scope popped and the per-function state cleared */
void END_FUNCTION_BODY(void)
{
    if (CPP_MODE) {
        RELEASE_SCOPE_OBJECTS(CW(CW(CURRENT_SCOPE, 0), 16));
        if (NO_ERRORS_YET)
            FLUSH_PENDING_INITIALIZERS(1);
    }
    APPEND_SCOPE_EXIT_BLOCK();
    FINISH_FUNCTION_STATE();
    POP_SCOPE(0);
    CURRENT_CLASS_TYPE = 0;
    --FUNCTION_BODY_DEPTH;
    TREE_ROOT = 0;
    CTOR_THIS_SYMBOL = 0;
    FUNCTION_NAME_TEXT = 0;
    FNBODY_CLEARED_WORD_A = 0;
    FNBODY_WORD_A = FNBODY_WORD_A_SAVE;
    FNBODY_CLEARED_WORD_B = 0;
    FNBODY_WORD_B = FNBODY_WORD_B_SAVE;
}
