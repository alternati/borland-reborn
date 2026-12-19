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
   variable is near" check.

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it: C0DECL,
   DECLARE_VARIABLE (1.01's differences in the comment above each). */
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
    /* MERGE_FUNCTION_DECLARATION leaves it unset after a multiple declaration (a function
       defined over a variable of the same name); the original then decides on its stack
       garbage, nonzero in every recorded call (a new overload record).  The port gives it
       the scratch fill (stage 10c part 6: once more of the parser ran natively, the
       scratch there held a 0 left by an earlier translation) */
    B(changed) = 0xF4;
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

/* ---- stage 10c part 6 ---- */

#define TA_OLD_STYLE 0x40
#define FUNCTION_DEF_POSITION D(FUNCTION_DEF_POSITION_P)


/* the 4-byte DeclarationAttributes (-a: storage, calling, qualifier and a pad byte),
   copied whole as TC++ 1.01 copies a structure */
static void copy4(farptr to, farptr from)
{
    W(to) = W(from);
    W(fp_add(to, 2)) = W(fp_add(from, 2));
}

/* one external declaration (or an asm statement at file level).  A declaration without
   declarators ("struct S { ... };") goes to BCC_TYPE_RELATION in C++, and in C must at
   least name a tag.  The position of each declarator is saved first, because a function
   definition needs the line where it started.  Errors set IN_ERROR_RECOVERY and skip to a
   synchronising token.  1.01: PARSE_DECLARATOR takes seven parameters (no `extra`, so the
   frame is 4 bytes shorter and friend_flag and virtual_flag sit right below current); a
   struct type record holds its tag symbol itself (TAG_SYMBOL); the strings "friend" and
   "virtual" are TCC.EXE's DS:06B0 and 06B7 */
void C0DECL(void)
{
    /* the original frame from BP-24h (offsets in the block are 24h less the BP offset) */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x24);
    farptr virtual_flag = fp_add(v, 0x08), friend_flag = fp_add(v, 0x09);
    farptr current = fp_add(v, 0x0A), attributes = fp_add(v, 0x0E), created = fp_add(v, 0x12);
    farptr specified = fp_add(v, 0x15), record = fp_add(v, 0x16), context = fp_add(v, 0x18);
    farptr scope = fp_add(v, 0x1A), name = fp_add(v, 0x1C), base = fp_add(v, 0x1E);
    farptr type = fp_add(v, 0x20), token = fp_add(v, 0x22);
    u16 saved_context = CURRENT_CLASS_TYPE;
    if (CURRENT_TOKEN == TOK_ASM) {
        PARSE_ASM_STATEMENT();
        TOKEN_TYPE = TOK_NONE;
        ADVANCE_TOKEN();
        goto done;
    }
    if (!(TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x18)) {
        REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
        IN_ERROR_RECOVERY = 1;
        ADVANCE_TOKEN();
        SKIP_TO_SYNC_TOKEN(TOK_EXTERN);
        goto done;
    }
    IN_ERROR_RECOVERY = 0;
    W(token) = TOK_NONE;
    W(type) = 0;
    copy4(attributes, EXPR_TEMP2_P);
    if (TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P)) {
        if (CURRENT_TOKEN != TOK_IDENT || peek_kind() != TOK_SCOPE) {
            PARSE_DECL_SPECIFIERS(0, token, friend_flag, virtual_flag, type, attributes, specified);
            if (B(friend_flag) || B(virtual_flag) || W(token) == TOK_AUTO || W(token) == TOK_REGISTER)
                REPORT_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258,
                                  (i32)(B(friend_flag) ? STR_FRIEND_5_P : B(virtual_flag) ? STR_VIRTUAL_5_P
                                                                                          : NAME_TEXT_COPY(TOKEN_NAMES_AT(W(token)))),
                                  0);
        }
    }
    u8 implicit = W(type) == 0;
    if (implicit)
        W(type) = INT_TYPE;
    if (!(TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10) && TYPE_W(W(type), TYPE_KIND) != TK_ENUM) {
        if (CPP_MODE)
            BCC_TYPE_RELATION(W(type), W(token));
        else if (EXPR_FLAGS_AT(TYPE_W(W(type), TYPE_KIND)) & KF_STRUCT) {
            if (SYM_W(TYPE_W(W(type), TAG_SYMBOL), SYM_NAME) == 0)
                REPORT_CURRENT_TOKEN(MSG_DECLARATION_DOES_NOT_352);
        } else
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_DOES_NOT);
        REQUIRE_TOKEN_BODY(TOK_SEMICOLON, MSG_DECLARATION_MISSING);
    } else {
        u16 count = 0;
        while (TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10) {
            copy4(current, attributes);
            u16 saved_token_line = CURRENT_TOKEN_LINE;
            u16 saved_token_file = CURRENT_TOKEN_FILE;
            u32 position = D(TOKEN_POSITION_P);
            ++count;
            PARSE_DECLARATOR(W(type), 0, base, name, scope, context, current);
            if (W(name) == 0) {
                REPORT_CURRENT_TOKEN(MSG_NEED_IDENTIFIER);
                goto next;
            }
            if (W(token) == TOK_TYPEDEF) {
                if (implicit)
                    REPORT_CURRENT_TOKEN(MSG_TYPE_NAME_EXPECTED);
                if (W(context))
                    REPORT_NAME_DIAGNOSTIC(MSG_IDENTIFIER_CANNOT_HAVE, W(name));
                if (W(scope)) {
                    REPORT_CURRENT_TOKEN(MSG_NEED_IDENTIFIER);
                    goto next;
                }
                DECLARE_TYPEDEF(W(base), W(fp_add(current, 2)), W(current), W(name));
                goto next;
            }
            if (TYPE_W(W(base), TYPE_KIND) == TK_FUNCTION) {
                if (CURRENT_TOKEN == TOK_COMMA || CURRENT_TOKEN == TOK_SEMICOLON) {
                    if (TYPE_B(W(base), TYPE_ATTRS) & TA_OLD_STYLE) {
                        REPORT_CURRENT_TOKEN(MSG_PARAMETER_NAMES_ARE);
                        goto next;
                    }
                    if (W(context)) {
                        REPORT_NAME_DIAGNOSTIC(MSG_CLASS_MEMBER_DECLARED, W(name));
                        goto next;
                    }
                    DECLARE_FUNCTION(W(base), W(name), W(scope), W(token), record, created);
                    goto next;
                }
                if (W(type) == W(base) && B(specified))
                    REPORT_CURRENT_TOKEN(CPP_MODE ? MSG_FUNCTION_DEFINITION : MSG_FUNCTION_DEFINITION_387);
                if (count > 1 && !NOT_ANSI_FLAG)
                    REPORT_CURRENT_TOKEN(MSG_OTHER_OBJECTS_CANNOT);
                FUNCTION_DEF_POSITION = position;
                FUNCTION_DEF_LINE = saved_token_line;
                CURRENT_SOURCE_FILE = saved_token_file;
                COMPILE_FUNCTION_DEFINITION(W(base), W(context), W(name), W(scope), W(token), implicit, 0);
                while (CURRENT_TOKEN == TOK_SEMICOLON) {
                    if (!NOT_ANSI_FLAG)
                        REPORT_CURRENT_TOKEN(MSG_DECLARATION_TERMINATED);
                    ADVANCE_TOKEN();
                }
                goto done;
            }
            if (W(token) == TOK_OVERLOAD)
                goto next;
            if (implicit && W(token) == TOK_NONE) {
                REPORT_CURRENT_TOKEN(MSG_TYPE_NAME_EXPECTED);
                IN_ERROR_RECOVERY = 1;
            }
            u8 defining = CURRENT_TOKEN == TOK_ASSIGN || CURRENT_TOKEN == TOK_LPAREN;
            u8 member = (TYPE_B(W(base), TYPE_ATTRS) & TA_CTOR) &&
                        (W(token) != TOK_EXTERN || (defining && (TYPE_B(W(base), TYPE_ATTRS) & TA_CONST)));
            defining |= member;
            if (W(context)) {
                W(record) = DEFINE_STATIC_DATA_MEMBER(W(base), W(context), W(name), W(token), defining);
                CURRENT_CLASS_TYPE = W(context);
                W(base) = SYM_W(W(record), SYM_TYPE);
            } else
                W(record) = DECLARE_VARIABLE(W(base), W(name), W(token), defining, B(fp_add(current, 2)), W(current));
            if (defining)
                PARSE_DECL_INITIALIZER(member, W(base), W(record));
            else if (CPP_MODE && W(token) != TOK_EXTERN && W(record)) {
                u16 node = MAKE_SYMBOL_NODE(W(record));
                TEMP_DESTRUCTOR_LIST = REGISTER_TEMP_DESTRUCTOR(node, W(base), TEMP_DESTRUCTOR_LIST);
            }
            CURRENT_CLASS_TYPE = saved_context;
next:
            TREE_ASSERT(7);
        }
        REQUIRE_TOKEN_BODY(TOK_SEMICOLON, MSG_DECLARATION_MISSING);
    }
done:
    scratch_release(mark);
}

/* ---- stage 10c part 6: DECLARE_VARIABLE, written from 1.01's source ---- */

#define SYF_DEFINED 1
#define TA_FAR_ARRAY 0x40
#define OPTION_CALLING_CONVENTION SB(OPTION_CALLING_CONVENTION_P)
#define OPTION_MEMORY_MODEL B(OPTION_MEMORY_MODEL_P)
#define SYF_REGISTER 8
#define MOD_NEAR 8
#define MOD_FAR 9
#define MM_HUGE 5
#define PTM_MEMBER_101 0x0B
#define TAGF_ABSTRACT_101 0x80

/* the segment of a prepared symbol made current, aligned for type, the symbol defined there
   and its bytes reserved (an unknown size is reported with the record's name, when given) */
static void reserve_101(u16 prepared, u16 type, u16 record)
{
    CALL_FAR(STREAM_HOOK, A16((u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(prepared))));
    CALL_FAR(ALIGN_OUTPUT_HOOK, A16((u16)CALL_FAR(TYPE_ALIGNMENT_HOOK, A16(type))));
    CALL_FAR(DEFINE_SYMBOL_HERE_HOOK, A16(prepared));
    u16 amount = (u16)TYPE_SIZE(type);
    if (amount)
        CALL_FAR(RESERVE_BYTES_HOOK, A16(amount));
    else if (record)
        REPORT_DIAGNOSTIC(MSG_SIZE_UNKNOWN_ZERO, SYMBOL_NAME_TEXT(record), 0);
}

/* declares variable name of type input: token the storage-class token, defining nonzero
   when an initializer follows, attributes the declaration modifiers (storage, calling,
   qualifier: the structure's high word, qualifier and a pad byte, first).  A C++ const
   object without storage class becomes static (initialised: a constant symbol); incomplete
   types are reported; C0SELECT finds or creates the symbol; a new one gets its flags; in
   C++ a global declared without initializer reserves its storage at once (block statics
   likewise); a redeclaration must have a compatible type.  1.01: no "variable initialized"
   report for a constant redeclared, no near attribute, no automatic far data (-Ff), no
   Windows mode; the symbol is prepared before it is defined */
u16 DECLARE_VARIABLE(u16 input, u16 name, u16 token, u8 defining, u8 qualifier, u16 low)
{
    i8 storage = (i8)low, calling = (i8)(low >> 8);
    /* the original frame from BP-6: record, created at 5 */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(6);
    farptr record_p = v, created = fp_add(v, 5);
    u16 type = input, requested_kind = 5, temporary, prepared, record, kind;
    if (CPP_MODE && (TYPE_B(type, TYPE_ATTRS) & TA_CONST) && (token == TOK_NONE || token == TOK_STATIC)) {
        token = TOK_STATIC;
        if (defining) {
            if (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_INTEGRAL)
                requested_kind = 3;
            else if (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_FLOATING)
                requested_kind = 4;
        } else
            REPORT_CURRENT_TOKEN(MSG_OBJECT_MUST);
    }
    if (TYPE_SIZE(type) == 0) {
        temporary = TYPE_W(type, TYPE_KIND) == TK_ARRAY ? TYPE_W(type, TYPE_TARGET) : type;
        if (TYPE_SIZE(temporary) == 0) {
            while (TYPE_W(temporary, TYPE_KIND) == TK_ARRAY)
                temporary = TYPE_W(temporary, TYPE_TARGET);
            if ((EXPR_FLAGS_AT(TYPE_W(temporary, TYPE_KIND)) & KF_STRUCT) && TYPE_SIZE(temporary) == 0) {
                if (token != TOK_EXTERN)
                    REPORT_NAME_DIAGNOSTIC(MSG_UNDEFINED_STRUCTURE, SYM_W(TYPE_W(temporary, TAG_SYMBOL), SYM_NAME));
            } else
                REPORT_NAME_DIAGNOSTIC(MSG_SIZE_UNKNOWN_ZERO, name);
        }
    }
    if (CPP_MODE && (TYPE_B(type, TYPE_ATTRS) & TA_CTOR)) {
        temporary = type;
        while (TYPE_W(temporary, TYPE_KIND) == TK_ARRAY)
            temporary = TYPE_W(temporary, TYPE_TARGET);
        if (TYPE_B(temporary, TAG_CLASS_FLAGS) & TAGF_ABSTRACT_101)
            REPORT_DIAGNOSTIC(MSG_CANNOT_CREATE_VARIABLE, FORMAT_TYPE(temporary), 0);
    }
    C0SELECT(name, token, requested_kind, record_p, created);
    record = W(record_p);
    if (requested_kind != 5 && STORAGE(record) == SC_CONSTANT)
        goto done;
    kind = STORAGE(record);
    if (B(created) != 0) {
        SYM_W(record, SYM_TYPE) = type;
        if ((EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_PTR_OR_SEG) && (TYPE_B(type, TYPE_ATTRS) & TA_REFERENCE) &&
            !defining && kind != SC_EXTERN)
            REPORT_CURRENT_TOKEN(MSG_OBJECT_MUST);
        if (defining && kind == SC_EXTERN && CURRENT_SCOPE == GLOBAL_SCOPE) {
            SET_STORAGE(record, SC_GLOBAL);
            kind = SC_GLOBAL;
        }
        if (token == TOK_REGISTER)
            SYM_B(record, SYM_FLAGS) |= SYF_REGISTER;
        if (kind == SC_STATIC || kind == SC_GLOBAL)
            SYM_B(record, SYM_FLAGS) |= SYF_ASSIGNED;
        if (defining)
            SYM_B(record, SYM_FLAGS) |= 3;
        if ((storage == CC_PASCAL || (storage == 0 && OPTION_CALLING_CONVENTION == 1)) &&
            (kind == SC_GLOBAL || kind == SC_EXTERN))
            SYM_B(record, SYM_FLAGS) |= SYF_PASCAL;
        if (calling == MOD_FAR || DATA_BSS_GROUPS_DIFFER != 0 || (OPTION_MEMORY_MODEL == MM_HUGE && kind == SC_EXTERN)) {
            if (CPP_MODE && (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_STRUCT) &&
                !(TYPE_B(type, TAG_CLASS_FLAGS) & TAGF_FAR_CLASS))
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            SYM_B(record, SYM_FLAGS) |= SYF_FAR;
        }
        if (!defining && CPP_MODE && token == TOK_NONE) {
            temporary = PREPARE_SYMBOL(record);
            SYM_B(record, SYM_FLAGS) |= 3;
            if (TYPE_W(type, TYPE_KIND) == TK_ARRAY && TYPE_SIZE(type) == 0)
                REPORT_NAME_DIAGNOSTIC(MSG_SIZE_UNKNOWN_ZERO, name);
            if (TYPE_W(type, TYPE_KIND) == TK_ARRAY && (TYPE_B(type, TYPE_ATTRS) & TA_FAR_ARRAY)) {
                SYM_B(record, SYM_FLAGS) |= SYF_FAR;
                u16 p = PREPARE_SYMBOL(record);
                CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(p), A16(DEFINE_HUGE_DATA_SEGMENTS(type)));
                EMIT_HUGE_DATA(record);
            } else
                reserve_101(temporary, type, 0);
        }
        if (kind == SC_AUTO) {
            if (storage | calling | (i8)qualifier)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            u16 previous_type = SYM_W(record, SYM_TYPE);
            /* a dead computation in the original: previous_type is never used */
            if (CPP_MODE &&
                !((EXPR_FLAGS_AT(TYPE_W(previous_type, TYPE_KIND)) & KF_PTR_OR_SEG) &&
                  TYPE_W(TYPE_W(previous_type, TYPE_TARGET), TYPE_KIND) == TK_FUNCTION) &&
                TYPE_W(previous_type, TYPE_KIND) == TK_NEAR_PTR && TYPE_B(previous_type, TYPE_PTR_MODE) == PTM_MEMBER_101)
                previous_type = MEMBER_PTR_CLASS_TYPE;
            (void)previous_type;
            if (TYPE_SIZE(type) != 0)
                REGISTER_SYMBOL_VARIABLE(record);
        } else if (kind == SC_EXTERN || kind == SC_GLOBAL) {
        } else if (kind == SC_STATIC || kind == SC_LOCAL_STATIC) {
            if (TYPE_W(type, TYPE_KIND) == TK_ARRAY && (TYPE_B(type, TYPE_ATTRS) & TA_FAR_ARRAY)) {
                SYM_B(record, SYM_FLAGS) |= SYF_FAR;
                u16 p = PREPARE_SYMBOL(record);
                CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(p), A16(DEFINE_HUGE_DATA_SEGMENTS(type)));
                if (CURRENT_SCOPE != GLOBAL_SCOPE && !defining)
                    EMIT_HUGE_DATA(record);
            } else {
                if (calling == MOD_FAR ||
                    ((OPTION_MEMORY_MODEL == MM_HUGE || DATA_BSS_GROUPS_DIFFER != 0) && !defining && calling != MOD_NEAR))
                    SYM_B(record, SYM_FLAGS) |= SYF_FAR;
                prepared = PREPARE_SYMBOL(record);
                if (calling == MOD_FAR)
                    CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(prepared), A16(DEFINE_FAR_SEGMENT()));
                if (CURRENT_SCOPE != GLOBAL_SCOPE && !defining)
                    reserve_101(prepared, type, record);
            }
        }
    } else {
        if (!TYPES_COMPATIBLE(SYM_W(record, SYM_TYPE), type, 0))
            REPORT_NAME_DIAGNOSTIC(MSG_TYPE_MISMATCH, name);
        if (defining || token == TOK_NONE) {
            SYM_B(record, SYM_FLAGS) |= 6;
            if (kind == SC_EXTERN)
                SET_STORAGE(record, SC_GLOBAL);
            if (defining || CPP_MODE) {
                prepared = PREPARE_SYMBOL(record);
                if ((SYM_B(record, SYM_FLAGS) & SYF_DEFINED) && kind != SC_AUTO && kind != SC_LOCAL_STATIC)
                    REPORT_NAME_DIAGNOSTIC(MSG_VARIABLE_INITIALIZED, name);
                SYM_B(record, SYM_FLAGS) |= SYF_DEFINED;
                if (kind != SC_AUTO)
                    CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(prepared), A16(DATA_SEGMENT_ID));
                if (!defining) {
                    if (TYPE_W(type, TYPE_KIND) == TK_ARRAY && (TYPE_B(type, TYPE_ATTRS) & TA_FAR_ARRAY)) {
                        SYM_B(record, SYM_FLAGS) |= SYF_FAR;
                        CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(prepared), A16(DEFINE_HUGE_DATA_SEGMENTS(type)));
                        EMIT_HUGE_DATA(record);
                    } else
                        reserve_101(prepared, type, record);
                }
            }
        }
        if (TYPE_SIZE(SYM_W(record, SYM_TYPE)) == 0)
            SYM_W(record, SYM_TYPE) = type;
    }
done:
    scratch_release(mark);
    return record;
}
