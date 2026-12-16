/* target: ovr116_C103UNIT */
/* Role: C++ declarations: checks function and member declarations: storage classes,
   overloading and extern "C", main, operator new/delete signatures, constructor/destructor
   rules, global anonymous unions. Entry points: BCC_TYPE_RELATION,
   DEFINE_STATIC_DATA_MEMBER, BCC_TYPE_LINK, BCC_TYPE_COMPARE, BCC_TYPE_MATCH,
   BCC_TYPE_VALIDATE, TYPE_BUILD, BCC_TYPE_NORMALIZE. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: C++ checks on declarations, called by the external-declaration parser
   (parser/EXTDECL.C), the function-definition code (parser/FUNCDEF.C) and CLASSDEF.C.
   The function names (BCC_TYPE_*, TYPE_BUILD, from the original TREL, TMETHOD, TLINK,
   TCOMP, TMATCH, TVALID, TBIND, TNORM) do not say what they do:
   - BCC_TYPE_RELATION: a declaration with no declarator (a bare struct/union): an
     anonymous union's members become names in the current scope;
   - DEFINE_STATIC_DATA_MEMBER: the definition of a static data member X::m outside its class;
   - BCC_TYPE_MATCH / BCC_TYPE_COMPARE / BCC_TYPE_LINK: a function redeclared with a
     name already declared: same function (merge default arguments) or a new overload;
   - BCC_TYPE_VALIDATE: the rules for operator functions, operator new and delete, and
     constructors;
   - TYPE_BUILD: finds the member function X::f that an out-of-class definition defines;
   - BCC_TYPE_NORMALIZE: fixes up the type of a constructor or destructor being defined.
   Several functions read records through raw offsets and register pseudo-variables
   (_ES, _BX, _SI, _DI as in the original's register use, and do-nothing _AX=_AX or
   _DI=_DI statements kept for byte matching). Offsets: symbol 0 SYM_OWNER_CLASS, 2
   SYM_NAME, 4 SYM_TYPE, 6 SYM_FLAGS, 7 SYM_STORAGE_CLASS (11 a class name), 10
   SYM_FUNC_FLAGS, 15 SYM_FUNC_KIND, 17 SYM_LINKAGE, 19 SYM_NEXT_OVERLOAD; type 0 kind
   (0x11 array, 0x13 struct, 0x14 union), 2 attributes, 3 member class, 5 tag body, 7
   target, 9 parameters, 12 function flags; tag body 2 members, 6 tag symbol, 24 class
   flags; member 0 next, 2 name, 4 flags, 6 value. */
/* Original CO03E (ovr_1cce_8758) as one source. */
/* opts: -mm -G -O -Z -p -Y -a -y */
#include <dos.h>
#include "DATA.H"
#include "MSG.H"
#include "POOL.H"
#include "FRONTEND.H"
#include "SYMKIND.H"
#include "TOKEN.H"

/* 1.01: the records are 1.01's (FIELDS.H names instead of 2.0's raw offsets): type kind
   at 2, attributes 4, member class 6, target 8, parameters 0Ah, function flags 0Dh; a
   class keeps its members (TAG_MEMBERS), tag symbol (TAG_SYMBOL) and class flags (a
   byte, TAG_CLASS_FLAGS) in its own type record; symbol function flags (a byte) 0Ah,
   function kind 0Eh, linkage 10h, next overload 12h. Token 0x82 (no storage class) is
   0x81, and literal message numbers above 9 are one lower. */

extern void far pascal REPORT_CURRENT_TOKEN(unsigned int);
extern void far pascal REPORT_NAME_DIAGNOSTIC(unsigned int,unsigned int);
extern unsigned int far pascal CREATE_TEMP_SYMBOL(unsigned int,unsigned char);

/* ---- TREL (listing ovr_1cce_8758:7580) ---- */
/* BCC_TYPE_RELATION: type is the type of a declaration that declares no name, op its
   storage class token. An unnamed union becomes an anonymous union: a temporary object
   is created and each data member is declared as an alias of its member
   (DECLARE_MEMBER_ALIAS); other members are not allowed (MSG_CANNOT_DECLARED); at file
   scope it must be static (op 0x35; MSG_GLOBAL_ANONYMOUS_UNION). A named struct may
   take only extern, static or no storage class (0x36, 0x35, 0x81); an unnamed struct or
   anything else is MSG_DECLARATION_DOES_NOT. */
/* 1.01: member is the register variable (SI), type is kept in DI. */
void far pascal BCC_TYPE_RELATION(unsigned int type,unsigned int op)
{
    unsigned int converted;
    register unsigned int member;
    if(!type) return;
    if(AT_W(TYPE_POOL,type+TYPE_KIND)==TK_UNION) {
        if(AT_W(SYMBOL_POOL_SEG,AT_W(TYPE_POOL,type+TAG_SYMBOL)+SYM_NAME)!=0) return;
        if(op!=TOK_STATIC) REPORT_CURRENT_TOKEN(MSG_GLOBAL_ANONYMOUS_UNION);
        member=AT_W(TYPE_POOL,type+TAG_MEMBERS);
        converted=CREATE_TEMP_SYMBOL(type,0);
        while(member) {
            if((AT_B(MEMBER_SEGMENT,member+4)&MBF_KIND)==MBK_FIELD) DECLARE_MEMBER_ALIAS(member,converted);
            else REPORT_NAME_DIAGNOSTIC(MSG_CANNOT_DECLARED,AT_W(MEMBER_SEGMENT,member+2));
            member=AT_W(MEMBER_SEGMENT,member);
        }
    } else if(AT_W(TYPE_POOL,type+TYPE_KIND)==TK_STRUCT) {
        if(AT_W(SYMBOL_POOL_SEG,AT_W(TYPE_POOL,type+TAG_SYMBOL)+SYM_NAME)==0) {
            REPORT_CURRENT_TOKEN(MSG_DECLARATION_DOES_NOT);
            return;
        }
        /* 1.01: 0x81 (2.0 0x82) */
        if(op!=TOK_EXTERN && op!=TOK_STATIC && op!=TOK_NONE) REPORT_NAME_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258,TOKEN_NAMES[op]);
    } else
        REPORT_CURRENT_TOKEN(MSG_DECLARATION_DOES_NOT);
}

extern void far pascal REPORT_NAME_DIAGNOSTIC(unsigned int,unsigned int);
extern unsigned int far pascal FIND_MEMBER_BY_NAME(unsigned int,unsigned int);
extern char far * far pascal NAME_TEXT_COPY(unsigned int);
extern long far pascal FORMAT_TYPE(unsigned int);
extern char far * far pascal FORMAT_MEMBER_NAME(unsigned int,unsigned int,unsigned int,unsigned int);
extern void far pascal REPORT_DIAGNOSTIC();
extern unsigned char far pascal TYPES_COMPATIBLE(unsigned int,unsigned int,unsigned int);
extern unsigned int far pascal PREPARE_SYMBOL(unsigned int);
extern void far pascal CLEAR_PREPARED_FLAGS(unsigned int,unsigned int);
extern unsigned int far pascal DEFINE_HUGE_DATA_SEGMENTS(unsigned int);
extern void far pascal EMIT_HUGE_DATA(unsigned int);
extern unsigned int far pascal SELECT_SYMBOL_STREAM(unsigned int);
extern long far pascal TYPE_SIZE(unsigned int);
extern void far pascal EMIT_ZERO_BYTES(unsigned int);
extern void far pascal SET_STREAM(unsigned int);
extern void (far pascal *SET_SYMBOL_SEGMENT_HOOK)(unsigned int,unsigned int);

/* ---- TMETHOD (listing ovr_1cce_8758:7671) ---- */
/* DEFINE_STATIC_DATA_MEMBER: defines the static data member name of class context, declared
   type base (token is the storage class; any is an error). The class must have a
   static member of that name and type, else MSG_NOT_MEMBER or MSG_MULTIPLE_DECLARATION
   (and 0 is returned). The member symbol becomes a defined static (storage class 1)
   and gets storage: with flag (an initializer follows) in the data segment, or -1 for
   a far array; a far array in huge data segments (EMIT_HUGE_DATA); otherwise zero
   bytes in the BSS segment. Returns the member symbol. */
/* 1.01: with an initializer a far array gets segment -1 (mov ax,0FFFFh), no
   DEFINE_FAR_SEGMENT and no test of the symbol's far flag; without one the zero bytes
   go to BSS_SEGMENT_ID, not DATA_SEGMENT_ID. */
unsigned int far pascal DEFINE_STATIC_DATA_MEMBER(unsigned int base,unsigned int context,unsigned int name,unsigned int token,unsigned char flag)
{
    register unsigned int method;
    unsigned int prepared;
    unsigned char special;
    unsigned int saved;
    unsigned int member;
    if (token != TOK_NONE) REPORT_NAME_DIAGNOSTIC(MSG_STORAGE_CLASS_NOT_258,TOKEN_NAMES[token]);
    member = FIND_MEMBER_BY_NAME(name,context);
    if (!member)
        REPORT_DIAGNOSTIC(MSG_NOT_MEMBER,NAME_TEXT_COPY(name),FORMAT_TYPE(context));
    else if ((AT_B(MEMBER_SEGMENT,member+4) & MBF_KIND) != MBK_STATIC ||
             !TYPES_COMPATIBLE(base,AT_W(SYMBOL_POOL_SEG,AT_W(MEMBER_SEGMENT,member+6)+SYM_TYPE),1)) {
        REPORT_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,FORMAT_MEMBER_NAME(name,0,base,context),0L);
        member = 0;
    }
    if (member) {
    method = AT_W(MEMBER_SEGMENT,member+6);
    special = AT_W(TYPE_POOL,AT_W(SYMBOL_POOL_SEG,method+SYM_TYPE)+TYPE_KIND) == TK_ARRAY &&
              (AT_B(TYPE_POOL,AT_W(SYMBOL_POOL_SEG,method+SYM_TYPE)+TYPE_ATTRS) & TA_FAR_ARRAY);
    AT_B(SYMBOL_POOL_SEG,method+SYM_STORAGE_CLASS) = (AT_B(SYMBOL_POOL_SEG,method+SYM_STORAGE_CLASS) & 7) | (SC_GLOBAL<<3);
    AT_B(SYMBOL_POOL_SEG,method+SYM_FLAGS) |= SYF_DEFINED;
    prepared = PREPARE_SYMBOL(method);
    CLEAR_PREPARED_FLAGS(prepared,0x80);
    if (flag) {
        SET_SYMBOL_SEGMENT_HOOK(prepared,special ? -1 : DATA_SEGMENT_ID);
    } else if (special) {
        SET_SYMBOL_SEGMENT_HOOK(prepared,DEFINE_HUGE_DATA_SEGMENTS(AT_W(SYMBOL_POOL_SEG,method+SYM_TYPE)));
        EMIT_HUGE_DATA(method);
    } else {
        SET_SYMBOL_SEGMENT_HOOK(prepared,BSS_SEGMENT_ID);
        saved = SELECT_SYMBOL_STREAM(method);
        EMIT_ZERO_BYTES(TYPE_SIZE(base));
        SET_STREAM(saved);
    }
    return method;
    }
    return 0;
}

extern void far pascal REPORT_CURRENT_TOKEN(unsigned int);

/* ---- TLINK (listing ovr_1cce_8758:7804) ---- */
/* BCC_TYPE_LINK: merges the default arguments of a redeclaration: left is the new
   function type, right the old one. A parameter defaulted in both is an error (0xA0);
   a default of the old declaration is copied into the new one. */
/* 1.01: no check for a default missing after a default (MSG_DEFAULT_VALUE_MISSING), no
   count of defaults and no carrying of the type flag 0x80; written in plain C. */
void far pascal BCC_TYPE_LINK(unsigned int left,unsigned int right)
{
    register unsigned int old;
    register unsigned int new;
    old=AT_W(TYPE_POOL,right+TYPE_PARAMS);
    new=AT_W(TYPE_POOL,left+TYPE_PARAMS);
    while(old) {
        if(AT_W(FORMAL_POOL_SEG,old+FORMAL_DEFAULT_ARG)!=0) {
            if(AT_W(FORMAL_POOL_SEG,new+FORMAL_DEFAULT_ARG)!=0)
                REPORT_CURRENT_TOKEN(MSG_DEFAULT_ARG_CHANGED);     /* 1.01: 2.0's 0xA1 */
            else
                AT_W(FORMAL_POOL_SEG,new+FORMAL_DEFAULT_ARG)=AT_W(FORMAL_POOL_SEG,old+FORMAL_DEFAULT_ARG);
        }
        old=AT_W(FORMAL_POOL_SEG,old+FORMAL_NEXT);
        new=AT_W(FORMAL_POOL_SEG,new+FORMAL_NEXT);
    }
}

/* ---- TCOMP (listing ovr_1cce_8758:78CD) ---- */
/* BCC_TYPE_COMPARE: 1 if two function types differ in their parameters, so the
   functions can be overloaded. When only one is a member function its this parameter
   is skipped. Parameters match when compatible (BCC_TYPE_PRED) or when one is an
   arithmetic type and the other a reference to it. The ellipsis flag must agree too. */
/* 1.01: the parameter lists a and b are on the stack, the types first and second in
   registers. */
unsigned char far pascal BCC_TYPE_COMPARE(unsigned int left, unsigned int right)
{
    unsigned int a, b;
    register unsigned int first;
    register unsigned int second;
    a = AT_W(TYPE_POOL,left+TYPE_PARAMS);
    b = AT_W(TYPE_POOL,right+TYPE_PARAMS);
    if (AT_W(TYPE_POOL,left+TYPE_MEMBER_CLASS) != AT_W(TYPE_POOL,right+TYPE_MEMBER_CLASS)) {
        if (!AT_W(TYPE_POOL,left+TYPE_MEMBER_CLASS)) b = AT_W(FORMAL_POOL_SEG,b);
        if (!AT_W(TYPE_POOL,right+TYPE_MEMBER_CLASS)) a = AT_W(FORMAL_POOL_SEG,a);
    }
    while (a && b) {
        first = AT_W(FORMAL_POOL_SEG,a+FORMAL_TYPE);
        second = AT_W(FORMAL_POOL_SEG,b+FORMAL_TYPE);
        if (!BCC_TYPE_PRED(first,second)) {
            if ((EXPR_FLAGS[AT_W(TYPE_POOL,first+TYPE_KIND)] & KF_ARITHMETIC) &&
                (EXPR_FLAGS[AT_W(TYPE_POOL,second+TYPE_KIND)] & KF_PTR_OR_SEG) &&
                (AT_B(TYPE_POOL,second+TYPE_ATTRS) & TA_REFERENCE)) {
                if (!BCC_TYPE_PRED(first,AT_W(TYPE_POOL,second+TYPE_TARGET))) {
                    different: return 1;
                }
            } else if ((EXPR_FLAGS[AT_W(TYPE_POOL,second+TYPE_KIND)] & KF_ARITHMETIC) &&
                       (EXPR_FLAGS[AT_W(TYPE_POOL,first+TYPE_KIND)] & KF_PTR_OR_SEG) &&
                       (AT_B(TYPE_POOL,first+TYPE_ATTRS) & TA_REFERENCE)) {
                _AX = BCC_TYPE_PRED(second,AT_W(TYPE_POOL,first+TYPE_TARGET));
                if (_AX) goto next;
                _AX = _AX;
                goto different;
            } else { _AX = _AX; goto different; }
        }
next:
        a = AT_W(FORMAL_POOL_SEG,a);
        b = AT_W(FORMAL_POOL_SEG,b);
    }
    return a != b || (AT_B(TYPE_POOL,left+TYPE_FUNC_FLAGS) & FF_ELLIPSIS) != (AT_B(TYPE_POOL,right+TYPE_FUNC_FLAGS) & FF_ELLIPSIS);
}

extern void far pascal REPORT_CURRENT_TOKEN(unsigned int);
extern unsigned char far pascal TYPES_COMPATIBLE(unsigned int,unsigned int,unsigned int);
extern long far pascal SPELL_SYMBOL_WITH_TYPE(unsigned int,unsigned int);
extern long far pascal FORMAT_SYMBOL(unsigned int);
extern long far pascal LINKAGE_NAME(unsigned int);

/* ---- TMATCH (listing ovr_1cce_8758:7A0F) ---- */
/* BCC_TYPE_MATCH: a function named like the existing overload chain node is declared
   with type value and linkage mode. Walks the chain: a compatible type means a
   redeclaration (*selected gets it, default arguments are merged, the linkage must
   agree: MSG_WAS_PREVIOUSLY); a type that cannot be told apart from an existing one is
   MSG_CANNOT_DISTINGUISHED; two overloads with "C" linkage (mode 2) are
   MSG_ONLY_ONE_SET. Conversion functions (kind 2) are never reported as
   indistinguishable, and redeclaring one is MSG_MULTIPLE_DECLARATION. main cannot be
   overloaded. *result is 1 when a new
   overload must be added, 0 when an existing function was matched (or on error). */
/* 1.01: value is not a register parameter, and main is refused whatever its flags. */
void far pascal BCC_TYPE_MATCH(unsigned int node,unsigned int value,unsigned int mode,unsigned int far *selected,unsigned char far *result)
{
    register unsigned int cursor;
    unsigned int type;
    unsigned char found, special, active;
    active = value != 0;
    found = 0;
    cursor = node;
    special = AT_W(SYMBOL_POOL_SEG,cursor+SYM_FUNC_KIND) == FK_CONVERSION;
    if (AT_W(SYMBOL_POOL_SEG,node+SYM_NAME) == MAIN_SYMBOL) {
        *result = 0;
        REPORT_CURRENT_TOKEN(MSG_CANNOT_OVERLOAD_MAIN);
        return;
    }
    while (active && cursor) {
        type = AT_W(SYMBOL_POOL_SEG,cursor+SYM_TYPE);
        if (TYPES_COMPATIBLE(type,value,0)) {
            found = 1;
            *selected = cursor;
            active = 1;
        } else {
            if (mode == 2 && AT_W(SYMBOL_POOL_SEG,cursor+SYM_LINKAGE) == 2)
                REPORT_CURRENT_TOKEN(MSG_ONLY_ONE_SET);
            if (!special)
                active = BCC_TYPE_COMPARE(type,value);
            if (!active)
                REPORT_DIAGNOSTIC(MSG_CANNOT_DISTINGUISHED,SPELL_SYMBOL_WITH_TYPE(cursor,value),FORMAT_SYMBOL(cursor));
        }
        cursor = AT_W(SYMBOL_POOL_SEG,cursor+SYM_NEXT_OVERLOAD);
    }
    if (active && found) {
        type = AT_W(SYMBOL_POOL_SEG,*selected+SYM_TYPE);
        if (mode && AT_W(SYMBOL_POOL_SEG,*selected+SYM_LINKAGE) != mode)
            REPORT_DIAGNOSTIC(MSG_WAS_PREVIOUSLY,FORMAT_SYMBOL(*selected),LINKAGE_NAME(AT_W(SYMBOL_POOL_SEG,*selected+SYM_LINKAGE)));
        if (special)
            REPORT_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,FORMAT_SYMBOL(*selected),0L);
        if (!(AT_B(SYMBOL_POOL_SEG,*selected+SYM_FLAGS) & SYF_ASSIGNED) && CURRENT_SCOPE == GLOBAL_SCOPE)
            AT_W(SYMBOL_POOL_SEG,*selected+SYM_TYPE) = value;
        if (value != type)
            BCC_TYPE_LINK(value,type);
        active = 0;
    }
    *result = active;
}

extern unsigned int far pascal TOKEN_FROM_NAME(unsigned int);
extern void far pascal REPORT_CURRENT_TOKEN(unsigned int);
extern unsigned char far pascal TYPES_COMPATIBLE(unsigned int,unsigned int,unsigned int);
extern unsigned int far pascal MAKE_POINTER_TYPE(unsigned int,unsigned int,unsigned char);

/* ---- TVALID (listing ovr_1cce_8758:7BE1) ---- */
/* BCC_TYPE_VALIDATE: checks function record of type type when it is declared. Marks
   it (SYM_FUNC_FLAGS 1) unless it is a conversion function. By the token its name
   stands for (TOKEN_FROM_NAME):
   - operator new (0x6C): must return void * and take a size_t first;
   - operator delete (0x69): must return void and take void * and optionally size_t;
   - operator() and operator[] (1, 3), operator= (11), operator-> (0x30, must return a
     class or pointer), destructors (6) and conversion functions (0x37) must be
     members; a constructor (5) that takes its own class by value is not allowed
     (MSG_CONSTRUCTOR_NOT) and the parameter is made a reference;
   - other operators must have one (mode 1: unary) or two (mode 2: binary) operands
     counting this; + - * & and token 42 may have either.
   Wrong operand counts report 0x8F..0x91. has_result means "is a member function"
   (TYPE_MEMBER_CLASS set); a non-member operator needs a class (or reference to
   class) operand (MSG_MUST_MEMBER_FUNCTION). count includes this and, for a
   destructor, not its hidden flags parameter. */
void far pascal BCC_TYPE_VALIDATE(unsigned int record,unsigned int type)
{
    int count,mode;
    unsigned int argument;
    unsigned char has_result,requires_result;
    _DI=type;mode=0;requires_result=0;
    _BX=record;_ES=SYMBOL_POOL_SEG;
    /* 1.01: SYM_FUNC_FLAGS is a byte */
    if(ES_W(_BX,SYM_FUNC_KIND)!=FK_CONVERSION) ES_B(_BX,SYM_FUNC_FLAGS)|=1;
    count=0;
    _ES=TYPE_POOL;_SI=ES_W(_DI,TYPE_PARAMS);
    while(_SI) {++count;_ES=FORMAL_POOL_SEG;_SI=ES_W(_SI,FORMAL_NEXT);}
    _BX=record;_ES=SYMBOL_POOL_SEG;
    if(ES_W(_BX,SYM_FUNC_KIND)==FK_DTOR) --count;
    _ES=TYPE_POOL;has_result=ES_W(_DI,TYPE_MEMBER_CLASS)!=0;
    switch(TOKEN_FROM_NAME((_BX=record,_ES=SYMBOL_POOL_SEG,ES_W(_BX,SYM_NAME)))) {
    case TOK_NEW:
        _ES=TYPE_POOL;_BX=ES_W(_DI,TYPE_TARGET);_BX=ES_W(_BX,TYPE_KIND);
        if((EXPR_FLAGS[_BX]&KF_PTR_OR_SEG)==0) goto first_bad;
        _BX=ES_W(_DI,TYPE_TARGET);_BX=ES_W(_BX,TYPE_TARGET);
        if(ES_W(_BX,TYPE_KIND)!=TK_VOID) {
first_bad:
            REPORT_CURRENT_TOKEN(MSG_OPERATOR_NEW_MUST);
        }
        if(count==0) {REPORT_DIAGNOSTIC(MSG_MUST_DECLARED_ONE,(char far *)STR_OPERATOR_NEW,0L);return;}
        _ES=TYPE_POOL;_SI=ES_W(_DI,TYPE_PARAMS);_ES=FORMAL_POOL_SEG;
        if(!TYPES_COMPATIBLE(ES_W(_SI,FORMAL_TYPE),SIZE_T_TYPE,1)) {REPORT_CURRENT_TOKEN(MSG_OPERATOR_NEW_MUST_HAVE);return;}
        return;
    case TOK_DELETE:
        _ES=TYPE_POOL;
        if(ES_W(_DI,TYPE_TARGET)!=VOID_TYPE) REPORT_CURRENT_TOKEN(MSG_OPERATOR_DELETE_MUST);
        if(count==0 || count>2) {REPORT_DIAGNOSTIC(MSG_MUST_DECLARED_ONE,(char far *)STR_OPERATOR_DELETE,0L);return;}
        _ES=TYPE_POOL;_SI=ES_W(_DI,TYPE_PARAMS);
        _ES=FORMAL_POOL_SEG;_BX=ES_W(_SI,FORMAL_TYPE);_ES=TYPE_POOL;_BX=ES_W(_BX,TYPE_KIND);
        if((EXPR_FLAGS[_BX]&KF_PTR_OR_SEG)==0) goto second_failed;
        _ES=FORMAL_POOL_SEG;_BX=ES_W(_SI,FORMAL_TYPE);_ES=TYPE_POOL;_BX=ES_W(_BX,TYPE_TARGET);
        if(ES_W(_BX,TYPE_KIND)!=TK_VOID) goto second_failed;
        if(count!=2) return;
        _ES=FORMAL_POOL_SEG;_BX=ES_W(_SI,FORMAL_NEXT);
        if(!TYPES_COMPATIBLE(ES_W(_BX,FORMAL_TYPE),SIZE_T_TYPE,1)) goto second_failed;
        return;
second_failed:
        REPORT_CURRENT_TOKEN(MSG_DECLARE_OPERATOR);return;
    case TOK_LPAREN:case TOK_LBRACKET:
        requires_result=1;break;
    case TOK_CTOR:
        requires_result=1;
        _ES=TYPE_POOL;_BX=ES_W(_DI,TYPE_PARAMS);_ES=FORMAL_POOL_SEG;_SI=ES_W(_BX,FORMAL_NEXT);
        /* 1.01: the class flags are a byte of the class's own type record */
        _ES=TYPE_POOL;_BX=ES_W(_DI,TYPE_MEMBER_CLASS);
        if(ES_B(_BX,TAG_CLASS_FLAGS)&TAGF_VIRTUAL_BASES) {_ES=FORMAL_POOL_SEG;_SI=ES_W(_SI,FORMAL_NEXT);}
        if(!_SI) break;
        _ES=FORMAL_POOL_SEG;
        if(ES_W(_SI,FORMAL_NEXT)!=0) {_BX=ES_W(_SI,FORMAL_NEXT);if(ES_W(_BX,FORMAL_DEFAULT_ARG)==0) break;}
        _ES=FORMAL_POOL_SEG;
        if(TYPES_COMPATIBLE(ES_W(_SI,FORMAL_TYPE),(_ES=TYPE_POOL,ES_W(_DI,TYPE_MEMBER_CLASS)),1)) {
        REPORT_DIAGNOSTIC(MSG_CONSTRUCTOR_NOT,FORMAT_SYMBOL(record),0L);
        _ES=FORMAL_POOL_SEG;_AX=MAKE_POINTER_TYPE(ES_W(_SI,FORMAL_TYPE),0,1);
        _ES=FORMAL_POOL_SEG;ES_W(_SI,FORMAL_TYPE)=_AX;
        }
        break;
    case TOK_ARROW:
        _ES=TYPE_POOL;_BX=ES_W(_DI,TYPE_TARGET);_BX=ES_W(_BX,TYPE_KIND);
        if(!((unsigned int)EXPR_FLAGS[_BX]&KF_STRUCT)) {
            _BX=ES_W(_DI,TYPE_TARGET);_BX=ES_W(_BX,TYPE_KIND);
            if(!((unsigned int)EXPR_FLAGS[_BX]&KF_PTR_OR_SEG)) REPORT_CURRENT_TOKEN(MSG_OPERATOR_MUST_RETURN);
        }
qualify:
        requires_result=1;goto mode_one;
    case TOK_DTOR:case TOK_CONVERSION:
        _DI=_DI;goto qualify;
    case TOK_ASSIGN:
        requires_result=1;goto mode_two;
    case TOK_TILDE:case TOK_INC:case TOK_DEC:
mode_one:
        mode=1;break;
    case TOK_COMMA:case TOK_ADD_ASSIGN:case TOK_SUB_ASSIGN:case TOK_MUL_ASSIGN:case TOK_DIV_ASSIGN:case TOK_MOD_ASSIGN:case TOK_AND_ASSIGN:case TOK_OR_ASSIGN:case TOK_XOR_ASSIGN:case TOK_SHL_ASSIGN:case TOK_SHR_ASSIGN:case TOK_SLASH:case TOK_PERCENT:case TOK_BAR:case TOK_CARET:case TOK_SHL:case TOK_SHR:case TOK_OROR:case TOK_ANDAND:case TOK_EQ:case TOK_NE:case TOK_LT:case TOK_GT:case TOK_LE:case TOK_GE:case TOK_ARROW_STAR:
mode_two:
        /* 1.01: -y on the opts line (a line-number op) keeps this arm apart; 2.0's
           _DI=_DI here is not needed (the one before goto qualify still is). */
        mode=2;break;
    case TOK_PLUS:case TOK_MINUS:case TOK_STAR:case TOK_AMPERSAND:case TOK_NOT:
        if((has_result!=0 && count==0) || count==1 || (!has_result && count==2)) mode=count;
        else mode=2;
        break;
    }
    if(requires_result!=0 && !has_result) REPORT_DIAGNOSTIC(MSG_MUST_MEMBER_FUNCTION_192,FORMAT_SYMBOL(record),0L);
    if(mode!=0 && (mode!=count || mode>2)) {
        /* 1.01: 0x8F, 0x90, 0x91 (2.0 0x90..0x92) */
        if(mode==1 && has_result!=0) _AX=MSG_MUST_DECLARED_NONE;
        else if(mode==1 || (has_result!=0 && mode==2)) _AX=MSG_MUST_DECLARED_ONE;
        else _AX=MSG_MUST_DECLARED_TWO;
        REPORT_DIAGNOSTIC(_AX,FORMAT_SYMBOL(record),0L);
    }
    if(count>0) {
        _ES=TYPE_POOL;_SI=ES_W(_DI,TYPE_PARAMS);_ES=FORMAL_POOL_SEG;argument=ES_W(_SI,FORMAL_TYPE);
        _BX=argument;_ES=TYPE_POOL;_BX=ES_W(_BX,TYPE_KIND);
        if(EXPR_FLAGS[_BX]&KF_PTR_OR_SEG) {_BX=argument;argument=ES_W(_BX,TYPE_TARGET);}
        _BX=argument;_ES=TYPE_POOL;_BX=ES_W(_BX,TYPE_KIND);
        if(!((unsigned int)EXPR_FLAGS[_BX]&KF_STRUCT) && count>1) {
            _ES=FORMAL_POOL_SEG;_SI=ES_W(_SI,FORMAL_NEXT);argument=ES_W(_SI,FORMAL_TYPE);
            _BX=argument;_ES=TYPE_POOL;_BX=ES_W(_BX,TYPE_KIND);
            if(EXPR_FLAGS[_BX]&KF_PTR_OR_SEG) {_BX=argument;argument=ES_W(_BX,TYPE_TARGET);}
        }
        _BX=argument;_ES=TYPE_POOL;_BX=ES_W(_BX,TYPE_KIND);
        if(!((unsigned int)EXPR_FLAGS[_BX]&KF_STRUCT)) REPORT_DIAGNOSTIC(MSG_MUST_MEMBER_FUNCTION,FORMAT_SYMBOL(record),0L);
    }
}

extern unsigned int far pascal LOOKUP_NAME(unsigned int);
extern unsigned int far pascal FIND_MEMBER_BY_NAME(unsigned int,unsigned int);
extern char far * far pascal FORMAT_MEMBER_NAME(unsigned int,unsigned int,unsigned int,unsigned int);
extern long far pascal FORMAT_TYPE(unsigned int);
extern void far pascal REPORT_DIAGNOSTIC(unsigned int,char far *,long);
extern unsigned char far pascal TYPES_COMPATIBLE(unsigned int,unsigned int,unsigned int);
extern void far pascal ADD_THIS_PARAMETER(unsigned int,unsigned int);
extern void far pascal DECLARE_FUNCTION(unsigned int,unsigned int,unsigned int,unsigned int,unsigned int far *,unsigned char far *);

/* ---- TBIND (listing ovr_1cce_8758:80A0) ---- */
/* TYPE_BUILD: finds the member function of class scope that the out-of-class
   definition X::name with function type type defines; kind is the special kind (3
   constructor when name is the class name, which is then replaced by the constructor
   name CTOR_NAME). Looks for an overload with a compatible type, then again
   after adding the this parameter. The member's type is replaced by the new one
   (merging defaults). When none matches, MSG_NOT_MEMBER is reported and a new member
   function symbol is declared anyway (DECLARE_FUNCTION), so parsing can go on. Uses
   symbol record 0's type word as the search sentinel. */
/* 1.01: no DDVT search; scope is read from the stack and member is kept in DI. */
unsigned int far pascal TYPE_BUILD(unsigned int scope,unsigned int type,unsigned int name,unsigned int kind)
{
    unsigned int previous, result;
    register unsigned int member;
    unsigned char flag;
    _SI = type;
    result = LOOKUP_NAME(name);
    if (result && (AT_B(SYMBOL_POOL_SEG,result+SYM_STORAGE_CLASS) >> 3) == SC_TAG && AT_W(SYMBOL_POOL_SEG,result+SYM_TYPE) == scope) {
        kind = FK_CTOR;
        name = CTOR_NAME;
    }
    member = FIND_MEMBER_BY_NAME(name,scope);
    result = 0;
    if (!member) {
missing:
        REPORT_DIAGNOSTIC(MSG_NOT_MEMBER,FORMAT_MEMBER_NAME(name,kind,_SI,scope),FORMAT_TYPE(scope));
        goto finish;
    }
    if ((AT_B(MEMBER_SEGMENT,member+4) & MBF_KIND) == MBK_FUNCTION) {
        result = AT_W(MEMBER_SEGMENT,member+6);
        AT_W(SYMBOL_POOL_SEG,SYM_TYPE) = _SI;
        while (!TYPES_COMPATIBLE(_SI,AT_W(SYMBOL_POOL_SEG,result+SYM_TYPE),1))
            result = AT_W(SYMBOL_POOL_SEG,result+SYM_NEXT_OVERLOAD);
        if (!result) {
            ADD_THIS_PARAMETER(scope,_SI);
            result = AT_W(MEMBER_SEGMENT,member+6);
            AT_W(SYMBOL_POOL_SEG,SYM_TYPE) = _SI;
            while (!TYPES_COMPATIBLE(_SI,AT_W(SYMBOL_POOL_SEG,result+SYM_TYPE),1))
                result = AT_W(SYMBOL_POOL_SEG,result+SYM_NEXT_OVERLOAD);
        }
    } else result = 0;
    if (!result) goto missing;
    if (AT_W(SYMBOL_POOL_SEG,result+SYM_TYPE) != _SI) {
        previous = AT_W(SYMBOL_POOL_SEG,result+SYM_TYPE);
        AT_W(SYMBOL_POOL_SEG,result+SYM_TYPE) = _SI;
        BCC_TYPE_LINK(_SI,previous);
    }
finish:
    if (!result) {
        DECLARE_FUNCTION(_SI,name,kind,TOK_EXTERN,&result,&flag);
        AT_W(SYMBOL_POOL_SEG,result+SYM_OWNER_CLASS) = AT_W(TYPE_POOL,scope+TAG_SYMBOL);
        AT_B(SYMBOL_POOL_SEG,result+SYM_FLAGS) |= SYF_MEMBER;
        AT_B(SYMBOL_POOL_SEG,result+SYM_FUNC_FLAGS) |= 1;    /* 1.01: a byte */
    }
    return result;
}

extern unsigned int far pascal LOOKUP_NAME(unsigned int);
extern void far pascal ADD_HIDDEN_PARAMETER(unsigned int, unsigned int);

/* ---- TNORM (listing ovr_1cce_8758:82D2) ---- */
/* BCC_TYPE_NORMALIZE: prepares the type node of member function owner of class
   current before its definition: sets CURRENT_CLASS_TYPE, recognizes a constructor (a
   name equal to the class name; *kind becomes 3), gives constructors a result type of
   pointer to the class (they return this) and the hidden virtual-base flag (0x73) when
   the class has virtual bases, and destructors a void result and the hidden flags
   parameter (0x69). flag 0 (probably: a return type was written) is an error for
   both. */
void far pascal BCC_TYPE_NORMALIZE(unsigned int current, unsigned int node, unsigned int owner, unsigned int far *kind, unsigned char flag)
{
    register unsigned int outer;
    CURRENT_CLASS_TYPE = current;
    if (*kind == 0) {
      outer = LOOKUP_NAME(owner);
      if (outer != 0 &&
        (*(unsigned char far *)MK_FP(SYMBOL_POOL_SEG, outer + SYM_STORAGE_CLASS) >> 3) == SC_TAG &&
        *(unsigned int far *)MK_FP(SYMBOL_POOL_SEG, outer + SYM_TYPE) == CURRENT_CLASS_TYPE)
        *kind = FK_CTOR;
    }
    if (*kind == FK_CTOR) {
        /* 1.01: the class flags are a byte of the class's own type record */
        if (*(unsigned char far *)MK_FP(TYPE_POOL, current + TAG_CLASS_FLAGS) & TAGF_VIRTUAL_BASES)
            ADD_HIDDEN_PARAMETER(node, TOK_VIRTUAL);
        if (!flag)
            REPORT_NAME_DIAGNOSTIC(MSG_CONSTRUCTOR_CANNOT, owner);
        *(unsigned int far *)MK_FP(TYPE_POOL, node + TYPE_TARGET) = MAKE_POINTER_TYPE(CURRENT_CLASS_TYPE, 0, 0);
    } else if (*kind == FK_DTOR) {
        if (!flag)
            REPORT_NAME_DIAGNOSTIC(MSG_DESTRUCTOR_CANNOT_HAVE, owner);
        *(unsigned int far *)MK_FP(TYPE_POOL, node + TYPE_TARGET) = VOID_TYPE;
        ADD_HIDDEN_PARAMETER(node, TOK_DELETE);
    }
}
