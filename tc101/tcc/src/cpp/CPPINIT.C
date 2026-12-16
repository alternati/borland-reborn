/* target: ovr082_C29UNIT */
/* opts: -mm -G- -O -Z -p -Y -y -a */
/* Role: C++ initialization: references, class objects through constructors, constant
   initializers, array element construction, queued initializer expressions. Entry points:
   QUEUE_INIT_EXPR, INIT_REFERENCE, PARSE_OBJECT_INIT, INIT_CLASS_OBJECT,
   DEFINE_SCALAR_INITIALIZER, PARSE_CONST_INITIALIZER, CONSTRUCT_ARRAY_ELEMENTS. Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: initializers of C++ declarations, called by the declaration parser
   (parser/INITLIST.C and STMTCPP.C) once a declarator is known. A static object's
   initial value is written straight into its data segment when it is a constant
   (EMIT_CONST_INIT_VALUE after SELECT_SYMBOL_STREAM picks the symbol's segment);
   anything that needs code at run time (constructor calls, non-constant values) is
   reserved as zero bytes (EMIT_ZERO_BYTES, which emits that many zero
   bytes) and its initialization expression is queued by QUEUE_INIT_EXPR: on
   FILE_INIT_EXPR_QUEUE at file scope, from which CPPFINAL.C builds the static
   initialization function, or on LOCAL_INIT_EXPR_LIST inside a function, which
   STMTCPP.C turns into a comma expression at the declaration.
   Initializations are first analyzed with NO_ERRORS_YET forced to 0 (only to check
   them and to see if they are constant), then the flag is put back (and stays off if
   errors occurred). Objects with destructors at file scope get their destructor
   registered on TEMP_DESTRUCTOR_LIST (for the static destructor function).
   Raw offsets through local macros: E(n,0) EXPR_OP (2 constant, 3 real constant,
   0x12 EOP_ASSIGN), E(n,8) EXPR_TYPE, E(n,10)/EL EXPR_LEFT or constant value, E(n,12)
   EXPR_RIGHT; S(n,0) SYM_NEXT, S(n,2) SYM_NAME, S(n,4) SYM_TYPE, SB(n,6) SYM_FLAGS,
   SB(n,7) SYM_STORAGE_CLASS (5 auto), S/SL(n,8) SYM_CONST_VALUE. The type record is
   1.01's and written with FIELDS.H's names: TYPE_KIND (0x11 TK_ARRAY), TYPE_ATTRS,
   TYPE_TARGET, TYPE_ARRAY_COUNT, and the class flags byte TAG_CLASS_FLAGS (4 virtual
   bases, 0x80 probably abstract) read straight from the class's type record. Token 5
   builds an initialization node (operator 0x47), 0x1D takes an address. */
#include <dos.h>
#include "CPPINIT.H"
#include "MSG.H"
#include "TOKEN.H"
#include "POOL.H"
#include "SYMKIND.H"
#include "POOL.H"
#include "FIELDS.H"
/* 1.01: PARSE_OBJECT_INIT looks up "= Type(" (see there). */
extern unsigned int CURRENT_TOKEN_VALUE;
extern unsigned int far pascal TYPE_LOOKUP_FAR(unsigned int);
#define LOCATION(n) (*(struct C29Location far *)MK_FP(EXPR_POOL_SEG,(unsigned int)(n)+EXPR_SRC_FILE))

/* 0000: serialize, consume the original tree, and publish its independent record. */
/* QUEUE_INIT_EXPR: packs initialization expression (consumed) into a
   PACKED_EXPR_POOL_SEG record and links it (word 10 of the record) in front of
   FILE_INIT_EXPR_QUEUE outside functions or LOCAL_INIT_EXPR_LIST inside one
   (BCC_TREE_SPECIAL.root is the function being compiled). */
void far pascal QUEUE_INIT_EXPR(register unsigned int expression)
{
    register unsigned int record;
    expression=MAKE_LIST_NODE(expression,0);
    record=PACK_EXPR_TREE(expression);
    FREE_EXPR_TREE(expression);
    if(!BCC_TREE_SPECIAL.root) {
        PEXPR_W(record,PEXPR_LEFT)=FILE_INIT_EXPR_QUEUE;
        FILE_INIT_EXPR_QUEUE=record;
    } else {
        PEXPR_W(record,PEXPR_LEFT)=LOCAL_INIT_EXPR_LIST;
        LOCAL_INIT_EXPR_LIST=record;
    }
}
/* 004E: signed LONG ordering, but the real padding-count consumer is one WORD. */
/* PAD_TO_POSITION: emits zero bytes until the data position *cursor reaches end. */
static void near pascal PAD_TO_POSITION(long end,long far *cursor)
{
    if(*cursor<end) {
        EMIT_ZERO_BYTES((unsigned int)(end-*cursor));
        *cursor=end;
    }
}
/* 008C: reference initialization and exact temporary-scope cleanup. */
/* INIT_REFERENCE: parses "= expression" for reference symbol of reference type type
   and emits or queues the stored address. An lvalue of the referred type is bound
   directly. Otherwise a temporary object of the referred type is created (and linked
   into its name's symbol chain), initialized from the value (MSG_TEMPORARY_USED for a
   reference to non-const), and the reference is bound to it; the temporary's own
   initializer is emitted when constant, else queued. The reference itself is then
   emitted as a constant address or queued as symbol = &object. Array references with
   a different known size are an error. */
void far pascal INIT_REFERENCE(unsigned int symbol,unsigned int type)
{
    /* 1.01: no initial_type local (TCC.EXE reads EXPR_TYPE from the node at each use,
       8-byte frame) and no array-size check before the reference is stored. */
    unsigned int object;
    unsigned int saved_scope;
    unsigned int tree;
    unsigned char saved_parse;
    register unsigned int expression;
    saved_parse=NO_ERRORS_YET;
    ADVANCE_TOKEN();
    tree=PARSE_ASSIGNMENT_EXPR(TOK_COMMA);
    NO_ERRORS_YET=0;
    expression=SIMPLIFY_EXPRESSION(ANALYZE_EXPRESSION(COPY_EXPR_TREE(tree),type,0),0);
    if(!C7_TYPE_COMPAT(type,EXPR_W(expression,EXPR_TYPE),0)) {
        if(IS_BIT_FIELD_NODE(expression)==0 && IS_LVALUE(expression) &&
           TYPES_COMPATIBLE(TYPE_W(type,TYPE_TARGET),EXPR_W(expression,EXPR_TYPE),1))
            goto finish_tree;
        if(IS_LVALUE(expression) && !(TYPE_B(TYPE_W(type,TYPE_TARGET),TYPE_ATTRS)&TA_CONST))
            REPORT_DIAGNOSTIC(MSG_TEMPORARY_USED,SYMBOL_NAME_TEXT(symbol),0L);
        object=CREATE_TEMP_SYMBOL(TYPE_W(type,TYPE_TARGET),1);
        SYM_W(object,SYM_NEXT)=NAME_W(SYM_W(object,SYM_NAME),NAME_SYMBOLS);
        NAME_W(SYM_W(object,SYM_NAME),NAME_SYMBOLS)=object;
        /* 1.01: class flags read straight from the type record (byte at +20h). */
        if((EXPR_FLAGS[TYPE_W(TYPE_W(type,TYPE_TARGET),TYPE_KIND)]&KF_STRUCT) &&
           (TYPE_B(TYPE_W(type,TYPE_TARGET),TAG_CLASS_FLAGS)&TAGF_ABSTRACT))
            REPORT_DIAGNOSTIC(MSG_CANNOT_CREATE_VARIABLE,(char far *)CLASS_NAME_OF_TYPE(TYPE_W(type,TYPE_TARGET)),0L);
        expression=MAKE_BINARY_NODE(TOK_OP_INIT,MAKE_SYMBOL_NODE(object),expression);
        expression=SIMPLIFY_EXPRESSION(ANALYZE_AND_DECAY(expression,0),0);
        NO_ERRORS_YET=saved_parse && !ERROR_COUNT;
        saved_scope=SELECT_SYMBOL_STREAM(object);
        if(EXPR_W(expression,EXPR_OP)==EOP_ASSIGN && IS_CONSTANT_INITIALIZER(EXPR_W(expression,EXPR_RIGHT)))
            EMIT_CONST_INIT_VALUE(EXPR_W(expression,EXPR_RIGHT));
        else {
            EMIT_ZERO_BYTES((unsigned int)TYPE_SIZE(EXPR_W(expression,EXPR_TYPE)));
            tree=MAKE_BINARY_NODE(TOK_OP_INIT,MAKE_SYMBOL_NODE(object),tree);
            QUEUE_INIT_EXPR(tree);
            FREE_EXPR_TREE(expression);
        }
        SET_STREAM(saved_scope);
        tree=MAKE_SYMBOL_NODE(object);
finish_tree:
        tree=MAKE_UNARY_NODE(TOK_OP_ADDRESS,tree);
        NO_ERRORS_YET=0;
        expression=SIMPLIFY_EXPRESSION(ANALYZE_AND_DECAY(COPY_EXPR_TREE(tree),0),0);
    }
    NO_ERRORS_YET=saved_parse && !ERROR_COUNT;
    saved_scope=SELECT_SYMBOL_STREAM(symbol);
    if(!IS_CONSTANT_INITIALIZER(expression)) {
        tree=MAKE_BINARY_NODE(TOK_OP_INIT,MAKE_SYMBOL_NODE(symbol),tree);
        EMIT_ZERO_BYTES((unsigned int)TYPE_SIZE(type));
        QUEUE_INIT_EXPR(tree);
        FREE_EXPR_TREE(expression);
    } else
        EMIT_CONST_INIT_VALUE(CONVERT_EXPR_TO_TYPE(MAKE_POINTER_TYPE(TYPE_W(type,TYPE_TARGET),TYPE_W(type,TYPE_KIND),0),expression,0));
    SET_STREAM(saved_scope);
}
/* 03B1: retain the incoming source location before any scanner work. */
/* PARSE_OBJECT_INIT: parses the initializer of class object symbol: "= expression"
   (an initialization node), "(args)" (a constructor call through BUILD_INIT_CALL), or
   nothing (default construction; arrays element by element through
   INIT_VECTOR_ELEMENTS; arrays cannot take arguments, MSG_VECTORS_CLASSES_MUST).
   The result carries the position where the initializer started. */
/* 1.01: "= expression" is not an initialization node but the argument list of a
   constructor call, (expression) as a list node; "= Type(args)" with a type
   compatible with the object's takes Type's arguments directly. Every form goes
   through the array check and BUILD_INIT_CALL (TCC.EXE 034A..0437). */
unsigned int far pascal PARSE_OBJECT_INIT(unsigned int symbol,unsigned int type)
{
    unsigned int named;
    struct C29Location location;
    register unsigned int expression;
    register unsigned int initial;
    location.file=CURRENT_TOKEN_RECORD.location.file;
    location.line=CURRENT_TOKEN_RECORD.location.line;
    location.column=CURRENT_TOKEN_RECORD.location.column;
    if(CURRENT_TOKEN==TOK_LPAREN)
arguments:
        initial=PARSE_ARGUMENT_LIST(0);
    else if(CURRENT_TOKEN==TOK_ASSIGN) {
        ADVANCE_TOKEN();
        if(CURRENT_TOKEN==TOK_IDENT && (named=TYPE_LOOKUP_FAR(CURRENT_TOKEN_VALUE))!=0 &&
           TYPES_COMPATIBLE(named,type,1)) {
            ADVANCE_TOKEN();
            goto arguments;
        } else
            initial=MAKE_LIST_NODE(PARSE_ASSIGNMENT_EXPR(TOK_COMMA),0);
    } else
        initial=0;
    if(TYPE_W(type,TYPE_KIND)==TK_ARRAY) {
        if(initial)
            expression=REPORT_EXPR_ERROR_PLAIN(MSG_VECTORS_CLASSES_MUST,0);
        else
            expression=INIT_VECTOR_ELEMENTS(MAKE_SYMBOL_NODE(symbol),type);
    } else
        expression=BUILD_INIT_CALL(MAKE_SYMBOL_NODE(symbol),type,initial,0,0);
    LOCATION(expression)=location;
    return expression;
}
/* 0478: direct class setup or expression emission, then the original outer-chain update. */
/* INIT_CLASS_OBJECT: initializes class object symbol. "= {" is an aggregate list
   (INIT_DECLARATOR); anything else goes through PARSE_OBJECT_INIT, is checked and
   queued, and a static object's storage is reserved as zeros. At file scope the
   object's destructor is registered for the end of the program. */
void far pascal INIT_CLASS_OBJECT(register unsigned int symbol,unsigned int type)
{
    /* 1.01: type stays on the stack and expression is DI (TCC.EXE 043A, 8-byte frame). */
    long cursor;
    unsigned int saved_scope;
    unsigned char saved_parse;
    register unsigned int expression;
    saved_parse=NO_ERRORS_YET;
    if(CURRENT_TOKEN==TOK_ASSIGN && (PEEK_TOKEN(),TOKEN_TYPE.kind)==TOK_LBRACE) {
        ADVANCE_TOKEN();
        INIT_DECLARATOR(symbol,type);
    } else {
        expression=PARSE_OBJECT_INIT(symbol,type);
        NO_ERRORS_YET=0;
        ANALYZE_AND_DECAY(COPY_EXPR_TREE(expression),VOID_TYPE);
        NO_ERRORS_YET=saved_parse && !ERROR_COUNT;
        QUEUE_INIT_EXPR(expression);
        if((SYM_B(symbol,SYM_STORAGE_CLASS)>>3)!=SC_AUTO) {
            saved_scope=SELECT_SYMBOL_STREAM(symbol);
            cursor=0L;
            PAD_TO_POSITION(TYPE_SIZE(type),&cursor);
            SET_STREAM(saved_scope);
        }
    }
    if(!BCC_TREE_SPECIAL.root)
        TEMP_DESTRUCTOR_LIST=REGISTER_TEMP_DESTRUCTOR(MAKE_SYMBOL_NODE(symbol),type,TEMP_DESTRUCTOR_LIST);
}
/* 054E: initialize symbol category and pass the genuine LONG cursor output. */
/* DEFINE_SCALAR_INITIALIZER: turns symbol into a real variable of type initialized
   by the (non-constant) expression initial: at file scope a static (storage class 3)
   with storage in its data segment, inside a function an auto variable (class 5)
   registered with REGISTER_SYMBOL_VARIABLE; INIT_SCALAR does the initialization. */
void far pascal DEFINE_SCALAR_INITIALIZER(register unsigned int symbol,unsigned int type,unsigned int initial)
{
    /* 1.01: saved_scope is DI and type stays on the stack (TCC.EXE 0510, 4-byte frame). */
    long cursor;
    register unsigned int saved_scope;
    cursor=0L;
    saved_scope=0;
    SYM_W(symbol,SYM_STORAGE)=0;
    SYM_B(symbol,SYM_FLAGS)|=3;
    SYM_W(symbol,SYM_TYPE)=type;
    if(!BCC_TREE_SPECIAL.root) {
        SYM_B(symbol,SYM_STORAGE_CLASS)=(SYM_B(symbol,SYM_STORAGE_CLASS)&7)|0x18;
        PREPARE_SYMBOL(symbol);
        saved_scope=SELECT_SYMBOL_STREAM(symbol);
    } else {
        SYM_B(symbol,SYM_STORAGE_CLASS)=(SYM_B(symbol,SYM_STORAGE_CLASS)&7)|0x28;
        REGISTER_SYMBOL_VARIABLE(symbol);
    }
    INIT_SCALAR(symbol,type,&cursor,initial);
    if(!BCC_TREE_SPECIAL.root)
        SET_STREAM(saved_scope);
}
/* 05DE: scalar constant publication or the existing full initializer path. */
/* PARSE_CONST_INITIALIZER: initializer of a const scalar. A value known at compile
   time is stored in the symbol itself (SYM_CONST_VALUE: a long, or the 10-byte real)
   so uses fold to the constant (RESOLVE_SYMBOL_NODE in CPPCAST.C does that for storage
   class 9, probably set by the caller); otherwise the symbol
   becomes an ordinary initialized variable (DEFINE_SCALAR_INITIALIZER). An
   incompatible or non-arithmetic constant is reported and the symbol's type cleared. */
void far pascal PARSE_CONST_INITIALIZER(register unsigned int symbol,unsigned int type)
{
    register unsigned int expression;
    expression=ANALYZE_AND_DECAY(PARSE_ASSIGNMENT_EXPR(TOK_COMMA),type);
    if(!IS_LINK_TIME_CONSTANT(expression))
        DEFINE_SCALAR_INITIALIZER(symbol,type,expression);
    else {
        expression=NULL_CONSTANT_TO_POINTER(type,expression);
        if(C7_TYPE_COMPAT(type,EXPR_W(expression,EXPR_TYPE),NOT_ANSI_FLAG))
            expression=SIMPLIFY_EXPRESSION(CONVERT_EXPR_TO_TYPE(type,expression,0),0);
        else
            expression=REPORT_EXPR_ERROR(MSG_CANNOT_INITIALIZE,(char far *)FORMAT_TYPE(EXPR_W(expression,EXPR_TYPE)),FORMAT_TYPE(type),expression);
        if(EXPR_W(expression,EXPR_OP)==EOP_CONST) {
            SYM_L(symbol,SYM_CONST_VALUE)=EXPR_L(expression,EXPR_VALUE);
store_type:
            SYM_W(symbol,SYM_TYPE)=type;
        } else if(EXPR_W(expression,EXPR_OP)==EOP_REAL) {
            RTL_MEMMOVE(MK_FP(SYMBOL_POOL_SEG,symbol+SYM_STORAGE),MK_FP(EXPR_POOL_SEG,expression+EXPR_LEFT),10);
            goto store_type;
        } else {
            expression=REPORT_EXPR_ERROR_PLAIN(MSG_ILLEGAL_INITIALIZATION,expression);
            SYM_W(symbol,SYM_TYPE)=0;
            SYM_L(symbol,SYM_CONST_VALUE)=0L;
        }
        FREE_EXPR_TREE(expression);
    }
}
/* 06F3: aggregate construction; the final BYTE is a genuine unused incoming formal. */
/* CONSTRUCT_ARRAY_ELEMENTS: inside an aggregate initializer, the remaining count
   elements of class type (from position *cursor of array symbol) are default
   constructed: queues a call of VECTOR_NEW_SYMBOL (VECTOR_VNEW_SYMBOL with virtual
   bases) with the address, element size, element count, mode and the default
   constructor, and pads a static array's storage up to the end. forbidden reports
   MSG_ARRAY_SIZE_TOO_LARGE instead. */
void far pascal CONSTRUCT_ARRAY_ELEMENTS(long count,unsigned int symbol,register unsigned int type,
    long far *cursor,unsigned char forbidden,unsigned char unused)
{
    /* 1.01: constructor is DI and symbol stays on the stack (TCC.EXE 06B6, 6-byte frame). */
    unsigned int target;
    unsigned int expression;
    unsigned int owner_type;
    register unsigned int constructor;
    if(forbidden) {
        REPORT_CURRENT_TOKEN(MSG_ARRAY_SIZE_TOO_LARGE);
        return;
    }
    while(TYPE_W(type,TYPE_KIND)==TK_ARRAY) {
        count*=TYPE_L(type,TYPE_ARRAY_COUNT);
        type=TYPE_W(type,TYPE_TARGET);
    }
    constructor=FIND_DEFAULT_CTOR(type,1);
    if(!constructor) {
        REPORT_DIAGNOSTIC(MSG_CANNOT_FIND_INITIALIZE_225,(char far *)FORMAT_SPECIAL_MEMBER(TOK_CTOR,0,type),0L);
        return;
    }
    target=MAKE_SYMBOL_NODE(symbol);
    EXPR_W(target,EXPR_RIGHT)+=(unsigned int)*cursor;
    /* 1.01: class flags read straight from the type record (byte at +20h). */
    owner_type=(TYPE_B(type,TAG_CLASS_FLAGS)&TAGF_VIRTUAL_BASES)?VECTOR_VNEW_SYMBOL:VECTOR_NEW_SYMBOL;
    expression=MAKE_CALL_NODE(
        MAKE_SYMBOL_NODE(owner_type),
        MAKE_CAST_NODE(FAR_VOID_PTR_TYPE,MAKE_UNARY_NODE(TOK_OP_ADDRESS,target)),
        MAKE_INT_CONSTANT(SIZE_T_TYPE,TYPE_SIZE(type)),
        MAKE_INT_CONSTANT(INT_TYPE,count),
        MAKE_INT_CONSTANT(INT_TYPE,(long)(int)DESTRUCTOR_CALL_FLAGS(type,constructor)),
        MAKE_UNARY_NODE(TOK_OP_ADDRESS,MAKE_SYMBOL_NODE(constructor)));
    QUEUE_INIT_EXPR(expression);
    if((SYM_B(symbol,SYM_STORAGE_CLASS)>>3)!=SC_AUTO)
        PAD_TO_POSITION(*cursor+count*TYPE_SIZE(type),cursor);
}
