/* EXPROP.H: expression operators (EXPR_OP of a node).  Each name is the token the compiler
   prints for the operator, from its table C18_OPERATOR_TOKENS (DS:0B80, operator -> token,
   used by CPPCALL for diagnostics); where two operators print the same token the unary one
   says so.  The names after EOP_SIZEOF are operators that table has no token for: named
   from the functions that build or handle them (given on each line). Generated during the
   readability pass. */
#ifndef EXPROP_H
#define EXPROP_H
#define EOP_CONST 0x02        /* constant (the folder looks for it as a constant operand) */
#define EOP_ADD 0x08          /* + */
#define EOP_SUB 0x09          /* - */
#define EOP_MUL 0x0A          /* * */
#define EOP_DIV 0x0B          /* / */
#define EOP_MOD 0x0C          /* % */
#define EOP_SHL 0x0D          /* << */
#define EOP_SHR 0x0E          /* >> */
#define EOP_AND 0x0F          /* & */
#define EOP_OR 0x10           /* | */
#define EOP_XOR 0x11          /* ^ */
#define EOP_ASSIGN 0x12       /* = */
#define EOP_ADD_ASSIGN 0x13   /* += */
#define EOP_SUB_ASSIGN 0x14   /* -= */
#define EOP_MUL_ASSIGN 0x15   /* *= */
#define EOP_DIV_ASSIGN 0x16   /* /= */
#define EOP_MOD_ASSIGN 0x17   /* %= */
#define EOP_SHL_ASSIGN 0x18   /* <<= */
#define EOP_SHR_ASSIGN 0x19   /* >>= */
#define EOP_AND_ASSIGN 0x1A   /* &= */
#define EOP_OR_ASSIGN 0x1B    /* |= */
#define EOP_XOR_ASSIGN 0x1C   /* ^= */
#define EOP_EQ 0x1D           /* == */
#define EOP_NE 0x1E           /* != */
#define EOP_GT 0x1F           /* > */
#define EOP_LT 0x20           /* < */
#define EOP_GE 0x21           /* >= */
#define EOP_LE 0x22           /* <= */
#define EOP_POSTINC 0x23      /* x++ (GENERATE_POST_INCREMENT; helper STR_PINA; C mode turns it into +=) */
#define EOP_POSTDEC 0x24      /* x-- (GENERATE_POST_DECREMENT; helper STR_PDEA; C mode turns it into -=) */
#define EOP_QUESTION 0x25     /* ? */
#define EOP_COLON 0x26        /* : */
#define EOP_ANDAND 0x27       /* && */
#define EOP_OROR 0x28         /* || */
#define EOP_COMMA 0x2A        /* , */
#define EOP_NEG 0x2E          /* - (unary) */
#define EOP_COMPL 0x2F        /* ~ */
#define EOP_NOT 0x30          /* ! */
#define EOP_DEREF 0x31        /* * (unary) */
#define EOP_ADDR 0x32         /* & (unary) */
#define EOP_INDEX 0x3A        /* [] */
#define EOP_DOT 0x3B          /* . */
#define EOP_DOT_STAR 0x3C     /* .* */
#define EOP_ARROW 0x3D        /* -> */
#define EOP_ARROW_STAR 0x3E   /* ->* */
#define EOP_INC 0x3F          /* ++ */
#define EOP_DEC 0x40          /* -- */
#define EOP_NEW 0x41          /* new */
#define EOP_DELETE 0x43       /* delete */
#define EOP_SIZEOF 0x44       /* sizeof */
#define EOP_ERROR 0x00        /* the node of a wrong expression: SIMPLIFY.C overview */
#define EOP_SYMBOL 0x01       /* a symbol (EXPR_LEFT): MAKE_SYMBOL_NODE */
#define EOP_REAL 0x03         /* floating constant, 10 bytes: MAKE_REAL_CONSTANT */
#define EOP_REGISTER 0x04     /* pseudo-register (storage class 7), EXPR_LEFT the register:
                                 GENERATE_OPERATOR */
#define EOP_AUTO 0x05         /* automatic variable or parameter: LOWER_EXPRESSION */
#define EOP_PARAM 0x06        /* parameter (inferred: handled with EOP_AUTO in the C front
                                 end) */
#define EOP_ELLIPSIS 0x07     /* the '...' operand, the address of the parameter area:
                                 GENERATE_ADDRESS_OF */
#define EOP_KEEP_LEFT 0x29    /* both operands are evaluated, the value is the left one:
                                 GENERATE_EXPRESSION */
#define EOP_LIST 0x2B         /* a cell of an argument list: MAKE_LIST_NODE */
#define EOP_PTR_DIFF 0x2C     /* difference of two pointers: CONSTFLD.C */
#define EOP_SEG_OFFSET 0x2D   /* a far pointer from a segment and an offset:
                                 GENERATE_OPERATOR */
#define EOP_BITFIELD 0x33     /* a bit field of the left operand: BITFIELD.C */
#define EOP_CAST 0x35         /* conversion to EXPR_TYPE: MAKE_CAST_NODE,
                                 GENERATE_CONVERSION */
#define EOP_CALL 0x36         /* function call: GENERATE_CALL */
#define EOP_TEMP_OBJECT 0x37  /* T(arguments), a temporary object: CPPCTOR.C */
#define EOP_MEMBER_NAME 0x38  /* a member by name: MAKE_MEMBER_NAME_NODE */
#define EOP_MEMBER 0x39       /* a member, found: MAKE_MEMBER_NODE */
#define EOP_ADDRESS_OF 0x42   /* the front end's own address-of, from TOK_OP_ADDRESS
                                 (inferred: every use takes the address of an object it
                                 made) */
#define EOP_SELECT 0x45       /* the front end's own ?:, from TOK_OP_SELECT */
#define EOP_RETURN 0x46       /* the value of a return statement, from TOK_RETURN */
#define EOP_INIT 0x47         /* initialization of the left operand, from TOK_OP_INIT */
#define EOP_MEMBER_PTR 0x48   /* constant pointer to member: MEMBPTR.C */
#define EOP_PLUS 0x49         /* + (unary), from TOK_PLUS */
#define EOP_FIELD_REF 0x4A    /* a member, in an access the compiler makes:
                                 MAKE_FIELD_REF_NODE */
#endif
