/* target: ovr086_C33UNIT */
/* opts: -mm -G- -O -Z -p -Y -y -a */
/* Role: diagnostics: spells types, symbols, members, operators and call signatures as text
   for messages. Entry points: FORMAT_CALL_SIGNATURE, FORMAT_SYMBOL, FORMAT_MEMBER,
   SPELL_SYMBOL_WITH_TYPE, CLASS_NAME_OF_TYPE, FORMAT_SPECIAL_MEMBER, FORMAT_TYPE,
   REQUIRED_TYPE_TEXT (+2 more). Map of all sources: docs/SOURCE-MAP.md. */
#include <dos.h>
#include "TYPESPEL.H"
#include "FIELDS.H"
#include "SYMKIND.H"
#include "TOKEN.H"
#include "POOL.H"
#include "FIELDS.H"
/* Overview: turns types and symbols into readable text for message arguments, such as
   "int far *", "X::f(int,char *) const" or "operator =". Used by the parser and the C++
   code when a message names a type or a function.
   Every public FORMAT_* function appends its text to DIAG_NAME_BUFFER (shared with
   DIAG.C; its text is the memory of BCC_DEBUG_NAME), adds a 0 and returns a far pointer
   to where its text starts. Several texts can thus be built for one message; the buffer
   is emptied after the message is printed (REPORT_DIAGNOSTIC_AT). Some return the
   pointer as a long, the form REPORT_DIAGNOSTIC takes its arguments in. Text beyond
   511 bytes is dropped.
   The work is done by APPEND_TYPE_SPELLING, which spells a type recursively, and
   APPEND_PARAM_LIST and APPEND_FUNCTION_NAME. Records are read with raw offsets through
   the macros below. The ones used here, with their FIELDS.H names:
   (1.01: these are 1.01's offsets, 2.0's in brackets. 1.01 has no tag body pool: the
   tag symbol and class flags are in the struct's own type record, read straight from
   it, so 2.0's LINK macro is gone.)
   type: 2 [0] TYPE_KIND, 4 [2] TYPE_ATTRS (1 const, 2 volatile, 0x20 reference), 6 [3]
   TYPE_MEMBER_CLASS, 0x0C [5] TYPE_TAG_BODY, 8 [7] TYPE_TARGET, 0x0A [9] TYPE_PARAMS
   or TYPE_ARRAY_COUNT, 0x0D [12] TYPE_FUNC_FLAGS (1 far, 4 ellipsis, 8 no prototype),
   0x0E [13] TYPE_PTR_MODE (11 member pointer), 0x0E TAG_SYMBOL [tag body 6],
   0x20 TAG_CLASS_FLAGS (a byte; 4 virtual bases) [tag body 24, a word];
   symbol: 0 SYM_OWNER_CLASS, 2 SYM_NAME, 4 SYM_TYPE, 6 SYM_FLAGS (0x10 member),
   7 SYM_STORAGE_CLASS (class 11 in bits 3-7 = a tag name, 9 probably typedef),
   0x0E [15] SYM_FUNC_KIND;
   member: 2 MEMB_NAME, 4 MEMB_FLAGS, 6 MEMB_VALUE, 10 MEMB_CLASS; formal (PARAM): 0
   FORMAL_NEXT, 2 FORMAL_TYPE; expression: 8 EXPR_TYPE, 10 EXPR_LEFT, 12 EXPR_RIGHT,
   14 EXPR_SCOPE_CLASS.
   Type kinds are those of KIND.H (13..16 pointers, 17 array, 18 function, 19 struct,
   20 union, 21 enum); C33_TYPE_NAMES holds the word for each kind. CPP_MODE is
   the C++ mode flag: in C, "struct", "union", "enum" and "void" are spelled as C needs. */
#define NAME(n) (*(struct C33Name far *)MK_FP(NAME_POOL_SEG,(n)))

/* 0000: bounded append consumes a BYTE and advances the actual WORD count. */
/* Appends one byte to out; bytes past 511 are dropped. */
static void near pascal APPEND_CHAR(unsigned char value,struct C33Buffer far *out)
{
    if(out->count<511)
        out->text[out->count++]=value;
}
/* 0022: the source FAR pointer advances even when the destination is full. */
/* Appends a 0-terminated text (without the 0). */
static void near pascal APPEND_TEXT(char far *text,struct C33Buffer far *out)
{
    unsigned char value;
    while((value=*text++)!=0)
        APPEND_CHAR(value,out);
}
/* 004E: name offset plus a NEAR pointer to a segment WORD, not a FAR text field. */
/* Appends the name of symbol, if it has one. */
static void near pascal APPEND_SYMBOL_NAME(register unsigned int symbol,struct C33Buffer far *out)
{
    union C33NameRef reference;
    char far *text;
    unsigned char value;
    if(symbol && SYM_W(symbol,SYM_NAME)) {
        reference.raw=*(char far * far *)MK_FP(NAME_POOL_SEG,SYM_W(symbol,SYM_NAME)+NAME_TEXT_OFFSET);
        text=MK_FP(*reference.parts.segment,reference.parts.offset);
        while((value=*text++)!=0)
            APPEND_CHAR(value,out);
    }
}
/* 00B0: preserve the optional two parameter-list skips and the native varargs flag. */
/* Appends "(t1,t2,...)" for function type type. For a C++ member function (it has a
   class, TYPE_MEMBER_CLASS) the first parameter is the hidden this and is left out;
   skip set leaves out one more (the extra hidden parameter of a constructor of a class
   with virtual bases). A function without prototype (flag 8) shows "()"; an empty
   prototyped list shows "(void)" in C and "()" in C++; flag 4 adds "...". */
static void near pascal APPEND_PARAM_LIST(unsigned int type,unsigned char skip,
    struct C33Buffer far *out)
{
    register unsigned int parameter;
    APPEND_CHAR('(',out);
    parameter=TYPE_W(type,TYPE_PARAMS);
    if(CPP_MODE && TYPE_W(type,TYPE_MEMBER_CLASS)) {
        parameter=FORMAL_W(parameter,FORMAL_NEXT);
        if(skip)
            parameter=FORMAL_W(parameter,FORMAL_NEXT);
    }
    if(!(TYPE_B(type,TYPE_FUNC_FLAGS)&FF_NO_PROTOTYPE)) {
        if(!parameter && !(TYPE_B(type,TYPE_FUNC_FLAGS)&FF_ELLIPSIS)) {
            if(!CPP_MODE)
                APPEND_TEXT(STR_VOID,out);
        } else
            while(parameter) {
                APPEND_TYPE_SPELLING(FORMAL_W(parameter,FORMAL_TYPE),out);
                parameter=FORMAL_W(parameter,FORMAL_NEXT);
                if(parameter || (TYPE_B(type,TYPE_FUNC_FLAGS)&FF_ELLIPSIS))
                    APPEND_CHAR(',',out);
            }
    }
    if(TYPE_B(type,TYPE_FUNC_FLAGS)&FF_ELLIPSIS)
        APPEND_TEXT(STR_DOT_DOT_DOT,out);
    APPEND_CHAR(')',out);
}
/* 0185: complete recursive type formatter, including pointer/function qualifiers. */
/* Appends the spelling of type: qualifiers, then by kind: enum/struct/union tag names,
   pointers ("int near *", function pointers as "int (far *)(int)", member pointers as
   "int (near X::*)()" with "pascal" when needed), references with '&', arrays with their
   count, functions with their parameters, and plain kinds by name. 0 is spelled "?". */
static void near pascal APPEND_TYPE_SPELLING(register unsigned int type,struct C33Buffer far *out)
{
    register unsigned int function;
    unsigned char member_pointer;
    if(!type) {
        APPEND_CHAR('?',out);
        return;
    }
    /* Leading const/volatile, except for kinds with EXPR_FLAGS bit 0x14 (probably the
       pointer kinds, whose qualifiers are written after the '*' below). */
    if(!(EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG)) {
        if(TYPE_B(type,TYPE_ATTRS)&TA_CONST)
            APPEND_TEXT(STR_CONST,out);
        if(TYPE_B(type,TYPE_ATTRS)&TA_VOLATILE)
            APPEND_TEXT(STR_VOLATILE,out);
    }
    switch(TYPE_W(type,TYPE_KIND)) {
    case TK_ENUM:
        if(!CPP_MODE)
            APPEND_TEXT(STR_ENUM,out);
        if((SYM_B(TAG_W(type,TAG_SYMBOL),SYM_STORAGE_CLASS)>>3)==SC_TAG)
            APPEND_SYMBOL_NAME(TAG_W(type,TAG_SYMBOL),out);
        else if(CPP_MODE)
            APPEND_TEXT(STR_ENUM_2,out);
        break;
    case TK_NEAR_PTR:
    case TK_SEG_PTR:
    case TK_FAR_PTR:
    case TK_HUGE_PTR:
            /* Pointer to function: result type, "(", then "far X::" for a member
               pointer or the pointer word, then "*)" and the parameter list. */
        if(TYPE_W(TYPE_W(type,TYPE_TARGET),TYPE_KIND)==TK_FUNCTION) {
            function=TYPE_W(type,TYPE_TARGET);
            member_pointer=CPP_MODE && TYPE_SC(type,TYPE_PTR_MODE)==PTM_MEMBER;
            APPEND_TYPE_SPELLING(TYPE_W(function,TYPE_TARGET),out);
            APPEND_CHAR('(',out);
            if(member_pointer) {
                APPEND_TEXT((TYPE_B(function,TYPE_FUNC_FLAGS)&FF_FAR)?STR_FAR:STR_NEAR,out);
                APPEND_TYPE_SPELLING(TYPE_W(function,TYPE_MEMBER_CLASS),out);
                APPEND_TEXT(STR_COLON_COLON,out);
            } else
                APPEND_TEXT(C33_TYPE_NAMES[TYPE_W(type,TYPE_KIND)],out);
            /* 1.01: no "pascal" for a pascal function (no test of the calling
               convention before "*)" in TCC.EXE). */
            APPEND_TEXT(STR_STAR_RPAREN,out);
            APPEND_PARAM_LIST(function,0,out);
        } else {
            APPEND_TYPE_SPELLING(TYPE_W(type,TYPE_TARGET),out);
            APPEND_CHAR(' ',out);
            if(CPP_MODE && TYPE_W(TYPE_W(type,TYPE_TARGET),TYPE_MEMBER_CLASS)) {
                APPEND_TYPE_SPELLING(TYPE_W(TYPE_W(type,TYPE_TARGET),TYPE_MEMBER_CLASS),out);
                APPEND_TEXT(STR_COLON_COLON,out);
            } else
                APPEND_TEXT(C33_TYPE_NAMES[TYPE_W(type,TYPE_KIND)],out);
                /* A near pointer with mode 1..3 gets its qualifier word from
                   C33_POINTER_QUALIFIERS. */
            if(TYPE_W(type,TYPE_KIND)==TK_NEAR_PTR && TYPE_SC(type,TYPE_PTR_MODE)!=0 && TYPE_SC(type,TYPE_PTR_MODE)<PTM_DS)
                APPEND_TEXT(C33_POINTER_QUALIFIERS[TYPE_SC(type,TYPE_PTR_MODE)],out);
            APPEND_CHAR((TYPE_B(type,TYPE_ATTRS)&TA_REFERENCE)?'&':'*',out);
        }
        if(TYPE_B(type,TYPE_ATTRS)&TA_CONST)
            APPEND_TEXT(STR_CONST_2,out);
        if(TYPE_B(type,TYPE_ATTRS)&TA_VOLATILE)
            APPEND_TEXT(STR_VOLATILE_2,out);
        break;
    case TK_ARRAY:
        APPEND_TYPE_SPELLING(TYPE_W(type,TYPE_TARGET),out);
        APPEND_CHAR('[',out);
            /* An array with attribute 0x20 is printed as "[]", probably one of unknown size. */
        if(!(TYPE_B(type,TYPE_ATTRS)&TA_DIM_EXPR))
            APPEND_DECIMAL((unsigned long)TYPE_L(type,TYPE_ARRAY_COUNT),out);
        APPEND_CHAR(']',out);
        break;
    case TK_STRUCT:
    case TK_UNION:
        type=TYPE_W(type,TYPE_TAG_BODY); /* 1.01: through TYPE_TAG_BODY (mov si,[es:si+0Ch]) */
        if(!CPP_MODE)
            APPEND_TEXT(C33_TYPE_NAMES[TYPE_W(type,TYPE_KIND)],out);
        if((SYM_B(TAG_W(type,TAG_SYMBOL),SYM_STORAGE_CLASS)>>3)==SC_TAG)
            APPEND_SYMBOL_NAME(TAG_W(type,TAG_SYMBOL),out);
        else if(CPP_MODE)
            APPEND_TEXT(TYPE_W(type,TYPE_KIND)==TK_STRUCT?STR_STRUCT:STR_UNION,out);
        break;
    case TK_FUNCTION:
        APPEND_TYPE_SPELLING(TYPE_W(type,TYPE_TARGET),out);
        APPEND_PARAM_LIST(type,0,out);
        break;
    default:
        APPEND_TEXT(C33_TYPE_NAMES[TYPE_W(type,TYPE_KIND)],out);
        break;
    }
}
/* 0552: operator/constructor/destructor spelling and actual hidden-object flag. */
/* Appends the name of a function symbol. In C++ the class owner (or the symbol's own
   class when it is a member) comes first as "X::". Then by SYM_FUNC_KIND: 0 the plain
   name, 1 "operator " and the name, 2 "operator " and the result type (a conversion
   operator), 3 the class name (constructor; *skip is set when the class has virtual
   bases, so callers drop the extra hidden argument), 4 "~" and the class name. Typedef
   symbols (class 9) and non-functions just give their name. Note that FIELDS.H describes
   SYM_FUNC_KIND as 1 ordinary, 2 conversion, 3 constructor, 4 destructor; this switch
   treats 0 as ordinary and 1 as an operator function. */
static void near pascal APPEND_FUNCTION_NAME(register unsigned int symbol,register unsigned int owner,
    unsigned char far *skip,struct C33Buffer far *out)
{
    *skip=0;
    if(CPP_MODE) {
        if(!owner && (SYM_B(symbol,SYM_FLAGS)&SYF_MEMBER))
            owner=SYM_W(SYM_W(symbol,SYM_OWNER_CLASS),SYM_TYPE);
        if(owner) {
            APPEND_SYMBOL_NAME(TAG_W(owner,TAG_SYMBOL),out);
            APPEND_TEXT(STR_COLON_COLON,out);
        }
        if((SYM_B(symbol,SYM_STORAGE_CLASS)>>3)==SC_CONSTANT || TYPE_W(SYM_W(symbol,SYM_TYPE),TYPE_KIND)!=TK_FUNCTION) {
            APPEND_SYMBOL_NAME(symbol,out);
            return;
        }
        switch(SYM_W(symbol,SYM_FUNC_KIND)) {
        case 0:
            APPEND_SYMBOL_NAME(symbol,out);
            return;
        case FK_OPERATOR:
            APPEND_TEXT(STR_OPERATOR_3,out);
            break;
        case FK_CONVERSION:
            APPEND_TEXT(STR_OPERATOR_3,out);
            APPEND_TYPE_SPELLING(TYPE_W(SYM_W(symbol,SYM_TYPE),TYPE_TARGET),out);
            return;
        case FK_CTOR:
            *skip=(TYPE_B(owner,TAG_CLASS_FLAGS)&TAGF_VIRTUAL_BASES)!=0;
            APPEND_SYMBOL_NAME(TAG_W(owner,TAG_SYMBOL),out);
            return;
        case FK_DTOR:
            APPEND_CHAR('~',out);
            APPEND_SYMBOL_NAME(TAG_W(owner,TAG_SYMBOL),out);
            return;
        default:
            return;
        }
    }
    APPEND_SYMBOL_NAME(symbol,out);
}
/* 0684: print call-argument types after the original implicit-argument removals. */
/* Spells a call as written: the called function's name and the types of the actual
   arguments, "f(int,char *)", for messages such as "could not find a match". expression
   is the call node: its left operand is the function node (whose left is the symbol and
   whose EXPR_SCOPE_CLASS, if set, replaces owner), its right operand the argument list
   (each list node: next in EXPR_LEFT, the argument in EXPR_RIGHT). For a member call
   the hidden this argument (and the virtual-base argument of a constructor) is skipped;
   for a destructor no arguments are shown. */
char far * far pascal FORMAT_CALL_SIGNATURE(unsigned int expression,unsigned int owner)
{
    register unsigned int argument;
    unsigned char skip;
    char far *start;
    start=BCC_DEBUG_NAME+DIAG_NAME_BUFFER.count;
    /* 1.01: no EXPR_SCOPE_CLASS override of owner (2.0's first test). */
    APPEND_FUNCTION_NAME(EXPR_W(EXPR_W(expression,EXPR_LEFT),EXPR_LEFT),owner,&skip,&DIAG_NAME_BUFFER);
    APPEND_CHAR('(',&DIAG_NAME_BUFFER);
    if(!CPP_MODE || SYM_W(EXPR_W(EXPR_W(expression,EXPR_LEFT),EXPR_LEFT),SYM_FUNC_KIND)!=FK_DTOR) {
        argument=EXPR_W(expression,EXPR_RIGHT);
        if(CPP_MODE && owner) {
            if(argument)
                argument=EXPR_W(argument,EXPR_LEFT);
            if(skip && argument)
                argument=EXPR_W(argument,EXPR_LEFT);
        }
        while(argument) {
            APPEND_TYPE_SPELLING(EXPR_W(EXPR_W(argument,EXPR_RIGHT),EXPR_TYPE),&DIAG_NAME_BUFFER);
            argument=EXPR_W(argument,EXPR_LEFT);
            if(argument)
                APPEND_CHAR(',',&DIAG_NAME_BUFFER);
        }
    }
    APPEND_CHAR(')',&DIAG_NAME_BUFFER);
    APPEND_CHAR(0,&DIAG_NAME_BUFFER);
    return start;
}
/* 0780: append one complete symbol spelling and return its borrowed buffer slice. */
/* Spells symbol: "name", or in C++ for a function "X::name(params) const". */
char far * far pascal FORMAT_SYMBOL(register unsigned int symbol)
{
    char far *start;
    unsigned char skip;
    unsigned int owner;
    start=BCC_DEBUG_NAME+DIAG_NAME_BUFFER.count;
    owner=(SYM_B(symbol,SYM_FLAGS)&SYF_MEMBER)?SYM_W(SYM_W(symbol,SYM_OWNER_CLASS),SYM_TYPE):0;
    APPEND_FUNCTION_NAME(symbol,owner,&skip,&DIAG_NAME_BUFFER);
    if(CPP_MODE && TYPE_W(SYM_W(symbol,SYM_TYPE),TYPE_KIND)==TK_FUNCTION) {
        if(SYM_W(symbol,SYM_FUNC_KIND)==FK_DTOR)
            APPEND_TEXT(STR_LPAREN_RPAREN,&DIAG_NAME_BUFFER);
        else
            APPEND_PARAM_LIST(SYM_W(symbol,SYM_TYPE),skip,&DIAG_NAME_BUFFER);
        if(TYPE_B(SYM_W(symbol,SYM_TYPE),TYPE_ATTRS)&TA_CONST)
            APPEND_TEXT(STR_CONST_3,&DIAG_NAME_BUFFER);
        if(TYPE_B(SYM_W(symbol,SYM_TYPE),TYPE_ATTRS)&TA_VOLATILE)
            APPEND_TEXT(STR_VOLATILE_3,&DIAG_NAME_BUFFER);
    }
    APPEND_CHAR(0,&DIAG_NAME_BUFFER);
    return start;
}
/* 0862: actual member-kind closure is0..3; cases2/3 delegate to the symbol printer. */
/* Spells a class member as "X::name". Static members and member functions (kinds 2 and
   3 in MEMB_FLAGS) are spelled through their symbol (FORMAT_SYMBOL). */
long far pascal FORMAT_MEMBER(register unsigned int member)
{
    char far *start;
    union C33NameRef reference;
    char far *text;
    unsigned char value;
    register unsigned int type;
    start=BCC_DEBUG_NAME+DIAG_NAME_BUFFER.count;
    switch(MEMBER_B(member,MEMB_FLAGS)&MBF_KIND) {
    case MBK_STATIC:
    case MBK_FUNCTION:
        return (long)FORMAT_SYMBOL(MEMBER_W(member,MEMB_VALUE));
    case MBK_FIELD:
        type=MEMBER_W(member,MEMB_CLASS);
        break;
    case MBK_ENUMERATOR:
        type=MEMBER_W(member,MEMB_CLASS);
        break;
    }
    APPEND_SYMBOL_NAME(TAG_W(type,TAG_SYMBOL),&DIAG_NAME_BUFFER);
    APPEND_TEXT(STR_COLON_COLON,&DIAG_NAME_BUFFER);
    reference.raw=*(char far * far *)MK_FP(NAME_POOL_SEG,MEMBER_W(member,MEMB_NAME)+NAME_TEXT_OFFSET);
    text=MK_FP(*reference.parts.segment,reference.parts.offset);
    while((value=*text++)!=0)
        APPEND_CHAR(value,&DIAG_NAME_BUFFER);
    APPEND_CHAR(0,&DIAG_NAME_BUFFER);
    return (long)start;
}
/* 0936: restore the real symbol type after formatting through the temporary override. */
/* Spells symbol as if its type were type (for example to show the other one of two
   clashing overloads), then puts the real type back. No expression is built. */
long far pascal SPELL_SYMBOL_WITH_TYPE(register unsigned int symbol,unsigned int type)
{
    unsigned int saved_type;
    char far *text;
    saved_type=SYM_W(symbol,SYM_TYPE);
    SYM_W(symbol,SYM_TYPE)=type;
    text=FORMAT_SYMBOL(symbol);
    SYM_W(symbol,SYM_TYPE)=saved_type;
    return (long)text;
}
/* The name of the class, struct, union or enum type type, as text. */
long far pascal CLASS_NAME_OF_TYPE(unsigned int type) /* 1.01: not register */
{
    return (long)SYMBOL_NAME_TEXT(TAG_W(type,TAG_SYMBOL));
}
/* 0996: common construction spelling; canonical LONG transports the FAR slice. */
/* Spells a compiler-generated special member of class type: kind 11 "X::operator=(...)",
   kind 6 the destructor "X::~X(...)", else the constructor "X::X(...)". reference set
   puts "X&" between the parentheses (copy constructor or assignment). */
long far pascal FORMAT_SPECIAL_MEMBER(unsigned int kind,unsigned int reference,unsigned int type)
{
    char far *start;
    register unsigned int symbol;
    start=BCC_DEBUG_NAME+DIAG_NAME_BUFFER.count;
    symbol=TAG_W(type,TAG_SYMBOL);
    APPEND_SYMBOL_NAME(symbol,&DIAG_NAME_BUFFER);
    APPEND_TEXT(STR_COLON_COLON,&DIAG_NAME_BUFFER);
    if(kind==TOK_ASSIGN)
        APPEND_TEXT(STR_OPERATOR_4,&DIAG_NAME_BUFFER);
    else {
        if(kind==TOK_DTOR)
            APPEND_CHAR('~',&DIAG_NAME_BUFFER);
        APPEND_SYMBOL_NAME(symbol,&DIAG_NAME_BUFFER);
    }
    APPEND_CHAR('(',&DIAG_NAME_BUFFER);
    if(reference) {
        APPEND_SYMBOL_NAME(symbol,&DIAG_NAME_BUFFER);
        APPEND_CHAR('&',&DIAG_NAME_BUFFER);
    }
    APPEND_CHAR(')',&DIAG_NAME_BUFFER);
    APPEND_CHAR(0,&DIAG_NAME_BUFFER);
    return (long)start;
}
/* Spells type alone, for example "unsigned int far *". */
long far pascal FORMAT_TYPE(unsigned int type)
{
    char far *start;
    start=BCC_DEBUG_NAME+DIAG_NAME_BUFFER.count;
    APPEND_TYPE_SPELLING(type,&DIAG_NAME_BUFFER);
    APPEND_CHAR(0,&DIAG_NAME_BUFFER);
    return (long)start;
}
/* 0A80: sparse semantic-category words are real CS switch keys. */
/* Text for messages saying what kind of type an operator needs: "an integral type",
   "a pointer type", ... by category code; anything else "a simple type". */
char far * far pascal REQUIRED_TYPE_TEXT(unsigned int category)
{
    switch(category) {
    case 1: return STR_AN_INTEGRAL_TYPE;
    case 20: return STR_A_POINTER_TYPE;
    case 7: return STR_A_SCALAR_TYPE;
    case 3: return STR_AN_ARITHMETIC_TYPE;
    default: return STR_A_SIMPLE_TYPE;
    }
}
/* The name of a linkage (SYM_LINKAGE): 1 "C++", 2 "C", 3 "Pascal"; others "C++". */
long far pascal LINKAGE_NAME(unsigned int language)
{
    switch(language) {
    case 1: return (long)(char far *)STR_C_3;
    case 2: return (long)(char far *)STR_C_4;
    case 3: return (long)(char far *)STR_PASCAL_2;
    }
    return (long)(char far *)STR_C_3;
}
/* 0B0A: operator/name formatting retains branch-specific null and argument cases. */
/* Spells a member name that may not have a symbol yet (for "not a member" and similar
   messages). kind as SYM_FUNC_KIND: 0 the name, 1 "operator " and the name, 2 "operator "
   and the target of type (or just "type conversion" when type is 0), 3 the class name
   of member_type (constructor), 4 "~" and that name. When type is a function type its
   parameter list follows. Returns 0 for an unknown kind. */
char far * far pascal FORMAT_MEMBER_NAME(register unsigned int name,unsigned int kind,
    register unsigned int type,unsigned int member_type) /* 1.01: type register too: it takes SI, name DI */
{
    char far *start;
    start=BCC_DEBUG_NAME+DIAG_NAME_BUFFER.count;
    switch(kind) {
    case 0:
append_name:
        APPEND_TEXT(MK_FP(*NAME(name).segment,NAME(name).offset),&DIAG_NAME_BUFFER);
        break;
    case FK_OPERATOR:
        APPEND_TEXT(STR_OPERATOR_3,&DIAG_NAME_BUFFER);
        goto append_name;
    case FK_CONVERSION:
        if(!type)
            return STR_TYPE_CONVERSION;
        APPEND_TEXT(STR_OPERATOR_3,&DIAG_NAME_BUFFER);
        APPEND_TYPE_SPELLING(TYPE_W(type,TYPE_TARGET),&DIAG_NAME_BUFFER);
        break;
    case FK_CTOR:
    case FK_DTOR:
        if(kind==FK_DTOR)
            APPEND_CHAR('~',&DIAG_NAME_BUFFER);
        APPEND_SYMBOL_NAME(TAG_W(member_type,TAG_SYMBOL),&DIAG_NAME_BUFFER);
        break;
    default:
        return 0;
    }
    if(type && TYPE_W(type,TYPE_KIND)==TK_FUNCTION)
        APPEND_PARAM_LIST(type,kind==FK_CTOR && (TYPE_B(member_type,TAG_CLASS_FLAGS)&TAGF_VIRTUAL_BASES),&DIAG_NAME_BUFFER);
    APPEND_CHAR(0,&DIAG_NAME_BUFFER);
    return start;
}
