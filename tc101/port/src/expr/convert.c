/* convert.c: from tc101/tcc/src/expr/CONVERT.C (overlay ovr060): the conversions every checker
   uses: building * and & nodes, decaying arrays and functions to pointers, reading a value out
   of a reference (CONVERT_TO_RVALUE), the implicit conversion of a value to a type with its
   portability warnings (CONVERT_EXPR_TO_TYPE), the check of an explicit cast (CHECK_CAST) and
   bringing the operands of a binary operator to a common type (USUAL_ARITHMETIC_CONVERSIONS,
   BALANCE_BINARY_OPERANDS).  Conversions are cast nodes (MAKE_CAST_NODE, operator 35h) that
   ANALYZE_EXPRESSION then checks; a conversion that changes nothing just retypes the operand.
   MAKE_UNARY_NODE takes token codes: 18h *, 1Bh &, 16h +, 1Dh the & of a plain function.
   RANK(k) is byte 0 of the kind's KIND_SIZE_TABLE row, its size in bytes.  Nodes made here
   copy the source position (6 bytes at node + 14h) of the node they are made from.

   Carried from bc20/port/src/expr/convert.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): MAKE_ADDRESS_OF (the source the same); IS_BIT_FIELD_NODE (the source
   the same but for names and constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   MAKE_DEREFERENCE (the source the same); IS_MODIFIABLE_NODE (the same but for names and
   constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   APPLY_BASED_POINTER, BALANCE_BINARY_OPERANDS, C7COMPAT, C7RANK, CHECK_CAST,
   MAKE_DEREF_NODE, USUAL_ARITHMETIC_CONVERSIONS (the same but for names and constants).

   1.01: the token record 20 bytes; the based pointer's base text is in STRING_POOL_SEG
   (2.0: POOL_HASH). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "fields.h"
#include "token.h"

#define TYPE_OF(node) EXPR_W((node), EXPR_TYPE)
#define RIGHT(node) EXPR_W((node), EXPR_RIGHT)

/* &node, with node's own type as the target */
u16 MAKE_ADDRESS_OF(u16 node)
{
    return C7CHAIN(node, TYPE_OF(node));
}

/* 1 for object.member where the member is a bitfield (flag 4) */
u8 IS_BIT_FIELD_NODE(u16 node)
{
    if (EXPR_W(node, EXPR_OP) != EOP_DOT)
        return 0;
    return (EXPR_B(RIGHT(node), EXPR_NODE_FLAGS) & 4) != 0;
}

#define LEFT(node) EXPR_W((node), EXPR_LEFT)

/* *node, but *&x folds back to x when the types agree */
u16 MAKE_DEREFERENCE(u16 node)
{
    if (EXPR_W(node, EXPR_OP) == EOP_ADDR &&
        TYPES_COMPATIBLE(TYPE_W(TYPE_OF(node), TYPE_TARGET), TYPE_OF(LEFT(node)), 0)) {
        u16 result = LEFT(node);
        FREE_EXPR_NODE(node);
        return result;
    }
    return MAKE_DEREF_NODE(node);
}

/* 1 when the lvalue node may be assigned (an error node counts as modifiable, so that no
   second message appears) */
u8 IS_MODIFIABLE_NODE(u16 node)
{
    if (EXPR_W(node, EXPR_OP) == 0)
        return 1;
    if (C7CONST(TYPE_OF(node)))
        return 0;
    return (TYPE_B(TYPE_OF(node), TYPE_ATTRS) & 1) == 0;
}

#define TOKEN_RECORD_SIZE 20    /* 1.01: 20 bytes (2.0: 19) */

/* a value of based pointer type (TYPE_PTR_BASE names the base expression as text in
   POOL_HASH) made base + pointer: the text is pushed as input and parsed, and the
   lexer's current token is put back afterwards.  node unchanged when the base does not
   parse */
u16 APPLY_BASED_POINTER(u16 node)
{
    u8 saved[TOKEN_RECORD_SIZE];
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        saved[i] = B(fp_add(CURRENT_TOKEN_RECORD_P, i));
    BCC_INPUT_STRING_PTR(FP_OFF(STRING_POOL_SEG_P), TYPE_W(TYPE_OF(node), TYPE_PTR_BASE));
    ADVANCE_TOKEN();
    u16 result = PARSE_ASSIGNMENT_EXPR(7);
    POP_INPUT_CONTEXT(1);
    for (int i = 0; i < TOKEN_RECORD_SIZE; i++)
        B(fp_add(CURRENT_TOKEN_RECORD_P, i)) = saved[i];
    CURRENT_TOKEN = W(CURRENT_TOKEN_RECORD_P);
    if (!result)
        return node;
    return MAKE_BINARY_NODE(0x16, result, node);
}

#define KIND_OF(node) TYPE_W(TYPE_OF(node), TYPE_KIND)

#define FLAGS(type) EXPR_FLAGS_AT(TYPE_W((type), TYPE_KIND))

#define FLAGS_OF(node) FLAGS(TYPE_OF(node))

/* a pointer operand made a pointer of kind to target, by an analysed cast */
static u16 cast_pointer(u16 node, u16 target, u16 kind)
{
    u16 pointer = MAKE_POINTER_TYPE(target, kind, 0);
    return ANALYZE_EXPRESSION(MAKE_CAST_NODE(pointer, node), 0, 0);
}

/* the operands of the binary node brought to a common type: arithmetic operands (or one
   arithmetic and one class, for C++ conversions) by USUAL_ARITHMETIC_CONVERSIONS.  Two
   pointers: null constants take the other pointer's type, both become the larger pointer
   kind (_seg with another kind gives far), enum targets their integer type, a void
   pointer side wins, in C++ a pointer to a derived class becomes the base class pointer,
   and a based pointer becomes the plain one.  The node takes the right operand's type */
u16 BALANCE_BINARY_OPERANDS(u16 requested, u16 expression)
{
    u16 left = LEFT(expression), right = RIGHT(expression);
    u8 arithmetic = 0;
    if (FLAGS_OF(left) & 3)
        arithmetic = (FLAGS_OF(right) & 3) || (FLAGS_OF(right) & 0x40);
    else if (FLAGS_OF(right) & 3)
        arithmetic = FLAGS_OF(left) & 0x40;
    if (arithmetic)
        return USUAL_ARITHMETIC_CONVERSIONS(requested, expression);
    {   /* ENUM_UNDERLYING_TYPE is not translated yet: call it before addressing the pool */
        u16 type = ENUM_UNDERLYING_TYPE(TYPE_OF(left));
        EXPR_W(left, EXPR_TYPE) = type;
        type = ENUM_UNDERLYING_TYPE(TYPE_OF(right));
        EXPR_W(right, EXPR_TYPE) = type;
    }
    right = NULL_CONSTANT_TO_POINTER(TYPE_OF(left), right);
    left = NULL_CONSTANT_TO_POINTER(TYPE_OF(right), left);
    if ((FLAGS_OF(right) & 0x14) && (FLAGS_OF(left) & 0x14)) {
        i16 right_kind = (i16)KIND_OF(right), left_kind = (i16)KIND_OF(left);
        i16 kind = right_kind > left_kind ? right_kind : left_kind;
        if (kind == 0x0E && right_kind != left_kind)
            kind = 0x0F;
        u16 right_type = ENUM_UNDERLYING_TYPE(TYPE_W(TYPE_OF(right), TYPE_TARGET));
        if (TYPE_W(TYPE_OF(right), TYPE_TARGET) != right_type || kind != right_kind)
            right = cast_pointer(right, right_type, (u16)kind);
        u16 left_type = ENUM_UNDERLYING_TYPE(TYPE_W(TYPE_OF(left), TYPE_TARGET));
        if (TYPE_W(TYPE_OF(left), TYPE_TARGET) != left_type || kind != left_kind)
            left = cast_pointer(left, left_type, (u16)kind);
        if ((FLAGS_OF(left) & 0x14) && TYPE_W(TYPE_W(TYPE_OF(left), TYPE_TARGET), TYPE_KIND) == TK_VOID)
            right = CONVERT_EXPR_TO_TYPE(TYPE_OF(left), right, 0);
        else if ((FLAGS_OF(right) & 0x14) && TYPE_W(TYPE_W(TYPE_OF(right), TYPE_TARGET), TYPE_KIND) == TK_VOID)
            left = CONVERT_EXPR_TO_TYPE(TYPE_OF(right), left, 0);
        else if (CPP_MODE && !TYPES_COMPATIBLE(right_type, left_type, 1)) {
            if (IS_BASE_CLASS(right_type, left_type, 1))
                left = CONVERT_EXPR_TO_TYPE(TYPE_OF(right), left, 0);
            else if (IS_BASE_CLASS(left_type, right_type, 1))
                right = CONVERT_EXPR_TO_TYPE(TYPE_OF(left), right, 0);
        }
        if (TYPE_W(TYPE_OF(left), TYPE_PTR_BASE) && !TYPE_W(TYPE_OF(right), TYPE_PTR_BASE))
            left = CONVERT_EXPR_TO_TYPE(TYPE_OF(right), left, 0);
        else if (TYPE_W(TYPE_OF(right), TYPE_PTR_BASE) && !TYPE_W(TYPE_OF(left), TYPE_PTR_BASE))
            right = CONVERT_EXPR_TO_TYPE(TYPE_OF(left), right, 0);
    }
    EXPR_W(expression, EXPR_TYPE) = TYPE_OF(right);
    LEFT(expression) = left;
    RIGHT(expression) = right;
    return expression;
}

/* 1 when an explicit cast from second to first is allowed at all: anything to void; from
   void only to void (when NOT_ANSI_FLAG); to a reference only from a reference; otherwise
   between scalars (integers and pointers) or between arithmetic types */
u8 C7COMPAT(u16 first, u16 second)
{
    if (TYPE_W(second, TYPE_KIND) == TK_VOID)
        return NOT_ANSI_FLAG && TYPE_W(first, TYPE_KIND) == TK_VOID;
    if (first == second || TYPE_W(first, TYPE_KIND) == TK_VOID)
        return 1;
    if ((FLAGS(first) & 0x14) && (TYPE_B(first, TYPE_ATTRS) & 0x20) &&
        (!(FLAGS(second) & 0x14) || !(TYPE_B(second, TYPE_ATTRS) & 0x20)))
        return 0;
    return ((FLAGS(second) & 0x15) && (FLAGS(first) & 0x15)) || ((FLAGS(second) & 3) && (FLAGS(first) & 3));
}

#define RANK(kind) KIND_SIZE_TABLE_AT((kind) * 4)

/* 1 when a cast between kinds first and second can reinterpret an lvalue in place:
   integer and pointer kinds where the target is not wider, or pointer kinds of equal kind
   or no wider and neither a _seg pointer */
u8 C7RANK(u16 first, u16 second)
{
    if (((EXPR_FLAGS_AT(first) & 1) && (EXPR_FLAGS_AT(second) & 0x15)) ||
        ((EXPR_FLAGS_AT(first) & 0x15) && (EXPR_FLAGS_AT(second) & 1)))
        return RANK(first) <= RANK(second);
    if ((EXPR_FLAGS_AT(first) & 0x14) && (EXPR_FLAGS_AT(second) & 0x14))
        return first == second || (first != 0x0E && second != 0x0E && RANK(first) <= RANK(second));
    return 0;
}

/* checks the analysed cast node and simplifies it.  A based near pointer cast to far is
   made a normal pointer first, an integer cast to a far pointer long.  The cast goes when
   the types are compatible, or when an lvalue (not a bitfield) can be reinterpreted in
   place; an impossible cast is an error */
u16 CHECK_CAST(u16 expression)
{
    u16 node = expression;
    u16 source_type = TYPE_OF(LEFT(node));
    u16 type = TYPE_OF(node);
    u16 result = node;
    if (TYPE_W(type, TYPE_KIND) == TK_FAR_PTR) {
        if (TYPE_W(source_type, TYPE_KIND) == TK_NEAR_PTR && TYPE_W(source_type, TYPE_PTR_BASE)) {
            u16 left = ANALYZE_EXPRESSION(APPLY_BASED_POINTER(LEFT(node)), type, 0);
            LEFT(node) = left;
            source_type = TYPE_OF(LEFT(node));
        } else if (FLAGS(source_type) & 1) {
            u16 left = CONVERT_EXPR_TO_TYPE(LONG_TYPE, LEFT(node), 0);
            LEFT(node) = left;
        }
    }
    if (TYPE_W(source_type, TYPE_KIND) == TK_VOID && TYPE_W(type, TYPE_KIND) != TK_VOID)
        result = REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT, node);
    else if (TYPES_COMPATIBLE(type, source_type, 1)) {
        EXPR_W(LEFT(node), EXPR_TYPE) = type;
        result = LEFT(node);
        FREE_EXPR_NODE(node);
    } else if (!C7COMPAT(type, source_type)) {
        i32 from = FORMAT_TYPE(source_type);
        i32 to = FORMAT_TYPE(type);
        result = REPORT_EXPR_ERROR(MSG_CANNOT_CAST_FROM, (farptr)from, to, node);
    } else if ((!CPP_MODE || !(FLAGS(type) & 0x14) || TYPE_W(TYPE_W(type, TYPE_TARGET), TYPE_KIND) != TK_FUNCTION) &&
               C7RANK(TYPE_W(type, TYPE_KIND), TYPE_W(source_type, TYPE_KIND)) && IS_LVALUE(LEFT(node)) &&
               (EXPR_W(LEFT(node), EXPR_OP) != EOP_DOT || !(EXPR_B(RIGHT(LEFT(node)), EXPR_NODE_FLAGS) & 4))) {
        EXPR_W(LEFT(node), EXPR_TYPE) = type;
        result = LEFT(node);
        FREE_EXPR_NODE(node);
    }
    EXPR_B(result, EXPR_NODE_FLAGS) |= 1;
    return result;
}

/* the source position, 6 bytes at node + 14h */
static void copy_position(u16 to, u16 from)
{
    for (int i = 0; i < 6; i++)
        EXPR_B(to, 0x14 + i) = EXPR_B(from, 0x14 + i);
}

/* an analysed *node, whose type is node's pointer target */
u16 MAKE_DEREF_NODE(u16 node)
{
    u16 result = MAKE_UNARY_NODE(0x18, node);
    copy_position(result, node);
    EXPR_W(result, EXPR_TYPE) = TYPE_W(TYPE_OF(node), TYPE_TARGET);
    EXPR_B(result, EXPR_NODE_FLAGS) |= 1;
    return result;
}

/* both operands of the binary node converted to a common arithmetic type, which the node
   takes; requested is the wanted result type (0 int).  Floating: the larger floating kind
   (or the wanted one if larger).  Integers: the larger size, unsigned winning at equal
   size; then, unless a type smaller than int is wanted, char and short become int and
   unsigned short unsigned int, so that with char wanted, char op char stays char */
u16 USUAL_ARITHMETIC_CONVERSIONS(u16 requested, u16 expression)
{
    u16 left = LEFT(expression), right = RIGHT(expression);
    if (EXPR_W(left, EXPR_OP) == 0 || EXPR_W(right, EXPR_OP) == 0)
        return expression;
    i16 requested_kind = requested == 0 ? 5 : (i16)TYPE_W(requested, TYPE_KIND);
    if (requested_kind == 1 || requested_kind == 2) {
        if (EXPR_W(left, EXPR_OP) == EOP_CONST)
            C7RANGE(left, TYPE_OF(right));
        if (EXPR_W(right, EXPR_OP) == EOP_CONST)
            C7RANGE(right, TYPE_OF(left));
    }
    u16 left_type = ENUM_UNDERLYING_TYPE(TYPE_OF(left));   /* call first, then the pool */
    EXPR_W(left, EXPR_TYPE) = left_type;
    i16 left_kind = (i16)TYPE_W(left_type, TYPE_KIND);
    u16 right_type = ENUM_UNDERLYING_TYPE(TYPE_OF(right));   /* call first, then the pool */
    EXPR_W(right, EXPR_TYPE) = right_type;
    i16 right_kind = (i16)TYPE_W(right_type, TYPE_KIND);
    u16 selected_type = 0;      /* the original leaves it unset where no path sets it */
    i16 selected_kind = 0;
    if ((EXPR_FLAGS_AT(left_kind) & 2) || (EXPR_FLAGS_AT(right_kind) & 2)) {
        if (EXPR_FLAGS_AT(left_kind) & 2) {
            selected_type = left_type;
            selected_kind = left_kind;
        }
        if ((EXPR_FLAGS_AT(right_kind) & 2) && right_kind > selected_kind) {
            selected_type = right_type;
            selected_kind = right_kind;
        }
        if (requested && (FLAGS(requested) & 2) && (i16)TYPE_W(requested, TYPE_KIND) > selected_kind)
            selected_type = requested;
    } else {
        u16 left_rank = (u16)RANK(left_kind), right_rank = (u16)RANK(right_kind);
        if (left_rank > right_rank ||
            (left_rank == right_rank && (EXPR_FLAGS_AT(left_kind) & 0x20) && !(EXPR_FLAGS_AT(right_kind) & 0x20))) {
            selected_type = left_type;
            selected_kind = left_kind;
        } else {
            selected_type = right_type;
            selected_kind = right_kind;
        }
        requested_kind = requested ? (i16)TYPE_W(requested, TYPE_KIND) : selected_kind;
        if (requested_kind >= 5) {
            if (selected_kind < 4)
                selected_type = INT_TYPE;
            else if (selected_kind == 4)
                selected_type = UNSIGNED_INT_TYPE;
        }
    }
    u16 converted = CONVERT_EXPR_TO_TYPE(selected_type, right, 0);
    RIGHT(expression) = converted;
    converted = CONVERT_EXPR_TO_TYPE(selected_type, left, 0);
    LEFT(expression) = converted;
    EXPR_W(expression, EXPR_TYPE) = selected_type;
    return expression;
}
