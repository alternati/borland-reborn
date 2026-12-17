/* target: ovr071_C18UNIT */
/* opts: -mm -G- -O -Z -p -Y -a */
/* Role: C++ expressions: function calls: overloaded call resolution, virtual calls through
   the vtable, operator function calls, member-pointer calls, argument conversion and
   defaults. Entry points: RESOLVE_OVERLOADED_CALL, VIRTUAL_TABLE_ENTRY, LOWER_VIRTUAL_CALL,
   TRY_UNARY_OPERATOR_CALL, TRY_BINARY_OPERATOR_CALL, PREPARE_CALL, CONVERT_ARGUMENT,
   DEFAULT_ARGUMENT. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: the C++ side of function calls, used by expression analysis
   (expr/CALLCHK.C and the operator checks). A call node has the callee in EXPR_LEFT
   and a chain of list nodes in EXPR_RIGHT (each list node: EXPR_LEFT next, EXPR_RIGHT
   the argument). For a member function the object becomes the first argument, and
   node flag 0x40 on the first list node marks that.
   - PREPARE_CALL runs first on every call: it applies operator() to class objects,
     rewrites obj.f(...) and obj.*pf(...) into calls with the object as first argument
     (REWRITE_MEMBER_CALL, LOWER_MEMBER_POINTER_CALL), resolves overloaded names
     (RESOLVE_OVERLOADED_CALL) and converts the object to the function's own class
     (ADJUST_THIS_ARGUMENT).
   - LOWER_VIRTUAL_CALL turns a call of a virtual function through an object that is
     not exactly known into an indirect call through the virtual table
     (VIRTUAL_TABLE_ENTRY).
   - TRY_UNARY_OPERATOR_CALL and TRY_BINARY_OPERATOR_CALL replace an operator applied
     to class operands by a call of the chosen operator function.
   - CONVERT_ARGUMENT converts each argument to its parameter type (classes with
     constructors by address, references bound to objects or to temporaries) and
     DEFAULT_ARGUMENT supplies default arguments.
   The code uses raw offsets through local macros: E(n,0) EXPR_OP, E(n,6) the node flag byte
   (EXPR_NODE_FLAGS), E(n,8) EXPR_TYPE, E(n,10) EXPR_LEFT, E(n,12) EXPR_RIGHT, E(n,14)
   EXPR_SCOPE_CLASS (the X of X::f), LOCATION the source position (EXPR_SRC_FILE); S(n,0)
   SYM_OWNER_CLASS, S(n,2) SYM_NAME, S(n,4) SYM_TYPE, SB(n,6) SYM_FLAGS (0x10 member),
   SB(n,SYM_FUNC_FLAGS) (0x40 static member), S(n,SYM_FUNC_KIND) (2 conversion, 3
   constructor, 4 destructor), SYM_NEXT_OVERLOAD, SYM_VIRTUAL_INDEX; T(n,TYPE_KIND) (0x12
   TK_FUNCTION, 0x0F TK_FAR_PTR), TYPE_ATTRS, TYPE_MEMBER_CLASS, TYPE_TARGET,
   TYPE_FUNC_FLAGS; TB(type,TAG_CLASS_FLAGS) (4 virtual bases); M(n,6) MEMB_VALUE; A(n,2)
   FORMAL_TYPE, A(n,8) FORMAL_DEFAULT_ARG; 1.01: unlike 2.0 it has no huge classes (no far
   virtual table entries) and no dynamically dispatched (DDVT) functions, and the class
   flags are a byte in the type record itself. N(scope,0x10) SCOPE_TEMPS. Nodes are built
   with token codes (0x16 '+', 0x17 '-', 0x18 unary '*', 0x1D unary address-of, 0x2F '.',
   0x30 '->', 5 initialization (operator 0x47); see CPPCTOR.C); expression operators 0x3B
   and 0x3C are '.' and '.*'. */
#include <dos.h>
#include "CPPCALL.H"
#include "MSG.H"
#include "TOKEN.H"
#include "POOL.H"
#include "SYMKIND.H"
#include "STRUCTS.H"
#include "POOL.H"
#include "FIELDS.H"

/* ---- ADJUST_THIS_ARGUMENT (ovr071:0000) ---- */
/* ADJUST_THIS_ARGUMENT: for a call of a member function with the object as first argument,
   checks that the function is accessible through the object's class (MSG_NOT_ACCESSIBLE),
   converts the object to the class that declares the function when it is a derived class
   (via its address and CONVERT_DERIVED_TO_BASE), and drops the object argument for a static
   member function. type is the object's class (0 or a non-class means no object). Calls
   without an object (direct) are only access-checked against CURRENT_CLASS_TYPE. */
static unsigned int near pascal ADJUST_THIS_ARGUMENT(register unsigned int expression,unsigned int type)
{
    unsigned int target;
    unsigned int temporary;
    unsigned char direct;
    unsigned int context;
    register unsigned int callee;
    callee=EXPR_W(expression,EXPR_LEFT);
    direct=!(EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT) || EXPR_W(callee,EXPR_OP)!=EOP_SYMBOL ||
        TYPE_W(EXPR_W(callee,EXPR_TYPE),TYPE_KIND)!=TK_FUNCTION ||
        ((SYM_B(EXPR_W(callee,EXPR_LEFT),SYM_FUNC_FLAGS)&SYMF_STATIC_MEMBER) && !(EXPR_B(EXPR_W(expression,EXPR_RIGHT),EXPR_NODE_FLAGS)&ENF_OBJECT_ARG)) ||
        !(SYM_B(EXPR_W(callee,EXPR_LEFT),SYM_FLAGS)&SYF_MEMBER);
    context=direct?CURRENT_CLASS_TYPE:EXPR_W(EXPR_W(EXPR_W(expression,EXPR_RIGHT),EXPR_RIGHT),EXPR_TYPE);
    if(EXPR_W(callee,EXPR_OP)==EOP_SYMBOL && TYPE_W(EXPR_W(callee,EXPR_TYPE),TYPE_KIND)==TK_FUNCTION &&
       (SYM_B(EXPR_W(callee,EXPR_LEFT),SYM_FLAGS)&SYF_MEMBER) && !SYMBOL_ACCESSIBLE(EXPR_W(callee,EXPR_LEFT),context))
        return REPORT_EXPR_ERROR(MSG_NOT_ACCESSIBLE,FORMAT_SYMBOL(EXPR_W(callee,EXPR_LEFT)),0L,expression);
    if(direct==0) {
        target=SYM_W(SYM_W(EXPR_W(callee,EXPR_LEFT),SYM_OWNER_CLASS),SYM_TYPE);
        if(!TYPES_COMPATIBLE(context,target,1)) {
            temporary=MAKE_ADDRESS_OF(EXPR_W(EXPR_W(expression,EXPR_RIGHT),EXPR_RIGHT));
            temporary=CONVERT_DERIVED_TO_BASE(temporary,type,EXPR_W(callee,EXPR_SCOPE_CLASS),target,0,0);
            EXPR_W(EXPR_W(expression,EXPR_RIGHT),EXPR_RIGHT)=MAKE_DEREFERENCE(temporary);
        }
        if((SYM_B(EXPR_W(callee,EXPR_LEFT),SYM_FUNC_FLAGS)&SYMF_STATIC_MEMBER) && (EXPR_B(EXPR_W(expression,EXPR_RIGHT),EXPR_NODE_FLAGS)&ENF_OBJECT_ARG)) {
            temporary=EXPR_W(expression,EXPR_RIGHT);
            EXPR_W(expression,EXPR_RIGHT)=EXPR_W(temporary,EXPR_LEFT);
            EXPR_W(temporary,EXPR_LEFT)=0;
            FREE_EXPR_TREE(temporary);
        }
    }
    return expression;
}
/* ---- RESOLVE_OVERLOADED_CALL (ovr071:01D2) ---- */
/* RESOLVE_OVERLOADED_CALL: when the callee names an overloaded function (it has a
   SYM_NEXT_OVERLOAD and is not a conversion function), analyzes every argument and
   picks the overload with SELECT_OVERLOAD; none fitting is MSG_COULD_NOT_FIND_MATCH.
   The argument positions are saved around the analysis so messages still point at
   the source. type is the object's class for member calls. */
/* 1.01: expression on the stack, argument in DI */
unsigned int far pascal RESOLVE_OVERLOADED_CALL(unsigned int expression,unsigned int type)
{
    unsigned int selected;
    struct C21Location saved;
    unsigned char flag;
    register unsigned int callee;
    register unsigned int argument;
    callee=EXPR_W(expression,EXPR_LEFT);
    if(EXPR_W(callee,EXPR_OP)!=EOP_SYMBOL || TYPE_W(EXPR_W(callee,EXPR_TYPE),TYPE_KIND)!=TK_FUNCTION ||
       SYM_W(EXPR_W(callee,EXPR_LEFT),SYM_NEXT_OVERLOAD)==0 || SYM_W(EXPR_W(callee,EXPR_LEFT),SYM_FUNC_KIND)==FK_CONVERSION)
        return expression;
    for(argument=EXPR_W(expression,EXPR_RIGHT);argument;argument=EXPR_W(argument,EXPR_LEFT)) {
        saved=EXPR_LOCATION(EXPR_W(argument,EXPR_RIGHT));
        EXPR_W(argument,EXPR_RIGHT)=CHECK_NULL_CONSTANT(CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(EXPR_W(argument,EXPR_RIGHT),0,0)),&flag);
        EXPR_LOCATION(EXPR_W(argument,EXPR_RIGHT))=saved;
    }
    selected=SELECT_OVERLOAD(expression,EXPR_W(callee,EXPR_LEFT),0,0);
    if(!selected)
        return REPORT_EXPR_ERROR(MSG_COULD_NOT_FIND_MATCH,FORMAT_CALL_SIGNATURE(expression,type),0L,expression);
    EXPR_W(callee,EXPR_LEFT)=selected;
    EXPR_B(callee,EXPR_NODE_FLAGS)&=0xFE;
    EXPR_W(expression,EXPR_LEFT)=RESOLVE_SYMBOL_REFERENCE(callee,0);
    return expression;
}
/* ---- VIRTUAL_TABLE_ENTRY (ovr071:030E) ---- */
/* VIRTUAL_TABLE_ENTRY: *(entry *)(expression->vptr + index), the virtual table entry
   number index of class type, where expression points to the object and vptr is the
   hidden member found by BCC_MEMBER_LOOKUP; the entry type is near (2.0 makes it far
   for a huge class). */
unsigned int far pascal VIRTUAL_TABLE_ENTRY(unsigned int index,unsigned int type,unsigned int expression) /* 1.01: type not register */
{
    unsigned int member;
    register unsigned int result;
    member=BCC_MEMBER_LOOKUP(type);
    result=MAKE_BINARY_NODE(TOK_ARROW,expression,MAKE_FIELD_REF_NODE(member));
    /* 1.01: no huge classes, the entry is always near (TCC.EXE pushes the one type) */
    result=MAKE_CAST_NODE(VTABLE_ENTRY_PTR_TYPE,MAKE_BINARY_NODE(TOK_PLUS,result,index));
    result=MAKE_UNARY_NODE(TOK_STAR,result);
    result=ANALYZE_EXPRESSION(result,0,0);
    return result;
}
/* ---- LOWER_VIRTUAL_CALL (ovr071:0369) ---- */
/* LOWER_VIRTUAL_CALL: if the callee of call node expression is a virtual function
   (SYM_VIRTUAL_INDEX > 0) and the call is not qualified (no X:: and not on an object
   of exactly known class, see REWRITE_MEMBER_CALL), rewrites it as an indirect call:
   the object's address is saved in a temporary (returned through *type), the callee
   becomes the func part of the table entry at index - 1 (SYM_VIRTUAL_INDEX is the
   entry's byte offset plus 1, see TYPE_OFFSET in CLASSDEF.C; near or far member by the
   function's model) and the first argument becomes *temporary. (2.0 also refuses
   dynamically dispatched functions here; 1.01 has none.) */
void far pascal LOWER_VIRTUAL_CALL(unsigned int expression,unsigned int far *type)
{
    unsigned int index;
    unsigned int result;
    unsigned int context;
    unsigned int temporary;
    unsigned int member_expression;
    unsigned char far_model;
    register unsigned int pointer_type; /* 1.01: in SI */
    register unsigned int callee;
    callee=EXPR_W(expression,EXPR_LEFT);
    index=0;
    if(!EXPR_W(callee,EXPR_SCOPE_CLASS) && TYPE_W(SYM_W(EXPR_W(callee,EXPR_LEFT),SYM_TYPE),TYPE_KIND)==TK_FUNCTION)
        index=SYM_W(EXPR_W(callee,EXPR_LEFT),SYM_VIRTUAL_INDEX);
    if(index>0) {
        pointer_type=EXPR_W(callee,EXPR_TYPE);
        if(!(EXPR_FLAGS[TYPE_W(pointer_type,TYPE_KIND)]&KF_PTR_OR_SEG)) {
            far_model=(TYPE_B(pointer_type,TYPE_FUNC_FLAGS)&FF_FAR)!=0;
            pointer_type=MAKE_POINTER_TYPE(pointer_type,0,0);
        } else
            far_model=TYPE_W(pointer_type,TYPE_KIND)==TK_FAR_PTR;
        EXPR_W(EXPR_W(expression,EXPR_RIGHT),EXPR_RIGHT)=CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(EXPR_W(EXPR_W(expression,EXPR_RIGHT),EXPR_RIGHT),0,0));
        context=EXPR_W(EXPR_W(EXPR_W(expression,EXPR_RIGHT),EXPR_RIGHT),EXPR_TYPE);
        FREE_EXPR_NODE(callee);
        temporary=MAKE_ADDRESS_OF(EXPR_W(EXPR_W(expression,EXPR_RIGHT),EXPR_RIGHT));
        SAVE_EXPR_IN_TEMP(&temporary,type);
        temporary=ANALYZE_EXPRESSION(temporary,0,0);
        result=VIRTUAL_TABLE_ENTRY(MAKE_INT_CONSTANT(INT_TYPE,(long)(index-1)),context,
            COPY_EXPR_TREE(temporary));
        member_expression=MAKE_BINARY_NODE(TOK_DOT,result,
            MAKE_FIELD_REF_NODE(far_model?VTABLE_FAR_FUNC_MEMBER:VTABLE_NEAR_FUNC_MEMBER));
        member_expression=MAKE_UNARY_NODE(TOK_STAR,MAKE_CAST_NODE(pointer_type,member_expression));
        EXPR_W(EXPR_W(expression,EXPR_RIGHT),EXPR_RIGHT)=MAKE_DEREFERENCE(ANALYZE_EXPRESSION(temporary,0,0));
        EXPR_W(expression,EXPR_LEFT)=DECAY_TO_POINTER(ANALYZE_EXPRESSION(member_expression,pointer_type,0));
    }
}
/* ---- CHECK_CONST_THIS (ovr071:052C) ---- */
/* CHECK_CONST_THIS: calling member function symbol on a const object expression:
   unless the function is const (or a constructor or destructor) warns
   MSG_NON_CONST_FUNCTION; the object's type then loses its cv qualifiers so the call
   can go on. */
static void near pascal CHECK_CONST_THIS(register unsigned int symbol,register unsigned int expression)
{
    if((TYPE_B(EXPR_W(expression,EXPR_TYPE),TYPE_ATTRS)&TA_CONST) && !(TYPE_B(SYM_W(symbol,SYM_TYPE),TYPE_ATTRS)&TA_CONST)) {
        if(SYM_W(symbol,SYM_FUNC_KIND)!=FK_CTOR && SYM_W(symbol,SYM_FUNC_KIND)!=FK_DTOR)
            REPORT_DIAGNOSTIC_AT(MSG_NON_CONST_FUNCTION,FORMAT_SYMBOL(symbol),0L,EXPR_W(expression,EXPR_SRC_LINE),EXPR_W(expression,EXPR_SRC_WORD3));
        /* 1.01: the unqualified class is the body record the qualified copy points to
           (TYPE_TAG_BODY); 2.0 calls a function to strip the qualifiers */
        EXPR_W(expression,EXPR_TYPE)=TYPE_W(EXPR_W(expression,EXPR_TYPE),TYPE_TAG_BODY);
    }
}
/* ---- TRY_UNARY_OPERATOR_CALL (ovr071:05B6) ---- */
/* TRY_UNARY_OPERATOR_CALL: *output is a unary operator node (node flag 0x20 set by
   MAKE_UNARY_NODE) whose operand is a class object. Looks for operatorX both as a
   member of the class and as a global function (the operator's name comes from
   C18_OPERATOR_TOKENS and TOKEN_NAMES) and lets SELECT_OVERLOAD choose. On success
   replaces *output with the checked call and returns 1; returns 0 to let the caller
   apply the built-in operator. operation is passed on to SELECT_OVERLOAD.
   1.01: two parameters (retf 6), no context: CHECK_CALL_ARGUMENTS gets 0. */
unsigned char far pascal TRY_UNARY_OPERATOR_CALL(unsigned int far *output,unsigned int operation)
{
    unsigned int wrapper;
    unsigned int symbol;
    unsigned int name;
    unsigned char flag;
    unsigned int type;
    unsigned int member;
    unsigned int candidate;
    register unsigned int original;
    register unsigned int result;
    original=*output;
    type=EXPR_W(EXPR_W(original,EXPR_LEFT),EXPR_TYPE);
    if(!(EXPR_B(original,EXPR_NODE_FLAGS)&ENF_NOT_GLOBAL) || !(EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT))
        return 0;
    EXPR_W(original,EXPR_LEFT)=CHECK_NULL_CONSTANT(EXPR_W(original,EXPR_LEFT),&flag);
    wrapper=MAKE_LIST_NODE(EXPR_W(original,EXPR_LEFT),0);
    EXPR_B(wrapper,EXPR_NODE_FLAGS)|=ENF_OBJECT_ARG;
    EXPR_LOCATION(wrapper)=EXPR_LOCATION(original);
    name=TOKEN_NAMES[C18_OPERATOR_TOKENS[EXPR_W(original,EXPR_OP)]];
    member=type==0?0:FIND_MEMBER_REPORT(name,type);
    candidate=member==0?0:MEMBER_W(member,MEMB_VALUE);
    result=MAKE_BINARY_NODE(TOK_LPAREN,0,wrapper);
    EXPR_LOCATION(result)=EXPR_LOCATION(original);
    symbol=SELECT_OVERLOAD(result,LOOKUP_NAME(name),candidate,operation);
    if(!symbol) {
        FREE_EXPR_NODE(wrapper);
        FREE_EXPR_NODE(result);
        return 0;
    }
    EXPR_W(result,EXPR_LEFT)=RESOLVE_SYMBOL_REFERENCE(MAKE_SYMBOL_NODE(symbol),0);
    EXPR_LOCATION(EXPR_W(result,EXPR_LEFT))=EXPR_LOCATION(original);
    if(SYM_B(symbol,SYM_FLAGS)&SYF_MEMBER)
        CHECK_CONST_THIS(symbol,EXPR_W(wrapper,EXPR_RIGHT));
    result=ADJUST_THIS_ARGUMENT(result,type);
    FREE_EXPR_NODE(original);
    *output=CHECK_CALL_ARGUMENTS(result,0);
    return 1;
}
/* ---- TRY_BINARY_OPERATOR_CALL (ovr071:0770) ---- */
/* TRY_BINARY_OPERATOR_CALL: the same for a binary operator where either operand is a
   class object. Operator 0x47 is initialization (T x = y; CHECK_INITIALIZATION in
   EXPRDISP.C) and is used by CHECK_CPP_INITIALIZATION to get a constructor call; for a
   class with virtual bases the hidden 0 argument is then inserted after the object,
   as BUILD_CONSTRUCTOR_CALL does. On failure all the list nodes built are freed.
   1.01: two parameters (retf 6), as TRY_UNARY_OPERATOR_CALL. */
unsigned char far pascal TRY_BINARY_OPERATOR_CALL(unsigned int far *output,unsigned int operation)
{
    unsigned int type;
    unsigned int symbol;
    unsigned char flag;
    unsigned char assignment;
    unsigned int result;
    unsigned int name;
    unsigned int member;
    unsigned int candidate;
    unsigned int previous;
    register unsigned int original;
    register unsigned int arguments;
    original=*output;
    type=EXPR_W(EXPR_W(original,EXPR_LEFT),EXPR_TYPE);
    if(!(EXPR_B(original,EXPR_NODE_FLAGS)&ENF_NOT_GLOBAL) ||
       (!(EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT) &&
        !(EXPR_FLAGS[TYPE_W(EXPR_W(EXPR_W(original,EXPR_RIGHT),EXPR_TYPE),TYPE_KIND)]&KF_STRUCT)))
        return 0;
    EXPR_W(original,EXPR_LEFT)=CHECK_NULL_CONSTANT(EXPR_W(original,EXPR_LEFT),&flag);
    EXPR_W(original,EXPR_RIGHT)=CHECK_NULL_CONSTANT(EXPR_W(original,EXPR_RIGHT),&flag);
    arguments=MAKE_LIST_NODE(EXPR_W(original,EXPR_RIGHT),0);
    assignment=0;
    if(EXPR_W(original,EXPR_OP)==EOP_INIT && (EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT))
        assignment=(TYPE_B(type,TAG_CLASS_FLAGS)&TAGF_VIRTUAL_BASES)!=0;
    if(!(EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT))
        type=0;
    if(assignment)
        arguments=MAKE_LIST_NODE(MAKE_INT_CONSTANT(INT_TYPE,0L),arguments);
    arguments=MAKE_LIST_NODE(EXPR_W(original,EXPR_LEFT),arguments);
    EXPR_B(arguments,EXPR_NODE_FLAGS)|=ENF_OBJECT_ARG;
    name=TOKEN_NAMES[C18_OPERATOR_TOKENS[EXPR_W(original,EXPR_OP)]];
    member=type==0?0:FIND_MEMBER_REPORT(name,type);
    candidate=member==0?0:MEMBER_W(member,MEMB_VALUE);
    result=MAKE_BINARY_NODE(TOK_LPAREN,0,arguments);
    EXPR_LOCATION(result)=EXPR_LOCATION(original);
    symbol=SELECT_OVERLOAD(result,LOOKUP_NAME(name),candidate,operation);
    if(!symbol) {
        if(assignment)
            FREE_EXPR_NODE(EXPR_W(EXPR_W(arguments,EXPR_LEFT),EXPR_RIGHT));
        while(arguments) {
            previous=arguments;
            arguments=EXPR_W(arguments,EXPR_LEFT);
            FREE_EXPR_NODE(previous);
        }
        FREE_EXPR_NODE(result);
        return 0;
    }
    EXPR_W(result,EXPR_LEFT)=RESOLVE_SYMBOL_REFERENCE(MAKE_SYMBOL_NODE(symbol),0);
    EXPR_LOCATION(EXPR_W(result,EXPR_LEFT))=EXPR_LOCATION(original);
    if(SYM_B(symbol,SYM_FLAGS)&SYF_MEMBER)
        CHECK_CONST_THIS(symbol,EXPR_W(arguments,EXPR_RIGHT));
    result=ADJUST_THIS_ARGUMENT(result,type);
    FREE_EXPR_NODE(original);
    *output=CHECK_CALL_ARGUMENTS(result,0);
    return 1;
}
/* ---- LOWER_MEMBER_POINTER_CALL (ovr071:09E2) ---- */
/* LOWER_MEMBER_POINTER_CALL: (object.*pmf)(args). *left is the member pointer value,
   *right the object, *sequence collects side effects to run first. The member pointer
   is kept in a temporary; with p = (char *)&object + pmf.delta the function is
   pmf.vindex ? (*(vtable **)(p + pmf.offset))[pmf.vindex - 1] : pmf.func
   (near or far parts by the function's model), and the object becomes *(class *)p.
   1.01: no huge classes, so no `wide` (far vtable) case: the table pointer is always
   near and the entry pointer has the plain pointer mode 0. */
static void near pascal LOWER_MEMBER_POINTER_CALL(unsigned int far *left,unsigned int far *right,unsigned int far *sequence)
{
    unsigned int original_type;
    unsigned int saved;
    unsigned int left_pointer;
    unsigned int right_pointer;
    unsigned int offset;
    unsigned int dispatch;
    unsigned char far_model;
    register unsigned int work;
    register unsigned int address;
    original_type=EXPR_W(*left,EXPR_TYPE);
    far_model=(TYPE_B(TYPE_W(original_type,TYPE_TARGET),TYPE_FUNC_FLAGS)&FF_FAR)!=0;
    EXPR_W(*left,EXPR_TYPE)=MEMBER_PTR_CLASS_TYPE;
    EXPR_B(*left,EXPR_NODE_FLAGS)|=ENF_ANALYZED;
    SAVE_EXPR_IN_TEMP(left,&saved);
    *sequence=ANALYZE_EXPRESSION(JOIN_COMMA_EXPR(*sequence,saved),0,0);
    left_pointer=MAKE_CAST_NODE(CHAR_POINTER_TYPE,MAKE_UNARY_NODE(TOK_OP_ADDRESS,*right));
    work=MAKE_BINARY_NODE(TOK_DOT,COPY_EXPR_TREE(*left),MAKE_FIELD_REF_NODE(MEMBER_PTR_DELTA_MEMBER));
    left_pointer=MAKE_BINARY_NODE(TOK_PLUS,left_pointer,work);
    offset=MAKE_BINARY_NODE(TOK_DOT,COPY_EXPR_TREE(*left),MAKE_FIELD_REF_NODE(MEMBER_PTR_VINDEX_MEMBER));
    work=MAKE_BINARY_NODE(TOK_DOT,COPY_EXPR_TREE(*left),MAKE_FIELD_REF_NODE(MEMBER_PTR_OFFSET_MEMBER));
    right_pointer=MAKE_BINARY_NODE(TOK_PLUS,COPY_EXPR_TREE(left_pointer),work);
    right_pointer=MAKE_CAST_NODE(MAKE_POINTER_TYPE(TYPE_LOCAL,0,0),right_pointer);
    address=MAKE_UNARY_NODE(TOK_STAR,right_pointer);
    work=MAKE_BINARY_NODE(TOK_MINUS,COPY_EXPR_TREE(offset),MAKE_INT_CONSTANT(INT_TYPE,1L));
    address=MAKE_BINARY_NODE(TOK_PLUS,address,work);
    address=MAKE_CAST_NODE(MAKE_POINTER_TYPE(far_model?INT_FAR_FUNC_PTR_TYPE:INT_NEAR_FUNC_PTR_TYPE,0,0),address);
    address=MAKE_UNARY_NODE(TOK_STAR,address);
    dispatch=MAKE_BINARY_NODE(TOK_DOT,*left,MAKE_FIELD_REF_NODE(far_model?MEMBER_PTR_FAR_FUNC_MEMBER:MEMBER_PTR_NEAR_FUNC_MEMBER));
    *left=MAKE_CAST_NODE(MAKE_POINTER_TYPE(TYPE_W(original_type,TYPE_TARGET),0,0),
        MAKE_CONDITIONAL_NODE(TOK_QUESTION,offset,address,dispatch));
    *left=ANALYZE_EXPRESSION(*left,0,0);
    work=MAKE_CAST_NODE(MAKE_POINTER_TYPE(EXPR_W(*right,EXPR_TYPE),0,0),left_pointer);
    work=MAKE_UNARY_NODE(TOK_STAR,work);
    *right=ANALYZE_EXPRESSION(work,0,0);
}
/* ---- REWRITE_MEMBER_CALL (ovr071:0C5A) ---- */
/* REWRITE_MEMBER_CALL: the callee of call node expression is object.f or
   object.*pmf. Makes f the callee and puts the object in front of the argument list
   (flag 0x40). When the object is a variable of exactly the function's class, the
   callee is marked qualified (EXPR_SCOPE_CLASS), so the call is not made virtual. An
   explicit destructor call with no arguments gets the flags argument 2. *type gets
   the object's type, *sequence any side effects to evaluate first. */
static void near pascal REWRITE_MEMBER_CALL(register unsigned int expression,unsigned int far *sequence,unsigned int far *type)
{
    unsigned int callee;
    unsigned int target;
    unsigned char special;
    *sequence=0;
    callee=ANALYZE_EXPRESSION(EXPR_W(EXPR_W(expression,EXPR_LEFT),EXPR_LEFT),0,0);
    special=EXPR_W(EXPR_W(expression,EXPR_LEFT),EXPR_OP)==EOP_DOT_STAR;
    target=EXPR_W(EXPR_W(expression,EXPR_LEFT),EXPR_RIGHT);
    if(!special && EXPR_W(target,EXPR_OP)==EOP_SYMBOL) {
        if(EXPR_W(callee,EXPR_OP)==EOP_SYMBOL && !EXPR_W(target,EXPR_SCOPE_CLASS) &&
           SYM_W(EXPR_W(callee,EXPR_LEFT),SYM_TYPE)==SYM_W(SYM_W(EXPR_W(target,EXPR_LEFT),SYM_OWNER_CLASS),SYM_TYPE))
            EXPR_W(target,EXPR_SCOPE_CLASS)=SYM_W(EXPR_W(callee,EXPR_LEFT),SYM_TYPE);
        if(SYM_W(EXPR_W(target,EXPR_LEFT),SYM_FUNC_KIND)==FK_CTOR || SYM_W(EXPR_W(target,EXPR_LEFT),SYM_FUNC_KIND)==FK_DTOR)
            EXPR_W(callee,EXPR_TYPE)=TYPE_W(EXPR_W(callee,EXPR_TYPE),TYPE_TAG_BODY); /* 1.01: as in CHECK_CONST_THIS */
    }
    *type=EXPR_W(callee,EXPR_TYPE);
    FREE_EXPR_NODE(EXPR_W(expression,EXPR_LEFT));
    if(special)
        LOWER_MEMBER_POINTER_CALL(&target,&callee,sequence);
    else if(SYM_W(EXPR_W(target,EXPR_LEFT),SYM_FUNC_KIND)==FK_DTOR && !EXPR_W(expression,EXPR_RIGHT))
        EXPR_W(expression,EXPR_RIGHT)=MAKE_LIST_NODE(MAKE_INT_CONSTANT(INT_TYPE,2L),0);
    EXPR_W(expression,EXPR_LEFT)=ANALYZE_EXPRESSION(target,0,0);
    EXPR_W(expression,EXPR_RIGHT)=MAKE_LIST_NODE(callee,EXPR_W(expression,EXPR_RIGHT));
    EXPR_B(EXPR_W(expression,EXPR_RIGHT),EXPR_NODE_FLAGS)|=ENF_OBJECT_ARG;
}
/* ---- FIND_CALL_OPERATOR (ovr071:0E23) ---- */
/* FIND_CALL_OPERATOR: object(args) on a class object: if the class has operator()
   (named TOKEN_NAMES[TOK_LPAREN]), the callee becomes object.operator(). */
static unsigned int near pascal FIND_CALL_OPERATOR(register unsigned int expression)
{
    register unsigned int member;
    member=FIND_MEMBER_REPORT(TOKEN_NAMES[TOK_LPAREN],EXPR_W(expression,EXPR_TYPE));
    if(member) {
        expression=ANALYZE_EXPRESSION(MAKE_BINARY_NODE(TOK_DOT,expression,MAKE_FIELD_REF_NODE(member)),0,0);
        EXPR_LOCATION(expression)=EXPR_LOCATION(EXPR_W(expression,EXPR_LEFT));
    }
    return expression;
}
/* ---- PREPARE_CALL (ovr071:0E89) ---- */
/* PREPARE_CALL: first step of analyzing call node expression (see the overview).
   Reports calls of main (MSG_CANNOT_CALL_MAIN_FROM) and of a member function without
   an object (MSG_USE_CALL). *sequence gets side effects that must run before the call
   (from member pointer calls), or 0. Returns the call node. */
unsigned int far pascal PREPARE_CALL(register unsigned int expression,unsigned int far *sequence)
{
    unsigned int type;
    register unsigned int callee; /* 1.01: in SI */
    *sequence=0;
    type=0;
    EXPR_W(expression,EXPR_LEFT)=DEREF_REFERENCE_EXPR(EXPR_W(expression,EXPR_LEFT));
    if(EXPR_FLAGS[TYPE_W(EXPR_W(EXPR_W(expression,EXPR_LEFT),EXPR_TYPE),TYPE_KIND)]&KF_STRUCT)
        EXPR_W(expression,EXPR_LEFT)=FIND_CALL_OPERATOR(EXPR_W(expression,EXPR_LEFT));
    callee=EXPR_W(expression,EXPR_LEFT);
    if(EXPR_W(callee,EXPR_OP)==EOP_SYMBOL && SYM_W(EXPR_W(callee,EXPR_LEFT),SYM_NAME)==MAIN_SYMBOL)
        REPORT_CURRENT_TOKEN(MSG_CANNOT_CALL_MAIN_FROM);
    if((EXPR_W(callee,EXPR_OP)==EOP_DOT || EXPR_W(callee,EXPR_OP)==EOP_DOT_STAR) &&
       (TYPE_W(EXPR_W(EXPR_W(callee,EXPR_RIGHT),EXPR_TYPE),TYPE_KIND)==TK_FUNCTION ||
        ((EXPR_FLAGS[TYPE_W(EXPR_W(EXPR_W(callee,EXPR_RIGHT),EXPR_TYPE),TYPE_KIND)]&KF_PTR_OR_SEG) &&
         TYPE_W(TYPE_W(EXPR_W(EXPR_W(callee,EXPR_RIGHT),EXPR_TYPE),TYPE_TARGET),TYPE_KIND)==TK_FUNCTION)) && EXPR_W(EXPR_W(callee,EXPR_RIGHT),EXPR_OP)!=EOP_MEMBER)
        REWRITE_MEMBER_CALL(expression,sequence,&type);
    else if(TYPE_W(EXPR_W(callee,EXPR_TYPE),TYPE_KIND)==TK_FUNCTION && TYPE_W(EXPR_W(callee,EXPR_TYPE),TYPE_MEMBER_CLASS))
        return REPORT_EXPR_ERROR(MSG_USE_CALL,(EXPR_W(callee,EXPR_OP)==EOP_SYMBOL?
            FORMAT_CALL_SIGNATURE(expression,TYPE_W(EXPR_W(callee,EXPR_TYPE),TYPE_MEMBER_CLASS)):(char far *)STR_A_MEMBER_FUNCTION),0L,expression);
    expression=RESOLVE_OVERLOADED_CALL(expression,type);
    expression=ADJUST_THIS_ARGUMENT(expression,type);
    return expression;
}
/* ---- CONVERT_ARGUMENT (ovr071:0FFC) ---- */
/* CONVERT_ARGUMENT: converts argument expression for parameter formal of function
   symbol (position counts from 1, for messages). Cases:
   - pointer-to-function parameter and a function name or address: used as is;
   - class with constructors by value: the object is passed by address; a named
     object (or an lvalue for a const parameter) is passed itself, anything else is
     copied into a local temporary whose destructor is registered on the scope;
   - reference parameter: bound to the object when the types fit, else a temporary of
     the referred type is initialized and bound ("Temporary used for parameter ..."
     when the reference is not to const); a type that cannot be converted is an
     argument mismatch;
   - anything else: an ordinary conversion, with a warning when an enum parameter
     gets another type (MSG_ASSIGNING). */
unsigned int far pascal CONVERT_ARGUMENT(unsigned int expression,unsigned int formal,unsigned int symbol,int position)
{
    unsigned int pointer_type;
    unsigned int temporary;
    unsigned char constant;
    struct C21Location saved;
    register unsigned int type;
    type=FORMAL_W(formal,FORMAL_TYPE);
    saved=EXPR_LOCATION(expression);
    if((EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG) && TYPE_W(TYPE_W(type,TYPE_TARGET),TYPE_KIND)==TK_FUNCTION &&
       (EXPR_W(expression,EXPR_OP)==EOP_SYMBOL || EXPR_W(expression,EXPR_OP)==EOP_ADDR)) {
        EXPR_B(expression,EXPR_NODE_FLAGS)&=0xFE;
        goto converted;
    }
    if((EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT) && (TYPE_B(type,TYPE_ATTRS)&TA_CTOR)) {
        expression=CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(expression,type,0));
        EXPR_LOCATION(expression)=saved;
        if(TYPE_B(type,TYPE_ATTRS)&TA_CONST)
            expression=REWRITE_FOR_REFERENCE_BIND(expression);
        /* 1.01: no TYPES_COMPATIBLE test of the object's type */
        if(IS_NAMED_OBJECT_EXPR(expression) || (IS_LVALUE(expression) && (TYPE_B(type,TYPE_ATTRS)&TA_CONST)))
            expression=MAKE_ADDRESS_OF(expression);
        else {
            temporary=CREATE_LOCAL_TEMP(type);
            SCOPE_W(CURRENT_SCOPE,SCOPE_TEMPS)=REGISTER_TEMP_DESTRUCTOR(MAKE_SYMBOL_NODE(temporary),type,SCOPE_W(CURRENT_SCOPE,SCOPE_TEMPS));
            expression=MAKE_BINARY_NODE(TOK_OP_INIT,MAKE_SYMBOL_NODE(temporary),expression);
            EXPR_LOCATION(expression)=EXPR_LOCATION(EXPR_W(expression,EXPR_RIGHT));
            expression=ANALYZE_EXPRESSION(JOIN_COMMA_EXPR(expression,
                MAKE_UNARY_NODE(TOK_OP_ADDRESS,MAKE_SYMBOL_NODE(temporary))),type,0);
        }
        type=MAKE_POINTER_TYPE(type,0,0);
        goto converted;
    }
    if((EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG) && (TYPE_B(type,TYPE_ATTRS)&TA_REFERENCE)) {
        /* 1.01: CONVERT_TO_RVALUE where 2.0 calls DEREF_REFERENCE_EXPR, here and below */
        expression=CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(expression,type,0));
        if(FIND_USER_CONVERSION(type,EXPR_W(expression,EXPR_TYPE),1,0,0))
            expression=CONVERT_EXPR_TO_TYPE(type,expression,0);
        EXPR_LOCATION(expression)=saved;
        expression=REWRITE_FOR_REFERENCE_BIND(expression);
        if(!C7_TYPE_COMPAT(type,EXPR_W(expression,EXPR_TYPE),0)) {
            expression=CONVERT_TO_RVALUE(expression);
            constant=IS_LVALUE(expression);
            pointer_type=MAKE_POINTER_TYPE(EXPR_W(expression,EXPR_TYPE),0,1);
            if((constant || IS_NAMED_OBJECT_EXPR(expression)) && !IS_BIT_FIELD_NODE(expression) &&
               C7_TYPE_COMPAT(type,pointer_type,0)) {
                expression=MAKE_ADDRESS_OF(expression);
                EXPR_W(expression,EXPR_TYPE)=pointer_type;
                goto converted;
            }
            /* 1.01: the warning is the argument's own, "Temporary used for parameter ..."
               (through REPORT_ARGUMENT_MISMATCH), and the qualifiers stay */
            if(constant && !IS_LINK_TIME_CONSTANT(expression) && !(TYPE_B(TYPE_W(type,TYPE_TARGET),TYPE_ATTRS)&TA_CONST))
                REPORT_ARGUMENT_MISMATCH(expression,formal,symbol,position,MSG_TEMPORARY_PARAMETER);
            /* 1.01: no test of two array types */
            if(CANNOT_CONVERT_TYPES(TYPE_W(type,TYPE_TARGET),EXPR_W(expression,EXPR_TYPE))) {
                REPORT_ARGUMENT_MISMATCH(expression,formal,symbol,position,MSG_TYPE_MISMATCH_77);
                return REPORT_EXPR_ERROR_PLAIN(0,expression);
            }
            /* 1.01: the object keeps its qualifiers */
            if(IS_BASE_CLASS(TYPE_W(type,TYPE_TARGET),EXPR_W(expression,EXPR_TYPE),1))
                temporary=CREATE_LOCAL_TEMP(EXPR_W(expression,EXPR_TYPE));
            else
                temporary=CREATE_LOCAL_TEMP(TYPE_W(type,TYPE_TARGET));
            SCOPE_W(CURRENT_SCOPE,SCOPE_TEMPS)=REGISTER_TEMP_DESTRUCTOR(MAKE_SYMBOL_NODE(temporary),SYM_W(temporary,SYM_TYPE),SCOPE_W(CURRENT_SCOPE,SCOPE_TEMPS));
            expression=MAKE_BINARY_NODE(TOK_OP_INIT,MAKE_SYMBOL_NODE(temporary),expression);
            EXPR_LOCATION(expression)=EXPR_LOCATION(EXPR_W(expression,EXPR_RIGHT));
            expression=ANALYZE_EXPRESSION(JOIN_COMMA_EXPR(expression,
                MAKE_UNARY_NODE(TOK_OP_ADDRESS,MAKE_SYMBOL_NODE(temporary))),type,0);
            EXPR_W(expression,EXPR_TYPE)=type;
        }
    }
converted:
    if(!((EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG) && (TYPE_B(type,TYPE_ATTRS)&TA_REFERENCE))) {
        expression=CONVERT_TO_RVALUE(ANALYZE_EXPRESSION(expression,type,0));
        EXPR_LOCATION(expression)=saved;
    }
    if(TYPE_W(EXPR_W(expression,EXPR_TYPE),TYPE_KIND)==TK_VOID)
        return REPORT_EXPR_ERROR_PLAIN(MSG_VALUE_TYPE_VOID_NOT,expression);
    expression=NULL_CONSTANT_TO_POINTER(type,expression);
    if(!((EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT) ||
       (EXPR_FLAGS[TYPE_W(EXPR_W(expression,EXPR_TYPE),TYPE_KIND)]&KF_STRUCT) ||
       C7_TYPE_COMPAT(type,EXPR_W(expression,EXPR_TYPE),0)))
        goto bad_argument;
    /* 1.01: the two types the other way round (TCC.EXE formats the parameter's first) */
    if(TYPE_W(type,TYPE_KIND)==TK_ENUM && !TYPES_COMPATIBLE(type,EXPR_W(expression,EXPR_TYPE),1))
        REPORT_DIAGNOSTIC_AT(MSG_ASSIGNING,(char far *)FORMAT_TYPE(type),FORMAT_TYPE(EXPR_W(expression,EXPR_TYPE)),EXPR_W(expression,EXPR_SRC_LINE),0);
    return CONVERT_EXPR_TO_TYPE(type,NODE_ENUM_TO_INT(expression),0);
bad_argument:
    REPORT_ARGUMENT_MISMATCH(expression,formal,symbol,position,MSG_TYPE_MISMATCH_77);
    return REPORT_EXPR_ERROR_PLAIN(0,expression);
}
/* ---- DEFAULT_ARGUMENT (ovr071:14AD) ---- */
/* DEFAULT_ARGUMENT: a list node holding a fresh copy of formal's default argument,
   or 0 when it has none. */
unsigned int far pascal DEFAULT_ARGUMENT(register unsigned int formal)
{
    if(formal && FORMAL_W(formal,FORMAL_DEFAULT_ARG))
        return MAKE_LIST_NODE(UNPACK_EXPR_TREE(FORMAL_W(formal,FORMAL_DEFAULT_ARG)),0);
    return 0;
}
