/* exprdisp.c: from tc101/tcc/src/expr/EXPRDISP.C (overlay ovr056).

   Carried from bc20/port/src/expr/exprdisp.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ANALYZE_AND_DECAY (the source the same); RESOLVE_SYMBOL_REFERENCE (the same but for names
   and constants).

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ANALYZE_EXPRESSION, with the C78 helpers it reaches (static in the original, no TCC.EXE
   symbol, so the recorder runs through them; here lowercase statics).  1.01: the unary
   builders and the checkers
   take no context; sizeof has no TOKEN_CONVERT. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#include "stack.h"
#include "fields.h"
#include "token.h"

/* ANALYZE_EXPRESSION, then CONVERT_TO_RVALUE unless the value is discarded (type
   VOID_TYPE): the usual entry when a value is needed */
u16 ANALYZE_AND_DECAY(u16 expression, u16 type)
{
    u16 result = ANALYZE_EXPRESSION(expression, type, 0);
    if (type != VOID_TYPE)
        result = CONVERT_TO_RVALUE(result);
    return result;
}

#define LEFT(node) EXPR_W((node), EXPR_LEFT)

/* a symbol leaf (operator 1): its type becomes the symbol's.  In C++ RESOLVE_SYMBOL_NODE
   does the work (overloads, members, the wanted type); in C a symbol of storage class 0Fh
   (probably an enumerator) becomes an int constant of its value.  A leaf with no symbol
   comes back as it is */
u16 RESOLVE_SYMBOL_REFERENCE(u16 expression, u16 type)
{
    if ((EXPR_B(expression, EXPR_NODE_FLAGS) & 1) || !LEFT(expression))
        return expression;
    u16 symbol = LEFT(expression);
    EXPR_W(expression, EXPR_TYPE) = SYM_W(symbol, SYM_TYPE);
    if (CPP_MODE)
        return RESOLVE_SYMBOL_NODE(expression, type);
    if ((SYM_B(symbol, SYM_STORAGE_CLASS) >> 3) == 0x0F) {
        FREE_EXPR_NODE(expression);
        expression = MAKE_INT_CONSTANT(SYM_W(symbol, SYM_TYPE), (i32)(i16)SYM_W(symbol, SYM_CONST_VALUE));
    }
    EXPR_B(expression, EXPR_NODE_FLAGS) |= 1;
    return expression;
}

/* ---- stage 10c part 5: the dispatcher ---- */

#define RIGHT(node) EXPR_W((node), EXPR_RIGHT)
#define TYPE_OF(node) EXPR_W((node), EXPR_TYPE)
#define ENF_ANALYZED 1               /* ../tcc/src/include/SYMKIND.H */
#define ENF_BITFIELD 4
#define TA_REFERENCE 0x20

/* a reference type (a pointer kind with the reference attribute) */
static int reference(u16 type)
{
    return (EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_PTR_OR_SEG) && (TYPE_B(type, TYPE_ATTRS) & TA_REFERENCE);
}
/* 1.01 statics with no TCC.EXE symbol: the recorder runs through them, and the port
   keeps them static under lowercase names (as inlinexp.c's param_index) */
static i16 c78_special_symbol(u16 expression);
static u16 c78_reconcile_pair(u16 parent, u16 type);
static u16 c78_lower_value(u16 expression, u16 type);
static u16 c78_apply_value_type(u16 expression, u16 type);


/* sizeof expr: the operand analysed, bitfields and functions refused, a reference looked
   through, and the whole node replaced by a size_t constant (a 0 size is an error).  1.01
   does not pass the size through TOKEN_CONVERT, and tests the new constant's value for 0 */
static u16 analyze_sizeof(u16 expression)
{
    u16 child = ANALYZE_EXPRESSION(LEFT(expression), 0, 0);
    LEFT(expression) = child;
    if (EXPR_W(child, EXPR_OP) == EOP_DOT && EXPR_W(RIGHT(child), EXPR_OP) == EOP_MEMBER &&
        (EXPR_B(RIGHT(child), EXPR_NODE_FLAGS) & ENF_BITFIELD))
        return REPORT_EXPR_ERROR_PLAIN(MSG_SIZEOF_MAY_NOT_APPLIED, expression);
    if (EXPR_W(child, EXPR_OP) == EOP_ERROR) {
        FREE_EXPR_NODE(expression);
        return child;
    }
    u16 child_type = TYPE_OF(child);
    if (reference(child_type))
        child_type = TYPE_W(child_type, TYPE_TARGET);
    if (EXPR_W(child, EXPR_OP) == EOP_DOT && (EXPR_B(RIGHT(child), EXPR_NODE_FLAGS) & ENF_BITFIELD))
        expression = REPORT_EXPR_ERROR_PLAIN(MSG_SIZEOF_MAY_NOT_APPLIED, expression);
    if (TYPE_W(child_type, TYPE_KIND) == TK_FUNCTION)
        return REPORT_EXPR_ERROR_PLAIN(MSG_SIZEOF_MAY_NOT_APPLIED_257, expression);
    u16 result = MAKE_INT_CONSTANT(SIZE_T_TYPE, TYPE_SIZE(child_type));
    FREE_EXPR_TREE(expression);
    expression = result;
    if (!EXPR_L(expression, EXPR_VALUE))
        expression = REPORT_EXPR_ERROR_PLAIN(MSG_SIZE_THIS_EXPRESSION, expression);
    return expression;
}

/* expression analysed with the wanted type; returns the analysed tree (perhaps another
   node, an error node, or 0 for 0).  Operators not listed are already in their final
   form when they get here.  1.01's unary builders and EXPRCHK.C checkers take no context
   (2.0 passes it on to them) */
u16 ANALYZE_EXPRESSION(u16 expression, u16 type, u16 context)
{
    STACK_CHECK(ANALYZE_EXPRESSION);     /* if(_SP<STACK_FLOOR) REPORT_FATAL(MSG_OUT_MEMORY) */
    if (!expression || ((EXPR_B(expression, EXPR_NODE_FLAGS) & ENF_ANALYZED) && EXPR_W(expression, EXPR_OP) != EOP_CONST))
        return expression;
    switch (EXPR_W(expression, EXPR_OP)) {
    case EOP_DEREF:
        expression = BUILD_DEREF(expression, (u8)reference(type));
        break;
    case EOP_ADDR: case EOP_ADDRESS_OF:
        expression = BUILD_ADDRESS_OF(expression, type);
        break;
    case EOP_INC: case EOP_DEC:
        expression = BUILD_INCDEC(expression);
        break;
    case EOP_NEG: case EOP_PLUS:
        expression = BUILD_UNARY_ARITH(expression, type);
        break;
    case EOP_COMPL:
        expression = BUILD_COMPLEMENT(expression, type);
        break;
    case EOP_NOT:
        expression = BUILD_LOGICAL_NOT(expression);
        break;
    case EOP_INDEX:
        expression = CHECK_SUBSCRIPT(expression);
        break;
    case EOP_DOT:
        expression = CHECK_DOT_MEMBER(expression, 0);
        break;
    case EOP_DOT_STAR:
        expression = ANALYZE_DOT_STAR(expression);
        break;
    case EOP_ARROW:
        expression = CHECK_POINTER_INDIRECTION(expression, EOP_DOT);
        break;
    case EOP_ARROW_STAR:
        expression = CHECK_POINTER_INDIRECTION(expression, EOP_DOT_STAR);
        break;
    case EOP_MUL: case EOP_DIV:
        expression = CHECK_MULTIPLICATIVE_OP(expression, type, 3);
        break;
    case EOP_MOD: case EOP_AND: case EOP_OR: case EOP_XOR:
        expression = CHECK_MULTIPLICATIVE_OP(expression, type, 1);
        break;
    case EOP_SHL: case EOP_SHR:
        expression = CHECK_INTEGRAL_OP(expression);
        break;
    case EOP_ADD:
        expression = CHECK_ADDITION(expression, type);
        break;
    case EOP_SUB:
        expression = CHECK_SUBTRACTION(expression, type);
        break;
    case EOP_ANDAND: case EOP_OROR:
        expression = CHECK_LOGICAL_OP(expression);
        break;
    case EOP_EQ: case EOP_NE: case EOP_GT: case EOP_LT: case EOP_GE: case EOP_LE:
        expression = CHECK_COMPARISON(expression);
        break;
    case EOP_ASSIGN:
        expression = CHECK_ASSIGNMENT(expression);
        break;
    case EOP_INIT:
        expression = CHECK_INITIALIZATION(expression);
        break;
    case EOP_ADD_ASSIGN: case EOP_SUB_ASSIGN: case EOP_MUL_ASSIGN: case EOP_DIV_ASSIGN:
        expression = CHECK_COMPOUND_ASSIGNMENT(expression, 7);
        break;
    case EOP_MOD_ASSIGN: case EOP_SHL_ASSIGN: case EOP_SHR_ASSIGN:
    case EOP_AND_ASSIGN: case EOP_OR_ASSIGN: case EOP_XOR_ASSIGN:
        expression = CHECK_COMPOUND_ASSIGNMENT(expression, 1);
        break;
    case EOP_COMMA:
        expression = ANALYZE_COMMA_EXPR(expression, type);
        break;
    case EOP_NEW:
        expression = ANALYZE_NEW_EXPRESSION(expression);
        break;
    case EOP_DELETE:
        expression = ANALYZE_DELETE_EXPRESSION(expression);
        break;
    case EOP_RETURN:
        expression = CHECK_RETURN_VALUE(expression);
        break;
    case EOP_CALL:
        expression = ANALYZE_CALL(expression, context);
        break;
    case EOP_CAST:
        expression = c78_lower_value(expression, context);
        break;
    case EOP_TEMP_OBJECT:
        expression = ANALYZE_TEMP_OBJECT_NODE(expression, context);
        break;
    case EOP_QUESTION: case EOP_SELECT:
        expression = c78_reconcile_pair(expression, type);
        break;
    case EOP_SIZEOF:
        expression = analyze_sizeof(expression);
        break;
    case EOP_FIELD_REF:
        EXPR_W(expression, EXPR_TYPE) = MEMBER_W(LEFT(expression), MEMB_TYPE);
        break;
    case EOP_SYMBOL:
        expression = RESOLVE_SYMBOL_REFERENCE(expression, type);
        break;
    case EOP_CONST:
        expression = c78_apply_value_type(expression, type);
        break;
    default:
        break;
    }
    EXPR_B(expression, EXPR_NODE_FLAGS) |= ENF_ANALYZED;
    return expression;
}

/* ---- stage 10c part 5: the C78 helpers (near functions with no TCC.EXE symbol, so no
   records of their own: checked through ANALYZE_EXPRESSION) ---- */

#define KIND_OF(node) TYPE_W(EXPR_W((node), EXPR_TYPE), TYPE_KIND)
#define FLAGS_OF(node) EXPR_FLAGS_AT(KIND_OF(node))

static int reference(u16 type);

/* 1 for a symbol leaf of storage class 6 (SC_PARAM) with SYM_FLAGS bit 20h (a
   compiler-made parameter); such arms of ?: are always read as rvalues.  A whole word, of
   which the callers test the low byte */
static i16 c78_special_symbol(u16 expression)
{
    if (EXPR_W(expression, EXPR_OP) == EOP_SYMBOL && (SYM_B(LEFT(expression), SYM_STORAGE_CLASS) >> 3) == 6 &&
        (SYM_B(LEFT(expression), SYM_FLAGS) & 0x20))
        return 1;
    return 0;
}

/* parent = cond ? (first : second), parent's operator ?: or EOP_SELECT, its right operand
   the : node.  The condition must be scalar; the arms are analysed with the wanted type
   (CONDITIONAL_ARM_DEPTH counts the nesting).  The arms stay lvalues only when both are
   references; void arms give a void result; with EOP_SELECT and a void wanted type both
   arms become void.  Otherwise the arms are balanced to a common type, pointer arms must
   have compatible targets, and a pointer result gets both targets' const and volatile
   bits.  The node always ends as ?: */
static u16 c78_reconcile_pair(u16 parent, u16 type)
{
    u16 first = CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(LEFT(parent), 0, 0));
    if (CPP_MODE)
        first = CONVERT_CLASS_TO_SCALAR(first);
    if (KIND_OF(first) == TK_VOID)
        first = REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT, first);
    else if (!(FLAGS_OF(first) & KF_SCALAR))
        first = REPORT_EXPR_ERROR_PLAIN(MSG_EXPRESSION_SCALAR_TYPE, first);
    LEFT(parent) = first;
    u16 tree = EXPR_W(parent, EXPR_RIGHT);
    ++CONDITIONAL_ARM_DEPTH;
    first = ANALYZE_EXPRESSION(LEFT(tree), type, 0);
    u16 second = ANALYZE_EXPRESSION(EXPR_W(tree, EXPR_RIGHT), type, 0);
    --CONDITIONAL_ARM_DEPTH;

    if (!(reference(EXPR_W(first, EXPR_TYPE)) && reference(EXPR_W(second, EXPR_TYPE))) ||
        (u8)c78_special_symbol(first) || (u8)c78_special_symbol(second)) {
        first = CONVERT_TO_RVALUE(first);
        second = CONVERT_TO_RVALUE(second);
    }
    LEFT(tree) = first;
    EXPR_W(tree, EXPR_RIGHT) = second;
    u8 first_missing = !first || KIND_OF(first) == TK_VOID;
    u8 second_missing = !second || KIND_OF(second) == TK_VOID;
    /* read even when first is 0, as in the original */
    u16 selected_type = EXPR_W(first, EXPR_TYPE);
    if (first_missing && second_missing)
        selected_type = VOID_TYPE;
    else if (EXPR_W(parent, EXPR_OP) != EOP_QUESTION && TYPE_W(type, TYPE_KIND) == TK_VOID) {
        selected_type = VOID_TYPE;
        u16 arm = CONVERT_EXPR_TO_TYPE(VOID_TYPE, first, 0);
        LEFT(tree) = arm;
        arm = CONVERT_EXPR_TO_TYPE(VOID_TYPE, second, 0);
        EXPR_W(tree, EXPR_RIGHT) = arm;
    } else if (!first_missing && !second_missing) {
        if (KIND_OF(first) == TK_ENUM && TYPES_COMPATIBLE(EXPR_W(first, EXPR_TYPE), EXPR_W(second, EXPR_TYPE), 1))
            selected_type = EXPR_W(first, EXPR_TYPE);
        else {
            tree = BALANCE_BINARY_OPERANDS(type, tree);
            selected_type = EXPR_W(tree, EXPR_TYPE);
            first = LEFT(tree);
            second = EXPR_W(tree, EXPR_RIGHT);
        }
    }

    u16 first_type, second_type;
    if (selected_type != VOID_TYPE && EXPR_W(parent, EXPR_OP) == EOP_QUESTION) {
        if ((FLAGS_OF(first) & KF_PTR_OR_SEG) && (FLAGS_OF(second) & KF_PTR_OR_SEG)) {
            first_type = TYPE_W(EXPR_W(first, EXPR_TYPE), TYPE_TARGET);
            second_type = TYPE_W(EXPR_W(second, EXPR_TYPE), TYPE_TARGET);
        } else {
            first_type = EXPR_W(first, EXPR_TYPE);
            second_type = EXPR_W(second, EXPR_TYPE);
        }
        if (!TYPES_COMPATIBLE(first_type, second_type, 1))
            return REPORT_EXPR_ERROR_PLAIN(MSG_TWO_OPERANDS_MUST, parent);
    }

    EXPR_W(parent, EXPR_OP) = EOP_QUESTION;
    if (EXPR_FLAGS_AT(TYPE_W(selected_type, TYPE_KIND)) & KF_PTR_OR_SEG) {
        first_type = EXPR_W(first, EXPR_TYPE);
        if ((EXPR_FLAGS_AT(TYPE_W(first_type, TYPE_KIND)) & KF_PTR_OR_SEG) &&
            TYPE_W(TYPE_W(first_type, TYPE_TARGET), TYPE_KIND) == TK_FUNCTION) {
            if (TYPE_B(TYPE_W(first_type, TYPE_TARGET), TYPE_FUNC_FLAGS) & 8)     /* FF_NO_PROTOTYPE */
                selected_type = EXPR_W(second, EXPR_TYPE);
            else
                selected_type = first_type;
        } else {
            first_type = TYPE_W(first_type, TYPE_TARGET);
            second_type = TYPE_W(EXPR_W(second, EXPR_TYPE), TYPE_TARGET);
            u8 attrs = TYPE_B(first_type, TYPE_ATTRS) | TYPE_B(second_type, TYPE_ATTRS);
            first_type = ADD_CV_QUALIFIERS(TYPE_W(selected_type, TYPE_TARGET), attrs & 2, attrs & 1);
            selected_type = MAKE_POINTER_TYPE(first_type, TYPE_W(selected_type, TYPE_KIND),
                                              (TYPE_B(selected_type, TYPE_ATTRS) & 0x20) != 0);
        }
        EXPR_W(tree, EXPR_TYPE) = selected_type;
    }
    EXPR_W(parent, EXPR_TYPE) = selected_type;
    EXPR_B(tree, EXPR_NODE_FLAGS) |= 1;
    EXPR_B(parent, EXPR_NODE_FLAGS) |= 1;
    return parent;
}

/* a cast node (EOP_CAST) to the type stored in it: in C++ CAST_EXPRESSION may handle it
   (class conversions); else the operand is analysed with the target type as the wanted
   type, read as an rvalue unless the cast is to a reference, and CHECK_CAST checks the
   conversion */
static u16 c78_lower_value(u16 expression, u16 type)
{
    u16 result = CPP_MODE ? CAST_EXPRESSION(expression, type) : 0;
    if (!result) {
        result = ANALYZE_EXPRESSION(LEFT(expression), EXPR_W(expression, EXPR_TYPE), 0);
        if (!(FLAGS_OF(expression) & KF_PTR_OR_SEG) || !(TYPE_B(EXPR_W(expression, EXPR_TYPE), TYPE_ATTRS) & 0x20))
            result = CONVERT_TO_RVALUE(result);
        LEFT(expression) = result;
        result = CHECK_CAST(expression);
    }
    return result;
}

/* an int constant wanted as a smaller integer type (char, short) takes that type when its
   value survives the truncation, so that for example c == 'a' can be done on bytes */
static u16 c78_apply_value_type(u16 expression, u16 type)
{
    if (!type || !(EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_INTEGRAL) || (i16)TYPE_W(type, TYPE_KIND) >= TK_INT ||
        KIND_OF(expression) != TK_INT)
        return expression;
    i32 converted = (i32)CALL_FAR(TOKEN_CONVERT, A32((u32)EXPR_L(expression, EXPR_VALUE)), A16(TYPE_W(type, TYPE_KIND)));
    if (EXPR_L(expression, EXPR_VALUE) == converted)
        EXPR_W(expression, EXPR_TYPE) = type;
    EXPR_B(expression, EXPR_NODE_FLAGS) |= 1;
    return expression;
}
