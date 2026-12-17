/* SYMKIND.H: names for the numbers in the front end's symbol, type and member records, and
   for the memory model.  1.01's, named in the readability pass; each group says what shows
   its meaning.  The fields are FIELDS.H's (SYMF_ and TAGF_ bits are there), type kinds
   KIND.H's. */
#ifndef SYMKIND_H
#define SYMKIND_H
/* Storage classes: CSYM_CLASS of a C symbol, SYM_STORAGE_CLASS >> 3 of a C++ one, and
   VAR_SYMBOL_KIND and GET_SYMBOL_KIND_HOOK in the code generator.  From CDECL.C
   (C_DECL_STORAGE_CLASS by keyword), CSYMTAB.C and EXTDECL.C's C0SELECT. */
#define SC_GLOBAL 1         /* global, defined here */
#define SC_EXTERN 2         /* defined elsewhere */
#define SC_STATIC 3
#define SC_LOCAL_STATIC 4   /* static in a block */
#define SC_AUTO 5           /* or a temporary */
#define SC_PARAM 6
#define SC_PSEUDO_REG 7     /* _AX and the others (C front end) */
#define SC_TYPEDEF 8
#define SC_CONSTANT 9       /* enumerator; in C++ also a constant with a known value */
#define SC_INTRINSIC 10     /* function the compiler expands */
#define SC_TAG 11           /* struct, union, enum or class name */
#define SC_REGISTER 13      /* register, in a C declaration only */
#define SC_MEMBER_ALIAS 14  /* member of an anonymous union (DECLARE_MEMBER_ALIAS) */
#define SC_ENUMERATOR 15    /* C++ (TYPE_WRAP) */
/* CSYM_NAMESPACE (LOOKUP_SYMBOL, DECLARE_SYMBOL). */
#define CNS_ORDINARY 0
#define CNS_LABEL 1
#define CNS_TAG 2
/* CSYM_FLAGS (CSYMTAB.C and OBJSYMS.C, overviews). */
#define CSF_REGISTER 8           /* declared register */
#define CSF_FAR 0x10             /* far */
#define CSF_DEFINED 0x20
#define CSF_ASSIGNED 0x40
#define CSF_USED 0x80
#define CSF_ADDRESS_TAKEN 0x100  /* (inferred: set where & or an array name gives the
                                    address) */
#define CSF_FILE_LEVEL 0x200     /* declared at file level and visible */
#define CSF_PASCAL 0x400         /* name in capitals, no underscore */
#define CSF_COMMUNAL 0x800
#define CSF_IN_REGISTER 0x1000   /* lives in a register */
#define CSF_AT_NAME 0x2000       /* name written with '$' after it (2.0: '@' before it) */
#define CSF_USED_ASSIGNED 0xC0   /* CSF_USED and CSF_ASSIGNED */
/* SYM_FLAGS of a C++ symbol (EXTDECL.C sets them, CPPSCOPE.C warns by them). */
#define SYF_DEFINED 1
#define SYF_ASSIGNED 2          /* given a value */
#define SYF_USED 4
#define SYF_REGISTER 8          /* declared register */
#define SYF_MEMBER 0x10         /* class member */
#define SYF_COMPILER_MADE 0x20  /* temporary or implicit member (inferred) */
#define SYF_PASCAL 0x40         /* name in capitals, no underscore */
#define SYF_FAR 0x80
/* SYM_FUNC_KIND and EXPR_NAME_KIND (MANGLE.C, TYPESPEL.C, CPPEXPCK.C); SYM_SPECIAL_KIND,
   which body BUILD_SPECIAL_MEMBER_BODY makes. */
#define FK_ORDINARY 0
#define FK_OPERATOR 1
#define FK_CONVERSION 2
#define FK_CTOR 3
#define FK_DTOR 4
#define SMK_ASSIGN 0        /* operator= */
#define SMK_COPY_CTOR 1
#define SMK_DEFAULT_CTOR 2
#define SMK_DTOR 3
/* TYPE_ATTRS (FIELDS.H's comment; IMPLMEMB.C works out the class bits).  Bits 0x20 and
   0x40 mean another thing for each type kind. */
#define TA_CONST 1
#define TA_VOLATILE 2
#define TA_CONST_VOLATILE 3     /* both */
#define TA_CTOR 4               /* the class has constructors */
#define TA_DTOR 8               /* a destructor */
#define TA_ASSIGN 0x10          /* an operator= */
#define TA_REFERENCE 0x20       /* of a pointer: it is a reference */
#define TA_DIM_EXPR 0x20        /* of an array: the count is an expression, TYPE_DIM_EXPR
                                   (new T[n]) */
#define TA_PARAM_ENUM 0x20      /* of an enum: declared in a parameter list */
#define TA_FAR_ARRAY 0x40       /* of an array: huge, or over 64K */
#define TA_OLD_STYLE 0x40       /* of a function: declared with parameter names only */
#define TA_MEMBER_ENUM 0x40     /* of an enum: its enumerators are class members (CLSMEMB.C) */
#define TA_DISTANCE_GIVEN 0x80  /* near, far or huge was written (DECLSPEC.C) */
/* TYPE_FUNC_FLAGS, and CODEGEN_FUNCTION_FLAGS, which starts as them (DECLSPEC.C sets them).
   */
#define FF_FAR 1
#define FF_LOADS_DS 2        /* huge, _loadds or interrupt: DS is set at entry */
#define FF_ELLIPSIS 4        /* ends in ... */
#define FF_NO_PROTOTYPE 8
#define FF_SAVES_REGS 0x10   /* _saveregs */
#define FF_NEAR 0x40
#define FF_EXPORT 0x80       /* _export */
#define FF_FAR_LOADS_DS 3    /* both: huge and interrupt functions */
#define FF_FRAME_MADE 0x100  /* (CODEGEN_FUNCTION_FLAGS only) BP was set up: FRAME.C */
/* Calling conventions (TYPE_CALL_CONV, CODEGEN_CALL_CONV, the first of a C16Spec) and
   distance or segment modifiers (the second of a C16Spec): BCC_STMT_BEGIN in CDECLR.C and
   DECLSPEC.C give them by keyword.  OPTION_CALLING_CONVENTION counts another way, from 0.
   */
#define CC_CDECL 1
#define CC_PASCAL 2
#define CC_REGISTER 3   /* arguments in registers, name with '@' */
#define CC_INTERRUPT 4
#define MOD_ES 1        /* _es */
#define MOD_CS 2        /* _cs */
#define MOD_SS 3        /* _ss */
#define MOD_DS 4        /* _ds */
#define MOD_SEG 7       /* _seg */
#define MOD_NEAR 8
#define MOD_FAR 9
#define MOD_HUGE 10
/* MEMB_FLAGS (CLSMEMB.C, CLASSDEF.C). */
#define MBF_KIND 3         /* mask of the kind */
#define MBK_FIELD 0
#define MBK_ENUMERATOR 1
#define MBK_STATIC 2       /* static data */
#define MBK_FUNCTION 3
#define MBF_BITFIELD 0x40
/* EXPR_NODE_FLAGS of a front end node (the code generator keeps a register count there). */
#define ENF_ANALYZED 1       /* types are checked (ANALYZE_EXPRESSION) */
#define ENF_POSTFIX 2        /* of ++ and --: postfix (OPPREC.C) */
#define ENF_QUALIFIED 2      /* of a member: named as class::member, so not a virtual call
                                (CPPEXPR.C) */
#define ENF_BITFIELD 4       /* names a bit field */
#define ENF_PARENS 8         /* was in parentheses (OPPREC.C) */
#define ENF_CTOR_THIS 0x10   /* the assignment to this that a constructor makes itself
                                (CTORBODY.C) */
#define ENF_NOT_GLOBAL 0x20  /* of new and delete: not written ::new, ::delete (the parser
                                clears it) */
#define ENF_OBJECT_ARG 0x40  /* of an argument list: the first one is the object of a member
                                call (OVERLOAD.C) */
/* OPTION_MEMORY_MODEL (SEGNAMES.C: the macro each defines) and LANGUAGE_MODE. */
#define MM_TINY 0
#define MM_SMALL 1
#define MM_MEDIUM 2
#define MM_COMPACT 3
#define MM_LARGE 4
#define MM_HUGE 5
#define LANG_ANSI 1   /* only ANSI C keywords and rules */
#endif
