/* unaryop.c: from tc101/tcc/src/expr/UNARYOP.C (overlay ovr059): analysis of the unary
   operators *p, &x, ++ and --, unary + and -, ~ and !.  The expression analyser
   (EXPRDISP.C) calls the BUILD_* function for a node whose operand is not yet analysed;
   each analyses the operand, checks it, sets the node's type and marks it analysed
   (ENF_ANALYZED), or replaces it by an error node (message 0 when the operand already
   carried an error).  C6PRE is the common first step: its operation argument is the
   EXPR_FLAGS mask of the operand types the operator takes (14h pointers, 3 arithmetic, 1
   integral, 7 scalar, 0 for ++ and --), for C++'s search for a conversion; hint is the type
   the result is wanted in, if known.  In C++ an operand of class type may select an
   overloaded operator or a conversion function, and references are looked through.

   Stage 10c part 5 carries the file from bc20/port/src/expr/unaryop.c (carry.tsv: similar).
   1.01 differences: no context argument anywhere (BUILD_*, C6PRE, TRY_UNARY_OPERATOR_CALL);
   C6PRED tests only SYM_FLAGS 8 and BUILD_ADDRESS_OF calls it in C only; C6KIND has no
   _seg pointer case; BUILD_ADDRESS_OF has no -ss test (pointer mode 3 for any far-data
   model), marks a function's SYM_FUNC_FLAGS as a byte, and reports "not accessible" as
   message 181 (2.0 0xB6).  C6KIND, C6PRE and C6PRED have no TCC.EXE symbol: they are
   checked through their callers. */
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
#define KIND_OF(node) TYPE_W(TYPE_OF(node), TYPE_KIND)
#define FLAGS_OF(node) EXPR_FLAGS_AT(KIND_OF(node))
#define LEFT(node) EXPR_W((node), EXPR_LEFT)

/* ../tcc/src/include/SYMKIND.H */
#define ENF_ANALYZED 1
#define ENF_QUALIFIED 2
#define ENF_BITFIELD 4
#define TA_REFERENCE 0x20
#define SYF_REGISTER 8
#define SYF_FAR 0x80
#define SC_AUTO 5
#define SC_PARAM 6
#define SC_CONSTANT 9
#define PTM_SS 3
#define PTM_MEMBER 0x0B
#define MBF_BITFIELD 0x40

/* a pointer to a function */
static int function_pointer(u16 type)
{
    return (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_PTR_OR_SEG) && TYPE_W(TYPE_W(type, TYPE_TARGET), TYPE_KIND) == TK_FUNCTION;
}

/* C6PRE and TRY_UNARY_OPERATOR_CALL take the address of the caller's node variable,
   which lives in the scratch area for the call */
static u8 pre(u16 *expression, u16 hint, u16 operation)
{
    u16 mark = scratch_mark();
    farptr p = scratch_alloc(2);
    W(p) = *expression;
    u8 replaced = C6PRE(p, hint, operation);
    *expression = W(p);
    scratch_release(mark);
    return replaced;
}

static u8 try_operator(u16 *expression, u16 operation)
{
    u16 mark = scratch_mark();
    farptr p = scratch_alloc(2);
    W(p) = *expression;
    u8 replaced = TRY_UNARY_OPERATOR_CALL(p, operation);
    *expression = W(p);
    scratch_release(mark);
    return replaced;
}

/* the operand of the unary node *output analysed and made an rvalue (hint the wanted
   type, VOID_TYPE taken as none); error and void operands rejected, a user-defined
   operator or conversion tried in C++, an enum operand made int.  1 when *output has
   been replaced (an error node or an operator call) and the caller must return it */
u8 C6PRE(farptr output, u16 hint, u16 operation)
{
    u16 node = W(output);
    if (hint == VOID_TYPE)
        hint = 0;
    u16 left = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(LEFT(node), hint, 0));
    LEFT(node) = left;
    if (EXPR_W(LEFT(node), EXPR_OP) == EOP_ERROR) {
        W(output) = REPORT_EXPR_ERROR_PLAIN(0, W(output));
        return 1;
    }
    if (KIND_OF(LEFT(node)) == TK_VOID) {
        W(output) = REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT, W(output));
        return 1;
    }
    if (CPP_MODE) {
        if (TRY_UNARY_OPERATOR_CALL(output, operation))
            return 1;
        if (FLAGS_OF(LEFT(node)) & KF_STRUCT) {
            left = APPLY_CONVERSION_FUNCTION(LEFT(node), operation, hint);
            LEFT(node) = left;
        }
    }
    left = NODE_ENUM_TO_INT(LEFT(W(output)));
    LEFT(node) = left;
    return 0;
}

/* *p.  A based near pointer is made a normal pointer first.  *f for a function pointer f
   gives f itself unless keep is set (when the & of &*f follows).  Errors: not a pointer,
   a pointer to void, a pointer to an object of unknown size.  The type is the target */
u16 BUILD_DEREF(u16 expression, u8 keep)
{
    u16 node = ANALYZE_EXPRESSION(LEFT(expression), 0, 0);
    if (KIND_OF(node) == TK_NEAR_PTR && TYPE_W(TYPE_OF(node), TYPE_PTR_BASE))
        node = APPLY_BASED_POINTER(node);
    LEFT(expression) = node;
    if (pre(&expression, 0, KF_PTR_OR_SEG))
        return expression;
    node = LEFT(expression);
    u16 kind = KIND_OF(node);
    if (function_pointer(TYPE_OF(node))) {
        if (!keep) {
            FREE_EXPR_NODE(expression);
            return node;
        }
    } else if (!(EXPR_FLAGS_AT(kind) & KF_PTR_OR_SEG))
        return REPORT_EXPR_ERROR_PLAIN(!kind ? 0 : MSG_INVALID_INDIRECTION, expression);
    u16 target = TYPE_W(TYPE_OF(node), TYPE_TARGET);
    if ((FLAGS_OF(node) & KF_PTR_OR_SEG) && TYPE_W(target, TYPE_KIND) == TK_VOID)
        return REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT, expression);
    if (TYPE_SIZE(target) == 0 && !function_pointer(TYPE_OF(node)) && TYPE_W(target, TYPE_KIND) != TK_ARRAY)
        return REPORT_EXPR_ERROR_PLAIN(MSG_SIZE_THIS_EXPRESSION, expression);
    EXPR_W(expression, EXPR_TYPE) = TYPE_W(TYPE_OF(node), TYPE_TARGET);
    EXPR_B(expression, EXPR_NODE_FLAGS) |= ENF_ANALYZED;
    return expression;
}

/* 1 when node (looking through ".") is a register variable, whose address cannot be
   taken: a symbol with SYF_REGISTER (2.0 also tests the storage class, and in C++ class 7
   only) */
u8 C6PRED(u16 node)
{
    while (node && EXPR_W(node, EXPR_OP) == EOP_DOT)
        node = LEFT(node);
    if (node && EXPR_W(node, EXPR_OP) == EOP_SYMBOL)
        return (SYM_B(LEFT(node), SYM_FLAGS) & SYF_REGISTER) != 0;
    return 0;
}

/* the pointer kind for the address of node: far for a far variable (SYF_FAR), the kind of
   p for *p, else 0 for MAKE_POINTER_TYPE's default (2.0 also gives far for *p with p a
   _seg pointer) */
u16 C6KIND(u16 node)
{
    while (EXPR_W(node, EXPR_OP) == EOP_DOT)
        node = LEFT(node);
    if (EXPR_W(node, EXPR_OP) == EOP_SYMBOL) {
        if (SYM_B(LEFT(node), SYM_FLAGS) & SYF_FAR)
            return TK_FAR_PTR;
    } else if (EXPR_W(node, EXPR_OP) == EOP_DEREF)
        return KIND_OF(LEFT(node));
    return 0;
}

/* &x.  fresh is 0 when the node already was an & node (an explicit &, probably, rather
   than an implied one), which matters for the "superfluous & with function" warning and
   for operator& in C++; policy goes on to the resolution of an overloaded function name.
   Returns the analysed node, a member pointer constant or an error node */
u16 BUILD_ADDRESS_OF(u16 expression, u16 policy)
{
    u16 left;
    u8 fresh = EXPR_W(expression, EXPR_OP) != EOP_ADDR;
    EXPR_W(expression, EXPR_OP) = EOP_ADDR;
    u8 special = 0;
    /* C++: a symbol of storage class SC_CONSTANT needs an initialised temporary to have an
       address */
    if (CPP_MODE && LEFT(expression) && EXPR_W(LEFT(expression), EXPR_OP) == EOP_SYMBOL)
        special = (SYM_B(LEFT(LEFT(expression)), SYM_STORAGE_CLASS) >> 3) == SC_CONSTANT;
    if (!(EXPR_B(LEFT(expression), EXPR_NODE_FLAGS) & ENF_ANALYZED)) {
        if (EXPR_W(LEFT(expression), EXPR_OP) == EOP_DEREF)
            left = BUILD_DEREF(LEFT(expression), 1);
        else if (EXPR_W(LEFT(expression), EXPR_OP) == EOP_DOT)
            left = CHECK_DOT_MEMBER(LEFT(expression), 1);
        else
            left = ANALYZE_EXPRESSION(LEFT(expression), 0, 0);
        LEFT(expression) = left;
    }
    if (CPP_MODE && (FLAGS_OF(LEFT(expression)) & KF_PTR_OR_SEG) && (TYPE_B(TYPE_OF(LEFT(expression)), TYPE_ATTRS) & TA_REFERENCE)) {
        left = DEREF_REFERENCE_EXPR(LEFT(expression));
        LEFT(expression) = left;
    }
    if (KIND_OF(LEFT(expression)) == TK_FUNCTION) {
        if (CPP_MODE && EXPR_W(LEFT(expression), EXPR_OP) == EOP_SYMBOL) {
            EXPR_B(LEFT(expression), EXPR_NODE_FLAGS) &= 0xFE;
            left = RESOLVE_SYMBOL_REFERENCE(LEFT(expression), policy);
            LEFT(expression) = left;
        }
        if (!CPP_MODE && !fresh)
            REPORT_CURRENT_TOKEN(MSG_SUPERFLUOUS_FUNCTION);
    } else if (KIND_OF(LEFT(expression)) != TK_ARRAY && EXPR_W(LEFT(expression), EXPR_OP) != EOP_FIELD_REF) {
        left = DECAY_TO_POINTER(LEFT(expression));
        LEFT(expression) = left;
    }
    if (CPP_MODE) {
        left = REWRITE_FOR_REFERENCE_BIND(LEFT(expression));
        LEFT(expression) = left;
    }
    u8 needs_check = IS_LVALUE(LEFT(expression));
    u16 type = TYPE_OF(LEFT(expression));
    if (TYPE_W(type, TYPE_KIND) == TK_VOID)
        return REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT, expression);
    if (CPP_MODE && !fresh && try_operator(&expression, 0))
        return expression;
    /* the result is a pointer to the operand's type */
    u16 pointer = MAKE_POINTER_TYPE(type, C6KIND(LEFT(expression)), 0);
    EXPR_W(expression, EXPR_TYPE) = pointer;
    if (special) {
        left = MAKE_INITIALIZED_TEMP(LEFT(expression));
        LEFT(expression) = left;
        needs_check = 1;
    }
    if (!needs_check)
        return REPORT_EXPR_ERROR_PLAIN(MSG_VARIABLE_NAME_EXPECTED, expression);
    if (!CPP_MODE && C6PRED(LEFT(expression)))
        return REPORT_EXPR_ERROR_PLAIN(MSG_MUST_TAKE_ADDRESS, expression);
    /* a named variable: automatics and parameters get pointer mode PTM_SS when DS may
       differ from SS; a function is marked "address taken" */
    if (EXPR_W(LEFT(expression), EXPR_OP) == EOP_SYMBOL) {
        u16 symbol = LEFT(LEFT(expression));
        u8 storage = SYM_B(symbol, SYM_STORAGE_CLASS) >> 3;
        if ((storage == SC_AUTO || storage == SC_PARAM) && (OPTION_DS_NOT_SS || MODEL_FAR_DATA))
            TYPE_B(EXPR_W(expression, EXPR_TYPE), TYPE_PTR_MODE) = PTM_SS;
        if (TYPE_W(SYM_W(symbol, SYM_TYPE), TYPE_KIND) == TK_FUNCTION) {
            SYM_B(symbol, SYM_FUNC_FLAGS) |= SYMF_ADDRESS_TAKEN;
            return CPP_MODE ? MAKE_MEMBER_POINTER(expression, fresh) : expression;
        }
        if ((SYM_B(symbol, SYM_STORAGE_CLASS) >> 3) <= SC_PARAM)
            return expression;
        return REPORT_EXPR_ERROR_PLAIN(MSG_VARIABLE_NAME_EXPECTED, expression);
    }
    /* &Class::member (EOP_FIELD_REF): a member pointer constant, the offset + 1 so that 0
       can be the null member pointer */
    if (EXPR_W(LEFT(expression), EXPR_OP) == EOP_FIELD_REF) {
        u16 record = LEFT(LEFT(expression));
        u16 new_type = MAKE_POINTER_TYPE(TYPE_OF(LEFT(expression)), TK_NEAR_PTR, 0);
        if (!MEMBER_ACCESSIBLE(record, CURRENT_CLASS_TYPE))
            return REPORT_EXPR_ERROR(MSG_NOT_ACCESSIBLE, (farptr)FORMAT_MEMBER(record), 0, expression);
        if (MEMBER_B(record, MEMB_FLAGS) & MBF_BITFIELD)
            return REPORT_EXPR_ERROR_PLAIN(MSG_ILLEGAL_TAKE_ADDRESS, expression);
        if (!TYPE_W(type, TYPE_MEMBER_CLASS)) {
            type = COPY_TYPE_RECORD(type);
            TYPE_W(type, TYPE_MEMBER_CLASS) = EXPR_W(LEFT(expression), EXPR_RIGHT);
            TYPE_W(new_type, TYPE_TARGET) = type;
        }
        TYPE_B(new_type, TYPE_PTR_MODE) = PTM_MEMBER;
        FREE_EXPR_TREE(expression);
        return MAKE_INT_CONSTANT(new_type, (i32)MEMBER_W(record, MEMB_VALUE) + 1);
    }
    /* &object.member: a bitfield has no address; for a member function only the qualified
       form (ENF_QUALIFIED) gives a member pointer */
    if (EXPR_W(LEFT(expression), EXPR_OP) == EOP_DOT) {
        if (KIND_OF(LEFT(expression)) == TK_FUNCTION) {
            u16 record = LEFT(LEFT(expression));
            if (EXPR_B(LEFT(expression), EXPR_NODE_FLAGS) & ENF_QUALIFIED) {
                FREE_EXPR_NODE(record);
                record = LEFT(expression);
                LEFT(expression) = EXPR_W(record, EXPR_RIGHT);
                FREE_EXPR_NODE(record);
                SYM_B(LEFT(LEFT(expression)), SYM_FUNC_FLAGS) |= SYMF_ADDRESS_TAKEN;
                return MAKE_MEMBER_POINTER(expression, fresh);
            }
            return REPORT_EXPR_ERROR_PLAIN(MSG_USE_TAKE_ADDRESS, expression);
        }
        if (EXPR_B(EXPR_W(LEFT(expression), EXPR_RIGHT), EXPR_NODE_FLAGS) & ENF_BITFIELD)
            return REPORT_EXPR_ERROR_PLAIN(MSG_ILLEGAL_TAKE_ADDRESS, expression);
    }
    return expression;
}

/* the error for an operand of the wrong type: "illegal structure operation" for a
   structure, else message */
static u16 wrong_type(u16 expression, u16 message)
{
    return REPORT_EXPR_ERROR_PLAIN((FLAGS_OF(LEFT(expression)) & KF_STRUCT) ? MSG_ILLEGAL_STRUCTURE : message, expression);
}

/* ++x, --x, x++, x--: the operand a modifiable lvalue of scalar type, a pointer to a type
   of known size */
u16 BUILD_INCDEC(u16 expression)
{
    if (pre(&expression, 0, 0))
        return expression;
    if (CPP_MODE) {
        u16 left = REWRITE_FOR_REFERENCE_BIND(LEFT(expression));
        LEFT(expression) = left;
    }
    if (!IS_LVALUE(LEFT(expression)))
        return REPORT_EXPR_ERROR_PLAIN(MSG_LVALUE_REQUIRED, expression);
    if (!IS_MODIFIABLE_NODE(LEFT(expression)))
        return REPORT_EXPR_ERROR_PLAIN(MSG_CANNOT_MODIFY_CONST, expression);
    if (!(FLAGS_OF(LEFT(expression)) & KF_SCALAR))
        return wrong_type(expression, MSG_EXPRESSION_SCALAR_TYPE);
    EXPR_W(expression, EXPR_TYPE) = TYPE_OF(LEFT(expression));
    if ((FLAGS_OF(LEFT(expression)) & KF_PTR_OR_SEG) && TYPE_SIZE(TYPE_W(TYPE_OF(expression), TYPE_TARGET)) == 0)
        return REPORT_EXPR_ERROR_PLAIN(MSG_SIZE_THIS_EXPRESSION, expression);
    return expression;
}

/* unary + and -: the operand arithmetic.  A small integer operand becomes int unless the
   wanted type (hint) is itself smaller than int and the operand signed, probably so that
   char arithmetic can stay narrow */
u16 BUILD_UNARY_ARITH(u16 expression, u16 hint)
{
    if (pre(&expression, hint, KF_ARITHMETIC))
        return expression;
    u16 node = LEFT(expression);
    if (!(FLAGS_OF(node) & KF_ARITHMETIC))
        return wrong_type(expression, MSG_EXPRESSION_ARITHMETIC);
    if (TYPE_SIZE(TYPE_OF(node)) < (i32)INT_TYPE_SIZE &&
        ((FLAGS_OF(node) & KF_UNSIGNED) || !hint || TYPE_SIZE(hint) >= (i32)INT_TYPE_SIZE)) {
        node = CONVERT_EXPR_TO_TYPE(INT_TYPE, node, 0);
        LEFT(expression) = node;
    }
    EXPR_W(expression, EXPR_TYPE) = TYPE_OF(node);
    return expression;
}

/* ~x: the operand integral, widened to the wanted integer type (hint, default int) when
   that is larger */
u16 BUILD_COMPLEMENT(u16 expression, u16 hint)
{
    if (!hint || !(EXPR_FLAGS_AT(TYPE_W(hint, TYPE_KIND)) & KF_INTEGRAL))
        hint = INT_TYPE;
    if (pre(&expression, hint, KF_INTEGRAL))
        return expression;
    if (!(FLAGS_OF(LEFT(expression)) & KF_INTEGRAL))
        return REPORT_EXPR_ERROR_PLAIN(MSG_EXPRESSION_INTEGRAL, expression);
    if (TYPE_SIZE(hint) > TYPE_SIZE(TYPE_OF(LEFT(expression)))) {
        u16 left = CONVERT_EXPR_TO_TYPE(hint, LEFT(expression), 0);
        LEFT(expression) = left;
    }
    EXPR_W(expression, EXPR_TYPE) = TYPE_OF(LEFT(expression));
    return expression;
}

/* !x: the operand scalar (in C++ a class may convert to one); an operand smaller than int
   gets a cast to int, and the result is int */
u16 BUILD_LOGICAL_NOT(u16 expression)
{
    if (pre(&expression, CHAR_TYPE, KF_SCALAR))
        return expression;
    if (!(FLAGS_OF(LEFT(expression)) & KF_SCALAR))
        return wrong_type(expression, MSG_EXPRESSION_SCALAR_TYPE);
    if (CPP_MODE) {
        u16 left = CONVERT_CLASS_TO_SCALAR(LEFT(expression));
        LEFT(expression) = left;
    }
    if ((i16)KIND_OF(LEFT(expression)) < TK_INT && KIND_OF(LEFT(expression)) != TK_UNDEFINED) {
        u16 left = MAKE_CAST_NODE(INT_TYPE, LEFT(expression));
        LEFT(expression) = left;
        EXPR_B(LEFT(expression), EXPR_NODE_FLAGS) |= ENF_ANALYZED;
    }
    EXPR_W(expression, EXPR_TYPE) = INT_TYPE;
    return expression;
}
