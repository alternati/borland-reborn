/* funcdef.c: from tc101/tcc/src/parser/FUNCDEF.C (overlay ovr080).

   Carried from bc20/port/src/parser/funcdef.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   DECLARE_HIDDEN_RETURN_PARAM, END_FUNCTION_BODY (the same but for names and constants).

   1.01: the type fields by 1.01's names (TYPE_KIND 2, TYPE_ATTRS 4, TYPE_TARGET 8,
   TYPE_PTR_MODE 0Eh).

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BEGIN_FUNCTION_BODY (1.01: 52h bytes of state cleared; main's start-up helpers marked
   from the name and parameter list alone).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   PARSE_KR_PARAMETERS, COMPILE_FUNCTION_DEFINITION, DECLARE_PARAMETERS (1.01's differences in
   the comment above each). */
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

/* ---- stage 10c part 6 ---- */

#define FF_NO_PROTOTYPE 8
#define TA_OLD_STYLE 0x40
#define TA_FAR_ARRAY 0x40
#define TA_CTOR 4
#define TA_PARAM_ENUM 0x20
#define SYF_ASSIGNED 2
#define SYF_REGISTER 8
#define SYF_COMPILER_MADE 0x20
#define SC_EXTERN 2
#define FK_CTOR 3
#define FK_DTOR 4
#define VTABLE_MODE B(VTABLE_MODE_P)
#define PRAGMA_SAVEREGS_PENDING B(PRAGMA_SAVEREGS_PENDING_P)
#define CODE_SEGMENT_ID W(CODE_SEGMENT_ID_P)

/* the parameter declarations between an old-style declarator and the body ("f(a, b) int
   a; char *b; {"): each name must be in the function type's parameter list, its type
   stored there and adjusted as C requires (float to double, a function or array to a
   pointer).  Only register and, with relaxed checks, typedef are allowed as storage
   classes.  Parameters never declared get INT_TYPE.  FF_NO_PROTOTYPE is set.  1.01:
   PARSE_DECLARATOR takes seven parameters (no scratch spec: the frame is 4 bytes shorter);
   the 4-byte C27Spec (-a) is copied whole */
void PARSE_KR_PARAMETERS(u16 function)
{
    /* the locals in the original frame's layout (from BP-18h): the replay maps a window
       around each pointer passed, so their relative places must be kept */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x18);
    farptr modifier2 = v, modifier1 = fp_add(v, 1), declaration = fp_add(v, 2);
    farptr spec = fp_add(v, 6), owner = fp_add(v, 0x0A), scope = fp_add(v, 0x0C), named = fp_add(v, 0x0F);
    farptr name = fp_add(v, 0x10), type = fp_add(v, 0x12), initial = fp_add(v, 0x14), kind = fp_add(v, 0x16);
    UNSET_BYTES(fp_add(spec, 3), 1);        /* the spec pad: PARSE_DECL_SPECIFIERS sets three bytes */
    UNSET_BYTES(fp_add(declaration, 3), 1); /* a copy of it */
    TB(function, TYPE_FUNC_FLAGS) |= FF_NO_PROTOTYPE;
    while (TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P) && (PEEK_TOKEN(), W(TOKEN_TYPE_P)) != TOK_SCOPE) {
        W(initial) = INT_TYPE;
        PARSE_DECL_SPECIFIERS(0, kind, modifier1, modifier2, initial, spec, named);
        if (W(kind) != TOK_NONE && W(kind) != TOK_REGISTER && (!NOT_ANSI_FLAG || W(kind) != TOK_TYPEDEF))
            REPORT_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258, (i32)NAME_TEXT_COPY(TOKEN_NAMES_AT(W(kind))), 0);
        while (TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10) {
            W(declaration) = W(spec);
            W(fp_add(declaration, 2)) = W(fp_add(spec, 2));
            PARSE_DECLARATOR(W(initial), 0, type, name, scope, owner, declaration);
            if (W(owner))
                REPORT_NAME_DIAGNOSTIC(MSG_TYPE_QUALIFIER_MUST, W(name));
            if (!W(name) || W(scope))
                REPORT_CURRENT_TOKEN(MSG_NEED_IDENTIFIER);
            else if (W(kind) == TOK_TYPEDEF)
                DECLARE_TYPEDEF(W(type), W(fp_add(declaration, 2)), W(declaration), W(name));
            else {
                u16 t = W(type);
                if ((EXPR_FLAGS_AT(T(t, TYPE_KIND)) & KF_FLOATING) && (i16)T(t, TYPE_KIND) < TK_DOUBLE)
                    t = DOUBLE_TYPE;
                else if (T(t, TYPE_KIND) == TK_FUNCTION)
                    t = MAKE_POINTER_TYPE(t, 0, 0);
                else if (T(t, TYPE_KIND) == TK_ARRAY)
                    t = MAKE_POINTER_TYPE(T(t, TYPE_TARGET), (TB(t, TYPE_ATTRS) & TA_FAR_ARRAY) ? TK_HUGE_PTR : 0, 0);
                /* the record at offset 0 of the pool ends the list with the name planted
                   in it, so the search always stops; reaching it means "no parameter" */
                FORMAL_W(0, FORMAL_NAME) = W(name);
                u16 parameter = T(function, TYPE_PARAMS);
                while (FORMAL_W(parameter, FORMAL_NAME) != W(name))
                    parameter = FORMAL_W(parameter, FORMAL_NEXT);
                if (!parameter)
                    REPORT_NAME_DIAGNOSTIC(MSG_NOT_PARAMETER, W(name));
                else {
                    if (!FORMAL_W(parameter, FORMAL_TYPE))
                        FORMAL_W(parameter, FORMAL_TYPE) = t;
                    else
                        REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION, W(name));
                    FORMAL_B(parameter, FORMAL_IS_REGISTER) = W(kind) == TOK_REGISTER;
                }
            }
            if (CURRENT_TOKEN == TOK_COMMA) {
                ADVANCE_TOKEN();
                if (!(TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10)) {
                    REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
                    IN_ERROR_RECOVERY = 1;
                    ADVANCE_TOKEN();
                    SKIP_TO_SYNC_TOKEN(TOK_SEMICOLON);
                }
            } else if (CURRENT_TOKEN != TOK_SEMICOLON)
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);
        }
        REQUIRE_TOKEN_BODY(TOK_SEMICOLON, MSG_DECLARATION_MISSING);
    }
    scratch_release(mark);
    for (u16 parameter = T(function, TYPE_PARAMS); parameter; parameter = FORMAL_W(parameter, FORMAL_NEXT))
        if (!FORMAL_W(parameter, FORMAL_TYPE))
            FORMAL_W(parameter, FORMAL_TYPE) = INT_TYPE;
}

/* a function definition whose declarator has just been read.  type the function type;
   owner the class of a member function defined outside its class (else 0); name; category
   (FK_CTOR, FK_DTOR, else ordinary); code the storage class or inline token; flag and
   deferred for BCC_TYPE_NORMALIZE.  A body defined twice is an error.  An inline function's
   body is recorded and compiled later; others now, constructors and destructors through
   their own routines.  After a syntax error in the body, tokens are skipped up to something
   that can start a declaration.  1.01: the type fields by 1.01's names; the static-member
   message MSG_STORAGE_CLASS_NOT_258 (2.0's 102h) */
void COMPILE_FUNCTION_DEFINITION(u16 type, u16 owner, u16 name, u16 category, u16 code, u8 flag, u8 deferred)
{
    u16 saved_pool = PARAM_SCOPE_MARK;
    if (TB(type, TYPE_ATTRS) & TA_OLD_STYLE) {
        PARSE_KR_PARAMETERS(type);
        if (CURRENT_TOKEN != TOK_LBRACE) {
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
            IN_ERROR_RECOVERY = 1;
            do {
                SKIP_TO_SYNC_TOKEN(TOK_LBRACE);
                if (CURRENT_TOKEN == TOK_SEMICOLON)
                    ADVANCE_TOKEN();
            } while (CURRENT_TOKEN == TOK_SEMICOLON);
        }
    }
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(6);        /* category, symbol, valid */
    farptr p_category = v, p_symbol = fp_add(v, 2), p_valid = fp_add(v, 4);
    W(p_category) = category;
    CURRENT_CLASS_TYPE = owner;
    if (owner && !deferred)
        BCC_TYPE_NORMALIZE(owner, type, name, p_category, flag);
    category = W(p_category);
    u16 symbol;
    if (!CURRENT_CLASS_TYPE)
        symbol = 0;
    else {
        if (code == TOK_STATIC && !INLINE_FUNCTION_STACK)
            REPORT_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258, (i32)C27_STATIC_TEXT_P, 0);
        symbol = TYPE_BUILD(CURRENT_CLASS_TYPE, type, name, category);
    }
    if (!symbol) {
        W(p_symbol) = symbol;
        DECLARE_FUNCTION(type, name, category, code, p_symbol, p_valid);
        symbol = W(p_symbol);
    }
    scratch_release(mark);
    if (SB_(symbol, SYM_FLAGS) & SYF_ASSIGNED)
        REPORT_CURRENT_TOKEN(MSG_BODY_HAS_ALREADY_BEEN);
    W(DIAG_NAME_BUFFER_P) = 0;
    FUNCTION_NAME_TEXT = NAME_TEXT_COPY(SYM_W(symbol, SYM_NAME));
    if (NO_ERRORS_YET && PRAGMA_SAVEREGS_PENDING) {
        TB(type, TYPE_FUNC_FLAGS) |= 0x20;
        PRAGMA_SAVEREGS_PENDING = 0;
    }
    SB_(symbol, SYM_FLAGS) |= 3;
    if ((SB_(symbol, SYM_STORAGE_CLASS) >> 3) == SC_EXTERN)
        SB_(symbol, SYM_STORAGE_CLASS) = (SB_(symbol, SYM_STORAGE_CLASS) & 7) | 8;
    if (code == TOK_INLINE) {
        if (SB_(symbol, SYM_FLAGS) & SYF_USED)
            REPORT_CURRENT_TOKEN(MSG_FUNCTION_DEFINED);
        RECORD_INLINE_BODY(symbol);
        COMPILE_INLINE_BODY(symbol, 0);
    } else {
        if (NO_ERRORS_YET) {
            u16 prepared = PREPARE_SYMBOL(symbol);
            if (VTABLE_MODE != 3 || (u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(prepared)) == 0xFFFF)
                CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(prepared), A16(CODE_SEGMENT_ID));
        }
        BEGIN_FUNCTION_BODY(symbol, type);
        SCOPE_W(CURRENT_SCOPE, SCOPE_NEST_LEVEL) = BLOCK_NEST_LEVEL + 1;
        if (!CURRENT_CLASS_TYPE) {
            if (category == FK_CTOR && CURRENT_TOKEN == TOK_COLON)
                while (CURRENT_TOKEN != TOK_LBRACE && CURRENT_TOKEN != TOK_EOF)
                    ADVANCE_TOKEN();
            PARSE_FUNCTION_BODY();
        } else if (category == FK_CTOR)
            COMPILE_CONSTRUCTOR();
        else if (category == FK_DTOR)
            COMPILE_DESTRUCTOR();
        else
            PARSE_FUNCTION_BODY();
        END_FUNCTION_BODY();
        if (CURRENT_TOKEN == TOK_RBRACE)
            ADVANCE_TOKEN();
        else {
            REPORT_CURRENT_TOKEN(MSG_COMPOUND_STATEMENT);
            IN_ERROR_RECOVERY = 1;
            while (!(TYPE_FLAGS_AT(CURRENT_TOKEN) & 8) && !(TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10) && CURRENT_TOKEN != TOK_EOF)
                ADVANCE_TOKEN();
        }
    }
    PARAM_SCOPE_MARK_AUX = 0;
    PARAM_SCOPE_MARK = saved_pool;
    FUNCTION_NAME_TEXT = 0;
}

/* each parameter of the list declared a local of the function scope (storage class 6).
   In C a parameter without a name is an error.  In C++ a parameter of a class type with a
   copy constructor is passed by address: a pointer type and SYF_COMPILER_MADE.  #pragma
   argsused (or a compiler-added parameter) marks them used.  existing nonzero skips
   REGISTER_SYMBOL_VARIABLE.  The members of an anonymous union parameter go into the scope
   too.  1.01: that union's member list is in its own type record (TAG_MEMBERS; 2.0 went
   through the tag body) */
void DECLARE_PARAMETERS(u16 parameter, u8 existing)
{
    i16 position = 0;
    for (; parameter; parameter = FORMAL_W(parameter, FORMAL_NEXT)) {
        ++position;
        if (!CPP_MODE && !FORMAL_W(parameter, FORMAL_NAME))
            REPORT_DIAGNOSTIC(MSG_PARAMETER_D_MISSING, position, 0);
        u16 symbol = BCC_TYPE_CREATE(FORMAL_W(parameter, FORMAL_NAME), 5);
        SB_(symbol, SYM_FLAGS) |= SYF_ASSIGNED;
        if (PRAGMA_ARGSUSED_PENDING || (CPP_MODE && FORMAL_B(parameter, FORMAL_IMPLICIT)))
            SB_(symbol, SYM_FLAGS) |= SYF_USED;
        u16 ftype = FORMAL_W(parameter, FORMAL_TYPE);
        if (CPP_MODE && (EXPR_FLAGS_AT(T(ftype, TYPE_KIND)) & KF_STRUCT) && (TB(ftype, TYPE_ATTRS) & TA_CTOR)) {
            u16 pointer = MAKE_POINTER_TYPE(FORMAL_W(parameter, FORMAL_TYPE), 0, 1);
            SYM_W(symbol, SYM_TYPE) = pointer;
            SB_(symbol, SYM_FLAGS) |= SYF_COMPILER_MADE;
        } else
            SYM_W(symbol, SYM_TYPE) = FORMAL_W(parameter, FORMAL_TYPE);
        SB_(symbol, SYM_STORAGE_CLASS) = (SB_(symbol, SYM_STORAGE_CLASS) & 7) | 0x30;
        SYM_W(symbol, SYM_STORAGE) = 0;
        if (FORMAL_B(parameter, FORMAL_IS_REGISTER))
            SB_(symbol, SYM_FLAGS) |= SYF_REGISTER;
        if (!existing)
            REGISTER_SYMBOL_VARIABLE(symbol);
        u16 type = FORMAL_W(parameter, FORMAL_TYPE);
        while (EXPR_FLAGS_AT(T(type, TYPE_KIND)) & KF_PTR_OR_SEG)
            type = T(type, TYPE_TARGET);
        if (T(type, TYPE_KIND) == TK_ENUM && (TB(type, TYPE_ATTRS) & TA_PARAM_ENUM))
            for (symbol = T(type, TAG_MEMBERS); symbol; symbol = SYM_W(symbol, SYM_NEXT_ENUMERATOR)) {
                SYM_W(symbol, SYM_NEXT) = SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES);
                SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES) = symbol;
            }
    }
}
