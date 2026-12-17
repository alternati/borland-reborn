/* FRONTEND.H: the front end's functions and data that more than their own file uses (lexer,
   preprocessor, parser, C++, expressions, types, diagnostics, driver). */
#ifndef FRONTEND_H
#define FRONTEND_H

/* The C parser's next token: the one PEEK read ahead (TOKEN_PUSHED_BACK), else a new one. */
#define C_NEXT_TOKEN() (TOKEN_PUSHED_BACK ? (TOKEN_PUSHED_BACK=0,TOKEN_TYPE) : LEX_NEXT_TOKEN())
/* Hex digit of n at bit s as a letter, 'a' for 0 to 'p' for 15 (the inline assembler's text). */
#define HEX_LETTER(n,s) ((unsigned char)(((n)>>(s))&15)+'a')

struct C21Location;
struct C24Token;
struct C77Record6;
struct ParameterItem;

/* ACCESS.C: C++ classes: member lookup through base classes (ambiguity report), friend
   tests and access checks for members and symbols */
void far pascal FIND_MEMBER_IN_BASES(unsigned int mode, unsigned int node,
                                     unsigned int far *conflict, unsigned int far *out,
                                     unsigned int far *state);
unsigned char far pascal IS_FRIEND(unsigned int value);

/* BASECONV.C: C++ expressions: reference binding and dereference, derived-to-base and
   base-to-derived pointer conversion, virtual base pointers, base offsets, temporary
   objects */
unsigned int far pascal CONVERT_BASE_TO_DERIVED(unsigned int node, unsigned int target,
                                                unsigned int type, unsigned char flag);
unsigned int far pascal ADJUST_MEMBER_FUNC_PTR_BASE(unsigned int node, unsigned int left,
                                                    unsigned int right);

/* CLSMEMB.C: C++ classes: struct/class body members: data members and bitfields, layout and
   size checks, closing a class type, enum bodies */
void far pascal ADD_DATA_MEMBER(void);

/* CPPCTOR.C: C++ constructors, destructors, virtual bases */
unsigned char far pascal LIST_CONTAINS_VALUE(unsigned int value,unsigned int node);
unsigned int far pascal BUILD_DESTRUCTOR_CALL(unsigned int tree, unsigned int type,
                                              unsigned int dim, int flags);
unsigned int far pascal BUILD_THIS_ALLOCATION(unsigned int symbol,unsigned int type);
unsigned int far pascal COPY_MEMBER_RECORD(unsigned int source, unsigned int type,
                                           unsigned int next, unsigned int kind);
unsigned int far pascal BUILD_SPECIAL_MEMBER_CALL(unsigned int op, unsigned int tree,
                                                  unsigned int value);
unsigned int far pascal BUILD_CONSTRUCTOR_CALL(unsigned int tree, unsigned int type,
                                               unsigned int value);
unsigned char far pascal IS_UNIQUE_NONVIRTUAL_BASE(unsigned int left,unsigned int right);
unsigned char far pascal IS_UNIQUE_BASE(unsigned int left,unsigned int right);
unsigned char far pascal BCC_TYPE_PRED(unsigned int left,unsigned int right);
void far pascal ADD_UNIQUE_PARAM(unsigned int far *list, struct ParameterItem item,
                                 unsigned char far *found);

/* CPPEXPCK.C: C++ expressions: class assignment, initialization and return checks, member
   selection and .*, member-pointer comparison, new and delete expressions */
unsigned int far pascal CHECK_CPP_ASSIGNMENT(unsigned int node);
unsigned int far pascal CHECK_CPP_INITIALIZATION(unsigned int node);
unsigned int far pascal CHECK_CPP_RETURN_VALUE(unsigned int node,unsigned int scope);
unsigned int far pascal ANALYZE_MEMBER_SELECT(unsigned int node,unsigned char mode);
unsigned int far pascal COMPARE_MEMBER_POINTERS(unsigned int node);

/* CPPEXPR.C: C++ expression parsing: new, member selection, qualified names */
unsigned int far pascal PARSE_MEMBER_SELECTOR(unsigned int node);
unsigned int far pascal PARSE_QUALIFIED_NAME(void);
unsigned int far pascal PARSE_TYPE_CONSTRUCTOR_CALL(void);
unsigned int far pascal PARSE_NEW_EXPRESSION(void);

/* CPPSCOPE.C: C++ type and scope tables */
void far pascal DECLARE_MEMBER_ALIAS(unsigned int member,unsigned int record);
unsigned int far pascal ALLOC_JUMP_RECORD(void);

/* CTORBODY.C: C++ classes: parses constructor member-initializer lists and compiles
   constructor and destructor bodies with base, virtual-base, member and vptr setup */
unsigned int far pascal PARSE_MEMBER_INITIALIZERS(unsigned char hidden,unsigned int initial);

/* OPTIONS.C: command-line option handlers */
int far pascal OPEN_INCLUDE_FILE(char far *name);

/* CONSTFLD.C: constant folding */
unsigned int far pascal FOLD_STATEMENT_EXPR(unsigned int node);
unsigned int far pascal NARROW_FAR_POINTER(unsigned int node);

/* CONVERT.C: expressions: conversions */
unsigned int far pascal MAKE_DEREF_NODE(unsigned int node);
unsigned int far pascal ENUM_UNDERLYING_TYPE(unsigned int type);

/* EXPRMAKE.C: expressions: expression-node constructors (binary, leaf, constant, real,
   bitfield), retyping and narrowing, compound assignment and post-increment expansion,
   side-effect test */
unsigned int far pascal NEW_EXPR_LEAF(signed char kind,unsigned int type,unsigned int value);
unsigned int far pascal NEW_REAL_CONSTANT_NODE(void far *value,unsigned int type);
unsigned int far pascal CONVERT_EXPRESSION_TYPE(unsigned int node,unsigned int type);
unsigned int far pascal NARROW_INTEGER_EXPR(unsigned int node);
int far pascal IS_ADDRESSABLE_NODE(unsigned int node);

/* EXPRPARS.C: expressions: precedence parser (PARSE_EXPRESSION), unary operators,
   identifiers, subscripts, calls and arguments, assignment and pointer compatibility
   checks, conversions (STCVT*) */
unsigned int far pascal PARSE_TYPE_NAME_PAREN(void);
unsigned int far pascal STASSIGN(unsigned int expression,unsigned int target);
unsigned int far pascal STCVT8(void);
unsigned int far pascal STBIN3(unsigned int node);
unsigned int far pascal APPLY_BASED_POINTER_C(unsigned int node);
int far pascal STBIN9(unsigned int node);

/* EXPRPOOL.C: expressions: expression node pool: allocate/free nodes and trees, constants,
   temporaries, null pointer constants, copying and comparing trees */
unsigned int far pascal MAKE_MEMBER_NODE(unsigned int member,struct C21Location location);
unsigned int far pascal MAKE_ADDR_OF_CONTEXT_NODE(void);
unsigned int far pascal SWAP_OPERANDS(unsigned int node);
unsigned int far pascal PICK_WIDER_TYPE(unsigned int first,unsigned int second);
unsigned char far pascal IS_SIDE_EFFECT_FREE(unsigned int expression);
unsigned int far pascal APPEND_TEMP_DESTRUCTORS(unsigned int expression,unsigned int scope);

/* SIMPLIFY.C: tree simplifier and constant arithmetic (SIMPLIFY_*, FOLD_*) */
unsigned int far pascal CONSTANT_TRUTH_VALUE(unsigned int expr);

/* INPUT.C: lexer and input: the input stack: opening source files, macro-expansion and
   argument contexts, buffer refill, string literal copying, input position, source echo */
void far pascal PUSH_MACRO_EXPANSION(unsigned int macro,unsigned int arguments,unsigned int token);
unsigned char far pascal BCC_INPUT_BYTE(unsigned int offset);
unsigned long far pascal INPUT_POSITION(void);
void far pascal DUMP_SOURCE_LINES(unsigned int limit);
void far pascal RESTORE_ECHO_POSITION(void);

/* LEXER.C: lexer */
void far pascal LEX_HASH(char value);
void far pascal LEX_READ(int context, int mode);
int far pascal CLASSIFY_IDENTIFIER(void);
int far pascal LEX_COMPARE(char far *text);

/* ASMSTMT.C: parser: inline assembly statements (asm keyword): scans asm tokens, mnemonics
   and operands and hands each statement to the assembler encoder */
int far pascal SCAN_ASM_TOKEN(void);

/* CDECL.C: parser (C mode): external and local declarations: storage classes, struct fields
   and bitfields, initializers and their data, function definitions */
void far pascal BCC_STATEMENT_MAIN(void);
void far pascal BCC_STMT_FUNCTION_NEAR(void);
unsigned int far pascal BCC_STMT_ADD_FIELD(unsigned int head, unsigned int name, unsigned int type,
                                           unsigned int flags);

/* CDECLR.C: parser (C mode): declarators: parameter and abstract declarators, declarator
   trees, parameter lists, binding a declarator to its type, building function types */
unsigned int far pascal BCC_STMT_DECL_NEW(unsigned int input);
unsigned int far pascal PARSE_ABSTRACT_DECLARATOR(void);
unsigned int far pascal BCC_STMT_BIND_TYPE(unsigned int input,unsigned int type);
int far pascal IS_BARE_DECLARATOR(unsigned int node);
unsigned int far pascal BUILD_FUNCTION_TYPE(unsigned int node, unsigned int value,
                                            unsigned char mode, signed char flags);

/* EXTDECL.C: parser: external (file-level) declarations */
void far pascal MERGE_FUNCTION_DECLARATION(unsigned int scope, unsigned int type,
                                           unsigned int far *selected, unsigned int previous,
                                           unsigned int token, unsigned char far *changed);
void far pascal PARSE_DECL_INITIALIZER(unsigned char defining, unsigned int type,
                                       unsigned int record);

/* OPPREC.C: operator-precedence expression parser (operator and operand stacks) */
unsigned int far pascal BUILD_IDENTIFIER_NODE(unsigned int type, struct C24Token far *token,
                                              struct C77Record6 where);
unsigned int far pascal PARSE_COMMA_EXPRESSION(unsigned int stop);

/* STMTC.C: statement parser, C mode */
int far pascal PARSE_BLOCK_BODY(unsigned int opened,unsigned int value);
void far pascal MARK_SYMBOLS_REFERENCED(unsigned int input);

/* STMTCPP.C: statement parser, C++ mode */
unsigned int far pascal PARSE_DECLARATION(unsigned char nested);

/* PREPROC.C: preprocessor directives and #pragma handlers (PRAGMA_*) */
int far pascal SCAN_TOKEN(int value);
void far pascal SCAN_WRITE(char value);

/* CSYMTAB.C: types and symbols (C mode) */
unsigned int far pascal BCC_STMT_FIND2(unsigned int name,unsigned int scope,unsigned char kind);
unsigned int far pascal LOOKUP_MEMBER(unsigned int name,unsigned int input,unsigned int type);
void far pascal WARN_USE_BEFORE_ASSIGN(unsigned int node);

/* TYPEREC.C: types: builds array, function, pointer and struct type records, type sizes,
   alignment, flags and compatibility, and reserves array storage */
unsigned int far pascal MAKE_ENUM_TYPE(unsigned int value);
/* match: the caller widens the signed flags to a word; NEW_FUNCTION_TYPE stores the low
   byte. */
unsigned int far pascal NEW_FUNCTION_TYPE(unsigned int first, unsigned int second,
                                          unsigned char third, int fourth);
unsigned int far pascal NEW_STRUCT_TYPE(signed char value);
unsigned int far pascal ALLOC_ARRAY_SEGMENTS(unsigned int node);
void far pascal RESERVE_ARRAY_STORAGE(unsigned int node);
void far pascal ADVANCE_IF_SEGMENT_FULL(void);
void far pascal RESERVE_ARRAY_REMAINDER(unsigned int node,unsigned int offset);

/* Defined outside the C sources: data in data/DGROUP.ASM, assembly modules, and second
   names of a function (symbols.tsv). */
extern unsigned int C_DECL_SYMBOL_FLAGS;
void far pascal EXPECT_TOKEN_ELSE_REPORT(unsigned int,unsigned int,char far *);
extern char far *INCLUDE_OPTION_TEXT_PTR;
extern unsigned int PENDING_STRING_TEXT;
int far pascal RTL_LDOUBLE_COMPARE(void far *,void far *);
void far pascal RTL_LDOUBLE_ROUND_TO_DOUBLE(void far *);
long far pascal RTL_LDOUBLE_TO_LONG(void far *);
unsigned long far pascal RTL_LDOUBLE_TO_ULONG(void far *);
void far pascal RTL_ULONG_TO_LDOUBLE(unsigned long,void far *);
extern char TOKEN_LIMIT;

#endif
