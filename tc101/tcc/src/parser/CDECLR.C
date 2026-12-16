/* target: ovr131_C125UNIT */
/* Role: parser (C mode): declarators: parameter and abstract declarators, declarator trees,
   parameter lists, binding a declarator to its type, building function types. Entry points:
   BCC_STMT_DECL_NEW, PARSE_PARAM_DECLARATOR, PARSE_ABSTRACT_DECLARATOR, BCC_STMT_BEGIN,
   PARSE_PARAMETER_LIST, BCC_STMT_BIND_TYPE, IS_BARE_DECLARATOR, BUILD_FUNCTION_TYPE. Map of
   all sources: docs/SOURCE-MAP.md. */
/* Original CO04D (ovr_1d1a_9aac) 0000..0C79 as one source; PTRMOD (0C79..) is a separate file. */
/* opts: -mm -G -O -Z -p -Y -y -k- -a */
/* Overview: declarators in the C front end (COMPILE_C_SOURCE).  A
   declarator is parsed in two steps.  PARSE_DECLARATOR_TREE reads it into
   a small tree of temporary DCLR nodes in DECLARATOR_NODE_POOL_SEG (kind 0
   the name, 0x0D pointer, 0x11 array, 0x12 function), the outermost
   operator at the root, recording the modifiers found next to each part
   (near, far, huge, _cs ... _seg, cdecl, pascal, interrupt, _loadds,
   _saveregs, _export, from BCC_STMT_BEGIN).  BCC_STMT_BIND_TYPE then walks
   the tree from the root, applying each operator to the base type from
   the declaration specifiers ("int *a[3]": array of 3, of pointer, to int)
   and frees the nodes.  The three entry points differ in the name rule:
   BCC_STMT_DECL_NEW needs a name (level 1), PARSE_PARAM_DECLARATOR allows
   none (level 0), PARSE_ABSTRACT_DECLARATOR forbids one (level -1, type
   names in casts and sizeof).  The declared name is left in
   DECLARATOR_NAME with its line and file.
   Tokens come from the lexer through NEXT() as in STMTC.C.  The C storage
   classes used here: 6 parameter, 13 register (C_DECL_STORAGE_CLASS, set
   by the specifier parser in CDECL.C). */
#include <dos.h>
#include "BUILD.H"
#include "DATA.H"
#include "MSG.H"
#include "POOL.H"
#include "STRUCTS.H"
#include "FRONTEND.H"
#include "SYMKIND.H"
#include "TOKEN.H"

static unsigned int near pascal PARSE_DECLARATOR_TREE(unsigned int input,int level);

/* ---- STOVR83 (listing AAC0) ---- */
/* Parses a declarator that must have a name and returns its DCLR tree (0
   after an error).  input is passed on as permission for an old-style
   identifier list "f(a, b)" (nonzero at file level, probably).  Copies the
   name and its position to C_DECLARATOR_NAME and C_DECL_SOURCE_*. */
unsigned int far pascal BCC_STMT_DECL_NEW(unsigned int input)
{
    register unsigned int result=PARSE_DECLARATOR_TREE(input,1);
    if(!result) return 0;
    C_DECLARATOR_NAME=DECLARATOR_NAME;
    C_DECL_SOURCE_LINE=DECLARATOR_NAME_LINE;
    C_DECL_SOURCE_FILE=DECLARATOR_NAME_FILE;
    return result;
}

static unsigned int near pascal PARSE_DECLARATOR_TREE(unsigned int input,int level);

/* ---- STOVR84 (listing AAF1) ---- */
#include <dos.h>
/* Parses a parameter's declarator (name optional, left in PARAM_NAME). */
unsigned int far pascal PARSE_PARAM_DECLARATOR(void)
{
    register unsigned int result=PARSE_DECLARATOR_TREE(0,0);
    if(result==0) return 0;
    PARAM_NAME=DECLARATOR_NAME;
    return result;
}

static unsigned int near pascal PARSE_DECLARATOR_TREE(unsigned int input,int level);

/* ---- STOVR85 (listing AB11) ---- */
#include <dos.h>
/* Parses an abstract declarator (no name), for type names. */
unsigned int far pascal PARSE_ABSTRACT_DECLARATOR(void)
{
    return PARSE_DECLARATOR_TREE(0,-1);
}

extern unsigned int TOKEN_TYPE;
extern unsigned char  TOKEN_PUSHED_BACK;
extern void far cdecl REPORT_ERROR(unsigned int,...);
extern unsigned int far pascal LEX_NEXT_TOKEN(void);

/* ---- STOVR86 (listing AB20) ---- */
#define NEXT() (TOKEN_PUSHED_BACK ? (TOKEN_PUSHED_BACK=0,TOKEN_TYPE) : LEX_NEXT_TOKEN())
/* Reads any run of modifier keywords, adding them to flags, which is
   returned.  first is the calling convention (cdecl 1, pascal 2, 0x49 3,
   interrupt 4), second the distance or segment (_es 1, _cs 2, _ss 3, _ds
   4, _seg 7, near 8, far 9, huge 10), third a mask (_loadds 2, _saveregs
   0x10, _export 0x80).  Repeats and contradictions are "conflicting type
   modifiers" errors. */
struct C16Spec far pascal BCC_STMT_BEGIN(struct C16Spec flags)
{
    int second,first,mask;
    for(;;) {
        mask=first=second=0;
        switch(TOKEN_TYPE) {
        case TOK_CDECL:first=CC_CDECL;break;
        case TOK_PASCAL:first=CC_PASCAL;break;
        case TOK_INTERRUPT:first=CC_INTERRUPT;break;
        case 0x49:first=CC_REGISTER;break;
        case TOK_LOADDS:mask=FF_LOADS_DS;break;
        case TOK_EXPORT:mask=FF_EXPORT;break;
        case TOK_SAVEREGS:mask=FF_SAVES_REGS;break;
        case TOK_CS:second=MOD_CS;break;
        case TOK_DS:second=MOD_DS;break;
        case TOK_ES:second=MOD_ES;break;
        case TOK_SS:second=MOD_SS;break;
        case TOK_SEG:second=MOD_SEG;break;
        case TOK_NEAR:second=MOD_NEAR;break;
        case TOK_FAR:second=MOD_FAR;break;
        case TOK_HUGE:second=MOD_HUGE;break;
        default:
            if(flags.first!=0 && flags.second<=MOD_SS && flags.second>=MOD_CS) {
                flags.second=0;REPORT_ERROR(MSG_CONFLICTING_TYPE);
            }
            return flags;
        }
        if(mask&flags.third) REPORT_ERROR(MSG_CONFLICTING_TYPE);
        flags.third|=mask;
        if(first!=0) {
            if(flags.first!=0) REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags.first=first;
        }
        if(second!=0) {
            if(flags.second!=0) REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags.second=second;
        }
        if(flags.second==MOD_NEAR && flags.first==CC_INTERRUPT) {
            REPORT_ERROR(MSG_CONFLICTING_TYPE);flags.second=0;
        }
        NEXT();
        LOGICAL_LINE=CURRENT_LINE;
    }
}
#undef NEXT

/* ---- PARSE_DECLARATOR_TREE (listing ACA2) ---- */
#include <dos.h>

extern long  TOKEN_CONST_VALUE;
extern unsigned char PARAM_LIST_KIND;
extern struct C16Spec  C_DECL_MODIFIERS;
extern void far cdecl REPORT_FATAL(unsigned int);
extern void far cdecl REPORT_AND_SKIP(unsigned int,...);
extern unsigned int far pascal FLUSH_PENDING_POOL(void);
extern unsigned int far pascal PARSE_CONSTANT_EXPR(unsigned int);
extern struct C16Spec far pascal BCC_STMT_BEGIN(struct C16Spec);
extern unsigned int far pascal PARSE_PARAMETER_LIST(unsigned int);
static unsigned int near pascal PARSE_CV_QUALIFIERS(void);
static unsigned int near pascal NEW_DECLARATOR_NODE(unsigned int,long,unsigned int,unsigned int,unsigned char,struct C16Spec);
#define NEXT() (TOKEN_PUSHED_BACK ? (TOKEN_PUSHED_BACK=0,TOKEN_TYPE) : LEX_NEXT_TOKEN())
/* Parses one declarator into a DCLR tree, recursively for '*' and
   parentheses, then any number of () and [] suffixes; level is the name
   rule (see the file overview).  A pointer may be followed by const or
   volatile and by a string literal naming its base (kept in POOL_HASH by
   FLUSH_PENDING_POOL).  Array sizes must be positive constants. */
static unsigned int near pascal PARSE_DECLARATOR_TREE(unsigned int input,int level)
{
    int flags,array;
    struct C16Spec local;
    unsigned int second;
    unsigned int node;
    /* 1.01: no stack check (2.0's cmp sp,STACK_FLOOR is not in TCC.EXE) */
    local=BCC_STMT_BEGIN(C_DECL_MODIFIERS);
    C_DECL_MODIFIERS.second=0;C_DECL_MODIFIERS.first=0;C_DECL_MODIFIERS.third=0;
    if(TOKEN_TYPE==TOK_STAR) {
        NEXT();
        flags=PARSE_CV_QUALIFIERS();
        if(TOKEN_TYPE==TOK_STRING) {
            second=FLUSH_PENDING_POOL();
            NEXT();
        } else second=0;
        node=PARSE_DECLARATOR_TREE(input,level);
        if(!node) return 0;
        return NEW_DECLARATOR_NODE(TK_NEAR_PTR,0L,node,second,flags,local);
    }
    DECLARATOR_NAME=0;
    if(TOKEN_TYPE==TOK_LPAREN) {
        NEXT();
        if(TOKEN_TYPE!=TOK_RPAREN) {
            node=PARSE_DECLARATOR_TREE(input,level);
            if(!node) return 0;
        } else if(level<=0) {
            node=NEW_DECLARATOR_NODE(TK_FUNCTION,0L,0,0,0,local);
            local.first=0;local.second=0;
        } else {
            REPORT_AND_SKIP(MSG_NEED_IDENTIFIER,0L);
            return 0;
        }
        NEXT();
    } else {
        if(TOKEN_TYPE==TOK_IDENT && level>=0) {
            DECLARATOR_NAME=(unsigned int)TOKEN_CONST_VALUE;
            DECLARATOR_NAME_LINE=TOKEN_LINE;
            DECLARATOR_NAME_FILE=TOKEN_FILE_NODE;
            NEXT();
        } else if(level>0) {
            REPORT_AND_SKIP(MSG_NEED_IDENTIFIER,0L);
            return 0;
        }
        node=NEW_DECLARATOR_NODE(0,0L,0,0,0,local);
    }
    LOGICAL_LINE=CURRENT_LINE;
    if(TOKEN_TYPE!=TOK_LPAREN && TOKEN_TYPE!=TOK_LBRACKET && local.second!=0 && local.second!=MOD_NEAR && local.second!=MOD_HUGE && local.second!=MOD_FAR)
        REPORT_ERROR(MSG_CONFLICTING_TYPE);
    array=0;
    while(TOKEN_TYPE==TOK_LPAREN || TOKEN_TYPE==TOK_LBRACKET) {
        if(TOKEN_TYPE!=TOK_LBRACKET) {
            unsigned int size,scope,line,params;
            NEXT();
            size=DECLARATOR_NAME;scope=DECLARATOR_NAME_LINE;line=DECLARATOR_NAME_FILE;
            params=PARSE_PARAMETER_LIST(input);
            DECLARATOR_NAME=size;DECLARATOR_NAME_LINE=scope;DECLARATOR_NAME_FILE=line;
            if(PARAM_LIST_KIND==0) return 0;
            flags=0;
            if(PARAM_LIST_KIND==2) {
                input=0;params=0;flags=FF_NO_PROTOTYPE;
            } else if(PARAM_LIST_KIND==3) {
                if(local.first!=CC_CDECL && local.first!=0) REPORT_ERROR(MSG_CONFLICTING_TYPE);
                flags=FF_ELLIPSIS;
            }
            node=NEW_DECLARATOR_NODE(TK_FUNCTION,0L,node,params,flags,local);
        } else {
            unsigned int size;
            if(local.second==MOD_HUGE) {
                local.second=MOD_FAR;array=1;
            } else if(local.second!=0 && local.second!=MOD_NEAR && local.second!=MOD_FAR) REPORT_ERROR(MSG_CONFLICTING_TYPE);
            NEXT();
            if(TOKEN_TYPE!=TOK_RBRACKET) {
                size=DECLARATOR_NAME;
                if(!PARSE_CONSTANT_EXPR(1)) return 0;
                DECLARATOR_NAME=size;
                if(TOKEN_CONST_VALUE<=0) {
                    REPORT_ERROR(MSG_ARRAY_MUST_HAVE_LEAST);
                    TOKEN_CONST_VALUE=1;
                }
                node=NEW_DECLARATOR_NODE(TK_ARRAY,TOKEN_CONST_VALUE,node,0,array,local);
                TOKEN_PUSHED_BACK=1;
            } else node=NEW_DECLARATOR_NODE(TK_ARRAY,0L,node,0,array,local);
        }
        NEXT();
        LOGICAL_LINE=CURRENT_LINE;
    }
    return node;
}
#undef NEXT

/* ---- STOVR88 (listing B0A6) ---- */
#include <dos.h>
 extern unsigned int C_DECL_STORAGE_CLASS;
extern unsigned int far pascal CREATE_SCOPE(unsigned int);
extern int far pascal TOKEN_STARTS_TYPE(unsigned int);
extern unsigned int far pascal BCC_STMT_BUILD(void);
extern unsigned int far pascal PARSE_PARAM_DECLARATOR(void);
#define NEXT() (TOKEN_PUSHED_BACK ? (TOKEN_PUSHED_BACK=0,TOKEN_TYPE) : LEX_NEXT_TOKEN())
/* 1.01: the parameters always get their own scope (no LANGUAGE_MODE test), restored from
   the new scope cell's parent; no oldscope (TCC.EXE reads SCOPE_C_PARENT through SI). */
#define RESTORE_SCOPE() {C_DECL_SCOPE=SCOPE_W(newscope,SCOPE_C_PARENT);PARAM_SCOPE_MARK_AUX=0;PARAM_SCOPE_MARK=newscope;}
/* Parses what follows '(' in a function declarator, up to ')'.  Returns
   the parameter list (C_PARAM_POOL_SEG records) or 0, and sets
   PARAM_LIST_KIND: 0 error, 1 prototype, 2 no prototype ("()" or an
   old-style identifier list, kept in C_OLD_STYLE_PARAM_LIST; allowed only
   when input is nonzero), 3 prototype ending in "...".  A list that is
   just "void" becomes empty.  The parameters get their own scope while
   being parsed. */
unsigned int far pascal PARSE_PARAMETER_LIST(unsigned int input)
{
    /* 1.01: newscope (SI) and list (DI) are the register variables, type is on the stack */
    unsigned int decl,type,saved;
    register unsigned int newscope;
    register unsigned int list;
    saved=C_DECL_SYMBOL_FLAGS;
    if(TOKEN_TYPE==TOK_RPAREN) goto empty;
    if(TOKEN_STARTS_TYPE(TOKEN_TYPE)) {
        newscope=CREATE_SCOPE(C_DECL_SCOPE);C_DECL_SCOPE=newscope;
        list=0;
        for(;;) {
            type=BCC_STMT_BUILD();
            if(!type) {RESTORE_SCOPE();PARAM_LIST_KIND=0;return 0;}
            if(C_DECL_STORAGE_CLASS==0) C_DECL_STORAGE_CLASS=SC_PARAM;
            else if(C_DECL_STORAGE_CLASS!=SC_REGISTER) {
                REPORT_ERROR(MSG_STORAGE_CLASS_NOT_258,(char far *)STORAGE_CLASS_NAMES[C_DECL_STORAGE_CLASS]);
                C_DECL_STORAGE_CLASS=SC_PARAM;
            }
            if(TOKEN_TYPE!=TOK_COMMA && TOKEN_TYPE!=TOK_RPAREN) {
                decl=PARSE_PARAM_DECLARATOR();
                if(decl==0) {C_DECL_SYMBOL_FLAGS=saved;RESTORE_SCOPE();PARAM_LIST_KIND=0;return 0;}
                type=BCC_STMT_BIND_TYPE(decl,type);
            } else PARAM_NAME=0;
            C_DECL_SYMBOL_FLAGS=saved;
            list=BCC_STMT_ADD_FIELD(list,PARAM_NAME,type,C_DECL_STORAGE_CLASS);
            if(TOKEN_TYPE!=TOK_COMMA) {PARAM_LIST_KIND=1;break;}
            NEXT();
            if(TOKEN_TYPE==TOK_ELLIPSIS) {NEXT();PARAM_LIST_KIND=3;break;}
            if(TOKEN_STARTS_TYPE(TOKEN_TYPE)) continue;
            REPORT_AND_SKIP(TOKEN_TYPE==TOK_RPAREN?MSG_DECLARATION_WAS:MSG_EXPECTED_233,0L);
            RESTORE_SCOPE();PARAM_LIST_KIND=0;return 0;
        }
        RESTORE_SCOPE();
        if(TOKEN_TYPE!=TOK_RPAREN) {REPORT_AND_SKIP(MSG_EXPECTED_233,0L);PARAM_LIST_KIND=0;return 0;}
        /* 1.01: the C type record's kind byte, TYPE_C_KIND */
        if(list && TYPE_B(CPARM_W(list,CPARM_TYPE),TYPE_C_KIND)==TK_VOID && CPARM_W(list,CPARM_NEXT)==0 && CPARM_W(list,CPARM_NAME)==0) list=0;
        return list;
    }
    if(!input) {REPORT_AND_SKIP(MSG_PARAMETER_NAMES_ARE,0L);PARAM_LIST_KIND=0;return 0;}
    BCC_STMT_FUNCTION_NEAR();
    list=0;
    /* 1.01: an error clears C_DECL_SCOPE (2.0 restores the scope it saved first) */
    for(;;) {
        if(TOKEN_TYPE!=TOK_IDENT) {REPORT_AND_SKIP(MSG_EXPECTED_233,0L);C_DECL_SCOPE=0;PARAM_LIST_KIND=0;return 0;}
        list=BCC_STMT_ADD_FIELD(list,(unsigned int)TOKEN_CONST_VALUE,0,0);
        NEXT();
        if(TOKEN_TYPE==TOK_RPAREN) break;
        if(TOKEN_TYPE!=TOK_COMMA) {REPORT_AND_SKIP(MSG_EXPECTED_202,0L);C_DECL_SCOPE=0;PARAM_LIST_KIND=0;return 0;}
        NEXT();
    }
    C_OLD_STYLE_PARAM_LIST=list;
empty:
    PARAM_LIST_KIND=2;
    return 0;
}
#undef NEXT
#undef RESTORE_SCOPE

/* ---- STOVR89 (listing B384) ---- */
#define NEXT() (TOKEN_PUSHED_BACK ? (TOKEN_PUSHED_BACK=0,TOKEN_TYPE) : LEX_NEXT_TOKEN())
/* Reads const (1) and volatile (2) after a '*' and returns the flags. */
static unsigned int near pascal PARSE_CV_QUALIFIERS(void)
{
    register unsigned int flags=0;
    for(;;) {
        switch(TOKEN_TYPE) {
        case TOK_CONST:
            if(flags&TA_CONST) REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags|=TA_CONST;
            break;
        case TOK_VOLATILE:
            if(flags&TA_VOLATILE) REPORT_ERROR(MSG_CONFLICTING_TYPE);
            flags|=TA_VOLATILE;
            break;
        default:return flags;
        }
        NEXT();
    }
}
#undef NEXT

/* ---- STOVR90 (listing B3E2) ---- */
#include <dos.h>

extern unsigned int far pascal POOL_ALLOC_REUSE(unsigned int far *,unsigned int);
/* Allocates a 13-byte DCLR node: kind, array size value, inner node
   first, parameter list or pointer base second, flags (cv-qualifiers,
   function flags, or the huge-array mark) and the modifiers local. */
static unsigned int near pascal NEW_DECLARATOR_NODE(unsigned int kind,long value,unsigned int first,unsigned int second,unsigned char flags,struct C16Spec local)
{
    register unsigned int node=POOL_ALLOC_REUSE(&DECLARATOR_NODE_POOL_SEG,14); /* 1.01: 0Eh */
    DCLR_B(node,DCLR_KIND)=kind;
    DCLR_W(node,DCLR_PARAMS)=second;
    *(long far *)MK_FP(DECLARATOR_NODE_POOL_SEG,node+DCLR_ARRAY_SIZE)=value;
    DCLR_B(node,DCLR_FLAGS)=flags;
    DCLR_W(node,DCLR_CHILD)=first;
    *(struct C16Spec far *)MK_FP(DECLARATOR_NODE_POOL_SEG,node+DCLR_CALL_CONV)=local;
    return node;
}

/* ---- STOVR91 (listing B443) ---- */
#include <dos.h>
static void near pascal REPORT_TYPE_NOT_ALLOWED(void);
extern unsigned int far pascal BUILD_POINTER_TYPE(unsigned int,signed char,unsigned int,signed char);
extern unsigned int far pascal NEW_ARRAY_TYPE(long,unsigned int,unsigned int);
extern void far pascal POOL_FREE_ITEM(unsigned int far *,unsigned int);
/* Applies the DCLR tree input to the base type and returns the resulting
   type, freeing the nodes.  Modifiers written before a function's name
   ("int far f()") are moved from the inner node to the function.  The
   name node's modifiers are left in C_DECL_CALL_CONVENTION and
   C_DECL_DISTANCE for the declared object.  C_DECL_SYMBOL_FLAGS carries
   cv-qualifiers from one pointer level to the type built at the next. */
unsigned int far pascal BCC_STMT_BIND_TYPE(unsigned int input,unsigned int type)
{
    int second,flags,first,saved;
    register unsigned int node=input;
    register unsigned int child;
    C_DECL_CALL_CONVENTION=0;C_DECL_DISTANCE=0;
    while(node) {
        child=DCLR_W(node,DCLR_CHILD);
        if(DCLR_SC(node,DCLR_KIND)==TK_ARRAY) {
            /* 1.01: the C type record's kind byte, TYPE_C_KIND */
            if(TYPE_B(type,TYPE_C_KIND)==TK_FUNCTION || TYPE_B(type,TYPE_C_KIND)==TK_VOID) REPORT_TYPE_NOT_ALLOWED();
            if(TYPE_B(type,TYPE_C_KIND)==TK_ARRAY && TYPE_B(type,TYPE_C_BYTE9)!=0) DCLR_SC(node,DCLR_FLAGS)=1;
            type=NEW_ARRAY_TYPE(DCLR_L(node,DCLR_ARRAY_SIZE),type,DCLR_SC(node,DCLR_FLAGS));
        } else if(DCLR_SC(node,DCLR_KIND)==TK_FUNCTION) {
            second=DCLR_SC(node,DCLR_DISTANCE);first=DCLR_SC(node,DCLR_CALL_CONV);
            if(child) {
                if(second==0) second=DCLR_SC(child,DCLR_DISTANCE);
                if(DCLR_SC(node,DCLR_EXTRA_MODS)==0) {DCLR_SC(node,DCLR_EXTRA_MODS)=DCLR_SC(child,DCLR_EXTRA_MODS);DCLR_SC(child,DCLR_EXTRA_MODS)=0;}
                if(DCLR_SC(child,DCLR_KIND)==TK_NEAR_PTR) {
                    if(DCLR_SC(child,DCLR_DISTANCE)==0) DCLR_SC(child,DCLR_DISTANCE)=second;
                } else {
                    if(DCLR_SC(child,DCLR_DISTANCE)!=second) REPORT_ERROR(MSG_CONFLICTING_TYPE);
                    DCLR_SC(child,DCLR_DISTANCE)=0;
                }
                if(first==0) first=DCLR_SC(child,DCLR_CALL_CONV);
                DCLR_SC(child,DCLR_CALL_CONV)=0;
            }
            flags=(signed char)(DCLR_SC(node,DCLR_FLAGS)|DCLR_SC(node,DCLR_EXTRA_MODS));
            switch(second) {
            case MOD_NEAR:flags|=FF_NEAR;break;
            case MOD_FAR:flags|=FF_FAR;break;
            case MOD_HUGE:flags|=FF_FAR_LOADS_DS;break;
            }
            type=BUILD_FUNCTION_TYPE(type,DCLR_W(node,DCLR_PARAMS),(unsigned char)first,(signed char)flags);
            C_DECL_SYMBOL_FLAGS=0;
        } else if(DCLR_SC(node,DCLR_KIND)==TK_NEAR_PTR) {
            if(child && DCLR_SC(child,DCLR_KIND)==0 && DCLR_SC(child,DCLR_CALL_CONV)==0) {
                DCLR_SC(child,DCLR_CALL_CONV)=DCLR_SC(node,DCLR_CALL_CONV);DCLR_SC(node,DCLR_CALL_CONV)=0;
            }
            if(DCLR_SC(node,DCLR_CALL_CONV)!=0 || DCLR_SC(node,DCLR_EXTRA_MODS)!=0) REPORT_ERROR(MSG_CONFLICTING_TYPE);
            second=DCLR_SC(node,DCLR_FLAGS);
            saved=C_DECL_SYMBOL_FLAGS;
            type=BUILD_POINTER_TYPE(type,(signed char)saved,DCLR_W(node,DCLR_PTR_BASE),(signed char)DCLR_SC(node,DCLR_DISTANCE));
            C_DECL_SYMBOL_FLAGS=second;
        } else {
            C_DECL_CALL_CONVENTION=DCLR_SC(node,DCLR_CALL_CONV);
            if(DCLR_SC(node,DCLR_DISTANCE)==MOD_FAR || DCLR_SC(node,DCLR_DISTANCE)==MOD_HUGE) C_DECL_DISTANCE=MOD_FAR;
            else if(DCLR_SC(node,DCLR_DISTANCE)==MOD_NEAR) C_DECL_DISTANCE=MOD_NEAR;
        }
        POOL_FREE_ITEM(&DECLARATOR_NODE_POOL_SEG,node);
        node=child;
    }
    return type;
}

/* ---- STOVR92 (listing B680) ---- */
/* Reports "not an allowed type" (an array of functions, a function
   returning an array, and so on). */
static void near pascal REPORT_TYPE_NOT_ALLOWED(void)
{
    REPORT_ERROR(MSG_NOT_ALLOWED_TYPE);
}

/* ---- STOVR93 (listing B68C) ---- */
#include <dos.h>
/* Nonzero if the DCLR tree is just a name (kind 0). */
int far pascal IS_BARE_DECLARATOR(unsigned int node)
{
    /* 1.01: node is not a register parameter (TCC.EXE reads it into BX) */
    return *(unsigned char far *)MK_FP(DECLARATOR_NODE_POOL_SEG,node)==0;
}

/* ---- STOVR94 (listing B6A9) ---- */
#include <dos.h>
extern signed char  OPTION_CALLING_CONVENTION;
extern unsigned char  OPTION_MEMORY_MODEL,MODEL_FAR_CODE;
/* Builds the type "function returning node" with parameter list value.
   mode is the calling convention (0 means the default from the -p option,
   OPTION_CALLING_CONVENTION); an interrupt function (4) is always far
   (flags 3).  Without an explicit distance (flags 0x40 near, 1 far, 3
   huge) the memory model decides.  A function may not return an array or
   a function. */
unsigned int far pascal BUILD_FUNCTION_TYPE(register unsigned int node,unsigned int value,unsigned char mode,signed char flags)
{
    if(mode==CC_INTERRUPT) flags|=FF_FAR_LOADS_DS;
    else {
        if(mode==0) {
            switch(OPTION_CALLING_CONVENTION) {
            case 0:mode=CC_CDECL;break;
            case 1:mode=CC_PASCAL;break;
            case 2:mode=CC_REGISTER;break;
            }
        }
        if((unsigned char)(flags&0x43)==0) {
            if(OPTION_MEMORY_MODEL==MM_HUGE) flags|=FF_FAR_LOADS_DS;
            else if(MODEL_FAR_CODE) flags|=FF_FAR;
            else flags|=FF_NEAR;
        }
    }
    switch(*(unsigned char far *)MK_FP(TYPE_POOL,node)) {
    case 0x11: case 0x12:REPORT_TYPE_NOT_ALLOWED();break;
    }
    return NEW_FUNCTION_TYPE(node,value,mode,(signed char)flags);
}
