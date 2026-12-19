/* cdeclr.c: from tc101/tcc/src/parser/CDECLR.C (overlay ovr131): declarators in the C front
   end (COMPILE_C_SOURCE).  A declarator is parsed in two steps.  PARSE_DECLARATOR_TREE reads
   it into a small tree of DCLR nodes in DECLARATOR_NODE_POOL_SEG (kind 0 the name, 0Dh
   pointer, 11h array, 12h function), the outermost operator at the root, with the modifiers
   found next to each part (near, far, huge, _cs ... _seg, cdecl, pascal, interrupt, _loadds,
   _saveregs, _export, read by BCC_STMT_BEGIN).  BCC_STMT_BIND_TYPE then walks the tree from
   the root, applying each operator to the base type ("int *a[3]": array of 3, of pointer, to
   int), and frees the nodes.  The entry points differ in the name rule: BCC_STMT_DECL_NEW
   needs a name (level 1), PARSE_PARAM_DECLARATOR allows none (level 0),
   PARSE_ABSTRACT_DECLARATOR forbids one (level -1: type names).  The declared name is left in
   DECLARATOR_NAME with its line and file.

   The modifier triple (struct Flags: three signed bytes, calling convention, distance, mask)
   is passed by value as two words, its high word (third and a pad byte) first, as a pascal
   call pushes it (README, structure arguments); BCC_STMT_BEGIN returns it through a buffer
   whose address the caller passes, in the scratch area (1.01: BCC_STMT_BEGIN returns it in
   DX:AX).  1.01's PARSE_DECLARATOR_TREE has no "out of memory" stack check.

   Carried from bc20/port/src/parser/cdeclr.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_STMT_DECL_NEW, PARSE_ABSTRACT_DECLARATOR, PARSE_PARAM_DECLARATOR
   (the source the same); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   REPORT_TYPE_NOT_ALLOWED (the source the same); BCC_STMT_BIND_TYPE (the same but for names
   and constants).

   1.01: BCC_STMT_BIND_TYPE reads the C layout's kind byte TYPE_C_KIND (0) and
   TYPE_C_ARRAY_HUGE, where bc20/port's TYPE_KIND is the C++ record's word at 2 in 1.01.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PARSE_CV_QUALIFIERS (the same but for names and constants).

   Stage 10c part 4 carries BCC_STMT_BEGIN (set aside in part 3). 1.01: it returns its
   3-byte struct C16Spec in DX:AX (retf 4), the high byte of DX the caller's own (2.0
   returned it through a hidden far pointer); genadapters.py's RETURN_OVERRIDES give it a
   u32 return.

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BUILD_FUNCTION_TYPE (1.01 reads the kind at TYPE_C_KIND), IS_BARE_DECLARATOR,
   NEW_DECLARATOR_NODE (1.01: a 14-byte node; the 4-byte modifier structure, -a, is copied
   whole, pad byte included, so its high word is passed whole: tools/genadapters.py).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   PARSE_PARAMETER_LIST, PARSE_DECLARATOR_TREE (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
#include "exprop.h"

/* a declarator that must have a name; its DCLR tree, 0 after an error.  input permits an
   old-style identifier list "f(a, b)".  The name and its position go to C_DECLARATOR_NAME
   and C_DECL_SOURCE_* */
u16 BCC_STMT_DECL_NEW(u16 input)
{
    u16 result = PARSE_DECLARATOR_TREE(input, 1);
    if (!result)
        return 0;
    C_DECLARATOR_NAME = DECLARATOR_NAME;
    C_DECL_SOURCE_LINE = DECLARATOR_NAME_LINE;
    C_DECL_SOURCE_FILE = DECLARATOR_NAME_FILE;
    return result;
}

/* a parameter's declarator (name optional, left in PARAM_NAME) */
u16 PARSE_PARAM_DECLARATOR(void)
{
    u16 result = PARSE_DECLARATOR_TREE(0, 0);
    if (result == 0)
        return 0;
    PARAM_NAME = DECLARATOR_NAME;
    return result;
}

/* an abstract declarator (no name), for type names */
u16 PARSE_ABSTRACT_DECLARATOR(void)
{
    return PARSE_DECLARATOR_TREE(0, -1);
}


/* applies the DCLR tree input to the base type and returns the result, freeing the nodes.
   Modifiers written before a function's name ("int far f()") move from the inner node to
   the function.  The name node's modifiers are left in C_DECL_CALL_CONVENTION and
   C_DECL_DISTANCE for the declared object.  C_DECL_SYMBOL_FLAGS carries cv-qualifiers from
   one pointer level to the type built at the next */
u16 BCC_STMT_BIND_TYPE(u16 input, u16 type)
{
    u16 node = input;
    C_DECL_CALL_CONVENTION = 0;
    C_DECL_DISTANCE = 0;
    while (node) {
        u16 child = DCLR_W(node, DCLR_CHILD);
        if (DCLR_SC(node, DCLR_KIND) == 17) {
            if (TYPE_B(type, TYPE_C_KIND) == TK_FUNCTION || TYPE_B(type, TYPE_C_KIND) == TK_VOID)
                REPORT_TYPE_NOT_ALLOWED();
            if (TYPE_B(type, TYPE_C_KIND) == TK_ARRAY && TYPE_B(type, TYPE_C_ARRAY_HUGE) != 0)
                DCLR_SC(node, DCLR_FLAGS) = 1;
            type = NEW_ARRAY_TYPE(DCLR_L(node, DCLR_ARRAY_SIZE), type, (u16)(i16)DCLR_SC(node, DCLR_FLAGS));
        } else if (DCLR_SC(node, DCLR_KIND) == 18) {
            i16 second = DCLR_SC(node, DCLR_DISTANCE);
            i16 first = DCLR_SC(node, DCLR_CALL_CONV);
            if (child) {
                if (second == 0)
                    second = DCLR_SC(child, DCLR_DISTANCE);
                if (DCLR_SC(node, DCLR_EXTRA_MODS) == 0) {
                    DCLR_SC(node, DCLR_EXTRA_MODS) = DCLR_SC(child, DCLR_EXTRA_MODS);
                    DCLR_SC(child, DCLR_EXTRA_MODS) = 0;
                }
                if (DCLR_SC(child, DCLR_KIND) == 13) {
                    if (DCLR_SC(child, DCLR_DISTANCE) == 0)
                        DCLR_SC(child, DCLR_DISTANCE) = (i8)second;
                } else {
                    if (DCLR_SC(child, DCLR_DISTANCE) != second)
                        REPORT_ERROR(MSG_CONFLICTING_TYPE);
                    DCLR_SC(child, DCLR_DISTANCE) = 0;
                }
                if (first == 0)
                    first = DCLR_SC(child, DCLR_CALL_CONV);
                DCLR_SC(child, DCLR_CALL_CONV) = 0;
            }
            i16 flags = (i8)(DCLR_SC(node, DCLR_FLAGS) | DCLR_SC(node, DCLR_EXTRA_MODS));
            switch (second) {
            case 8: flags |= 0x40; break;
            case 9: flags |= 1; break;
            case 10: flags |= 3; break;
            }
            type = BUILD_FUNCTION_TYPE(type, DCLR_W(node, DCLR_PARAMS), (u8)first, (i8)flags);
            C_DECL_SYMBOL_FLAGS = 0;
        } else if (DCLR_SC(node, DCLR_KIND) == 13) {
            if (child && DCLR_SC(child, DCLR_KIND) == 0 && DCLR_SC(child, DCLR_CALL_CONV) == 0) {
                DCLR_SC(child, DCLR_CALL_CONV) = DCLR_SC(node, DCLR_CALL_CONV);
                DCLR_SC(node, DCLR_CALL_CONV) = 0;
            }
            if (DCLR_SC(node, DCLR_CALL_CONV) != 0 || DCLR_SC(node, DCLR_EXTRA_MODS) != 0)
                REPORT_ERROR(MSG_CONFLICTING_TYPE);
            i16 second = DCLR_SC(node, DCLR_FLAGS);
            i16 saved = C_DECL_SYMBOL_FLAGS;
            type = PTR_TYPE_FOR_MODIFIER(type, (i8)saved, DCLR_W(node, DCLR_PTR_BASE), DCLR_SC(node, DCLR_DISTANCE));
            C_DECL_SYMBOL_FLAGS = second;
        } else {
            C_DECL_CALL_CONVENTION = (i16)DCLR_SC(node, DCLR_CALL_CONV);
            if (DCLR_SC(node, DCLR_DISTANCE) == 9 || DCLR_SC(node, DCLR_DISTANCE) == 10)
                C_DECL_DISTANCE = 9;
            else if (DCLR_SC(node, DCLR_DISTANCE) == 8)
                C_DECL_DISTANCE = 8;
        }
        POOL_FREE_ITEM(DECLARATOR_NODE_POOL_SEG_P, node);
        node = child;
    }
    return type;
}


/* "not an allowed type" (an array of functions, a function returning an array ...) */
void REPORT_TYPE_NOT_ALLOWED(void)
{
    REPORT_ERROR(MSG_NOT_ALLOWED_TYPE);
}

#define TOKEN_TYPE W(TOKEN_TYPE_P)

struct Flags { i8 first, second, third; };

/* ../tcc/src/include/SYMKIND.H: calling conventions, distances, function flags */
#define CC_CDECL 1
#define CC_PASCAL 2
#define CC_REGISTER 3
#define CC_INTERRUPT 4
#define MOD_ES 1
#define MOD_CS 2
#define MOD_SS 3
#define MOD_DS 4
#define MOD_SEG 7
#define MOD_NEAR 8
#define MOD_FAR 9
#define MOD_HUGE 10
#define FF_LOADS_DS 2
#define FF_SAVES_REGS 0x10
#define FF_EXPORT 0x80

/* the next token: the pushed-back one, or a new one from the lexer */
static u16 next_token(void)
{
    if (TOKEN_PUSHED_BACK) {
        TOKEN_PUSHED_BACK = 0;
        return TOKEN_TYPE;
    }
    return (u16)LEX_NEXT_TOKEN();
}

/* any run of modifier keywords, added to the triple (high: third and a pad byte, low: first
   and second), which is returned.  first is the calling convention (cdecl 1, pascal 2, 49h
   3, interrupt 4), second the distance or segment (_es 1, _cs 2, _ss 3, _ds 4, _seg 7, near
   8, far 9, huge 10), third a mask (_loadds 2, _saveregs 10h, _export 80h).  Repeats and
   contradictions are "conflicting type modifiers" errors.  1.01: the triple comes back in
   DX:AX, the argument's own words (`mov dx,[bp+8]; mov ax,[bp+6]`), so DH is the argument's
   pad byte; BCC.EXE stores it through a hidden far pointer (bc20/port's result) */
u32 BCC_STMT_BEGIN(u16 high, u16 low)
{
    struct Flags flags = { (i8)low, (i8)(low >> 8), (i8)high };
    for (;;) {
        i16 mask = 0, first = 0, second = 0;
        switch (TOKEN_TYPE) {
        case TOK_CDECL: first = CC_CDECL; break;
        case TOK_PASCAL: first = CC_PASCAL; break;
        case TOK_INTERRUPT: first = CC_INTERRUPT; break;
        case 0x49: first = CC_REGISTER; break;
        case TOK_LOADDS: mask = FF_LOADS_DS; break;
        case TOK_EXPORT: mask = FF_EXPORT; break;
        case TOK_SAVEREGS: mask = FF_SAVES_REGS; break;
        case TOK_CS: second = MOD_CS; break;
        case TOK_DS: second = MOD_DS; break;
        case TOK_ES: second = MOD_ES; break;
        case TOK_SS: second = MOD_SS; break;
        case TOK_SEG: second = MOD_SEG; break;
        case TOK_NEAR: second = MOD_NEAR; break;
        case TOK_FAR: second = MOD_FAR; break;
        case TOK_HUGE: second = MOD_HUGE; break;
        default:
            if (flags.first != 0 && flags.second <= MOD_SS && flags.second >= MOD_CS) {
                flags.second = 0;
                REPORT_ERROR(MSG_CONFLICTING_TYPE);
            }
            return (u32)((high & 0xFF00) | (u8)flags.third) << 16
                 | (u16)((u8)flags.second << 8 | (u8)flags.first);
        }
        if (mask & flags.third)
            REPORT_ERROR(MSG_CONFLICTING_TYPE);
        flags.third |= mask;
        if (first != 0) {
            if (flags.first != 0)
                REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags.first = first;
        }
        if (second != 0) {
            if (flags.second != 0)
                REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags.second = second;
        }
        if (flags.second == MOD_NEAR && flags.first == CC_INTERRUPT) {
            REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags.second = 0;
        }
        next_token();
        LOGICAL_LINE = CURRENT_LINE;
    }
}

/* const (1) and volatile (2) after a '*'; returns the flags */
u16 PARSE_CV_QUALIFIERS(void)
{
    u16 flags = 0;
    for (;;) {
        switch (TOKEN_TYPE) {
        case 0x4A:
            if (flags & 1)
                REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags |= 1;
            break;
        case 0x4B:
            if (flags & 2)
                REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags |= 2;
            break;
        default:
            return flags;
        }
        next_token();
    }
}

/* ---- stage 10c part 5 ---- */

/* nonzero if the DCLR tree is just a name (kind 0) */
i16 IS_BARE_DECLARATOR(u16 node)
{
    return DCLR_B(node, DCLR_KIND) == 0;
}

/* a 14-byte DCLR node: kind, array size value, inner node first, parameter list or
   pointer base second, flags (cv-qualifiers, function flags, or the huge-array mark) and
   the modifiers (their structure's words: low first and second, high third and the
   caller's pad byte).  1.01 (-a) copies the 4-byte structure whole, so the pad byte lands
   after DCLR_EXTRA_MODS (2.0: a 13-byte node and a 3-byte copy) */
u16 NEW_DECLARATOR_NODE(u16 kind, i32 value, u16 first, u16 second, u8 flags, u16 high, u16 low)
{
    u16 node = POOL_ALLOC_REUSE(DECLARATOR_NODE_POOL_SEG_P, DCLR_RECSIZE);
    DCLR_B(node, DCLR_KIND) = (u8)kind;
    DCLR_W(node, DCLR_PARAMS) = second;
    DCLR_L(node, DCLR_ARRAY_SIZE) = value;
    DCLR_B(node, DCLR_FLAGS) = flags;
    DCLR_W(node, DCLR_CHILD) = first;
    DCLR_W(node, DCLR_CALL_CONV) = low;
    DCLR_W(node, DCLR_EXTRA_MODS) = high;
    return node;
}

#define FF_FAR 1
#define FF_FAR_LOADS_DS 3
#define FF_NEAR 0x40
#define MM_HUGE 5
#define OPTION_CALLING_CONVENTION SB(OPTION_CALLING_CONVENTION_P)
#define OPTION_MEMORY_MODEL B(OPTION_MEMORY_MODEL_P)
#define MODEL_FAR_CODE B(MODEL_FAR_CODE_P)

/* the type "function returning node" with parameter list value.  mode is the calling
   convention (0: the default from -p, OPTION_CALLING_CONVENTION); an interrupt function is
   always far (FF_FAR_LOADS_DS).  Without an explicit distance (near, far or huge flags)
   the memory model decides.  A function may not return an array or a function.  1.01 reads
   the kind at TYPE_C_KIND */
u16 BUILD_FUNCTION_TYPE(u16 node, u16 value, u8 mode, i8 flags)
{
    if (mode == CC_INTERRUPT)
        flags |= FF_FAR_LOADS_DS;
    else {
        if (mode == 0) {
            switch (OPTION_CALLING_CONVENTION) {
            case 0: mode = CC_CDECL; break;
            case 1: mode = CC_PASCAL; break;
            case 2: mode = CC_REGISTER; break;
            }
        }
        if ((u8)(flags & 0x43) == 0) {
            if (OPTION_MEMORY_MODEL == MM_HUGE)
                flags |= FF_FAR_LOADS_DS;
            else if (MODEL_FAR_CODE)
                flags |= FF_FAR;
            else
                flags |= (i8)FF_NEAR;
        }
    }
    switch (TYPE_B(node, TYPE_C_KIND)) {
    case 0x11:
    case 0x12:
        REPORT_TYPE_NOT_ALLOWED();
        break;
    }
    return NEW_FUNCTION_TYPE(node, value, mode, flags);
}

/* ---- stage 10c part 6 ---- */

#define TOKEN_CONST_VALUE SD(TOKEN_CONST_VALUE_P)
#define LANG_C_SC_PARAM 6
#define SC_REGISTER 13
#define FF_ELLIPSIS 4
#define FF_NO_PROTOTYPE 8

/* what follows '(' in a function declarator, up to ')'.  Returns the parameter list
   (C_PARAM_POOL_SEG records) or 0, and sets PARAM_LIST_KIND: 0 error, 1 prototype, 2 no
   prototype ("()" or an old-style identifier list, kept in C_OLD_STYLE_PARAM_LIST and
   allowed only when input is nonzero), 3 prototype ending in "...".  A list that is just
   "void" becomes empty.  1.01: the parameters always get a scope of their own (2.0 only in
   strict ANSI mode), left for the new scope cell's parent; an error in an identifier list
   clears C_DECL_SCOPE; the kind byte at TYPE_C_KIND */
u16 PARSE_PARAMETER_LIST(u16 input)
{
    u16 newscope;
#define RESTORE_SCOPE() { C_DECL_SCOPE = SCOPE_W(newscope, SCOPE_C_PARENT); PARAM_SCOPE_MARK_AUX = 0; PARAM_SCOPE_MARK = newscope; }
    u16 saved = C_DECL_SYMBOL_FLAGS;
    u16 list;
    if (TOKEN_TYPE == TOK_RPAREN)
        goto empty;
    if (TOKEN_STARTS_TYPE(TOKEN_TYPE)) {
        newscope = CREATE_SCOPE(C_DECL_SCOPE);
        C_DECL_SCOPE = newscope;
        list = 0;
        for (;;) {
            u16 type = BCC_STMT_BUILD();
            if (!type) {
                RESTORE_SCOPE();
                PARAM_LIST_KIND = 0;
                return 0;
            }
            if (C_DECL_STORAGE_CLASS == 0)
                C_DECL_STORAGE_CLASS = LANG_C_SC_PARAM;
            else if (C_DECL_STORAGE_CLASS != SC_REGISTER) {
                REPORT_ERROR(MSG_STORAGE_CLASS_NOT_258, DSPTR(STORAGE_CLASS_NAMES_AT(C_DECL_STORAGE_CLASS)));
                C_DECL_STORAGE_CLASS = LANG_C_SC_PARAM;
            }
            if (TOKEN_TYPE != TOK_COMMA && TOKEN_TYPE != TOK_RPAREN) {
                u16 decl = PARSE_PARAM_DECLARATOR();
                if (decl == 0) {
                    C_DECL_SYMBOL_FLAGS = saved;
                    RESTORE_SCOPE();
                    PARAM_LIST_KIND = 0;
                    return 0;
                }
                type = BCC_STMT_BIND_TYPE(decl, type);
            } else
                PARAM_NAME = 0;
            C_DECL_SYMBOL_FLAGS = saved;
            list = BCC_STMT_ADD_FIELD(list, PARAM_NAME, type, C_DECL_STORAGE_CLASS);
            if (TOKEN_TYPE != TOK_COMMA) {
                PARAM_LIST_KIND = 1;
                break;
            }
            next_token();
            if (TOKEN_TYPE == TOK_ELLIPSIS) {
                next_token();
                PARAM_LIST_KIND = 3;
                break;
            }
            if (TOKEN_STARTS_TYPE(TOKEN_TYPE))
                continue;
            REPORT_AND_SKIP(TOKEN_TYPE == TOK_RPAREN ? MSG_DECLARATION_WAS : MSG_EXPECTED_233, 0);
            RESTORE_SCOPE();
            PARAM_LIST_KIND = 0;
            return 0;
        }
        RESTORE_SCOPE();
        if (TOKEN_TYPE != TOK_RPAREN) {
            REPORT_AND_SKIP(MSG_EXPECTED_233, 0);
            PARAM_LIST_KIND = 0;
            return 0;
        }
        if (list && TYPE_B(CPARM_W(list, CPARM_TYPE), TYPE_C_KIND) == TK_VOID && CPARM_W(list, CPARM_NEXT) == 0 &&
            CPARM_W(list, CPARM_NAME) == 0)
            list = 0;
        return list;
    }
#undef RESTORE_SCOPE
    if (!input) {
        REPORT_AND_SKIP(MSG_PARAMETER_NAMES_ARE, 0);
        PARAM_LIST_KIND = 0;
        return 0;
    }
    BCC_STMT_FUNCTION_NEAR();
    list = 0;
    for (;;) {
        if (TOKEN_TYPE != TOK_IDENT) {
            REPORT_AND_SKIP(MSG_EXPECTED_233, 0);
            C_DECL_SCOPE = 0;
            PARAM_LIST_KIND = 0;
            return 0;
        }
        list = BCC_STMT_ADD_FIELD(list, (u16)TOKEN_CONST_VALUE, 0, 0);
        next_token();
        if (TOKEN_TYPE == TOK_RPAREN)
            break;
        if (TOKEN_TYPE != TOK_COMMA) {
            REPORT_AND_SKIP(MSG_EXPECTED_202, 0);
            C_DECL_SCOPE = 0;
            PARAM_LIST_KIND = 0;
            return 0;
        }
        next_token();
    }
    C_OLD_STYLE_PARAM_LIST = list;
empty:
    PARAM_LIST_KIND = 2;
    return 0;
}

#define MODS(i) B(fp_add(C_DECL_MODIFIERS_P, (i)))

/* one declarator into a DCLR tree, recursively for '*' and parentheses, then any number of
   () and [] suffixes; level is the name rule.  A pointer may be followed by const or
   volatile and by a string literal naming its base (FLUSH_PENDING_POOL).  Array sizes must
   be positive constants.  1.01: no stack check (2.0's "out of memory" test of SP); the
   modifier structure, 4 bytes under -a, comes whole from BCC_STMT_BEGIN's DX:AX (its pad
   byte C_DECL_MODIFIERS's) and goes whole to NEW_DECLARATOR_NODE */
u16 PARSE_DECLARATOR_TREE(u16 input, i16 level)
{
    u16 node;
    u32 local = BCC_STMT_BEGIN(W(fp_add(C_DECL_MODIFIERS_P, 2)), W(C_DECL_MODIFIERS_P));
#define LOCAL_FIRST ((i8)local)
#define LOCAL_SECOND ((i8)(local >> 8))
#define NODE(k, v, a, b, f) NEW_DECLARATOR_NODE((k), (v), (a), (b), (f), (u16)(local >> 16), (u16)local)
    MODS(1) = 0;
    MODS(0) = 0;
    MODS(2) = 0;
    if (TOKEN_TYPE == TOK_STAR) {
        next_token();
        i16 flags = PARSE_CV_QUALIFIERS();
        u16 second;
        if (TOKEN_TYPE == TOK_STRING) {
            second = FLUSH_PENDING_POOL();
            next_token();
        } else
            second = 0;
        node = PARSE_DECLARATOR_TREE(input, level);
        if (!node)
            return 0;
        return NODE(TK_NEAR_PTR, 0, node, second, (u8)flags);
    }
    DECLARATOR_NAME = 0;
    if (TOKEN_TYPE == TOK_LPAREN) {
        next_token();
        if (TOKEN_TYPE != TOK_RPAREN) {
            node = PARSE_DECLARATOR_TREE(input, level);
            if (!node)
                return 0;
        } else if (level <= 0) {
            node = NODE(TK_FUNCTION, 0, 0, 0, 0);
            local &= 0xFFFF0000UL;                     /* local.first=0; local.second=0 */
        } else {
            REPORT_AND_SKIP(MSG_NEED_IDENTIFIER, 0);
            return 0;
        }
        next_token();
    } else {
        if (TOKEN_TYPE == TOK_IDENT && level >= 0) {
            DECLARATOR_NAME = (u16)TOKEN_CONST_VALUE;
            DECLARATOR_NAME_LINE = TOKEN_LINE;
            DECLARATOR_NAME_FILE = TOKEN_FILE_NODE;
            next_token();
        } else if (level > 0) {
            REPORT_AND_SKIP(MSG_NEED_IDENTIFIER, 0);
            return 0;
        }
        node = NODE(0, 0, 0, 0, 0);
    }
    LOGICAL_LINE = CURRENT_LINE;
    if (TOKEN_TYPE != TOK_LPAREN && TOKEN_TYPE != TOK_LBRACKET && LOCAL_SECOND != 0 && LOCAL_SECOND != MOD_NEAR &&
        LOCAL_SECOND != MOD_HUGE && LOCAL_SECOND != MOD_FAR)
        REPORT_ERROR(MSG_CONFLICTING_TYPE);
    i16 array = 0;
    while (TOKEN_TYPE == TOK_LPAREN || TOKEN_TYPE == TOK_LBRACKET) {
        if (TOKEN_TYPE != TOK_LBRACKET) {
            next_token();
            u16 size = DECLARATOR_NAME, scope = DECLARATOR_NAME_LINE, line = DECLARATOR_NAME_FILE;
            u16 params = PARSE_PARAMETER_LIST(input);
            DECLARATOR_NAME = size;
            DECLARATOR_NAME_LINE = scope;
            DECLARATOR_NAME_FILE = line;
            if (PARAM_LIST_KIND == 0)
                return 0;
            i16 flags = 0;
            if (PARAM_LIST_KIND == 2) {
                input = 0;
                params = 0;
                flags = FF_NO_PROTOTYPE;
            } else if (PARAM_LIST_KIND == 3) {
                if (LOCAL_FIRST != CC_CDECL && LOCAL_FIRST != 0)
                    REPORT_ERROR(MSG_CONFLICTING_TYPE);
                flags = FF_ELLIPSIS;
            }
            node = NODE(TK_FUNCTION, 0, node, params, (u8)flags);
        } else {
            if (LOCAL_SECOND == MOD_HUGE) {
                local = (local & 0xFFFF00FFUL) | (u32)MOD_FAR << 8;
                array = 1;
            } else if (LOCAL_SECOND != 0 && LOCAL_SECOND != MOD_NEAR && LOCAL_SECOND != MOD_FAR)
                REPORT_ERROR(MSG_CONFLICTING_TYPE);
            next_token();
            if (TOKEN_TYPE != TOK_RBRACKET) {
                u16 size = DECLARATOR_NAME;
                if (!PARSE_CONSTANT_EXPR(1))
                    return 0;
                DECLARATOR_NAME = size;
                if (TOKEN_CONST_VALUE <= 0) {
                    REPORT_ERROR(MSG_ARRAY_MUST_HAVE_LEAST);
                    TOKEN_CONST_VALUE = 1;
                }
                node = NODE(TK_ARRAY, TOKEN_CONST_VALUE, node, 0, (u8)array);
                TOKEN_PUSHED_BACK = 1;
            } else
                node = NODE(TK_ARRAY, 0, node, 0, (u8)array);
        }
        next_token();
        LOGICAL_LINE = CURRENT_LINE;
    }
    return node;
#undef LOCAL_FIRST
#undef LOCAL_SECOND
#undef NODE
}
