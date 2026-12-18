/* callchk.c: from tc101/tcc/src/expr/CALLCHK.C (overlay ovr058): analysis of a function call node (operator
   36h: EXPR_LEFT the callee, EXPR_RIGHT a list of MAKE_LIST_NODE cells, the argument in
   each cell's EXPR_RIGHT and the next cell in its EXPR_LEFT).  The callee is analysed, in
   C++ an overload picked (PREPARE_CALL, which may give back code to run first), and the
   arguments are converted to their parameters' types (C5ARG in C, CONVERT_ARGUMENT in
   C++) or given the default promotions where no parameter matches (C5WRAP).  Storage
   class 0Ah, probably a built-in function, is exempt from the promotions and from the "no
   prototype" warning.  A function returning a structure gets a hidden result slot
   (C5VALUE); in C++ a call to an inline function may be expanded in place.

   Carried from bc20/port/src/expr/callchk.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): REPORT_ARGUMENT_MISMATCH (the source the same);
   C5VALUE (the same but for names and constants); the file's other functions are not
   translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ANALYZE_CALL, C5ARG, C5WRAP (the same but for names and constants).

   1.01: MSG_TYPE_MISMATCH_77 4Ch (2.0: 4Dh). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "fields.h"
#include "token.h"
#include "exprop.h"

/* a call returning a structure (other than a plain 1, 2 or 4 byte one) or a member
   function pointer: the address of a place for the result goes in as a hidden first
   argument and the call becomes *(call, &place).  The place is a copy of other when that
   is a compatible destination, else a new local temporary, destroyed at the end of the
   full expression in C++.  The cast is to a far pointer (kind 0Fh); token 18h (*) makes
   the dereference.  Only the low word of the size is kept, as in the original. */
u16 C5VALUE(u16 node, u16 other)
{
    u16 first, size = (u16)TYPE_SIZE(EXPR_W(node, EXPR_TYPE));
    if (!(TYPE_B(EXPR_W(node, EXPR_TYPE), TYPE_ATTRS) & 4) && (size == 1 || size == 2 || size == 4))
        return node;
    if (other && !TYPES_COMPATIBLE(EXPR_W(other, EXPR_TYPE), EXPR_W(node, EXPR_TYPE), 1))
        other = 0;
    if (!other) {
        u16 record = CREATE_LOCAL_TEMP(EXPR_W(node, EXPR_TYPE));
        first = ANALYZE_EXPRESSION(MAKE_SYMBOL_NODE(record), 0, 0);
        if (CPP_MODE) {
            u16 symnode = MAKE_SYMBOL_NODE(record);
            u16 temps = REGISTER_TEMP_DESTRUCTOR(symnode, EXPR_W(node, EXPR_TYPE), SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS));
            SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) = temps;
        }
    } else
        first = COPY_EXPR_TREE(other);
    u16 pointer = MAKE_POINTER_TYPE(EXPR_W(node, EXPR_TYPE), 0x0F, 0);
    u16 address = MAKE_ADDRESS_OF(first);
    u16 second = ANALYZE_EXPRESSION(MAKE_CAST_NODE(pointer, address), 0, 0);
    u16 list = MAKE_LIST_NODE(COPY_EXPR_TREE(second), EXPR_W(node, EXPR_RIGHT));
    EXPR_W(node, EXPR_RIGHT) = list;
    EXPR_B(EXPR_W(node, EXPR_RIGHT), EXPR_NODE_FLAGS) |= 1;
    return ANALYZE_EXPRESSION(MAKE_UNARY_NODE(0x18, JOIN_COMMA_EXPR(node, second)), 0, 0);
}


/* the called function's name for a message: decorated in C++ */
static i32 symbol_text(u16 symbol)
{
    return (i32)(CPP_MODE ? FORMAT_SYMBOL(symbol) : SYMBOL_NAME_TEXT(symbol));
}

/* a bad argument, reported at its source line.  error is the base message (77): one more
   when the parameter has a name (printed instead of the position), two more when the
   called symbol is unknown, which picks among messages 77 to 80.  The first message
   argument is a number or a text pointer in the same 32 bits. */
void REPORT_ARGUMENT_MISMATCH(u16 expression, u16 formal, u16 symbol, i16 position, u16 error)
{
    i32 first, second;
    if (!FORMAL_W(formal, FORMAL_NAME))
        first = position;
    else {
        first = (i32)NAME_TEXT_COPY(FORMAL_W(formal, FORMAL_NAME));
        ++error;
    }
    if (symbol)
        second = symbol_text(symbol);
    else {
        second = 0;
        error += 2;
    }
    REPORT_DIAGNOSTIC_AT((i16)error, first, second, EXPR_W(expression, EXPR_SRC_LINE), 0);
}

/* the entry point for a call node; other as in CHECK_CALL_ARGUMENTS */
u16 ANALYZE_CALL(u16 expression, u16 other)
{
    u16 node = expression;
    u16 left = ANALYZE_EXPRESSION(EXPR_W(node, EXPR_LEFT), 0, 0);
    EXPR_W(node, EXPR_LEFT) = left;
    u16 selected = 0;
    if (CPP_MODE) {
        u16 mark = scratch_mark();
        farptr sp = scratch_alloc(2);
        W(sp) = 0;
        node = PREPARE_CALL(node, sp);
        selected = W(sp);
        scratch_release(mark);
    }
    u16 type = EXPR_W(EXPR_W(node, EXPR_LEFT), EXPR_TYPE);
    if (TYPE_W(type, TYPE_KIND) != TK_FUNCTION &&
        !((EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & 0x14) && TYPE_W(TYPE_W(type, TYPE_TARGET), TYPE_KIND) == TK_FUNCTION) &&
        TYPE_W(type, TYPE_KIND) != TK_UNDEFINED)
        return REPORT_EXPR_ERROR_PLAIN(MSG_CALL_NONFUNCTION, node);
    if (EXPR_W(node, EXPR_OP) == 0x36)
        node = CHECK_CALL_ARGUMENTS(node, other);
    return ANALYZE_EXPRESSION(JOIN_COMMA_EXPR(selected, node), 0, 0);
}

#define KIND_OF(node) TYPE_W(EXPR_W((node), EXPR_TYPE), TYPE_KIND)

/* (C) one argument, analysed with its parameter's type as the wanted type and converted
   to it; void values and incompatible types are errors */
u16 C5ARG(u16 expression, u16 formal, u16 symbol, i16 position)
{
    u16 type = FORMAL_W(formal, FORMAL_TYPE);
    u16 node = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(expression, type, 0));
    if (KIND_OF(node) == TK_VOID)
        return REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT, node);
    node = NULL_CONSTANT_TO_POINTER(type, node);
    if (C7_TYPE_COMPAT(type, EXPR_W(node, EXPR_TYPE), 1))
        return CONVERT_EXPR_TO_TYPE(type, NODE_ENUM_TO_INT(node), 0);
    REPORT_ARGUMENT_MISMATCH(node, formal, symbol, position, MSG_TYPE_MISMATCH_77);
    return REPORT_EXPR_ERROR_PLAIN(0, node);
}

#define FLAGS_OF(node) EXPR_FLAGS_AT(KIND_OF(node))

/* the default argument promotions for an argument with no parameter to match: void and
   classes that need a constructor (TYPE_ATTRS bit 4) are errors, enums and small integers
   become int (long for the long kinds), float becomes double */
u16 C5WRAP(u16 expression)
{
    u16 node = NODE_ENUM_TO_INT(CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(expression, 0, 0)));
    if (KIND_OF(node) == TK_VOID)
        node = REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT, node);
    else if ((FLAGS_OF(node) & 0x40) && (TYPE_B(EXPR_W(node, EXPR_TYPE), TYPE_ATTRS) & 4))
        node = REPORT_EXPR_ERROR(MSG_ITEMS_TYPE_NEED, (farptr)FORMAT_TYPE(EXPR_W(node, EXPR_TYPE)), 0, node);
    else if (FLAGS_OF(node) & 1)
        node = CONVERT_EXPR_TO_TYPE((i16)KIND_OF(node) > TK_UINT ? LONG_TYPE : INT_TYPE, node, 0);
    else if ((FLAGS_OF(node) & 2) && (i16)KIND_OF(node) < TK_LDOUBLE)
        node = CONVERT_EXPR_TO_TYPE(DOUBLE_TYPE, node, 0);
    return node;
}
