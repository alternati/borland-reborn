/* exprpars.c: from tc101/tcc/src/expr/EXPRPARS.C (overlay ovr125): the expression parser of
   the C front end (STMTC.C's side), which checks types as it parses: every operator node is
   built through TYPECHECK_OPERATOR, which inserts the conversions and reports errors at once,
   from the C front end's node constructors (EXPRMAKE.C, through NEW_EXPR_NODE_HOOK and the
   other hooks).  An error gives the error node STCVT8() (operator 0, kind 0), which later
   checks pass through quietly.  STEVALN is a precedence-climbing parser for binary operators;
   STUNARY parses prefix operators, primary expressions and the postfix chain;
   PARSE_CONSTANT_EXPR wraps it for constant expressions (array bounds, bitfields, enumerators,
   case labels, #if), leaving the value in TOKEN_CONST_VALUE.

   The parser works on TOKEN_TYPE (the current token) with one pushed-back token
   (TOKEN_PUSHED_BACK); a constant's or identifier's value is in TOKEN_CONST_VALUE, its kind in
   TOKEN_AUX.  Tokens (TOKEN.H): 1 (, 2 ), 3 [, 4 ], 8 comma, 16h +, 17h -, 18h *, 1Bh &, 21h
   :, 2Ah !, 2Bh ~, 2Ch sizeof, 2Dh ++, 2Eh --, 2Fh ., 30h ->, 31h identifier, 32h and 65h
   integer constants, 33h floating constant, 34h string literal, 9 "...".  The original is
   written with register pseudo-variables to keep its register use; here they are ordinary
   locals.  STEVALN's "out of memory" stack check is STACK_CHECK (native/stack.c).

   Carried from bc20/port/src/expr/exprpars.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): PARSE_EXPRESSION, STBIN10, STCVT8 (the source the same);
   ADD_HIDDEN_RETURN_ARG, STBIN2, STBIN9, STCVTD (the source the same but for names and
   constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#undef READ_UNARY

#define OP(n) EXPR_W((n), EXPR_OP)
#define LEFT(n) EXPR_W((n), EXPR_LEFT)

static u16 new_node(u16 op, u16 type, u16 left, u16 right)
{
    return (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(op), A16(type), A16(left), A16(right));
}

/* a whole expression (with commas unless mode stops them); unary is an identifier the
   caller already read, or 0 */
u16 PARSE_EXPRESSION(u16 unary, i16 mode)
{
    return STEVALN(0, unary, mode, 0, 2);
}

/* the far address of the temporary value (of struct type) in front of the argument list
   (list cells, operator 43) */
u16 ADD_HIDDEN_RETURN_ARG(u16 type, u16 expression, u16 value)
{
    u16 result = (u16)CALL_FAR(NEW_SYMBOL_NODE_HOOK, A16(5), A16(type), A16(value), A16(0), A16(0));
    u16 pointer = NEW_POINTER_TYPE(type, 15, 0, 0, 0);
    result = new_node(50, pointer, result, 0);
    if (!expression)
        return result;
    if (OP(expression) != 43)
        return new_node(43, type, result, expression);
    u16 item = expression;
    while (OP(LEFT(item)) == 43)
        item = LEFT(item);
    u16 cell = new_node(43, type, result, LEFT(item));
    LEFT(item) = cell;
    return expression;
}

/* the error node (operator 0, no type) */
u16 STCVT8(void)
{
    return new_node(0, 0, 0, 0);
}

/* &node, the pointer modifier for PTR_TYPE_FOR_MODIFIER: force 10 (huge), a far symbol
   (CSYM flag 10h) 9 (far), a local or parameter when DS may differ from SS and data is
   near 3 (probably an SS-based near pointer) */
u16 STCVTD(u16 type, u16 node, u16 force)
{
    u16 mode = 0;
    if (force)
        mode = 10;
    else if (OP(node) == 1 && (CSYM_W(LEFT(node), CSYM_FLAGS) & 0x10))
        mode = 9;
    else if ((OP(node) == 5 || OP(node) == 6 || OP(node) == 7) && !MODEL_FAR_DATA && OPTION_DS_NOT_SS)
        mode = 3;
    u16 pointer = PTR_TYPE_FOR_MODIFIER(type, (i8)(EXPR_B(node, EXPR_QUAL_FLAGS) & 3), 0, (i8)mode);
    return new_node(0x32, pointer, node, 0);
}

/* 1 for a register variable (leaf 5 with CSYM flag 8, or leaf 4), whose address cannot be
   taken */
i16 STBIN2(u16 node)
{
    if (OP(node) == 5)
        return CSYM_W(LEFT(node), CSYM_FLAGS) & 8;
    return OP(node) == 4;
}

/* 1 for a symbol leaf without EXPR_QUAL_FLAGS bit 4 (bit 4 probably marks a variable in
   the default data group) */
i16 STBIN9(u16 node)
{
    return OP(node) == 1 && !(EXPR_W(node, EXPR_QUAL_FLAGS) & 4);
}

/* 1 when value is the string literal symbol C_STRING_LITERAL_SYMBOL */
i16 STBIN10(u16 value)
{
    return value == C_STRING_LITERAL_SYMBOL;
}
