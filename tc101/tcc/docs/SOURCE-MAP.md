# Source map

Every source of [src/](../src), by directory: what it does, where its code is in TCC.EXE (`segNNN`
is resident, `ovrNNN` an overlay) and its first functions. [SUBSYSTEMS.md](SUBSYSTEMS.md) says how
the parts work together; [src/include/README.md](../src/include/README.md) lists the headers, and
[map/filenames.tsv](../map/filenames.tsv) the evidence for each file's name.

`tools/sourcemap.py --write` writes this page from the sources' `Role:` and `target:` lines, the
target tables and map/filenames.tsv; without `--write` it checks it. Do not edit it by hand.

## driver

Start-up, main, options, initialisation, running TASM and TLINK (9 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [BACKINIT.C](../src/driver/BACKINIT.C) | ovr136_C219UNIT | back end: initialisation and shutdown: owner tags and the code-generation pools (code nodes, operands, data bytes, line numbers, variables) | CLEAR_BACKEND_STATE, INIT_BACKEND, SHUT_DOWN_BACKEND |
| [C0.ASM](../src/driver/C0.ASM) | seg000_C0 | the start-up code at the program's entry point 0000:0000 (BCC_START, C0_TERMINATE); C0 is what Borland calls its start-up modules (C0.ASM and C0x.OBJ of its compilers); that TCC's own had the name is not known | BCC_START, C0_TERMINATE, C0_OVERLAY_RUNTIME_ERROR, C0_OVERLAY_INIT_ERROR, C0_INT_DISPATCH_HANDLER and 1 more |
| [CONFIG.C](../src/driver/CONFIG.C) | ovr108_C53UNIT | options and initialisation: reads TURBOC.CFG (from the current directory or TCC.EXE's own) and the command-line options | READ_CONFIG_AND_ARGS, BCC_LINE_READ, FILE_FATAL |
| [DRVLINK.C](../src/driver/DRVLINK.C) | ovr106_C51UNIT | driver: handles each command-line file (compile .C/.CPP, assemble .ASM through TASM), builds the TASM command and TLINK response file, expands @response files | LG0A1, ADD_DEFAULT_EXTENSION, PROCESS_FILE_ARGUMENT, PATH_PROCESS, COMPILE_FILE_REPORT_ERRORS and 15 more |
| [INITPOOL.C](../src/driver/INITPOOL.C) | ovr084_C31UNIT | compiler initialisation: pools, keywords | BEGIN_SESSION, END_SESSION, OPEN_SESSION_SOURCE, BEGIN_BACKEND_PHASE, INIT_POOLS_AND_KEYWORDS |
| [INITTYPE.C](../src/driver/INITTYPE.C) | ovr062_C9INIT | basic types and token tables initialisation | C9BANKS, C9SCALAR, C9POINTER, C9PARAMETER, C9FUNCTION and 8 more |
| [OPTIONS.C](../src/driver/OPTIONS.C) | ovr100_C238UNIT | command-line option handlers | COMPILE_ONE_FILE, MODE_FALLBACK, RECORD_SOURCE_NAME, RESET_WARNINGS_TO_DEFAULT, SAVE_WARNINGS_AS_DEFAULT and 24 more |
| [RMAIN13C.C](../src/driver/RMAIN13C.C) | seg001_RMAIN13C | driver: the compiler's main function, running TASM/TLINK, the Ctrl-C and Ctrl-Break handlers, EXIT and the Ctrl-Break line hook | RCTRL23, EXIT, LINE_HOOK, RIRQ1B, RARGV0F0 and 2 more |
| [SEGNAMES.C](../src/driver/SEGNAMES.C) | ovr107_C52UNIT | options and initialisation: per-module setup of segment, group and class names from memory model and -z options, predefined macros, far data segments, #pragma startup/exit records | REGISTER_NAME, BCC_TOKEN_FLAG, INIT_SEGMENT_NAMES, BCC_INTERN_STRING, DEFINE_FAR_SEGMENT and 4 more |

## lexer

Input and tokens (5 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [INPUT.C](../src/lexer/INPUT.C) | ovr104_C133UNIT | lexer and input: the input stack: opening source files, macro-expansion and argument contexts, buffer refill, string literal copying, input position, source echo | BCC_INPUT_POP, BCC_INPUT_PUSH, OPEN_SOURCE_FILE, RETURN_MINUS_ONE_STUB, POP_INPUT_CONTEXT and 14 more |
| [LEXER.C](../src/lexer/LEXER.C) | ovr103_C226UNIT | lexer | INIT_LEXER_POOLS, INIT_LEXER_STATE, LEX_NEXT_TOKEN, LEX_HASH, LEX_READ and 19 more |
| [STRLIT.C](../src/lexer/STRLIT.C) | ovr115_EARGS | lexer: joins adjacent string-literal tokens into one byte string in the data pool, counting characters and merging duplicate strings | EMIT_ARGS |
| [TOKADV.C](../src/lexer/TOKADV.C) | ovr099_C44UNIT | lexer: token advance; reads the next token from nested playback streams or the lexer, records tokens, and drains unread string-literal characters | NEXT_LITERAL_CHAR, PEEK_TOKEN, ADVANCE_TOKEN |
| [TOKSTRM.C](../src/lexer/TOKSTRM.C) | ovr081_C28UNIT | token record/playback stream | STREAM_PUT_BYTE, STREAM_PUT_INT, STREAM_PUT_LONG, STREAM_PUT_REAL, STREAM_ENCODE_TOKEN and 17 more |

## preproc

Directives, macros, `#if` expressions (4 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [CPPIFEXP.C](../src/preproc/CPPIFEXP.C) | ovr077_C24UNIT | preprocessor (C++ mode): evaluates a #if constant condition, and looks up the function named in #pragma startup/exit | EVAL_CONSTANT_CONDITION, FIND_NAMED_FUNCTION_PREPARED |
| [CPRAGFN.C](../src/preproc/CPRAGFN.C) | ovr126_C224UNIT | preprocessor (C mode): #if expression parsing hook, and looking up the function named in #pragma startup/exit | PARSE_PP_IF_EXPRESSION, FIND_NAMED_FUNCTION |
| [MACROS.C](../src/preproc/MACROS.C) | ovr105_C49UNIT | preprocessor: macro table; define (warns on incompatible redefinition), undefine, test if defined, and find a name in a macro's parameter list | BCC_PACKED_LIST_LENGTH, BCC_COUNTED_COMPARE, MACRO_DEFINE, MACRO_REMOVE, MACRO_DEFINED and 3 more |
| [PREPROC.C](../src/preproc/PREPROC.C) | ovr102_C130UNIT | preprocessor directives and #pragma handlers (PRAGMA_*) | REPORT_PRAGMA_ERROR, DIRECTIVE_START, PRAGMA_WARN, CHECK_NAME_CONTEXT, PARSE_STARTUP_EXIT and 33 more |

## parser

Statements and declarations, for C++ and for C (17 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [ASMSTMT.C](../src/parser/ASMSTMT.C) | ovr114_C129UNIT | parser: inline assembly statements (asm keyword): scans asm tokens, mnemonics and operands and hands each statement to the assembler encoder | BCC_PARSE_DIAGNOSTIC, BCC_NODE_ERROR, BCC_NAME_COMPARE, SCAN_ASM_TOKEN, PARSE_ASM_STATEMENT and 6 more |
| [CDECL.C](../src/parser/CDECL.C) | ovr124_C202UNIT | parser (C mode): external and local declarations: storage classes, struct fields and bitfields, initializers and their data, function definitions | BCC_STATEMENT_MAIN, TOKEN_STARTS_TYPE, BCC_STMT_BUILD, BCC_STMT_SPECIAL_CHECK, BCC_STMT_ALLOC and 18 more |
| [CDECLR.C](../src/parser/CDECLR.C) | ovr131_C125UNIT | parser (C mode): declarators: parameter and abstract declarators, declarator trees, parameter lists, binding a declarator to its type, building function types | BCC_STMT_DECL_NEW, PARSE_PARAM_DECLARATOR, PARSE_ABSTRACT_DECLARATOR, BCC_STMT_BEGIN, PARSE_DECLARATOR_TREE and 7 more |
| [DECLSPEC.C](../src/parser/DECLSPEC.C) | ovr069_C16UNIT | parser (C++ mode): declarations: declaration specifiers, pointer/array/function declarators, type modifiers, struct/union/class and enum specifiers, tags, cv-qualifiers | PARSE_OLD_STYLE_PARAMS, IS_VOID_PARAM_LIST, PARSE_PARAM_LIST, PARSE_POINTER_DECLARATOR, PARSE_ARRAY_DECLARATOR and 14 more |
| [EXTDECL.C](../src/parser/EXTDECL.C) | ovr053_C83UNIT | parser: external (file-level) declarations; declares functions, typedefs and variables, merges redeclarations, parses declaration initialisers | C0RELINK, C0SELECT, SET_FUNCTION_SYMBOL_TYPE, MERGE_FUNCTION_DECLARATION, DECLARE_FUNCTION and 7 more |
| [FUNCDEF.C](../src/parser/FUNCDEF.C) | ovr080_C27UNIT | parser (C++ mode): function definitions: old-style parameters, parameter declaration, hidden return parameter, function body begin and end | PARSE_KR_PARAMETERS, COMPILE_FUNCTION_DEFINITION, DECLARE_PARAMETERS, DECLARE_HIDDEN_RETURN_PARAM, BEGIN_FUNCTION_BODY and 1 more |
| [INITLIST.C](../src/parser/INITLIST.C) | ovr089_C36UNIT | parser: initializers: brace lists, sized and unsized arrays, struct members and packed bitfields, scalar initializers and their data output | END_BRACE_INIT, PAD_INIT_DATA, IS_CONSTANT_INITIALIZER, INIT_SCALAR, INIT_UNSIZED_ARRAY and 6 more |
| [LOOKAHD.C](../src/parser/LOOKAHD.C) | ovr083_C30UNIT | parser (C++ mode): lookahead that decides whether tokens form a type or declaration, skipping balanced token groups | SKIP_BALANCED_TOKENS, SCAN_TYPE_SPECIFIERS, SCAN_DECLARATOR, BCC_PARSE_QUERY, IS_PAREN_TYPE_NAME |
| [OPPREC.C](../src/parser/OPPREC.C) | ovr087_C232UNIT | operator-precedence expression parser (operator and operand stacks) | INIT_EXPR_PARSER, END_EXPR_PARSER, POP_OPERAND, PUSH_OPERATOR, POP_OPERATOR and 16 more |
| [STMTC.C](../src/parser/STMTC.C) | ovr129_C122UNIT | statement parser, C mode | PARSE_BLOCK_BODY, ENTER_LOOP_WEIGHT, LEAVE_LOOP_WEIGHT, WARN_IF_UNREACHABLE, PARSE_STATEMENT_C and 7 more |
| [STMTCPP.C](../src/parser/STMTCPP.C) | ovr061_C121UNIT | statement parser, C++ mode; declarations | RELEASE_SCOPE_OBJECTS, IS_DECLARATION_AHEAD, CHECK_SWITCH_SELECTOR, CHECK_CONDITION_EXPR, REVERSE_LIST_TO_COMMA and 27 more |
| [SYMSCAN.C](../src/parser/SYMSCAN.C) | ovr075_C22UNIT | end-of-file symbol scan: undefined, unused, zero-size symbols | SCAN_FILE_SYMBOLS, CHECK_FILE_SYMBOLS |
| [SYMSCANC.C](../src/parser/SYMSCANC.C) | ovr123_C240UNIT | end-of-file symbol scan (C mode); initialisation | FINISH_COMPILATION, SCAN_FILE_SYMBOLS_C, BEGIN_BACKEND_OUTPUT, INIT_COMPILER_TABLES |
| [TASSERT.C](../src/parser/TASSERT.C) | ovr115_TASSERT | parser: accepts a comma separator, or the given closing token, else reports ", expected" | TREE_ASSERT |
| [TCALL.C](../src/parser/TCALL.C) | ovr115_TCALL | parser: requires the expected token and advances, otherwise reports a three-argument diagnostic and sets an error flag | TREE_INVOKE |
| [TCHECK.C](../src/parser/TCHECK.C) | ovr115_TCHECK | parser: requires the current token to be the expected one and advances, otherwise reports the given error | REQUIRE_TOKEN_BODY |
| [TYPSTART.C](../src/parser/TYPSTART.C) | ovr115_TINT | parser: tests whether a token starts a type (a type keyword or an identifier naming a type) | TOKEN_IS_TYPE_START_BODY |

## cpp

Classes, members, overloading, constructors, mangled names (20 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [ACCESS.C](../src/cpp/ACCESS.C) | ovr164_C112UNIT | C++ classes: member lookup through base classes (ambiguity report), friend tests and access checks for members and symbols | MEMBER_RESULT_TYPE, FIND_MEMBER_IN_BASES, FIND_MEMBER_REPORT, FIND_MEMBER_QUIET, ACCESS_MODE_VIA_BASES and 4 more |
| [BASECONV.C](../src/cpp/BASECONV.C) | ovr162_C116UNIT | C++ expressions: reference binding and dereference, derived-to-base and base-to-derived pointer conversion, virtual base pointers, base offsets, temporary objects | STRIP_REFERENCE, MAKE_REFERENCE, DEREF_REFERENCE_EXPR, MAKE_VBASE_POINTER_EXPR, BUILD_BASE_ADJUST_EXPR and 8 more |
| [CLASSDEF.C](../src/cpp/CLASSDEF.C) | ovr117_C201UNIT | C++ classes: parses class definitions: base-class lists, access specifiers, member, friend and virtual function declarations, pure specifiers, member type finishing | BCC_TYPE_RESOLVE_NAME, TYPE_PATH, TYPE_OPERATOR, LIST_FIND, LIST_PARSE and 20 more |
| [CLSMEMB.C](../src/cpp/CLSMEMB.C) | ovr118_C131UNIT | C++ classes: struct/class body members: data members and bitfields, layout and size checks, closing a class type, enum bodies | ADD_BITFIELD_MEMBER, ADD_DATA_MEMBER, TYPE_REVERSE, BCC_TYPE_FINISH, TYPE_LOOP_FAR and 5 more |
| [CPPCALL.C](../src/cpp/CPPCALL.C) | ovr071_C18UNIT | C++ expressions: function calls: overloaded call resolution, virtual calls through the vtable, operator function calls, member-pointer calls, argument conversion and defaults | ADJUST_THIS_ARGUMENT, RESOLVE_OVERLOADED_CALL, VIRTUAL_TABLE_ENTRY, LOWER_VIRTUAL_CALL, CHECK_CONST_THIS and 8 more |
| [CPPCAST.C](../src/cpp/CPPCAST.C) | ovr073_C229UNIT | C++ expressions: resolves symbol references (overloaded names), casts, and class-to-integral or class-to-scalar conversion through conversion functions | RESOLVE_SYMBOL_NODE, ANALYZE_TEMP_OBJECT_NODE, CAST_EXPRESSION, CONVERT_CLASS_TO_INTEGRAL, CONVERT_CLASS_TO_SCALAR |
| [CPPCTOR.C](../src/cpp/CPPCTOR.C) | ovr068_C236UNIT | C++ constructors, destructors, virtual bases | FREE_PARAM_LIST, LIST_CONTAINS_VALUE, QUEUE_DEFERRED_SYMBOL, CANNOT_CONVERT_TYPES, BUILD_BASE_ADDRESS and 49 more |
| [CPPEXPCK.C](../src/cpp/CPPEXPCK.C) | ovr074_C230UNIT | C++ expressions: class assignment, initialization and return checks, member selection and .*, member-pointer comparison, new and delete expressions | CHECK_CPP_ASSIGNMENT, CHECK_CPP_INITIALIZATION, CHECK_CPP_RETURN_VALUE, RESOLVE_CONVERSION_MEMBER, ANALYZE_MEMBER_SELECT and 7 more |
| [CPPEXPR.C](../src/cpp/CPPEXPR.C) | ovr072_C228UNIT | C++ expression parsing: new, member selection, qualified names | PARSE_MEMBER_SELECTOR, PARSE_QUALIFIED_NAME, PARSE_TYPE_CONSTRUCTOR_CALL, PARSE_NEW_EXPRESSION |
| [CPPFINAL.C](../src/cpp/CPPFINAL.C) | ovr066_C13UNIT | C++ classes: end-of-file processing: static initializer and destructor functions, virtual tables (with this-adjust thunks), pending inline and deferred definitions | C13NEW, C13PENDING, C13VALUES, C13INITIALIZE, C13DECLARATIONS and 16 more |
| [CPPINIT.C](../src/cpp/CPPINIT.C) | ovr082_C29UNIT | C++ initialization: references, class objects through constructors, constant initializers, array element construction, queued initializer expressions | QUEUE_INIT_EXPR, PAD_TO_POSITION, INIT_REFERENCE, PARSE_OBJECT_INIT, INIT_CLASS_OBJECT and 3 more |
| [CPPSCOPE.C](../src/cpp/CPPSCOPE.C) | ovr098_C235UNIT | C++ type and scope tables | COPY_TYPE_RECORD, C9_ALLOC_MEMBER, TOKEN_FROM_NAME, CREATE_TYPE, ALLOC_SYMBOL_ENTRY and 28 more |
| [CTORBODY.C](../src/cpp/CTORBODY.C) | ovr064_C11FIND | C++ classes: parses constructor member-initializer lists and compiles constructor and destructor bodies with base, virtual-base, member and vptr setup | C11FLUSH, C11MEMBER, C11BASE, C11UNNAMED, PARSE_MEMBER_INITIALIZERS and 2 more |
| [FUNCDECL.C](../src/cpp/FUNCDECL.C) | ovr116_C103UNIT | C++ declarations: checks function and member declarations: storage classes, overloading and extern "C", main, operator new/delete signatures, constructor/destructor rules, global anonymous unions | BCC_TYPE_RELATION, DEFINE_STATIC_DATA_MEMBER, BCC_TYPE_LINK, BCC_TYPE_COMPARE, BCC_TYPE_MATCH and 3 more |
| [IMPLMEMB.C](../src/cpp/IMPLMEMB.C) | ovr065_C12CHECK | C++ classes: declares the implicit special members (default and copy constructor, assignment, destructor) at class end; checks const/reference members and pure functions | C12SCAN, C12CHECK8, C12SCAN8, C12SPECIAL, C12COPY and 7 more |
| [INLINEBD.C](../src/cpp/INLINEBD.C) | ovr079_C26UNIT | C++ inline functions: records the tokens of an inline body for later and compiles the recorded body; rejects asm in inline functions | RECORD_INLINE_BODY, COMPILE_INLINE_BODY |
| [MANGLE.C](../src/cpp/MANGLE.C) | ovr067_C14UNIT | C++ names: name mangling for symbols, member functions, operators, conversions and argument types; decimal output used by type spelling | C14CHAR, C14TEXT, C14SYMBOL, APPEND_DECIMAL, C14LENGTH and 13 more |
| [MEMBPTR.C](../src/cpp/MEMBPTR.C) | ovr076_C23UNIT | C++ expressions: builds pointer-to-member values (&X::m) and initialized temporary objects | MAKE_MEMBER_POINTER, MAKE_INITIALIZED_TEMP |
| [OVERLOAD.C](../src/cpp/OVERLOAD.C) | ovr094_C39UNIT | C++ expressions: overload resolution: ranks argument conversions, picks the best candidate, finds and applies user conversion functions | IS_STANDARD_CONVERSION, IS_PROMOTION, MATCH_RANK, NEEDS_REFERENCE_TEMP, FIND_MATCHING_OVERLOAD and 9 more |
| [SPECMEMB.C](../src/cpp/SPECMEMB.C) | ovr163_C132UNIT | C++ compiler-generated special members (constructors, assignment) | CHECK_MEMBER_CLASS_CALLABLE, CHECK_COPY_CTOR_MEMBERS, CHECK_ASSIGN_MEMBERS, MAKE_MEMBER_ACCESS, INIT_VECTOR_ELEMENTS and 6 more |

## types

Types and symbols (7 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [CSYMTAB.C](../src/types/CSYMTAB.C) | ovr128_C124UNIT | types and symbols (C mode): scopes and symbol table: lookup, declaring locals and globals, member lookup, unused/never-used/use-before-assign warnings | CREATE_SCOPE, LOOKUP_SYMBOL, BCC_STMT_FIND2, DECLARE_SYMBOL, DECLARE_GLOBAL_VARIABLE and 23 more |
| [FLDPLACE.C](../src/types/FLDPLACE.C) | ovr093_C38UNIT | types: places struct members and bitfields at offsets (honouring word alignment); builds the hidden return slot address | PLACE_STRUCT_MEMBER, PLACE_BITFIELD_MEMBER, MAKE_RETURN_SLOT |
| [NAMEPOOL.C](../src/types/NAMEPOOL.C) | ovr101_C140UNIT | types and symbols: the symbol-name pool: hashes and interns names, copying new name text into pool banks | COPY_NAME_TO_BANK, BCC_SYMBOL_CREATE |
| [PTRMOD.C](../src/types/PTRMOD.C) | ovr131_STOVR95 | types: builds the pointer type for a near, far, huge or _seg modifier, defaulting by memory model and function type | PTR_TYPE_FOR_MODIFIER |
| [TLOOK.C](../src/types/TLOOK.C) | ovr115_TLOOK | types: looks up an identifier as a type name (typedef or, with CPP_MODE, a class) in scopes and the current class | TYPE_LOOKUP |
| [TYPEREC.C](../src/types/TYPEREC.C) | ovr133_C111UNIT | types: builds array, function, pointer and struct type records, type sizes, alignment, flags and compatibility, and reserves array storage | KIND_TIMES_10, NEW_ARRAY_TYPE, MAKE_ENUM_TYPE, NEW_FUNCTION_TYPE, NEW_POINTER_TYPE and 15 more |
| [TYPESIZE.C](../src/types/TYPESIZE.C) | ovr063_C10TYPE | type size and compatibility | MAKE_POINTER_TYPE, C10PROMOTE, C10DEFAULTS, TYPES_COMPATIBLE, TYPE_ALIGNMENT and 1 more |

## expr

Expression trees: parsing, checking, folding, inline expansion (17 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [CALLCHK.C](../src/expr/CALLCHK.C) | ovr058_C5UNIT | expressions: function call analysis; checks call arguments against the prototype (count, types, void values, structures passed by value, const/volatile this) | C5WRAP, C5CHECK, REPORT_ARGUMENT_MISMATCH, C5ARG, C5VALUE and 2 more |
| [COMMAEXP.C](../src/expr/COMMAEXP.C) | ovr057_C4FLAT | expressions: analyses a comma expression, setting the comma node's type from its right operand | ANALYZE_COMMA_EXPR |
| [CONSTFLD.C](../src/expr/CONSTFLD.C) | ovr127_C123UNIT | constant folding | FOLD_STATEMENT_EXPR, HOIST_SIDE_EFFECTS, FOLD_EXPRESSION, FOLD_CONSTANT_NODE, REPORT_CONSTANT_TOO_LARGE and 6 more |
| [CONSTVAL.C](../src/expr/CONSTVAL.C) | ovr115_TVALUE | expressions: parses a constant expression and returns its long value, else reports "Constant expression required" | CONST_EXPR_VALUE_BODY |
| [CONVERT.C](../src/expr/CONVERT.C) | ovr060_C7UNIT | expressions: conversions; dereference, address-of, array/function decay, rvalue, casts, enum to int, usual arithmetic conversions, with pointer-conversion warnings | MAKE_DEREF_NODE, MAKE_DEREFERENCE, C7CHAIN, MAKE_ADDRESS_OF, CONVERT_EXPR_TO_TYPE and 14 more |
| [EXPRCHK.C](../src/expr/EXPRCHK.C) | ovr057_C120UNIT | expression semantic checks (subscripts, pointers, integral operands) | SCALE_BY_ELEMENT_SIZE, CHECK_OPERAND_KINDS, PREPARE_BINARY_OPERANDS, SCALE_POINTER_OPERAND, ELIDE_COPY_ASSIGN and 14 more |
| [EXPRDISP.C](../src/expr/EXPRDISP.C) | ovr056_C78UNIT | expression builder dispatch | RESOLVE_SYMBOL_REFERENCE, ANALYZE_EXPRESSION, ANALYZE_AND_DECAY |
| [EXPRMAKE.C](../src/expr/EXPRMAKE.C) | ovr130_C85UNIT | expressions: expression-node constructors (binary, leaf, constant, real, bitfield), retyping and narrowing, compound assignment and post-increment expansion, side-effect test | EXPR_POOL_IS_RESET, RESET_EXPR_POOL, NEW_EXPR_NODE, NEW_EXPR_LEAF, NEW_EXPR_NODE_MODE and 17 more |
| [EXPRNOD2.C](../src/expr/EXPRNOD2.C) | ovr113_C58UNIT | expressions: second set of expression-node constructors and rewriting of compound assignment and post-increment trees with temporaries; probably reached through back-end hooks | BCC_NODE_RESET, BCC_NODE_BINARY, BCC_NODE_MODE, BCC_NODE_INTEGER, NEW_BITFIELD_NODE_ALT and 8 more |
| [EXPRPACK.C](../src/expr/EXPRPACK.C) | ovr097_C42UNIT | expressions: packs expression trees into compact records in a separate pool and rebuilds them; used for inline bodies and default arguments, with pool mark/reset | PACK_EXPR_TREE, UNPACK_EXPR_TREE, EXPR_BANK_MARK, EXPR_BANK_RESET |
| [EXPRPARS.C](../src/expr/EXPRPARS.C) | ovr125_C119UNIT | expressions: precedence parser (PARSE_EXPRESSION), unary operators, identifiers, subscripts, calls and arguments, assignment and pointer compatibility checks, conversions (STCVT*) | PARSE_EXPRESSION, STEVALN, STUNARY, STDEFARG, PARSE_TYPE_NAME_PAREN and 32 more |
| [EXPRPOOL.C](../src/expr/EXPRPOOL.C) | ovr088_C234UNIT | expressions: expression node pool: allocate/free nodes and trees, constants, temporaries, null pointer constants, copying and comparing trees | TOKEN_TO_OPERATOR, ALLOC_EXPR_NODE, RESET_EXPR_POOL_ALT, FREE_EXPR_TREE, MAKE_INT_CONSTANT and 16 more |
| [INLINEXP.C](../src/expr/INLINEXP.C) | ovr090_C233UNIT | inline function expansion | PARSE_INLINE_STATEMENTS, PARSE_INLINE_STATEMENT, PARSE_INLINE_BLOCK, EXPR_REGISTER_NEED, SUBSTITUTE_LVALUE_PARAM and 16 more |
| [LOWEREXP.C](../src/expr/LOWEREXP.C) | ovr095_C40UNIT | expressions: lowers expression trees before code generation, probably turning member-pointer constants into initialized temporaries | LOWER_OP48_TO_TEMP_SYMBOL, MAKE_STEP_CONSTANT, LOWER_EXPR_TREE, LOWER_EXPRESSION |
| [SIMPLIFY.C](../src/expr/SIMPLIFY.C) | ovr096_C239UNIT | tree simplifier and constant arithmetic (SIMPLIFY_*, FOLD_*) | FOLD_ADD_SIGNED, FOLD_ADD_UNSIGNED, FOLD_SUB_SIGNED, FOLD_SUB_UNSIGNED, FOLD_MUL_SIGNED and 47 more |
| [TRUNCVAL.C](../src/expr/TRUNCVAL.C) | ovr110_CODEMASK | expressions: truncates a long constant to a given width, with or without sign extension, using the int, char and long masks | CODE_MASK |
| [UNARYOP.C](../src/expr/UNARYOP.C) | ovr059_C6BUILD | unary-operator expression builders | C6PRE, BUILD_DEREF, C6PRED, C6KIND, BUILD_ADDRESS_OF and 4 more |

## diag

Messages (8 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [DIAG.C](../src/diag/DIAG.C) | ovr078_C25UNIT | diagnostic helpers (REPORT_DIAGNOSTIC_*, SKIP_TO_SYNC_TOKEN) | APPEND_NAME_BYTE, APPEND_NAME_TEXT, REPORT_DIAGNOSTIC_AT, REPORT_DIAGNOSTIC, REPORT_DIAGNOSTIC_LINE and 8 more |
| [DIAGFMT.C](../src/diag/DIAGFMT.C) | seg004_RG4A | diagnostics: BCC_FORMAT_DIAGNOSTIC prints one message line: kind, file name, line number, message text with arguments, and the function name | BCC_FORMAT_DIAGNOSTIC |
| [ERRREPT.C](../src/diag/ERRREPT.C) | seg004_R5B8B | diagnostics: REPORT_ERROR prints an error message, counts it, and stops the compile through a long jump when the error limit is reached | REPORT_ERROR |
| [FATAL.C](../src/diag/FATAL.C) | seg004_R5B44 | diagnostics: REPORT_FATAL, prints a fatal message and ends the compilation | REPORT_FATAL |
| [MESSAGES.C](../src/diag/MESSAGES.C) | ovr092_C71MSG | diagnostic message table | - |
| [MSGGET.C](../src/diag/MSGGET.C) | seg004_MSGGET | diagnostics: returns the text of a message number from TCC's message table, loading its overlay image first | BCC_MESSAGE_TEXT |
| [TYPESPEL.C](../src/diag/TYPESPEL.C) | ovr086_C33UNIT | diagnostics: spells types, symbols, members, operators and call signatures as text for messages | APPEND_CHAR, APPEND_TEXT, APPEND_SYMBOL_NAME, APPEND_PARAM_LIST, APPEND_TYPE_SPELLING and 11 more |
| [WARNREPT.C](../src/diag/WARNREPT.C) | seg004_R5BED | diagnostics: REPORT_WARNING prints a warning when that warning is enabled, counts it, and stops the compile when the warning limit is reached | REPORT_WARNING |

## codegen

Code generator: operations, registers, optimisation, code bytes (33 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [BITFIELD.C](../src/codegen/BITFIELD.C) | ovr174_C215UNIT | bitfield load, store and increment | GENERATE_BITFIELD_LOAD, GENERATE_BITFIELD_STORE, GENERATE_BITFIELD_OP_ASSIGN, GENERATE_BITFIELD_INC_DEC, NEW_SHIFT_NODE |
| [BLKLAYOT.C](../src/codegen/BLKLAYOT.C) | ovr150_C114UNIT | block layout, jump shortening, assembly or object byte output | BEGIN_CODE_STREAM, NEW_CODE_FRAGMENT, CLOSE_CODE_FRAGMENT, START_NEXT_FRAGMENT, ADD_FIXUP and 12 more |
| [BYTEPOOL.C](../src/codegen/BYTEPOOL.C) | ovr146_C221UNIT | code generation: the data byte pool: appends bytes and merges a byte string with an earlier identical copy (probably string literals) | BYTE_POOL_LENGTH, EMIT_VALUE, MERGE_DUPLICATE_BYTES |
| [CGCALL.C](../src/codegen/CGCALL.C) | ovr175_C208UNIT | calls and argument passing | GENERATE_CALL, SPLIT_ARG_LIST_BY_COUNT, COUNT_REGISTER_ARGUMENTS, PUSH_ARGUMENT_LIST, NEXT_REGISTER_ARGUMENT and 7 more |
| [CGDRIVER.C](../src/codegen/CGDRIVER.C) | ovr148_C220UNIT | per-function back-end driver (GENERATE_FUNCTION_CODE) | GENERATE_FUNCTION_CODE, BACKEND_NOOP_HOOK, LOWER_SWITCHES |
| [CGEXPR.C](../src/codegen/CGEXPR.C) | ovr145_C203UNIT | x86 code generation: expression generator | GENERATE_EXPRESSION, EMIT_RETURN_VALUE, EMIT_TEST_ZERO, SEGMENT_REGISTER_CODE, EMIT_COMPARE and 18 more |
| [CGOPER.C](../src/codegen/CGOPER.C) | ovr172_R7MAIN | code generation: GENERATE_OPERATOR generates code for one operator node through the OPERATOR_RULES table, sending conversions to GENERATE_CONVERSION | GENERATE_OPERATOR, GENERATE_CONVERSION |
| [CODENODE.C](../src/codegen/CODENODE.C) | ovr144_C216UNIT | code-node allocators | NEW_CODE_NODE, NEW_VARIABLE_NODE, NEW_PLAIN_CODE_NODE, NEW_CONSTANT_NODE, MARK_VARIABLE_ACCESS |
| [CODEOP.C](../src/codegen/CODEOP.C) | ovr173_C223UNIT | code generation: maps an expression node to its code operation number through operand-kind tables; probably refines register-variable operands | CODE_OP_FOR_NODE, REFINE_KIND_10_OPERAND_STUB, HIGHEST_SET_BIT, LOWEST_SET_BIT |
| [CODEPASS.C](../src/codegen/CODEPASS.C) | ovr152_C205UNIT | code-node passes and register masks | SIMPLIFY_ZERO_CONST_INSNS, RESERVE_ALL_REGISTERS, RESTORE_RESERVED_REGISTERS, FREE_REGISTER_MASK, BLOCK_FREE_REGISTERS and 15 more |
| [CROSSJMP.C](../src/codegen/CROSSJMP.C) | ovr168_C106UNIT | cross-jumping (merging common code tails) | OPERAND_TREES_EQUAL, COUNT_BLOCK_HISTORY_ENTRIES, SPLIT_COMMON_TAIL, CROSS_JUMP_PASS |
| [EMITBIN.C](../src/codegen/EMITBIN.C) | ovr159_STAOV0F6 | code generation: emits a binary operation using the registers assigned to its operands, adding register moves as needed | EMIT_REG_ASSIGNED_BINARY |
| [EMITBLK.C](../src/codegen/EMITBLK.C) | ovr159_STAOV0F4 | code generation: emits the x86 instructions for one block's code nodes, dispatching on code op and replaying register history | EMIT_BLOCK_INSTRUCTIONS |
| [EMITFPU.C](../src/codegen/EMITFPU.C) | ovr159_STAOV0F7 | code generation: emits an instruction whose operand is on the 8087 stack, with fast-float and stored-symbol variants (probably floating point) | EMIT_EVAL_STACK_INSN |
| [EMITFUNC.C](../src/codegen/EMITFUNC.C) | ovr159_STAOV0F3 | code generation: emits a function body block by block (instruction blocks, inline asm, scope debug hooks, jumps and returns) | EMIT_FUNCTION_BODY |
| [EMITHELP.C](../src/codegen/EMITHELP.C) | ovr159_STAOV0F5 | code generation: replaces a code node with a call to a named run-time helper and emits the near or far call | EMIT_HELPER_CALL_FOR_NODE |
| [EMITHIST.C](../src/codegen/EMITHIST.C) | ovr159_STAOV0F8 | code generation: replays the register history entries for an instruction (register moves, pushes, pops, spills) before emitting it | EMIT_REGISTER_HISTORY |
| [EMITINSN.C](../src/codegen/EMITINSN.C) | ovr158_C104UNIT | instruction emitters (EMIT_INSN_*) | EMIT_INSN_NO_OPERANDS, EMIT_INSN_STACK_REG, EMIT_INSN_VAR_REG, EMIT_INSN_REG, EMIT_INSN_NODE and 15 more |
| [FLOWBLK.C](../src/codegen/FLOWBLK.C) | ovr143_C113UNIT | flow-graph blocks for the code generator | NEW_BLOCK, NEW_ASM_STATEMENT_BLOCK, INIT_FUNCTION_STATE, NEW_SCOPE_ENTER_BLOCK, NEW_SWITCH_BLOCK and 18 more |
| [FRAME.C](../src/codegen/FRAME.C) | ovr156_C207UNIT | prologue/epilogue and frame offsets | EMIT_PROLOGUE, EMIT_FRAME_ALLOCATE, EMIT_FRAME_TEARDOWN, EMIT_EPILOGUE, CLEAR_VARIABLE_TABLE and 4 more |
| [INITDATA.C](../src/codegen/INITDATA.C) | ovr171_STAOV15F | code generation: emits the bytes of a constant initialiser (integers, float/double from long double, addresses through hooks); reports illegal initialisation | EMIT_INITIALIZER_VALUE_FAR |
| [INTRINS.C](../src/codegen/INTRINS.C) | ovr178_C214UNIT | intrinsic calls, __emit__ | GENERATE_ARGUMENTS_BY_WEIGHT, GENERATE_INTRINSIC_CALL, EMIT_INLINE_ARGUMENTS, CHECK_EMIT_ARGUMENTS, CHECK_EMIT_ARGUMENT_LIST |
| [JUMPOPT.C](../src/codegen/JUMPOPT.C) | ovr167_C105UNIT | jump optimisation | RESOLVE_JUMP_TARGETS, OPTIMIZE_JUMPS, IS_JUMP_ONLY_BLOCK, IS_BLOCK_EMPTY, IS_SKIPPABLE_JUMP_TARGET and 10 more |
| [OUTINIT.C](../src/codegen/OUTINIT.C) | ovr137_STOVR141 | code generation: initialises the code-output pools and opens the object file or the assembly output file | INIT_CODEGEN_POOLS |
| [PEEPHOLE.C](../src/codegen/PEEPHOLE.C) | ovr169_C101UNIT | peephole pass over the code-node list: tracks register contents, drops redundant loads | CLEAR_REGISTER_SLOTS, CLEAR_SLOTS_BY_MASK, REGISTER_HOLDS_VALUE, FIND_ASSIGNED_REGISTER, MARK_REDUNDANT_OPERAND and 1 more |
| [REGALLOC.C](../src/codegen/REGALLOC.C) | ovr154_C204UNIT | register allocator | ALLOCATE_REGISTERS, TREE_USES_REGISTER_MASK, COLLECT_REGISTER_HINTS, NARROW_REGISTER_HINT, ALLOCATE_BLOCK_REGISTERS and 17 more |
| [REGMOVOP.C](../src/codegen/REGMOVOP.C) | ovr159_STAG001 | code generation: picks one of two register-to-register opcodes for a code op from the opcode descriptor table | REG_MOVE_OPCODE |
| [REGVARS.C](../src/codegen/REGVARS.C) | ovr153_C212UNIT | register variable allocation | ASSIGN_REGISTER_VARIABLES, FIND_BEST_REGISTER_VARIABLE, MARK_BLOCK_TREE_REGISTERS, LOWEST_SET_BIT_INDEX, REGISTER_VARIABLE_SCORE and 3 more |
| [SAVEREGS.C](../src/codegen/SAVEREGS.C) | ovr155_C109UNIT | code generation: 8087 support (floating-point operations, compares, stores, the 8087 register stack) and the saved-register pushes | OPERAND_KIND_OPCODE_DELTA, SWAP_OPERAND_OPCODE, GEN_FPU_BINARY_OP, GEN_FPU_COMPARE, FPU_STORE_NODE_6C and 18 more |
| [STMTBLK.C](../src/codegen/STMTBLK.C) | ovr055_C77UNIT | code generation: parser-to-back-end interface; appends function, scope, jump, return and expression blocks to the flow graph only while code generation is enabled | NEW_LABEL_IF_ENABLED, START_FUNCTION_STATE, FINISH_FUNCTION_STATE, APPEND_SCOPE_ENTER_BLOCK, APPEND_SCOPE_EXIT_BLOCK and 20 more |
| [STORAGE.C](../src/codegen/STORAGE.C) | ovr054_C76UNIT | code generation: queries and setters for symbol storage records and type classes, runtime helper symbol declaration, parameter counts; probably called through back-end hooks | STORAGE_INTRINSIC_NUMBER, STORAGE_SEGMENT, SYMBOL_CATEGORY, TYPE_CLASS_BYTE, STORAGE_TYPE_CLASS and 20 more |
| [SWITCH.C](../src/codegen/SWITCH.C) | ovr149_C209UNIT | switch lowering (compare tree, table scan, jump table) | LINK_NODE, LOWER_SWITCH, LOWER_SWITCH_TABLE_SCAN, LOWER_SWITCH_COMPARES, LOWER_SWITCH_JUMP_TABLE and 3 more |
| [VARUSES.C](../src/codegen/VARUSES.C) | ovr151_STAOV087 | registers: tallies loop-weighted uses of each variable over the code-node list, probably to score register-variable candidates | TALLY_WEIGHTED_USES |

## inlasm

`asm` operands (3 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [ASMCODE.C](../src/inlasm/ASMCODE.C) | ovr139_C84UNIT | code-byte emitter and inline-asm instruction encoder | EMIT_CODE_BYTE, EMIT_CODE_WORD, REGISTER_ENCODING, DEFINE_ASM_LABEL, ADD_ASM_JUMP and 19 more |
| [ASMENC.C](../src/inlasm/ASMENC.C) | ovr166_C222UNIT | inline assembly encoder | ENCODE_ASM_SYMBOL, PARSE_ASM_MEMBER_ALT, PARSE_ASM_JUMP_LABEL_ALT |
| [ASMENC2.C](../src/inlasm/ASMENC2.C) | ovr085_C227UNIT | inline assembly encoder (second copy, other pools) | FIND_ASM_MEMBER, ENCODE_ASM_SYMBOL_ALT, PARSE_ASM_MEMBER, PARSE_ASM_JUMP_LABEL |

## output

Object, assembly and debug output (11 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [ASMDATA.C](../src/output/ASMDATA.C) | ovr177_C102UNIT | assembly text output (-S) | EMIT_PROC_BEGIN, RESERVE_DATA_BYTES, ALIGN_ASM_DATA_EVEN, EMIT_DB_DATA, EMIT_PROC_OR_LABEL and 9 more |
| [ASMEXTRN.C](../src/output/ASMEXTRN.C) | ovr165_C218UNIT | assembly text output (-S): externals and COMM declarations, function debug information, hex byte lists, symbol names | EMIT_HEX_BYTE_LIST, EMIT_ASM_EXTERNALS, EMIT_ASM_FUNCTION_DEBUG, EMIT_ASM_SYMBOL_NAME |
| [ASMSYMS.C](../src/output/ASMSYMS.C) | ovr111_C56UNIT | assembly text output (-S): end-of-module symbol declarations (EXTRN, PUBLIC, COMM, EQU), ?debug hex records and symbol name text | NEEDS_CPP_MANGLING, DEBUG_NUMBERS, DUMP_ONE, DUMP_ALL, DUMP_NODE and 2 more |
| [ASMTEXT.C](../src/output/ASMTEXT.C) | ovr176_C107UNIT | assembly text output (-S): instruction and operand text | EMIT_HEX_BYTE, EMIT_DEBUG_B_DIRECTIVE, EMIT_DEBUG_E_DIRECTIVE, DEFINE_LABEL_ASM, ADD_JUMP_ASM and 18 more |
| [DEBUGREC.C](../src/output/DEBUGREC.C) | ovr119_C127UNIT | debug information records | TYPE_MEMCHECK, BCC_SYMBOL_SWEEP, EMIT_DEBUG_TYPE, EMIT_DEBUG_MEMBER_PTR_TYPE, EMIT_DEBUG_METHOD_TYPE and 11 more |
| [HUGEDATA.C](../src/output/HUGEDATA.C) | ovr070_C17UNIT | data output: huge and far arrays: defines the data segments a huge object needs and emits array data bank by bank | C17MEASURE, DEFINE_HUGE_DATA_SEGMENTS, EMIT_HUGE_DATA, BEGIN_ARRAY_DATA, NEXT_DATA_BANK and 1 more |
| [OBJPUBS.C](../src/output/OBJPUBS.C) | ovr112_C231UNIT | object output: EXTDEF and PUBDEF records with mangled names, and function debug records | EMIT_EXTDEF_PUBDEF_RECORDS, EMIT_FUNCTION_DEBUG_RECORD, ADD_EXTDEF_ENTRY, EMIT_PUBDEF_RECORD, OBJ_PUT_SYMBOL_NAME |
| [OBJSEGS.C](../src/output/OBJSEGS.C) | ovr142_C108UNIT | object output: segment, group and data-buffer manager | DEFINE_SEGMENT, DEFINE_SEGMENT_FIXED_ID, SELECT_SEGMENT, CURRENT_SEGMENT_SIZE, FIND_SEGMENT and 10 more |
| [OBJSYMS.C](../src/output/OBJSYMS.C) | ovr134_C100UNIT | object output: OMF symbol records and Turbo Debugger comment records | EMIT_OBJ_SYMBOLS, EMIT_TYPE_DEBUG_INFO, EMIT_ENUM_DEBUG_INFO, EMIT_STRUCT_DEBUG_INFO, EMIT_DEBUG_SYMBOL_ENTRY and 7 more |
| [OMFWRITE.C](../src/output/OMFWRITE.C) | ovr141_C117UNIT | OMF object-file writer (OBJ_*) | OBJ_RESET_RECORD, OBJ_PUT_BYTE, OBJ_PUT_INDEX, OBJ_RECORD_LENGTH, OBJ_PUT_NAME and 16 more |
| [SRCSEGS.C](../src/output/SRCSEGS.C) | ovr157_C82UNIT | object output: numbered records tying source files to code segments (new, clone on segment change, find by serial); probably for line-number debug records | NEW_SERIAL_NODE, CLONE_NODE_KEEP_SERIAL, CLONE_NODE_NEW_SERIAL, FIND_NODE_BY_SERIAL |

## heap

Far-memory heap and pools (the `HP*`, `RH*` and bank files are Borland's heap library) (78 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [BANKINIT.C](../src/heap/BANKINIT.C) | seg005_R5CLEAN | far-memory heap: INIT_EMS_EXT_BANKS sets up the EMS and extended-memory banks when their limits allow | INIT_EMS_EXT_BANKS |
| [EMSBANK.C](../src/heap/EMSBANK.C) | seg002_RG2BEND | far-memory heap: the EMS bank; read, write and move nodes and find free space in EMS pages, INIT_EMS_BANK, and the empty null bank | INIT_NULL_BANK, CALL_SELF_FOREVER_RG2BEND, EMS_READ_NODE, EMS_WRITE_NODE, EMS_MOVE_NODE and 2 more |
| [EXTBANK.C](../src/heap/EXTBANK.C) | seg002_RG2BMID | far-memory heap: the extended-memory bank; read, write and move nodes and find free space there, and INIT_EXT_BANK sets the bank up | EXT_READ_NODE, EXT_WRITE_NODE, EXT_MOVE_NODE, EXT_FIND_FREE_NODE, INIT_EXT_BANK |
| [GETSTAT.C](../src/heap/GETSTAT.C) | seg002_GETSTAT | far-memory heap: returns HEAP_STATUS, the result of the last heap call | BCC_READ_STATUS |
| [HEAPMAIN.C](../src/heap/HEAPMAIN.C) | seg002_RG2BTAIL | far-memory heap: main heap set-up (INIT_MAIN_HEAP), conventional bank, swap-file bank, handle pointers, segment pinning and block moves | HANDLE_ITEM_POINTER, PIN_SEGMENT, UNPIN_SEGMENT, CONV_FIND_FREE_NODE, RH_ROUND_REQUEST and 12 more |
| [HPADDFRE.C](../src/heap/HPADDFRE.C) | seg002_RHFADD | far-memory heap: ADD_FREE_NODE links a node into the free list | ADD_FREE_NODE |
| [HPALLOC.C](../src/heap/HPALLOC.C) | seg002_RH110A | far-memory heap: HEAP_ALLOC_NODE allocates a node: rounds the request, reclaims or extends space, first fit on the free list, then the request bank | HEAP_ALLOC_NODE |
| [HPALLOCH.C](../src/heap/HPALLOCH.C) | seg002_RH1B9A | far-memory heap: the far allocation entry: allocates a node and a handle item pointing at it | HEAP_ALLOC_HANDLE |
| [HPAVAIL.C](../src/heap/HPAVAIL.C) | seg002_RH0D8E | far-memory heap: RH_AVAILABLE_SPACE returns the free space in the active heap, probably less a reserve kept for overlay code nodes | RH_AVAILABLE_SPACE |
| [HPCOPYD.C](../src/heap/HPCOPYD.C) | seg002_RG2A4 | far-memory heap: RH_COPY_DESCRIPTOR copies a node descriptor's data bytes from one bank's descriptor table to another's | RH_COPY_DESCRIPTOR |
| [HPDEFTAG.C](../src/heap/HPDEFTAG.C) | seg002_R3504 | far-memory heap: returns the default owner tag for new heap nodes | GET_DEFAULT_OWNER_TAG |
| [HPDESC.C](../src/heap/HPDESC.C) | seg002_RG2A | far-memory heap: the descriptor table: grow it, release flagged entries, prepare it for a request | RH_GROW_DESCRIPTORS, RH_RELEASE_FLAGGED, RH_PREPARE_DESCRIPTORS |
| [HPDISP.C](../src/heap/HPDISP.C) | seg002_RG2B | far-memory heap: RH_HEAP_DISPATCH calls a bank's operation, RH_UPDATE_NODE_ADDRESS reports a node's address, BCC_POOL_RESOLVE_WORD finds a handle's node and bank | RH_HEAP_DISPATCH, RH_UPDATE_NODE_ADDRESS, BCC_POOL_RESOLVE_WORD |
| [HPDOSCLS.C](../src/heap/HPDOSCLS.C) | seg002_RH4674 | far-memory heap: RH_DOS_CLOSE closes a file handle (DOS 3Eh), used for the swap file | RH_DOS_CLOSE |
| [HPDOSDEL.C](../src/heap/HPDOSDEL.C) | seg002_RH4664 | far-memory heap: RH_DOS_DELETE deletes a file (DOS 41h), used for the swap file | RH_DOS_DELETE |
| [HPDOSDUP.ASM](../src/heap/HPDOSDUP.ASM) | seg002_RHDOSDUP | RH_DOS_DUP duplicates a file handle (DOS 45h) for the overlay manager; named here, after its neighbours HPDOSCLS, HPDOSDEL and HPDOSIO: in 2.0 the function is the head of OVRMGR.ASM, in 1.01 it stands after HPDOSCLS at the end of seg002 | RH_DOS_DUP |
| [HPDOSIO.ASM](../src/heap/HPDOSIO.ASM) | seg002_RG2CREST | the DOS file calls (open, create, read, write, seek) of the swap file and the overlay manager | RH_DOS_OPEN, RH_DOS_CREATE, RH_DOS_READ, RH_DOS_WRITE, RH_DOS_SEEK |
| [HPEMSREL.C](../src/heap/HPEMSREL.C) | seg002_RH3CDD | far-memory heap: RELEASE_EMS_BANK frees the EMS bank's handle | RELEASE_EMS_BANK |
| [HPEVICT.C](../src/heap/HPEVICT.C) | seg002_RG2A6 | far-memory heap: moves a node's contents out to another bank (RH_TRY_FLAG20) or to bank 5 (RH_TRY_FLAG40) and frees its place; clears ring entries | RH_TRY_FLAG20, RH_TRY_FLAG40, RH_CLEAR_TAG_ENTRY |
| [HPEXTEND.C](../src/heap/HPEXTEND.C) | seg002_RH180E | far-memory heap: EXTEND_HEAP grows the heap by an amount and returns the new free node | EXTEND_HEAP |
| [HPEXTREL.C](../src/heap/HPEXTREL.C) | seg002_RH3F7E | far-memory heap: RH_CALL_EXT_RELEASE releases the extended-memory bank through the overlay manager's OVR_RELEASE_EXT_MEMORY | RH_CALL_EXT_RELEASE |
| [HPFIXHI.C](../src/heap/HPFIXHI.C) | seg002_RH12D3 | far-memory heap: ALLOC_FIXED_HIGH allocates a node fixed at the high end of the heap, reclaiming and gathering free space as needed | ALLOC_FIXED_HIGH |
| [HPFIXLO.C](../src/heap/HPFIXLO.C) | seg002_RH1222 | far-memory heap: ALLOC_FIXED_LOW allocates a node fixed at the low end of the heap, reclaiming and gathering free space as needed | ALLOC_FIXED_LOW |
| [HPFREEHB.C](../src/heap/HPFREEHB.C) | seg002_RH1C4F | far-memory heap: frees a handle's block (FREE_HANDLE_BLOCK) | FREE_HANDLE_BLOCK |
| [HPFREETG.C](../src/heap/HPFREETG.C) | seg002_R25FF | far-memory heap: FREE_TAG_NODES releases every heap node owned by a given tag | FREE_TAG_NODES |
| [HPGATHER.C](../src/heap/HPGATHER.C) | seg002_RH19FB | far-memory heap: GATHER_ALL_FREE_SPACE moves nodes so all free space forms one block at the high end | GATHER_ALL_FREE_SPACE |
| [HPGATHHI.C](../src/heap/HPGATHHI.C) | seg002_RH0F0A | far-memory heap: GATHER_FREE_AT_HIGH_END moves nodes to collect a free block of the needed size at the high end of the heap | GATHER_FREE_AT_HIGH_END |
| [HPGATHLO.C](../src/heap/HPGATHLO.C) | seg002_RH100A | far-memory heap: GATHER_FREE_AT_LOW_END moves nodes to collect a free block of the needed size at the low end of the heap | GATHER_FREE_AT_LOW_END |
| [HPGETITM.C](../src/heap/HPGETITM.C) | seg002_RH0349 | far-memory heap: takes a free handle item from the first heap page with room, adding a page when needed | HEAP_ALLOC_ITEM |
| [HPGROW.C](../src/heap/HPGROW.C) | seg002_RH1AE0 | far-memory heap: GROW_HEAP_TO grows the heap up to a requested top, used after TASM or TLINK has run | GROW_HEAP_TO |
| [HPHSIZE.C](../src/heap/HPHSIZE.C) | seg002_RH2C48 | far-memory heap: HANDLE_BLOCK_SIZE returns the size of the block behind a handle | HANDLE_BLOCK_SIZE |
| [HPINBNK5.C](../src/heap/HPINBNK5.C) | seg002_RH2C7B | far-memory heap: HANDLE_IN_BANK_5 tells whether a handle's node currently lives in bank 5 | HANDLE_IN_BANK_5 |
| [HPINITBK.C](../src/heap/HPINITBK.C) | seg002_RH1893 | far-memory heap: INIT_BANK builds the descriptor table and free list of a newly set-up bank | INIT_BANK |
| [HPNEWB5.C](../src/heap/HPNEWB5.C) | seg002_RH19BD | far-memory heap: NEW_BANK5_NODE allocates a node in bank 5 | NEW_BANK5_NODE |
| [HPNEWPG.C](../src/heap/HPNEWPG.C) | seg002_RG2A2 | far-memory heap: RH_NEWPAGE allocates a heap node of the active heap's page size | RH_NEWPAGE |
| [HPOWNTAG.C](../src/heap/HPOWNTAG.C) | seg002_R3513 | far-memory heap: allocates and frees the owner tags that group heap nodes for release together | ALLOCATE_OWNER_TAG, FREE_OWNER_TAG |
| [HPPUTITM.C](../src/heap/HPPUTITM.C) | seg002_RH03B6 | far-memory heap: returns a handle item to its page and frees the page when it empties | HEAP_FREE_ITEM |
| [HPRCLNOD.C](../src/heap/HPRCLNOD.C) | seg002_RH0DCB | far-memory heap: RH_RECLAIM_NODE decides whether a node can be given up to make room, moving it to another bank (flag 20h) or discarding it (flag 40h) | RH_RECLAIM_NODE |
| [HPRCLSPC.C](../src/heap/HPRCLSPC.C) | seg002_RG2A7 | far-memory heap: RECLAIM_FOR_SPACE walks the nodes, giving up reclaimable ones until the needed space is free | RECLAIM_FOR_SPACE |
| [HPRELCB.C](../src/heap/HPRELCB.C) | seg002_R19EC | far-memory heap: BCC_RESIDENT_RELEASE_CALLBACK, a release callback that unlinks a pool node and returns 0 | BCC_RESIDENT_RELEASE_CALLBACK |
| [HPRELFIX.C](../src/heap/HPRELFIX.C) | seg002_RH0826 | far-memory heap: RH_RELEASE_SPECIAL releases a fixed node through UNFIX_LOW_NODE or UNFIX_HIGH_NODE | RH_RELEASE_SPECIAL |
| [HPRELND.C](../src/heap/HPRELND.C) | seg002_RH0845 | far-memory heap: RH_RELEASE_DESCRIPTOR frees a node: drops its bank copy and ring entry, unfixes it, and returns it to the free list | RH_RELEASE_DESCRIPTOR |
| [HPRESIZE.C](../src/heap/HPRESIZE.C) | seg002_RG2A9 | far-memory heap: RESIZE_NODE grows or shrinks a node in place or by moving it, with SWAP_WITH_FREE_NODE exchanging a node with a free one | SWAP_WITH_FREE_NODE, RESIZE_NODE |
| [HPRESIZH.C](../src/heap/HPRESIZH.C) | seg002_RH1441 | far-memory heap: RESIZE_HANDLE_BLOCK changes the size of the block behind a handle | RESIZE_HANDLE_BLOCK |
| [HPRING.C](../src/heap/HPRING.C) | seg002_RG2A8 | far-memory heap: the 256-slot handle ring; RING_PUSH_NODE records a node as newest and tags or untags older ones, RING_ADVANCE_CURSOR moves the tag cursor | RING_PUSH_NODE, RING_ADVANCE_CURSOR |
| [HPSHRINK.C](../src/heap/HPSHRINK.C) | seg002_RH1A2F | far-memory heap: shrinks the heap to a given size (SHRINK_HEAP_TO) | SHRINK_HEAP_TO |
| [HPSHRNKH.C](../src/heap/HPSHRNKH.C) | seg002_R1A1A | far-memory heap: SHRINK_HEAP_FULLY shrinks the heap as far as it will go and returns the new top | SHRINK_HEAP_FULLY |
| [HPSHRNKN.C](../src/heap/HPSHRNKN.C) | seg002_RH1399 | far-memory heap: SHRINK_NODE shrinks a node and returns the freed tail to the free list | SHRINK_NODE |
| [HPSHUTDN.C](../src/heap/HPSHUTDN.C) | seg002_RH2D67 | far-memory heap: at exit releases the swap, EMS and extended-memory banks and shuts the overlay manager down | SHUTDOWN_HEAP_BANKS |
| [HPSLICE.C](../src/heap/HPSLICE.C) | seg002_RG2A1 | far-memory heap: RHSLICE splits a free node to a requested size; RH_COALESCE_FREE and RH_MARK_FREE_AND_MERGE merge free neighbours | RHSLICE, RH_COALESCE_FREE, RH_MARK_FREE_AND_MERGE |
| [HPSPACE.C](../src/heap/HPSPACE.C) | seg002_R36F7 | far-memory heap: HEAP_SPACE_BELOW_LIMIT returns the heap space still available below the limit | HEAP_SPACE_BELOW_LIMIT |
| [HPSTUBEM.C](../src/heap/HPSTUBEM.C) | seg002_RH3CE7 | far-memory heap: RH_SELF_CALL_AFTER_EMS_BANK, an empty function that nothing calls, probably a placeholder kept from Borland's source | RH_SELF_CALL_AFTER_EMS_BANK |
| [HPSTUBIN.C](../src/heap/HPSTUBIN.C) | seg002_RH2CA7 | far-memory heap: RH_SELF_CALL_BEFORE_INIT, an empty function that nothing calls, probably a placeholder kept from Borland's source | RH_SELF_CALL_BEFORE_INIT |
| [HPSTUBIO.C](../src/heap/HPSTUBIO.C) | seg002_RH45DE | far-memory heap: RH_SELF_CALL_BEFORE_DOS_IO, an empty function that nothing calls, probably a placeholder kept from Borland's source | RH_SELF_CALL_BEFORE_DOS_IO |
| [HPSTUBOV.C](../src/heap/HPSTUBOV.C) | seg002_RH45D6 | far-memory heap: RH_SELF_CALL_AFTER_OVR_CODE, an empty function that nothing calls, probably a placeholder kept from Borland's source | RH_SELF_CALL_AFTER_OVR_CODE |
| [HPSTUBSW.C](../src/heap/HPSTUBSW.C) | seg002_RH38FB | far-memory heap: RH_SELF_CALL_AFTER_SWAP_BANK, an empty function that nothing calls, probably a placeholder kept from Borland's source | RH_SELF_CALL_AFTER_SWAP_BANK |
| [HPSWPDIS.C](../src/heap/HPSWPDIS.C) | seg002_RH38C7 | far-memory heap: DISCARD_SWAP_BANK closes and deletes a swap-file bank | DISCARD_SWAP_BANK |
| [HPTAG.C](../src/heap/HPTAG.C) | seg002_RH0C40 | far-memory heap: TAG_NODE marks a node as tagged, adds its size to the tagged total and tells its bank | TAG_NODE |
| [HPUNFXHI.C](../src/heap/HPUNFXHI.C) | seg002_RH07D4 | far-memory heap: UNFIX_HIGH_NODE releases a node that was fixed at the high end of the heap | UNFIX_HIGH_NODE |
| [HPUNFXLO.C](../src/heap/HPUNFXLO.C) | seg002_RH077F | far-memory heap: UNFIX_LOW_NODE releases a node that was fixed at the low end of the heap | UNFIX_LOW_NODE |
| [HPUNTAG.C](../src/heap/HPUNTAG.C) | seg002_RH0C86 | far-memory heap: UNTAG_NODE clears a node's tagged flag and tells its bank | UNTAG_NODE |
| [MEMINIT.C](../src/heap/MEMINIT.C) | seg005_C5INIT | far-memory heap: start-up memory initialisation; sets up the main heap with the out-of-memory handler, gives the regions between two start-up marks to the heap | INIT_MEMORY_MANAGER |
| [OOMHAND.C](../src/heap/OOMHAND.C) | seg005_C5CB | far-memory heap: out-of-memory callback; frees the name and hash pools, then reports "Out of memory" and exits or reports it as fatal | OUT_OF_MEMORY_HANDLER |
| [OWNERTAG.C](../src/heap/OWNERTAG.C) | seg002_R34F0 | far-memory heap: SET_DEFAULT_OWNER_TAG stores the owner tag the heap gives new nodes | SET_DEFAULT_OWNER_TAG |
| [POOLINIT.C](../src/heap/POOLINIT.C) | seg002_RH1B1C | far-memory heap: POOL_INIT allocates a pool's bank-0 block and keeps its segment in the pool's handle word | POOL_INIT |
| [POOLMARK.C](../src/heap/POOLMARK.C) | seg005_STPAIR | far-memory heap: saves and restores the length mark of the malloc pool (mark and release) | SAVE_MALLOC_POOL_MARK_BODY, RESTORE_MALLOC_POOL_MARK |
| [POOLS.C](../src/heap/POOLS.C) | ovr121_C237UNIT | memory: growable near pools (segment, capacity, used, free list): allocate, reuse, free, trim | POOL_ALLOC_REUSE, POOL_FREE_ITEM, POOL_ALLOC, POOL_TRIM, POOL_SET_USED |
| [RHAPI.C](../src/heap/RHAPI.C) | seg002_RHAPI | far-memory heap: nodes, banks (conventional, EMS, extended, swap file), overlay support | SET_NODE_INFO, RH_HANDLE_TRY_FLAG40, ALLOC_BANK5_NODE, C31_SET_MEMORY_LIMIT, C31_MEMORY_LIMIT and 12 more |
| [RHCYCLE.C](../src/heap/RHCYCLE.C) | seg002_RHCYCLE | far-memory heap: RHCYCLE, an empty function that nothing calls | RHCYCLE |
| [RHINIT.C](../src/heap/RHINIT.C) | seg002_RHINIT | far-memory heap: INIT_HEAP, the heap's start-up entry (banks, handle-item pages, hooks) | INIT_HEAP |
| [RHLINK.C](../src/heap/RHLINK.C) | seg002_RHLINK | far-memory heap: inserts a node into the active bank's address-ordered node chain | RHLINK |
| [RHSETCUR.C](../src/heap/RHSETCUR.C) | seg002_RHSETCUR | far-memory heap: moves the active bank's roving cursor past the node just allocated | RHSETCUR |
| [RHSWAP.C](../src/heap/RHSWAP.C) | seg002_RHSWAP | far-memory heap: exchanges a node with the next one in the address chain | RHSWAP |
| [RHUNLINK.C](../src/heap/RHUNLINK.C) | seg002_RHUNLINK | far-memory heap: takes a free node off the free list (it stays in the address chain) | RHUNLINK |
| [RNEWNODE.C](../src/heap/RNEWNODE.C) | seg002_RNEWNODE | far-memory heap: takes a descriptor from the shared free-descriptor list | RNEWNODE |
| [RNOOPS.C](../src/heap/RNOOPS.C) | seg002_RNOOPS | far-memory heap: the empty bank's do-nothing hooks | BANK5_NOOP_NODE_HOOK, BANK5_NOOP_REQUEST_HOOK |
| [RRETNDES.C](../src/heap/RRETNDES.C) | seg002_RRETNDES | far-memory heap: unlinks a node from the address chain and gives back its descriptor | RRETNDES |
| [RT2F09.C](../src/heap/RT2F09.C) | seg002_RT2F09 | far-memory heap: far wrapper that resolves a heap handle word to its bank and node | RESOLVE_HANDLE_FAR |

## overlay

Overlay manager (3 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [OVREXMEM.ASM](../src/overlay/OVREXMEM.ASM) | seg002_RG2BREST | the overlay manager's EMS and extended-memory support (DETECT_EMS, DETECT_EXTENDED_MEMORY; the device name EMMXXXX0) and the heap's far callback table | DETECT_EMS, ALLOCATE_EMS_PAGES, FREE_EMS_HANDLE, DETECT_EXTENDED_MEMORY, CLAIM_EXTENDED_MEMORY and 6 more |
| [OVRLOAD.ASM](../src/overlay/OVRLOAD.ASM) | seg003_R3OVR | OVR_ENSURE_IMAGE_LOADED brings an overlay's code image into memory before a call into it | OVR_ENSURE_IMAGE_LOADED |
| [OVRMGR.ASM](../src/overlay/OVRMGR.ASM) | seg002_RG2CEND | the overlay manager (VROOMM); its publics __OVRINIT, __OVRGROUP and __OvrPrepare are Borland's own names | __OVRINIT, OVR_SHUTDOWN, OVR_READ_AT_OFFSET, __OvrPrepare, C45_SETJUMP and 1 more |

## rtl

Run-time library (50 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [DPRINTF.C](../src/rtl/DPRINTF.C) | seg037_RABBB | run-time library: dprintf (Turbo C 2.01), builds the argument list by hand and passes it to the small console printf RTL_DVPRINTF | RTL_DPRINTF |
| [DVPRINTF.C](../src/rtl/DVPRINTF.C) | seg037_RG39A | run-time library: RTL_DVPRINTF, a small console printf with pascal calling: %d, %x, %c and %s with an l modifier; a newline prints CR LF; an unknown conversion ends the output | RTL_DVPRINTF |
| [EXECMEM.C](../src/rtl/EXECMEM.C) | seg005_R5PAIR | run-time library: shrinks TCC's memory (heap fully, then program top) before running TASM or TLINK, and grows it back afterwards | SHRINK_MEMORY_FOR_EXEC, RESTORE_MEMORY_AFTER_EXEC |
| [FILETIME.C](../src/rtl/FILETIME.C) | ovr109_FILETIME | run-time library: returns a file's DOS date and time stamp through findfirst, or 0; used by the object and assembler output | FILE_TIME |
| [R5ALLOC.C](../src/rtl/R5ALLOC.C) | seg005_R5ALLOC | run-time library: MALLOC allocates a word-rounded block from the malloc pool and returns a far pointer to it | MALLOC |
| [RADDSL.C](../src/rtl/RADDSL.C) | seg013_RADDSL | ADD_TRAILING_BACKSLASH adds a backslash to a directory name (add slash) | ADD_TRAILING_BACKSLASH |
| [RAHELP.ASM](../src/rtl/RAHELP.ASM) | seg038_RAHELP | the cores of the number-to-decimal routines, RTL_ULTOA_CORE and RTL_LTOA_CORE, helpers of RLTOA.ASM and RITOA10.ASM | RTL_ULTOA_CORE, RTL_LTOA_CORE |
| [RATOL.C](../src/rtl/RATOL.C) | seg012_RATOL | Turbo C's run-time library: atol and atoi (RTL_ATOL, RTL_ATOI) | RTL_ATOL, RTL_ATOI |
| [RBSRCH.C](../src/rtl/RBSRCH.C) | seg017_RBSRCH | Turbo C's run-time library: bsearch (BCC_BINARY_SEARCH) | BCC_BINARY_SEARCH |
| [RCHMOD.C](../src/rtl/RCHMOD.C) | seg018_RCHMOD | Turbo C's run-time library: _chmod (DOS 43h) | _chmod |
| [RCLOSE.C](../src/rtl/RCLOSE.C) | seg019_RCLOSE | Turbo C's run-time library: _close (RTL_CLOSE, DOS 3Eh) | RTL_CLOSE |
| [RCOPY.ASM](../src/rtl/RCOPY.ASM) | seg000_RCOPY | the compiler helper F_SCOPY@, which copies a struct; the public is Borland's own name | F_SCOPY@ |
| [RCREAT.C](../src/rtl/RCREAT.C) | seg020_RCREAT | Turbo C's run-time library: _creat (RTL_CREAT, DOS 3Ch) | RTL_CREAT |
| [RDATE.C](../src/rtl/RDATE.C) | seg024_RDATE | Turbo C's run-time library: getdate and gettime (RTL_GETDATE, RTL_GETTIME; DOS 2Ah, 2Ch) | RTL_GETDATE, RTL_GETTIME |
| [RDIV.ASM](../src/rtl/RDIV.ASM) | seg000_RDIV | the compiler helpers for long division, F_LDIV@, F_LUDIV@, F_LMOD@ and F_LUMOD@; the publics are Borland's own names | F_LDIV@, F_LUDIV@, F_LMOD@, F_LUMOD@ |
| [RDOSAH.C](../src/rtl/RDOSAH.C) | seg014_RDOSAH | DOS_CALL_AH calls the DOS function given for AH, like the library's bdos | DOS_CALL_AH |
| [RDOSPTR.C](../src/rtl/RDOSPTR.C) | seg015_RDOSPTR | RTL_DOS_CALL_PTR calls a DOS function that takes a far pointer, like the library's bdosptr | RTL_DOS_CALL_PTR |
| [REXEC.C](../src/rtl/REXEC.C) | seg022_REXEC | Turbo C's run-time library: _exec (RTL_EXEC, DOS 4Bh), behind spawnl | RTL_EXEC |
| [RFFIND.C](../src/rtl/RFFIND.C) | seg023_RFFIND | Turbo C's run-time library: findfirst and findnext (FINDFIRST, FINDNEXT) | FINDFIRST, FINDNEXT |
| [RFILEIO.C](../src/rtl/RFILEIO.C) | ovr140_RFILEIO | the compiler's one buffered output file: CREATE_OUTPUT_FILE, OUTPUT_CHAR, CLOSE_OUTPUT_FILE, DISCARD_OUTPUT_FILE; it only writes | CREATE_OUTPUT_FILE, BCC_OUTPUT_STRING, OUTPUT_CHAR, CLOSE_OUTPUT_FILE, DISCARD_OUTPUT_FILE |
| [RFNSPLIT.C](../src/rtl/RFNSPLIT.C) | seg016_RFNSPLIT | Turbo C's run-time library: fnsplit and fnmerge (FNSPLIT, FNMERGE) | SLICE_TEXT, FNSPLIT, FNMERGE |
| [RGETENV.C](../src/rtl/RGETENV.C) | seg025_RGETENV | run-time library: getenv (Turbo C 2.01), finds a variable in the DOS environment and returns a far pointer to its value | RTL_GETENV |
| [RITOA10.ASM](../src/rtl/RITOA10.ASM) | seg038_RMSET0 | renamed from bc20/bcc's RMSET0.ASM: RTL_ITOA10 writes an int as decimal text (cwd, then the signed core RTL_LTOA_CORE of RAHELP.ASM); it is no memset, which is RMSET.C (seg039) | RTL_ITOA10 |
| [RLMUL.ASM](../src/rtl/RLMUL.ASM) | seg000_RLMUL | the compiler helper for long multiplication, F_LXMUL@; the public is Borland's own name | F_LXMUL@ |
| [RLSEEK.C](../src/rtl/RLSEEK.C) | seg027_RLSEEK | Turbo C's run-time library: lseek (RTL_LSEEK, DOS 42h) | RTL_LSEEK |
| [RLSHL.ASM](../src/rtl/RLSHL.ASM) | seg000_RLSHL | the compiler helper for long shift left, F_LXLSH@; the public is Borland's own name | F_LXLSH@ |
| [RLSHR.ASM](../src/rtl/RLSHR.ASM) | seg000_RLSHR | the compiler helper for unsigned long shift right, F_LXURSH@; the public is Borland's own name | F_LXURSH@ |
| [RLTOA.ASM](../src/rtl/RLTOA.ASM) | seg038_RLTOA | number to decimal text: RTL_ULTOA10 and the long and unsigned ones beside it, like the library's ltoa | RTL_ULTOA10, RTL_LTOA10, RTL_UTOA10 |
| [RMMOVE.C](../src/rtl/RMMOVE.C) | seg042_RMMOVE | Turbo C's run-time library: memmove (RTL_MEMMOVE) | RTL_MEMMOVE |
| [RMSET.C](../src/rtl/RMSET.C) | seg039_RMSET | Turbo C's run-time library: memset (RTL_MEMSET) | RTL_MEMSET |
| [ROPEN.C](../src/rtl/ROPEN.C) | seg028_ROPEN | Turbo C's run-time library: _open (RTL_OPEN, DOS 3Dh) | RTL_OPEN |
| [RPUTS.C](../src/rtl/RPUTS.C) | seg001_RPUTS | WRITE_STDOUT_STRING writes a string to standard output, like the library's fputs; in 1.01 the module also has PRINT_USAGE_AND_EXIT ("Syntax is: TCC [ options ] file[s]"), bc20/bcc's driver/USAGE.C | WRITE_STDOUT_STRING, PRINT_USAGE_AND_EXIT |
| [RREAD.C](../src/rtl/RREAD.C) | seg029_RREAD | Turbo C's run-time library: _read (RTL_READ, DOS 3Fh) | RTL_READ |
| [RSCAT.C](../src/rtl/RSCAT.C) | seg043_RSCAT | Turbo C's run-time library: strcat and strncat (STRING_APPEND, STRING_APPEND_N) | STRING_APPEND, STRING_APPEND_N |
| [RSCMP.C](../src/rtl/RSCMP.C) | seg031_RSCMP | Turbo C's run-time library: strcmp (COMPARE_NAME) | COMPARE_NAME |
| [RSCPY.C](../src/rtl/RSCPY.C) | seg041_RSCPY | Turbo C's run-time library: strcpy and strncpy (STRING_COPY, RTL_STRNCPY) | STRING_COPY, RTL_STRNCPY |
| [RSHAR.ASM](../src/rtl/RSHAR.ASM) | seg000_RSHAR | the compiler helper for signed long shift right (as the instruction SAR), F_LXRSH@; the public is Borland's own name | F_LXRSH@ |
| [RSLEN.C](../src/rtl/RSLEN.C) | seg033_RSLEN | Turbo C's run-time library: strlen (STRING_LENGTH) | STRING_LENGTH |
| [RSTACK.ASM](../src/rtl/RSTACK.ASM) | seg000_RSTACK | the compiler helper F_SPUSH@, which copies a struct to the stack; the public is Borland's own name | F_SPUSH@ |
| [RSTRCHR.C](../src/rtl/RSTRCHR.C) | seg030_RSTRCHR | Turbo C's run-time library: strchr and strrchr (RTL_STRCHR, STRING_FIND_CHAR) | RTL_STRCHR, STRING_FIND_CHAR |
| [RSTRICMP.C](../src/rtl/RSTRICMP.C) | seg032_RSTRICMP | Turbo C's run-time library: stricmp (STRING_COMPARE) | STRING_COMPARE |
| [RSTRUPR.C](../src/rtl/RSTRUPR.C) | seg001_RSTRLOW | renamed from bc20/bcc's RSTRLOW.C: RTL_STRUPR changes a string to upper case through RTL_TOUPPER, the library's strupr; nothing in it makes lower case (strlwr) | RTL_STRUPR |
| [RTOUPPER.C](../src/rtl/RTOUPPER.C) | seg034_RTOUPPER | Turbo C's run-time library: toupper (RTL_TOUPPER) | RTL_TOUPPER |
| [RUNLINK.C](../src/rtl/RUNLINK.C) | seg035_RACCESS | Turbo C's run-time library: unlink: DELETE_FILE deletes a file (DOS 41h) | DELETE_FILE |
| [RVECT.C](../src/rtl/RVECT.C) | seg026_RVECT | run-time library: getvect and setvect (DOS functions 35h and 25h) | RTL_GETVECT, RTL_SETVECT |
| [RWRITE.C](../src/rtl/RWRITE.C) | seg036_RWRITE | Turbo C's run-time library: _write (RTL_WRITE, DOS 40h) | RTL_WRITE |
| [SEARCHP.C](../src/rtl/SEARCHP.C) | seg040_SEARCHP | run-time library: searchpath(); finds a file in the current directory or along PATH | RTL_SEARCHPATH |
| [SETTOP.C](../src/rtl/SETTOP.C) | seg005_R5SETBLK | run-time library: SET_PROGRAM_TOP resizes TCC's memory block (DOS 4Ah) so the program ends at a paragraph | SET_PROGRAM_TOP |
| [TOLOWER.C](../src/rtl/TOLOWER.C) | seg034_TOLOWER | run-time library: tolower() using the _ctype table | TOLOWER |
| [ULDIV10.ASM](../src/rtl/ULDIV10.ASM) | seg038_RAE41 | RTL_ULDIV10 divides the unsigned long in DX:AX by 10 | RTL_ULDIV10 |

## float

80-bit real arithmetic (17 sources).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [I642LD.ASM](../src/float/I642LD.ASM) | seg009_R12EXT | converts a 64-bit integer to an 80-bit real | RTL_INT64_TO_LDOUBLE |
| [LD2DBL.ASM](../src/float/LD2DBL.ASM) | seg008_R11P64 | converts an 80-bit real to a double | RTL_LDOUBLE_TO_DOUBLE |
| [LD2FLOAT.ASM](../src/float/LD2FLOAT.ASM) | seg008_R11P32 | converts an 80-bit real to a float | RTL_LDOUBLE_TO_FLOAT |
| [LD2I64.ASM](../src/float/LD2I64.ASM) | seg009_R12TRUNC | converts an 80-bit real to a 64-bit integer, truncating toward zero | RTL_LDOUBLE_TO_INT64 |
| [LD2LONG.ASM](../src/float/LD2LONG.ASM) | seg009_R12I16 | converts an 80-bit real to a long through LD2I64; out of range gives 80000000h | RTL_LDOUBLE_TO_LONG |
| [LD2ULONG.ASM](../src/float/LD2ULONG.ASM) | seg009_R12I32 | converts an 80-bit real to an unsigned long; out of range gives FFFFFFFFh | RTL_LDOUBLE_TO_ULONG |
| [LDARITH.ASM](../src/float/LDARITH.ASM) | seg006_R9UNIT | adds, subtracts, multiplies and divides 80-bit reals in software, for constant folding (RTL_LDOUBLE_ADD and the rest) | RTL_LDOUBLE_ADDSUB, RTL_LDOUBLE_ADD, RTL_LDOUBLE_SUB, RTL_LDOUBLE_MUL, RTL_LDOUBLE_DIV |
| [LDCMP.ASM](../src/float/LDCMP.ASM) | seg007_R10CMP | compares two 80-bit reals and returns -1, 0 or 1 | RTL_LDOUBLE_COMPARE |
| [LDISNAN.C](../src/float/LDISNAN.C) | seg006_R9SPEC | run-time library: BCC_EXTENDED_HAS_PAYLOAD tests whether an 80-bit real is a NaN (exponent 7FFFh with a mantissa other than infinity's) | BCC_EXTENDED_HAS_PAYLOAD |
| [LDRNDDBL.ASM](../src/float/LDRNDDBL.ASM) | seg008_R11ROUND | rounds an 80-bit real to a double's precision, in place | RTL_LDOUBLE_ROUND_TO_DOUBLE |
| [LDRNDFLT.ASM](../src/float/LDRNDFLT.ASM) | seg008_R11NORM | rounds an 80-bit real to a float's precision, in place | RTL_LDOUBLE_ROUND_TO_FLOAT |
| [LDUNPACK.ASM](../src/float/LDUNPACK.ASM) | seg006_R9UNPACK | unpacks an 80-bit real into the 12-byte work format of LDARITH.ASM | RTL_LDOUBLE_UNPACK |
| [LMULOVF.ASM](../src/float/LMULOVF.ASM) | ovr132_C141UNIT | LMUL_WITH_OVERFLOW, a signed 32-bit multiply that reports overflow, for constant folding | LMUL_WITH_OVERFLOW |
| [LONG2LD.ASM](../src/float/LONG2LD.ASM) | seg009_R12FROMI | converts a long to an 80-bit real | RTL_LONG_TO_LDOUBLE |
| [RPOW10.ASM](../src/float/RPOW10.ASM) | seg010_RPOW10 | scales an 80-bit real by a power of ten | RTL_LDOUBLE_SCALE_POW10 |
| [RSTRTOD.ASM](../src/float/RSTRTOD.ASM) | seg011_RSTRTOD | scans a decimal number into an 80-bit real, the work of the library's strtod | RTL_SCAN_LDOUBLE |
| [ULONG2LD.ASM](../src/float/ULONG2LD.ASM) | seg009_R12FROMU | converts an unsigned long to an 80-bit real | RTL_ULONG_TO_LDOUBLE |

## data

DGROUP (1 source).

| Source | Segment | Job | Functions |
|---|---|---|---|
| [DGROUP.ASM](../src/data/DGROUP.ASM) | DGROUP | the data segment, which Borland's linker names DGROUP; written by tools/gendata.py from the original's data, the name is bc20/bcc's | - |
