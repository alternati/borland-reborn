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
   STBIN3, STBIN7, STCVTA, STDEFARG (the same but for names and constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   APPLY_BASED_POINTER_C, BUILD_FUNCTION_CALL, PARSE_TYPE_NAME_PAREN,
   POINTER_KIND_COMPATIBLE, POINTER_TARGETS_COMPATIBLE, RESOLVE_IDENTIFIER, STCVT5, STCVT6,
   STCVTB, STCVTC (the same but for names and constants); STCVT9 (the source the same).

   1.01: the C layout by its names (TYPE_C_KIND, TYPE_C_ELEMENT, TYPE_C_ARRAY_HUGE) where
   bc20/port's C named 2.0's TYPE_KIND, TYPE_TARGET, TYPE_PARAMS; the token record 20 bytes;
   the based pointer's base text is in STRING_POOL_SEG (2.0: POOL_HASH).

   Stage 10c part 4 carries STCVT3 (set aside in part 3): its status word is a scratch word,
   and replay.c maps TCC.EXE's stack address of it onto that word only below the arguments. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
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

#define TOKEN_RECORD_SIZE 20    /* 1.01: 20 bytes (2.0: 19) */

/* the next token: the pushed-back one, or a new one from the lexer */
static u16 next_token(void)
{
    if (TOKEN_PUSHED_BACK) {
        TOKEN_PUSHED_BACK = 0;
        return TOKEN_TYPE;
    }
    return (u16)LEX_NEXT_TOKEN();
}

/* the C version of APPLY_BASED_POINTER: the based pointer's base text (from POOL_HASH)
   parsed, base + pointer returned; the node unchanged on a syntax error */
u16 APPLY_BASED_POINTER_C(u16 node)
{
    u8 saved[TOKEN_RECORD_SIZE];
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        saved[i] = B(fp_add(TOKEN_TYPE_P, i));
    BCC_INPUT_STRING_PTR(FP_OFF(STRING_POOL_SEG_P), TYPE_W(TYPE_OF(node), TYPE_C_PTR_BASE));
    next_token();
    u16 base = PARSE_EXPRESSION(0, 0);
    if (!base)
        return node;
    if (TOKEN_TYPE != 7) {
        REPORT_AND_SKIP(MSG_EXPRESSION_SYNTAX, 0);
        return node;
    }
    POP_INPUT_CONTEXT(1);
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        B(fp_add(TOKEN_TYPE_P, i)) = saved[i];
    return TYPECHECK_OPERATOR(8, base, node);
}

/* checks and converts the arguments left against the parameter list status of the
   function named right (0 if called through a pointer); parameters left over give "too few
   parameters in call".  flags is the function's ellipsis bit (4).  status lives in a
   scratch word: TCC.EXE passes STCVT4 its own argument's address (&status), which replay
   maps onto it (replay.c, mapped) */
u16 STCVT3(u8 flags, u16 status, u16 left, u16 right)
{
    u16 mark = scratch_mark();
    farptr list = scratch_alloc(2);
    W(list) = status;
    left = STCVT4(flags, list, left, right);
    status = W(list);
    scratch_release(mark);
    if (status) {
        DIAG_NAME_BUFFER = 0;
        REPORT_ERROR(right ? MSG_TOO_FEW_PARAMETERS_46 : MSG_TOO_FEW_PARAMETERS, NAME_TEXT_COPY(right));
    }
    return left;
}

/* the call of expression (a function or a pointer to one) with the argument list value.
   A direct call: an intrinsic (class 10) checks its arguments with CHECK_EMIT_ARGUMENTS;
   a far function outside the current code segment gets CSYM flag 100h.  With a prototype
   the arguments are checked and converted (STCVT3); without one they get the default
   promotions and "call to function with no prototype".  A struct result other than 1, 2
   or 4 bytes comes through a temporary whose address is a hidden first argument; the call
   then reads (call, temp) */
u16 BUILD_FUNCTION_CALL(u16 expression, u16 value)
{
    u16 status, special = 0;
    if (KIND(expression) == TK_UNDEFINED)
        return expression;
    u16 item = TYPE_OF(expression);
    if (!((EXPR_FLAGS_AT(TYPE_B(item, TYPE_C_KIND)) & 20) && TYPE_B(TYPE_W(item, TYPE_C_TARGET), TYPE_C_KIND) == TK_FUNCTION)) {
        REPORT_ERROR(MSG_CALL_NONFUNCTION);
        return STCVT8();
    }
    item = TYPE_W(item, TYPE_C_TARGET);
    if (OP(expression) == EOP_ADDR && OP(LEFT(expression)) == 1) {
        expression = LEFT(expression);
        u16 record = LEFT(expression);
        status = CSYM_W(record, CSYM_NAME);
        if (CSYM_B(record, CSYM_CLASS) == 10)
            special = 1;
        else if ((TYPE_B(item, TYPE_C_FUNC_FLAGS) & 1) && CSYM_W(record, CSYM_SEGMENT) != CODE_SEGMENT_ID)
            CSYM_W(record, CSYM_FLAGS) |= 256;
    } else {
        expression = new_node(49, item, expression, 0);
        status = 0;
    }
    u16 type = TYPE_W(item, TYPE_C_PARAMS);
    CALL_ARGUMENT_NUMBER = 1;
    CALL_FUNCTION_EXPR = expression;
    value = FOLD_EXPRESSION(value);
    if (!(TYPE_B(item, TYPE_C_FUNC_FLAGS) & 8)) {
        u8 flags = TYPE_B(item, TYPE_C_FUNC_FLAGS) & 4;
        value = STCVT3(flags, type, PROMOTE_CALL_ARGS(value), status);
    } else if (!special) {
        value = PROMOTE_CALL_ARGS(value);
        if (OP(expression) == 1) {
            DIAG_NAME_BUFFER = 0;
            REPORT_WARNING(MSG_CALL_FUNCTION_NO, NAME_TEXT_COPY(status));
        } else
            REPORT_WARNING(MSG_CALL_FUNCTION_NO_360);
    } else {
        value = FOLD_EXPRESSION(value);
        CHECK_EMIT_ARGUMENTS(CSYM_W(LEFT(expression), CSYM_OFFSET), value);
    }
    item = TYPE_W(item, TYPE_C_TARGET);
    if (TYPE_B(item, TYPE_C_KIND) == TK_ENUM)
        item = TYPE_W(item, TYPE_C_SIZE) == 1 ? mode_type(1) : PLAIN_INT_TYPE;
    else if (TYPE_B(item, TYPE_C_KIND) == TK_STRUCT) {
        u16 size = TYPE_W(item, TYPE_C_SIZE);
        if (size != 1 && size != 2 && size != 4) {
            u16 temporary = (u16)CALL_FAR(NEW_TEMPORARY_HOOK, A16(item));
            value = ADD_HIDDEN_RETURN_ARG(item, value, temporary);
            expression = new_node(54, PLAIN_INT_TYPE, expression, value);
            value = (u16)CALL_FAR(NEW_SYMBOL_NODE_HOOK, A16(5), A16(item), A16(temporary), A16(0), A16(0));
            return new_node(42, item, expression, value);
        }
    }
    return new_node(54, item, expression, value);
}

/* "type-name )" after a '(' (casts and sizeof); a storage class is an error */
u16 PARSE_TYPE_NAME_PAREN(void)
{
    u16 stmt = BCC_STMT_BUILD();
    if (C_DECL_STORAGE_CLASS)
        REPORT_ERROR(MSG_STORAGE_CLASS_NOT_258, DSPTR(STORAGE_CLASS_NAMES_AT(C_DECL_STORAGE_CLASS)));
    if (!stmt)
        return 0;
    u16 type = PARSE_ABSTRACT_DECLARATOR();
    if (!type)
        return 0;
    if (TOKEN_TYPE != 2) {
        REPORT_AND_SKIP(MSG_EXPRESSION_SYNTAX, 0);
        return 0;
    }
    next_token();
    return BCC_STMT_BIND_TYPE(type, stmt);
}

/* 1 when a pointer of type right may be used as left as far as pointer kinds go:
   anything to huge, far to anything but huge, _seg only to _seg, near only to near with
   the same segment mode */
i16 POINTER_KIND_COMPATIBLE(u16 left, u16 right)
{
    switch (TYPE_B(right, TYPE_C_KIND)) {
    case 14: return TYPE_B(left, TYPE_C_KIND) == TK_SEG_PTR;
    case 16: return 1;
    case 15: return TYPE_B(left, TYPE_C_KIND) != TK_HUGE_PTR;
    case 13: return TYPE_B(left, TYPE_C_KIND) == TK_NEAR_PTR && TYPE_B(left, TYPE_C_FUNC_FLAGS) == TYPE_B(right, TYPE_C_FUNC_FLAGS);
    }
    return 0;
}

/* 1 when two C pointer types have compatible kinds and targets (void * matches anything);
   mode goes to TYPE_RECORDS_COMPATIBLE */
i16 POINTER_TARGETS_COMPATIBLE(u16 left, u16 right, i16 mode)
{
    if (!POINTER_KIND_COMPATIBLE(left, right))
        return 0;
    if (TYPE_B(TYPE_W(left, TYPE_C_TARGET), TYPE_C_KIND) == TK_VOID || TYPE_B(TYPE_W(right, TYPE_C_TARGET), TYPE_C_KIND) == TK_VOID)
        return 1;
    return TYPE_RECORDS_COMPATIBLE(TYPE_W(left, TYPE_C_TARGET), TYPE_W(right, TYPE_C_TARGET), (i8)mode);
}

/* the expression for a name: a symbol leaf (arrays and functions decayed by STCVTC).  An
   undefined name is 0 inside #if; else it is reported and entered as a class-9 symbol of
   MODE_HOOK(0) type, probably so that it is reported once */
u16 RESOLVE_IDENTIFIER(u16 name)
{
    u16 found = BUILD_SYMBOL_OPERAND(name, C_DECL_SCOPE, 0);
    if (!found) {
        if (MACRO_MODE)
            return new_const(PLAIN_INT_TYPE, 0);
        DIAG_NAME_BUFFER = 0;
        REPORT_ERROR(MSG_UNDEFINED_SYMBOL, NAME_TEXT_COPY(name));
        DECLARE_SYMBOL(name, C_DECL_SCOPE, 0, 9, mode_type(0), 0, 0);
        return STCVT8();
    }
    return STCVTC(found);
}
static u16 size_of_type(u16 type) { return (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(type)); }

/* the element size of a pointer node (or the size of another node's type) as a constant
   of PTR_SCALE_TYPE; an unknown size is an error */
u16 STCVT5(u16 node)
{
    u16 converted = size_of_type((FLAGS(node) & 0x14) ? TYPE_W(TYPE_OF(node), TYPE_C_TARGET) : TYPE_OF(node));
    if (!converted)
        REPORT_ERROR(MSG_SIZE_TYPE_UNKNOWN_ZERO);
    u16 scale_type = PTR_SCALE_TYPE(node);
    return new_const(scale_type, converted);
}

/* integral promotion: kinds listed in INTEGRAL_PROMOTION_KIND converted to the kind given
   there (char and short to int); an enum gets its int or char type in place */
u16 STCVT6(u16 node)
{
    u16 kind = KIND(node);
    if (INTEGRAL_PROMOTION_KIND_AT(kind))
        node = CONVERT_EXPRESSION_TYPE(node, mode_type(INTEGRAL_PROMOTION_KIND_AT(kind)));
    else if (kind == 0x15) {
        u16 type = TYPE_W(TYPE_OF(node), TYPE_C_TARGET) == 1 ? mode_type(1) : PLAIN_INT_TYPE;
        EXPR_W(node, EXPR_TYPE) = type;
        EXPR_W(node, EXPR_KIND) = TYPE_B(TYPE_OF(node), TYPE_C_KIND);
    }
    return node;
}

/* p->name: the member found with LOOKUP_MEMBER in the struct p points to (left the name,
   right the scope) and its access built (STCVTA), or 0 */
u16 STCVT9(u16 node, u16 left, u16 right)
{
    u16 result = LOOKUP_MEMBER(left, right, TYPE_W(TYPE_OF(node), TYPE_C_TARGET));
    if (!result)
        return 0;
    return STCVTA(node, result);
}

/* an operand kind (floating and up) the operator's flag mask does not allow, rejected with
   the message from OPERAND_KIND_MESSAGE; 1 after an error */
i16 STCVTB(u16 node, u16 mask)
{
    u16 kind = KIND(node);
    if ((i16)kind < 9 || !OPERAND_KIND_MASK_AT(kind))
        return 0;
    if (!(mask & OPERAND_KIND_MASK_AT(kind))) {
        REPORT_ERROR((i16)OPERAND_KIND_MESSAGE_AT(kind));
        return 1;
    }
    return 0;
}

static u16 decay(u16 type, u16 node, i16 flag)
{
    return (u16)CALL_FAR(DECAY_TO_POINTER_HOOK, A16(type), A16(node), A16((u16)flag));
}

/* an array value decays to a pointer to its first element (its symbol marked "address
   taken", CSYM flag 100h), a function value to a function pointer */
u16 STCVTC(u16 node)
{
    if (KIND(node) == 0x11) {
        CSYM_W(LEFT(node), CSYM_FLAGS) |= 0x100;
        node = decay(TYPE_W(TYPE_OF(node), TYPE_C_ELEMENT), node, TYPE_SC(TYPE_OF(node), TYPE_PARAMS));
    }
    if (KIND(node) == 0x12)
        node = decay(TYPE_OF(node), node, 0);
    return node;
}
