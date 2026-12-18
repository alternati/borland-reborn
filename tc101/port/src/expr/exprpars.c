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
   constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   REPORT_INCOMPATIBLE_TYPE (the source the same); BUILD_SUBSCRIPT, PROMOTE_CALL_ARGS,
   STBIN3, STBIN7, STCVTA, STDEFARG (the same but for names and constants). */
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

#define KIND(n) EXPR_W((n), EXPR_KIND)
#define RIGHT(n) EXPR_W((n), EXPR_RIGHT)
#define TYPE_OF(n) EXPR_W((n), EXPR_TYPE)
#define FLAGS(n) EXPR_FLAGS_AT(KIND(n))
#define TOKEN_TYPE W(TOKEN_TYPE_P)
#define DIAG_NAME_BUFFER W(DIAG_NAME_BUFFER_P)
#define OPTION_CALLING_CONVENTION B(OPTION_CALLING_CONVENTION_P)
#define MODEL_FAR_CODE B(MODEL_FAR_CODE_P)
#define CODE_SEGMENT_ID W(CODE_SEGMENT_ID_P)

/* the hooks */
static u16 mode_type(u16 kind) { return (u16)CALL_FAR(MODE_HOOK, A16(kind)); }
static u16 new_const(u16 type, u32 value)
{
    return (u16)CALL_FAR(NEW_CONST_NODE_HOOK, A16(type), A32(value));
}

/* an undeclared identifier called (followed by '(') is declared an extern function of
   IMPLICIT_FUNCTION_TYPE (int f()) with the default calling convention and code model,
   with "no declaration for function" unless WARN_PRO_FLAG is set */
void STDEFARG(u16 name)
{
    if (TOKEN_TYPE == 1 && !LOOKUP_SYMBOL(name, C_DECL_SCOPE, 0)) {
        if (!WARN_PRO_FLAG) {
            DIAG_NAME_BUFFER = 0;
            REPORT_WARNING(MSG_NO_DECLARATION, NAME_TEXT_COPY(name));
        }
        u16 flags = 0;
        if (OPTION_CALLING_CONVENTION == 1)
            flags = 0x400;
        else if (OPTION_CALLING_CONVENTION == 2)
            flags = 0x2000;
        if (MODEL_FAR_CODE)
            flags |= 0x10;
        DECLARE_SYMBOL(name, C_DECL_SCOPE, 0, 2, IMPLICIT_FUNCTION_TYPE, MODEL_FAR_CODE ? 0xFFFF : CODE_SEGMENT_ID, flags);
    }
}

/* a[i] (either operand the pointer) as *(a + i * element size); _seg pointers go through
   TYPECHECK_OPERATOR's + */
u16 BUILD_SUBSCRIPT(u16 left, u16 right)
{
    if (!TYPE_OF(left))
        return left;
    if (!TYPE_OF(right))
        return right;
    if (KIND(left) == TK_SEG_PTR || KIND(right) == TK_SEG_PTR)
        right = TYPECHECK_OPERATOR(8, left, right);
    else if (FLAGS(left) & 0x14) {
        right = SCALE_INDEX(right, left);
        right = new_node(8, TYPE_OF(left), left, right);
    } else {
        left = SCALE_INDEX(left, right);
        right = new_node(8, TYPE_OF(right), right, left);
    }
    return TYPECHECK_OPERATOR(0x31, right, 0);
}

/* the default argument promotions of a call without a prototype over the argument list:
   float to double, small integers and enums to int; a struct argument gets "structure
   passed by value" */
u16 PROMOTE_CALL_ARGS(u16 expression)
{
    u16 item;
    if (!expression)
        return 0;
    if (OP(expression) == 0x2B) {
        u16 rest = PROMOTE_CALL_ARGS(LEFT(expression));
        LEFT(expression) = rest;
        item = RIGHT(expression);
    } else
        item = expression;
    if (KIND(item) == TK_STRUCT)
        REPORT_WARNING(MSG_STRUCTURE_PASSED_VALUE);
    else {
        if (KIND(item) == TK_FLOAT)
            item = CONVERT_EXPRESSION_TYPE(item, mode_type(10));
        else
            item = STCVT6(item);
        if (OP(expression) == 0x2B)
            RIGHT(expression) = item;
        else
            expression = item;
    }
    return expression;
}

/* *(member type *)(p + offset) for the struct pointer node and member record (the C
   layout).  The pointer keeps its kind, qualifiers and base (huge becomes far); a _seg
   pointer plus offset becomes far (2Dh).  A bitfield member is wrapped in a bitfield node */
u16 STCVTA(u16 node, u16 member)
{
    u16 owner = MEMBER_W(member, MEMB_C_TYPE);
    u16 kind = KIND(node);
    u16 type = TYPE_OF(node);
    if (kind == 16)
        kind = 15;
    type = NEW_POINTER_TYPE(owner, (u8)kind, TYPE_SC(type, TYPE_C_PTR_QUALS), TYPE_W(type, TYPE_C_PTR_BASE), TYPE_SC(type, TYPE_C_FUNC_FLAGS));
    node = CONVERT_EXPRESSION_TYPE(node, type);
    if (MEMBER_W(member, MEMB_C_OFFSET)) {
        u16 int_type = mode_type(5);
        u16 offset = new_const(int_type, MEMBER_W(member, MEMB_C_OFFSET));
        u16 op;
        if (kind == 14) {
            type = NEW_POINTER_TYPE(owner, 15, TYPE_SC(type, TYPE_C_PTR_QUALS), 0, 0);
            op = 0x2D;
        } else
            op = 8;
        node = new_node(op, type, node, offset);
        node = FOLD_EXPRESSION(node);
    }
    node = TYPECHECK_OPERATOR(0x31, node, 0);
    if (MEMBER_B(member, MEMB_C_BIT_WIDTH))
        node = (u16)CALL_FAR(NEW_BITFIELD_NODE_HOOK, A16(node), A16(owner), A16(MEMBER_B(member, MEMB_C_BIT_WIDTH)),
                             A16(MEMBER_B(member, MEMB_C_BIT_OFFSET)));
    return node;
}

/* a condition operand: comparisons, && || and ! as they are, anything else (x != 0); an
   assignment used as a condition gets "possibly incorrect assignment" */
u16 STBIN3(u16 node)
{
    if (OP(node) == 18)
        REPORT_WARNING(MSG_POSSIBLY_INCORRECT);
    i16 op = (i16)OP(node);
    if ((op >= 29 && op <= 34) || op == 39 || op == 40 || op == 48)
        return node;
    return TYPECHECK_OPERATOR(0x1E, node, new_const(PLAIN_INT_TYPE, 0));
}

/* 1 when a member of the struct type has a flag in mask (MEMB_C_FLAGS; mask 1 probably
   "const") */
i16 STBIN7(u16 type, u16 mask)
{
    for (u16 member = TYPE_W(type, TYPE_C_MEMBERS); member; member = MEMBER_W(member, MEMB_NEXT))
        if (mask & MEMBER_B(member, MEMB_C_FLAGS))
            return 1;
    return 0;
}


void REPORT_INCOMPATIBLE_TYPE(void)
{
    REPORT_ERROR(MSG_INCOMPATIBLE_TYPE);
}
