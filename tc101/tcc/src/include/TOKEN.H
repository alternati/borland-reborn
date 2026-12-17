/* TOKEN.H: the parser's token codes.  Names and texts come from the keyword table
   (C31_KEYWORD_GROUPS, DS:165A: the text the compiler registers for each code, which
   follows on each line); TOK_IDENT is inferred from use.  The current token is
   CURRENT_TOKEN.  Generated during the readability pass. */
/* Turbo C++ 1.01: the numbers are 1.01's, written by tools/codes101.py --write from
   bc20/bcc's TOKEN.H (names, comments: 2.0's keyword table) and the token tables of TCC.EXE
   and BCC.EXE; do not edit them by hand.  Against 2.0: 2.0's 0x00..0x74 are 1.01's
   0x00..0x74 (the same); 2.0's 0x76..0x82 are 1.01's 0x75..0x81 (1 lower).  Only 2.0 has
   0x75, the class of the asm keyword call, which 1.01 puts in its class 0x74 (1.01 has no
   code 2.0 lacks).  The codes above 0x74 are the inline assembler's keyword classes and
   scanner codes, and the "no token" code, TOK_NONE. */
#ifndef TOKEN_H
#define TOKEN_H
#define TOK_LPAREN 0x01         /* '()' */
#define TOK_RPAREN 0x02         /* ')' */
#define TOK_LBRACKET 0x03       /* '[]' */
#define TOK_RBRACKET 0x04       /* ']' */
#define TOK_LBRACE 0x05         /* '{' */
#define TOK_RBRACE 0x06         /* '}' */
#define TOK_SEMICOLON 0x07      /* ';' */
#define TOK_COMMA 0x08          /* ',' */
#define TOK_ELLIPSIS 0x09       /* '...' */
#define TOK_ASSIGN 0x0B         /* '=' */
#define TOK_PLUS 0x16           /* '+' */
#define TOK_MINUS 0x17          /* '-' */
#define TOK_STAR 0x18           /* '*' */
#define TOK_AMPERSAND 0x1B      /* '&' */
#define TOK_COLON 0x21          /* ':' */
#define TOK_NOT 0x2A            /* '!' */
#define TOK_TILDE 0x2B          /* '~' */
#define TOK_SIZEOF 0x2C         /* 'sizeof' */
#define TOK_INC 0x2D            /* '++' */
#define TOK_DEC 0x2E            /* '--' */
#define TOK_DOT 0x2F            /* '.' */
#define TOK_IDENT 0x31          /* identifier (inferred: the token printed through its own name) */
#define TOK_STATIC 0x35         /* 'static' */
#define TOK_EXTERN 0x36         /* 'extern' */
#define TOK_TYPEDEF 0x37        /* 'typedef' */
#define TOK_CHAR 0x3A           /* 'char' */
#define TOK_SHORT 0x3B          /* 'short' */
#define TOK_INT 0x3C            /* 'int' */
#define TOK_UNSIGNED 0x3D       /* 'unsigned' */
#define TOK_SIGNED 0x3E         /* 'signed' */
#define TOK_LONG 0x3F           /* 'long' */
#define TOK_FLOAT 0x40          /* 'float' */
#define TOK_DOUBLE 0x41         /* 'double' */
#define TOK_STRUCT 0x42         /* 'struct' */
#define TOK_UNION 0x43          /* 'union' */
#define TOK_ENUM 0x44           /* 'enum' */
#define TOK_VOID 0x45           /* 'void' */
#define TOK_INTERRUPT 0x46      /* 'interrupt' */
#define TOK_PASCAL 0x47         /* 'pascal' */
#define TOK_CDECL 0x48          /* 'cdecl' */
#define TOK_CONST 0x4A          /* 'const' */
#define TOK_VOLATILE 0x4B       /* 'volatile' */
#define TOK_LOADDS 0x4C         /* '_loadds' */
#define TOK_SAVEREGS 0x4D       /* '_saveregs' */
#define TOK_EXPORT 0x4E         /* '_export' */
#define TOK_NEAR 0x4F           /* 'near' */
#define TOK_FAR 0x50            /* 'far' */
#define TOK_CS 0x51             /* '_cs' */
#define TOK_DS 0x52             /* '_ds' */
#define TOK_ES 0x53             /* '_es' */
#define TOK_SS 0x54             /* '_ss' */
#define TOK_SEG 0x55            /* '_seg' */
#define TOK_HUGE 0x56           /* 'huge' */
#define TOK_ASM 0x57            /* 'asm' */
#define TOK_GOTO 0x58           /* 'goto' */
#define TOK_IF 0x59             /* 'if' */
#define TOK_ELSE 0x5A           /* 'else' */
#define TOK_FOR 0x5B            /* 'for' */
#define TOK_WHILE 0x5C          /* 'while' */
#define TOK_DO 0x5D             /* 'do' */
#define TOK_SWITCH 0x5E         /* 'switch' */
#define TOK_RETURN 0x5F         /* 'return' */
#define TOK_BREAK 0x60          /* 'break' */
#define TOK_CONTINUE 0x61       /* 'continue' */
#define TOK_DEFAULT 0x62        /* 'default' */
#define TOK_CASE 0x63           /* 'case' */
#define TOK_SCOPE 0x67          /* '::' */
#define TOK_CLASS 0x68          /* 'class' */
#define TOK_DELETE 0x69         /* 'delete' */
#define TOK_FRIEND 0x6A         /* 'friend' */
#define TOK_INLINE 0x6B         /* 'inline' */
#define TOK_NEW 0x6C            /* 'new' */
#define TOK_OPERATOR 0x6D       /* 'operator' */
#define TOK_OVERLOAD 0x6E       /* 'overload' */
#define TOK_PRIVATE 0x6F        /* 'private' */
#define TOK_PROTECTED 0x70      /* 'protected' */
#define TOK_PUBLIC 0x71         /* 'public' */
#define TOK_THIS 0x72           /* 'this' */
#define TOK_VIRTUAL 0x73        /* 'virtual' */
/* codes used throughout but not in the keyword table (from the lexer and parser; marked probably where inferred) */
#define TOK_QUESTION 0x20       /* '?' (probably) */
#define TOK_INT_CONST 0x32      /* integer constant */
#define TOK_FLOAT_CONST 0x33    /* floating constant */
#define TOK_STRING 0x34         /* string literal */
#define TOK_REGISTER 0x38       /* register */
#define TOK_AUTO 0x39           /* auto */
#define TOK_CHAR_CONST 0x65     /* character constant */
#define TOK_NONE 0x81           /* no token */
/* Codes 2.0's sources write as numbers; the texts are from TCC.EXE's keyword tables. */
#define TOK_EOF 0x00            /* end of input (LEX_NEXT_TOKEN) */
#define TOK_EOL 0x0A            /* end of a line, only while MACRO_MODE is on
                                   (LEX_NEXT_TOKEN) */
#define TOK_ADD_ASSIGN 0x0C     /* '+=' */
#define TOK_SUB_ASSIGN 0x0D     /* '-=' */
#define TOK_MUL_ASSIGN 0x0E     /* '*=' */
#define TOK_DIV_ASSIGN 0x0F     /* '/=' */
#define TOK_MOD_ASSIGN 0x10     /* '%=' */
#define TOK_AND_ASSIGN 0x11     /* '&=' */
#define TOK_OR_ASSIGN 0x12      /* '|=' */
#define TOK_XOR_ASSIGN 0x13     /* '^=' */
#define TOK_SHL_ASSIGN 0x14     /* '<<=' */
#define TOK_SHR_ASSIGN 0x15     /* '>>=' */
#define TOK_SLASH 0x19          /* '/' */
#define TOK_PERCENT 0x1A        /* '%' */
#define TOK_BAR 0x1C            /* '|' */
#define TOK_CARET 0x1D          /* '^' */
#define TOK_SHL 0x1E            /* '<<' */
#define TOK_SHR 0x1F            /* '>>' */
#define TOK_OROR 0x22           /* '||' */
#define TOK_ANDAND 0x23         /* '&&' */
#define TOK_EQ 0x24             /* '==' */
#define TOK_NE 0x25             /* '!=' */
#define TOK_LT 0x26             /* '<' */
#define TOK_GT 0x27             /* '>' */
#define TOK_LE 0x28             /* '<=' */
#define TOK_GE 0x29             /* '>=' */
#define TOK_ARROW 0x30          /* '->' */
#define TOK_DOT_STAR 0x64       /* '.*' */
#define TOK_ARROW_STAR 0x66     /* '->*' */
#define TOK_ASM_MNEMONIC 0x74   /* asm mnemonics not in a class below: mov, aaa, aad, aam
                                   (+148) */
#define TOK_ASM_REP 0x75        /* asm repeat prefixes: rep, repe, repne, repnz (+1) */
#define TOK_ASM_STRING_OP 0x76  /* asm string instructions: movsb, cmps, cmpsb, cmpsw
                                   (+17) */
#define TOK_ASM_JUMP 0x77       /* asm jumps and loops: jmp, ja, jae, jb (+33) */
#define TOK_ASM_SIZE 0x78       /* asm operand sizes: word, dword */
#define TOK_ASM_REGISTER 0x79   /* asm registers and '$': ax, $, ah, al (+17) */
#define TOK_ASM_OTHER 0x7A      /* any other character (SCAN_ASM_TOKEN) */
#define TOK_ASM_EOL 0x7B        /* end of line or of input (SCAN_ASM_TOKEN) */
#define TOK_ASM_LOCK 0x7C       /* asm lock */
#define TOK_ASM_FAR 0x7D        /* asm far */
#define TOK_ASM_NEAR 0x7E       /* asm near */
#define TOK_ASM_SHORT 0x7F      /* asm short */
#define TOK_ASM_PTR 0x80        /* asm ptr */
/* C++ special members: TOKEN_NAMES[code] is the name the compiler gives them (CTOR_NAME,
   DTOR_NAME), in the slots of three tokens that are no operator. */
#define TOK_CTOR 0x05           /* constructor */
#define TOK_DTOR 0x06           /* destructor */
#define TOK_CONVERSION 0x37     /* conversion function */
/* MAKE_UNARY_NODE, MAKE_BINARY_NODE and MAKE_CONDITIONAL_NODE take the token of the
   operator; for nodes of its own the front end uses tokens that are no such operator in C
   (TOKEN_TO_OPERATOR, EXPRPOOL.C, turns them into the operator shown, EXPROP.H). */
#define TOK_OP_INIT 0x05        /* EOP_INIT */
#define TOK_OP_ADDRESS 0x1D     /* EOP_ADDRESS_OF */
#define TOK_OP_SELECT 0x6B      /* EOP_SELECT */
#endif
