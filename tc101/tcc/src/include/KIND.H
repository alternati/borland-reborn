/* KIND.H: type kinds (TYPE_KIND of a type, EXPR_KIND of a node's value).  The text after
   each is the compiler's own name for the kind, from its type-name table (C33_TYPE_NAMES,
   DS:0B54, indexed by kind). Generated during the readability pass. */
#ifndef KIND_H
#define KIND_H
#define TK_UNDEFINED 0x00 /* undefined */
#define TK_CHAR 0x01      /* char */
#define TK_UCHAR 0x02     /* unsigned char */
#define TK_SHORT 0x03     /* short */
#define TK_USHORT 0x04    /* unsigned short */
#define TK_INT 0x05       /* int */
#define TK_UINT 0x06      /* unsigned int */
#define TK_LONG 0x07      /* long */
#define TK_ULONG 0x08     /* unsigned long */
#define TK_FLOAT 0x09     /* float */
#define TK_DOUBLE 0x0A    /* double */
#define TK_LDOUBLE 0x0B   /* long double */
#define TK_VOID 0x0C      /* void */
#define TK_NEAR_PTR 0x0D  /* near */
#define TK_SEG_PTR 0x0E   /* _seg */
#define TK_FAR_PTR 0x0F   /* far */
#define TK_HUGE_PTR 0x10  /* huge */
#define TK_ARRAY 0x11     /* array [ */
#define TK_FUNCTION 0x12  /* function returning */
#define TK_STRUCT 0x13    /* struct */
#define TK_UNION 0x14     /* union */
#define TK_ENUM 0x15      /* enum */
/* EXPR_FLAGS[kind]: what a kind is.  From the table itself (DS:0973, one byte per kind:
   1..8 and enum 1, unsigned ones 0x20 too, 9..0x0B 2, near, far and huge 0x0C, _seg 0x18,
   struct and union 0x40).  The last four are sets of those bits. */
#define KF_INTEGRAL 0x01         /* char to unsigned long, enum */
#define KF_FLOATING 0x02         /* float, double, long double */
#define KF_POINTER 0x04          /* near, far, huge */
#define KF_ANY_POINTER 0x08      /* near, far, huge, _seg */
#define KF_SEG 0x10              /* _seg */
#define KF_UNSIGNED 0x20         /* unsigned char to unsigned long */
#define KF_STRUCT 0x40           /* struct, union */
#define KF_ARITHMETIC 0x03       /* integral or floating */
#define KF_SCALAR 0x07           /* arithmetic or pointer, not _seg */
#define KF_PTR_OR_SEG 0x14       /* near, far, huge, _seg */
#define KF_INTEGRAL_OR_PTR 0x15  /* integral, or any pointer */
/* TYPE_PTR_MODE of a near pointer: the segment it is relative to (_es, _cs, _ss, _ds).  2
   and 4 are the defaults of MAKE_POINTER_TYPE for functions and data, 3 is for an object on
   the stack when DS may not be SS (CONVERT.C, UNARYOP.C). */
#define PTM_ES 1         /* extra segment */
#define PTM_CS 2         /* code segment */
#define PTM_SS 3         /* stack segment */
#define PTM_DS 4         /* data segment */
#define PTM_MEMBER 0x0B  /* pointer to member: TYPE_MEMBER_CLASS is the class */
#endif
