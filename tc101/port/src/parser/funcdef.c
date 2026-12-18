/* funcdef.c: from tc101/tcc/src/parser/FUNCDEF.C (overlay ovr080).

   Carried from bc20/port/src/parser/funcdef.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   DECLARE_HIDDEN_RETURN_PARAM, END_FUNCTION_BODY (the same but for names and constants).

   1.01: the type fields by 1.01's names (TYPE_KIND 2, TYPE_ATTRS 4, TYPE_TARGET 8,
   TYPE_PTR_MODE 0Eh).

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BEGIN_FUNCTION_BODY (1.01: 52h bytes of state cleared; main's start-up helpers marked
   from the name and parameter list alone). */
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

/* ---- stage 10c part 5 ---- */

#define PRAGMA_ARGSUSED_PENDING B(PRAGMA_ARGSUSED_PENDING_P)
#define FUNCTION_DEF_POSITION D(FUNCTION_DEF_POSITION_P)
#define LOOP_CONTEXT W(LOOP_CONTEXT_P)
#define RETURN_FORM_SEEN W(RETURN_FORM_SEEN_P)
#define SYF_USED 4
#define PTM_MEMBER 0x0B
#define TREE_STATE_SIZE 0x52    /* BCC_TREE_SPECIAL's structure in 1.01 (2.0: 80) */

/* the body of function symbol owner of type function begun: the per-function state
   cleared (the definition's file, line and position kept), the function's scope opened,
   the parameters declared, and for main with parameters the start-up helpers
   SETARGV_SYMBOL (and SETENVP_SYMBOL with three) marked used.  1.01 clears 52h bytes of
   state and tests only main's name and parameter list (2.0 also symbol flag 10h and
   Windows mode) */
void BEGIN_FUNCTION_BODY(u16 owner, u16 function)
{
    u16 saved_file = CURRENT_SOURCE_FILE, saved_line = FUNCTION_DEF_LINE;
    u32 saved_expression = FUNCTION_DEF_POSITION;
    RTL_MEMSET(BCC_TREE_SPECIAL_P, 0, TREE_STATE_SIZE);
    ++FUNCTION_BODY_DEPTH;
    CURRENT_SOURCE_FILE = saved_file;
    FUNCTION_DEF_LINE = saved_line;
    FUNCTION_DEF_POSITION = saved_expression;
    TREE_ROOT = owner;
    LOOP_NEST_FACTOR = 1;
    CURRENT_FUNCTION_TYPE = function;
    if (CPP_MODE) {
        SWITCH_STATE_SCOPE = SCOPE_W(GLOBAL_SCOPE, SCOPE_TEMPS);
        LOOP_CONTEXT = SCOPE_W(GLOBAL_SCOPE, SCOPE_TEMPS);
        LOOP_BREAK_SCOPE = SCOPE_W(GLOBAL_SCOPE, SCOPE_TEMPS);
        for (u16 entry = CACHE_HEAD; entry; entry = FNCACHE_W(entry, FNCACHE_NEXT))
            if (FNCACHE_W(entry, FNCACHE_FUNCTION) == TREE_ROOT) {
                RETURN_FORM_SEEN = FNCACHE_W(entry, FNCACHE_LIST);
                break;
            }
    }
    STMT_NO_GOTO_OR_LABEL_FLAG = 1;
    LOOP_NEST_FACTOR = 1;
    FNBODY_WORD_A_SAVE = FNBODY_WORD_A;
    FNBODY_WORD_B_SAVE = FNBODY_WORD_B;
    START_FUNCTION_STATE();
    PUSH_SCOPE(1);
    BCC_TREE_LINK = CURRENT_SCOPE;
    APPEND_SCOPE_ENTER_BLOCK();
    u16 type = TYPE_W(function, TYPE_TARGET);
    if ((EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_STRUCT) ||
        ((EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_PTR_OR_SEG) && TYPE_W(TYPE_W(type, TYPE_TARGET), TYPE_KIND) == TK_FUNCTION &&
         TYPE_W(type, TYPE_KIND) == TK_NEAR_PTR && TYPE_B(type, TYPE_PTR_MODE) == PTM_MEMBER))
        DECLARE_HIDDEN_RETURN_PARAM(function, 0);
    DECLARE_PARAMETERS(TYPE_W(function, TYPE_PARAMS), 0);
    if (SYM_W(owner, SYM_NAME) == MAIN_SYMBOL && TYPE_W(function, TYPE_PARAMS)) {
        SYM_B(SETARGV_SYMBOL, SYM_FLAGS) |= SYF_USED;
        if (FORMAL_W(FORMAL_W(TYPE_W(function, TYPE_PARAMS), FORMAL_NEXT), FORMAL_NEXT))
            SYM_B(SETENVP_SYMBOL, SYM_FLAGS) |= SYF_USED;
    }
    PRAGMA_ARGSUSED_PENDING = 0;
}
