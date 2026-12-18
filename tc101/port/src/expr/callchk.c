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
   translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"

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
