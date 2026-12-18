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
   whose address the caller passes, in the scratch area.  PARSE_DECLARATOR_TREE's "out of
   memory" stack check is STACK_CHECK (native/stack.c).

   Carried from bc20/port/src/parser/cdeclr.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_STMT_DECL_NEW, PARSE_ABSTRACT_DECLARATOR, PARSE_PARAM_DECLARATOR
   (the source the same); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   REPORT_TYPE_NOT_ALLOWED (the source the same); BCC_STMT_BIND_TYPE (the same but for names
   and constants).

   1.01: BCC_STMT_BIND_TYPE reads the C layout's kind byte TYPE_C_KIND (0) and
   TYPE_C_ARRAY_HUGE, where bc20/port's TYPE_KIND is the C++ record's word at 2 in 1.01.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PARSE_CV_QUALIFIERS (the same but for names and constants). */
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

/* the next token: the pushed-back one, or a new one from the lexer */
static u16 next_token(void)
{
    if (TOKEN_PUSHED_BACK) {
        TOKEN_PUSHED_BACK = 0;
        return TOKEN_TYPE;
    }
    return (u16)LEX_NEXT_TOKEN();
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
