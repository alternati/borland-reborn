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
   C16Spec in DX:AX as BCC_STMT_BEGIN in cdeclr.c. */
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

static struct Spec spec_at(farptr p)
{
    struct Spec s = { SB(p), SB(fp_add(p, 1)), SB(fp_add(p, 2)) };
    return s;
}

static void store_spec(farptr p, struct Spec s)
{
    SB(p) = s.first;
    SB(fp_add(p, 1)) = s.second;
    SB(fp_add(p, 2)) = s.third;
}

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
                store_spec(spec, spec_at(MK_FP(SYMBOL_POOL_SEG, symbol + SYM_STORAGE)));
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
        u16 symbol = BCC_TYPE_PRIMARY(W(fp_add(token, 9)));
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
