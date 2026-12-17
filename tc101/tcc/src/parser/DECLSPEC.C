/* target: ovr069_C16UNIT */
/* opts: -mm -G- -O -Z -p -Y -y -a */
/* Role: parser (C++ mode): declarations: declaration specifiers, pointer/array/function
   declarators, type modifiers, struct/union/class and enum specifiers, tags, cv-qualifiers.
   Entry points: PARSE_POINTER_DECLARATOR, PARSE_FUNCTION_DECLARATOR, PARSE_TYPE_MODIFIERS,
   PARSE_DECLARATOR, NEW_RECORD_TYPE, ADD_CV_QUALIFIERS, PARSE_DECL_SPECIFIERS. Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: declaration specifiers and declarators for the C++ front end (also used for C
   when CPP_MODE, the C++ language flag, is clear).  PARSE_DECL_SPECIFIERS reads the
   specifiers of a declaration (storage class, friend, virtual, inline, type keywords, a
   typedef name, a struct/union/class/enum specifier) and returns the base type;
   PARSE_DECLARATOR then reads one declarator and returns the full type and the declared
   name.  Unlike the C front end (CDECLR.C), declarators are built directly as type records:
   pointer, array and function types are created from the outside in with the innermost slot
   left open, and ATTACH_DECLARATOR_BASE fills it with the base type at the end. Modifiers
   travel in a struct C16Spec of three bytes: first the calling convention (cdecl 1, pascal
   2, interrupt 4), second the distance or segment (_es 1, _cs 2, _ss 3, _ds 4, _seg 7, near
   8, far 9, huge 10), third _loadds 2, _saveregs 0x10, _export 0x80. Type record fields
   (FIELDS.H, 1.01's record): TYPE_KIND (0x0D near pointer, 0x0E _seg pointer, 0x0F far
   pointer, 0x10 huge pointer, 0x11 array, 0x12 function, 0x13 struct or class, 0x14 union,
   0x15 enum), TYPE_ATTRS (1 const, 2 volatile, 0x20 reference or runtime array bound, 0x40
   old-style function or far array, 0x80 distance given explicitly), TYPE_MEMBER_CLASS,
   TYPE_TARGET, TYPE_PARAMS (parameter list or array count), TYPE_CALL_CONV (calling
   convention or member pointer class), TYPE_FUNC_FLAGS, TYPE_PTR_MODE.  A struct's body is
   in its own type record: TAG_CLASS_FLAGS holds the class flags (0x20 declared with
   "class", 8/0x10 far, near class, 0x80 abstract). 1.01: no huge classes, no _export
   classes, no error mark on a class; a new type record is made without looking for an equal
   one, and qualifiers are never stripped. */
#include <dos.h>
#include "DECLSPEC.H"
#include "MSG.H"
#include "TOKEN.H"
#include "POOL.H"
#include "SYMKIND.H"
#include "POOL.H"
#include "FIELDS.H"
/* 1.01: an array's element and a function's result are read as TYPE_TARGET
   like a pointer's (TCC.EXE cross-jumps the three cases of
   ATTACH_DECLARATOR_BASE's walk into one). */
#define ARRAY_ELEMENT(n) TYPE_W(n,TYPE_TARGET)
#define FUNCTION_RESULT(n) TYPE_W(n,TYPE_TARGET)
#define TOKEN (*(struct C16Token near *)&CURRENT_TOKEN_RECORD)
#define CONTEXT (*(struct C16Context near *)&STRUCT_BODY_TYPE)   /* 1.01: 42 bytes (TCC.EXE copies 2Ah) */

/* ---- PARSE_OLD_STYLE_PARAMS (ovr069:0000) ---- */
/* Reads an old-style identifier list "f(a, b, c)" up to ')' and returns
   it as FORMAL records with names only (types come later, in
   PARSE_KR_PARAMETERS).  A repeated name is reported. */
static unsigned int near pascal PARSE_OLD_STYLE_PARAMS(void)
{
    unsigned int tail;
    unsigned int head;
    register unsigned int node;
    register unsigned int next;
    tail=0;
    head=0;
    while(CURRENT_TOKEN==TOK_IDENT) {
        next=ALLOC_FORMAL_RECORD();
        FORMAL_W(next,FORMAL_NAME)=CURRENT_TOKEN_VALUE;
        if(!tail)
            head=next;
        else
            FORMAL_W(tail,FORMAL_NEXT)=next;
        tail=next;
        node=head;
        while(FORMAL_W(node,FORMAL_NAME)!=CURRENT_TOKEN_VALUE)
            node=FORMAL_W(node,FORMAL_NEXT);
        if(node!=tail)
            REPORT_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,NAME_TEXT_COPY(FORMAL_W(node,FORMAL_NAME)),0L);
        ADVANCE_TOKEN();
        if(CURRENT_TOKEN!=TOK_RPAREN) {
            if(CURRENT_TOKEN==TOK_COMMA) {
                while(CURRENT_TOKEN==TOK_COMMA) {
                    ADVANCE_TOKEN();
                    if(CURRENT_TOKEN==TOK_RPAREN || CURRENT_TOKEN==TOK_COMMA)
                        REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_EXPECTED);
                }
            } else {
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);
                IN_ERROR_RECOVERY=1;
            }
        }
    }
    if(CURRENT_TOKEN!=TOK_RPAREN) {
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
        IN_ERROR_RECOVERY=1;
        SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
    }
    if(CURRENT_TOKEN==TOK_RPAREN)
        ADVANCE_TOKEN();
    return head;
}
/* ---- IS_VOID_PARAM_LIST (ovr069:00FF) ---- */
/* Nonzero if the current token is void or a typedef name for void (the
   caller then checks that ')' follows, for "f(void)"). */
static unsigned char near pascal IS_VOID_PARAM_LIST(void)
{
    return CURRENT_TOKEN==TOK_VOID ||
        (CURRENT_TOKEN==TOK_IDENT && TYPE_W(TYPE_LOOKUP_FAR(CURRENT_TOKEN_VALUE),TYPE_KIND)==TK_VOID);
}
/* ---- PARSE_PARAM_LIST (ovr069:0131) ---- */
/* Parses a prototype parameter list up to and including ')'.  *head
   receives the FORMAL list (type, name, register flag, and in C++ a
   default argument checked against the type and stored packed), *variadic
   1 if it ends in "...".  The parameters are parsed in a scope of their
   own (PARAM_LIST_DEPTH counts nesting; a struct first declared inside a
   parameter list is reported).  Arrays and functions become pointers.
   1.01: a parameter without a default after one with a default is
   reported (once), and a parameter name with modifiers is a conflict;
   the default argument is analysed as parsed, not as a copy. */
static void near pascal PARSE_PARAM_LIST(unsigned int far *head,unsigned char far *variadic)
{
    unsigned int tail;
    unsigned int kind;
    unsigned int type;
    unsigned int name;
    unsigned int member;
    unsigned int scope;
    struct C16Spec spec;
    unsigned char named;
    unsigned char modifier1;
    unsigned char modifier2;
    unsigned int saved;
    unsigned int context;
    unsigned int defaults;
    register unsigned int parameter;
    register unsigned int result;
    saved=PARAM_SCOPE_MARK;
    context=ALLOC_SCOPE();
    SCOPE_W(context,SCOPE_PARENT)=CURRENT_SCOPE;
    CURRENT_SCOPE=context;
    ++PARAM_LIST_DEPTH;
    *variadic=0;
    *head=0;
    tail=0;
    defaults=0;
    if(IS_VOID_PARAM_LIST()) {
        PEEK_TOKEN();
        if(TOKEN_TYPE==TOK_RPAREN) {
            ADVANCE_TOKEN();
            goto parameters_done;
        }
    }
    while(TOKEN_IS_TYPE_START(&TOKEN) && (PEEK_TOKEN(),TOKEN_TYPE)!=TOK_SCOPE) {
        parameter=ALLOC_FORMAL_RECORD();
        type=INT_TYPE;
        PARSE_DECL_SPECIFIERS(0,&kind,&modifier1,&modifier2,&type,&spec,&named);
        if((kind!=TOK_NONE && kind!=TOK_REGISTER) || modifier1 || modifier2)
            REPORT_CURRENT_TOKEN(MSG_REGISTER_ONLY_STORAGE);
        PARSE_DECLARATOR(type,1,&type,&name,&member,&scope,&spec);
        if(TYPE_W(type,TYPE_KIND)==TK_FUNCTION)
            type=MAKE_POINTER_TYPE(type,0,0);
        else if(TYPE_W(type,TYPE_KIND)==TK_ARRAY)
            type=MAKE_POINTER_TYPE(TYPE_W(type,TYPE_TARGET),(TYPE_B(type,TYPE_ATTRS)&TA_FAR_ARRAY)?TK_HUGE_PTR:0,0);
        if(CPP_MODE && (EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT) &&
            (TYPE_B(type,TAG_CLASS_FLAGS)&TAGF_ABSTRACT))
            REPORT_DIAGNOSTIC(MSG_CANNOT_CREATE_VARIABLE,(char far *)CLASS_NAME_OF_TYPE(type),0L);
        FORMAL_W(parameter,FORMAL_TYPE)=type;
        FORMAL_W(parameter,FORMAL_NAME)=name;
        if(name) {
            if(member)
                REPORT_CURRENT_TOKEN(MSG_NEED_IDENTIFIER);
            if(scope)
                REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_CANNOT_HAVE);
            if(spec.first || spec.second || spec.third)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        }
        if(CPP_MODE && CURRENT_TOKEN==TOK_ASSIGN) {
            ADVANCE_TOKEN();
            if(!defaults)
                defaults++;
            result=ANALYZE_AND_DECAY(PARSE_ASSIGNMENT_EXPR(TOK_RPAREN),type);
            result=NULL_CONSTANT_TO_POINTER(type,result);
            if(CANNOT_CONVERT_TYPES(type,EXPR_W(result,EXPR_TYPE)))
                result=REPORT_EXPR_ERROR(MSG_CANNOT_INITIALIZE,FORMAT_TYPE(type),FORMAT_TYPE(EXPR_W(result,EXPR_TYPE)),result);
            FORMAL_W(parameter,FORMAL_DEFAULT_ARG)=PACK_EXPR_TREE(result);
            FREE_EXPR_TREE(result);
        } else if(defaults==1) {
            REPORT_CURRENT_TOKEN(MSG_DEFAULT_VALUE_MISSING);
            defaults++;
        }
        FORMAL_B(parameter,FORMAL_IS_REGISTER)=kind==TOK_REGISTER;
        FORMAL_W(parameter,FORMAL_NEXT)=0;
        if(!tail)
            *head=parameter;
        else
            FORMAL_W(tail,FORMAL_NEXT)=parameter;
        tail=parameter;
        if(FORMAL_W(parameter,FORMAL_NAME)) {
            parameter=*head;
            while(FORMAL_W(parameter,FORMAL_NAME)!=name)
                parameter=FORMAL_W(parameter,FORMAL_NEXT);
            if(parameter!=tail)
                REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,name);
        }
        if(CURRENT_TOKEN!=TOK_RPAREN && (CURRENT_TOKEN!=TOK_ELLIPSIS || !CPP_MODE)) {
            if(CURRENT_TOKEN==TOK_COMMA) {
                ADVANCE_TOKEN();
                if(CURRENT_TOKEN==TOK_RPAREN)
                    REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
            } else if(TOKEN_IS_TYPE_START(&TOKEN))
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);
            else if(CURRENT_TOKEN!=TOK_ELLIPSIS) {
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
                IN_ERROR_RECOVERY=1;
                SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
            }
        }
    }
    FORMAL_W(tail,FORMAL_NEXT)=0;
parameters_done:
    if(CURRENT_TOKEN==TOK_ELLIPSIS) {
        *variadic=1;
        ADVANCE_TOKEN();
    }
    if(CURRENT_TOKEN!=TOK_RPAREN) {
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
        IN_ERROR_RECOVERY=1;
        SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
    }
    if(CURRENT_TOKEN==TOK_RPAREN)
        ADVANCE_TOKEN();
    --PARAM_LIST_DEPTH;
    CURRENT_SCOPE=SCOPE_W(CURRENT_SCOPE,SCOPE_PARENT);
    PARAM_SCOPE_MARK_AUX=0;
    PARAM_SCOPE_MARK=saved;
}
/* ---- PARSE_POINTER_DECLARATOR (ovr069:04E9) ---- */
/* At '*' or '&': returns a pointer (or, for '&' in C++, reference) type to type.  The
   pointer kind comes from the modifier in spec (near, far, huge, _seg, a segment register)
   or, by default, from the memory model (MODEL_FAR_DATA for data, MODEL_FAR_CODE or the
   function's own distance for code).  A string literal after '*' names a based pointer's
   base (FLUSH_PENDING_POOL).  const and volatile after it qualify the pointer. Pointers to
   references are errors.  1.01: the type is used as it is (2.0 looks for an equal record),
   and the pointer mode has no "not yet attached" bit. */
unsigned int far pascal PARSE_POINTER_DECLARATOR(register unsigned int type,struct C16Spec spec)
{
    unsigned int kind;
    unsigned int model;
    unsigned char special;
    register unsigned int result;
    special=0;
    model=TYPE_W(type,TYPE_KIND)==TK_FUNCTION?PTM_CS:PTM_DS;
    switch(spec.second) {
    case MOD_ES:case MOD_CS:case MOD_SS:case MOD_DS:case 5:case 6:case 11:
        model=spec.second;
        kind=TK_NEAR_PTR;
        break;
    case MOD_FAR:
        special=1;
        model=0;
        kind=TK_FAR_PTR;
        break;
    case MOD_SEG:
        model=0;
        kind=TK_SEG_PTR;
        break;
    case MOD_HUGE:
        special=1;
        model=0;
        kind=TK_HUGE_PTR;
        break;
    case MOD_NEAR:
        special=1;
        kind=TK_NEAR_PTR;
        break;
    case 0:
        if(TYPE_W(type,TYPE_KIND)==TK_FUNCTION) {
            /* 1.01: a block register variable, which TCC.EXE keeps in DX */
            register unsigned int flags;
            flags=TYPE_B(type,TYPE_FUNC_FLAGS);
            kind=(MODEL_FAR_CODE || (flags&FF_FAR))?TK_FAR_PTR:TK_NEAR_PTR;
        } else
            kind=MODEL_FAR_DATA?TK_FAR_PTR:TK_NEAR_PTR;
        break;
    }
    result=CREATE_TYPE(kind);
    if((EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG) && (TYPE_B(type,TYPE_ATTRS)&TA_REFERENCE))
        REPORT_CURRENT_TOKEN(MSG_CANNOT_DEFINE_POINTER);
    if(CURRENT_TOKEN==TOK_AMPERSAND) {
        if(!CPP_MODE)
            REPORT_CURRENT_TOKEN(MSG_ONLY_ALLOWED_C);
        else {
            TYPE_B(result,TYPE_ATTRS)|=TA_REFERENCE;
            if(TYPE_W(type,TYPE_KIND)==TK_VOID)
                REPORT_WARNING(MSG_VOID_NOT_VALID_TYPE);
        }
    }
    if(special)
        TYPE_B(result,TYPE_ATTRS)|=TA_DISTANCE_GIVEN;
    TYPE_W(result,TYPE_TARGET)=type;
    TYPE_W(result,TYPE_PARAMS)=0;
    TYPE_B(result,TYPE_PTR_MODE)=(unsigned char)model;
    TYPE_W(result,TYPE_CALL_CONV)=0;
    ADVANCE_TOKEN();
    if(CURRENT_TOKEN==TOK_STRING) {
        if(kind==TK_NEAR_PTR) {
            TYPE_W(result,TYPE_PARAMS)=FLUSH_PENDING_POOL();
            STRING_TOKEN_PENDING=0;
        }
        ADVANCE_TOKEN();
    }
    if(CURRENT_TOKEN==TOK_CONST || CURRENT_TOKEN==TOK_VOLATILE) {
        while(CURRENT_TOKEN==TOK_CONST || CURRENT_TOKEN==TOK_VOLATILE) {
            if(CURRENT_TOKEN==TOK_CONST) {
                if(TYPE_B(result,TYPE_ATTRS)&TA_CONST)
                    REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
                TYPE_B(result,TYPE_ATTRS)|=TA_CONST;
            } else {
                if(TYPE_B(result,TYPE_ATTRS)&TA_VOLATILE)
                    REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
                TYPE_B(result,TYPE_ATTRS)|=TA_VOLATILE;
            }
            ADVANCE_TOKEN();
        }
    }
    return result;
}
/* ---- PARSE_ARRAY_DECLARATOR (ovr069:06F0) ---- */
/* At '[': returns an array type.  runtime nonzero (in a new expression)
   allows a non-constant bound, kept as an expression with attribute 0x20;
   otherwise the bound must be a positive constant (zero is allowed in C).
   Further [] or () suffixes are parsed first, as they bind to the element.
   huge (spec.second 10) marks the array far (attribute 0x40); class flags
   4 and 8 (constructor, destructor) are copied from the element type. */
static unsigned int near pascal PARSE_ARRAY_DECLARATOR(unsigned char runtime,
    register unsigned int type,struct C16Spec spec)
{
    long count;
    unsigned char expression_bound;
    unsigned int expression;
    register unsigned int result;   /* 1.01: register (SI; TYPE in DI) */
    if((EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG) && (TYPE_B(type,TYPE_ATTRS)&TA_REFERENCE))
        REPORT_CURRENT_TOKEN(MSG_ARRAY_REFERENCES_NOT);
    ADVANCE_TOKEN();
    expression_bound=0;
    if(CURRENT_TOKEN==TOK_RBRACKET)
        count=0L;
    else if(runtime) {
        expression=PARSE_ASSIGNMENT_EXPR(TOK_RBRACKET);
        expression_bound=1;
    } else {
        PARSE_CONSTANT_EXPR_VALUE(4,&count);
        if(count<0L || (count==0L && CPP_MODE)) {
            REPORT_CURRENT_TOKEN(MSG_ARRAY_MUST_HAVE_LEAST);
            count=1L;
        }
    }
    if(CURRENT_TOKEN==TOK_RBRACKET)
        ADVANCE_TOKEN();
    else
        REPORT_DIAGNOSTIC(MSG_MISSING,STR_ARRAY_BOUNDS,0L);
    if(CURRENT_TOKEN==TOK_LBRACKET)
        type=PARSE_ARRAY_DECLARATOR(0,type,spec);
    else if(CURRENT_TOKEN==TOK_LPAREN && !runtime)
        type=PARSE_FUNCTION_DECLARATOR(type,spec);
    result=CREATE_TYPE(TK_ARRAY);
    TYPE_W(result,TYPE_TARGET)=type;
    if(expression_bound) {
        TYPE_B(result,TYPE_ATTRS)|=TA_DIM_EXPR;
        TYPE_W(result,TYPE_DIM_EXPR)=expression;
        TYPE_W(result,TYPE_PARAMS)=0;        /* 1.01: the two words in this order */
        TYPE_W(result,TYPE_CALL_CONV)=0;
    } else
        TYPE_L(result,TYPE_PARAMS)=count;
    if(spec.second==MOD_HUGE)
        TYPE_B(result,TYPE_ATTRS)|=TA_FAR_ARRAY;
    if(TYPE_B(type,TYPE_ATTRS)&TA_CTOR)
        TYPE_B(result,TYPE_ATTRS)|=TA_CTOR;
    if(TYPE_B(type,TYPE_ATTRS)&TA_DTOR)
        TYPE_B(result,TYPE_ATTRS)|=TA_DTOR;
    return result;
}
/* ---- PARSE_FUNCTION_DECLARATOR (ovr069:0871) ---- */
/* At '(': returns a function type with its parameter list.  "()" is an
   unprototyped function in C (flag 8) but an empty list in C++; an
   identifier list is old style (attribute 0x40, a warning in C++).  The
   function's distance comes from spec or the memory model (flags 0x40
   near, 1 far, 3 huge; interrupt functions are far), its calling
   convention from spec or DEFAULT_CALL_CONVENTION.  In C++ trailing const
   or volatile qualify a member function.  1.01: no modifier 11. */
unsigned int far pascal PARSE_FUNCTION_DECLARATOR(register unsigned int type,struct C16Spec spec)
{
    unsigned int parameters;
    unsigned char variadic;
    unsigned char unspecified;
    unsigned char old_style;
    unsigned int flags;
    register unsigned int result;
    ADVANCE_TOKEN();
    parameters=0;
    variadic=0;
    unspecified=0;
    old_style=0;
    if(CPP_MODE && CURRENT_TOKEN==TOK_ELLIPSIS) {
        PEEK_TOKEN();
        if(TOKEN_TYPE==TOK_RPAREN) {
            ADVANCE_TOKEN();
            ADVANCE_TOKEN();
            variadic=1;
            goto parameters_done;
        }
    }
    if(!CPP_MODE && CURRENT_TOKEN==TOK_RPAREN) {
        unspecified=1;
        ADVANCE_TOKEN();
    } else if(CURRENT_TOKEN==TOK_IDENT && !TYPE_LOOKUP_FAR(CURRENT_TOKEN_VALUE)) {
        if(CPP_MODE)
            REPORT_CURRENT_TOKEN(MSG_STYLE_FUNCTION);
        parameters=PARSE_OLD_STYLE_PARAMS();
        old_style=1;
    } else
        PARSE_PARAM_LIST(&parameters,&variadic);
parameters_done:
    if(CURRENT_TOKEN==TOK_LBRACKET)
        type=PARSE_ARRAY_DECLARATOR(0,type,spec);
    else if(CURRENT_TOKEN==TOK_LPAREN)
        type=PARSE_FUNCTION_DECLARATOR(type,spec);
    result=CREATE_TYPE(TK_FUNCTION);
    TYPE_W(result,TYPE_TARGET)=type;
    TYPE_W(result,TYPE_PARAMS)=parameters;
    flags=spec.third;
    switch(spec.second) {
    case 0:
        if(OPTION_MEMORY_MODEL==MM_HUGE)
            flags|=FF_FAR_LOADS_DS;
        else
            flags|=MODEL_FAR_CODE?1:0x40;
        break;
    case MOD_NEAR:
        flags|=FF_NEAR;
        TYPE_B(result,TYPE_ATTRS)|=TA_DISTANCE_GIVEN;
        break;
    case MOD_FAR:
        flags|=FF_FAR;
        TYPE_B(result,TYPE_ATTRS)|=TA_DISTANCE_GIVEN;
        break;
    case MOD_HUGE:
        flags|=FF_FAR_LOADS_DS;
        TYPE_B(result,TYPE_ATTRS)|=TA_DISTANCE_GIVEN;
        break;
    }
    TYPE_B(result,TYPE_CALL_CONV)=spec.first?spec.first:DEFAULT_CALL_CONVENTION;
    if(spec.first==CC_INTERRUPT) {
        flags&=0xFFBF;
        flags|=FF_FAR_LOADS_DS;
    }
    if(unspecified)
        flags|=FF_NO_PROTOTYPE;
    if(old_style)
        TYPE_B(result,TYPE_ATTRS)|=TA_OLD_STYLE;
    if(variadic)
        flags|=FF_ELLIPSIS;
    if(CPP_MODE) {
        while(CURRENT_TOKEN==TOK_CONST || CURRENT_TOKEN==TOK_VOLATILE) {
            TYPE_B(result,TYPE_ATTRS)|=CURRENT_TOKEN==TOK_CONST?1:2;
            ADVANCE_TOKEN();
        }
    }
    TYPE_B(result,TYPE_FUNC_FLAGS)=flags;
    return result;
}
/* ---- ATTACH_DECLARATOR_BASE (ovr069:0A6C) ---- */
/* Walks to the innermost type of the declarator chain and makes base its
   target, then applies the rules that depend on the base: pointers to
   members (base with a member class) become near pointers with mode 0x0B,
   a pointer's explicit distance is moved onto a function base and the
   pointer kind adjusted to the function's distance, an array's size above
   64K makes it a far array, and so on.  Returns the outermost type (base
   itself when declarator is 0). */
static unsigned int near pascal ATTACH_DECLARATOR_BASE(register unsigned int declarator,
    register unsigned int base)
{
    unsigned int next;
    unsigned int result;
    if(!declarator)
        return base;
    result=declarator;
    do {
        switch(TYPE_W(declarator,TYPE_KIND)) {
        case TK_NEAR_PTR:case TK_SEG_PTR:case TK_FAR_PTR:case TK_HUGE_PTR:
            next=TYPE_W(declarator,TYPE_TARGET);
            break;
        case TK_ARRAY:
            next=ARRAY_ELEMENT(declarator);
            break;
        case TK_FUNCTION:
            next=FUNCTION_RESULT(declarator);
            break;
        default:
            next=0;
            break;
        }
        if(next)
            declarator=next;
    } while(next);
    switch(TYPE_W(declarator,TYPE_KIND)) {
    case TK_SEG_PTR:
        TYPE_W(declarator,TYPE_TARGET)=base;
        if((CPP_MODE && TYPE_W(base,TYPE_MEMBER_CLASS)) || TYPE_W(base,TYPE_KIND)==TK_FUNCTION)
            REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        break;
    case TK_NEAR_PTR:
        TYPE_W(declarator,TYPE_TARGET)=base;
        if((EXPR_FLAGS[TYPE_W(base,TYPE_KIND)]&KF_PTR_OR_SEG) && (TYPE_B(base,TYPE_ATTRS)&TA_REFERENCE))
            REPORT_CURRENT_TOKEN(MSG_CANNOT_DEFINE_POINTER);
        if(CPP_MODE && TYPE_W(declarator,TYPE_CALL_CONV)) {
            if(!TYPE_W(base,TYPE_MEMBER_CLASS)) {
                base=COPY_TYPE_RECORD(base);
                TYPE_W(declarator,TYPE_TARGET)=base;
                TYPE_W(base,TYPE_MEMBER_CLASS)=TYPE_W(declarator,TYPE_CALL_CONV);
                if(TYPE_W(base,TYPE_KIND)==TK_FUNCTION)
                    ADD_THIS_PARAMETER(TYPE_W(declarator,TYPE_CALL_CONV),base);
            } else
                REPORT_CURRENT_TOKEN(MSG_MULTIPLE_SCOPE);
        }
        if(CPP_MODE && TYPE_W(base,TYPE_MEMBER_CLASS))
            TYPE_B(declarator,TYPE_PTR_MODE)=PTM_MEMBER;
        else if(TYPE_W(base,TYPE_KIND)==TK_FUNCTION) {
            TYPE_B(declarator,TYPE_PTR_MODE)=PTM_CS;
            if(TYPE_B(declarator,TYPE_ATTRS)&TA_DISTANCE_GIVEN) {
                if(!((unsigned int)TYPE_B(base,TYPE_ATTRS)&TA_DISTANCE_GIVEN)) {
                    TYPE_B(base,TYPE_FUNC_FLAGS)&=0xFE;
                    TYPE_B(base,TYPE_FUNC_FLAGS)|=FF_NEAR;
                }
            } else if(TYPE_B(base,TYPE_FUNC_FLAGS)&FF_FAR)
                TYPE_W(declarator,TYPE_KIND)=TK_FAR_PTR;
        }
        break;
    case TK_FAR_PTR:case TK_HUGE_PTR:
        TYPE_W(declarator,TYPE_TARGET)=base;
        if((EXPR_FLAGS[TYPE_W(base,TYPE_KIND)]&KF_PTR_OR_SEG) && (TYPE_B(base,TYPE_ATTRS)&TA_REFERENCE))
            REPORT_CURRENT_TOKEN(MSG_CANNOT_DEFINE_POINTER);
        if(CPP_MODE && TYPE_W(base,TYPE_MEMBER_CLASS)) {
            if(TYPE_B(declarator,TYPE_ATTRS)&TA_DISTANCE_GIVEN)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            TYPE_B(declarator,TYPE_PTR_MODE)=PTM_MEMBER;
            TYPE_W(declarator,TYPE_KIND)=TK_NEAR_PTR;
        } else if(TYPE_W(base,TYPE_KIND)==TK_FUNCTION) {
            if(TYPE_B(declarator,TYPE_ATTRS)&TA_DISTANCE_GIVEN) {
                if(!((unsigned int)TYPE_B(base,TYPE_ATTRS)&TA_DISTANCE_GIVEN)) {
                    TYPE_B(base,TYPE_FUNC_FLAGS)&=0xBF;
                    TYPE_B(base,TYPE_FUNC_FLAGS)|=FF_FAR;
                }
            } else if(TYPE_B(base,TYPE_FUNC_FLAGS)&FF_NEAR) {
                TYPE_W(declarator,TYPE_KIND)=TK_NEAR_PTR;
                TYPE_B(declarator,TYPE_PTR_MODE)=PTM_CS;
            }
        }
        break;
    case TK_ARRAY:
        TYPE_W(declarator,TYPE_TARGET)=base;
        if((EXPR_FLAGS[TYPE_W(base,TYPE_KIND)]&KF_PTR_OR_SEG) && (TYPE_B(base,TYPE_ATTRS)&TA_REFERENCE))
            REPORT_CURRENT_TOKEN(MSG_ARRAY_REFERENCES_NOT);
        TYPE_B(declarator,TYPE_ATTRS)|=TYPE_B(base,TYPE_ATTRS)&0x0C;
        if(TYPE_SIZE(declarator)>0xFFFFL)
            TYPE_B(declarator,TYPE_ATTRS)|=TA_FAR_ARRAY;
        break;
    case TK_FUNCTION:
        TYPE_W(declarator,TYPE_TARGET)=base;
        break;
    }
    return result;
}
/* ---- PARSE_TYPE_MODIFIERS (ovr069:0D1A) ---- */
/* Reads a run of modifier keywords into a copy of value and returns it
   (by value, through a hidden pointer).  Two calling conventions, two
   distances, a repeated flag, or interrupt with near are conflicting
   modifiers. */
struct C16Spec far pascal PARSE_TYPE_MODIFIERS(struct C16Spec value)
{
    struct C16Spec result;
    unsigned int model;
    unsigned int storage;
    unsigned int flags;
    result=value;
    for(;;) {
        flags=storage=model=0;
        switch(CURRENT_TOKEN) {
        case TOK_CDECL:storage=CC_CDECL;break;
        case TOK_PASCAL:storage=CC_PASCAL;break;
        case TOK_INTERRUPT:storage=CC_INTERRUPT;break;
        case TOK_LOADDS:flags=FF_LOADS_DS;break;
        case TOK_EXPORT:flags=FF_EXPORT;break;
        case TOK_SAVEREGS:flags=FF_SAVES_REGS;break;
        case TOK_CS:model=MOD_CS;break;
        case TOK_DS:model=MOD_DS;break;
        case TOK_ES:model=MOD_ES;break;
        case TOK_SS:model=MOD_SS;break;
        case TOK_SEG:model=MOD_SEG;break;
        case TOK_NEAR:model=MOD_NEAR;break;
        case TOK_FAR:model=MOD_FAR;break;
        case TOK_HUGE:model=MOD_HUGE;break;
        default:
            if(result.first && result.second<=MOD_SS && result.second>=MOD_CS)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            return result;
        }
        if((int)result.third&flags)
            REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        result.third|=flags;
        if(storage) {
            if(result.first)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            if(storage==CC_INTERRUPT && result.second==MOD_NEAR)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            result.first=storage;
        }
        if(model) {
            if(result.second)
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
            result.second=model;
        }
        ADVANCE_TOKEN();
    }
}
/* ---- PARSE_DECLARATOR (ovr069:0E66) ---- */
/* Parses one declarator applied to the base type initial.  Outputs: *type the declared
   type, *name the declared name (0 if none), *scope and *owner the qualifying class or
   scope when the name is qualified (C++), *spec the modifiers in force.  mode says where
   the declarator is: 0 an ordinary declaration, 1 a parameter, 2 probably a member, 3 a
   type name, 4 and 5 the type in a new expression (runtime array bounds; in mode 4 no
   function suffix), 6 only the leading pointer part (C++). In C++ the pointer part,
   including qualified names and member pointers, is handled by TYPE_PATH, and operator or
   destructor names by TYPE_OPERATOR.  "T x(...)" with T a class may be an object with
   constructor arguments rather than a function: PARSE_STATE_CHECK decides and the
   parentheses are then left for the initializer (retain). Arrays larger than 64K (16M for
   far arrays) are errors. 1.01: seven parameters and one modifier set less (no scratch, no
   suffix): the modifiers after TYPE_PATH are read and the pointer loop runs in both
   languages, a nested declarator's modifiers conflict with any already given, and no equal
   type record is looked for. */
void far pascal PARSE_DECLARATOR(unsigned int initial,register unsigned int mode,
    unsigned int far *type,unsigned int far *name,unsigned int far *scope,
    unsigned int far *owner,struct C16Spec far *spec)
{
    unsigned int declarator;
    unsigned int built;
    unsigned char retain;
    struct C16Spec current;
    struct C16Spec nested;
    register unsigned int base;
    base=initial;
    *scope=0;
    declarator=0;
    *owner=0;
    *name=0;
    current=*spec;
    if(CPP_MODE)
        base=TYPE_PATH(base,mode,owner,&current);
    if(mode==6) {
        *type=base;
        *spec=current;
        return;
    }
    current=PARSE_TYPE_MODIFIERS(current);
    while(CURRENT_TOKEN==TOK_STAR || CURRENT_TOKEN==TOK_AMPERSAND) {
        base=PARSE_POINTER_DECLARATOR(base,current);
        current=PARSE_TYPE_MODIFIERS(EXPR_TEMP2);
    }
    nested=current;
    if(CURRENT_TOKEN==TOK_IDENT && (!mode || mode==2 || mode==1)) {
        *name=CURRENT_TOKEN_VALUE;
        *scope=0;
        ADVANCE_TOKEN();
    } else if(CPP_MODE && (CURRENT_TOKEN==TOK_OPERATOR || CURRENT_TOKEN==TOK_TILDE))
        base=TYPE_OPERATOR(base,*owner,name,scope);
    else if(CURRENT_TOKEN==TOK_LPAREN && mode!=4) {
        PEEK_TOKEN();
        if(TYPE_FLAGS[TOKEN_TYPE]&0x10) {
            ADVANCE_TOKEN();
            PARSE_DECLARATOR(0,mode,&declarator,name,scope,owner,&nested);
            if(!declarator) {
                if(nested.second) {
                    if(current.second)
                        REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
                    else
                        current.second=nested.second;
                }
                if(nested.first) {
                    if(current.first)
                        REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
                    else
                        current.first=nested.first;
                }
                if(nested.third) {
                    if(current.third)
                        REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
                    else
                        current.third=nested.third;
                }
            }
            if(CURRENT_TOKEN==TOK_RPAREN)
                ADVANCE_TOKEN();
            else {
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_233);
                IN_ERROR_RECOVERY=1;
                SKIP_TO_SYNC_TOKEN(TOK_RPAREN);
            }
        }
    }
    if(CURRENT_TOKEN==TOK_LBRACKET) {
        built=PARSE_ARRAY_DECLARATOR(mode==4 || mode==5,base,current);
        if(current.second==MOD_HUGE)
            nested.second=0;
    } else if(CURRENT_TOKEN==TOK_LPAREN) {
        retain=0;
        if(CPP_MODE) {
            retain=mode==4;
            if(!mode && (EXPR_FLAGS[TYPE_W(initial,TYPE_KIND)]&KF_STRUCT))
                retain=*name!=0 && *scope==0 && !PARSE_STATE_CHECK();
            built=retain?base:PARSE_FUNCTION_DECLARATOR(base,current);
        } else
            built=PARSE_FUNCTION_DECLARATOR(base,current);
    } else
        built=base;
    *type=ATTACH_DECLARATOR_BASE(declarator,built);
    *spec=nested;   /* 1.01: the nested set, its distance cleared for a huge array */
    if(TYPE_W(*type,TYPE_KIND)==TK_ARRAY && *type!=initial) {
        if(TYPE_B(*type,TYPE_ATTRS)&TA_FAR_ARRAY) {
            if(TYPE_SIZE(*type)>0xFFFFFFL)
                REPORT_CURRENT_TOKEN(MSG_ARRAY_SIZE_TOO_LARGE);
        } else if(TYPE_SIZE(*type)>0x10000L)
            REPORT_CURRENT_TOKEN(MSG_ARRAY_SIZE_TOO_LARGE);
    }
}
/* ---- NEW_RECORD_TYPE (ovr069:11A1) ---- */
/* Creates a struct (or union, TOK_UNION) type.  In C++ the class flags record "class"
   (TOK_CLASS) and a near or far class (access TOK_NEAR, TOK_FAR). 1.01: the body is the
   type record itself (TYPE_TAG_BODY), and there are no huge classes. */
unsigned int far pascal NEW_RECORD_TYPE(unsigned int token,unsigned int access)
{
    register unsigned int type;
    type=CREATE_TYPE(token==TOK_UNION?TK_UNION:TK_STRUCT);
    TYPE_W(type,TYPE_TAG_BODY)=type;
    if(CPP_MODE) {
        if(token==TOK_CLASS)
            TYPE_B(type,TAG_CLASS_FLAGS)|=0x20;
        if(access==TOK_NEAR)
            TYPE_B(type,TAG_CLASS_FLAGS)|=TAGF_NEAR_CLASS;
        else if(access==TOK_FAR)
            TYPE_B(type,TAG_CLASS_FLAGS)|=TAGF_FAR_CLASS;
    }
    if(PARAM_LIST_DEPTH)
        REPORT_DIAGNOSTIC(MSG_DECLARE_PRIOR_USE,(char far *)FORMAT_TYPE(type),0L);
    return type;
}
/* ---- DECLARE_TAG_SYMBOL (ovr069:1229) ---- */
/* Makes a tag symbol for type (name may be 0 for an anonymous struct),
   storage class 8, name-space kind 2, and chains it into the list headed
   at the name record of the keyword "struct" (TOKEN_NAMES[TOK_STRUCT]),
   which probably collects tags that are not in a scope. */
static unsigned int near pascal DECLARE_TAG_SYMBOL(unsigned int type,unsigned int name)
{
    unsigned int link;
    register unsigned int symbol;
    symbol=ALLOC_SYMBOL_ENTRY(name,1);
    SYM_W(symbol,SYM_TYPE)=type;
    if(type)
        TAG_W(type,TAG_SYMBOL)=symbol;
    SYM_B(symbol,SYM_STORAGE_CLASS)=(SYM_B(symbol,SYM_STORAGE_CLASS)&7)|0x40;
    SYM_B(symbol,SYM_STORAGE_CLASS)=(SYM_B(symbol,SYM_STORAGE_CLASS)&0xF8)|2;
    link=TOKEN_NAMES[TOK_STRUCT];
    SYM_W(symbol,SYM_NEXT)=NAME_W(link,NAME_SYMBOLS);
    NAME_W(link,NAME_SYMBOLS)=symbol;
    C0MARK(1);
    return symbol;
}
/* ---- LOOKUP_OR_DECLARE_TAG (ovr069:129F) ---- */
/* Reads an optional tag name and returns the tag symbol.  definition
   nonzero means a body (or a forward declaration "struct S;") follows, so
   only the current scope is searched; otherwise the tag is looked up in
   all scopes.  Redefining a defined struct, or using a non-struct name as
   a tag, is reported and a fresh tag is made (*valid 0 tells the caller to
   skip the body).  A new named tag is declared in the current scope
   (storage class 11).  In C++ a struct tag and a typedef of the same name
   for a different type are reported. */
static unsigned int near pascal LOOKUP_OR_DECLARE_TAG(unsigned int token,unsigned int access,
    unsigned char definition,unsigned char far *valid)
{
    unsigned int name;
    unsigned int previous;
    unsigned int type;
    register unsigned int symbol;
    symbol=0;
    name=0;
    *valid=1;
    if(CURRENT_TOKEN==TOK_IDENT) {
        name=CURRENT_TOKEN_VALUE;
        ADVANCE_TOKEN();
    }
    if(name) {
        if(definition)
            symbol=FIND_NAME_IN_LIST(name,SCOPE_W(CURRENT_SCOPE,SCOPE_TAGS));
        else
            symbol=BCC_TYPE_PRIMARY(name);
    }
    if(symbol) {
        type=SYM_W(symbol,SYM_TYPE);
        if(!((unsigned int)EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_STRUCT)) {
            REPORT_NAME_DIAGNOSTIC(MSG_MUST_PREVIOUSLY_240,name);
            return DECLARE_TAG_SYMBOL(NEW_RECORD_TYPE(token,access),name);
        }
        if(TAG_W(type,TAG_SIZE) && definition && (!CPP_MODE || CURRENT_TOKEN!=TOK_SEMICOLON)) {
            REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,name);
            *valid=0;
            return DECLARE_TAG_SYMBOL(NEW_RECORD_TYPE(token,access),name);
        }
        if(CPP_MODE) {
            if(token==TOK_CLASS)
                TYPE_B(type,TAG_CLASS_FLAGS)|=0x20;
            if((access==TOK_NEAR && (TYPE_B(type,TAG_CLASS_FLAGS)&TAGF_FAR_CLASS)) ||
               (access==TOK_FAR && (TYPE_B(type,TAG_CLASS_FLAGS)&TAGF_NEAR_CLASS)))
                REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        }
        return symbol;
    }
    type=NEW_RECORD_TYPE(token,access);
    if(name) {
        symbol=DECLARE_TAG(name);
        SYM_B(symbol,SYM_STORAGE_CLASS)=(SYM_B(symbol,SYM_STORAGE_CLASS)&7)|0x58;
        SYM_W(symbol,SYM_TYPE)=type;
        TAG_W(type,TAG_SYMBOL)=symbol;
    } else
        symbol=DECLARE_TAG_SYMBOL(type,0);
    if(CPP_MODE && name) {
        previous=FIND_NAME_IN_LIST(name,SCOPE_W(CURRENT_SCOPE,SCOPE_NAMES));
        if(previous && (SYM_B(previous,SYM_STORAGE_CLASS)>>3)==SC_TYPEDEF && SYM_W(previous,SYM_TYPE)!=type)
            REPORT_NAME_DIAGNOSTIC(MSG_BOTH_STRUCTURE_TAG,SYM_W(previous,SYM_NAME));
    }
    return symbol;
}
/* ---- PARSE_RECORD_SPECIFIER (ovr069:145B) ---- */
/* Parses a struct, union or class specifier after its keyword (with the
   C++ class modifier near or far first) and returns its type.  With a
   body ('{', or ':' for C++ base classes) the members are parsed by
   TYPE_CLOSE with the class being defined in STRUCT_BODY_TYPE and
   CURRENT_CLASS_TYPE; the parse state block at STRUCT_BODY_TYPE
   (struct C16Context) is saved and restored around nested class
   definitions (BCC_TREE_FLAG counts the nesting).  In C++ the
   compiler-generated members are then declared.  1.01: one class
   modifier, no huge or _export class, and no error count kept. */
static unsigned int near pascal PARSE_RECORD_SPECIFIER(unsigned int token,unsigned char allow_forward)
{
    unsigned int access;
    unsigned char definition;
    unsigned char valid;
    unsigned int type;
    unsigned int saved_scope;
    unsigned int saved_special;
    struct C16Context saved_context;
    register unsigned int symbol;
    register unsigned int following;
    access=TOK_NONE;
    if(CURRENT_TOKEN==TOK_NEAR || CURRENT_TOKEN==TOK_FAR) {
        access=CURRENT_TOKEN;
        if(!CPP_MODE)
            REPORT_CURRENT_TOKEN(MSG_CONFLICTING_TYPE);
        ADVANCE_TOKEN();
    }
    following=CURRENT_TOKEN==TOK_IDENT?(PEEK_TOKEN(),TOKEN_TYPE):CURRENT_TOKEN;
    definition=following==TOK_LBRACE || (CPP_MODE && following==TOK_COLON);
    symbol=LOOKUP_OR_DECLARE_TAG(token,access,definition || (following==TOK_SEMICOLON && allow_forward),&valid);
    if(!definition)
        return SYM_W(symbol,SYM_TYPE);
    saved_special=BCC_TREE_SPECIAL;
    BCC_TREE_SPECIAL=0;
    if(BCC_TREE_FLAG++)
        saved_context=CONTEXT;
    ACTIVE_LIST=symbol;
    STRUCT_BODY_TYPE=SYM_W(symbol,SYM_TYPE);
    saved_scope=CURRENT_CLASS_TYPE;
    CURRENT_CLASS_TYPE=STRUCT_BODY_TYPE;
    CLASS_KEY_TOKEN=token;
    CONTEXT.modifier=access;
    CONTEXT.size_low=0;
    CONTEXT.size_high=0;
    CONTEXT.align_bits=0;
    if(CPP_MODE)
        TYPE_BASE();
    /* Native malformed-entry exit deliberately bypasses state restoration. */
    if(CURRENT_TOKEN!=TOK_LBRACE)
        return STRUCT_BODY_TYPE;
    if(!valid) {
        SKIP_BRACE_GROUP();
        IN_ERROR_RECOVERY=0;
    } else {
        ADVANCE_TOKEN();
        if(!CPP_MODE && !NOT_ANSI_FLAG && CURRENT_TOKEN==TOK_RBRACE)
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
        TYPE_CLOSE();
        if(CPP_MODE)
            DECLARE_IMPLICIT_MEMBERS();
    }
    type=STRUCT_BODY_TYPE;
    if(--BCC_TREE_FLAG)
        CONTEXT=saved_context;
    CURRENT_CLASS_TYPE=saved_scope;
    BCC_TREE_SPECIAL=saved_special;
    return type;
}
/* ---- PARSE_ENUM_SPECIFIER (ovr069:1605) ---- */
/* Parses an enum specifier after its keyword: a body is built by
   ENUM_BUILD; "enum name" must name an existing enum.  Returns the type
   or 0. */
static unsigned int near pascal PARSE_ENUM_SPECIFIER(void)
{
    unsigned char present;
    struct C16Token token;
    register unsigned int symbol;
    register unsigned int type;
    present=0;
    if(CURRENT_TOKEN==TOK_IDENT) {
        token=TOKEN;
        present=1;
        ADVANCE_TOKEN();
    }
    if(CURRENT_TOKEN==TOK_LBRACE) {
        ENUM_BODY_TREE_FLAG=(unsigned char)BCC_TREE_FLAG;
        type=ENUM_BUILD(&token,present);
        if(PARAM_LIST_DEPTH)
            REPORT_DIAGNOSTIC(MSG_DECLARE_PRIOR_USE,(char far *)FORMAT_TYPE(type),0L);
        return type;
    }
    if(present) {
        symbol=BCC_TYPE_PRIMARY(token.name);
        if(!symbol) {
            REPORT_TOKEN_DIAGNOSTIC(&token,MSG_UNDEFINED_SYMBOL);
            return 0;
        } else if(TYPE_W(SYM_W(symbol,SYM_TYPE),TYPE_KIND)==TK_ENUM)
            return SYM_W(symbol,SYM_TYPE);
        else {
            REPORT_TOKEN_DIAGNOSTIC(&token,MSG_MUST_PREVIOUSLY_206);
            return 0;
        }
    } else
        REPORT_CURRENT_TOKEN(MSG_IDENTIFIER_EXPECTED);
    return 0;
}
/* ---- ADD_CV_QUALIFIERS (ovr069:16D0) ---- */
/* Returns type with volatile (second) and/or const (first) added.  Basic types (TK_VOID and
   below) come from the fixed table C9_TYPE_GRID, other types are copied with the qualifiers
   set.  1.01: 2.0 shares equal qualified types and strips qualifiers first. */
unsigned int far pascal ADD_CV_QUALIFIERS(register unsigned int type,unsigned char second,
    unsigned char first)
{
    int row;
    int column;
    register unsigned int result;
    second=second || (TYPE_B(type,TYPE_ATTRS)&TA_VOLATILE);
    first=first || (TYPE_B(type,TYPE_ATTRS)&TA_CONST);
    if(((TYPE_B(type,TYPE_ATTRS)&TA_VOLATILE)!=0)==second && ((TYPE_B(type,TYPE_ATTRS)&TA_CONST)!=0)==first)
        return type;
    if((int)TYPE_W(type,TYPE_KIND)>TK_LDOUBLE) {
        result=COPY_TYPE_RECORD(type);
        if(second)
            TYPE_B(result,TYPE_ATTRS)|=TA_VOLATILE;
        if(first)
            TYPE_B(result,TYPE_ATTRS)|=TA_CONST;
        return result;
    }
    row=second?0:1;
    column=first?0:1;
    return C9_TYPE_GRID[row][column][TYPE_W(type,TYPE_KIND)];
}
/* ---- ACCEPT_TYPE_WORD (ovr069:17D7) ---- */
/* Adds the current type keyword to words (primary: void, char, int,
   float, double, struct ...; sign: signed, unsigned; size: short, long;
   constant, changing: const, volatile) and consumes it, parsing a
   struct/union/class/enum specifier on the spot.  Returns 1 when the
   keyword cannot combine with those already seen, which ends the
   specifiers (a repeated keyword is reported and skipped instead). */
static unsigned char near pascal ACCEPT_TYPE_WORD(unsigned int context,
    struct C16TypeWords far *words,unsigned int far *type)
{
    if(words->primary==CURRENT_TOKEN || words->sign==CURRENT_TOKEN ||
        words->size==CURRENT_TOKEN) {
        if(CURRENT_TOKEN!=TOK_STRUCT && CURRENT_TOKEN!=TOK_UNION &&
           CURRENT_TOKEN!=TOK_CLASS && CURRENT_TOKEN!=TOK_ENUM) {
            REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
            ADVANCE_TOKEN();
        }
        return 1;
    }
    switch(CURRENT_TOKEN) {
    case TOK_VOID:
        if(words->primary!=TOK_NONE || words->sign!=TOK_NONE || words->size!=TOK_NONE)
            return 1;
        words->primary=TOK_VOID;
        ADVANCE_TOKEN();
        break;
    case TOK_CHAR:
        if(words->primary!=TOK_NONE || words->size!=TOK_NONE)
            return 1;
        words->primary=TOK_CHAR;
        ADVANCE_TOKEN();
        break;
    case TOK_INT:
        if(words->primary!=TOK_NONE)
            return 1;
        words->primary=TOK_INT;
        ADVANCE_TOKEN();
        break;
    case TOK_FLOAT:case TOK_DOUBLE:
        if(words->primary!=TOK_NONE || words->sign!=TOK_NONE || words->size==TOK_SHORT ||
           (CURRENT_TOKEN==TOK_FLOAT && words->size==TOK_LONG))
            return 1;
        words->primary=CURRENT_TOKEN;
        ADVANCE_TOKEN();
        break;
    case TOK_SHORT:
        if((words->primary!=TOK_NONE && words->primary!=TOK_INT) || words->size!=TOK_NONE)
            return 1;
        words->size=TOK_SHORT;
        ADVANCE_TOKEN();
        break;
    case TOK_LONG:
        if((words->primary!=TOK_NONE && words->primary!=TOK_INT && words->primary!=TOK_DOUBLE) ||
            words->size!=TOK_NONE)
            return 1;
        words->size=TOK_LONG;
        ADVANCE_TOKEN();
        break;
    case TOK_UNSIGNED:case TOK_SIGNED:
        if((words->primary!=TOK_NONE && words->primary!=TOK_CHAR && words->primary!=TOK_INT) ||
            words->sign!=TOK_NONE)
            return 1;
        words->sign=CURRENT_TOKEN;
        ADVANCE_TOKEN();
        break;
    case TOK_CONST:
        if(words->constant || (TYPE_B(*type,TYPE_ATTRS)&TA_CONST))   /* 1.01: no test of *type */
            REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
        words->constant=1;
        ADVANCE_TOKEN();
        break;
    case TOK_VOLATILE:
        if(words->changing || (TYPE_B(*type,TYPE_ATTRS)&TA_VOLATILE))
            REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
        words->changing=1;
        ADVANCE_TOKEN();
        break;
    case TOK_STRUCT:case TOK_UNION:case TOK_ENUM:case TOK_CLASS:
        if(words->primary!=TOK_NONE || words->sign!=TOK_NONE || words->size!=TOK_NONE)
            return 1;
        words->primary=CURRENT_TOKEN;
        ADVANCE_TOKEN();
        if(words->primary==TOK_ENUM)
            *type=PARSE_ENUM_SPECIFIER();
        else
            *type=PARSE_RECORD_SPECIFIER(words->primary,context==0);
        break;
    }
    return 0;
}
/* ---- BUILD_BASIC_TYPE (ovr069:1A63) ---- */
/* Turns the collected type words into a type: the basic type indexed in
   BCC_TYPE_PTR (char kinds 1 and 2, or PLAIN_CHAR_KIND for plain char;
   short 3, int 5, long 7, each +1 for unsigned; float 9, double 10, long
   double 11, void 12), or type itself for a typedef name or a struct
   specifier.  Returns 0 if no type was given at all.  const and volatile
   are then added. */
static unsigned int near pascal BUILD_BASIC_TYPE(struct C16TypeWords words,
    unsigned char named,unsigned int type)
{
    register unsigned int index;
    register unsigned int result;
    index=0;
    if(!named &&
       (words.primary==TOK_VOID || words.primary==TOK_CHAR || words.primary==TOK_INT ||
        words.primary==TOK_FLOAT || words.primary==TOK_DOUBLE ||
        ((words.constant || words.changing) && words.primary==TOK_NONE) ||
        words.sign!=TOK_NONE || words.size!=TOK_NONE))
        result=0;
    else {
        if(!type)
            return 0;
        result=type;
    }
    if(!result) {
        if(words.primary==TOK_FLOAT || words.primary==TOK_DOUBLE) {
            if(words.size==TOK_LONG)
                index=11;
            else if(words.primary==TOK_DOUBLE)
                index=10;
            else
                index=9;
        } else if(words.primary==TOK_CHAR) {
            if(words.sign==TOK_SIGNED)
                index=1;
            else if(words.sign==TOK_UNSIGNED)
                index=2;
            else
                index=PLAIN_CHAR_KIND;
        } else if(words.primary!=TOK_NONE || words.sign!=TOK_NONE ||
                  words.constant || words.changing || words.size!=TOK_NONE) {
            if(words.primary==TOK_VOID)
                index=12;
            else if(words.size==TOK_SHORT)
                index=3;
            else if(words.size==TOK_LONG)
                index=7;
            else
                index=5;
            if(words.sign==TOK_UNSIGNED)
                ++index;
        }
        result=BCC_TYPE_PTR[index];
    }
    return ADD_CV_QUALIFIERS(result,words.changing,words.constant);
}
/* ---- MORE_TYPE_WORDS (ovr069:1B82) ---- */
/* Nonzero while the current token can continue the specifiers: a type
   start that is not '~', and an identifier only if no type has been seen
   yet (in C++ also not when followed by '::', a qualified name). */
static unsigned char near pascal MORE_TYPE_WORDS(register unsigned int primary)
{
    return TOKEN_IS_TYPE_START(&TOKEN) && CURRENT_TOKEN!=TOK_TILDE &&
        (CURRENT_TOKEN!=TOK_IDENT || primary==TOK_NONE) &&
        (!CPP_MODE || CURRENT_TOKEN!=TOK_IDENT ||
         ((PEEK_TOKEN(),TOKEN_TYPE)!=TOK_SCOPE &&
          (primary==TOK_NONE || primary==TOK_VOID || primary==TOK_CHAR || primary==TOK_INT ||
           primary==TOK_FLOAT || primary==TOK_DOUBLE)));
}
/* ---- PARSE_DECL_SPECIFIERS (ovr069:1BF4) ---- */
/* Parses declaration specifiers.  Outputs: *kind the storage-class or
   function-specifier token (TOK_NONE if none; static with inline gives
   inline), *modifier1 friend, *modifier2 virtual, *type the base type (the
   caller passes a default in *type), *spec the modifiers attached to a
   typedef name used as the type, *named 1 if the type was a typedef name.
   context 0 allows a forward declaration "struct S;".  overload is
   obsolete and only warned about. */
void far pascal PARSE_DECL_SPECIFIERS(unsigned int context,unsigned int far *kind,
    unsigned char far *modifier1,unsigned char far *modifier2,unsigned int far *type,
    struct C16Spec far *spec,unsigned char far *named)
{
    struct C16TypeWords words;
    unsigned int result;
    result=*type;
    spec->first=0;
    spec->second=0;
    spec->third=0;
    words.primary=TOK_NONE;
    words.sign=TOK_NONE;
    words.size=TOK_NONE;
    words.constant=0;
    words.changing=0;
    *named=0;
    *kind=TOK_NONE;
    *modifier1=0;
    *modifier2=0;
    ENUM_BODY_TREE_FLAG=0;
    while(MORE_TYPE_WORDS(words.primary)) {
        if(TYPE_FLAGS[CURRENT_TOKEN]&1) {
            if(CURRENT_TOKEN==TOK_OVERLOAD) {
                REPORT_CURRENT_TOKEN(MSG_OVERLOAD_NOW);
                if(*kind==TOK_NONE)
                    *kind=CURRENT_TOKEN;
            } else if(CURRENT_TOKEN==TOK_FRIEND) {
                if(*modifier1)
                    REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
                *modifier1=1;
            } else if(CURRENT_TOKEN==TOK_VIRTUAL) {
                if(*modifier2)
                    REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
                *modifier2=1;
            } else if(CURRENT_TOKEN==TOK_INLINE && *kind==TOK_STATIC) {
                *kind=CURRENT_TOKEN;
            } else if(!(CURRENT_TOKEN==TOK_STATIC && *kind==TOK_INLINE)) {
                if(*kind!=TOK_NONE && *kind!=TOK_OVERLOAD)
                    REPORT_CURRENT_TOKEN(MSG_TOO_MANY_STORAGE);
                else
                    *kind=CURRENT_TOKEN;
            }
            ADVANCE_TOKEN();
        } else if(TYPE_FLAGS[CURRENT_TOKEN]&2) {
            if(ACCEPT_TYPE_WORD(context,&words,&result))
                break;
        } else if(CURRENT_TOKEN==TOK_IDENT) {
            result=TYPE_LOOKUP_FAR(CURRENT_TOKEN_VALUE);
            if(words.primary==TOK_NONE && words.sign==TOK_NONE && words.size==TOK_NONE) {
                words.primary=TOK_IDENT;
                *named=1;
                *spec=*(struct C16Spec far *)MK_FP(SYMBOL_POOL_SEG,LOOKUP_NAME(CURRENT_TOKEN_VALUE)+SYM_STORAGE);
                if(result && ((words.constant && (TYPE_B(result,TYPE_ATTRS)&TA_CONST)) ||
                               (words.changing && (TYPE_B(result,TYPE_ATTRS)&TA_VOLATILE))))
                    REPORT_CURRENT_TOKEN(MSG_HAS_ALREADY_BEEN);
                ADVANCE_TOKEN();
            } else {
                result=0;
                break;
            }
        } else
            REPORT_DIAGNOSTIC(MSG_NOT_LEGAL_HERE,NAME_TEXT_COPY(TOKEN_NAMES[CURRENT_TOKEN]),0L);
    }
    *type=BUILD_BASIC_TYPE(words,*named,result);
}
