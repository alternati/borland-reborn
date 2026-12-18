/* extdecl.c: from tc101/tcc/src/parser/EXTDECL.C (overlay ovr053): the top level of the C++
   front end's parse (which also compiles C when CPP_MODE is clear).  C0RELINK moves a
   block-scope extern's symbol from its name's head list into the current scope's list.

   Carried from bc20/port/src/parser/extdecl.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): C0RELINK (1.01's source naming fields and constants that 2.0's wrote
   as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PARSE_EXTERNAL_DECLARATIONS (the same but for names and constants).

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   C0LINKAGE, C0SELECT, C0UNLINK, DECLARE_FUNCTION, DECLARE_TYPEDEF,
   MERGE_FUNCTION_DECLARATION, PARSE_DECL_INITIALIZER, SET_FUNCTION_SYMBOL_TYPE.  1.01:
   SYM_FUNC_FLAGS is a byte; main is checked inside a class too; MERGE_FUNCTION_DECLARATION
   makes no new symbol for a non-function of the same name and has no default-argument
   check; DECLARE_TYPEDEF stores the attributes for pointer types too and copies the 4-byte
   structure whole (its high word passed whole); PARSE_DECL_INITIALIZER has no "array
   variable is near" check. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

#define HEAD(n) NAME_W((n), 0)

/* moves symbol input from the head list of its name into the current scope's name list,
   unless the current scope is the file scope; also sets its name-space kind to 1.  Used
   in C when a block-scope extern refers to a symbol found elsewhere */
void C0RELINK(u16 input)
{
    u16 record = input;
    SYM_B(record, SYM_STORAGE_CLASS) = (SYM_B(record, SYM_STORAGE_CLASS) & 0xF8) | 1;
    if (SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES) != GLOBAL_SCOPE_NAMES) {
        u16 current = HEAD(SYM_W(record, SYM_NAME));
        u16 previous = 0;
        while (current != record) {
            previous = current;
            current = SYM_W(current, SYM_NEXT);
        }
        if (!previous)
            HEAD(SYM_W(record, SYM_NAME)) = SYM_W(record, SYM_NEXT);
        else
            SYM_W(previous, SYM_NEXT) = SYM_W(record, SYM_NEXT);
        SYM_W(record, SYM_NEXT) = SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES);
        SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES) = record;
    }
}


#define TOKEN_TYPE W(TOKEN_TYPE_P)

static u16 peek_kind(void)
{
    PEEK_TOKEN();
    return TOKEN_TYPE;
}

/* the whole compilation unit.  An empty file is an error unless checks are relaxed; stray
   semicolons are skipped */
void PARSE_EXTERNAL_DECLARATIONS(void)
{
    INIT_PARSER();
    if (CURRENT_TOKEN == 0 && !NOT_ANSI_FLAG)
        REPORT_CURRENT_TOKEN(MSG_FILE_MUST_CONTAIN);
    while (CURRENT_TOKEN != 0) {
        while ((NOT_ANSI_FLAG || CPP_MODE) && CURRENT_TOKEN == TOK_SEMICOLON)
            ADVANCE_TOKEN();
        if (CURRENT_TOKEN == 0)
            break;
        if (CURRENT_TOKEN == TOK_EXTERN && peek_kind() == 0x34) {
            ADVANCE_TOKEN();
            C0LINKAGE();
            if (CURRENT_TOKEN == TOK_LBRACE)
                ADVANCE_TOKEN();
            else {
                if (CURRENT_TOKEN != TOK_LBRACE && CURRENT_TOKEN != 0)
                    C0DECL();
                C0UNLINK();
            }
        } else if (CURRENT_TOKEN == TOK_RBRACE) {
            C0UNLINK();
            ADVANCE_TOKEN();
        } else if (CURRENT_TOKEN != TOK_LBRACE && CURRENT_TOKEN != 0)
            C0DECL();
        else {
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
            IN_ERROR_RECOVERY = 1;
            ADVANCE_TOKEN();
            SKIP_TO_SYNC_TOKEN(TOK_EXTERN);
        }
    }
    if (CPP_MODE)
        PROCESS_DEFERRED_DECLS();
    CHECK_FILE_SYMBOLS();
}

/* ---- stage 10c part 5 ---- */

/* the end of a linkage specification: pops CURRENT_LINKAGE */
void C0UNLINK(void)
{
    if (LINKAGE_STACK == 0)
        REPORT_CURRENT_TOKEN(MSG_UNEXPECTED);
    else {
        u16 entry = LINKAGE_STACK;
        LINKAGE_STACK = LINKSTK_W(entry, LINKSTK_NEXT);
        CURRENT_LINKAGE = LINKSTK_W(entry, LINKSTK_SAVED_LINKAGE);
        POOL_FREE_ITEM(LINKAGE_STACK_POOL_SEG_P, entry);
    }
}

/* ---- stage 10c part 5 ---- */

/* from SYMKIND.H */
#define SC_EXTERN 2
#define SC_STATIC 3
#define SC_TYPEDEF 8
#define SC_TAG 11
#define SYF_PASCAL 0x40
#define SYF_FAR 0x80
#define FF_FAR 1
#define CC_PASCAL 2

#define STORAGE(r) (SYM_B((r), SYM_STORAGE_CLASS) >> 3)
#define SET_STORAGE(r, k) (SYM_B((r), SYM_STORAGE_CLASS) = (SYM_B((r), SYM_STORAGE_CLASS) & 7) | (((k) & 0x1F) << 3))

/* gives function symbol record its type and storage class (static for static or inline,
   else extern), its pascal and far symbol flags, and in C++ its inline kind, linkage and
   function kind (scope).  main gets linkage 2 and must return int (relaxed checks allow
   void).  1.01 tests main inside a class too (2.0 only outside one) */
void SET_FUNCTION_SYMBOL_TYPE(u16 record, u16 scope, u16 type, u16 token)
{
    SYM_W(record, SYM_TYPE) = type;
    SET_STORAGE(record, (token == TOK_STATIC || token == TOK_INLINE) ? SC_STATIC : SC_EXTERN);
    if (TYPE_B(type, TYPE_CALL_CONV) == CC_PASCAL)
        SYM_B(record, SYM_FLAGS) |= SYF_PASCAL;
    if (TYPE_B(type, TYPE_FUNC_FLAGS) & FF_FAR)
        SYM_B(record, SYM_FLAGS) |= SYF_FAR;
    if (CPP_MODE) {
        SYM_W(record, SYM_VIRTUAL_INDEX) = 0;
        SYM_B(record, SYM_INLINE_ACCESS) = (SYM_B(record, SYM_INLINE_ACCESS) & 0xFC) | ((token == TOK_INLINE) ? 1 : 0);
        SYM_W(record, SYM_LINKAGE) = (CURRENT_LINKAGE == 0) ? 1 : CURRENT_LINKAGE;
        SYM_W(record, SYM_FUNC_KIND) = scope;
    }
    if (SYM_W(record, SYM_NAME) == MAIN_SYMBOL) {
        if (CPP_MODE)
            SYM_W(record, SYM_LINKAGE) = 2;
        if (NOT_ANSI_FLAG == 0 || TYPE_W(TYPE_W(type, TYPE_TARGET), TYPE_KIND) != TK_VOID) {
            if (!TYPES_COMPATIBLE(TYPE_W(type, TYPE_TARGET), INT_TYPE, 1))
                REPORT_CURRENT_TOKEN(MSG_MAIN_MUST_HAVE_RETURN);
        }
    }
}

/* declares function name with type (no body).  The storage class must be extern, static
   or inline (none and overload mean extern).  In C++ a declaration with another signature
   becomes a new overload chained through SYM_NEXT_OVERLOAD.  *result gets the symbol,
   *created 1 if it is new.  1.01's SYM_FUNC_FLAGS is a byte (2.0 a word) */
void DECLARE_FUNCTION(u16 type, u16 name, u16 scope, u16 token, farptr result, farptr created)
{
    /* the original frame: changed, then record */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(4);
    farptr record = v, changed = fp_add(v, 3);
    UNSET_BYTES(changed, 1);    /* MERGE_FUNCTION_DECLARATION may read it before anything sets it */
    if (token == TOK_NONE || token == TOK_OVERLOAD)
        token = TOK_EXTERN;
    if (token != TOK_EXTERN && token != TOK_STATIC && token != TOK_INLINE)
        REPORT_NAME_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_131, TOKEN_NAMES_AT(token));
    C0SELECT(name, token, 6, record, created);
    u16 previous = B(created) ? 0 : W(record);
    MERGE_FUNCTION_DECLARATION(scope, type, record, previous, token, changed);
    if (CPP_MODE) {
        if (SYM_W(W(record), SYM_TYPE) == 0) {
            SET_FUNCTION_SYMBOL_TYPE(W(record), scope, type, token);
            B(changed) = 1;
        } else if (B(changed)) {
            W(record) = ALLOC_SYMBOL_ENTRY(name, 6);
            SET_FUNCTION_SYMBOL_TYPE(W(record), scope, type, token);
            SYM_W(W(record), SYM_NEXT_OVERLOAD) = SYM_W(previous, SYM_NEXT_OVERLOAD);
            SYM_W(previous, SYM_NEXT_OVERLOAD) = W(record);
        }
    }
    SYM_B(W(record), SYM_FUNC_FLAGS) |= 0x80;
    W(result) = W(record);
    scratch_release(mark);
}

/* declares typedef name for type in the current scope.  An unnamed struct takes the
   typedef name as its own in C++.  A typedef repeating an identical earlier one is
   accepted.  The declaration attributes (storage low byte, calling high byte, qualifier)
   go to the symbol's storage word; 1.01 stores them for pointer types too (2.0 there took
   EXPR_TEMP2's), and its struct type records hold the tag fields themselves.  Under -a the
   structure is 4 bytes and is copied whole: high is the qualifier and the caller's pad
   byte, which lands at SYM_STORAGE+3 */
void DECLARE_TYPEDEF(u16 type, u16 high, u16 low, u16 name)
{
    u16 record = FIND_NAME_IN_LIST(name, SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
    if (CPP_MODE && record == 0)
        record = FIND_NAME_IN_LIST(name, SCOPE_W(CURRENT_SCOPE, SCOPE_TAGS));
    if (record == 0) {
        record = BCC_TYPE_CREATE(name, 1);
        SYM_W(record, SYM_TYPE) = type;
        SET_STORAGE(record, SC_TYPEDEF);
        if (CPP_MODE && (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_STRUCT) &&
            SYM_W(TYPE_W(type, TAG_SYMBOL), SYM_NAME) == 0)
            SYM_W(TYPE_W(type, TAG_SYMBOL), SYM_NAME) = name;
    } else if ((STORAGE(record) != SC_TYPEDEF && (STORAGE(record) != SC_TAG || !CPP_MODE)) ||
               !TYPES_COMPATIBLE(SYM_W(record, SYM_TYPE), type, 0))
        REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION, name);
    farptr p = MK_FP(SYMBOL_POOL_SEG, record + SYM_STORAGE);
    B(p) = (u8)low;
    B(fp_add(p, 1)) = (u8)(low >> 8);
    W(fp_add(p, 2)) = high;
}

/* extern "C" (or "C++"): pushes CURRENT_LINKAGE and sets it from the string literal just
   read (1 C++, 2 C; any other name is an error and gives 0) */
void C0LINKAGE(void)
{
    u16 mark = scratch_mark();
    farptr text = scratch_alloc(10);
    u16 index = 0;
    u16 entry = POOL_ALLOC_REUSE(LINKAGE_STACK_POOL_SEG_P, LINKSTK_RECSIZE);
    LINKSTK_W(entry, LINKSTK_SAVED_LINKAGE) = CURRENT_LINKAGE;
    LINKSTK_W(entry, LINKSTK_NEXT) = LINKAGE_STACK;
    LINKAGE_STACK = entry;
    farptr p = text;
    i16 c;
    while ((c = NEXT_LITERAL_CHAR(index++)) != -1)
        if (FP_OFF(p) < FP_OFF(text) + 9) {
            B(p) = (u8)c;
            p = fp_add(p, 1);
        }
    B(p) = 0;
    if (!COMPARE_NAME(text, STR_C_7_P))
        CURRENT_LINKAGE = 1;
    else if (!COMPARE_NAME(text, STR_C_8_P))
        CURRENT_LINKAGE = 2;
    else {
        CURRENT_LINKAGE = 0;
        REPORT_CURRENT_TOKEN(MSG_UNKNOWN_LANGUAGE_MUST);
    }
    ADVANCE_TOKEN();
    scratch_release(mark);
}

#define SC_CONSTANT 9
#define TA_REFERENCE 0x20

/* the initializer of variable record of type: a constant through PARSE_CONST_INITIALIZER,
   a reference through INIT_REFERENCE, a class object needing construction (defining)
   through INIT_CLASS_OBJECT, a scalar written "x(value)" or "= value" through
   PARSE_SCALAR_INITIALIZER, aggregates through INIT_DECLARATOR.  1.01 has no "array
   variable is near" check after an unsized array (2.0's, with automatic far data) */
void PARSE_DECL_INITIALIZER(u8 defining, u16 type, u16 record)
{
    u16 current_type = type, current_record = record;
    if (STORAGE(current_record) == SC_CONSTANT) {
        REQUIRE_TOKEN_BODY(TOK_ASSIGN, MSG_EQUALS_EXPECTED);
        PARSE_CONST_INITIALIZER(current_record, current_type);
    } else if ((EXPR_FLAGS_AT(TYPE_W(current_type, TYPE_KIND)) & KF_PTR_OR_SEG) && (TYPE_B(current_type, TYPE_ATTRS) & TA_REFERENCE))
        INIT_REFERENCE(current_record, current_type);
    else if (defining)
        INIT_CLASS_OBJECT(current_record, current_type);
    else {
        if (CURRENT_TOKEN == TOK_LPAREN && (EXPR_FLAGS_AT(TYPE_W(current_type, TYPE_KIND)) & KF_SCALAR)) {
            PARSE_SCALAR_INITIALIZER(current_record, current_type);
            return;
        }
        REQUIRE_TOKEN_BODY(TOK_ASSIGN, MSG_EQUALS_EXPECTED);
        if ((EXPR_FLAGS_AT(TYPE_W(current_type, TYPE_KIND)) & KF_SCALAR) ||
            (CPP_MODE && TYPE_W(current_type, TYPE_KIND) != TK_ARRAY && CURRENT_TOKEN != TOK_LBRACE))
            PARSE_SCALAR_INITIALIZER(current_record, current_type);
        else
            INIT_DECLARATOR(current_record, current_type);
    }
}

#define SC_LOCAL_STATIC 4
#define SC_AUTO 5
#define SC_GLOBAL 1
#define SC_INTRINSIC 10
#define TA_CTOR 4
#define TA_CONST 1
#define FF_NO_PROTOTYPE 8
#define FK_ORDINARY 0
#define SYF_ASSIGNED 2

/* checks a function declaration against an earlier one (previous, 0 if none).  First the
   return type (no arrays or functions, no abstract class in C++).  In C++ an earlier
   function goes to BCC_TYPE_MATCH, which decides between redeclaration and a new overload
   (*changed).  In C the newer prototype replaces an old-style declaration and the types
   must be compatible.  A non-function of the same name is a multiple declaration.  1.01
   makes no new symbol for a non-function of the same name and does not check that default
   arguments are all at the end (2.0 does both) */
void MERGE_FUNCTION_DECLARATION(u16 scope, u16 type, farptr selected, u16 previous, u16 token, farptr changed)
{
    u16 old_record = previous;
    u8 special = (TYPE_B(type, TYPE_FUNC_FLAGS) & FF_NO_PROTOTYPE) != 0;
    u16 target_type = TYPE_W(type, TYPE_TARGET);
    if (TYPE_W(target_type, TYPE_KIND) == TK_ARRAY || TYPE_W(target_type, TYPE_KIND) == TK_FUNCTION)
        REPORT_CURRENT_TOKEN(MSG_FUNCTIONS_CANNOT);
    else if (CPP_MODE && (EXPR_FLAGS_AT(TYPE_W(target_type, TYPE_KIND)) & KF_STRUCT) &&
             (TYPE_B(target_type, TAG_CLASS_FLAGS) & TAGF_ABSTRACT))
        REPORT_DIAGNOSTIC(MSG_CANNOT_CREATE_VARIABLE, CLASS_NAME_OF_TYPE(target_type), 0);

    if (W(selected) != old_record)
        SET_FUNCTION_SYMBOL_TYPE(W(selected), scope, type, token);
    if (CPP_MODE && SYM_W(W(selected), SYM_FUNC_KIND) != FK_ORDINARY)
        BCC_TYPE_VALIDATE(W(selected), type);

    if (old_record == 0) {
        B(changed) = 0;
        return;
    }
    u16 previous_type = SYM_W(old_record, SYM_TYPE);
    if (old_record == EMIT_INTRINSIC_SYMBOL) {
        B(changed) = 0;
        return;
    }
    if (previous_type == 0 && STORAGE(old_record) == SC_INTRINSIC) {
        SYM_W(old_record, SYM_TYPE) = type;
        B(changed) = 0;
        return;
    }
    if (TYPE_W(previous_type, TYPE_KIND) == TK_FUNCTION) {
        if (CPP_MODE) {
            BCC_TYPE_MATCH(old_record, type, CURRENT_LINKAGE, selected, changed);
            return;
        }
        B(changed) = 0;
        if (!special && !(SYM_B(old_record, SYM_FLAGS) & SYF_ASSIGNED) && CURRENT_SCOPE == GLOBAL_SCOPE)
            SYM_W(old_record, SYM_TYPE) = type;
        if (!TYPES_COMPATIBLE(type, previous_type, 0))
            REPORT_NAME_DIAGNOSTIC(MSG_TYPE_MISMATCH, SYM_W(old_record, SYM_NAME));
        return;
    }
    REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION, SYM_W(old_record, SYM_NAME));
}

/* finds or creates the symbol for a declaration of name in the current scope.  token is
   the storage-class token, declaration the kind declared (6 a function, 5 a variable, 3
   or 4 a constant).  An existing symbol is reused when the redeclaration is legal, with
   the "previously declared" diagnostics; otherwise a new one is made with the storage
   class from token, declaration and scope.  *selected gets the symbol, *created 1 if new */
void C0SELECT(u16 name, u16 token, u16 declaration, farptr selected, farptr created)
{
    u16 context = SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES);
    u16 record;
    if (CPP_MODE) {
        record = FIND_NAME_IN_LIST(name, SCOPE_W(CURRENT_SCOPE, SCOPE_TAGS));
        if (record && (EXPR_FLAGS_AT(TYPE_W(SYM_W(record, SYM_TYPE), TYPE_KIND)) & KF_STRUCT) &&
            (TYPE_B(SYM_W(record, SYM_TYPE), TYPE_ATTRS) & TA_CTOR) && declaration == 0)
            REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION, name);
    }
    record = FIND_NAME_IN_LIST(name, context);
    if (!CPP_MODE && !record && (declaration == 6 || token == TOK_EXTERN || (context == GLOBAL_SCOPE_NAMES && token == TOK_NONE))) {
        record = C0FIND(name, 1);
        if (!record) {
            record = C0FIND(name, 0);
            if (record)
                C0RELINK(record);
        }
    }
    if (record) {
        i16 kind = STORAGE(record);
        if (token == TOK_STATIC) {
            if (!CPP_MODE && kind != SC_STATIC && SYM_W(record, SYM_TYPE) != 0) {
                if (NOT_ANSI_FLAG)
                    SET_STORAGE(record, SC_STATIC);
                else
                    REPORT_NAME_DIAGNOSTIC(MSG_WAS_PREVIOUSLY_138, name);
            }
        } else if ((context == GLOBAL_SCOPE_NAMES && (kind == SC_GLOBAL || kind == SC_EXTERN)) || declaration == 6 || token == TOK_EXTERN) {
            if (declaration == 4 || declaration == 3) {
                declaration = 5;
                token = kind == SC_GLOBAL ? TOK_NONE : TOK_EXTERN;
            }
            if (token == TOK_STATIC && (kind == SC_GLOBAL || kind == SC_EXTERN) &&
                (CPP_MODE == 0 || (TYPE_B(SYM_W(record, SYM_TYPE), TYPE_ATTRS) & TA_CONST) == 0)) {
                REPORT_NAME_DIAGNOSTIC(MSG_DECLARED_BOTH_EXTERNAL, name);
                SET_STORAGE(record, SC_STATIC);
            }
        } else if (token != TOK_AUTO || kind != SC_AUTO || SYM_W(record, SYM_STORAGE) != 0)
            record = 0;
    }
    if (!record) {
        B(created) = 1;
        record = BCC_TYPE_CREATE(name, declaration);
        u16 new_kind = SC_AUTO;
        if (declaration == 3 || declaration == 4)
            new_kind = SC_CONSTANT;
        else if (token == TOK_STATIC && declaration != 6 && context != GLOBAL_SCOPE_NAMES)
            new_kind = SC_LOCAL_STATIC;
        else if (token == TOK_STATIC || token == TOK_INLINE)
            new_kind = SC_STATIC;
        else if (token == TOK_EXTERN || declaration == 6)
            new_kind = SC_EXTERN;
        else if (context == GLOBAL_SCOPE_NAMES)
            new_kind = SC_GLOBAL;
        if (new_kind < SC_AUTO)
            C0MARK(1);
        SET_STORAGE(record, new_kind);
    } else
        B(created) = 0;
    W(selected) = record;
}
