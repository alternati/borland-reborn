/* declspec.c: from tc101/tcc/src/parser/DECLSPEC.C (overlay ovr069): declaration specifiers and declarators for
   the C++ front end (also used for C when CPP_MODE is clear).  PARSE_DECL_SPECIFIERS reads
   the specifiers of a declaration (storage class, friend, virtual, inline, type keywords, a
   typedef name, a struct/union/class/enum specifier) and gives the base type;
   PARSE_DECLARATOR then reads one declarator and gives the full type and the declared
   name.  Unlike the C front end (CDECLR.C), declarators are built directly as type
   records: pointer, array and function types are made from the outside in with the
   innermost slot left open, and ATTACH_DECLARATOR_BASE fills it with the base type.

   Modifiers travel in a three-byte struct C16Spec: calling convention (cdecl 1, pascal 2,
   interrupt 4), distance or segment (_es 1, _cs 2, _ss 3, _ds 4, _seg 7, near 8, far 9,
   huge 10, 11 a member pointer's), and _loadds 2, _saveregs 10h, _export 80h.  It is
   passed by value as two words, the high one (third and a pad byte) first, and
   PARSE_TYPE_MODIFIERS returns it through a buffer whose address the caller passes; the
   type-word record of BUILD_BASIC_TYPE goes as its four words, last first (README,
   structure arguments).  The locals whose addresses are passed on live in the scratch
   area in the original frame's layout.

   Type record offsets: 0 kind (0Dh near pointer, 0Eh _seg pointer, 0Fh far pointer, 10h
   huge pointer, 11h array, 12h function, 13h struct or class, 14h union, 15h enum), 2
   attributes (1 const, 2 volatile, 20h reference or runtime array bound, 40h old-style
   function or far array, 80h distance given explicitly), 3 member class, 5 struct body, 7
   target or result, 9 parameter list or array count, 11 calling convention or member
   pointer class, 12 function flags, 13 pointer segment mode (80h = not yet attached).  CL
   reads the class body record, whose word 24 holds the class flags.

   Carried from bc20/port/src/parser/declspec.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): MORE_TYPE_WORDS, PARSE_OLD_STYLE_PARAMS (the
   same but for names and constants); the file's other functions are not translated yet.

   1.01: MORE_TYPE_WORDS' "no token" is TOK_NONE, 81h (2.0: 82h).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BUILD_BASIC_TYPE, IS_VOID_PARAM_LIST, PARSE_DECL_SPECIFIERS, PARSE_ENUM_SPECIFIER (the
   same but for names and constants).

   1.01: TOK_NONE 81h; the token record 20 bytes; TYPE_KIND and TYPE_ATTRS at 1.01's
   offsets.

   Stage 10c part 4 carries PARSE_TYPE_MODIFIERS (set aside in part 3), returning its struct
   C16Spec in DX:AX as BCC_STMT_BEGIN in cdeclr.c.

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it: PARSE_PARAM_LIST,
   DECLARE_TAG_SYMBOL, NEW_RECORD_TYPE, LOOKUP_OR_DECLARE_TAG, PARSE_RECORD_SPECIFIER,
   ACCEPT_TYPE_WORD, PARSE_POINTER_DECLARATOR, PARSE_ARRAY_DECLARATOR,
   PARSE_FUNCTION_DECLARATOR, ATTACH_DECLARATOR_BASE, PARSE_DECLARATOR (1.01's differences in
   the comment above each).

   Stage 10c part 9 writes from 1.01's source, bc20/port's C read beside it: ADD_CV_QUALIFIERS
   (1.01: a kind above TK_LDOUBLE copied by COPY_TYPE_RECORD, the others from C9_TYPE_GRID).

   Stage 10d fixes a latent error of part 3: PARSE_ENUM_SPECIFIER read the tag's name at 2.0's
   offset 9 of its token copy; 1.01's 20-byte token record has it at 10 (an `enum name`
   inside a class body hung BCC_TYPE_PRIMARY on a garbage symbol chain). */
#include <string.h>
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#include "fields.h"
#include "exprop.h"
#define A(n, o) FORMAL_W((n), (o))
#define TOKEN_TYPE W(TOKEN_TYPE_P)
#define CURRENT_TOKEN_VALUE D(CURRENT_TOKEN_VALUE_P)

static u16 peek_kind(void)
{
    PEEK_TOKEN();
    return TOKEN_TYPE;
}

/* an old-style identifier list "f(a, b, c)" up to ')' as FORMAL records with names only
   (types come later, in PARSE_KR_PARAMETERS).  A repeated name is reported */
u16 PARSE_OLD_STYLE_PARAMS(void)
{
    u16 tail = 0, head = 0;
    while (CURRENT_TOKEN == TOK_IDENT) {
        u16 next = ALLOC_FORMAL_RECORD();
        A(next, 4) = (u16)CURRENT_TOKEN_VALUE;
        if (!tail)
            head = next;
        else
            A(tail, 0) = next;
        tail = next;
        u16 node = head;
        while (A(node, 4) != (u16)CURRENT_TOKEN_VALUE)
            node = A(node, 0);
        if (node != tail)
            REPORT_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION, (i32)NAME_TEXT_COPY(A(node, 4)), 0);
        ADVANCE_TOKEN();
        if (CURRENT_TOKEN != TOK_RPAREN) {
            if (CURRENT_TOKEN == TOK_COMMA) {
                while (CURRENT_TOKEN == TOK_COMMA) {
                    ADVANCE_TOKEN();
                    if (CURRENT_TOKEN == TOK_RPAREN || CURRENT_TOKEN == TOK_COMMA)
                        REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_EXPECTED);
                }
            } else {
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);
                IN_ERROR_RECOVERY = 1;
            }
        }
    }
    if (CURRENT_TOKEN != TOK_RPAREN) {
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
        IN_ERROR_RECOVERY = 1;
        SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
    }
    if (CURRENT_TOKEN == TOK_RPAREN)
        ADVANCE_TOKEN();
    return head;
}

/* nonzero while the current token can continue the specifiers: a type start that is not
   '~', and an identifier only if no type has been seen yet (in C++ also not when followed
   by '::', a qualified name) */
u8 MORE_TYPE_WORDS(u16 primary)
{
    return TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P) && CURRENT_TOKEN != TOK_TILDE &&
           (CURRENT_TOKEN != TOK_IDENT || primary == TOK_NONE) &&
           (!CPP_MODE || CURRENT_TOKEN != TOK_IDENT ||
            (peek_kind() != 0x67 &&
             (primary == TOK_NONE || primary == 0x45 || primary == 0x3A || primary == 0x3C || primary == 0x40 || primary == 0x41)));
}

#define BCC_TYPE_AT(i) W(fp_add(D(BCC_TYPE_PTR_P), (i) * 2))

/* the type-word record */
struct Words { u16 primary, sign, size; u8 constant, changing; };

/* the collected type words as a type: the basic type indexed in BCC_TYPE_PTR (char kinds
   1 and 2, or PLAIN_CHAR_KIND for plain char; short 3, int 5, long 7, each +1 for
   unsigned; float 9, double 10, long double 11, void 12), or type itself for a typedef name
   or a struct specifier.  0 if no type was given at all.  const and volatile are then
   added */
u16 BUILD_BASIC_TYPE(u16 qualifiers, u16 size, u16 sign, u16 primary, u8 named, u16 type)
{
    struct Words words = { primary, sign, size, (u8)qualifiers, (u8)(qualifiers >> 8) };
    u16 index = 0, result;
    if (!named &&
        (words.primary == 0x45 || words.primary == 0x3A || words.primary == 0x3C || words.primary == 0x40 ||
         words.primary == 0x41 || ((words.constant || words.changing) && words.primary == TOK_NONE) ||
         words.sign != TOK_NONE || words.size != TOK_NONE))
        result = 0;
    else {
        if (!type)
            return 0;
        result = type;
    }
    if (!result) {
        if (words.primary == 0x40 || words.primary == 0x41) {
            if (words.size == 0x3F)
                index = 11;
            else if (words.primary == 0x41)
                index = 10;
            else
                index = 9;
        } else if (words.primary == 0x3A) {
            if (words.sign == 0x3E)
                index = 1;
            else if (words.sign == 0x3D)
                index = 2;
            else
                index = PLAIN_CHAR_KIND;
        } else if (words.primary != TOK_NONE || words.sign != TOK_NONE || words.constant || words.changing || words.size != TOK_NONE) {
            if (words.primary == 0x45)
                index = 12;
            else if (words.size == 0x3B)
                index = 3;
            else if (words.size == 0x3F)
                index = 7;
            else
                index = 5;
            if (words.sign == 0x3D)
                ++index;
        }
        result = BCC_TYPE_AT(index);
    }
    return ADD_CV_QUALIFIERS(result, words.changing, words.constant);
}

#define T(n, o) TYPE_W((n), (o))

/* nonzero if the current token is void or a typedef name for void (the caller then checks
   that ')' follows, for "f(void)") */
u8 IS_VOID_PARAM_LIST(void)
{
    return CURRENT_TOKEN == TOK_VOID ||
           (CURRENT_TOKEN == TOK_IDENT && T(TYPE_LOOKUP((u16)CURRENT_TOKEN_VALUE), TYPE_KIND) == 0x0C);
}

#define TB(n, o) TYPE_B((n), (o))

struct Spec { i8 first, second, third; };

/* a run of modifier keywords, added to a copy of the triple (high: third and a pad byte,
   low: first and second), which is returned.  Two calling conventions, two distances, a
   repeated flag, or interrupt with near are conflicting modifiers.  1.01: the copy comes
   back in DX:AX, its pad byte the argument's (`mov dx,[bp-2]; mov ax,[bp-4]`, the copy's
   words), where BCC.EXE stores it through a hidden far pointer (bc20/port's `out`) */
u32 PARSE_TYPE_MODIFIERS(u16 high, u16 low)
{
    struct Spec result = { (i8)low, (i8)(low >> 8), (i8)high };
    for (;;) {
        i16 flags = 0, storage = 0, model = 0;
        switch (CURRENT_TOKEN) {
        case TOK_CDECL: storage = 1; break;         /* CC_CDECL */
        case TOK_PASCAL: storage = 2; break;        /* CC_PASCAL */
        case TOK_INTERRUPT: storage = 4; break;     /* CC_INTERRUPT */
        case TOK_LOADDS: flags = 2; break;          /* FF_LOADS_DS */
        case TOK_EXPORT: flags = 0x80; break;       /* FF_EXPORT */
        case TOK_SAVEREGS: flags = 0x10; break;     /* FF_SAVES_REGS */
        case TOK_CS: model = 2; break;              /* MOD_CS */
        case TOK_DS: model = 4; break;              /* MOD_DS */
        case TOK_ES: model = 1; break;              /* MOD_ES */
        case TOK_SS: model = 3; break;              /* MOD_SS */
        case TOK_SEG: model = 7; break;             /* MOD_SEG */
        case TOK_NEAR: model = 8; break;            /* MOD_NEAR */
        case TOK_FAR: model = 9; break;             /* MOD_FAR */
        case TOK_HUGE: model = 10; break;           /* MOD_HUGE */
        default:
            if (result.first && result.second <= 3 && result.second >= 2)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            return (u32)((high & 0xFF00) | (u8)result.third) << 16
                 | (u16)((u8)result.second << 8 | (u8)result.first);
        }
        if ((i16)result.third & flags)
            REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        result.third |= flags;
        if (storage) {
            if (result.first)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            if (storage == 4 && result.second == 8)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            result.first = storage;
        }
        if (model) {
            if (result.second)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            result.second = model;
        }
        ADVANCE_TOKEN();
    }
}

#define WP(o) W(fp_add(words, (o)))

#define WB(o) B(fp_add(words, (o)))

#define PRIMARY WP(0)

#define SIGN WP(2)

#define SIZE WP(4)

#define CONSTANT WB(6)

#define CHANGING WB(7)

/* declaration specifiers.  Outputs: *kind the storage-class or function-specifier token
   (82h if none; static with inline gives inline), *modifier1 friend, *modifier2 virtual,
   *type the base type (the caller passes a default in *type), *spec the modifiers attached
   to a typedef name used as the type, *named 1 if the type was a typedef name.  context 0
   allows a forward declaration "struct S;".  overload is obsolete and only warned about */
void PARSE_DECL_SPECIFIERS(u16 context, farptr kind, farptr modifier1, farptr modifier2, farptr type, farptr spec,
                           farptr named)
{
    /* the original frame from BP-0Ah: result, words at 2 */
    u16 mark = scratch_mark();
    farptr result = scratch_alloc(0x0A), words = fp_add(result, 2);
    W(result) = W(type);
    SB(spec) = 0;
    SB(fp_add(spec, 1)) = 0;
    SB(fp_add(spec, 2)) = 0;
    PRIMARY = TOK_NONE;
    SIGN = TOK_NONE;
    SIZE = TOK_NONE;
    CONSTANT = 0;
    CHANGING = 0;
    B(named) = 0;
    W(kind) = TOK_NONE;
    B(modifier1) = 0;
    B(modifier2) = 0;
    ENUM_BODY_TREE_FLAG = 0;
    while (MORE_TYPE_WORDS(PRIMARY)) {
        if (TYPE_FLAGS_AT(CURRENT_TOKEN) & 1) {
            if (CURRENT_TOKEN == TOK_OVERLOAD) {
                REPORT_CURRENT_TOKEN(MSG_OVERLOAD_NOW);
                if (W(kind) == TOK_NONE)
                    W(kind) = CURRENT_TOKEN;
            } else if (CURRENT_TOKEN == TOK_FRIEND) {
                if (B(modifier1))
                    REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
                B(modifier1) = 1;
            } else if (CURRENT_TOKEN == TOK_VIRTUAL) {
                if (B(modifier2))
                    REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
                B(modifier2) = 1;
            } else if (CURRENT_TOKEN == TOK_INLINE && W(kind) == 0x35) {
                W(kind) = CURRENT_TOKEN;
            } else if (!(CURRENT_TOKEN == TOK_STATIC && W(kind) == 0x6B)) {
                if (W(kind) != TOK_NONE && W(kind) != 0x6E)
                    REPORT_CURRENT_TOKEN(MSG_TOO_MANY_STORAGE);
                else
                    W(kind) = CURRENT_TOKEN;
            }
            ADVANCE_TOKEN();
        } else if (TYPE_FLAGS_AT(CURRENT_TOKEN) & 2) {
            if (ACCEPT_TYPE_WORD(context, words, result))
                break;
        } else if (CURRENT_TOKEN == TOK_IDENT) {
            W(result) = TYPE_LOOKUP((u16)CURRENT_TOKEN_VALUE);
            if (PRIMARY == TOK_NONE && SIGN == TOK_NONE && SIZE == TOK_NONE) {
                PRIMARY = 0x31;
                B(named) = 1;
                u16 symbol = LOOKUP_NAME((u16)CURRENT_TOKEN_VALUE);
                /* 1.01 -a: a struct C16Spec is 4 bytes, and the copy takes the pad byte too */
                memmove(at(spec), at(MK_FP(SYMBOL_POOL_SEG, symbol + SYM_STORAGE)), 4);
                if (W(result) && ((CONSTANT && (TB(W(result), TYPE_ATTRS) & 1)) || (CHANGING && (TB(W(result), TYPE_ATTRS) & 2))))
                    REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
                ADVANCE_TOKEN();
            } else {
                W(result) = 0;
                break;
            }
        } else
            REPORT_DIAGNOSTIC(MSG_NOT_LEGAL_HERE, (i32)NAME_TEXT_COPY(TOKEN_NAMES_AT(CURRENT_TOKEN)), 0);
    }
    u16 t = BUILD_BASIC_TYPE(CONSTANT | (u16)CHANGING << 8, SIZE, SIGN, PRIMARY, B(named), W(result));
    W(type) = t;
    scratch_release(mark);
}

#define S(n, o) SYM_W((n), (o))

#define TOKEN_RECORD_SIZE 20    /* 1.01: 20 bytes (2.0: 19) */

/* an enum specifier after its keyword: a body is built by ENUM_BUILD; "enum name" must
   name an existing enum.  Returns the type or 0 */
u16 PARSE_ENUM_SPECIFIER(void)
{
    u16 mark = scratch_mark();
    farptr token = scratch_alloc(TOKEN_RECORD_SIZE + 1);
    u8 present = 0;
    u16 result = 0;
    if (CURRENT_TOKEN == TOK_IDENT) {
        for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
            B(fp_add(token, i)) = B(fp_add(CURRENT_TOKEN_RECORD_P, i));
        present = 1;
        ADVANCE_TOKEN();
    } else
        UNSET_BYTES(token, TOKEN_RECORD_SIZE);      /* the original passes it unset */
    if (CURRENT_TOKEN == TOK_LBRACE) {
        ENUM_BODY_TREE_FLAG = (u8)BCC_TREE_FLAG;
        result = ENUM_BUILD(token, present);
        if (PARAM_LIST_DEPTH)
            REPORT_DIAGNOSTIC(MSG_DECLARE_PRIOR_USE, FORMAT_TYPE(result), 0);
    } else if (present) {
        u16 symbol = BCC_TYPE_PRIMARY(W(fp_add(token, 10)));    /* 1.01: token.name at 10 (2.0: 9) */
        if (!symbol)
            REPORT_TOKEN_DIAGNOSTIC(token, MSG_UNDEFINED_SYMBOL);
        else if (T(S(symbol, SYM_TYPE), TYPE_KIND) == 0x15)
            result = S(symbol, SYM_TYPE);
        else
            REPORT_TOKEN_DIAGNOSTIC(token, MSG_MUST_PREVIOUSLY_206);
    } else
        REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_EXPECTED);
    scratch_release(mark);
    return result;
}

/* ---- stage 10c part 6 ---- */

#define TA_FAR_ARRAY 0x40

/* a prototype parameter list up to and including ')'.  *head gets the FORMAL list (type,
   name, register flag, and in C++ a default argument checked against the type and stored
   packed), *variadic 1 if it ends in "...".  The parameters are parsed in a scope of their
   own (PARAM_LIST_DEPTH counts nesting).  Arrays and functions become pointers.  1.01:
   PARSE_DECLARATOR takes seven parameters (no scratch spec, no expression local: the frame
   from BP-14h); a parameter without a default after one with a default is reported once;
   a named parameter with modifiers is a conflict; the default argument is analysed as
   parsed (2.0 analysed a copy and packed the original); a class's flags at TAG_CLASS_FLAGS */
void PARSE_PARAM_LIST(farptr head, farptr variadic)
{
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x14);
    farptr modifier2 = fp_add(v, 1), modifier1 = fp_add(v, 2), named = fp_add(v, 3);
    farptr spec = fp_add(v, 4), scope = fp_add(v, 0x08), member = fp_add(v, 0x0A);
    UNSET_BYTES(fp_add(spec, 3), 1);        /* the C16Spec pad: PARSE_DECL_SPECIFIERS sets three bytes */
    farptr name = fp_add(v, 0x0C), type = fp_add(v, 0x0E), kind = fp_add(v, 0x10);
    u16 saved = PARAM_SCOPE_MARK;
    u16 context = ALLOC_SCOPE();
    SCOPE_W(context, SCOPE_PARENT) = CURRENT_SCOPE;
    CURRENT_SCOPE = context;
    ++PARAM_LIST_DEPTH;
    B(variadic) = 0;
    W(head) = 0;
    u16 tail = 0, parameter, defaults = 0;
    if (IS_VOID_PARAM_LIST()) {
        PEEK_TOKEN();
        if (TOKEN_TYPE == TOK_RPAREN) {
            ADVANCE_TOKEN();
            goto parameters_done;
        }
    }
    while (TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P) && peek_kind() != TOK_SCOPE) {
        parameter = ALLOC_FORMAL_RECORD();
        W(type) = INT_TYPE;
        PARSE_DECL_SPECIFIERS(0, kind, modifier1, modifier2, type, spec, named);
        if ((W(kind) != TOK_NONE && W(kind) != TOK_REGISTER) || B(modifier1) || B(modifier2))
            REPORT_CURRENT_TOKEN(MSG_REGISTER_ONLY_STORAGE);
        PARSE_DECLARATOR(W(type), 1, type, name, member, scope, spec);
        if (T(W(type), TYPE_KIND) == TK_FUNCTION)
            W(type) = MAKE_POINTER_TYPE(W(type), 0, 0);
        else if (T(W(type), TYPE_KIND) == TK_ARRAY)
            W(type) = MAKE_POINTER_TYPE(T(W(type), TYPE_TARGET), (TB(W(type), TYPE_ATTRS) & TA_FAR_ARRAY) ? TK_HUGE_PTR : 0, 0);
        if (CPP_MODE && (EXPR_FLAGS_AT(T(W(type), TYPE_KIND)) & KF_STRUCT) && (TB(W(type), TAG_CLASS_FLAGS) & TAGF_ABSTRACT))
            REPORT_DIAGNOSTIC(MSG_CANNOT_CREATE_VARIABLE, CLASS_NAME_OF_TYPE(W(type)), 0);
        A(parameter, FORMAL_TYPE) = W(type);
        A(parameter, FORMAL_NAME) = W(name);
        if (W(name)) {
            if (W(member))
                REPORT_CURRENT_TOKEN(MSG_NEED_IDENTIFIER);
            if (W(scope))
                REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_CANNOT_HAVE);
            if (B(spec) || B(fp_add(spec, 1)) || B(fp_add(spec, 2)))
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        }
        if (CPP_MODE && CURRENT_TOKEN == TOK_ASSIGN) {
            ADVANCE_TOKEN();
            if (!defaults)
                defaults++;
            u16 result = ANALYZE_AND_DECAY(PARSE_ASSIGNMENT_EXPR(TOK_RPAREN), W(type));
            result = NULL_CONSTANT_TO_POINTER(W(type), result);
            if (CANNOT_CONVERT_TYPES(W(type), EXPR_W(result, EXPR_TYPE))) {
                i32 to = FORMAT_TYPE(W(type));              /* pascal: left to right */
                i32 from = FORMAT_TYPE(EXPR_W(result, EXPR_TYPE));
                result = REPORT_EXPR_ERROR(MSG_CANNOT_INITIALIZE, (farptr)to, from, result);
            }
            u16 packed = PACK_EXPR_TREE(result);
            A(parameter, FORMAL_DEFAULT_ARG) = packed;
            FREE_EXPR_TREE(result);
        } else if (defaults == 1) {
            REPORT_CURRENT_TOKEN(MSG_DEFAULT_VALUE_MISSING);
            defaults++;
        }
        FORMAL_B(parameter, FORMAL_IS_REGISTER) = W(kind) == TOK_REGISTER;
        A(parameter, FORMAL_NEXT) = 0;
        if (!tail)
            W(head) = parameter;
        else
            A(tail, FORMAL_NEXT) = parameter;
        tail = parameter;
        if (A(parameter, FORMAL_NAME)) {
            parameter = W(head);
            while (A(parameter, FORMAL_NAME) != W(name))
                parameter = A(parameter, FORMAL_NEXT);
            if (parameter != tail)
                REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION, W(name));
        }
        if (CURRENT_TOKEN != TOK_RPAREN && (CURRENT_TOKEN != TOK_ELLIPSIS || !CPP_MODE)) {
            if (CURRENT_TOKEN == TOK_COMMA) {
                ADVANCE_TOKEN();
                if (CURRENT_TOKEN == TOK_RPAREN)
                    REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
            } else if (TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P))
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);
            else if (CURRENT_TOKEN != TOK_ELLIPSIS) {
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
                IN_ERROR_RECOVERY = 1;
                SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
            }
        }
    }
    A(tail, FORMAL_NEXT) = 0;
parameters_done:
    if (CURRENT_TOKEN == TOK_ELLIPSIS) {
        B(variadic) = 1;
        ADVANCE_TOKEN();
    }
    if (CURRENT_TOKEN != TOK_RPAREN) {
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
        IN_ERROR_RECOVERY = 1;
        SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
    }
    if (CURRENT_TOKEN == TOK_RPAREN)
        ADVANCE_TOKEN();
    --PARAM_LIST_DEPTH;
    CURRENT_SCOPE = SCOPE_W(CURRENT_SCOPE, SCOPE_PARENT);
    PARAM_SCOPE_MARK_AUX = 0;
    PARAM_SCOPE_MARK = saved;
    scratch_release(mark);
}

/* ---- stage 10c part 6: the declarators and tags, written from 1.01's source ---- */

#define MOD_ES 1
#define MOD_CS 2
#define MOD_SS 3
#define MOD_DS 4
#define MOD_SEG 7
#define MOD_NEAR 8
#define MOD_FAR 9
#define MOD_HUGE 10
#define CC_INTERRUPT 4
#define FF_FAR 1
#define FF_FAR_LOADS_DS 3
#define FF_ELLIPSIS 4
#define FF_NO_PROTOTYPE 8
#define FF_NEAR 0x40
#define TA_CONST 1
#define TA_VOLATILE 2
#define TA_CTOR 4
#define TA_DTOR 8
#define TA_REFERENCE 0x20
#define TA_DIM_EXPR 0x20
#define TA_OLD_STYLE 0x40
#define TA_DISTANCE_GIVEN 0x80
#define MM_HUGE 5
#define SC_TYPEDEF 8
#define ARRAY_ELEMENT(n) TYPE_W(n, TYPE_TARGET)
#define FUNCTION_RESULT(n) TYPE_W(n, TYPE_TARGET)
/* struct C16Context (DECLSPEC.H): 42 bytes at STRUCT_BODY_TYPE, its modifier at 24h (2.0's
   structure 44 bytes, the modifier at 25h) */
#define CONTEXT_SIZE_101 42
#define BCC_TREE_SPECIAL W(BCC_TREE_SPECIAL_P)
#define DEFAULT_CALL_CONVENTION B(DEFAULT_CALL_CONVENTION_P)
#define OPTION_MEMORY_MODEL B(OPTION_MEMORY_MODEL_P)
#define MODEL_FAR_CODE B(MODEL_FAR_CODE_P)
#define CTX_SIZE_LOW 4
#define CTX_SIZE_HIGH 6
#define CTX_ALIGN_BITS 8
#define CTX_MODIFIER 0x24

/* a structure of 4 bytes (-a: a 3-byte C16Spec and its pad byte) copied whole */
static void copy_spec4(farptr to, farptr from)
{
    W(to) = W(from);
    W(fp_add(to, 2)) = W(fp_add(from, 2));
}

/* PARSE_TYPE_MODIFIERS on the 4 bytes at from, its DX:AX stored whole at to */
static void modifiers_into(farptr to, farptr from)
{
    u32 r = PARSE_TYPE_MODIFIERS(W(fp_add(from, 2)), W(from));
    W(to) = (u16)r;
    W(fp_add(to, 2)) = (u16)(r >> 16);
}

/* a tag symbol for type (name may be 0 for an anonymous struct), storage class 8,
   name-space kind 2, chained into the list headed at the name record of the keyword
   "struct" (TOKEN_NAMES[TOK_STRUCT]).  1.01: the tag symbol is in the type record itself
   (TAG_SYMBOL) */
u16 DECLARE_TAG_SYMBOL(u16 type, u16 name)
{
    u16 symbol = ALLOC_SYMBOL_ENTRY(name, 1);
    SYM_W(symbol, SYM_TYPE) = type;
    if (type)
        TAG_W(type, TAG_SYMBOL) = symbol;
    SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x40;
    SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 0xF8) | 2;
    u16 link = TOKEN_NAMES_AT(TOK_STRUCT);
    SYM_W(symbol, SYM_NEXT) = NAME_W(link, NAME_SYMBOLS);
    NAME_W(link, NAME_SYMBOLS) = symbol;
    C0MARK(1);
    return symbol;
}

/* a struct (or union, TOK_UNION) type.  In C++ the class flags record "class" and a near or
   far class.  1.01: the body is the type record itself (TYPE_TAG_BODY), no huge classes */
u16 NEW_RECORD_TYPE(u16 token, u16 access)
{
    u16 type = CREATE_TYPE(token == TOK_UNION ? TK_UNION : TK_STRUCT);
    TYPE_W(type, TYPE_TAG_BODY) = type;
    if (CPP_MODE) {
        if (token == TOK_CLASS)
            TYPE_B(type, TAG_CLASS_FLAGS) |= 0x20;
        if (access == TOK_NEAR)
            TYPE_B(type, TAG_CLASS_FLAGS) |= TAGF_NEAR_CLASS;
        else if (access == TOK_FAR)
            TYPE_B(type, TAG_CLASS_FLAGS) |= TAGF_FAR_CLASS;
    }
    if (PARAM_LIST_DEPTH)
        REPORT_DIAGNOSTIC(MSG_DECLARE_PRIOR_USE, FORMAT_TYPE(type), 0);
    return type;
}

/* an optional tag name, and the tag symbol.  definition nonzero means a body (or "struct
   S;") follows, so only the current scope is searched; otherwise all scopes.  Redefining a
   defined struct, or a non-struct name used as a tag, is reported and a fresh tag made
   (*valid 0: skip the body).  A new named tag is declared in the current scope.  In C++ a
   struct tag and a typedef of the same name for another type are reported.  1.01: the size
   at TAG_SIZE in the type record; near and far classes only */
u16 LOOKUP_OR_DECLARE_TAG(u16 token, u16 access, u8 definition, farptr valid)
{
    u16 symbol = 0, name = 0, type;
    B(valid) = 1;
    if (CURRENT_TOKEN == TOK_IDENT) {
        name = (u16)CURRENT_TOKEN_VALUE;
        ADVANCE_TOKEN();
    }
    if (name) {
        if (definition)
            symbol = FIND_NAME_IN_LIST(name, SCOPE_W(CURRENT_SCOPE, SCOPE_TAGS));
        else
            symbol = BCC_TYPE_PRIMARY(name);
    }
    if (symbol) {
        type = SYM_W(symbol, SYM_TYPE);
        if (!(EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_STRUCT)) {
            REPORT_NAME_DIAGNOSTIC(MSG_MUST_PREVIOUSLY_240, name);
            return DECLARE_TAG_SYMBOL(NEW_RECORD_TYPE(token, access), name);
        }
        if (TAG_W(type, TAG_SIZE) && definition && (!CPP_MODE || CURRENT_TOKEN != TOK_SEMICOLON)) {
            REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION, name);
            B(valid) = 0;
            return DECLARE_TAG_SYMBOL(NEW_RECORD_TYPE(token, access), name);
        }
        if (CPP_MODE) {
            if (token == TOK_CLASS)
                TYPE_B(type, TAG_CLASS_FLAGS) |= 0x20;
            if ((access == TOK_NEAR && (TYPE_B(type, TAG_CLASS_FLAGS) & TAGF_FAR_CLASS)) ||
                (access == TOK_FAR && (TYPE_B(type, TAG_CLASS_FLAGS) & TAGF_NEAR_CLASS)))
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        }
        return symbol;
    }
    type = NEW_RECORD_TYPE(token, access);
    if (name) {
        symbol = DECLARE_TAG(name);
        SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x58;
        SYM_W(symbol, SYM_TYPE) = type;
        TAG_W(type, TAG_SYMBOL) = symbol;
    } else
        symbol = DECLARE_TAG_SYMBOL(type, 0);
    if (CPP_MODE && name) {
        u16 previous = FIND_NAME_IN_LIST(name, SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES));
        if (previous && (SYM_B(previous, SYM_STORAGE_CLASS) >> 3) == SC_TYPEDEF && SYM_W(previous, SYM_TYPE) != type)
            REPORT_NAME_DIAGNOSTIC(MSG_BOTH_STRUCTURE_TAG, SYM_W(previous, SYM_NAME));
    }
    return symbol;
}

/* a struct, union or class specifier after its keyword (a C++ class modifier near or far
   first); its type.  With a body ('{', or ':' for C++ bases) the members are parsed by
   TYPE_CLOSE with the class in STRUCT_BODY_TYPE and CURRENT_CLASS_TYPE; the parse state
   block at STRUCT_BODY_TYPE (struct C16Context, 42 bytes in 1.01) is saved and restored
   around nested definitions (BCC_TREE_FLAG counts them).  In C++ the compiler-made members
   are then declared.  1.01: one class modifier, no huge or _export class, no error count
   kept (the implicit members are declared after errors too) */
u16 PARSE_RECORD_SPECIFIER(u16 token, u8 allow_forward)
{
    u8 saved_context[CONTEXT_SIZE_101];
    u16 access = TOK_NONE, following;
    if (CURRENT_TOKEN == TOK_NEAR || CURRENT_TOKEN == TOK_FAR) {
        access = CURRENT_TOKEN;
        if (!CPP_MODE)
            REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        ADVANCE_TOKEN();
    }
    if (CURRENT_TOKEN == TOK_IDENT) {
        PEEK_TOKEN();
        following = TOKEN_TYPE;
    } else
        following = CURRENT_TOKEN;
    u8 definition = following == TOK_LBRACE || (CPP_MODE && following == TOK_COLON);
    u16 mark = scratch_mark();
    farptr valid = scratch_alloc(2);
    u16 symbol = LOOKUP_OR_DECLARE_TAG(token, access, definition || (following == TOK_SEMICOLON && allow_forward), valid);
    u8 is_valid = B(valid);
    scratch_release(mark);
    if (!definition)
        return SYM_W(symbol, SYM_TYPE);
    u16 saved_special = BCC_TREE_SPECIAL;
    BCC_TREE_SPECIAL = 0;
    u8 saved = BCC_TREE_FLAG != 0;
    if (BCC_TREE_FLAG++)
        for (int i = 0; i < CONTEXT_SIZE_101; i++)
            saved_context[i] = B(fp_add(STRUCT_BODY_TYPE_P, i));
    ACTIVE_LIST = symbol;
    STRUCT_BODY_TYPE = SYM_W(symbol, SYM_TYPE);
    u16 saved_scope = CURRENT_CLASS_TYPE;
    CURRENT_CLASS_TYPE = STRUCT_BODY_TYPE;
    CLASS_KEY_TOKEN = token;
    W(fp_add(STRUCT_BODY_TYPE_P, CTX_MODIFIER)) = access;
    W(fp_add(STRUCT_BODY_TYPE_P, CTX_SIZE_LOW)) = 0;
    W(fp_add(STRUCT_BODY_TYPE_P, CTX_SIZE_HIGH)) = 0;
    W(fp_add(STRUCT_BODY_TYPE_P, CTX_ALIGN_BITS)) = 0;
    if (CPP_MODE)
        TYPE_BASE();
    /* the original's exit for a malformed entry leaves the state as it is */
    if (CURRENT_TOKEN != TOK_LBRACE)
        return STRUCT_BODY_TYPE;
    if (!is_valid) {
        SKIP_BRACE_GROUP();
        IN_ERROR_RECOVERY = 0;
    } else {
        ADVANCE_TOKEN();
        if (!CPP_MODE && !NOT_ANSI_FLAG && CURRENT_TOKEN == TOK_RBRACE)
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
        TYPE_CLOSE();
        if (CPP_MODE)
            DECLARE_IMPLICIT_MEMBERS();
    }
    u16 type = STRUCT_BODY_TYPE;
    if (--BCC_TREE_FLAG) {
        /* as in bc20/port: an inner definition that took the malformed-entry exit left the
           count raised, so an outer one that saved nothing restores its never-written
           buffer (TCC.EXE's stack garbage); the port marks the block unset for the replay */
        if (saved)
            for (int i = 0; i < CONTEXT_SIZE_101; i++)
                B(fp_add(STRUCT_BODY_TYPE_P, i)) = saved_context[i];
        else
            UNSET_RESULT(STRUCT_BODY_TYPE_P, CONTEXT_SIZE_101);
    }
    CURRENT_CLASS_TYPE = saved_scope;
    BCC_TREE_SPECIAL = saved_special;
    return type;
}

/* the current type keyword added to words (primary, sign, size, constant, changing) and
   consumed, a struct/union/class/enum specifier parsed on the spot.  1 when the keyword
   cannot combine with those already seen, which ends the specifiers (a repeated keyword is
   reported and skipped instead).  1.01: a repeated const or volatile is tested against
   *type with no test that *type is set (2.0: only when it is) */
u8 ACCEPT_TYPE_WORD(u16 context, farptr words, farptr type)
{
    if (PRIMARY == CURRENT_TOKEN || SIGN == CURRENT_TOKEN || SIZE == CURRENT_TOKEN) {
        if (CURRENT_TOKEN != TOK_STRUCT && CURRENT_TOKEN != TOK_UNION && CURRENT_TOKEN != TOK_CLASS && CURRENT_TOKEN != TOK_ENUM) {
            REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
            ADVANCE_TOKEN();
        }
        return 1;
    }
    switch (CURRENT_TOKEN) {
    case TOK_VOID:
        if (PRIMARY != TOK_NONE || SIGN != TOK_NONE || SIZE != TOK_NONE)
            return 1;
        PRIMARY = TOK_VOID;
        ADVANCE_TOKEN();
        break;
    case TOK_CHAR:
        if (PRIMARY != TOK_NONE || SIZE != TOK_NONE)
            return 1;
        PRIMARY = TOK_CHAR;
        ADVANCE_TOKEN();
        break;
    case TOK_INT:
        if (PRIMARY != TOK_NONE)
            return 1;
        PRIMARY = TOK_INT;
        ADVANCE_TOKEN();
        break;
    case TOK_FLOAT:
    case TOK_DOUBLE:
        if (PRIMARY != TOK_NONE || SIGN != TOK_NONE || SIZE == TOK_SHORT || (CURRENT_TOKEN == TOK_FLOAT && SIZE == TOK_LONG))
            return 1;
        PRIMARY = CURRENT_TOKEN;
        ADVANCE_TOKEN();
        break;
    case TOK_SHORT:
        if ((PRIMARY != TOK_NONE && PRIMARY != TOK_INT) || SIZE != TOK_NONE)
            return 1;
        SIZE = TOK_SHORT;
        ADVANCE_TOKEN();
        break;
    case TOK_LONG:
        if ((PRIMARY != TOK_NONE && PRIMARY != TOK_INT && PRIMARY != TOK_DOUBLE) || SIZE != TOK_NONE)
            return 1;
        SIZE = TOK_LONG;
        ADVANCE_TOKEN();
        break;
    case TOK_UNSIGNED:
    case TOK_SIGNED:
        if ((PRIMARY != TOK_NONE && PRIMARY != TOK_CHAR && PRIMARY != TOK_INT) || SIGN != TOK_NONE)
            return 1;
        SIGN = CURRENT_TOKEN;
        ADVANCE_TOKEN();
        break;
    case TOK_CONST:
        if (CONSTANT || (TB(W(type), TYPE_ATTRS) & TA_CONST))
            REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
        CONSTANT = 1;
        ADVANCE_TOKEN();
        break;
    case TOK_VOLATILE:
        if (CHANGING || (TB(W(type), TYPE_ATTRS) & TA_VOLATILE))
            REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
        CHANGING = 1;
        ADVANCE_TOKEN();
        break;
    case TOK_STRUCT:
    case TOK_UNION:
    case TOK_ENUM:
    case TOK_CLASS:
        if (PRIMARY != TOK_NONE || SIGN != TOK_NONE || SIZE != TOK_NONE)
            return 1;
        PRIMARY = CURRENT_TOKEN;
        ADVANCE_TOKEN();
        if (PRIMARY == TOK_ENUM)
            W(type) = PARSE_ENUM_SPECIFIER();
        else
            W(type) = PARSE_RECORD_SPECIFIER(PRIMARY, context == 0);
        break;
    }
    return 0;
}

/* at '*' or '&': a pointer (or, for '&' in C++, reference) type to type.  The pointer kind
   comes from the modifier in spec or, by default, from the memory model (MODEL_FAR_DATA
   for data; MODEL_FAR_CODE or the function's own distance for code).  A string literal
   after '*' names a based pointer's base.  const and volatile after it qualify the
   pointer.  Pointers to references are errors.  1.01: the type is used as it is (2.0
   looks for an equal record) and the mode has no "not yet attached" bit */
u16 PARSE_POINTER_DECLARATOR(u16 type, u8 third, u16 low)
{
    i8 second = (i8)(low >> 8);
    (void)third;
    u8 special = 0;
    u16 kind = 0, model;
    model = TYPE_W(type, TYPE_KIND) == TK_FUNCTION ? PTM_CS : PTM_DS;
    switch (second) {
    case MOD_ES: case MOD_CS: case MOD_SS: case MOD_DS: case 5: case 6: case 11:
        model = (u16)(i16)second;
        kind = TK_NEAR_PTR;
        break;
    case MOD_FAR:
        special = 1;
        model = 0;
        kind = TK_FAR_PTR;
        break;
    case MOD_SEG:
        model = 0;
        kind = TK_SEG_PTR;
        break;
    case MOD_HUGE:
        special = 1;
        model = 0;
        kind = TK_HUGE_PTR;
        break;
    case MOD_NEAR:
        special = 1;
        kind = TK_NEAR_PTR;
        break;
    case 0:
        if (TYPE_W(type, TYPE_KIND) == TK_FUNCTION) {
            u16 flags = TYPE_B(type, TYPE_FUNC_FLAGS);
            kind = (MODEL_FAR_CODE || (flags & FF_FAR)) ? TK_FAR_PTR : TK_NEAR_PTR;
        } else
            kind = MODEL_FAR_DATA ? TK_FAR_PTR : TK_NEAR_PTR;
        break;
    }
    u16 result = CREATE_TYPE(kind);
    if ((EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_PTR_OR_SEG) && (TYPE_B(type, TYPE_ATTRS) & TA_REFERENCE))
        REPORT_CURRENT_TOKEN(MSG_CANNOT_DEFINE_POINTER);
    if (CURRENT_TOKEN == TOK_AMPERSAND) {
        if (!CPP_MODE)
            REPORT_CURRENT_TOKEN(MSG_ONLY_ALLOWED_C);
        else {
            TYPE_B(result, TYPE_ATTRS) |= TA_REFERENCE;
            if (TYPE_W(type, TYPE_KIND) == TK_VOID)
                REPORT_WARNING(MSG_VOID_NOT_VALID_TYPE);
        }
    }
    if (special)
        TYPE_B(result, TYPE_ATTRS) |= TA_DISTANCE_GIVEN;
    TYPE_W(result, TYPE_TARGET) = type;
    TYPE_W(result, TYPE_PARAMS) = 0;
    TYPE_B(result, TYPE_PTR_MODE) = (u8)model;
    TYPE_W(result, TYPE_CALL_CONV) = 0;
    ADVANCE_TOKEN();
    if (CURRENT_TOKEN == TOK_STRING) {
        if (kind == TK_NEAR_PTR) {
            u16 base = FLUSH_PENDING_POOL();
            TYPE_W(result, TYPE_PARAMS) = base;
            STRING_TOKEN_PENDING = 0;
        }
        ADVANCE_TOKEN();
    }
    while (CURRENT_TOKEN == TOK_CONST || CURRENT_TOKEN == TOK_VOLATILE) {
        if (CURRENT_TOKEN == TOK_CONST) {
            if (TYPE_B(result, TYPE_ATTRS) & TA_CONST)
                REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
            TYPE_B(result, TYPE_ATTRS) |= TA_CONST;
        } else {
            if (TYPE_B(result, TYPE_ATTRS) & TA_VOLATILE)
                REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
            TYPE_B(result, TYPE_ATTRS) |= TA_VOLATILE;
        }
        ADVANCE_TOKEN();
    }
    return result;
}

/* at '[': an array type.  runtime nonzero (in a new expression) allows a non-constant bound,
   kept as an expression (TA_DIM_EXPR); otherwise the bound must be a positive constant
   (zero allowed in C).  Further [] or () suffixes bind to the element and are parsed
   first.  huge marks the array far; the element's constructor and destructor flags are
   copied.  1.01: PARSE_CONSTANT_EXPR_VALUE gives the bound */
u16 PARSE_ARRAY_DECLARATOR(u8 runtime, u16 type, u8 third, u16 low)
{
    i8 second = (i8)(low >> 8);
    u16 mark = scratch_mark();
    farptr count = scratch_alloc(4);
    u8 expression_bound = 0, count_unset = 0;
    u16 expression = 0;
    if ((EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_PTR_OR_SEG) && (TYPE_B(type, TYPE_ATTRS) & TA_REFERENCE))
        REPORT_CURRENT_TOKEN(MSG_ARRAY_REFERENCES_NOT);
    ADVANCE_TOKEN();
    if (CURRENT_TOKEN == TOK_RBRACKET)
        SD(count) = 0;
    else if (runtime) {
        expression = PARSE_ASSIGNMENT_EXPR(TOK_RBRACKET);
        expression_bound = 1;
    } else {
        /* as in bc20/port: after an error the value routine leaves count as it was, and the
           original never set it (a stack slot holding whatever an earlier call left); the
           port starts it at 2 and marks it unset */
        SD(count) = 2;
        UNSET_BYTES(count, 4);
        u16 errors = W(ERROR_COUNT_P);
        CONST_EXPR_VALUE_BODY(4, count);   /* 1.01's PARSE_CONSTANT_EXPR_VALUE */
        count_unset = W(ERROR_COUNT_P) != errors && SD(count) == 2;
        if (SD(count) < 0 || (SD(count) == 0 && CPP_MODE)) {
            REPORT_CURRENT_TOKEN(MSG_ARRAY_MUST_HAVE_LEAST);
            SD(count) = 1;
        }
    }
    if (CURRENT_TOKEN == TOK_RBRACKET)
        ADVANCE_TOKEN();
    else
        REPORT_DIAGNOSTIC(MSG_MISSING, (i32)STR_ARRAY_BOUNDS_P, 0);
    if (CURRENT_TOKEN == TOK_LBRACKET)
        type = PARSE_ARRAY_DECLARATOR(0, type, third, low);
    else if (CURRENT_TOKEN == TOK_LPAREN && !runtime)
        type = PARSE_FUNCTION_DECLARATOR(type, third, low);
    u16 result = CREATE_TYPE(TK_ARRAY);
    TYPE_W(result, TYPE_TARGET) = type;
    if (expression_bound) {
        TYPE_B(result, TYPE_ATTRS) |= TA_DIM_EXPR;
        TYPE_W(result, TYPE_DIM_EXPR) = expression;
        TYPE_W(result, TYPE_PARAMS) = 0;
        TYPE_W(result, TYPE_CALL_CONV) = 0;
    } else {
        TYPE_L(result, TYPE_PARAMS) = SD(count);
        if (count_unset)
            UNSET_RESULT(MK_FP(TYPE_POOL, result + TYPE_PARAMS), 4);
    }
    if (second == MOD_HUGE)
        TYPE_B(result, TYPE_ATTRS) |= TA_FAR_ARRAY;
    if (TYPE_B(type, TYPE_ATTRS) & TA_CTOR)
        TYPE_B(result, TYPE_ATTRS) |= TA_CTOR;
    if (TYPE_B(type, TYPE_ATTRS) & TA_DTOR)
        TYPE_B(result, TYPE_ATTRS) |= TA_DTOR;
    scratch_release(mark);
    return result;
}

/* at '(': a function type with its parameter list.  "()" is unprototyped in C but empty in
   C++; an identifier list is old style (a warning in C++).  The distance comes from spec or
   the memory model, the calling convention from spec or DEFAULT_CALL_CONVENTION.  In C++
   trailing const or volatile qualify a member function.  1.01: no modifier 11 */
u16 PARSE_FUNCTION_DECLARATOR(u16 type, u8 third, u16 low)
{
    i8 first = (i8)low, second = (i8)(low >> 8);
    /* the original frame from BP-4: variadic at 1, parameters at 2 */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(4);
    farptr variadic = fp_add(v, 1), parameters = fp_add(v, 2);
    ADVANCE_TOKEN();
    W(parameters) = 0;
    B(variadic) = 0;
    u8 unspecified = 0, old_style = 0;
    if (CPP_MODE && CURRENT_TOKEN == TOK_ELLIPSIS) {
        PEEK_TOKEN();
        if (TOKEN_TYPE == TOK_RPAREN) {
            ADVANCE_TOKEN();
            ADVANCE_TOKEN();
            B(variadic) = 1;
            goto parameters_done;
        }
    }
    if (!CPP_MODE && CURRENT_TOKEN == TOK_RPAREN) {
        unspecified = 1;
        ADVANCE_TOKEN();
    } else if (CURRENT_TOKEN == TOK_IDENT && !TYPE_LOOKUP((u16)CURRENT_TOKEN_VALUE)) {   /* 1.01's TYPE_LOOKUP_FAR */
        if (CPP_MODE)
            REPORT_CURRENT_TOKEN(MSG_STYLE_FUNCTION);
        W(parameters) = PARSE_OLD_STYLE_PARAMS();
        old_style = 1;
    } else
        PARSE_PARAM_LIST(parameters, variadic);
parameters_done:
    if (CURRENT_TOKEN == TOK_LBRACKET)
        type = PARSE_ARRAY_DECLARATOR(0, type, third, low);
    else if (CURRENT_TOKEN == TOK_LPAREN)
        type = PARSE_FUNCTION_DECLARATOR(type, third, low);
    u16 result = CREATE_TYPE(TK_FUNCTION);
    TYPE_W(result, TYPE_TARGET) = type;
    TYPE_W(result, TYPE_PARAMS) = W(parameters);
    u16 flags = (u16)(i16)(i8)third;
    switch (second) {
    case 0:
        if (OPTION_MEMORY_MODEL == MM_HUGE)
            flags |= FF_FAR_LOADS_DS;
        else
            flags |= MODEL_FAR_CODE ? 1 : 0x40;
        break;
    case MOD_NEAR:
        flags |= FF_NEAR;
        TYPE_B(result, TYPE_ATTRS) |= TA_DISTANCE_GIVEN;
        break;
    case MOD_FAR:
        flags |= FF_FAR;
        TYPE_B(result, TYPE_ATTRS) |= TA_DISTANCE_GIVEN;
        break;
    case MOD_HUGE:
        flags |= FF_FAR_LOADS_DS;
        TYPE_B(result, TYPE_ATTRS) |= TA_DISTANCE_GIVEN;
        break;
    }
    TYPE_B(result, TYPE_CALL_CONV) = first ? (u8)first : DEFAULT_CALL_CONVENTION;
    if (first == CC_INTERRUPT) {
        flags &= 0xFFBF;
        flags |= FF_FAR_LOADS_DS;
    }
    if (unspecified)
        flags |= FF_NO_PROTOTYPE;
    if (old_style)
        TYPE_B(result, TYPE_ATTRS) |= TA_OLD_STYLE;
    if (B(variadic))
        flags |= FF_ELLIPSIS;
    if (CPP_MODE) {
        while (CURRENT_TOKEN == TOK_CONST || CURRENT_TOKEN == TOK_VOLATILE) {
            TYPE_B(result, TYPE_ATTRS) |= CURRENT_TOKEN == TOK_CONST ? 1 : 2;
            ADVANCE_TOKEN();
        }
    }
    TYPE_B(result, TYPE_FUNC_FLAGS) = (u8)flags;
    scratch_release(mark);
    return result;
}

/* walks to the innermost type of the declarator chain and makes base its target, then
   applies the rules that depend on the base: pointers to members become near pointers
   with mode PTM_MEMBER, a pointer's explicit distance moves onto a function base and the
   pointer kind follows the function's distance, an array above 64K is far.  The outermost
   type (base itself when declarator is 0).  1.01: no search for an equal record, no
   "attached" bit to clear */
u16 ATTACH_DECLARATOR_BASE(u16 declarator, u16 base)
{
    u16 next;
    if (!declarator)
        return base;
    u16 result = declarator;
    do {
        switch (TYPE_W(declarator, TYPE_KIND)) {
        case TK_NEAR_PTR: case TK_SEG_PTR: case TK_FAR_PTR: case TK_HUGE_PTR:
            next = TYPE_W(declarator, TYPE_TARGET);
            break;
        case TK_ARRAY:
            next = ARRAY_ELEMENT(declarator);
            break;
        case TK_FUNCTION:
            next = FUNCTION_RESULT(declarator);
            break;
        default:
            next = 0;
            break;
        }
        if (next)
            declarator = next;
    } while (next);
    switch (TYPE_W(declarator, TYPE_KIND)) {
    case TK_SEG_PTR:
        TYPE_W(declarator, TYPE_TARGET) = base;
        if ((CPP_MODE && TYPE_W(base, TYPE_MEMBER_CLASS)) || TYPE_W(base, TYPE_KIND) == TK_FUNCTION)
            REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        break;
    case TK_NEAR_PTR:
        TYPE_W(declarator, TYPE_TARGET) = base;
        if ((EXPR_FLAGS_AT(TYPE_W(base, TYPE_KIND)) & KF_PTR_OR_SEG) && (TYPE_B(base, TYPE_ATTRS) & TA_REFERENCE))
            REPORT_CURRENT_TOKEN(MSG_CANNOT_DEFINE_POINTER);
        if (CPP_MODE && TYPE_W(declarator, TYPE_CALL_CONV)) {
            if (!TYPE_W(base, TYPE_MEMBER_CLASS)) {
                base = COPY_TYPE_RECORD(base);
                TYPE_W(declarator, TYPE_TARGET) = base;
                TYPE_W(base, TYPE_MEMBER_CLASS) = TYPE_W(declarator, TYPE_CALL_CONV);
                if (TYPE_W(base, TYPE_KIND) == TK_FUNCTION)
                    ADD_THIS_PARAMETER(TYPE_W(declarator, TYPE_CALL_CONV), base);
            } else
                REPORT_CURRENT_TOKEN(MSG_MULTIPLE_SCOPE);
        }
        if (CPP_MODE && TYPE_W(base, TYPE_MEMBER_CLASS))
            TYPE_B(declarator, TYPE_PTR_MODE) = PTM_MEMBER;
        else if (TYPE_W(base, TYPE_KIND) == TK_FUNCTION) {
            TYPE_B(declarator, TYPE_PTR_MODE) = PTM_CS;
            if (TYPE_B(declarator, TYPE_ATTRS) & TA_DISTANCE_GIVEN) {
                if (!(TYPE_B(base, TYPE_ATTRS) & TA_DISTANCE_GIVEN)) {
                    TYPE_B(base, TYPE_FUNC_FLAGS) &= 0xFE;
                    TYPE_B(base, TYPE_FUNC_FLAGS) |= FF_NEAR;
                }
            } else if (TYPE_B(base, TYPE_FUNC_FLAGS) & FF_FAR)
                TYPE_W(declarator, TYPE_KIND) = TK_FAR_PTR;
        }
        break;
    case TK_FAR_PTR:
    case TK_HUGE_PTR:
        TYPE_W(declarator, TYPE_TARGET) = base;
        if ((EXPR_FLAGS_AT(TYPE_W(base, TYPE_KIND)) & KF_PTR_OR_SEG) && (TYPE_B(base, TYPE_ATTRS) & TA_REFERENCE))
            REPORT_CURRENT_TOKEN(MSG_CANNOT_DEFINE_POINTER);
        if (CPP_MODE && TYPE_W(base, TYPE_MEMBER_CLASS)) {
            if (TYPE_B(declarator, TYPE_ATTRS) & TA_DISTANCE_GIVEN)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            TYPE_B(declarator, TYPE_PTR_MODE) = PTM_MEMBER;
            TYPE_W(declarator, TYPE_KIND) = TK_NEAR_PTR;
        } else if (TYPE_W(base, TYPE_KIND) == TK_FUNCTION) {
            if (TYPE_B(declarator, TYPE_ATTRS) & TA_DISTANCE_GIVEN) {
                if (!(TYPE_B(base, TYPE_ATTRS) & TA_DISTANCE_GIVEN)) {
                    TYPE_B(base, TYPE_FUNC_FLAGS) &= 0xBF;
                    TYPE_B(base, TYPE_FUNC_FLAGS) |= FF_FAR;
                }
            } else if (TYPE_B(base, TYPE_FUNC_FLAGS) & FF_NEAR) {
                TYPE_W(declarator, TYPE_KIND) = TK_NEAR_PTR;
                TYPE_B(declarator, TYPE_PTR_MODE) = PTM_CS;
            }
        }
        break;
    case TK_ARRAY:
        TYPE_W(declarator, TYPE_TARGET) = base;
        if ((EXPR_FLAGS_AT(TYPE_W(base, TYPE_KIND)) & KF_PTR_OR_SEG) && (TYPE_B(base, TYPE_ATTRS) & TA_REFERENCE))
            REPORT_CURRENT_TOKEN(MSG_ARRAY_REFERENCES_NOT);
        TYPE_B(declarator, TYPE_ATTRS) |= TYPE_B(base, TYPE_ATTRS) & 0x0C;
        if (TYPE_SIZE(declarator) > 0xFFFFL)
            TYPE_B(declarator, TYPE_ATTRS) |= TA_FAR_ARRAY;
        break;
    case TK_FUNCTION:
        TYPE_W(declarator, TYPE_TARGET) = base;
        break;
    }
    return result;
}

/* one declarator applied to the base type initial: *type the declared type, *name the name
   (0 if none), *scope and *owner a qualifying class or scope (C++), *spec the modifiers in
   force.  mode: 0 an ordinary declaration, 1 a parameter, 2 a member, 3 a type name, 4 and
   5 a new expression's type (runtime array bounds; 4 no function suffix), 6 only the
   leading pointer part (C++).  In C++ TYPE_PATH reads the pointer part with qualified names
   and member pointers, TYPE_OPERATOR operator and destructor names.  "T x(...)" with T a
   class may be an object with constructor arguments (PARSE_STATE_CHECK; the parentheses
   are then left).  Arrays above 64K (16M far) are errors.  1.01: seven parameters (no
   scratch spec, no suffix set); the modifiers after TYPE_PATH are read and the pointer loop
   runs in both languages; a nested declarator's modifiers conflict with any already given;
   *spec gets the nested set (its distance cleared for a huge array); no equal type record
   is looked for.  The 4-byte C16Spec copies are whole (-a) */
void PARSE_DECLARATOR(u16 initial, u16 mode, farptr type, farptr name, farptr scope, farptr owner, farptr spec)
{
    /* the original frame from BP-0Eh: nested at 0, current at 4, retain at 9, built at
       0Ah, declarator at 0Ch */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x0E);
    farptr nested = v, current = fp_add(v, 4), retain = fp_add(v, 9), declarator = fp_add(v, 0x0C);
    static const u8 order[3] = { 1, 0, 2 };     /* second, first, third, as tested */
    u16 base = initial, built;
    W(scope) = 0;
    W(declarator) = 0;
    W(owner) = 0;
    W(name) = 0;
    copy_spec4(current, spec);
    /* the C16Spec's pad byte: callers fill only its three fields, so the original copies
       its stack garbage along (current, nested and *spec after) */
    u8 pad_unset = FP_SEG(spec) == SCRATCH_SEG && scratch_unset(FP_OFF(spec) + 3);
    if (pad_unset) {
        UNSET_BYTES(fp_add(current, 3), 1);
        UNSET_BYTES(fp_add(nested, 3), 1);
    }
    if (CPP_MODE)
        base = TYPE_PATH(base, mode, owner, current);
    if (mode == 6) {
        W(type) = base;
        copy_spec4(spec, current);
        goto done;
    }
    modifiers_into(current, current);
    while (CURRENT_TOKEN == TOK_STAR || CURRENT_TOKEN == TOK_AMPERSAND) {
        base = PARSE_POINTER_DECLARATOR(base, B(fp_add(current, 2)), W(current));
        modifiers_into(current, EXPR_TEMP2_P);
    }
    copy_spec4(nested, current);
    if (CURRENT_TOKEN == TOK_IDENT && (!mode || mode == 2 || mode == 1)) {
        W(name) = (u16)CURRENT_TOKEN_VALUE;
        W(scope) = 0;
        ADVANCE_TOKEN();
    } else if (CPP_MODE && (CURRENT_TOKEN == TOK_OPERATOR || CURRENT_TOKEN == TOK_TILDE))
        base = TYPE_OPERATOR(base, W(owner), name, scope);
    else if (CURRENT_TOKEN == TOK_LPAREN && mode != 4) {
        PEEK_TOKEN();
        if (TYPE_FLAGS_AT(TOKEN_TYPE) & 0x10) {
            ADVANCE_TOKEN();
            PARSE_DECLARATOR(0, mode, declarator, name, scope, owner, nested);
            if (!W(declarator))
                for (int n = 0; n < 3; n++) {
                    farptr from = fp_add(nested, order[n]), to = fp_add(current, order[n]);
                    if (SB(from)) {
                        if (SB(to))
                            REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
                        else
                            SB(to) = SB(from);
                    }
                }
            if (CURRENT_TOKEN == TOK_RPAREN)
                ADVANCE_TOKEN();
            else {
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
                IN_ERROR_RECOVERY = 1;
                SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
            }
        }
    }
    if (CURRENT_TOKEN == TOK_LBRACKET) {
        built = PARSE_ARRAY_DECLARATOR(mode == 4 || mode == 5, base, B(fp_add(current, 2)), W(current));
        if (SB(fp_add(current, 1)) == MOD_HUGE)
            SB(fp_add(nested, 1)) = 0;
    } else if (CURRENT_TOKEN == TOK_LPAREN) {
        if (CPP_MODE) {
            B(retain) = mode == 4;
            if (!mode && (EXPR_FLAGS_AT(TYPE_W(initial, TYPE_KIND)) & KF_STRUCT))
                B(retain) = W(name) != 0 && W(scope) == 0 && !PARSE_STATE_CHECK();
            built = B(retain) ? base : PARSE_FUNCTION_DECLARATOR(base, B(fp_add(current, 2)), W(current));
        } else
            built = PARSE_FUNCTION_DECLARATOR(base, B(fp_add(current, 2)), W(current));
    } else
        built = base;
    W(type) = ATTACH_DECLARATOR_BASE(W(declarator), built);
    copy_spec4(spec, nested);
    if (TYPE_W(W(type), TYPE_KIND) == TK_ARRAY && W(type) != initial) {
        if (TYPE_B(W(type), TYPE_ATTRS) & TA_FAR_ARRAY) {
            if (TYPE_SIZE(W(type)) > 0xFFFFFFL)
                REPORT_CURRENT_TOKEN(MSG_ARRAY_SIZE_TOO_LARGE);
        } else if (TYPE_SIZE(W(type)) > 0x10000L)
            REPORT_CURRENT_TOKEN(MSG_ARRAY_SIZE_TOO_LARGE);
    }
done:
    scratch_release(mark);
}

/* ---- stage 10c part 9, from 1.01's source (carry.tsv: absent) ---- */

/* type with volatile (second) and/or const (first) added.  Basic types (TK_LDOUBLE and
   below) come from the fixed table C9_TYPE_GRID[2][2][13], others are copied with the
   qualifiers set.  1.01: no sharing of equal qualified types (2.0's INTERN_QUALIFIED_TYPE) */
u16 ADD_CV_QUALIFIERS(u16 type, u8 second, u8 first)
{
    second = second || (TB(type, TYPE_ATTRS) & TA_VOLATILE);
    first = first || (TB(type, TYPE_ATTRS) & TA_CONST);
    if (((TB(type, TYPE_ATTRS) & TA_VOLATILE) != 0) == second && ((TB(type, TYPE_ATTRS) & TA_CONST) != 0) == first)
        return type;
    if ((i16)T(type, TYPE_KIND) > TK_LDOUBLE) {
        u16 result = COPY_TYPE_RECORD(type);
        if (second)
            TB(result, TYPE_ATTRS) |= TA_VOLATILE;
        if (first)
            TB(result, TYPE_ATTRS) |= TA_CONST;
        return result;
    }
    i16 row = second ? 0 : 1;
    i16 column = first ? 0 : 1;
    return C9_TYPE_GRID_AT((row * 2 + column) * 13 + T(type, TYPE_KIND));
}
