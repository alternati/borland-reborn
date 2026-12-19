/* cppinit.c: from tc101/tcc/src/cpp/CPPINIT.C (overlay ovr082): initializers of C++
   declarations.  Anything needing code at run time (constructor calls, non-constant values)
   is reserved as zero bytes and its initialisation expression is queued by QUEUE_INIT_EXPR:
   on FILE_INIT_EXPR_QUEUE at file scope, or on LOCAL_INIT_EXPR_LIST inside a function.

   Carried from bc20/port/src/cpp/cppinit.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): QUEUE_INIT_EXPR (1.01's source naming fields and constants that 2.0's
   wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PAD_TO_POSITION (the source the same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PARSE_CONST_INITIALIZER (the same but for names and constants).

   Stage 10c part 7 writes from 1.01's source, bc20/port's C read beside it: INIT_REFERENCE,
   INIT_CLASS_OBJECT, DEFINE_SCALAR_INITIALIZER, CONSTRUCT_ARRAY_ELEMENTS, PARSE_OBJECT_INIT
   (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "kind.h"
#include "exprop.h"

#define FUNCTION_ROOT W(BCC_TREE_SPECIAL_P)            /* the function being compiled */

/* packs initialisation expression (consumed) into a PACKED_EXPR_POOL_SEG record and links
   it (word 10 of the record) in front of FILE_INIT_EXPR_QUEUE outside functions or
   LOCAL_INIT_EXPR_LIST inside one */
void QUEUE_INIT_EXPR(u16 expression)
{
    expression = MAKE_LIST_NODE(expression, 0);
    u16 record = PACK_EXPR_TREE(expression);
    FREE_EXPR_TREE(expression);
    if (!FUNCTION_ROOT) {
        W(MK_FP(PACKED_EXPR_POOL_SEG, record + 10)) = FILE_INIT_EXPR_QUEUE;
        FILE_INIT_EXPR_QUEUE = record;
    } else {
        W(MK_FP(PACKED_EXPR_POOL_SEG, record + 10)) = LOCAL_INIT_EXPR_LIST;
        LOCAL_INIT_EXPR_LIST = record;
    }
}


/* zero bytes until the data position *cursor reaches end */
void PAD_TO_POSITION(i32 end, farptr cursor)
{
    if (SD(cursor) < end) {
        EMIT_ZERO_BYTES((u16)(end - SD(cursor)));
        SD(cursor) = end;
    }
}

#define S(n, o) SYM_W((n), (o))

#define SL(n, o) SYM_L((n), (o))

#define E(n, o) EXPR_W((n), (o))

#define EL(n, o) EXPR_L((n), (o))

/* the initializer of a const scalar.  A value known at compile time is stored in the
   symbol itself (SYM_CONST_VALUE: a long, or the 10-byte real) so uses fold to the
   constant; otherwise the symbol becomes an ordinary initialised variable.  An
   incompatible or non-arithmetic constant is reported and the symbol's type cleared */
void PARSE_CONST_INITIALIZER(u16 symbol, u16 type)
{
    u16 expression = ANALYZE_AND_DECAY(PARSE_ASSIGNMENT_EXPR(8), type);
    if (!IS_LINK_TIME_CONSTANT(expression)) {
        DEFINE_SCALAR_INITIALIZER(symbol, type, expression);
        return;
    }
    expression = NULL_CONSTANT_TO_POINTER(type, expression);
    if (C7_TYPE_COMPAT(type, E(expression, EXPR_TYPE), NOT_ANSI_FLAG))
        expression = SIMPLIFY_EXPRESSION(CONVERT_EXPR_TO_TYPE(type, expression, 0), 0);
    else {
        i32 from = FORMAT_TYPE(E(expression, EXPR_TYPE));       /* pascal: left to right */
        i32 to = FORMAT_TYPE(type);
        expression = REPORT_EXPR_ERROR(MSG_CANNOT_INITIALIZE, (farptr)from, to, expression);
    }
    if (E(expression, EXPR_OP) == 2) {
        SL(symbol, SYM_CONST_VALUE) = EL(expression, EXPR_VALUE);
        S(symbol, SYM_TYPE) = type;
    } else if (E(expression, EXPR_OP) == 3) {
        RTL_MEMMOVE(MK_FP(SYMBOL_POOL_SEG, symbol + SYM_STORAGE), MK_FP(EXPR_POOL_SEG, expression + EXPR_LEFT), 10);
        S(symbol, SYM_TYPE) = type;
    } else {
        expression = REPORT_EXPR_ERROR_PLAIN(MSG_ILLEGAL_INITIALIZATION, expression);
        S(symbol, SYM_TYPE) = 0;
        SL(symbol, SYM_CONST_VALUE) = 0;
    }
    FREE_EXPR_TREE(expression);
}

/* ---- stage 10c part 7 ---- */

#define ERROR_COUNT W(ERROR_COUNT_P)
#define TOKEN_KIND W(TOKEN_TYPE_P)                     /* the look-ahead token's kind */
#define CURRENT_TOKEN_VALUE W(CURRENT_TOKEN_VALUE_P)

static int is_local(u16 symbol) { return (SYM_B(symbol, SYM_STORAGE_CLASS) >> 3) == 5; }

/* "symbol = value" */
static u16 assign(u16 symbol, u16 value)
{
    u16 left = MAKE_SYMBOL_NODE(symbol);
    return MAKE_BINARY_NODE(TOK_OP_INIT, left, value);
}

/* "= expression" for reference symbol of reference type type: the stored address is
   emitted or queued.  An lvalue of the referred type is bound directly.  Otherwise a
   temporary object of the referred type is created (and linked into its name's symbol
   chain), initialised from the value ("temporary used" for a reference to non-const), and
   the reference bound to it; the temporary's own initializer is emitted when constant,
   else queued.  The reference itself is then emitted as a constant address or queued as
   symbol = &object.  1.01: EXPR_TYPE read from the node at each use; no array-size check;
   the class flags byte of the referred type's record */
void INIT_REFERENCE(u16 symbol, u16 type)
{
    u8 saved_parse = NO_ERRORS_YET;
    u16 saved_scope;
    ADVANCE_TOKEN();
    u16 tree = PARSE_ASSIGNMENT_EXPR(TOK_COMMA);
    NO_ERRORS_YET = 0;
    u16 expression = SIMPLIFY_EXPRESSION(ANALYZE_EXPRESSION(COPY_EXPR_TREE(tree), type, 0), 0);
    if (!C7_TYPE_COMPAT(type, E(expression, EXPR_TYPE), 0)) {
        if (IS_BIT_FIELD_NODE(expression) == 0 && IS_LVALUE(expression)
            && TYPES_COMPATIBLE(TYPE_W(type, TYPE_TARGET), E(expression, EXPR_TYPE), 1))
            goto finish_tree;
        if (IS_LVALUE(expression) && !(TYPE_B(TYPE_W(type, TYPE_TARGET), TYPE_ATTRS) & 1))
            REPORT_DIAGNOSTIC(MSG_TEMPORARY_USED, (i32)SYMBOL_NAME_TEXT(symbol), 0);
        u16 object = CREATE_TEMP_SYMBOL(TYPE_W(type, TYPE_TARGET), 1);
        S(object, SYM_NEXT) = NAME_W(S(object, SYM_NAME), NAME_SYMBOLS);
        NAME_W(S(object, SYM_NAME), NAME_SYMBOLS) = object;
        if ((EXPR_FLAGS_AT(TYPE_W(TYPE_W(type, TYPE_TARGET), TYPE_KIND)) & 0x40)
            && (TYPE_B(TYPE_W(type, TYPE_TARGET), TAG_CLASS_FLAGS) & TAGF_ABSTRACT))
            REPORT_DIAGNOSTIC(MSG_CANNOT_CREATE_VARIABLE, CLASS_NAME_OF_TYPE(TYPE_W(type, TYPE_TARGET)), 0);
        expression = assign(object, expression);
        expression = SIMPLIFY_EXPRESSION(ANALYZE_AND_DECAY(expression, 0), 0);
        NO_ERRORS_YET = saved_parse && !ERROR_COUNT;
        saved_scope = SELECT_SYMBOL_STREAM(object);
        if (E(expression, EXPR_OP) == EOP_ASSIGN && IS_CONSTANT_INITIALIZER(E(expression, EXPR_RIGHT)))
            EMIT_CONST_INIT_VALUE(E(expression, EXPR_RIGHT));
        else {
            EMIT_ZERO_BYTES((u16)TYPE_SIZE(E(expression, EXPR_TYPE)));
            tree = assign(object, tree);
            QUEUE_INIT_EXPR(tree);
            FREE_EXPR_TREE(expression);
        }
        SET_STREAM(saved_scope);
        tree = MAKE_SYMBOL_NODE(object);
finish_tree:
        tree = MAKE_UNARY_NODE(TOK_OP_ADDRESS, tree);
        NO_ERRORS_YET = 0;
        expression = SIMPLIFY_EXPRESSION(ANALYZE_AND_DECAY(COPY_EXPR_TREE(tree), 0), 0);
    }
    NO_ERRORS_YET = saved_parse && !ERROR_COUNT;
    saved_scope = SELECT_SYMBOL_STREAM(symbol);
    if (!IS_CONSTANT_INITIALIZER(expression)) {
        tree = assign(symbol, tree);
        EMIT_ZERO_BYTES((u16)TYPE_SIZE(type));
        QUEUE_INIT_EXPR(tree);
        FREE_EXPR_TREE(expression);
    } else {
        u16 pointer = MAKE_POINTER_TYPE(TYPE_W(type, TYPE_TARGET), TYPE_W(type, TYPE_KIND), 0);
        EMIT_CONST_INIT_VALUE(CONVERT_EXPR_TO_TYPE(pointer, expression, 0));
    }
    SET_STREAM(saved_scope);
}

/* the initializer of class object symbol: "= expression" (the argument list of a
   constructor call with one argument), "= Type(args)" (Type compatible with the object's:
   its arguments directly), "(args)", or nothing (default construction); all through
   BUILD_INIT_CALL, but arrays element by element through INIT_VECTOR_ELEMENTS (they cannot
   take arguments).  The result carries the position where the initializer started.  1.01:
   no initialisation node for "= expression"; "= Type(" looked up */
u16 PARSE_OBJECT_INIT(u16 symbol, u16 type)
{
    u16 file = CURRENT_TOKEN_FILE, line = CURRENT_TOKEN_LINE, column = CURRENT_TOKEN_LOC_WORD3;
    u16 initial, expression;
    if (CURRENT_TOKEN == TOK_LPAREN)
arguments:
        initial = PARSE_ARGUMENT_LIST(0);
    else if (CURRENT_TOKEN == TOK_ASSIGN) {
        ADVANCE_TOKEN();
        u16 named;
        if (CURRENT_TOKEN == TOK_IDENT && (named = (u16)TYPE_LOOKUP(CURRENT_TOKEN_VALUE)) != 0   /* 1.01's TYPE_LOOKUP_FAR */
            && TYPES_COMPATIBLE(named, type, 1)) {
            ADVANCE_TOKEN();
            goto arguments;
        } else
            initial = MAKE_LIST_NODE(PARSE_ASSIGNMENT_EXPR(TOK_COMMA), 0);
    } else
        initial = 0;
    if (TYPE_W(type, TYPE_KIND) == TK_ARRAY) {
        if (initial)
            expression = REPORT_EXPR_ERROR_PLAIN(MSG_VECTORS_CLASSES_MUST, 0);
        else
            expression = INIT_VECTOR_ELEMENTS(MAKE_SYMBOL_NODE(symbol), type);
    } else
        expression = BUILD_INIT_CALL(MAKE_SYMBOL_NODE(symbol), type, initial, 0, 0);
    E(expression, EXPR_SRC_FILE) = file;
    E(expression, EXPR_SRC_FILE + 2) = line;
    E(expression, EXPR_SRC_FILE + 4) = column;
    return expression;
}

/* initialises class object symbol.  "= {" is an aggregate list (INIT_DECLARATOR); anything
   else goes through PARSE_OBJECT_INIT, is checked and queued, and a static object's
   storage is reserved as zeros.  At file scope the object's destructor is registered for
   the end of the program */
void INIT_CLASS_OBJECT(u16 symbol, u16 type)
{
    u8 saved_parse = NO_ERRORS_YET;
    if (CURRENT_TOKEN == TOK_ASSIGN && (PEEK_TOKEN(), TOKEN_KIND) == TOK_LBRACE) {
        ADVANCE_TOKEN();
        INIT_DECLARATOR(symbol, type);
    } else {
        u16 expression = PARSE_OBJECT_INIT(symbol, type);
        NO_ERRORS_YET = 0;
        ANALYZE_AND_DECAY(COPY_EXPR_TREE(expression), VOID_TYPE);
        NO_ERRORS_YET = saved_parse && !ERROR_COUNT;
        QUEUE_INIT_EXPR(expression);
        if (!is_local(symbol)) {
            u16 saved_scope = SELECT_SYMBOL_STREAM(symbol);
            /* the original frame from BP-8: cursor at 4 */
            u16 mark = scratch_mark();
            farptr cursor = fp_add(scratch_alloc(8), 4);
            SD(cursor) = 0;
            PAD_TO_POSITION(TYPE_SIZE(type), cursor);
            scratch_release(mark);
            SET_STREAM(saved_scope);
        }
    }
    if (!FUNCTION_ROOT) {
        u16 node = MAKE_SYMBOL_NODE(symbol);
        TEMP_DESTRUCTOR_LIST = REGISTER_TEMP_DESTRUCTOR(node, type, TEMP_DESTRUCTOR_LIST);
    }
}

/* turns symbol into a real variable of type initialised by the (non-constant) expression
   initial: at file scope a static (storage class 3) with storage in its data segment,
   inside a function an auto variable (class 5) registered with REGISTER_SYMBOL_VARIABLE;
   INIT_SCALAR does the initialisation */
void DEFINE_SCALAR_INITIALIZER(u16 symbol, u16 type, u16 initial)
{
    /* the original frame from BP-4: cursor at 0 */
    u16 mark = scratch_mark();
    farptr cursor = scratch_alloc(4);
    SD(cursor) = 0;
    u16 saved_scope = 0;
    S(symbol, SYM_STORAGE) = 0;
    SYM_B(symbol, SYM_FLAGS) |= 3;
    S(symbol, SYM_TYPE) = type;
    if (!FUNCTION_ROOT) {
        SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x18;
        PREPARE_SYMBOL(symbol);
        saved_scope = SELECT_SYMBOL_STREAM(symbol);
    } else {
        SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x28;
        REGISTER_SYMBOL_VARIABLE(symbol);
    }
    INIT_SCALAR(symbol, type, cursor, initial);
    if (!FUNCTION_ROOT)
        SET_STREAM(saved_scope);
    scratch_release(mark);
}

/* inside an aggregate initializer, the remaining count elements of class type (from
   position *cursor of array symbol) are default constructed: a call of VECTOR_NEW_SYMBOL
   (VECTOR_VNEW_SYMBOL with virtual bases) with the address, element size, element count,
   mode and the default constructor is queued, and a static array's storage padded up to
   the end.  forbidden reports "array size too large" instead.  1.01: the class flags byte
   of the type's record */
void CONSTRUCT_ARRAY_ELEMENTS(i32 count, u16 symbol, u16 type, farptr cursor, u8 forbidden, u8 unused)
{
    (void)unused;
    if (forbidden) {
        REPORT_CURRENT_TOKEN(MSG_ARRAY_SIZE_TOO_LARGE);
        return;
    }
    while (TYPE_W(type, TYPE_KIND) == TK_ARRAY) {
        count = (i32)((u32)count * (u32)TYPE_L(type, TYPE_ARRAY_COUNT));
        type = TYPE_W(type, TYPE_TARGET);
    }
    u16 constructor = FIND_DEFAULT_CTOR(type, 1);
    if (!constructor) {
        REPORT_DIAGNOSTIC(MSG_CANNOT_FIND_INITIALIZE_225, FORMAT_SPECIAL_MEMBER(5, 0, type), 0);
        return;
    }
    u16 target = MAKE_SYMBOL_NODE(symbol);
    E(target, EXPR_RIGHT) += (u16)SD(cursor);
    u16 owner_type = (TYPE_B(type, TAG_CLASS_FLAGS) & TAGF_VIRTUAL_BASES) ? VECTOR_VNEW_SYMBOL : VECTOR_NEW_SYMBOL;
    /* pascal: the arguments are built left to right */
    u16 function = MAKE_SYMBOL_NODE(owner_type);
    u16 address = MAKE_CAST_NODE(FAR_VOID_PTR_TYPE, MAKE_UNARY_NODE(TOK_OP_ADDRESS, target));
    u16 size = MAKE_INT_CONSTANT(SIZE_T_TYPE, TYPE_SIZE(type));
    u16 number = MAKE_INT_CONSTANT(INT_TYPE, count);
    u16 mode = MAKE_INT_CONSTANT(INT_TYPE, (i32)DESTRUCTOR_CALL_FLAGS(type, constructor));
    u16 code = MAKE_UNARY_NODE(TOK_OP_ADDRESS, MAKE_SYMBOL_NODE(constructor));
    u16 expression = MAKE_CALL_NODE(function, address, size, number, mode, code);
    QUEUE_INIT_EXPR(expression);
    if (!is_local(symbol))
        PAD_TO_POSITION((i32)((u32)SD(cursor) + (u32)count * (u32)TYPE_SIZE(type)), cursor);
}
