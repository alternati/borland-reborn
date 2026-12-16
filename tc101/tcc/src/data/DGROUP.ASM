; DGROUP.ASM: TCC.EXE's data segment (DGROUP), as source.
;
; Not matched by the gate (it has no target line): the exact link (tools/link.py) assembles
; it as the data segment, and the link is compared with the original byte for byte.
;
; Written by tools/gendata.py from the original image, as bc20/bcc's DGROUP.ASM.  Every
; DGROUP name of symbols.tsv is public at its original offset: the C and assembly sources
; refer to their data by these names, never by number.  Far pointers are written as the
; functions they point at (TLINK points them through the overlay stubs for overlaid code),
; segment words as DGROUP, and the near pointers of map/data-pointers.tsv as the items they
; point at.  A near pointer into code stays a number tagged "; @code FUNCTION": the modding
; build (tools/link.py --mod) writes the function's offset in the new layout there.  Other
; words are kept as bytes: their types are not known.
;
; In the modding build items may change size and new ones may be added, except before
; STR_BORLAND_C_VERSION_2_0 (DS:0022): C0.ASM and the overlay manager have the start-up
; words' offsets as numbers.  docs/LAYOUT.md lists the items that must stay side by side.
;
; DGROUP: _DATA DS:0000..589A (C0.ASM's start-up words at 0000..0021, then the banner),
; _BSS 589A..866C (C0 clears BSS_START..BSS_CLEAR_END), _BSSEND 866C..8670, the stack
; 8670..9E70 (STACK_TOP, the MZ header's SP), and DGROUP_END, the paragraph past it.
DGROUP		group	_DATA,_BSS,_BSSEND,_STACK
		extrn	ADD_ASM_JUMP:far
		extrn	ADD_JUMP_18_NEXT_FRAGMENT:far
		extrn	ADD_JUMP_18_NEXT_FRAGMENT_ALT:far
		extrn	ADD_JUMP_ASM:far
		extrn	ADD_LINENUM_ENTRY:far
		extrn	ALIGN_ASM_DATA_EVEN:far
		extrn	ALIGN_SEGMENT_EVEN:far
		extrn	BASIC_TYPE_FOR_KIND:far
		extrn	BCC_DEBUG_VALUE_MARK:far
		extrn	BCC_INTEGER_COERCE:far
		extrn	BCC_NAME_COMPARE:far
		extrn	BCC_NODE_BINARY:far
		extrn	BCC_NODE_CONVERT:far
		extrn	BCC_NODE_INTEGER:far
		extrn	BCC_NODE_MODE:far
		extrn	BCC_NODE_RESET:far
		extrn	BEGIN_BACKEND_OUTPUT:far
		extrn	BEGIN_BACKEND_PHASE:far
		extrn	C56_EMIT_NAME:far
		extrn	CODE_MASK:far
		extrn	COUNT_PARAMETERS:far
		extrn	DEBUG_NUMBERS:far
		extrn	DECLARE_NAMED_GLOBAL:far
		extrn	DECLARE_RUNTIME_SYMBOL:far
		extrn	DECLARE_UNNAMED_SYMBOL:far
		extrn	DEFINE_ASM_LABEL:far
		extrn	DEFINE_LABEL_ASM:far
		extrn	DEFINE_LABEL_ENTRY:far
		extrn	DUMP_ALL:far
		extrn	EMIT_ASM_EXTERNALS:far
		extrn	EMIT_ASM_INSTRUCTION:far
		extrn	EMIT_ASM_LINE_MARK:far
		extrn	EMIT_ASM_SYMBOL_NAME:far
		extrn	EMIT_ASM_TRAILER:far
		extrn	EMIT_CS_JMP_BX_DISP:far
		extrn	EMIT_CS_JMP_BX_DISP_ASM:far
		extrn	EMIT_DATA_BYTE:far
		extrn	EMIT_DB_DATA:far
		extrn	EMIT_DD_ADDRESS:far
		extrn	EMIT_DEBUG_BEGIN_SCOPE:far
		extrn	EMIT_DEBUG_B_DIRECTIVE:far
		extrn	EMIT_DEBUG_E_DIRECTIVE:far
		extrn	EMIT_DEBUG_GLOBALS:far
		extrn	EMIT_DEBUG_SCOPE_SYMBOLS:far
		extrn	EMIT_DEBUG_TREE_LOCALS:far
		extrn	EMIT_DEPENDENCY_RECORD:far
		extrn	EMIT_DWORD_RELOC:far
		extrn	EMIT_DW_ADDRESS:far
		extrn	EMIT_EXTDEF_PUBDEF_RECORDS:far
		extrn	EMIT_GLOBALS_DEBUG_INFO:far
		extrn	EMIT_HEX_BYTE_LIST:far
		extrn	EMIT_LOAD_DATA_SEGMENT:far
		extrn	EMIT_LOAD_DATA_SEGMENT_ASM:far
		extrn	EMIT_LOCALS_DEBUG_INFO:far
		extrn	EMIT_LOCAL_LABEL:far
		extrn	EMIT_OBJ_SYMBOLS:far
		extrn	EMIT_PROC_BEGIN:far
		extrn	EMIT_PROC_ENDP:far
		extrn	EMIT_PROC_OR_LABEL:far
		extrn	EMIT_PUSH_RETURN_ADDRESS:far
		extrn	EMIT_PUSH_RETURN_ADDRESS_ASM:far
		extrn	EMIT_SCOPE_DEBUG_INFO:far
		extrn	EMIT_SWITCH_JUMP:far
		extrn	EMIT_SWITCH_JUMP_ASM:far
		extrn	EMIT_SWITCH_TABLE_LOAD:far
		extrn	EMIT_SWITCH_TABLE_LOAD_ASM:far
		extrn	EMIT_THIS_ADJUST_THUNK:far
		extrn	EMIT_THIS_ADJUST_THUNK_ASM:far
		extrn	EMIT_WORD_RELOC:far
		extrn	ENCODE_ASM_INSTRUCTION:far
		extrn	ENCODE_ASM_SYMBOL:far
		extrn	ENCODE_ASM_SYMBOL_ALT:far
		extrn	END_SESSION:far
		extrn	EVAL_CONSTANT_CONDITION:far
		extrn	EXPAND_COMPOUND_ASSIGN:far
		extrn	EXPAND_COMPOUND_ASSIGN_ALT:far
		extrn	EXPAND_POST_INC_DEC:far
		extrn	FIND_NAMED_FUNCTION:far
		extrn	FIND_NAMED_FUNCTION_PREPARED:far
		extrn	FINISH_COMPILATION:far
		extrn	FOLD_ADD_SIGNED:far
		extrn	FOLD_ADD_UNSIGNED:far
		extrn	FOLD_AND_LONG:far
		extrn	FOLD_DIV_SIGNED:far
		extrn	FOLD_DIV_UNSIGNED:far
		extrn	FOLD_MOD_SIGNED:far
		extrn	FOLD_MOD_UNSIGNED:far
		extrn	FOLD_MUL_SIGNED:far
		extrn	FOLD_MUL_UNSIGNED:far
		extrn	FOLD_OR_LONG:far
		extrn	FOLD_SHIFT_SIGNED:far
		extrn	FOLD_SHIFT_UNSIGNED:far
		extrn	FOLD_SUB_SIGNED:far
		extrn	FOLD_SUB_UNSIGNED:far
		extrn	FOLD_XOR_LONG:far
		extrn	GET_STRING_LITERAL_SYMBOL:far
		extrn	GET_SYMBOL_KIND:far
		extrn	GET_SYMBOL_OFFSET:far
		extrn	GET_SYMBOL_SEGMENT:far
		extrn	GET_SYMBOL_TYPE:far
		extrn	GET_SYMBOL_WORD_10:far
		extrn	GET_TYPE_FLAGS:far
		extrn	GET_TYPE_FLAGS_ALT:far
		extrn	GET_TYPE_KIND:far
		extrn	GET_TYPE_QUALIFIERS:far
		extrn	INSERT_NODE_MARK_FRAGMENT:far
		extrn	INSERT_OFFSET_MARK_FRAGMENT:far
		extrn	IS_BASED_NEAR_PTR:far
		extrn	IS_BASED_POINTER:far
		extrn	IS_STRING_LITERAL_STORAGE:far
		extrn	KIND_TIMES_10:far
		extrn	MAKE_ADDRESS_OF_TYPED:far
		extrn	NEAR_PTR_SUBKIND:far
		extrn	NEW_BITFIELD_NODE:far
		extrn	NEW_BITFIELD_NODE_ALT:far
		extrn	NEW_CONSTANT_EXPR:far
		extrn	NEW_EXPR_NODE:far
		extrn	NEW_EXPR_NODE_MODE:far
		extrn	NO_REAL_FOLD:far
		extrn	OBJ_NOP:far
		extrn	OBJ_WRITE_FILE_STAMP:far
		extrn	OBJ_WRITE_MODULE:far
		extrn	PARAMETER_COUNT:far
		extrn	PARSE_ASM_JUMP_LABEL:far
		extrn	PARSE_ASM_JUMP_LABEL_ALT:far
		extrn	PARSE_ASM_MEMBER:far
		extrn	PARSE_ASM_MEMBER_ALT:far
		extrn	PARSE_PP_IF_EXPRESSION:far
		extrn	RESERVE_BYTES:far
		extrn	RESERVE_DATA_BYTES:far
		extrn	RESET_EXPR_POOL:far
		extrn	RTL_LDOUBLE_ADD:far
		extrn	RTL_LDOUBLE_DIV:far
		extrn	RTL_LDOUBLE_MUL:far
		extrn	RTL_LDOUBLE_SUB:far
		extrn	SCAN_EMIT_FAR:far
		extrn	SCAN_EMPTY:far
		extrn	SELECT_SEGMENT:far
		extrn	SET_STORAGE_ARG_COUNT:far
		extrn	SET_STORAGE_FIRST_WORD:far
		extrn	SET_STORAGE_FLAG_20:far
		extrn	SET_STORAGE_SEGMENT:far
		extrn	SET_STORAGE_SEGMENT_FLAG_8:far
		extrn	SET_SYMBOL_AT_CURRENT_POS:far
		extrn	SET_SYMBOL_FLAG_20:far
		extrn	SET_SYMBOL_OFFSET:far
		extrn	SET_SYMBOL_SEGMENT:far
		extrn	SET_SYMBOL_SEGMENT_FLAGGED:far
		extrn	SET_SYMBOL_WORD_10:far
		extrn	SIZE_OF_TYPE_CHECKED:far
		extrn	STBIN10:far
		extrn	STCVTD:far
		extrn	STORAGE_FIRST_WORD:far
		extrn	STORAGE_INTRINSIC_NUMBER:far
		extrn	STORAGE_SEGMENT:far
		extrn	STORAGE_TYPE_CLASS:far
		extrn	STORAGE_TYPE_SIZE:far
		extrn	STRING_LITERAL_STORAGE:far
		extrn	SYMBOL_CATEGORY:far
		extrn	SYMBOL_ELEMENT_KIND:far
		extrn	SYMBOL_TYPE_OF_STORAGE:far
		extrn	TEMP_STORAGE_FOR_TYPE:far
		extrn	TREE_HAS_SIDE_EFFECTS:far
		extrn	TREE_HAS_SIDE_EFFECTS_ALT:far
		extrn	TYPE_ALIGNMENT:far
		extrn	TYPE_ALIGNMENT_OR_HUGE_PAD:far
		extrn	TYPE_ATTR_BYTE_0B:far
		extrn	TYPE_ATTR_BYTE_0C:far
		extrn	TYPE_CLASS_BYTE:far
		public	ACTIVE_HEAP
		public	ACTIVE_LIST
		public	ALIGN_OUTPUT_HOOK
		public	ALLOCATABLE_REGISTER_MASK
		public	ALT_HOOK
		public	ARGUMENT_LIST
		public	ARGUMENT_LIST_TAIL
		public	ASM_IDENTIFIER_HOOK
		public	ASM_INSTRUCTION_HOOK
		public	ASM_KEYWORD_COMPARE_FUNC
		public	ASM_KEYWORD_TABLE
		public	ASM_MNEMONIC_FLAGS
		public	ASM_OPERAND_FORMAT_MAP
		public	ASM_OUTPUT_FLAGS
		public	ASM_OUTPUT_PATH
		public	ASM_STATEMENT_BUFFER
		public	ASM_STATEMENT_CURSOR
		public	ASM_STATEMENT_FLAG
		public	ASM_TEXT_DEFAULT_HOOKS
		public	ASM_TOKEN_2F_HOOK
		public	ASM_TRAILER_HOOK
		public	ASM_TYPE_NAME_TABLE
		public	BACKEND_MODE3_TYPE
		public	BACKEND_OUTPUT_BEGUN_FLAG
		public	BACKEND_OWNER_TAG
		public	BACKEND_SPARE_POOL_SEG
		public	BASE_LIST_SEG
		public	BASE_PATH_POOL_SEG
		public	BCC_DEBUG_EMPTY
		public	BCC_DEBUG_NAME
		public	BCC_ENUM_LIMIT_LO
		public	BCC_LINE_OFFSET
		public	BCC_LINE_SEGMENT
		public	BCC_PACK_FLAG
		public	BCC_PARSE_BUFFER
		public	BCC_TREE_FLAG
		public	BCC_TREE_SPECIAL
		public	BCC_TYPE_PTR
		public	BEGIN_BACKEND_OUTPUT_HOOK
		public	BINARY_PRECEDENCE_BY_TOKEN
		public	BINARY_PRIORITY_BY_TOKEN
		public	BITFIELD_ALIGN_BITS
		public	BITFIELD_INIT_BITS
		public	BITFIELD_INIT_OFFSET
		public	BITFIELD_INIT_PENDING
		public	BITFIELD_UNIT_BYTES
		public	BLOCK_CLAIMED_REG_MASK
		public	BLOCK_FREE_REGISTER_MASK
		public	BLOCK_JUMP_HOOK
		public	BLOCK_NEST_LEVEL
		public	BLOCK_START_HOOK
		public	BREAK_POLL_COUNTER
		public	BSS_CLASS_NAME
		public	BSS_CLEAR_END
		public	BSS_GROUP_NAME
		public	BSS_SEGMENT_ID
		public	BSS_SEGMENT_NAME
		public	BSS_SEGMENT_SEPARATE
		public	BSS_START
		public	BYTE_HOOK
		public	C13_BIND_BANK
		public	C14_ARGUMENT_CODES
		public	C14_NAME_BUFFER
		public	C14_TYPE_ENCODINGS
		public	C18_OPERATOR_TOKENS
		public	C25_EMPTY_NAME
		public	C26_SCOPE_STACK
		public	C27_STATIC_TEXT
		public	C28_LITERAL_PATCH
		public	C31_BANKS
		public	C31_DEFAULT_DISPATCH
		public	C31_KEYWORD_GROUPS
		public	C31_MEMORY_OPTION
		public	C33_POINTER_QUALIFIERS
		public	C33_TYPE_NAMES
		public	C51_DOS_LIBRARIES
		public	C51_OS2_LIBRARIES
		public	C51_SKIP_LINK
		public	C51_Y_LINK_OPTIONS
		public	C52_BSS_CLASS_OPTION
		public	C52_BSS_GROUP_OPTION
		public	C52_BSS_NAME_OPTION
		public	C52_CODE_CLASS_OPTION
		public	C52_CODE_GROUP_OPTION
		public	C52_CODE_NAME_OPTION
		public	C52_DATA_CLASS_OPTION
		public	C52_DATA_GROUP_OPTION
		public	C52_DATA_NAME_OPTION
		public	C52_DEF_FILE_OPTION
		public	C52_DLL_OPTION
		public	C52_EMU_DLL_OPTION
		public	C52_FAR_CLASS_OPTION
		public	C52_FAR_GROUP_OPTION
		public	C52_FAR_NAME_OPTION
		public	C52_FAR_SERIAL
		public	C52_MODEL_INFO
		public	C52_MODULE_NAME
		public	C52_MULTITHREAD_OPTION
		public	C52_OS2_OPTION
		public	C53_COMMAND_LINE
		public	C53_CONFIG_FILE
		public	C53_OPTION_PATH
		public	C56_COMM
		public	C56_DATA_MARK
		public	C56_EQU
		public	C56_EXTERN
		public	C56_FAR_COMMA
		public	C56_NEAR
		public	C56_NEAR_COMMA
		public	C56_PLUS
		public	C56_PUBLIC
		public	C56_STACK_EQU
		public	C56_VERSION_BASE
		public	C56_VERSION_EXTENDED
		public	C56_WORD_MARK
		public	C9_TOKEN_END
		public	C9_TOKEN_NAMES
		public	C9_TYPE_GRID
		public	C9_TYPE_SIZES
		public	CACHE_HEAD
		public	CACHE_POOL
		public	CALL_ARGUMENT_NUMBER
		public	CALL_ARG_SPLIT_COUNT
		public	CALL_ARG_SPLIT_HOOK
		public	CALL_FUNCTION_EXPR
		public	CALL_KIND_HOOK
		public	CASE_ENTRY_POOL_SEG
		public	CASE_ENTRY_POOL_UNIT
		public	CASE_ENTRY_POOL_USED
		public	CHAR_CLASS
		public	CHAR_CLASS_PTR
		public	CHAR_POINTER_TYPE
		public	CHAR_TYPE
		public	CLASS_KEY_TOKEN
		public	CLASS_VTABLE_SIZE
		public	CODEGEN_CALL_CONV
		public	CODEGEN_FUNCTION_FLAGS
		public	CODEGEN_FUNCTION_SYMBOL
		public	CODEGEN_PARAMS_SIZE
		public	CODEGEN_PARAM_LIST
		public	CODEGEN_RETURN_TYPE
		public	CODEGEN_UNUSED_POOL_EIGHT
		public	CODEGEN_UNUSED_POOL_FIVE
		public	CODEGEN_UNUSED_POOL_FOUR
		public	CODEGEN_UNUSED_POOL_NINE
		public	CODEGEN_UNUSED_POOL_ONE
		public	CODEGEN_UNUSED_POOL_SEVEN
		public	CODEGEN_UNUSED_POOL_SIX
		public	CODEGEN_UNUSED_POOL_THREE
		public	CODEGEN_UNUSED_POOL_TWO
		public	CODEGEN_USED_REG_MASK
		public	CODE_BLOCK_LIST_HEAD
		public	CODE_BLOCK_LIST_TAIL
		public	CODE_BYTE_POOL_FREE_LIST
		public	CODE_BYTE_POOL_SEG
		public	CODE_CLASS_NAME
		public	CODE_FRAGMENT_POOL_FREE_LIST
		public	CODE_FRAGMENT_POOL_SEG
		public	CODE_FRAGMENT_POOL_USED
		public	CODE_GROUP_NAME
		public	CODE_NODE_POOL_UNIT
		public	CODE_NODE_POOL_USED
		public	CODE_OPERAND_POOL_SEG
		public	CODE_OPERAND_POOL_UNIT
		public	CODE_OPERAND_POOL_USED
		public	CODE_OP_INFO_TABLE
		public	CODE_OP_NEXT_INDEX
		public	CODE_OP_POOL_SEG
		public	CODE_OP_POOL_UNIT
		public	CODE_OP_POOL_USED
		public	CODE_OUTPUT_FLAGS
		public	CODE_SEGMENT_ID
		public	CODE_SEGMENT_NAME
		public	COMMAND_OPTION_TABLE
		public	COMMENT_NESTED
		public	COMPARE_NEGATE_TABLE
		public	COMPARE_NEGATION_TABLE
		public	COMPILER_MODE
		public	COMPILER_TABLES_INIT_FLAG
		public	COMPILE_FAILED
		public	COMPILE_FILE_COUNT
		public	CONDITIONAL_ARM_DEPTH
		public	CONDITION_MARK
		public	CONDITION_STATE
		public	CONS_CELL_POOL_SEG
		public	CONTEXT_PTR
		public	CONTEXT_SEG
		public	CONTEXT_SEG_STEP
		public	CONTEXT_SEG_UNIT
		public	CONTEXT_SEG_USED
		public	CONVERSION_FUNC_NAME
		public	CONVERSION_RULES
		public	CPP_BODY_END_LABEL
		public	CPP_MODE
		public	CPU_IS_286
		public	CPU_LEVEL_1_FLAG
		public	CROSS_JUMP_CHANGED
		public	CSYM_POOL_SEG
		public	CTOR_CHECK_THIS_ASSIGN
		public	CTOR_DTOR_MODE
		public	CTOR_NAME
		public	CTOR_THIS_ASSIGNED
		public	CTOR_THIS_SYMBOL
		public	CTRL_BREAK_SEEN
		public	CTYPE_BY_CHAR
		public	CURRENT_BANK_INDEX
		public	CURRENT_CLASS_TYPE
		public	CURRENT_CODE_BLOCK
		public	CURRENT_CODE_FRAGMENT
		public	CURRENT_DATE
		public	CURRENT_DECLARATOR_NAME
		public	CURRENT_FILE_CONTEXT
		public	CURRENT_FILE_NAME
		public	CURRENT_FUNCTION_TYPE
		public	CURRENT_INSN_INDEX
		public	CURRENT_LINE
		public	CURRENT_LINKAGE
		public	CURRENT_LOOP_CONTEXT
		public	CURRENT_OWNER_TAG
		public	CURRENT_SCOPE
		public	CURRENT_SCOPE_BLOCK
		public	CURRENT_SOURCE_FILE
		public	CURRENT_SWITCH
		public	CURRENT_SWITCH_CONTEXT
		public	CURRENT_SYMBOL
		public	CURRENT_TIME
		public	CURRENT_TOKEN
		public	CURRENT_TOKEN_FILE
		public	CURRENT_TOKEN_FLAGS
		public	CURRENT_TOKEN_LINE
		public	CURRENT_TOKEN_LOC_WORD3
		public	CURRENT_TOKEN_RECORD
		public	CURRENT_TOKEN_VALUE
		public	C_CURRENT_FUNCTION_SYMBOL
		public	C_DECLARATOR_NAME
		public	C_DECL_CALL_CONVENTION
		public	C_DECL_DISTANCE
		public	C_DECL_MODIFIERS
		public	C_DECL_SCOPE
		public	C_DECL_SOURCE_FILE
		public	C_DECL_SOURCE_LINE
		public	C_DECL_START_POSITION
		public	C_DECL_START_POSITION_HIGH
		public	C_DECL_STORAGE_CLASS
		public	C_DECL_SYMBOL_FLAGS
		public	C_FRONTEND_HOOK_TABLE
		public	C_FUNCTION_NAME_BUFFER
		public	C_FUNCTION_SCOPE
		public	C_FUNC_DEF_SET_ONLY_FLAG
		public	C_FUNC_START_CLEARED_WORD
		public	C_GLOBAL_SCOPE
		public	C_HELPER_FUNC_TYPE
		public	C_OLD_STYLE_PARAM_LIST
		public	C_PARAM_POOL_SEG
		public	C_STRING_LITERAL_SYMBOL
		public	C_UNNAMED_GLOBAL_LIST
		public	DATA_0B3E
		public	DATA_0BCA
		public	DATA_0BD4
		public	DATA_0BD9
		public	DATA_0BE7
		public	DATA_0BED
		public	DATA_0BFC
		public	DATA_0C00
		public	DATA_0C0D
		public	DATA_0C12
		public	DATA_0C20
		public	DATA_0C26
		public	DATA_0C2D
		public	DATA_0C39
		public	DATA_0C3E
		public	DATA_0C43
		public	DATA_0C48
		public	DATA_0C4C
		public	DATA_0C51
		public	DATA_0C59
		public	DATA_0C6D
		public	DATA_0C75
		public	DATA_0C7C
		public	DATA_0DD8
		public	DATA_0DDB
		public	DATA_0DDE
		public	DATA_0DE0
		public	DATA_0DE3
		public	DATA_0DE5
		public	DATA_0DE8
		public	DATA_0DEA
		public	DATA_0DED
		public	DATA_0DEF
		public	DATA_0DF1
		public	DATA_0DF3
		public	DATA_0DF5
		public	DATA_0DF8
		public	DATA_0DFB
		public	DATA_10B6
		public	DATA_10BC
		public	DATA_10C2
		public	DATA_10C8
		public	DATA_14AA
		public	DATA_156E
		public	DATA_159E
		public	DATA_15DA
		public	DATA_15E6
		public	DATA_15EE
		public	DATA_168D
		public	DATA_1884
		public	DATA_189C
		public	DATA_18CC
		public	DATA_190C
		public	DATA_194C
		public	DATA_1984
		public	DATA_19D4
		public	DATA_19EC
		public	DATA_1A1C
		public	DATA_1A84
		public	DATA_1AAC
		public	DATA_1AFC
		public	DATA_1B1C
		public	DATA_1B1D
		public	DATA_1B1F
		public	DATA_1B20
		public	DATA_1B22
		public	DATA_1B24
		public	DATA_1B26
		public	DATA_1B28
		public	DATA_1B2A
		public	DATA_1B2C
		public	DATA_1B2E
		public	DATA_1B30
		public	DATA_1B33
		public	DATA_1B36
		public	DATA_1B39
		public	DATA_1B3C
		public	DATA_1B3F
		public	DATA_1B42
		public	DATA_1B45
		public	DATA_1B48
		public	DATA_1B49
		public	DATA_1B4C
		public	DATA_1B4D
		public	DATA_1B50
		public	DATA_1B52
		public	DATA_1B54
		public	DATA_1B56
		public	DATA_1B58
		public	DATA_1B5A
		public	DATA_1B5C
		public	DATA_1B5E
		public	DATA_1B60
		public	DATA_1B61
		public	DATA_1B63
		public	DATA_1B64
		public	DATA_1B66
		public	DATA_1B68
		public	DATA_1B6A
		public	DATA_1B6D
		public	DATA_1B70
		public	DATA_1B73
		public	DATA_1B76
		public	DATA_1B78
		public	DATA_1B7A
		public	DATA_1B7D
		public	DATA_1B80
		public	DATA_1B83
		public	DATA_1B86
		public	DATA_1B8A
		public	DATA_1B8D
		public	DATA_1B93
		public	DATA_1B9A
		public	DATA_1BA1
		public	DATA_1BA8
		public	DATA_1BAC
		public	DATA_1BB5
		public	DATA_1BBE
		public	DATA_1BC6
		public	DATA_1BD0
		public	DATA_1BD7
		public	DATA_1BDC
		public	DATA_1BE4
		public	DATA_1BE8
		public	DATA_1BEC
		public	DATA_1BF0
		public	DATA_1BF5
		public	DATA_1BF9
		public	DATA_1BFD
		public	DATA_1C03
		public	DATA_1C0B
		public	DATA_1C0F
		public	DATA_1C14
		public	DATA_1C1E
		public	DATA_1C26
		public	DATA_1C2B
		public	DATA_1C32
		public	DATA_1C3C
		public	DATA_1C42
		public	DATA_1C49
		public	DATA_1C52
		public	DATA_1C57
		public	DATA_1C5C
		public	DATA_1C61
		public	DATA_1C67
		public	DATA_1C6C
		public	DATA_1C71
		public	DATA_1C7A
		public	DATA_1C82
		public	DATA_1C85
		public	DATA_1C8C
		public	DATA_1C91
		public	DATA_1C98
		public	DATA_1C9E
		public	DATA_1CA2
		public	DATA_1CA7
		public	DATA_1CAA
		public	DATA_1CAE
		public	DATA_1CB3
		public	DATA_1CBC
		public	DATA_1CC3
		public	DATA_1CC9
		public	DATA_1CD0
		public	DATA_1CD7
		public	DATA_1CDE
		public	DATA_1CE5
		public	DATA_1CED
		public	DATA_1CF3
		public	DATA_1CFC
		public	DATA_1D85
		public	DATA_1D8B
		public	DATA_1D9A
		public	DATA_1DA0
		public	DATA_1DA3
		public	DATA_1DA9
		public	DATA_1DB0
		public	DATA_1DB5
		public	DATA_1DBA
		public	DATA_1DF2
		public	DATA_1DF7
		public	DATA_1DFE
		public	DATA_1E07
		public	DATA_1E0E
		public	DATA_1E16
		public	DATA_1E1B
		public	DATA_1E24
		public	DATA_1E2D
		public	DATA_22B1
		public	DATA_22B2
		public	DATA_22BB
		public	DATA_22BD
		public	DATA_22DA
		public	DATA_22E2
		public	DATA_22E9
		public	DATA_22F3
		public	DATA_22FB
		public	DATA_2303
		public	DATA_230A
		public	DATA_2314
		public	DATA_231C
		public	DATA_2323
		public	DATA_232D
		public	DATA_2335
		public	DATA_233C
		public	DATA_2346
		public	DATA_234E
		public	DATA_2355
		public	DATA_235F
		public	DATA_2369
		public	DATA_2372
		public	DATA_237D
		public	DATA_2387
		public	DATA_2391
		public	DATA_239A
		public	DATA_23A5
		public	DATA_23AF
		public	DATA_23B8
		public	DATA_23C3
		public	DATA_23CD
		public	DATA_23D6
		public	DATA_23E1
		public	DATA_23EB
		public	DATA_23F4
		public	DATA_23FF
		public	DATA_2408
		public	DATA_2652
		public	DATA_265B
		public	DATA_2665
		public	DATA_2670
		public	DATA_267C
		public	DATA_2686
		public	DATA_268F
		public	DATA_2693
		public	DATA_2697
		public	DATA_269B
		public	DATA_269F
		public	DATA_26A3
		public	DATA_26A7
		public	DATA_26AB
		public	DATA_26AF
		public	DATA_26B3
		public	DATA_26B7
		public	DATA_26BB
		public	DATA_26BF
		public	DATA_26C3
		public	DATA_26C7
		public	DATA_26CB
		public	DATA_26CF
		public	DATA_26D3
		public	DATA_26D7
		public	DATA_26DB
		public	DATA_26DF
		public	DATA_2C42
		public	DATA_2C44
		public	DATA_2C48
		public	DATA_2C4C
		public	DATA_2C50
		public	DATA_2C54
		public	DATA_2C58
		public	DATA_2C59
		public	DATA_2C5C
		public	DATA_2C5F
		public	DATA_2C62
		public	DATA_2C66
		public	DATA_2C69
		public	DATA_2C6C
		public	DATA_2C6F
		public	DATA_2C75
		public	DATA_2C78
		public	DATA_2C7B
		public	DATA_2C80
		public	DATA_2C84
		public	DATA_2C87
		public	DATA_2C8A
		public	DATA_2C8E
		public	DATA_2C92
		public	DATA_2C96
		public	DATA_2C9A
		public	DATA_2C9E
		public	DATA_2CA3
		public	DATA_2CA9
		public	DATA_2CAF
		public	DATA_2CB2
		public	DATA_2CB6
		public	DATA_2CB9
		public	DATA_2CBD
		public	DATA_2CC1
		public	DATA_2CC4
		public	DATA_2CC8
		public	DATA_2CCB
		public	DATA_2CCE
		public	DATA_2CD2
		public	DATA_2CD5
		public	DATA_2CD8
		public	DATA_2CDB
		public	DATA_2CDC
		public	DATA_2CE1
		public	DATA_2CE4
		public	DATA_2CEA
		public	DATA_2CED
		public	DATA_2CF3
		public	DATA_2CF9
		public	DATA_2CFE
		public	DATA_2D03
		public	DATA_2D09
		public	DATA_2D0D
		public	DATA_2D12
		public	DATA_2D18
		public	DATA_2D1D
		public	DATA_2D23
		public	DATA_2D28
		public	DATA_2D2E
		public	DATA_2D35
		public	DATA_2D3D
		public	DATA_2D40
		public	DATA_2D43
		public	DATA_2D48
		public	DATA_2D4E
		public	DATA_2D54
		public	DATA_2D5B
		public	DATA_2D60
		public	DATA_2D66
		public	DATA_2D6C
		public	DATA_2D72
		public	DATA_2D79
		public	DATA_2D7A
		public	DATA_2D7F
		public	DATA_2D86
		public	DATA_2D8B
		public	DATA_2D8C
		public	DATA_2D8D
		public	DATA_2D91
		public	DATA_2D99
		public	DATA_2D9F
		public	DATA_2DA4
		public	DATA_2DAA
		public	DATA_2DAC
		public	DATA_2DB0
		public	DATA_2DB7
		public	DATA_2DBB
		public	DATA_2DC0
		public	DATA_2DC6
		public	DATA_2DCD
		public	DATA_2DD4
		public	DATA_2DDB
		public	DATA_2DE2
		public	DATA_2DE9
		public	DATA_2DEF
		public	DATA_2DF4
		public	DATA_2DF9
		public	DATA_2DFF
		public	DATA_2E06
		public	DATA_2E0D
		public	DATA_2E13
		public	DATA_2E1A
		public	DATA_2E1F
		public	DATA_2E26
		public	DATA_2E2D
		public	DATA_2E35
		public	DATA_2E3C
		public	DATA_2E43
		public	DATA_2E49
		public	DATA_2E4F
		public	DATA_2E53
		public	DATA_2E57
		public	DATA_2E5B
		public	DATA_2E5E
		public	DATA_2E64
		public	DATA_2E6B
		public	DATA_2E71
		public	DATA_2E75
		public	DATA_2E7B
		public	DATA_2E82
		public	DATA_2E87
		public	DATA_2E8D
		public	DATA_2E92
		public	DATA_2E98
		public	DATA_2E9E
		public	DATA_2EA5
		public	DATA_2EAA
		public	DATA_2EAB
		public	DATA_2EB0
		public	DATA_2EB5
		public	DATA_2EBA
		public	DATA_2EC2
		public	DATA_2EC8
		public	DATA_2ED0
		public	DATA_2ED4
		public	DATA_2ED7
		public	DATA_2EDB
		public	DATA_2EDF
		public	DATA_2EE4
		public	DATA_2EE9
		public	DATA_2EEE
		public	DATA_2EEF
		public	DATA_2EF3
		public	DATA_2EF6
		public	DATA_2EFA
		public	DATA_2EFD
		public	DATA_2F01
		public	DATA_2F04
		public	DATA_2F09
		public	DATA_2F0C
		public	DATA_2F0F
		public	DATA_2F13
		public	DATA_2F16
		public	DATA_2F1A
		public	DATA_2F1E
		public	DATA_2F22
		public	DATA_2F27
		public	DATA_2F2B
		public	DATA_2F30
		public	DATA_2F34
		public	DATA_2F38
		public	DATA_2F3C
		public	DATA_2F41
		public	DATA_2F45
		public	DATA_2F4A
		public	DATA_2F4E
		public	DATA_2F52
		public	DATA_2F56
		public	DATA_2F5A
		public	DATA_2F5D
		public	DATA_2F60
		public	DATA_2F64
		public	DATA_2F68
		public	DATA_2F6B
		public	DATA_2F6E
		public	DATA_2F73
		public	DATA_2F77
		public	DATA_2F7B
		public	DATA_2F7F
		public	DATA_2F85
		public	DATA_2F89
		public	DATA_2F8E
		public	DATA_2F93
		public	DATA_2F99
		public	DATA_2F9F
		public	DATA_2FA4
		public	DATA_2FAA
		public	DATA_2FB1
		public	DATA_2FB8
		public	DATA_2FBE
		public	DATA_2FC2
		public	DATA_2FC6
		public	DATA_2FCB
		public	DATA_2FD1
		public	DATA_2FD7
		public	DATA_2FDC
		public	DATA_2FE0
		public	DATA_2FE4
		public	DATA_2FE8
		public	DATA_2FED
		public	DATA_2FF3
		public	DATA_2FF9
		public	DATA_2FFD
		public	DATA_3002
		public	DATA_3007
		public	DATA_300B
		public	DATA_3010
		public	DATA_3016
		public	DATA_301C
		public	DATA_3020
		public	DATA_3024
		public	DATA_3028
		public	DATA_302D
		public	DATA_3033
		public	DATA_3039
		public	DATA_303E
		public	DATA_3042
		public	DATA_3046
		public	DATA_304B
		public	DATA_304F
		public	DATA_3053
		public	DATA_3057
		public	DATA_305C
		public	DATA_3062
		public	DATA_3068
		public	DATA_306C
		public	DATA_3072
		public	DATA_3076
		public	DATA_307B
		public	DATA_307E
		public	DATA_3081
		public	DATA_3085
		public	DATA_3089
		public	DATA_308D
		public	DATA_3092
		public	DATA_3098
		public	DATA_309E
		public	DATA_30A3
		public	DATA_30A8
		public	DATA_30AD
		public	DATA_30B2
		public	DATA_30B7
		public	DATA_3420
		public	DATA_3427
		public	DATA_342E
		public	DATA_3433
		public	DATA_343B
		public	DATA_4D21
		public	DATA_4D22
		public	DATA_4D25
		public	DATA_4D2A
		public	DATA_4D2E
		public	DATA_4D32
		public	DATA_4D37
		public	DATA_4D3D
		public	DATA_4D41
		public	DATA_4D46
		public	DATA_4D4B
		public	DATA_4D4C
		public	DATA_4D50
		public	DATA_4D55
		public	DATA_4D5B
		public	DATA_4D5F
		public	DATA_4D63
		public	DATA_4D67
		public	DATA_4D6B
		public	DATA_4D6E
		public	DATA_4D72
		public	DATA_4D76
		public	DATA_4D7B
		public	DATA_4D7F
		public	DATA_4D83
		public	DATA_4D87
		public	DATA_4D8D
		public	DATA_4D91
		public	DATA_4D95
		public	DATA_4D9A
		public	DATA_4DA0
		public	DATA_4DA5
		public	DATA_4DA9
		public	DATA_4DAD
		public	DATA_4DB2
		public	DATA_4DB6
		public	DATA_4DB9
		public	DATA_4DBD
		public	DATA_4DC3
		public	DATA_4DC8
		public	DATA_4DCB
		public	DATA_4DCE
		public	DATA_4DD4
		public	DATA_4DD8
		public	DATA_4DDC
		public	DATA_4DE2
		public	DATA_4DE7
		public	DATA_4DEC
		public	DATA_4DF1
		public	DATA_4DF6
		public	DATA_4DFC
		public	DATA_4E03
		public	DATA_4E09
		public	DATA_4E14
		public	DATA_4E1F
		public	DATA_4E25
		public	DATA_4E2A
		public	DATA_4E2E
		public	DATA_4E32
		public	DATA_4E36
		public	DATA_4E3B
		public	DATA_4E3F
		public	DATA_4E44
		public	DATA_4E48
		public	DATA_4E4C
		public	DATA_4E51
		public	DATA_4E56
		public	DATA_4E5A
		public	DATA_4E5E
		public	DATA_4E62
		public	DATA_4E67
		public	DATA_4E6D
		public	DATA_4E73
		public	DATA_4E79
		public	DATA_4E7F
		public	DATA_4E85
		public	DATA_4E8B
		public	DATA_4E91
		public	DATA_4E95
		public	DATA_4E99
		public	DATA_4E9D
		public	DATA_4EA1
		public	DATA_4F8D
		public	DATA_4F94
		public	DATA_4F9A
		public	DATA_4FA1
		public	DATA_4FA7
		public	DATA_4FAE
		public	DATA_4FB5
		public	DATA_4FBC
		public	DATA_5066
		public	DATA_506A
		public	DATA_506D
		public	DATA_5070
		public	DATA_5073
		public	DATA_5076
		public	DATA_507A
		public	DATA_507E
		public	DATA_5082
		public	DATA_5086
		public	DATA_5089
		public	DATA_508D
		public	DATA_5090
		public	DATA_5094
		public	DATA_5097
		public	DATA_509B
		public	DATA_509E
		public	DATA_50A2
		public	DATA_50A5
		public	DATA_50A9
		public	DATA_50AF
		public	DATA_50B6
		public	DATA_50BB
		public	DATA_55B6
		public	DATA_55C0
		public	DATA_55C6
		public	DATA_56B4
		public	DATA_56BC
		public	DATA_56C4
		public	DATA_56D1
		public	DATA_56DD
		public	DATA_56EA
		public	DATA_BSS_GROUPS_DIFFER
		public	DATA_BYTE_POOL_LENGTH
		public	DATA_BYTE_POOL_SEG
		public	DATA_BYTE_POOL_WORD6
		public	DATA_CLASS_NAME
		public	DATA_GROUP_NAME
		public	DATA_SEGMENT_ID
		public	DATA_SEGMENT_NAME
		public	DEBUG_CLASS_INDEX_NEXT
		public	DEBUG_HEADER_DONE_HOOK
		public	DEBUG_MEMBER_COUNTER
		public	DEBUG_MORE
		public	DEBUG_NODE_PREFIX
		public	DEBUG_PREFIX
		public	DEBUG_STATE
		public	DEBUG_SUFFIX
		public	DEBUG_TYPE_COUNTER
		public	DECAY_TO_POINTER_HOOK
		public	DECLARATOR_NAME
		public	DECLARATOR_NAME_FILE
		public	DECLARATOR_NAME_LINE
		public	DECLARATOR_NAME_TOKEN
		public	DECLARATOR_NODE_POOL_SEG
		public	DECLARE_NAMED_GLOBAL_HOOK
		public	DECL_INIT_SERIAL
		public	DEFAULT_CALL_CONVENTION
		public	DEFAULT_CODE_SEGMENT_ID
		public	DEFINE_LIST_HEAD
		public	DEFINE_LIST_TAIL
		public	DEFINE_NODE_LABEL_HOOK
		public	DEFINE_SYMBOL_HERE_HOOK
		public	DELETE_OPERATOR_SYMBOL
		public	DESTRUCTOR_ENTRY_SERIAL
		public	DIAGNOSTIC_COUNT
		public	DIAG_FUNC_NAME_HIGH
		public	DIAG_NAME_BUFFER
		public	DIRECTIVE_MODE
		public	DIRECTIVE_TABLE
		public	DISCARD_CHAR_EMIT_FN
		public	DOUBLED_CHAR_TOKEN_TABLE
		public	DOUBLE_TYPE
		public	DOUBLE_TYPE_SIZE
		public	DTOR_NAME
		public	ECHO_NEXT_LINE
		public	EMIT_DEPENDENCY_HOOK
		public	EMIT_INSTRUCTION_HOOK
		public	EMIT_INTRINSIC_SYMBOL
		public	EMIT_LABEL_WORD_HOOK
		public	EMIT_LIMIT
		public	EMIT_LOAD_DGROUP_HOOK
		public	EMIT_LOCALS_DEBUG_HOOK
		public	EMIT_OP_76_HOOK
		public	EMIT_OP_AF_HOOK
		public	EMIT_OP_B0_HOOK
		public	EMIT_THIS_ADJUST_THUNK_HOOK
		public	EMS_PAGE_LIMIT
		public	ENCLOSING_STATEMENT_KIND
		public	END_OF_INPUT_SEEN
		public	ENUMS_AS_INT_FLAG
		public	ENUM_BODY_TREE_FLAG
		public	ENVIRONMENT_SEG
		public	ENV_BUFFER
		public	EOF_BUFFER_TEXT
		public	EPILOGUE_DONE_HOOK
		public	ERRNO
		public	ERROR_COUNT
		public	ERROR_JUMP_BUFFER
		public	EVAL_EXPRESSION
		public	EVAL_STACK_MAX
		public	EVAL_STACK_SPILLED
		public	EVAL_STACK_TEMP_NODES
		public	EVAL_STACK_TOP
		public	EVAL_STACK_VALUES
		public	EXPAND_COMPOUND_ASSIGN_HOOK
		public	EXPAND_INC_DEC_HOOK
		public	EXPAND_INLINES_FLAG
		public	EXPR_CURRENT2
		public	EXPR_FLAGS
		public	EXPR_NARROW_SHAPE
		public	EXPR_OFFSET2
		public	EXPR_OP_FLAGS
		public	EXPR_OP_HAS_EFFECT
		public	EXPR_POOL_SEG
		public	EXPR_POOL_UNIT
		public	EXPR_POOL_USED
		public	EXPR_RETYPE_SHAPE
		public	EXPR_START_FLAG_MASK
		public	EXPR_TEMP2
		public	EXT_MEMORY_BANK_SIZE
		public	EXT_MEMORY_BASE
		public	FAR_PURE_ERROR_SYMBOL
		public	FAR_VOID_PTR_TYPE
		public	FILE_INIT_EXPR_QUEUE
		public	FINISH_COMPILATION_HOOK
		public	FINISH_OUTPUT_HOOK
		public	FIRST_ASM_OPERAND
		public	FIXUP_CODE_TABLE
		public	FLAG_HOOK
		public	FLOW_BLOCK_POOL_SEG
		public	FNBODY_CLEARED_WORD_A
		public	FNBODY_CLEARED_WORD_B
		public	FNBODY_WORD_A
		public	FNBODY_WORD_A_SAVE
		public	FNBODY_WORD_B
		public	FNBODY_WORD_B_SAVE
		public	FOLD_ADD_SIGNED_FN
		public	FOLD_ADD_UNSIGNED_FN
		public	FOLD_AND_LONG_FN
		public	FOLD_DIV_SIGNED_FN
		public	FOLD_DIV_UNSIGNED_FN
		public	FOLD_MOD_SIGNED_FN
		public	FOLD_MOD_UNSIGNED_FN
		public	FOLD_MUL_SIGNED_FN
		public	FOLD_MUL_UNSIGNED_FN
		public	FOLD_OR_LONG_FN
		public	FOLD_SHIFT_SIGNED_FN
		public	FOLD_SHIFT_UNSIGNED_FN
		public	FOLD_SUB_SIGNED_FN
		public	FOLD_SUB_UNSIGNED_FN
		public	FOLD_XOR_LONG_FN
		public	FORMAL_POOL_SEG
		public	FRAME_HEADER_SIZE
		public	FRAME_LOCALS_SIZE
		public	FRAME_PUSHED_REG_BYTES
		public	FRAME_SYMBOL_MARK_HOOK
		public	FREE_MACRO_CONTEXT_LIST
		public	FUNCTION_BODY_DEPTH
		public	FUNCTION_CLAIMED_REG_MASK
		public	FUNCTION_CODE_SEGMENT
		public	FUNCTION_DEF_LINE
		public	FUNCTION_DEF_POSITION
		public	FUNCTION_NAME_TEXT
		public	FUNCTION_OUTER_SCOPE_BLOCK
		public	FUNCTION_RETURN_LABEL
		public	FUNCTION_SERIAL
		public	FUNCTION_SOURCE_FILE
		public	FUNCTION_SOURCE_POS_HIGH
		public	FUNCTION_SOURCE_POS_LOW
		public	FUNCTION_START_LINE
		public	GET_SYMBOL_KIND_HOOK
		public	GET_SYMBOL_SEGMENT_HOOK
		public	GET_SYMBOL_VARIABLE_HOOK
		public	GET_TYPE_FLAGS_ALT_HOOK
		public	GET_TYPE_KIND_HOOK
		public	GLOBAL_SCOPE
		public	GLOBAL_SCOPE_NAMES
		public	GLOBAL_SCOPE_TAGS
		public	GROUP_COUNT
		public	GROUP_LIST_HEAD
		public	GROUP_LIST_TAIL
		public	HANDLE_RING_NEWEST
		public	HANDLE_RING_NODES
		public	HANDLE_RING_TAG_CURSOR
		public	HANDLE_RING_UNTAG_CURSOR
		public	HASH_CHAIN_LINK_SEG
		public	HEAP_CPU_TYPE
		public	HEAP_DEFAULT_OWNER_TAG
		public	HEAP_DESCRIPTOR_SEGMENTS
		public	HEAP_END_SEG
		public	HEAP_HOOK_CALLSITE
		public	HEAP_RESERVE_BYTES
		public	HEAP_SAVED_TOP_KEY
		public	HEAP_SIZE_PARAS
		public	HEAP_START_SEG
		public	HEAP_STATUS
		public	HIDDEN_RETURN_PARAM_NAME
		public	HIDDEN_RETURN_PARAM_RECORD
		public	HISTORY_END_OFFSET
		public	HUGE_PTR_AHSHIFT_MODE
		public	IMPLICIT_FUNCTION_TYPE
		public	IMPLICIT_FUNC_PTR_TYPE
		public	IMPLICIT_FUNC_TYPE
		public	INCLUDE_DIR_LIST
		public	INCLUDE_OPTION_TEXT_PTR
		public	INITIAL_TYPE_POOL_IMAGE
		public	INIT_OPTION
		public	INIT_RECORD_POOL_SEG
		public	INLINE_BODY_QUEUE
		public	INLINE_EXPANSION_DEPTH
		public	INLINE_FUNCTION_STACK
		public	INLINE_OPTION_BLOCK_FLAG
		public	INLINE_TOKEN_STREAM
		public	INPUT_ACTIVE
		public	INPUT_BUFFER
		public	INPUT_FILE_POS
		public	INPUT_INDEX
		public	INPUT_LIMIT
		public	INPUT_UNGET_CHAR
		public	INPUT_UNGET_FLAG
		public	INSN_57_PENDING
		public	INSN_9C_DEFERRED
		public	INSN_9C_DEFERRED_OPERAND
		public	INTEGRAL_PROMOTION_KIND
		public	INTRINSIC_TABLE
		public	INT_FAR_FUNC_PTR_TYPE
		public	INT_FAR_FUNC_TYPE
		public	INT_LIMIT
		public	INT_NEAR_FUNC_PTR_TYPE
		public	INT_NEAR_FUNC_TYPE
		public	INT_TYPE
		public	INT_TYPE_SIZE
		public	INVERTED_JUMP_KIND
		public	INVERT_COMPARE_TABLE
		public	IN_ERROR_RECOVERY
		public	IS_BASED_POINTER_HOOK
		public	JUMP_CONDITION_INVERSE_TABLE
		public	JUMP_KIND_REMAP_TABLE
		public	JUMP_MNEMONIC_TEXT
		public	JUMP_OPCODE_BYTE
		public	JUMP_OPT_CHANGED
		public	JUMP_OPT_KEEP_EMPTY_BLOCKS
		public	KIND_INFO_TABLE
		public	KIND_SIZE_TABLE
		public	LABEL_LIST_HEAD
		public	LABEL_POOL_SEG
		public	LANGUAGE_MODE
		public	LAST_LINE_MARK_ID
		public	LEAF_OPCODE_KIND_OFFSET
		public	LEVEL_ASSOCIATIVITY
		public	LEXER_INIT_CLEARED_WORD
		public	LEX_FILE_SERIAL_NODE
		public	LEX_READ_MODE0_CLASSES
		public	LEX_READ_MODE1_CLASSES
		public	LINE_MARK_LAST_FILE
		public	LINE_NUMBER_HOOK
		public	LINE_NUMBER_POOL_SEG
		public	LINE_NUMBER_POOL_USED
		public	LINE_POOL
		public	LINE_POOL_STEP
		public	LINE_RECORD
		public	LINKAGE_STACK
		public	LINKAGE_STACK_POOL_SEG
		public	LINKER_SWITCH_FLAGS
		public	LINKER_Y_SWITCH_FLAGS
		public	LINK_LIBRARY_ARG_SEEN
		public	LINK_OUTPUT_NAME
		public	LIST_CELL_POOL_SEG
		public	LITERAL_CHAR_EMIT_PTR
		public	LIVE_VALUE_END
		public	LIVE_VALUE_POOL_FREE_LIST
		public	LIVE_VALUE_POOL_SEG
		public	LIVE_VALUE_POOL_USED
		public	LIVE_VALUE_SPILL_END
		public	LOCAL_INIT_EXPR_LIST
		public	LOCAL_LABEL_SERIAL
		public	LOGICAL_LINE
		public	LONG_MAX_VALUE
		public	LONG_MIN_DIGITS
		public	LONG_TYPE
		public	LOOP_BLOCK_WEIGHT
		public	LOOP_BREAK_SCOPE
		public	LOOP_CONTEXT
		public	LOOP_NEST_FACTOR
		public	MACRO_EXPANSION_DEPTH
		public	MACRO_MARK_FC_PENDING
		public	MACRO_MARK_FE_SEEN
		public	MACRO_MODE
		public	MACRO_NAME_UNEXPANDED
		public	MAIN_SYMBOL
		public	MALLOC_POOL_LENGTH
		public	MALLOC_POOL_LENGTH_MARK
		public	MALLOC_POOL_SEG
		public	MALLOC_POOL_WORD6
		public	MASK_B
		public	MASK_C
		public	MEMBER_DECL_ATTRIBUTES
		public	MEMBER_DECL_FRIEND
		public	MEMBER_DECL_TYPE_NAMED
		public	MEMBER_INIT_EXPR
		public	MEMBER_PTR_CLASS_TYPE
		public	MEMBER_PTR_DELTA_MEMBER
		public	MEMBER_PTR_FAR_FUNC_MEMBER
		public	MEMBER_PTR_NEAR_FUNC_MEMBER
		public	MEMBER_PTR_OFFSET_MEMBER
		public	MEMBER_PTR_PAD_MEMBER
		public	MEMBER_PTR_VINDEX_MEMBER
		public	MEMBER_QUALIFIER_CLASS
		public	MEMBER_RECORD_SIZE
		public	MEMBER_SEGMENT
		public	MIN_FREE_HEAP
		public	MIRROR_COMPARE_TABLE
		public	MODEL_FAR_CODE
		public	MODEL_FAR_DATA
		public	MODE_HOOK
		public	MONTH_ABBREVIATIONS
		public	NAME_A1
		public	NAME_A2
		public	NAME_B1
		public	NAME_B2
		public	NAME_BUFFER
		public	NAME_HASH_TABLE
		public	NAME_HOOK
		public	NAME_LIMIT
		public	NAME_POOL_SEG
		public	NEAR_HELPER_CALLS
		public	NEAR_PURE_ERROR_SYMBOL
		public	NEW_BITFIELD_NODE_HOOK
		public	NEW_CONST_NODE_HOOK
		public	NEW_EXPR_NODE_HOOK
		public	NEW_OPERATOR_SYMBOL
		public	NEW_SYMBOL_NODE_HOOK
		public	NEW_TEMPORARY_HOOK
		public	NODE_SERIAL_COUNTER
		public	NON_CPP_CLEARED_WORD_A
		public	NON_CPP_CLEARED_WORD_B
		public	NOT_ANSI_FLAG
		public	NO_ERRORS_YET
		public	NO_REAL_FOLD_FN
		public	NO_SOURCE_LOCATION
		public	NO_THIS_PARAMETER
		public	OBJ_EXTERN_INDEX
		public	OBJ_FRAGMENT_LABEL_HOOK
		public	OBJ_FRAGMENT_NODE_HOOK
		public	OBJ_OUTPUT_DEFAULT_HOOKS
		public	OBJ_RECORD_CHECKSUM
		public	OBJ_RECORD_CURSOR
		public	OBJ_RECORD_HOOK
		public	OBJ_WRITE_MODULE_HOOK
		public	OPCODE_DESCRIPTOR_TABLE
		public	OPCODE_DESC_BYTE8
		public	OPERAND_BASE_BY_KIND
		public	OPERAND_KIND_MASK
		public	OPERAND_KIND_MESSAGE
		public	OPERAND_LIST_BASE
		public	OPERAND_LIST_HEAD
		public	OPERATOR_BY_TOKEN
		public	OPERATOR_CLASS_TABLE
		public	OPERATOR_DELETE_NAME
		public	OPERATOR_HELPER_NAME_TABLE
		public	OPERATOR_NEW_NAME
		public	OPERATOR_RULES
		public	OPERATOR_STACK_DEPTH
		public	OPERATOR_STACK_OFFSET
		public	OPERATOR_STACK_POOL
		public	OPER_OPCODE_KIND_OFFSET
		public	OPTIMIZE_ENABLED
		public	OPTION_BLOCK
		public	OPTION_CALLING_CONVENTION
		public	OPTION_COMPILE_VIA_ASM
		public	OPTION_DS_NOT_SS
		public	OPTION_ENUMS_AS_INT
		public	OPTION_ERROR_LIMIT
		public	OPTION_EXPAND_INLINES
		public	OPTION_FAST_FLOAT
		public	OPTION_FLAGS
		public	OPTION_FLOAT_MODE
		public	OPTION_LINE_NUMBERS
		public	OPTION_LINK_OVERLAY
		public	OPTION_MEMORY_MODEL
		public	OPTION_MERGE_STRINGS
		public	OPTION_NO_AUTODEPEND
		public	OPTION_OBJECT_NAME
		public	OPTION_OPTIMIZE_SPEED
		public	OPTION_OUTPUT_DIR
		public	OPTION_OVERLAY_CODE
		public	OPTION_REGISTER_VARS
		public	OPTION_SOURCE_DEBUG
		public	OPTION_STACK_CHECK
		public	OPTION_STANDARD_FRAME
		public	OPTION_SUPPRESS_RELOADS
		public	OPTION_TARGET_CPU
		public	OPTION_UNDERSCORES
		public	OPTION_WARNING_LIMIT
		public	OP_ASSIGN_TOKEN_TABLE
		public	OUTER_SCOPE_EXIT_VALUE
		public	OUTPUT_BUFFER_FILL
		public	OUTPUT_BUFFER_LIMIT
		public	OUTPUT_BUFFER_POS
		public	OUTPUT_BUFFER_SEG
		public	OUTPUT_FILE_HANDLE
		public	OVERLAY_DATA_SIZE
		public	OWNER_TAG_BITMAP
		public	PACKED_EXPR_POOL_SEG
		public	PACKED_INIT_EXPR
		public	PARAM_FRAME_BASE
		public	PARAM_LIST_DEPTH
		public	PARAM_LIST_KIND
		public	PARAM_NAME
		public	PARAM_SCOPE_MARK
		public	PARAM_SCOPE_MARK_AUX
		public	PARSER_INIT_MARK_A5
		public	PARSER_RESET_BYTE_A
		public	PARSER_RESET_BYTE_B
		public	PARSE_CLASS
		public	PARSE_FLAG2
		public	PEEPHOLE_MEMORY_STORE_STAMP
		public	PEEPHOLE_STORE_STAMP
		public	PENDING_DEFINITION_LIST
		public	PENDING_EXTERN_RECORD_TYPE
		public	PENDING_GOTO_LIST
		public	PENDING_INIT_LIST
		public	PENDING_POOL
		public	PENDING_REGISTER_MASK
		public	PENDING_REQUESTS
		public	PENDING_REQUEST_COUNT
		public	PENDING_RESULT_REGISTER
		public	PENDING_STRING_TEXT
		public	PLAIN_CHAR_KIND
		public	PLAIN_CHAR_TYPE
		public	PLAIN_INT_TYPE
		public	POINTER_TEXT
		public	POOLED_NODE_STACK
		public	POOLED_NODE_TOP
		public	POOL_A
		public	POOL_A_STEP
		public	POOL_A_UNIT
		public	POOL_A_USED
		public	POOL_E
		public	POOL_E_STEP
		public	POOL_E_UNIT
		public	POOL_E_USED
		public	POOL_F
		public	POOL_F_STEP
		public	POOL_F_UNIT
		public	POOL_F_USED
		public	POST_TO_ASSIGN_OP
		public	POW10_LARGE
		public	POW10_SMALL
		public	PRAGMA_ARGSUSED_PENDING
		public	PRAGMA_CODESEG_SEEN
		public	PRAGMA_FUNC_LOOKUP_HOOK
		public	PRAGMA_NORETVAL_PENDING
		public	PRAGMA_SAVEREGS_PENDING
		public	PRAGMA_TABLE
		public	PREDEFINED_1
		public	PRED_NAME_1
		public	PRED_NAME_2
		public	PRED_NAME_3
		public	PRED_NAME_4
		public	PRED_NAME_5
		public	PRED_NAME_6
		public	PREFIX_PRECEDENCE_BY_TOKEN
		public	PROGRAM_PSP
		public	PSEUDO_REGISTER_TABLE
		public	PSEUDO_REG_BP_SYMBOL
		public	PSEUDO_REG_SP_SYMBOL
		public	PTRDIFF_TYPE
		public	REAL_ADD_FN
		public	REAL_DIV_FN
		public	REAL_MINUS_ONE
		public	REAL_MUL_FN
		public	REAL_ONE
		public	REAL_SUB_FN
		public	REAL_ZERO
		public	RECORDING_TOKENS
		public	REGALLOC_SCOPE_NODE
		public	REGISTER_ARGUMENT_LOAD_OPS
		public	REGISTER_ARGUMENT_MASKS
		public	REGISTER_ENCODING_TABLE
		public	REGISTER_HISTORY_CURSOR
		public	REGISTER_MASK_TABLE
		public	REGISTER_NEED_TABLE
		public	REGVAR_ASSIGNED_HOOK
		public	REG_CLASS_IS_WORD
		public	REG_CLASS_MASK_TABLE
		public	REG_HISTORY_POOL_FREE_LIST
		public	REG_HISTORY_POOL_SEG
		public	REG_MASK_BX_SI_DI
		public	REG_MASK_CX
		public	REG_MASK_ES
		public	REG_MASK_HIGH_BYTES
		public	REG_MASK_LOW_BYTES
		public	REG_MASK_SI_DI
		public	RELOCATION_POOL_SEG
		public	REPLAY_STREAM_1
		public	REPLAY_STREAM_2
		public	REPLAY_STREAM_3
		public	RESERVE_BYTES_HOOK
		public	RESET_EXPR_POOL_HOOK
		public	RESOLVED_REQUEST_COUNT
		public	RETURN_BLOCK_WORD20_HOOK
		public	RETURN_FORM_SEEN
		public	RETURN_TYPE_OMITTED
		public	RUNTIME_HELPER_FUNC_TYPE
		public	SAVED_INT18_VECTOR
		public	SAVED_INT1B_VECTOR
		public	SAVED_OPTION_BLOCK
		public	SAVED_REG_MASK
		public	SAVE_SP
		public	SAVE_SS
		public	SAW_RETURN_WITHOUT_VALUE
		public	SAW_RETURN_WITH_VALUE
		public	SCOPE_ENTER_DEBUG_HOOK
		public	SCOPE_EXIT_DEBUG_HOOK
		public	SCOPE_LINK10_MARK
		public	SCOPE_LINK10_MARK_HIGH
		public	SCOPE_POOL_SEG
		public	SCOPE_STACK_DEPTH
		public	SCOPE_STATE
		public	SCRATCH_TEMP_VARIABLE
		public	SEARCH_BUFFER
		public	SEARCH_LIST
		public	SEARCH_PATH_NAME
		public	SEARCH_SEPARATOR
		public	SECOND_ASM_OPERAND
		public	SEGDEF_POOL_SEG
		public	SEGMENT_COUNT
		public	SEGMENT_LIST_HEAD
		public	SEGMENT_LIST_TAIL
		public	SEGMENT_POOL_USED
		public	SEG_DATA_BLOCK_POOL_SEG
		public	SELECTED_SEGDEF_COPY
		public	SELECTED_SEGDEF_ENTRY
		public	SELECTED_SEGMENT_ID
		public	SESSION_PHASE
		public	SETARGV_SYMBOL
		public	SETENVP_SYMBOL
		public	SET_SYMBOL_OFFSET_HOOK
		public	SET_SYMBOL_SEGMENT_HOOK
		public	SET_SYMBOL_VARIABLE_HOOK
		public	SHORT_TYPE
		public	SIGNED_COMPARE_JUMP_KIND
		public	SINGLE_CHAR_TOKEN_TABLE
		public	SIZE_OF_TYPE_CHECKED_HOOK
		public	SIZE_T_TYPE
		public	SOURCE_FILE_LIST
		public	SPECIAL_MEMBER_KIND
		public	SPECIAL_NAME
		public	SPILLED_REQUEST_COUNT
		public	SRCFILE_POOL_SEG
		public	STACK_BALANCE_NEEDED
		public	STACK_LIMIT
		public	STACK_PRECEDENCE_BY_OP
		public	STACK_TOP
		public	STARTUP_BODY_ACTIVE
		public	STATEMENT_LABELED_FLAG
		public	STATEMENT_NEST_DEPTH
		public	STMT_NO_GOTO_OR_LABEL_FLAG
		public	STMT_SCOPE_BLOCK
		public	STORAGE_CLASS_NAMES
		public	STORAGE_CLASS_TOKEN
		public	STORAGE_POOL_SEG
		public	STORAGE_RECORD_COUNT
		public	STREAM_HOOK
		public	STRING_CHAR_TYPE
		public	STRING_DATA
		public	STRING_LITERAL_SYMBOL
		public	STRING_LITERAL_SYMBOL_HOOK
		public	STRING_POOL_SEG
		public	STRING_TOKEN_PENDING
		public	STRUCT_BODY_TYPE
		public	STRUCT_RETURN_PARAM
		public	STR_0
		public	STR_01
		public	STR_0X0100
		public	STR_0X0296
		public	STR_1
		public	STR_286
		public	STR_286P
		public	STR_287
		public	STR_ADD
		public	STR_ADD_SS_BX
		public	STR_ADR
		public	STR_AND
		public	STR_AN_ARITHMETIC_TYPE
		public	STR_AN_INTEGRAL_TYPE
		public	STR_AROW
		public	STR_ARRAY_BOUNDS
		public	STR_ARRAY_BOUNDS_2
		public	STR_ARWM
		public	STR_ASG
		public	STR_ASM
		public	STR_ASM_2
		public	STR_ASM_EXT
		public	STR_ASM_STATEMENT_CRLF
		public	STR_ASSUME_CS
		public	STR_ASSUME_CS_2
		public	STR_AVAILABLE_MEMORY
		public	STR_AX_AX
		public	STR_A_MEMBER_FUNCTION
		public	STR_A_POINTER_TYPE
		public	STR_A_SCALAR_TYPE
		public	STR_A_SIMPLE_TYPE
		public	STR_A_STANDARD_CONVERSION
		public	STR_B
		public	STR_BACKSLASH
		public	STR_BLANK_COMMENT_LINE
		public	STR_BORLAND_C_VERSION_2_0
		public	STR_BP
		public	STR_BREAK
		public	STR_BRKLVL
		public	STR_BSS
		public	STR_BSS_BASE_LABEL
		public	STR_BX
		public	STR_BYTE
		public	STR_BYTE_2
		public	STR_B_LABEL_BYTE_B_W_LABEL_WORD
		public	STR_CALL
		public	STR_CMP
		public	STR_CODE
		public	STR_COLON
		public	STR_COLON_2
		public	STR_COLON_COLON
		public	STR_COLON_CRLF
		public	STR_COLON_CR_NL
		public	STR_COLON_SPACE
		public	STR_COMA
		public	STR_COMMENT_INDENT
		public	STR_CONST
		public	STR_CONST_2
		public	STR_CONST_3
		public	STR_CONTINUE
		public	STR_CPP
		public	STR_CPP_EXT
		public	STR_CRLF_2
		public	STR_CRLF_3
		public	STR_CRLF_ECHO
		public	STR_CR_NL
		public	STR_CS_DGROUP
		public	STR_CTR
		public	STR_C_3
		public	STR_C_4
		public	STR_C_5
		public	STR_C_6
		public	STR_C_7
		public	STR_C_8
		public	STR_C_EXT
		public	STR_D
		public	STR_DATA
		public	STR_DB
		public	STR_DB_0CBH
		public	STR_DB_2
		public	STR_DB_LINE_CRLF
		public	STR_DD
		public	STR_DEBUG_B
		public	STR_DEBUG_C
		public	STR_DEBUG_C_2
		public	STR_DEBUG_C_3
		public	STR_DEBUG_C_4
		public	STR_DEBUG_C_E9
		public	STR_DEBUG_E
		public	STR_DEBUG_F
		public	STR_DEBUG_L
		public	STR_DEC
		public	STR_DEF
		public	STR_DEFINE
		public	STR_DEFINED
		public	STR_DELE
		public	STR_DELETE
		public	STR_DELTA
		public	STR_DGROUP
		public	STR_DGROUP_2
		public	STR_DIAG_NEWLINE
		public	STR_DIV
		public	STR_DOSCALLS_LIB
		public	STR_DOT_DOT_DOT
		public	STR_DOUBLE_QUOTE
		public	STR_DO_WHILE
		public	STR_DO_WHILE_2
		public	STR_DS
		public	STR_DTR
		public	STR_DUP
		public	STR_DUP_0
		public	STR_DW
		public	STR_DWORD
		public	STR_DW_2
		public	STR_D_CDECL
		public	STR_D_COMPACT
		public	STR_D_FASTCALL
		public	STR_D_HUGE
		public	STR_D_LABEL_BYTE_D_W_LABEL_WORD
		public	STR_D_LARGE
		public	STR_D_MEDIUM
		public	STR_D_PASCAL
		public	STR_D_SMALL
		public	STR_D_TINY
		public	STR_E
		public	STR_EMIT
		public	STR_EMPTY_2
		public	STR_EMPTY_3
		public	STR_EMPTY_MACRO_VALUE
		public	STR_EMU2DLL_LIB
		public	STR_EMU2STUB_LIB
		public	STR_EMU2_LIB
		public	STR_EMU_LIB
		public	STR_ENDP
		public	STR_ENDS
		public	STR_END_CRLF_EOF
		public	STR_ENUM
		public	STR_ENUM_2
		public	STR_EQL
		public	STR_EQU
		public	STR_EQU_S
		public	STR_ERROR
		public	STR_ERRORS_IN_COMPILE
		public	STR_EXTRN
		public	STR_EXTRN_DGROUP_WORD
		public	STR_EXTRN_TURBOFLOAT_WORD
		public	STR_F
		public	STR_FAR
		public	STR_FAR_2
		public	STR_FAR_5
		public	STR_FAR_DATA
		public	STR_FAR_FUNC
		public	STR_FAR_PTR
		public	STR_FATAL
		public	STR_FCOMPP
		public	STR_FIARQQ
		public	STR_FICRQQ
		public	STR_FIDRQQ
		public	STR_FIERQQ
		public	STR_FISRQQ
		public	STR_FIWRQQ
		public	STR_FJARQQ
		public	STR_FJCRQQ
		public	STR_FJSRQQ
		public	STR_FMT_SPACE_LONG
		public	STR_FMT_SPACE_STRING
		public	STR_FOR
		public	STR_FOR_2
		public	STR_FP87_LIB
		public	STR_FRIEND
		public	STR_FRIEND_2
		public	STR_FRIEND_3
		public	STR_FRIEND_4
		public	STR_FRIEND_5
		public	STR_FTOL
		public	STR_GEQ
		public	STR_GOTO
		public	STR_GOTO_2
		public	STR_GROUP
		public	STR_GTR
		public	STR_IF
		public	STR_IFNDEF_VERSION_DEBUG_MACRO_E
		public	STR_IF_2
		public	STR_IF_4
		public	STR_INC
		public	STR_INCLUDE_GIVEN_MARK
		public	STR_IND
		public	STR_IN_FUNCTION
		public	STR_JMP
		public	STR_JMP_FAR_PTR
		public	STR_JMP_NEAR_PTR
		public	STR_JMP_WORD_PTR_CS
		public	STR_JMP_WORD_PTR_CS_BX
		public	STR_LABEL
		public	STR_LABEL_WORD
		public	STR_LAND
		public	STR_LEQ
		public	STR_LINE
		public	STR_LOCAL_DESTRUCTORS
		public	STR_LOR
		public	STR_LPAREN_RPAREN
		public	STR_LSH
		public	STR_LSS
		public	STR_MAIN
		public	STR_MAIN_2
		public	STR_MISSING_FUNCTION
		public	STR_ML
		public	STR_MOD
		public	STR_MOV
		public	STR_MOV_BX_OFFSET
		public	STR_MOV_BX_SP
		public	STR_MOV_CX_OFFSET_7_PUSH
		public	STR_MUL
		public	STR_N
		public	STR_NEAR
		public	STR_NEAR_2
		public	STR_NEAR_3
		public	STR_NEAR_6
		public	STR_NEAR_FUNC
		public	STR_NEAR_PTR
		public	STR_NEQ
		public	STR_NEW
		public	STR_NEWLINE_INPUT
		public	STR_NEW_2
		public	STR_NOT
		public	STR_O
		public	STR_OBJ
		public	STR_OBJ_2
		public	STR_OBJ_3
		public	STR_OFFSET
		public	STR_OPERATOR
		public	STR_OPERATOR_2
		public	STR_OPERATOR_3
		public	STR_OPERATOR_4
		public	STR_OPERATOR_5
		public	STR_OPERATOR_DELETE
		public	STR_OPERATOR_NEW
		public	STR_OR
		public	STR_OVERFLOW
		public	STR_OVERLAY_LIB
		public	STR_O_3
		public	STR_O_PLUS_CRLF
		public	STR_PAD
		public	STR_PADA
		public	STR_PADD
		public	STR_PARA
		public	STR_PASCAL_2
		public	STR_PCMP
		public	STR_PDEA
		public	STR_PINA
		public	STR_PLUS_CRLF
		public	STR_PLUS_CRLF_O
		public	STR_PLUS_CRLF_O_2
		public	STR_PRAGMA
		public	STR_PRAGMA_DIRECTIVE
		public	STR_PROC
		public	STR_PSBA
		public	STR_PSBP
		public	STR_PSUB
		public	STR_PUBLIC
		public	STR_PUBLIC_2
		public	STR_PUSH_CS_CALL
		public	STR_PUSH_OFFSET_6
		public	STR_P_ST
		public	STR_QUEST
		public	STR_QUOTE_CR_NL
		public	STR_QWORD
		public	STR_R
		public	STR_RAND
		public	STR_RBRACKET_COMMA
		public	STR_RDIV
		public	STR_REFERENCE
		public	STR_RETURN
		public	STR_RLSH
		public	STR_RMIN
		public	STR_RMOD
		public	STR_RMUL
		public	STR_ROR
		public	STR_RPAREN
		public	STR_RPLU
		public	STR_RRSH
		public	STR_RSH
		public	STR_RXOR
		public	STR_S
		public	STR_SCOPY
		public	STR_SCOPY_2
		public	STR_SEG
		public	STR_SEGMENT
		public	STR_SEGMENT_VIRTUAL
		public	STR_SETARGV
		public	STR_SETARGV_2
		public	STR_SETENVP
		public	STR_SETENVP_2
		public	STR_SHORT
		public	STR_SLASH_2
		public	STR_SLXMUL
		public	STR_SPACE_COMMA
		public	STR_SPACE_SLASH
		public	STR_SPACE_SPACE_SEMI
		public	STR_SPUSH
		public	STR_STAR_RPAREN
		public	STR_STATIC_2
		public	STR_STATIC_VARIABLES
		public	STR_STKLEN_2
		public	STR_STRUCT
		public	STR_ST_0
		public	STR_ST_0_ST
		public	STR_SUB
		public	STR_SUBS
		public	STR_SUBSCRIPTING
		public	STR_SUBSCRIPTING_2
		public	STR_SWITCH
		public	STR_SWITCH_2
		public	STR_SYNTAX_IS_BCC_OPTIONS
		public	STR_S_2
		public	STR_S_LABEL_BYTE
		public	STR_TAB_AT_AT
		public	STR_TBYTE
		public	STR_TC86_BORLAND_TURBO_C_2_0
		public	STR_TEXT
		public	STR_TEXT_2
		public	STR_TLINK_EXE
		public	STR_TURBOC_LN
		public	STR_TURBOC_LN_2
		public	STR_TURBOFLOAT
		public	STR_TURBOFLOAT_2
		public	STR_TYPE_CONVERSION
		public	STR_UNION
		public	STR_VINDEX
		public	STR_VIRTUAL
		public	STR_VIRTUAL_2
		public	STR_VIRTUAL_3
		public	STR_VIRTUAL_4
		public	STR_VIRTUAL_5
		public	STR_VOID
		public	STR_VOLATILE
		public	STR_VOLATILE_2
		public	STR_VOLATILE_3
		public	STR_VSF
		public	STR_VSN
		public	STR_WARNING
		public	STR_WHILE
		public	STR_WHILE_2
		public	STR_WORD
		public	STR_X
		public	STR_X5F_2
		public	STR_XFB
		public	STR_Y
		public	STR_ZI
		public	STR_ZYXWVUTSRQPONMLKJIHGFEDC
		public	STR__
		public	STR__FAR
		public	STR__FPURE_ERROR_
		public	STR__NPURE_ERROR_
		public	STR__SETARGV__
		public	STR__SETENVP__
		public	STR__STCON_
		public	STR__STDES_
		public	STR__TEXT
		public	STR__VECTOR_APPLY_
		public	STR__VECTOR_DELETE_
		public	STR__VECTOR_NEW_
		public	STR__VECTOR_VAPPLY_
		public	STR__VECTOR_VNEW_
		public	STR___CDECL__
		public	STR___DLL__
		public	STR___EMIT__
		public	STR___FASTCALL__
		public	STR___MSDOS__
		public	STR___MULTI_THREAD__
		public	STR___OS2__
		public	STR___OVERLAY__
		public	STR___PASCAL__
		public	STR___SETARGV__
		public	STR___SETENVP__
		public	STR___SINGLE_THREAD__
		public	STR___TCPLUSPLUS__
		public	STR___TURBOC__
		public	SUPPRESS_WARNINGS_DEPTH
		public	SWAP_EXCHANGE_ALLOWED
		public	SWAP_GROW_FILE_ALLOWED
		public	SWAP_OPCODE_FLAG
		public	SWITCH_BIT_200_FLAG
		public	SWITCH_CASE_LIST
		public	SWITCH_DEFAULT_LABEL
		public	SWITCH_STATE_SCOPE
		public	SWITCH_TABLE_LIST
		public	SYMBOL_A1
		public	SYMBOL_A2
		public	SYMBOL_B1
		public	SYMBOL_B2
		public	SYMBOL_ELEMENT_KIND_HOOK
		public	SYMBOL_INDEX_HOOK
		public	SYMBOL_POOL_SEG
		public	SYMBOL_RECORD_SIZE
		public	TASM_PROGRAM_NAME
		public	TEMP_DESTRUCTOR_LIST
		public	TEMP_ENTRY_POOL_SEG
		public	TEMP_NAME_COUNTER
		public	TERNARY_ELSE_LEVEL
		public	THIS_NAME
		public	TOKEN_AUX
		public	TOKEN_CONST_VALUE
		public	TOKEN_CONVERT
		public	TOKEN_FILE_NODE
		public	TOKEN_LENGTH
		public	TOKEN_LIMIT
		public	TOKEN_LINE
		public	TOKEN_MASK
		public	TOKEN_NAMES
		public	TOKEN_OPERATOR_CODE
		public	TOKEN_POOL
		public	TOKEN_POOL_STEP
		public	TOKEN_POOL_UNIT
		public	TOKEN_POOL_USED
		public	TOKEN_POSITION
		public	TOKEN_PTR
		public	TOKEN_PUSHED_BACK
		public	TOKEN_RECORD_STREAM
		public	TOKEN_START_FLAGS
		public	TOKEN_STREAM_HANDLE
		public	TOKEN_STREAM_POOL_SEG
		public	TOKEN_STREAM_POS
		public	TOKEN_TEXT
		public	TOKEN_TEXT_BUFFER
		public	TOKEN_TYPE
		public	TREE_HAS_SIDE_EFFECTS_HOOK
		public	TYPECHECK_OP_FLAGS
		public	TYPE_ALIGNMENT_HOOK
		public	TYPE_DEBUG_ID_COUNTER
		public	TYPE_EXPR
		public	TYPE_FLAGS
		public	TYPE_HOOK
		public	TYPE_LOCAL
		public	TYPE_POOL
		public	TYPE_POOL_LENGTH
		public	TYPE_POOL_LENGTH_MARK
		public	TYPE_POOL_WORD6
		public	TYPE_RANGE_TABLE
		public	TYPE_RECORD_SIZE
		public	TYPE_SIZE_LOW
		public	UNSIGNED_CHAR
		public	UNSIGNED_COMPARE_JUMP_KIND
		public	UNSIGNED_INT_TYPE
		public	VARIABLE_TABLE_END
		public	VARIABLE_TABLE_FREE_LIST
		public	VARIABLE_TABLE_SEG
		public	VECTOR_APPLY_SYMBOL
		public	VECTOR_DELETE_SYMBOL
		public	VECTOR_NEW_SYMBOL
		public	VECTOR_VAPPLY_SYMBOL
		public	VECTOR_VNEW_SYMBOL
		public	VOID_NOARG_FUNC_TYPE
		public	VOID_POINTER_TYPE
		public	VOID_TYPE
		public	VTABLE_CLASS_LIST
		public	VTABLE_ENTRY_CLASS_TYPE
		public	VTABLE_ENTRY_PTR_TYPE
		public	VTABLE_FAR_FUNC_MEMBER
		public	VTABLE_MODE
		public	VTABLE_NEAR_FUNC_MEMBER
		public	VTABLE_PTR_NAME
		public	WARNING_SWITCH_STATE
		public	WARNING_SWITCH_TABLE
		public	WARN_PRO_FLAG
		public	WORD_HOOK
		public	_CTYPE
		public	_PSP
		public	DGROUP_END
_DATA		segment para public 'DATA'
ACTIVE_HEAP	label	byte
ERRNO	label	byte
		db	000h,000h,000h,000h,000h,000h
HEAP_START_SEG	label	byte
		dw	_DGEND
		db	000h,000h
		dw	_DGEND
		db	000h,000h
HEAP_END_SEG	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h
PROGRAM_PSP	label	byte
		db	000h,000h
ENVIRONMENT_SEG	label	byte
		db	000h,000h
_PSP	label	byte
		db	000h,000h
STR_BORLAND_C_VERSION_2_0	label	byte
		db	'Turbo C++  Version 1.01 Copyright (c) 19','90 Borland International'
		db	00Dh,00Ah,000h
STR_AVAILABLE_MEMORY	label	byte
		db	00Dh,00Ah,009h,'Available memory %ld',00Dh,00Ah,000h
STR_SYNTAX_IS_BCC_OPTIONS	label	byte
		db	'Syntax is: TCC [ options ] file[s]     *',' = default; -x- = turn switch x off'
		db	00Dh,00Ah,'  -1      80186/286 Instructions    -2  ','    80286 Protected Mode Inst.'
		db	00Dh,00Ah,'  -Ax     Disable extensions        -B  ','    Compile via assembly'
		db	00Dh,00Ah,'  -C      Allow nested comments     -Dxx','x   Define macro'
		db	00Dh,00Ah,'  -Exxx   Alternate Assembler name  -G  ','    Generate for speed'
		db	00Dh,00Ah,'  -Ixxx   Include files directory   -K  ','    Default char is unsigned'
		db	00Dh,00Ah,'  -Lxxx   Libraries directory       -M  ','    Generate link map'
		db	00Dh,00Ah,'  -N      Check stack overflow      -O  ','    Optimize jumps'
		db	00Dh,00Ah,'  -P      Force C++ compile         -Qxx','x   Memory usage control'
		db	00Dh,00Ah,'  -S      Produce assembly output   -Txx','x   Set assembler option'
		db	00Dh,00Ah,'  -Uxxx   Undefine macro            -Vx ','    Virtual table control'
		db	00Dh,00Ah,'  -X      Suppress autodep. output  -Yx ','    Overlay control'
		db	00Dh,00Ah,'  -Z      Optimize register usage   -a  ','    Generate word alignment'
		db	00Dh,00Ah,'  -b    * Treat enums as integers   -c  ','    Compile only'
		db	00Dh,00Ah,'  -d      Merge duplicate strings   -exx','x   Executable file name'
		db	00Dh,00Ah,'  -fxx    Floating point options    -gN ','    Stop after N warnings'
		db	00Dh,00Ah,'  -iN     Max. identifier length    -jN ','    Stop after N errors'
		db	00Dh,00Ah,'  -k      Standard stack frame      -lx ','    Set linker option'
		db	00Dh,00Ah,'  -mx     Set Memory Model          -nxx','x   Output file directory'
		db	00Dh,00Ah,'  -oxxx   Object file name          -p  ','    Pascal calls'
		db	00Dh,00Ah,'  -r    * Register variables        -u  ','  * Underscores on externs'
		db	00Dh,00Ah,'  -v      Source level debugging    -wxx','x   Warning control'
		db	00Dh,00Ah,'  -y      Produce line number info  -zxx','x   Set segment names'
		db	000h
; PAD-POINT (tools/link.py --mod --pad-data inserts its test padding here)
STR_ASM	label	byte
		db	'.asm',000h
STR_OBJ	label	byte
		db	'.obj',000h,000h,'$*$*$*',000h,007h,009h,000h,'YOM',000h
HEAP_SAVED_TOP_KEY	label	byte
		db	000h,000h
HANDLE_RING_NEWEST	label	byte
		db	000h,000h
HANDLE_RING_TAG_CURSOR	label	byte
		db	'P',000h
HANDLE_RING_UNTAG_CURSOR	label	byte
		db	0BFh,000h
HEAP_DESCRIPTOR_SEGMENTS	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h
OWNER_TAG_BITMAP	label	byte
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h
HEAP_CPU_TYPE	label	byte
		db	000h,000h
SWAP_GROW_FILE_ALLOWED	label	byte
		db	001h,000h
SWAP_EXCHANGE_ALLOWED	label	byte
		db	000h,000h
OVERLAY_DATA_SIZE	label	byte
		db	000h,000h,000h,000h
STR_FRIEND_5	label	byte
		db	'friend',000h
STR_VIRTUAL_5	label	byte
		db	'virtual',000h
STR_C_7	label	byte
		db	'C++',000h
STR_C_8	label	byte
		db	'C',000h,000h
NO_SOURCE_LOCATION	label	byte
		db	000h,000h,000h,000h,000h,000h
POINTER_TEXT	label	byte
		db	'pointer',000h
STR_STATIC_VARIABLES	label	byte
		db	'static variables',000h
STR_FRIEND	label	byte
		db	'friend',000h
STR_VIRTUAL	label	byte
		db	'virtual',000h
STR_GOTO	label	byte
		db	'Goto',000h
STR_IF	label	byte
		db	'If',000h
STR_SWITCH	label	byte
		db	'Switch',000h
STR_WHILE	label	byte
		db	'While',000h
STR_DO_WHILE	label	byte
		db	'Do-while',000h
STR_FOR	label	byte
		db	'For',000h
EXPR_OP_FLAGS	label	byte
		db	004h,004h,004h,004h,004h,004h,004h,004h,002h,000h,002h,000h
		db	000h,000h,000h,002h,002h,002h,001h,001h,001h,001h,001h,001h
		db	001h,001h,001h,001h,001h,008h,008h,008h,008h,008h,008h,000h
		db	000h,000h,000h,008h,008h,000h,000h,000h,000h,000h,000h,000h
		db	008h,000h,000h,004h,000h,000h,001h,000h,004h,004h,000h,000h
		db	000h,000h,000h,001h,001h,001h,000h,001h,000h,000h,001h,001h
		db	005h,000h,004h,000h
TYPE_FLAGS	label	byte
		db	000h,002h,'P',01Dh,000h,018h,010h,01Ch,000h,018h,000h,007h,000h
		db	002h,000h,003h,000h,014h,'@',019h,000h,000h,000h,01Ch,000h,01Ch
		db	000h,01Ch,000h,01Ch,000h,01Ch,000h,01Ch,000h,01Ch,000h,01Ch
		db	000h,01Ch,000h,01Ch,000h,01Ch,'@',01Dh,'@',01Dh,'P',01Dh,000h
		db	01Ch,000h,01Ch,'P',01Dh,000h,01Ch,000h,01Ch,000h,01Ch,000h,01Ch
		db	000h,018h,000h,01Bh,000h,01Ch,000h,01Ch,000h,01Ch,000h,01Ch
		db	000h,01Ch,000h,01Ch,000h,01Ch,000h,01Ch,'@',01Dh,'`',01Dh,'@'
		db	019h,'@',01Dh,'@',01Dh,000h,018h,000h,01Ch,'X',019h,'@',019h
		db	'@',019h,'@',019h,009h,012h,009h,012h,009h,012h,009h,012h,009h
		db	012h,00Eh,01Ah,00Eh,01Ah,00Eh,01Ah,00Eh,01Ah,00Eh,01Ah,00Eh
		db	01Ah,00Eh,01Ah,00Eh,01Ah,00Ah,01Ah,00Ah,01Ah,00Ah,01Ah,00Eh
		db	01Ah,010h,'0',010h,'0',010h,'0',000h,'0',00Ah,01Ah,00Ah,01Ah
		db	010h,'0',010h,'0',010h,'0',010h,'0',010h,'0',010h,'0',010h,'0'
		db	010h,'0',010h,'0',010h,'0',010h,'0',080h,003h,080h,003h,000h
		db	003h,000h,003h,080h,003h,080h,003h,080h,003h,080h,003h,000h
		db	007h,000h,003h,000h,003h,000h,003h,000h,001h,000h,000h,'@',019h
		db	000h,004h,'@',019h,00Ah,01Ah,'@',01Dh,009h,012h,009h,012h,'@'
		db	01Dh,'P',019h,009h,012h,' ',000h,' ',000h,' ',000h,'@',019h
		db	009h,012h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
WARNING_SWITCH_TABLE	label	byte
		db	'att',001h,'bbf',000h,'bdf',001h,'bei',001h,'scp',001h,'lin'
		db	001h,'lvc',001h,'lvc',001h,'lvc',001h,'lvc',001h,'ret',001h
		db	'nci',001h,'inl',001h,'obi',001h,'ofp',001h,'ovl',001h,'pin'
		db	000h,'omf',001h,'pad',000h,'dcl',001h,'amb',000h,'amp',000h
		db	'par',001h,'asc',001h,'asm',000h,'bgt',001h,'pro',000h,'pro'
		db	000h,'cln',000h,'cpt',001h,'def',000h,'rng',001h,'dup',001h
		db	'pia',001h,'rvl',001h,'sig',000h,'nod',000h,'eff',001h,'aus'
		db	001h,'ill',001h,'sus',001h,'rch',001h,'rpt',001h,'stv',000h
		db	'vrt',001h,'big',001h,'ucp',000h,'use',000h,'zdi',001h,'bcs'
		db	001h,'stu',001h,'ext',001h,'bfs',001h,'dpu',001h,'fdt',001h
		db	'eas',001h,'hid',001h,'ncf',001h,'ncf',001h,000h,000h,000h,000h
REAL_ZERO	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
REAL_ONE	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,080h,0FFh,'?'
REAL_MINUS_ONE	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,080h,0FFh
EXPR_FLAGS	label	byte
		db	0BFh,001h,'!',001h,'!',001h,'!',001h,'!',002h,002h,002h,000h
		db	00Ch,018h,00Ch,00Ch,000h,000h,'@@',001h,000h
C9_TOKEN_NAMES	label	byte
		db	000h,000h,081h,000h,000h,000h,001h,000h,000h,000h,002h,000h
		db	000h,000h,003h,000h,000h,000h,004h,000h,000h,000h,005h,000h
		db	000h,000h,006h,000h,000h,000h,007h,000h,000h,000h,008h,000h
		db	000h,000h,009h,000h,000h,000h,00Bh,000h,000h,000h,00Ch,000h
		db	000h,000h,00Dh,000h,000h,000h,00Eh,000h,000h,000h,00Fh,000h
		db	000h,000h,010h,000h,000h,000h,011h,000h,000h,000h,012h,000h
		db	000h,000h,013h,000h,000h,000h,014h,000h,000h,000h,015h,000h
		db	000h,000h,016h,000h,000h,000h,017h,000h,000h,000h,018h,000h
		db	000h,000h,019h,000h,000h,000h,01Ah,000h,000h,000h,01Bh,000h
		db	000h,000h,01Ch,000h,000h,000h,01Dh,000h,000h,000h,01Eh,000h
		db	000h,000h,01Fh,000h,000h,000h,' ',000h,000h,000h,'!',000h,000h
		db	000h,'"',000h,000h,000h,'#',000h,000h,000h,'$',000h,000h,000h
		db	'%',000h,000h,000h,'&',000h,000h,000h,027h,000h,000h,000h,'('
		db	000h,000h,000h,')',000h,000h,000h,'*',000h,000h,000h,'+',000h
		db	000h,000h,',',000h,000h,000h,'-',000h,000h,000h,'.',000h,000h
		db	000h,'/',000h,000h,000h,'0',000h,000h,000h,'5',000h,000h,000h
		db	'6',000h,000h,000h,'7',000h,000h,000h,'8',000h,000h,000h,'9'
		db	000h,000h,000h,':',000h,000h,000h,';',000h,000h,000h,'<',000h
		db	000h,000h,'=',000h,000h,000h,'>',000h,000h,000h,'?',000h,000h
		db	000h,'@',000h,000h,000h,'A',000h,000h,000h,'B',000h,000h,000h
		db	'C',000h,000h,000h,'D',000h,000h,000h,'E',000h,000h,000h,'F'
		db	000h,000h,000h,'G',000h,000h,000h,'H',000h,000h,000h,'I',000h
		db	000h,000h,'J',000h,000h,000h,'K',000h,000h,000h,'L',000h,000h
		db	000h,'M',000h,000h,000h,'N',000h,000h,000h,'O',000h,000h,000h
		db	'P',000h,000h,000h,'Q',000h,000h,000h,'R',000h,000h,000h,'S'
		db	000h,000h,000h,'T',000h,000h,000h,'U',000h,000h,000h,'V',000h
		db	000h,000h,'X',000h,000h,000h,'Y',000h,000h,000h,'Z',000h,000h
		db	000h,'[',000h,000h,000h,'\',000h,000h,000h,']',000h,000h,000h
		db	'^',000h,000h,000h,'_',000h,000h,000h,'`',000h,000h,000h,'a'
		db	000h,000h,000h,'b',000h,000h,000h,'c',000h,000h,000h,'d',000h
		db	000h,000h,'e',000h,000h,000h,'f',000h,000h,000h,'g',000h,000h
		db	000h,'h',000h,000h,000h,'i',000h,000h,000h,'j',000h,000h,000h
		db	'k',000h,000h,000h,'l',000h,000h,000h,'m',000h,000h,000h,'n'
		db	000h,000h,000h,'o',000h,000h,000h,'p',000h,000h,000h,'q',000h
		db	000h,000h,'r',000h
DATA_0B3E	label	byte
		db	000h,000h,'s',000h
C9_TOKEN_END	label	byte
		dw	offset DGROUP:DATA_0B3E,DGROUP
C9_TYPE_SIZES	label	byte
		db	000h,002h,008h,004h,00Ah,004h,00Ah,006h,00Ch,00Eh,00Fh,010h
		db	001h,000h
C33_TYPE_NAMES	label	byte
		dw	offset DGROUP:DATA_0BCA
		dw	offset DGROUP:DATA_0BD4
		dw	offset DGROUP:DATA_0BD9
		dw	offset DGROUP:DATA_0BE7
		dw	offset DGROUP:DATA_0BED
		dw	offset DGROUP:DATA_0BFC
		dw	offset DGROUP:DATA_0C00
		dw	offset DGROUP:DATA_0C0D
		dw	offset DGROUP:DATA_0C12
		dw	offset DGROUP:DATA_0C20
		dw	offset DGROUP:DATA_0C26
		dw	offset DGROUP:DATA_0C2D
		dw	offset DGROUP:DATA_0C39
		dw	offset DGROUP:DATA_0C3E
		dw	offset DGROUP:DATA_0C43
		dw	offset DGROUP:DATA_0C48
		dw	offset DGROUP:DATA_0C4C
		dw	offset DGROUP:DATA_0C51
		dw	offset DGROUP:DATA_0C59
		dw	offset DGROUP:DATA_0C6D
		dw	offset DGROUP:DATA_0C75
		dw	offset DGROUP:DATA_0C7C
C18_OPERATOR_TOKENS	label	byte
		db	081h,'123111',009h,016h,017h,018h,019h,01Ah,01Eh,01Fh,01Bh,01Ch
		db	01Dh,00Bh,00Ch,00Dh,00Eh,00Fh,010h,014h,015h,011h,012h,013h
		db	'$%',027h,'&)(',081h,081h,' !#"',081h,008h,081h,081h,081h,017h
		db	'+*',018h,01Bh,081h,081h,081h,081h,081h,081h,081h,003h,'/d0f-.l'
		db	01Bh,'i,k',081h,005h,081h,016h
DATA_0BCA	label	byte
		db	'undefined',000h
DATA_0BD4	label	byte
		db	'char',000h
DATA_0BD9	label	byte
		db	'unsigned char',000h
DATA_0BE7	label	byte
		db	'short',000h
DATA_0BED	label	byte
		db	'unsigned short',000h
DATA_0BFC	label	byte
		db	'int',000h
DATA_0C00	label	byte
		db	'unsigned int',000h
DATA_0C0D	label	byte
		db	'long',000h
DATA_0C12	label	byte
		db	'unsigned long',000h
DATA_0C20	label	byte
		db	'float',000h
DATA_0C26	label	byte
		db	'double',000h
DATA_0C2D	label	byte
		db	'long double',000h
DATA_0C39	label	byte
		db	'void',000h
DATA_0C3E	label	byte
		db	'near',000h
DATA_0C43	label	byte
		db	'_seg',000h
DATA_0C48	label	byte
		db	'far',000h
DATA_0C4C	label	byte
		db	'huge',000h
DATA_0C51	label	byte
		db	'array [',000h
DATA_0C59	label	byte
		db	'function returning',009h,000h
DATA_0C6D	label	byte
		db	'struct ',000h
DATA_0C75	label	byte
		db	'union ',000h
DATA_0C7C	label	byte
		db	'enum ',000h
STR___EMIT__	label	byte
		db	'__emit__',000h
STR_S_2	label	byte
		db	's@',000h
STR_MAIN_2	label	byte
		db	'main',000h
STR__SETARGV__	label	byte
		db	'_setargv__',000h
STR___SETARGV__	label	byte
		db	'__setargv__',000h
STR__SETENVP__	label	byte
		db	'_setenvp__',000h
STR___SETENVP__	label	byte
		db	'__setenvp__',000h
STR_NEW	label	byte
		db	'new',000h
STR__VECTOR_NEW_	label	byte
		db	'_vector_new_',000h
STR__VECTOR_VNEW_	label	byte
		db	'_vector_vnew_',000h
STR_DELETE	label	byte
		db	'delete',000h
STR__VECTOR_DELETE_	label	byte
		db	'_vector_delete_',000h
STR__VECTOR_APPLY_	label	byte
		db	'_vector_apply_',000h
STR__VECTOR_VAPPLY_	label	byte
		db	'_vector_vapply_',000h
STR__FPURE_ERROR_	label	byte
		db	'_fpure_error_',000h
STR__NPURE_ERROR_	label	byte
		db	'_npure_error_',000h
STR_FAR_FUNC	label	byte
		db	'far_func',000h
STR_NEAR_FUNC	label	byte
		db	'near_func',000h
STR_DELTA	label	byte
		db	'delta',000h
STR_VINDEX	label	byte
		db	'vindex',000h
STR_OFFSET	label	byte
		db	'offset',000h
STR_PAD	label	byte
		db	'pad',000h,000h
STR_EMPTY_2	label	byte
		db	000h,000h
STR__STCON_	label	byte
		db	'_STCON_',000h
STR__STDES_	label	byte
		db	'_STDES_',000h
STR_VSF	label	byte
		db	'$vsf',000h
STR_VSN	label	byte
		db	'$vsn',000h
C14_TYPE_ENCODINGS	label	byte
		dw	offset DGROUP:STR_QUEST,DGROUP
		dw	offset DGROUP:DATA_0DD8,DGROUP
		dw	offset DGROUP:DATA_0DDB,DGROUP
		dw	offset DGROUP:DATA_0DDE,DGROUP
		dw	offset DGROUP:DATA_0DE0,DGROUP
		dw	offset DGROUP:DATA_0DE3,DGROUP
		dw	offset DGROUP:DATA_0DE5,DGROUP
		dw	offset DGROUP:DATA_0DE8,DGROUP
		dw	offset DGROUP:DATA_0DEA,DGROUP
		dw	offset DGROUP:DATA_0DED,DGROUP
		dw	offset DGROUP:DATA_0DEF,DGROUP
		dw	offset DGROUP:DATA_0DF1,DGROUP
		dw	offset DGROUP:DATA_0DF3,DGROUP
		dw	offset DGROUP:STR_QUEST,DGROUP
		dw	offset DGROUP:DATA_0DF5,DGROUP
		dw	offset DGROUP:STR_QUEST,DGROUP
		dw	offset DGROUP:DATA_0DF8,DGROUP
		dw	offset DGROUP:STR_QUEST,DGROUP
		dw	offset DGROUP:STR_QUEST,DGROUP
		dw	offset DGROUP:STR_QUEST,DGROUP
		dw	offset DGROUP:STR_QUEST,DGROUP
		dw	offset DGROUP:STR_QUEST,DGROUP
C14_ARGUMENT_CODES	label	byte
		dw	offset DGROUP:DATA_0DFB,DGROUP
STR_QUEST	label	byte
		db	'?',000h
DATA_0DD8	label	byte
		db	'zc',000h
DATA_0DDB	label	byte
		db	'uc',000h
DATA_0DDE	label	byte
		db	's',000h
DATA_0DE0	label	byte
		db	'us',000h
DATA_0DE3	label	byte
		db	'i',000h
DATA_0DE5	label	byte
		db	'ui',000h
DATA_0DE8	label	byte
		db	'l',000h
DATA_0DEA	label	byte
		db	'ul',000h
DATA_0DED	label	byte
		db	'f',000h
DATA_0DEF	label	byte
		db	'd',000h
DATA_0DF1	label	byte
		db	'g',000h
DATA_0DF3	label	byte
		db	'v',000h
DATA_0DF5	label	byte
		db	'ur',000h
DATA_0DF8	label	byte
		db	'up',000h
DATA_0DFB	label	byte
		db	'0123456789abcdefghijklmnopqrstuvwxyz',000h
STR_ADD	label	byte
		db	'add',000h
STR_SUB	label	byte
		db	'sub',000h
STR_MUL	label	byte
		db	'mul',000h
STR_DIV	label	byte
		db	'div',000h
STR_MOD	label	byte
		db	'mod',000h
STR_X	label	byte
		db	'x'
STR_OR	label	byte
		db	'or',000h
STR_AND	label	byte
		db	'and',000h
STR_CMP	label	byte
		db	'cmp',000h
STR_ASG	label	byte
		db	'asg',000h
STR_LSS	label	byte
		db	'lss',000h
STR_GTR	label	byte
		db	'gtr',000h
STR_RPLU	label	byte
		db	'rplu',000h
STR_RMIN	label	byte
		db	'rmin',000h
STR_RMUL	label	byte
		db	'rmul',000h
STR_RDIV	label	byte
		db	'rdiv',000h
STR_RMOD	label	byte
		db	'rmod',000h
STR_RXOR	label	byte
		db	'rxor',000h
STR_RAND	label	byte
		db	'rand',000h
STR_ROR	label	byte
		db	'ror',000h
STR_LSH	label	byte
		db	'lsh',000h
STR_RSH	label	byte
		db	'rsh',000h
STR_RLSH	label	byte
		db	'rlsh',000h
STR_RRSH	label	byte
		db	'rrsh',000h
STR_EQL	label	byte
		db	'eql',000h
STR_NEQ	label	byte
		db	'neq',000h
STR_LEQ	label	byte
		db	'leq',000h
STR_GEQ	label	byte
		db	'geq',000h
STR_LAND	label	byte
		db	'land',000h
STR_LOR	label	byte
		db	'lor',000h
STR_CALL	label	byte
		db	'call',000h
STR_SUBS	label	byte
		db	'subs',000h
STR_NEW_2	label	byte
		db	'new',000h
STR_DELE	label	byte
		db	'dele',000h
STR_AROW	label	byte
		db	'arow',000h
STR_COMA	label	byte
		db	'coma',000h
STR_ARWM	label	byte
		db	'arwm',000h
STR_IND	label	byte
		db	'ind',000h
STR_ADR	label	byte
		db	'adr',000h
STR_NOT	label	byte
		db	'not',000h
STR_INC	label	byte
		db	'inc',000h
STR_DEC	label	byte
		db	'dec',000h
STR_CTR	label	byte
		db	'ctr',000h
STR_DTR	label	byte
		db	'dtr',000h
STR_ZYXWVUTSRQPONMLKJIHGFEDC	label	byte
		db	'zyxwvutsrqponmlkjihgfedcba0123456789ABCD','EFGHIJKLMNOPQRSTUVWXYZ_'
		db	000h
STR_LOCAL_DESTRUCTORS	label	byte
		db	'local destructors',000h
STR_ARRAY_BOUNDS	label	byte
		db	'Array bounds',000h,000h
STR_A_MEMBER_FUNCTION	label	byte
		db	'a member function',000h
STR_FRIEND_2	label	byte
		db	'friend',000h
STR_VIRTUAL_2	label	byte
		db	'virtual',000h
STR_OPERATOR	label	byte
		db	'Operator []',000h
STR_OPERATOR_2	label	byte
		db	'Operator',009h,'[]',000h,000h
STR_REFERENCE	label	byte
		db	'reference',000h
C25_EMPTY_NAME	label	byte
		db	000h,000h
C27_STATIC_TEXT	label	byte
		db	'static',000h,000h
C31_DEFAULT_DISPATCH	label	byte
		dd	DEBUG_NUMBERS
		dd	NEW_BITFIELD_NODE_ALT
		dd	BCC_NODE_INTEGER
		dd	BCC_NODE_BINARY
		dd	BCC_NODE_MODE
		dd	C56_EMIT_NAME
		dd	TEMP_STORAGE_FOR_TYPE
		dd	BCC_NODE_RESET
		dd	ENCODE_ASM_SYMBOL_ALT
		dd	PARAMETER_COUNT
		dd	TYPE_ATTR_BYTE_0B
		dd	EMIT_DEBUG_TREE_LOCALS
		dd	END_SESSION
		dd	TYPE_ALIGNMENT
		dd	FIND_NAMED_FUNCTION_PREPARED
		dd	TREE_HAS_SIDE_EFFECTS_ALT
		dd	EVAL_CONSTANT_CONDITION
		dd	CODE_MASK
		dd	IS_BASED_NEAR_PTR
		dd	IS_STRING_LITERAL_STORAGE
		dd	TYPE_ATTR_BYTE_0C
		dd	BEGIN_BACKEND_PHASE
		dd	NEAR_PTR_SUBKIND
		dd	BASIC_TYPE_FOR_KIND
		dd	EMIT_DEBUG_GLOBALS
		dd	EMIT_DEBUG_BEGIN_SCOPE
		dd	EMIT_DEBUG_SCOPE_SYMBOLS
		dd	STORAGE_INTRINSIC_NUMBER
		dd	DUMP_ALL
		dd	EMIT_EXTDEF_PUBDEF_RECORDS
		dd	PARSE_ASM_MEMBER
		dd	PARSE_ASM_JUMP_LABEL
		dd	EXPAND_COMPOUND_ASSIGN_ALT
		dd	BCC_NODE_CONVERT
		dd	STORAGE_SEGMENT
		dd	SET_STORAGE_FLAG_20
		dd	SET_STORAGE_ARG_COUNT
		dd	SET_STORAGE_SEGMENT
		dd	SET_STORAGE_SEGMENT_FLAG_8
		dd	SET_STORAGE_FIRST_WORD
		dd	DECLARE_RUNTIME_SYMBOL
		dd	SYMBOL_CATEGORY
		dd	STRING_LITERAL_STORAGE
		dd	MAKE_ADDRESS_OF_TYPED
		dd	TYPE_CLASS_BYTE
		dd	STORAGE_TYPE_CLASS
		dd	STORAGE_TYPE_SIZE
		dd	SYMBOL_TYPE_OF_STORAGE
		dd	STORAGE_FIRST_WORD
STR_COLON	label	byte
		db	':',000h
STR_ERRORS_IN_COMPILE	label	byte
		db	'*** %d errors in Compile ***',00Ah,000h
STR_FATAL	label	byte
		db	'Fatal',000h
STR_IN_FUNCTION	label	byte
		db	' in function %s',000h
STR_WARNING	label	byte
		db	'Warning',000h
STR_ERROR	label	byte
		db	'Error',000h
DIAGNOSTIC_COUNT	label	byte
		db	000h,000h
STR_FMT_SPACE_STRING	label	byte
		db	' %s',000h
STR_FMT_SPACE_LONG	label	byte
		db	' %ld',000h
STR_COLON_SPACE	label	byte
		db	': ',000h
STR_DIAG_NEWLINE	label	byte
		db	00Ah,000h
C33_POINTER_QUALIFIERS	label	byte
		db	000h,000h,000h,000h
		dw	offset DGROUP:DATA_10B6,DGROUP
		dw	offset DGROUP:DATA_10BC,DGROUP
		dw	offset DGROUP:DATA_10C2,DGROUP
		dw	offset DGROUP:DATA_10C8,DGROUP
DATA_10B6	label	byte
		db	' _es ',000h
DATA_10BC	label	byte
		db	' _cs ',000h
DATA_10C2	label	byte
		db	' _ss ',000h
DATA_10C8	label	byte
		db	' _ds ',000h
STR_VOID	label	byte
		db	'void',000h
STR_DOT_DOT_DOT	label	byte
		db	'...',000h
STR_CONST	label	byte
		db	'const ',000h
STR_VOLATILE	label	byte
		db	'volatile ',000h
STR_ENUM	label	byte
		db	'enum ',000h
STR_ENUM_2	label	byte
		db	'enum',000h
STR_FAR	label	byte
		db	' far ',000h
STR_NEAR	label	byte
		db	' near ',000h
STR_COLON_COLON	label	byte
		db	'::',000h
STR_STAR_RPAREN	label	byte
		db	'*)',000h
STR_CONST_2	label	byte
		db	' const ',000h
STR_VOLATILE_2	label	byte
		db	' volatile ',000h
STR_STRUCT	label	byte
		db	'struct',000h
STR_UNION	label	byte
		db	'union',000h
STR_OPERATOR_3	label	byte
		db	'operator ',000h
STR_LPAREN_RPAREN	label	byte
		db	'()',000h
STR_CONST_3	label	byte
		db	' const',000h
STR_VOLATILE_3	label	byte
		db	' volatile',000h
STR_OPERATOR_4	label	byte
		db	'operator=',000h
STR_AN_INTEGRAL_TYPE	label	byte
		db	'an integral type',000h
STR_A_POINTER_TYPE	label	byte
		db	'a pointer type',000h
STR_A_SCALAR_TYPE	label	byte
		db	'a scalar type',000h
STR_AN_ARITHMETIC_TYPE	label	byte
		db	'an arithmetic type',000h
STR_A_SIMPLE_TYPE	label	byte
		db	'a simple type',000h
STR_C_3	label	byte
		db	'C++',000h
STR_C_4	label	byte
		db	'C',000h
STR_PASCAL_2	label	byte
		db	'Pascal',000h
STR_TYPE_CONVERSION	label	byte
		db	'type conversion',000h
BINARY_PRECEDENCE_BY_TOKEN	label	byte
		db	'~',004h,'x',006h,'x~~~(~~&&&&&&&&&&&',012h,012h,010h,010h,010h
		db	01Ah,01Eh,01Ch,014h,014h,'$*" ',018h,018h,016h,016h,016h,016h
		db	'~~',00Ah,00Ah,00Ah,006h,006h,'~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~'
		db	'~~~~~~~~~~',00Ah,00Eh,'~',00Eh,'~~',00Ah,'~~',00Ah,'~~~~~~~~~~~~~~~~~~~~~'
STACK_PRECEDENCE_BY_OP	label	byte
		db	07Fh,'|',001h,'z',001h,07Fh,07Fh,07Fh,'(',07Fh,07Fh,027h,027h
		db	027h,027h,027h,027h,027h,027h,027h,027h,027h,012h,012h,010h
		db	010h,010h,01Ah,01Eh,01Ch,014h,014h,'+*" ',018h,018h,016h,016h
		db	016h,016h,00Bh,00Bh,00Bh,00Bh,00Bh,006h,006h,07Fh,07Fh,07Fh
		db	07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh
		db	07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh
		db	07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh
		db	07Fh,005h,005h,00Bh,00Bh,00Bh,00Bh,001h,'z',00Bh,07Fh,00Bh,00Eh
		db	07Fh,00Eh,07Fh,07Fh,00Bh,07Fh,07Fh,00Ah,07Fh,07Fh,07Fh,07Fh
		db	07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh,07Fh
		db	'~~~~',07Fh
PREFIX_PRECEDENCE_BY_TOKEN	label	byte
		db	'~||||~~~|~~|||||||||||',00Ah,00Ah,00Ah,'||',00Ah,'||||||||||||||'
		db	00Ah,00Ah,00Ah,00Ah,00Ah,'||~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~'
		db	'~~||',00Ah,00Ah,00Ah,00Ah,'|||~~|~|~~',00Ah,'~~',00Ah,'~~~~~~~~~~~~~~~~~~~~~'
STR_SUBSCRIPTING	label	byte
		db	'Subscripting',000h
STR_FRIEND_3	label	byte
		db	'friend',000h
STR_VIRTUAL_3	label	byte
		db	'virtual',000h
TOKEN_OPERATOR_CODE	label	byte
		db	000h,'6',000h,':',000h,'G',000h,000h,'*',007h,000h,012h,013h
		db	014h,015h,016h,017h,01Ah,01Bh,01Ch,018h,019h,008h,009h,00Ah
		db	00Bh,00Ch,00Fh,010h,011h,00Dh,00Eh,'%&(',027h,01Dh,01Eh,' '
		db	01Fh,'"!0/D?@;=',001h,002h,003h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,'F',000h,000h
COMPARE_NEGATION_TABLE	label	byte
		db	000h,000h,'<',000h,'>',000h,000h,'C',000h,'EA',000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
STR_IF_2	label	byte
		db	'If',000h,000h
STR_A_STANDARD_CONVERSION	label	byte
		db	'a standard conversion',000h
COMPARE_NEGATE_TABLE	label	byte
		db	01Eh,000h,01Dh,000h,'"',000h,'!',000h,' ',000h,01Fh,000h
FOLD_ADD_SIGNED_FN	label	byte
		dd	FOLD_ADD_SIGNED
FOLD_ADD_UNSIGNED_FN	label	byte
		dd	FOLD_ADD_UNSIGNED
FOLD_SUB_SIGNED_FN	label	byte
		dd	FOLD_SUB_SIGNED
FOLD_SUB_UNSIGNED_FN	label	byte
		dd	FOLD_SUB_UNSIGNED
FOLD_MUL_SIGNED_FN	label	byte
		dd	FOLD_MUL_SIGNED
FOLD_MUL_UNSIGNED_FN	label	byte
		dd	FOLD_MUL_UNSIGNED
FOLD_DIV_SIGNED_FN	label	byte
		dd	FOLD_DIV_SIGNED
FOLD_DIV_UNSIGNED_FN	label	byte
		dd	FOLD_DIV_UNSIGNED
FOLD_MOD_SIGNED_FN	label	byte
		dd	FOLD_MOD_SIGNED
FOLD_MOD_UNSIGNED_FN	label	byte
		dd	FOLD_MOD_UNSIGNED
FOLD_AND_LONG_FN	label	byte
		dd	FOLD_AND_LONG
FOLD_OR_LONG_FN	label	byte
		dd	FOLD_OR_LONG
FOLD_XOR_LONG_FN	label	byte
		dd	FOLD_XOR_LONG
FOLD_SHIFT_SIGNED_FN	label	byte
		dd	FOLD_SHIFT_SIGNED
FOLD_SHIFT_UNSIGNED_FN	label	byte
		dd	FOLD_SHIFT_UNSIGNED
REAL_MUL_FN	label	byte
		dd	RTL_LDOUBLE_MUL
REAL_DIV_FN	label	byte
		dd	RTL_LDOUBLE_DIV
REAL_ADD_FN	label	byte
		dd	RTL_LDOUBLE_ADD
REAL_SUB_FN	label	byte
		dd	RTL_LDOUBLE_SUB
NO_REAL_FOLD_FN	label	byte
		dd	NO_REAL_FOLD
TYPE_RECORD_SIZE	label	byte
		db	'""',006h,008h,006h,008h,006h,008h,006h,008h,006h,008h,006h
		db	008h,006h,008h,006h,008h,006h,008h,006h,008h,006h,008h,006h
		db	008h,010h,010h,010h,010h,010h,010h,010h,010h,00Eh,010h,00Eh
		db	00Eh,010h,'"',010h,'"',010h,010h
MEMBER_RECORD_SIZE	label	byte
		db	00Ch,00Ch,008h,008h
SYMBOL_RECORD_SIZE	label	byte
		db	016h,016h,00Ch,00Ch,00Ch,00Ch,00Ch,00Ch,012h,012h,00Ah,00Ah
		db	00Ch,016h,00Eh,016h,00Ch,00Ch
SESSION_PHASE	label	byte
		db	000h,000h,'$*$*$*',00Ch,08Ch,009h,002h,'TURBOC',000h,000h
DATA_14AA	label	byte
		db	001h,000h
		dw	offset DGROUP:DATA_1B1C
		db	002h,000h
		dw	offset DGROUP:DATA_1B1D
		db	003h,000h
		dw	offset DGROUP:DATA_1B1F
		db	004h,000h
		dw	offset DGROUP:DATA_1B20
		db	005h,000h
		dw	offset DGROUP:DATA_1B22
		db	006h,000h
		dw	offset DGROUP:DATA_1B24
		db	007h,000h
		dw	offset DGROUP:DATA_1B26
		db	008h,000h
		dw	offset DGROUP:DATA_1B28
		db	009h,000h
		dw	offset DGROUP:DATA_1B2A
		db	00Bh,000h
		dw	offset DGROUP:DATA_1B2E
		db	00Ch,000h
		dw	offset DGROUP:DATA_1B30
		db	00Dh,000h
		dw	offset DGROUP:DATA_1B33
		db	00Eh,000h
		dw	offset DGROUP:DATA_1B36
		db	00Fh,000h
		dw	offset DGROUP:DATA_1B39
		db	010h,000h
		dw	offset DGROUP:DATA_1B3C
		db	011h,000h
		dw	offset DGROUP:DATA_1B3F
		db	012h,000h
		dw	offset DGROUP:DATA_1B42
		db	013h,000h
		dw	offset DGROUP:DATA_1B45
		db	014h,000h
		dw	offset DGROUP:DATA_1B48
		db	015h,000h
		dw	offset DGROUP:DATA_1B4C
		db	016h,000h
		dw	offset DGROUP:DATA_1B50
		db	017h,000h
		dw	offset DGROUP:DATA_1B52
		db	018h,000h
		dw	offset DGROUP:DATA_1B54
		db	019h,000h
		dw	offset DGROUP:DATA_1B56
		db	01Ah,000h
		dw	offset DGROUP:DATA_1B58
		db	01Bh,000h
		dw	offset DGROUP:DATA_1B5A
		db	01Ch,000h
		dw	offset DGROUP:DATA_1B5C
		db	01Dh,000h
		dw	offset DGROUP:DATA_1B5E
		db	01Eh,000h
		dw	offset DGROUP:DATA_1B60
		db	01Fh,000h
		dw	offset DGROUP:DATA_1B63
		db	' ',000h
		dw	offset DGROUP:DATA_1B66
		db	'!',000h
		dw	offset DGROUP:DATA_1B68
		db	'"',000h
		dw	offset DGROUP:DATA_1B6A
		db	'#',000h
		dw	offset DGROUP:DATA_1B6D
		db	'$',000h
		dw	offset DGROUP:DATA_1B70
		db	'%',000h
		dw	offset DGROUP:DATA_1B73
		db	'&',000h
		dw	offset DGROUP:DATA_1B61
		db	027h,000h
		dw	offset DGROUP:DATA_1B64
		db	'(',000h
		dw	offset DGROUP:DATA_1B49
		db	')',000h
		dw	offset DGROUP:DATA_1B4D
		db	'*',000h
		dw	offset DGROUP:DATA_1B76
		db	'+',000h
		dw	offset DGROUP:DATA_1B78
		db	'-',000h
		dw	offset DGROUP:DATA_1B7A
		db	'.',000h
		dw	offset DGROUP:DATA_1B7D
		db	'/',000h
		dw	offset DGROUP:DATA_1B2C
		db	'0',000h
		dw	offset DGROUP:DATA_1B80
		db	'd',000h
		dw	offset DGROUP:DATA_1B83
		db	'f',000h
		dw	offset DGROUP:DATA_1B86
		db	'g',000h
		dw	offset DGROUP:DATA_1B8A
DATA_156E	label	byte
		db	'h',000h
		dw	offset DGROUP:DATA_1B8D
		db	'i',000h
		dw	offset DGROUP:DATA_1B93
		db	'j',000h
		dw	offset DGROUP:DATA_1B9A
		db	'k',000h
		dw	offset DGROUP:DATA_1BA1
		db	'l',000h
		dw	offset DGROUP:DATA_1BA8
		db	'm',000h
		dw	offset DGROUP:DATA_1BAC
		db	'n',000h
		dw	offset DGROUP:DATA_1BB5
		db	'o',000h
		dw	offset DGROUP:DATA_1BBE
		db	'p',000h
		dw	offset DGROUP:DATA_1BC6
		db	'q',000h
		dw	offset DGROUP:DATA_1BD0
		db	'r',000h
		dw	offset DGROUP:DATA_1BD7
		db	's',000h
		dw	offset DGROUP:DATA_1BDC
DATA_159E	label	byte
		db	'Q',000h
		dw	offset DGROUP:DATA_1BE4
		db	'R',000h
		dw	offset DGROUP:DATA_1BE8
		db	'S',000h
		dw	offset DGROUP:DATA_1BEC
		db	'U',000h
		dw	offset DGROUP:DATA_1BF0
		db	'T',000h
		dw	offset DGROUP:DATA_1BF5
		db	'W',000h
		dw	offset DGROUP:DATA_1BF9
		db	'H',000h
		dw	offset DGROUP:DATA_1BFD
		db	'N',000h
		dw	offset DGROUP:DATA_1C03
		db	'P',000h
		dw	offset DGROUP:DATA_1C0B
		db	'V',000h
		dw	offset DGROUP:DATA_1C0F
		db	'F',000h
		dw	offset DGROUP:DATA_1C14
		db	'L',000h
		dw	offset DGROUP:DATA_1C1E
		db	'O',000h
		dw	offset DGROUP:DATA_1C26
		db	'G',000h
		dw	offset DGROUP:DATA_1C2B
		db	'M',000h
		dw	offset DGROUP:DATA_1C32
DATA_15DA	label	byte
		db	'J',000h
		dw	offset DGROUP:DATA_1C3C
		db	'>',000h
		dw	offset DGROUP:DATA_1C42
		db	'K',000h
		dw	offset DGROUP:DATA_1C49
DATA_15E6	label	byte
		db	'D',000h
		dw	offset DGROUP:DATA_1C52
		db	'E',000h
		dw	offset DGROUP:DATA_1C57
DATA_15EE	label	byte
		db	'9',000h
		dw	offset DGROUP:DATA_1C5C
		db	'`',000h
		dw	offset DGROUP:DATA_1C61
		db	'c',000h
		dw	offset DGROUP:DATA_1C67
		db	':',000h
		dw	offset DGROUP:DATA_1C6C
		db	'a',000h
		dw	offset DGROUP:DATA_1C71
		db	'b',000h
		dw	offset DGROUP:DATA_1C7A
		db	']',000h
		dw	offset DGROUP:DATA_1C82
		db	'A',000h
		dw	offset DGROUP:DATA_1C85
		db	'Z',000h
		dw	offset DGROUP:DATA_1C8C
		db	'6',000h
		dw	offset DGROUP:DATA_1C91
		db	'@',000h
		dw	offset DGROUP:DATA_1C98
		db	'[',000h
		dw	offset DGROUP:DATA_1C9E
		db	'X',000h
		dw	offset DGROUP:DATA_1CA2
		db	'Y',000h
		dw	offset DGROUP:DATA_1CA7
		db	'<',000h
		dw	offset DGROUP:DATA_1CAA
		db	'?',000h
		dw	offset DGROUP:DATA_1CAE
		db	'8',000h
		dw	offset DGROUP:DATA_1CB3
		db	'_',000h
		dw	offset DGROUP:DATA_1CBC
		db	';',000h
		dw	offset DGROUP:DATA_1CC3
		db	',',000h
		dw	offset DGROUP:DATA_1CC9
		db	'5',000h
		dw	offset DGROUP:DATA_1CD0
		db	'B',000h
		dw	offset DGROUP:DATA_1CD7
		db	'^',000h
		dw	offset DGROUP:DATA_1CDE
		db	'7',000h
		dw	offset DGROUP:DATA_1CE5
		db	'C',000h
		dw	offset DGROUP:DATA_1CED
		db	'=',000h
		dw	offset DGROUP:DATA_1CF3
		db	'\',000h
		dw	offset DGROUP:DATA_1CFC
C31_KEYWORD_GROUPS	label	byte
		dw	offset DGROUP:DATA_159E,DGROUP
		db	00Fh,000h
		dw	offset DGROUP:DATA_15DA,DGROUP
		db	003h,000h
		dw	offset DGROUP:DATA_15E6,DGROUP
		db	002h,000h
		dw	offset DGROUP:DATA_15EE,DGROUP
		db	01Bh,000h
		dw	offset DGROUP:DATA_14AA,DGROUP
		db	'1',000h
		dw	offset DGROUP:DATA_156E,DGROUP
		db	00Ch,000h
OPTION_BLOCK	label	byte
		db	000h
OPTION_MEMORY_MODEL	label	byte
		db	001h
OPTION_TARGET_CPU	label	byte
		db	000h
NEAR_HELPER_CALLS	label	byte
		db	000h
BCC_PACK_FLAG	label	byte
		db	000h
OPTION_FLOAT_MODE	label	byte
		db	001h
OPTION_FAST_FLOAT	label	byte
		db	001h
LANGUAGE_MODE	label	byte
		db	000h
UNSIGNED_CHAR	label	byte
		db	000h
COMMENT_NESTED	label	byte
		db	000h,001h
OPTION_ERROR_LIMIT	label	byte
		db	019h
OPTION_WARNING_LIMIT	label	byte
		db	'd'
NAME_LIMIT	label	byte
		db	' '
C51_SKIP_LINK	label	byte
		db	000h
DATA_168D	label	byte
		db	000h
OPTION_NO_AUTODEPEND	label	byte
		db	000h
OPTION_STACK_CHECK	label	byte
		db	000h
OPTION_SOURCE_DEBUG	label	byte
		db	000h
OPTION_LINE_NUMBERS	label	byte
		db	000h
OPTION_OPTIMIZE_SPEED	label	byte
		db	000h
OPTIMIZE_ENABLED	label	byte
		db	000h
OPTION_SUPPRESS_RELOADS	label	byte
		db	000h
OPTION_CALLING_CONVENTION	label	byte
		db	000h
OPTION_STANDARD_FRAME	label	byte
		db	001h
OPTION_REGISTER_VARS	label	byte
		db	001h
OPTION_MERGE_STRINGS	label	byte
		db	000h
OPTION_OVERLAY_CODE	label	byte
		db	000h
C52_OS2_OPTION	label	byte
		db	000h
C52_MULTITHREAD_OPTION	label	byte
		db	000h
C52_DLL_OPTION	label	byte
		db	000h
C52_EMU_DLL_OPTION	label	byte
		db	000h
C52_DEF_FILE_OPTION	label	byte
		db	000h,000h,000h,000h
HUGE_PTR_AHSHIFT_MODE	label	byte
		db	000h
OPTION_DS_NOT_SS	label	byte
		db	000h
COMPILER_MODE	label	byte
		db	000h
OPTION_COMPILE_VIA_ASM	label	byte
		db	000h
OPTION_UNDERSCORES	label	byte
		db	001h,000h,000h,000h
C52_CODE_NAME_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_CODE_GROUP_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_CODE_CLASS_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_DATA_NAME_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_DATA_GROUP_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_DATA_CLASS_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_BSS_NAME_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_BSS_GROUP_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_BSS_CLASS_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_FAR_NAME_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_FAR_GROUP_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
C52_FAR_CLASS_OPTION	label	byte
		dw	offset DGROUP:DATA_1B54,DGROUP
OPTION_OUTPUT_DIR	label	byte
		dw	offset DGROUP:STR_EMPTY_MACRO_VALUE,DGROUP
OPTION_OBJECT_NAME	label	byte
		db	000h,000h,000h,000h
		dw	offset DGROUP:STR_EMPTY_MACRO_VALUE,DGROUP
INCLUDE_OPTION_TEXT_PTR	label	byte
		dw	offset DGROUP:STR_EMPTY_MACRO_VALUE,DGROUP
		db	000h,000h,000h,000h
LINK_OUTPUT_NAME	label	byte
		db	000h,000h,000h,000h
OPTION_FLAGS	label	byte
		db	000h
VTABLE_MODE	label	byte
		db	003h
OPTION_ENUMS_AS_INT	label	byte
		db	001h,000h
EMS_PAGE_LIMIT	label	byte
		db	000h,000h
EXT_MEMORY_BASE	label	byte
		db	0FFh,0FFh,0FFh,0FFh
EXT_MEMORY_BANK_SIZE	label	byte
		db	000h,000h,000h,000h
OPTION_LINK_OVERLAY	label	byte
		db	000h
OPTION_EXPAND_INLINES	label	byte
		db	001h
C31_MEMORY_OPTION	label	byte
		db	001h,000h
COMMAND_OPTION_TABLE	label	byte
		db	'A',002h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_18CC
		db	000h,000h,'f',002h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_190C
		db	000h,000h,'m',001h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_1984
		db	000h,000h,'r',002h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_19EC
		db	000h,000h,'z',002h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_1A1C
		db	000h,000h,'1',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_TARGET_CPU
		db	000h,000h,'2',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_TARGET_CPU
		db	002h,000h,'C',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:COMMENT_NESTED
		db	000h,000h,'G',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_OPTIMIZE_SPEED
		db	000h,000h,'K',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:UNSIGNED_CHAR
		db	000h,000h,'N',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_STACK_CHECK
		db	000h,000h,'O',002h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_194C
		db	000h,000h,'Z',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_SUPPRESS_RELOADS
		db	000h,000h,'a',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:BCC_PACK_FLAG
		db	000h,000h,'b',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_ENUMS_AS_INT
		db	000h,000h,'d',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_MERGE_STRINGS
		db	000h,000h,'k',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_STANDARD_FRAME
		db	000h,000h,'p',002h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_1884
		db	000h,000h,'u',001h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_UNDERSCORES
		db	000h,000h,'v',002h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_1AAC
		db	000h,000h,'y',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_LINE_NUMBERS
		db	000h,000h,'n',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:OPTION_OUTPUT_DIR
		db	000h,000h,'o',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:OPTION_OBJECT_NAME
		db	000h,000h,'g',002h
		dw	005E2h	; @code SET_BYTE_NUMBER_OPTION
		dw	offset DGROUP:OPTION_WARNING_LIMIT
		db	0FFh,000h,'i',001h
		dw	005E2h	; @code SET_BYTE_NUMBER_OPTION
		dw	offset DGROUP:NAME_LIMIT
		db	' ',000h,'j',002h
		dw	005E2h	; @code SET_BYTE_NUMBER_OPTION
		dw	offset DGROUP:OPTION_ERROR_LIMIT
		db	0FFh,000h,'w',002h
		dw	00444h	; @code HANDLE_WARNING_OPTION
		db	000h,000h,000h,000h,'Y',001h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_189C
		db	000h,000h,'B',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_COMPILE_VIA_ASM
		db	000h,000h,'S',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:COMPILER_MODE
		db	000h,000h,'y',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:DATA_22B1
		db	000h,000h,'E',000h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:TASM_PROGRAM_NAME
		db	000h,000h,'M',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:DATA_168D
		db	001h,000h,'M',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:DATA_22B2
		db	000h,000h,'M',000h
		dw	00408h	; @code HANDLE_NEGATED_FLAG_OPTION
		dw	offset DGROUP:DATA_22BD
		db	000h,000h,'c',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:C51_SKIP_LINK
		db	000h,000h,'e',000h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:LINK_OUTPUT_NAME
		db	000h,000h,'D',000h
		dw	007DAh	; @code DEFINE_MACROS_OPTION
		db	000h,000h,000h,000h,'I',000h
		dw	008AEh	; @code BCC_SET_OPTION_INCLUDE
		db	000h,000h,000h,000h,'L',000h
		dw	008D2h	; @code BCC_SET_OPTION_LIBRARY_PATH
		db	000h,000h,000h,000h,'U',000h
		dw	00897h	; @code UNDEFINE_MACRO_OPTION
		db	000h,000h,000h,000h,'l',000h
		dw	006D2h	; @code BCC_SET_OPTION_LIBRARY
		db	000h,000h,000h,000h,'T',000h
		dw	00630h	; @code ADD_NAME_LIST_OPTION
		db	000h,000h,000h,000h,'P',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_FLAGS
		db	000h,000h,'X',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_NO_AUTODEPEND
		db	000h,000h,'V',000h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_1A84
		db	000h,000h,'Q',000h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_1AFC
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_1884	label	byte
		db	000h,002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_CALLING_CONVENTION
		db	001h,000h,'-',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_CALLING_CONVENTION
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_189C	label	byte
		db	000h,001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_OVERLAY_CODE
		db	001h,000h,'-',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_OVERLAY_CODE
		db	000h,000h,'f',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_OVERLAY_CODE
		db	001h,000h,'n',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_OVERLAY_CODE
		db	002h,000h,'o',001h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_LINK_OVERLAY
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_18CC	label	byte
		db	000h,002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:LANGUAGE_MODE
		db	001h,000h,'+',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:LANGUAGE_MODE
		db	001h,000h,'K',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:LANGUAGE_MODE
		db	003h,000h,'T',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:LANGUAGE_MODE
		db	000h,000h,'U',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:LANGUAGE_MODE
		db	002h,000h,'-',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:LANGUAGE_MODE
		db	000h,000h,'.',002h
		dw	0052Bh	; @code RESTORE_OPTION_DEFAULT
		dw	offset DGROUP:LANGUAGE_MODE
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_190C	label	byte
		db	000h,001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_FLOAT_MODE
		db	001h,000h,'+',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_FLOAT_MODE
		db	001h,000h,'2',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_FLOAT_MODE
		db	003h,000h,'8',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_FLOAT_MODE
		db	002h,000h,'-',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_FLOAT_MODE
		db	000h,000h,'.',001h
		dw	0052Bh	; @code RESTORE_OPTION_DEFAULT
		dw	offset DGROUP:OPTION_FLOAT_MODE
		db	000h,000h,'f',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_FAST_FLOAT
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_194C	label	byte
		db	000h,002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTIMIZE_ENABLED
		db	001h,000h,'0',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTIMIZE_ENABLED
		db	000h,000h,'1',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTIMIZE_ENABLED
		db	001h,000h,'2',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTIMIZE_ENABLED
		db	002h,000h,'-',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTIMIZE_ENABLED
		db	000h,000h,'.',002h
		dw	0052Bh	; @code RESTORE_OPTION_DEFAULT
		dw	offset DGROUP:OPTIMIZE_ENABLED
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_1984	label	byte
		db	'c',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_MEMORY_MODEL
		db	003h,000h,'h',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_MEMORY_MODEL
		db	005h,000h,'l',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_MEMORY_MODEL
		db	004h,000h,'m',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_MEMORY_MODEL
		db	002h,000h,'s',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_MEMORY_MODEL
		db	001h,000h,'t',001h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_MEMORY_MODEL
		db	000h,000h,'m',001h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_19D4
		db	000h,000h,'s',001h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_19D4
		db	000h,000h,'t',001h
		dw	0055Ah	; @code HANDLE_SUBTABLE_OPTION
		dw	offset DGROUP:DATA_19D4
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_19D4	label	byte
		db	000h,001h
		dw	0058Bh	; @code IGNORE_OPTION
		db	000h,000h,000h,000h,'!',001h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_DS_NOT_SS
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_19EC	label	byte
		db	'd',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_REGISTER_VARS
		db	002h,000h,'-',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_REGISTER_VARS
		db	000h,000h,'+',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_REGISTER_VARS
		db	001h,000h,000h,002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_REGISTER_VARS
		db	001h,000h,'.',002h
		dw	0052Bh	; @code RESTORE_OPTION_DEFAULT
		dw	offset DGROUP:OPTION_REGISTER_VARS
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_1A1C	label	byte
		db	'D',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_BSS_NAME_OPTION
		db	000h,000h,'G',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_BSS_GROUP_OPTION
		db	000h,000h,'B',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_BSS_CLASS_OPTION
		db	000h,000h,'C',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_CODE_NAME_OPTION
		db	000h,000h,'P',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_CODE_GROUP_OPTION
		db	000h,000h,'A',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_CODE_CLASS_OPTION
		db	000h,000h,'R',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_DATA_NAME_OPTION
		db	000h,000h,'S',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_DATA_GROUP_OPTION
		db	000h,000h,'T',001h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_DATA_CLASS_OPTION
		db	000h,000h,'E',002h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_FAR_NAME_OPTION
		db	000h,000h,'H',002h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_FAR_GROUP_OPTION
		db	000h,000h,'F',002h
		dw	00597h	; @code SET_STRING_OPTION
		dw	offset DGROUP:C52_FAR_CLASS_OPTION
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_1A84	label	byte
		db	000h,000h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:VTABLE_MODE
		db	003h,000h,'0',000h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:VTABLE_MODE
		db	001h,000h,'1',000h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:VTABLE_MODE
		db	002h,000h,'s',000h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:VTABLE_MODE
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_1AAC	label	byte
		db	000h,002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_SOURCE_DEBUG
		db	001h,000h,'-',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_SOURCE_DEBUG
		db	000h,000h,'.',002h
		dw	0052Bh	; @code RESTORE_OPTION_DEFAULT
		dw	offset DGROUP:OPTION_SOURCE_DEBUG
		db	000h,000h,000h,002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_EXPAND_INLINES
		db	000h,000h,'-',002h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:OPTION_EXPAND_INLINES
		db	001h,000h,'.',002h
		dw	0052Bh	; @code RESTORE_OPTION_DEFAULT
		dw	offset DGROUP:OPTION_EXPAND_INLINES
		db	000h,000h,'i',002h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:OPTION_EXPAND_INLINES
		db	000h,000h,'-',000h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:DATA_22BB
		db	000h,000h,000h,000h
		dw	00572h	; @code SET_OPTION_VALUE
		dw	offset DGROUP:DATA_22BB
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_1AFC	label	byte
		db	'e',000h
		dw	00DC2h	; @code HANDLE_EMS_OPTION
		db	000h,000h,000h,000h,'x',000h
		dw	00DF4h	; @code HANDLE_EXT_MEMORY_OPTION
		db	000h,000h,000h,000h,'s',000h
		dw	00395h	; @code HANDLE_FLAG_OPTION
		dw	offset DGROUP:C31_MEMORY_OPTION
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_1B1C	label	byte
		db	'('
DATA_1B1D	label	byte
		db	')'
STR_EMPTY_MACRO_VALUE	label	byte
		db	000h
DATA_1B1F	label	byte
		db	'['
DATA_1B20	label	byte
		db	']',000h
DATA_1B22	label	byte
		db	'{',000h
DATA_1B24	label	byte
		db	'}',000h
DATA_1B26	label	byte
		db	';',000h
DATA_1B28	label	byte
		db	',',000h
DATA_1B2A	label	byte
		db	'..'
DATA_1B2C	label	byte
		db	'.',000h
DATA_1B2E	label	byte
		db	'=',000h
DATA_1B30	label	byte
		db	'+=',000h
DATA_1B33	label	byte
		db	'-=',000h
DATA_1B36	label	byte
		db	'*=',000h
DATA_1B39	label	byte
		db	'/=',000h
DATA_1B3C	label	byte
		db	'%=',000h
DATA_1B3F	label	byte
		db	'&=',000h
DATA_1B42	label	byte
		db	'|=',000h
DATA_1B45	label	byte
		db	'^=',000h
DATA_1B48	label	byte
		db	'<'
DATA_1B49	label	byte
		db	'<=',000h
DATA_1B4C	label	byte
		db	'>'
DATA_1B4D	label	byte
		db	'>=',000h
DATA_1B50	label	byte
		db	'+',000h
DATA_1B52	label	byte
		db	'-',000h
DATA_1B54	label	byte
		db	'*',000h
DATA_1B56	label	byte
		db	'/',000h
DATA_1B58	label	byte
		db	'%',000h
DATA_1B5A	label	byte
		db	'&',000h
DATA_1B5C	label	byte
		db	'|',000h
DATA_1B5E	label	byte
		db	'^',000h
DATA_1B60	label	byte
		db	'<'
DATA_1B61	label	byte
		db	'<',000h
DATA_1B63	label	byte
		db	'>'
DATA_1B64	label	byte
		db	'>',000h
DATA_1B66	label	byte
		db	'?',000h
DATA_1B68	label	byte
		db	':',000h
DATA_1B6A	label	byte
		db	'||',000h
DATA_1B6D	label	byte
		db	'&&',000h
DATA_1B70	label	byte
		db	'==',000h
DATA_1B73	label	byte
		db	'!=',000h
DATA_1B76	label	byte
		db	'!',000h
DATA_1B78	label	byte
		db	'~',000h
DATA_1B7A	label	byte
		db	'++',000h
DATA_1B7D	label	byte
		db	'--',000h
DATA_1B80	label	byte
		db	'->',000h
DATA_1B83	label	byte
		db	'.*',000h
DATA_1B86	label	byte
		db	'->*',000h
DATA_1B8A	label	byte
		db	'::',000h
DATA_1B8D	label	byte
		db	'class',000h
DATA_1B93	label	byte
		db	'delete',000h
DATA_1B9A	label	byte
		db	'friend',000h
DATA_1BA1	label	byte
		db	'inline',000h
DATA_1BA8	label	byte
		db	'new',000h
DATA_1BAC	label	byte
		db	'operator',000h
DATA_1BB5	label	byte
		db	'overload',000h
DATA_1BBE	label	byte
		db	'private',000h
DATA_1BC6	label	byte
		db	'protected',000h
DATA_1BD0	label	byte
		db	'public',000h
DATA_1BD7	label	byte
		db	'this',000h
DATA_1BDC	label	byte
		db	'virtual',000h
DATA_1BE4	label	byte
		db	'_cs',000h
DATA_1BE8	label	byte
		db	'_ds',000h
DATA_1BEC	label	byte
		db	'_es',000h
DATA_1BF0	label	byte
		db	'_se'
STR_INCLUDE_GIVEN_MARK	label	byte
		db	'g',000h
DATA_1BF5	label	byte
		db	'_ss',000h
DATA_1BF9	label	byte
		db	'asm',000h
DATA_1BFD	label	byte
		db	'cdecl',000h
DATA_1C03	label	byte
		db	'_export',000h
DATA_1C0B	label	byte
		db	'far',000h
DATA_1C0F	label	byte
		db	'huge',000h
DATA_1C14	label	byte
		db	'interrupt',000h
DATA_1C1E	label	byte
		db	'_loadds',000h
DATA_1C26	label	byte
		db	'near',000h
DATA_1C2B	label	byte
		db	'pascal',000h
DATA_1C32	label	byte
		db	'_saveregs',000h
DATA_1C3C	label	byte
		db	'const',000h
DATA_1C42	label	byte
		db	'signed',000h
DATA_1C49	label	byte
		db	'volatile',000h
DATA_1C52	label	byte
		db	'enum',000h
DATA_1C57	label	byte
		db	'void',000h
DATA_1C5C	label	byte
		db	'auto',000h
DATA_1C61	label	byte
		db	'break',000h
DATA_1C67	label	byte
		db	'case',000h
DATA_1C6C	label	byte
		db	'char',000h
DATA_1C71	label	byte
		db	'continue',000h
DATA_1C7A	label	byte
		db	'default',000h
DATA_1C82	label	byte
		db	'do',000h
DATA_1C85	label	byte
		db	'double',000h
DATA_1C8C	label	byte
		db	'else',000h
DATA_1C91	label	byte
		db	'extern',000h
DATA_1C98	label	byte
		db	'float',000h
DATA_1C9E	label	byte
		db	'for',000h
DATA_1CA2	label	byte
		db	'goto',000h
DATA_1CA7	label	byte
		db	'if',000h
DATA_1CAA	label	byte
		db	'int',000h
DATA_1CAE	label	byte
		db	'long',000h
DATA_1CB3	label	byte
		db	'register',000h
DATA_1CBC	label	byte
		db	'return',000h
DATA_1CC3	label	byte
		db	'short',000h
DATA_1CC9	label	byte
		db	'sizeof',000h
DATA_1CD0	label	byte
		db	'static',000h
DATA_1CD7	label	byte
		db	'struct',000h
DATA_1CDE	label	byte
		db	'switch',000h
DATA_1CE5	label	byte
		db	'typedef',000h
DATA_1CED	label	byte
		db	'union',000h
DATA_1CF3	label	byte
		db	'unsigned',000h
DATA_1CFC	label	byte
		db	'while',000h
STR_CPP	label	byte
		db	'.cpp',000h
STR_BACKSLASH	label	byte
		db	'\',000h,000h
DISCARD_CHAR_EMIT_FN	label	byte
		dd	SCAN_EMPTY
DIRECTIVE_TABLE	label	byte
		dw	offset DGROUP:STR_PRAGMA
		db	00Bh,000h
		dw	005F5h	; @code PARSE_PRAGMA
		dw	offset DGROUP:DATA_1D85
		db	00Ch,000h
		dw	0065Ah	; @code PARSE_ERROR_DIRECTIVE
		dw	offset DGROUP:DATA_1D8B
		db	001h,000h
		dw	00739h	; @code DIRECTIVE_INCLUDE
		dw	offset DGROUP:STR_DEFINE
		db	002h,000h
		dw	00919h	; @code BCC_PARSE_MACRO
		dw	offset DGROUP:DATA_1D9A
		db	003h,000h
		dw	00B6Dh	; @code PARSE_UNDEF
		dw	offset DGROUP:DATA_1DA0
		db	007h,000h
		dw	00BFAh	; @code PARSE_CONDITIONAL
		dw	offset DGROUP:DATA_1DA3
		db	004h,000h
		dw	00CBEh	; @code PARSE_IFDEF_DIRECTIVE
		dw	offset DGROUP:DATA_1DA9
		db	005h,000h
		dw	00CD1h	; @code PARSE_IFNDEF_DIRECTIVE
		dw	offset DGROUP:DATA_1DB0
		db	008h,000h
		dw	00CE3h	; @code PARSE_ELSE
		dw	offset DGROUP:DATA_1DB5
		db	00Ah,000h
		dw	00D32h	; @code PARSE_ELIF
		dw	offset DGROUP:DATA_1DBA
		db	006h,000h
		dw	00D90h	; @code PARSE_ENDIF
		dw	offset DGROUP:STR_LINE
		db	009h,000h
		dw	00DC3h	; @code BCC_PARSE_LINE
PRAGMA_TABLE	label	byte
		dw	00132h	; @code PRAGMA_WARN
		dw	offset DGROUP:DATA_1DF2
		dw	001EEh	; @code CHECK_NAME_CONTEXT
		dw	offset DGROUP:DATA_1DF7
		dw	00328h	; @code PRAGMA_SAVEREGS
		dw	offset DGROUP:DATA_1DFE
		dw	00339h	; @code PRAGMA_OPTION
		dw	offset DGROUP:DATA_1E07
		dw	00303h	; @code PRAGMA_STARTUP
		dw	offset DGROUP:DATA_1E0E
		dw	00315h	; @code PRAGMA_EXIT
		dw	offset DGROUP:DATA_1E16
		dw	003F0h	; @code PRAGMA_ARGSUSED
		dw	offset DGROUP:DATA_1E1B
		dw	00401h	; @code PRAGMA_NORETVAL
		dw	offset DGROUP:DATA_1E24
		dw	0045Dh	; @code PRAGMA_CODESEG
		dw	offset DGROUP:DATA_1E2D
		db	000h,000h,000h,000h
STR_PRAGMA	label	byte
		db	'pragma',000h
DATA_1D85	label	byte
		db	'error',000h
DATA_1D8B	label	byte
		db	'include',000h
STR_DEFINE	label	byte
		db	'define',000h
DATA_1D9A	label	byte
		db	'undef',000h
DATA_1DA0	label	byte
		db	'if',000h
DATA_1DA3	label	byte
		db	'ifdef',000h
DATA_1DA9	label	byte
		db	'ifndef',000h
DATA_1DB0	label	byte
		db	'else',000h
DATA_1DB5	label	byte
		db	'elif',000h
DATA_1DBA	label	byte
		db	'endif',000h
STR_LINE	label	byte
		db	'line',000h
STR_MISSING_FUNCTION	label	byte
		db	'missing function identifier',000h
STR_PRAGMA_DIRECTIVE	label	byte
		db	'pragma directive',000h
DATA_1DF2	label	byte
		db	'warn',000h
DATA_1DF7	label	byte
		db	'inline',000h
DATA_1DFE	label	byte
		db	'saveregs',000h
DATA_1E07	label	byte
		db	'option',000h
DATA_1E0E	label	byte
		db	'startup',000h
DATA_1E16	label	byte
		db	'exit',000h
DATA_1E1B	label	byte
		db	'argsused',000h
DATA_1E24	label	byte
		db	'noretval',000h
DATA_1E2D	label	byte
		db	'codeseg',000h,000h
LITERAL_CHAR_EMIT_PTR	label	byte
		dd	SCAN_EMIT_FAR
MONTH_ABBREVIATIONS	label	byte
		db	'JanFebMarAprMayJunJulAugSepOctNovDec'
TOKEN_START_FLAGS	label	byte
		db	001h,001h,001h,001h,001h,001h,001h,001h,003h,001h,001h,002h
		db	002h,002h,002h,002h,002h,002h,002h,002h,002h,002h,002h,002h
		db	002h,002h,002h,002h,002h,002h,002h,002h,002h,003h,002h,002h
		db	002h,002h,002h,002h,002h,002h,002h,002h,002h,002h,002h,002h
		db	002h,004h,004h,004h,004h,010h,010h,010h,010h,010h,'            @@@@'
		db	0A0h,0A0h,080h,080h,080h,0C0h,0C0h,080h,080h,080h,080h,080h
		db	0C0h,008h,008h,008h,008h,008h,008h,008h,008h,008h,008h,008h
		db	008h,008h,002h,004h,002h,003h,' ',002h,010h,010h,002h,' ',010h
		db	010h,010h,010h,004h,010h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
SINGLE_CHAR_TOKEN_TABLE	label	byte
		db	'*',01Ah,01Bh,018h,016h,019h,01Dh,01Ch,00Bh
OP_ASSIGN_TOKEN_TABLE	label	byte
		db	'%',010h,011h,00Eh,00Ch,00Fh,013h,012h,'$'
DOUBLED_CHAR_TOKEN_TABLE	label	byte
		db	000h,000h,'#',000h,'-',000h,000h,'"'
CHAR_CLASS	label	byte
		db	'$',0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0F7h,0ECh,0F7h
		db	0F7h,0ECh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0E7h,0EEh,0EEh,0EEh,0EEh,0EEh,0F7h,000h,0F4h,0EEh
		db	0EEh,0FFh,0FEh,0F2h,001h,002h,0FDh,0FCh,008h,0F1h,0F0h,0FBh
		db	0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0DEh,007h
		db	0EFh,0F8h,0EDh,' ',0EEh,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,003h,0EAh,004h,0FAh,0F6h,0EEh
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,005h,0F9h,006h,'+',0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh
		db	0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0EEh,0F7h,0EEh,0EEh
		db	0EEh
LEX_READ_MODE0_CLASSES	label	byte
		db	0EEh,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0DFh,0ECh
		db	0DFh,0DFh,0ECh,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E7h,0E6h,0E6h,0E6h,0E6h,0E6h,0DFh,0E6h,0E1h
		db	0E3h,0E6h,0E6h,0E6h,0E1h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E2h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0E6h,0E4h,0E6h,0E6h
		db	0F6h,0E6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h
LEX_READ_MODE1_CLASSES	label	byte
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0ECh
		db	0E6h,0E6h,0ECh,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,008h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E5h
		db	0E6h,0E6h,0E6h,0E6h,0E5h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E2h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0F5h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0E6h,0E6h,0E6h,0E6h
		db	0F6h,0E6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h,0F6h
		db	0F6h,0F6h,0F6h,0F6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h,0E6h
		db	0F7h,0E6h,0E6h,0E6h,0E6h
PREDEFINED_1	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,080h,0FFh,07Fh
PRED_NAME_1	label	byte
		db	'STDC__',000h
PRED_NAME_2	label	byte
		db	'cplusplus',000h
PRED_NAME_3	label	byte
		db	'FILE__',000h
PRED_NAME_4	label	byte
		db	'LINE__',000h
PRED_NAME_5	label	byte
		db	'DATE__',000h
PRED_NAME_6	label	byte
		db	'TIME__',000h
STR_DEFINED	label	byte
		db	'defined',000h,000h
EOF_BUFFER_TEXT	label	byte
		db	00Ah,01Ah
STR_NEWLINE_INPUT	label	byte
		db	00Ah,000h
STR_DOUBLE_QUOTE	label	byte
		db	'"',000h
STR_BLANK_COMMENT_LINE	label	byte
		db	'   ;',009h
STR_CRLF_ECHO	label	byte
		db	00Dh,00Ah,000h
STR_COMMENT_INDENT	label	byte
		db	'   ;',009h,000h
ARGUMENT_LIST	label	byte
		db	000h,000h,000h,000h
ARGUMENT_LIST_TAIL	label	byte
		db	000h,000h,000h,000h
C51_DOS_LIBRARIES	label	byte
		dw	offset DGROUP:DATA_22DA
		dw	offset DGROUP:DATA_22E2
		dw	offset DGROUP:DATA_22E9
		dw	offset DGROUP:DATA_22F3
		dw	offset DGROUP:DATA_22E2
		dw	offset DGROUP:DATA_22E9
		dw	offset DGROUP:DATA_22FB
		dw	offset DGROUP:DATA_2303
		dw	offset DGROUP:DATA_230A
		dw	offset DGROUP:DATA_2314
		dw	offset DGROUP:DATA_231C
		dw	offset DGROUP:DATA_2323
		dw	offset DGROUP:DATA_232D
		dw	offset DGROUP:DATA_2335
		dw	offset DGROUP:DATA_233C
		dw	offset DGROUP:DATA_2346
		dw	offset DGROUP:DATA_234E
		dw	offset DGROUP:DATA_2355
C51_OS2_LIBRARIES	label	byte
		dw	offset DGROUP:DATA_235F
		dw	offset DGROUP:DATA_2369
		dw	offset DGROUP:DATA_2372
		dw	offset DGROUP:DATA_237D
		dw	offset DGROUP:DATA_2369
		dw	offset DGROUP:DATA_2372
		dw	offset DGROUP:DATA_2387
		dw	offset DGROUP:DATA_2391
		dw	offset DGROUP:DATA_239A
		dw	offset DGROUP:DATA_23A5
		dw	offset DGROUP:DATA_23AF
		dw	offset DGROUP:DATA_23B8
		dw	offset DGROUP:DATA_23C3
		dw	offset DGROUP:DATA_23CD
		dw	offset DGROUP:DATA_23D6
		dw	offset DGROUP:DATA_23E1
		dw	offset DGROUP:DATA_23EB
		dw	offset DGROUP:DATA_23F4
TASM_PROGRAM_NAME	label	byte
		dw	offset DGROUP:DATA_23FF,DGROUP
C53_OPTION_PATH	label	byte
		dw	offset DGROUP:DATA_2408,DGROUP
LINKER_SWITCH_FLAGS	label	byte
		db	000h,000h,001h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_22B1	label	byte
		db	000h
DATA_22B2	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h
DATA_22BB	label	byte
		db	000h,000h
DATA_22BD	label	byte
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,'``````TC1.01',000h,000h
LINK_LIBRARY_ARG_SEEN	label	byte
		db	000h,000h
DATA_22DA	label	byte
		db	'c0t'
STR_OBJ_2	label	byte
		db	'.obj',000h
DATA_22E2	label	byte
		db	'cs'
SPECIAL_NAME	label	byte
		db	'.lib',000h
DATA_22E9	label	byte
		db	'maths.lib',000h
DATA_22F3	label	byte
		db	'c0s.obj',000h
DATA_22FB	label	byte
		db	'c0m.obj',000h
DATA_2303	label	byte
		db	'cm.lib',000h
DATA_230A	label	byte
		db	'mathm.lib',000h
DATA_2314	label	byte
		db	'c0c.obj',000h
DATA_231C	label	byte
		db	'cc.lib',000h
DATA_2323	label	byte
		db	'mathc.lib',000h
DATA_232D	label	byte
		db	'c0l.obj',000h
DATA_2335	label	byte
		db	'cl.lib',000h
DATA_233C	label	byte
		db	'mathl.lib',000h
DATA_2346	label	byte
		db	'c0h.obj',000h
DATA_234E	label	byte
		db	'ch.lib',000h
DATA_2355	label	byte
		db	'mathh.lib',000h
DATA_235F	label	byte
		db	'c0t2s.obj',000h
DATA_2369	label	byte
		db	'cs2s.lib',000h
DATA_2372	label	byte
		db	'maths2.lib',000h
DATA_237D	label	byte
		db	'c0s2s.obj',000h
DATA_2387	label	byte
		db	'c0m2s.obj',000h
DATA_2391	label	byte
		db	'cm2s.lib',000h
DATA_239A	label	byte
		db	'mathm2.lib',000h
DATA_23A5	label	byte
		db	'c0c2s.obj',000h
DATA_23AF	label	byte
		db	'cc2s.lib',000h
DATA_23B8	label	byte
		db	'mathc2.lib',000h
DATA_23C3	label	byte
		db	'c0l2s.obj',000h
DATA_23CD	label	byte
		db	'cl2s.lib',000h
DATA_23D6	label	byte
		db	'mathl2.lib',000h
DATA_23E1	label	byte
		db	'c0h2s.obj',000h
DATA_23EB	label	byte
		db	'ch2s.lib',000h
DATA_23F4	label	byte
		db	'mathh2.lib',000h
DATA_23FF	label	byte
		db	'tasm.exe',000h
DATA_2408	label	byte
		db	'turboc.cfg',000h
STR_COLON_CRLF	label	byte
		db	':',00Dh,00Ah,000h
STR_ASM_EXT	label	byte
		db	'.asm',000h
STR_CPP_EXT	label	byte
		db	'.cpp',000h
STR_C_EXT	label	byte
		db	'.c',000h
STR_O	label	byte
		db	'/o',000h
STR_D_TINY	label	byte
		db	'/D__TINY__ ',000h
STR_D_SMALL	label	byte
		db	'/D__SMALL__ ',000h
STR_D_MEDIUM	label	byte
		db	'/D__MEDIUM__ ',000h
STR_D_COMPACT	label	byte
		db	'/D__COMPACT__ ',000h
STR_D_LARGE	label	byte
		db	'/D__LARGE__ ',000h
STR_D_HUGE	label	byte
		db	'/D__HUGE__ ',000h
STR_D_PASCAL	label	byte
		db	'/D__PASCAL__ ',000h
STR_D_FASTCALL	label	byte
		db	'/D__FASTCALL__ ',000h
STR_D_CDECL	label	byte
		db	'/D__CDECL__ ',000h
STR_E	label	byte
		db	'/e',000h
STR_R	label	byte
		db	'/r',000h
STR_ZI	label	byte
		db	'/zi',000h
STR_ML	label	byte
		db	'/ml',000h
STR_SPACE_SLASH	label	byte
		db	' /',000h
STR_SPACE_COMMA	label	byte
		db	' ,',000h
STR_SPACE_SPACE_SEMI	label	byte
		db	'  ;',000h
STR_PLUS_CRLF	label	byte
		db	'+',00Dh,00Ah,000h
STR_TURBOC_LN	label	byte
		db	'turboc.$ln',000h
STR_PLUS_CRLF_O	label	byte
		db	'+',00Dh,00Ah,'/O',000h
STR_PLUS_CRLF_O_2	label	byte
		db	'+',00Dh,00Ah,'/O-',000h
STR_SLASH_2	label	byte
		db	'/2',000h
STR_Y	label	byte
		db	'/y',000h
STR_O_PLUS_CRLF	label	byte
		db	'/O+',00Dh,00Ah,000h
STR_O_3	label	byte
		db	'/O-+',00Dh,00Ah,000h
STR_OVERLAY_LIB	label	byte
		db	'OVERLAY.LIB',000h
STR_EMU2DLL_LIB	label	byte
		db	'EMU2DLL.LIB',000h
STR_EMU2_LIB	label	byte
		db	'EMU2.LIB',000h
STR_EMU_LIB	label	byte
		db	'EMU.LIB',000h
STR_FP87_LIB	label	byte
		db	'FP87.LIB',000h
STR_EMU2STUB_LIB	label	byte
		db	'EMU2STUB.LIB',000h
STR_DOSCALLS_LIB	label	byte
		db	'doscalls.lib',000h
STR_DEF	label	byte
		db	'.def',000h
STR_TLINK_EXE	label	byte
		db	'tlink.exe',000h
STR_TURBOC_LN_2	label	byte
		db	' @turboc.$ln',000h
INTEGRAL_PROMOTION_KIND	label	byte
		db	000h,000h,005h,000h,005h,000h,005h,000h,006h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	005h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h
ASM_STATEMENT_FLAG	label	byte
		db	000h,000h
C52_MODEL_INFO	label	byte
		dw	offset DGROUP:DATA_2652,DGROUP
		db	000h,000h
		dw	offset DGROUP:DATA_265B,DGROUP
		db	000h,000h
		dw	offset DGROUP:DATA_2665,DGROUP
		db	000h,001h
		dw	offset DGROUP:DATA_2670,DGROUP
		db	001h,000h
		dw	offset DGROUP:DATA_267C,DGROUP
		db	001h,001h
		dw	offset DGROUP:DATA_2686,DGROUP
		db	001h,001h
PSEUDO_REGISTER_TABLE	label	byte
		dw	offset DGROUP:DATA_268F
		db	000h,000h,006h,000h,000h,000h
		dw	offset DGROUP:DATA_2693
		db	002h,000h,006h,002h,006h,000h
		dw	offset DGROUP:DATA_2697
		db	004h,000h,006h,003h,002h,000h
		dw	offset DGROUP:DATA_269B
		db	006h,000h,006h,001h,004h,000h
		dw	offset DGROUP:DATA_269F
		db	008h,000h,006h,006h,00Ah,000h
		dw	offset DGROUP:DATA_26A3
		db	009h,000h,006h,007h,00Ch,000h
		dw	offset DGROUP:DATA_26A7
		db	00Ah,000h,006h,005h,008h,000h
		dw	offset DGROUP:DATA_26AB
		db	00Bh,000h,006h,004h,018h,000h
		dw	offset DGROUP:DATA_26AF
		db	00Ch,000h,006h,010h,010h,000h
		dw	offset DGROUP:DATA_26B3
		db	00Dh,000h,006h,013h,00Eh,000h
		dw	offset DGROUP:DATA_26B7
		db	00Eh,000h,006h,011h,014h,000h
		dw	offset DGROUP:DATA_26BB
		db	00Fh,000h,006h,012h,01Ah,000h
		dw	offset DGROUP:DATA_26BF
		db	000h,000h,002h,008h,000h,000h
		dw	offset DGROUP:DATA_26C3
		db	004h,000h,002h,00Bh,002h,000h
		dw	offset DGROUP:DATA_26C7
		db	006h,000h,002h,009h,004h,000h
		dw	offset DGROUP:DATA_26CB
		db	002h,000h,002h,00Ah,006h,000h
		dw	offset DGROUP:DATA_26CF
		db	001h,000h,002h,00Ch,001h,000h
		dw	offset DGROUP:DATA_26D3
		db	005h,000h,002h,00Fh,003h,000h
		dw	offset DGROUP:DATA_26D7
		db	007h,000h,002h,00Dh,005h,000h
		dw	offset DGROUP:DATA_26DB
		db	003h,000h,002h,00Eh,007h,000h
		dw	offset DGROUP:DATA_26DF
		db	0FFh,0FFh,006h,000h,016h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h
DATA_2652	label	byte
		db	'__TINY__'
STR_EMPTY_3	label	byte
		db	000h
DATA_265B	label	byte
		db	'__SMALL__',000h
DATA_2665	label	byte
		db	'__MEDIUM__',000h
DATA_2670	label	byte
		db	'__COMPACT__',000h
DATA_267C	label	byte
		db	'__LARGE__',000h
DATA_2686	label	byte
		db	'__HUGE__',000h
DATA_268F	label	byte
		db	'_AX',000h
DATA_2693	label	byte
		db	'_DX',000h
DATA_2697	label	byte
		db	'_BX',000h
DATA_269B	label	byte
		db	'_CX',000h
DATA_269F	label	byte
		db	'_SI',000h
DATA_26A3	label	byte
		db	'_DI',000h
DATA_26A7	label	byte
		db	'_BP',000h
DATA_26AB	label	byte
		db	'_SP',000h
DATA_26AF	label	byte
		db	'_ES',000h
DATA_26B3	label	byte
		db	'_DS',000h
DATA_26B7	label	byte
		db	'_CS',000h
DATA_26BB	label	byte
		db	'_SS',000h
DATA_26BF	label	byte
		db	'_AL',000h
DATA_26C3	label	byte
		db	'_BL',000h
DATA_26C7	label	byte
		db	'_CL',000h
DATA_26CB	label	byte
		db	'_DL',000h
DATA_26CF	label	byte
		db	'_AH',000h
DATA_26D3	label	byte
		db	'_BH',000h
DATA_26D7	label	byte
		db	'_CH',000h
DATA_26DB	label	byte
		db	'_DH',000h
DATA_26DF	label	byte
		db	'_FLAGS',000h
STR__TEXT	label	byte
		db	'_TEXT',000h
STR_CODE	label	byte
		db	'CODE',000h
STR__	label	byte
		db	'_'
STR_DATA	label	byte
		db	'data',000h
STR_DGROUP	label	byte
		db	'dgroup',000h
STR_X5F_2	label	byte
		db	'_'
STR_BSS	label	byte
		db	'bss',000h
STR_TEXT_2	label	byte
		db	'_text',000h
STR_1	label	byte
		db	'1'
STR_XFB	label	byte
		db	0FBh,000h
STR___MULTI_THREAD__	label	byte
		db	'__MULTI_THREAD__',000h
STR___SINGLE_THREAD__	label	byte
		db	'__SINGLE_THREAD__',000h
STR___DLL__	label	byte
		db	'__DLL__',000h
STR___OS2__	label	byte
		db	'__OS2__',000h
STR___MSDOS__	label	byte
		db	'__MSDOS__',000h
STR___TURBOC__	label	byte
		db	'__TURBOC__',000h
STR_0X0296	label	byte
		db	'0x0296',0FBh,000h
STR___TCPLUSPLUS__	label	byte
		db	'__TCPLUSPLUS__',000h
STR_0X0100	label	byte
		db	'0x0100',0FBh,000h
STR___OVERLAY__	label	byte
		db	'__OVERLAY__',000h
STR___PASCAL__	label	byte
		db	'__PASCAL__',000h
STR___FASTCALL__	label	byte
		db	'__FASTCALL__',000h
STR___CDECL__	label	byte
		db	'__CDECL__',000h
STR_FAR_DATA	label	byte
		db	'FAR_DATA',000h
STR__FAR	label	byte
		db	'_FAR',000h
NAME_A1	label	byte
		db	'_INIT_',000h
NAME_A2	label	byte
		db	'INITDATA',000h
NAME_B1	label	byte
		db	'_EXIT_',000h
NAME_B2	label	byte
		db	'EXITDATA',000h,000h
MIN_FREE_HEAP	label	byte
		db	0FFh,0FFh,00Fh,000h
C53_COMMAND_LINE	label	byte
		db	'command line',000h
C53_CONFIG_FILE	label	byte
		db	'configuration file',000h
DEBUG_PREFIX	label	byte
		db	009h,'?debug',009h,'C ',000h
DEBUG_MORE	label	byte
		db	'+',00Dh,00Ah,009h,'?debug',009h,'C ',000h
DEBUG_SUFFIX	label	byte
		db	00Dh,00Ah,000h
C56_COMM	label	byte
		db	009h,'$comm',009h,000h
C56_FAR_COMMA	label	byte
		db	'far,',000h
C56_NEAR_COMMA	label	byte
		db	'near,',000h
C56_EXTERN	label	byte
		db	009h,'extrn',009h,000h
C56_NEAR	label	byte
		db	'near',000h
C56_PUBLIC	label	byte
		db	009h,'public',009h,000h
C56_STACK_EQU	label	byte
		db	009h,'equ',009h,'s@'
C56_PLUS	label	byte
		db	'+',000h
C56_EQU	label	byte
		db	009h,'equ',009h,000h
DEBUG_NODE_PREFIX	label	byte
		db	009h,'?debug',009h,'F ',000h
C56_VERSION_EXTENDED	label	byte
		db	'05',000h
C56_VERSION_BASE	label	byte
		db	'01',000h
C56_DATA_MARK	label	byte
		db	'd@',000h
STR_BSS_BASE_LABEL	label	byte
		db	'b@',000h
C56_WORD_MARK	label	byte
		db	'w+',000h
OBJ_EXTERN_INDEX	label	byte
		db	000h,000h
STR_TURBOFLOAT	label	byte
		db	'__turboFloat',000h,000h
ASM_KEYWORD_TABLE	label	byte
		dw	offset DGROUP:DATA_2C42
		db	'y',000h
		dw	offset DGROUP:DATA_2C44
		db	't',000h
		dw	offset DGROUP:DATA_2C48
		db	't',000h
		dw	offset DGROUP:DATA_2C4C
		db	't',000h
		dw	offset DGROUP:DATA_2C50
		db	't',000h
		dw	offset DGROUP:DATA_2C54
		db	't',000h
		dw	offset DGROUP:DATA_2C58
		db	't',000h
		dw	offset DGROUP:DATA_2C5C
		db	'y',000h
		dw	offset DGROUP:DATA_2C5F
		db	'y',000h
		dw	offset DGROUP:DATA_2C62
		db	't',000h
		dw	offset DGROUP:DATA_2C66
		db	'y',000h
		dw	offset DGROUP:DATA_2C69
		db	'y',000h
		dw	offset DGROUP:DATA_2C6C
		db	'y',000h
		dw	offset DGROUP:DATA_2C6F
		db	't',000h
		dw	offset DGROUP:DATA_2C75
		db	'y',000h
		dw	offset DGROUP:DATA_2C78
		db	'y',000h
		dw	offset DGROUP:DATA_2C7B
		db	't',000h
		dw	offset DGROUP:DATA_2C80
		db	't',000h
		dw	offset DGROUP:DATA_2C84
		db	'y',000h
		dw	offset DGROUP:DATA_2C87
		db	'y',000h
		dw	offset DGROUP:DATA_2C8A
		db	't',000h
		dw	offset DGROUP:DATA_2C8E
		db	't',000h
		dw	offset DGROUP:DATA_2C92
		db	't',000h
		dw	offset DGROUP:DATA_2C96
		db	't',000h
		dw	offset DGROUP:DATA_2C9A
		db	't',000h
		dw	offset DGROUP:DATA_2C9E
		db	'v',000h
		dw	offset DGROUP:DATA_2CA3
		db	'v',000h
		dw	offset DGROUP:DATA_2CA9
		db	'v',000h
		dw	offset DGROUP:DATA_2CAF
		db	'y',000h
		dw	offset DGROUP:DATA_2CB2
		db	't',000h
		dw	offset DGROUP:DATA_2CB6
		db	'y',000h
		dw	offset DGROUP:DATA_2CB9
		db	't',000h
		dw	offset DGROUP:DATA_2CBD
		db	't',000h
		dw	offset DGROUP:DATA_2CC1
		db	't',000h
		dw	offset DGROUP:DATA_2C59
		db	't',000h
		dw	offset DGROUP:DATA_2CC4
		db	't',000h
		dw	offset DGROUP:DATA_2CC8
		db	'y',000h
		dw	offset DGROUP:DATA_2CCB
		db	'y',000h
		dw	offset DGROUP:DATA_2CCE
		db	't',000h
		dw	offset DGROUP:DATA_2CD2
		db	'y',000h
		dw	offset DGROUP:DATA_2CD5
		db	'y',000h
		dw	offset DGROUP:DATA_2CD8
		db	't',000h
		dw	offset DGROUP:DATA_2CDB
		db	'x',000h
		dw	offset DGROUP:DATA_2CE1
		db	'y',000h
		dw	offset DGROUP:DATA_2CE4
		db	't',000h
		dw	offset DGROUP:DATA_2CEA
		db	'y',000h
		dw	offset DGROUP:DATA_2CED
		db	't',000h
		dw	offset DGROUP:DATA_2CF3
		db	't',000h
		dw	offset DGROUP:DATA_2CF9
		db	't',000h
		dw	offset DGROUP:DATA_2CFE
		db	't',000h
		dw	offset DGROUP:DATA_2D03
		db	't',000h
		dw	offset DGROUP:DATA_2D09
		db	'}',000h
		dw	offset DGROUP:DATA_2D0D
		db	't',000h
		dw	offset DGROUP:DATA_2D12
		db	't',000h
		dw	offset DGROUP:DATA_2D18
		db	't',000h
		dw	offset DGROUP:DATA_2D1D
		db	't',000h
		dw	offset DGROUP:DATA_2D23
		db	't',000h
		dw	offset DGROUP:DATA_2D28
		db	't',000h
		dw	offset DGROUP:DATA_2D2E
		db	't',000h
		dw	offset DGROUP:DATA_2D35
		db	't',000h
		dw	offset DGROUP:DATA_2D3D
		db	't',000h
		dw	offset DGROUP:DATA_2D43
		db	't',000h
		dw	offset DGROUP:DATA_2D48
		db	't',000h
		dw	offset DGROUP:DATA_2D4E
		db	't',000h
		dw	offset DGROUP:DATA_2D54
		db	't',000h
		dw	offset DGROUP:DATA_2D5B
		db	't',000h
		dw	offset DGROUP:DATA_2D60
		db	't',000h
		dw	offset DGROUP:DATA_2D66
		db	't',000h
		dw	offset DGROUP:DATA_2D6C
		db	't',000h
		dw	offset DGROUP:DATA_2D72
		db	't',000h
		dw	offset DGROUP:DATA_2D79
		db	't',000h
		dw	offset DGROUP:DATA_2D7F
		db	't',000h
		dw	offset DGROUP:DATA_2D86
		db	't',000h
		dw	offset DGROUP:DATA_2D8B
		db	't',000h
		dw	offset DGROUP:DATA_2D91
		db	't',000h
		dw	offset DGROUP:DATA_2D99
		db	't',000h
		dw	offset DGROUP:DATA_2D9F
		db	't',000h
		dw	offset DGROUP:DATA_2DA4
		db	't',000h
		dw	offset DGROUP:DATA_2DAA
		db	't',000h
		dw	offset DGROUP:DATA_2DB0
		db	't',000h
		dw	offset DGROUP:DATA_2DB7
		db	't',000h
		dw	offset DGROUP:DATA_2DBB
		db	't',000h
		dw	offset DGROUP:DATA_2DC0
		db	't',000h
		dw	offset DGROUP:DATA_2DC6
		db	't',000h
		dw	offset DGROUP:DATA_2DCD
		db	't',000h
		dw	offset DGROUP:DATA_2DD4
		db	't',000h
		dw	offset DGROUP:DATA_2DDB
		db	't',000h
		dw	offset DGROUP:DATA_2DE2
		db	't',000h
		dw	offset DGROUP:DATA_2DE9
		db	't',000h
		dw	offset DGROUP:DATA_2DEF
		db	't',000h
		dw	offset DGROUP:DATA_2DF4
		db	't',000h
		dw	offset DGROUP:DATA_2DF9
		db	't',000h
		dw	offset DGROUP:DATA_2DFF
		db	't',000h
		dw	offset DGROUP:DATA_2E06
		db	't',000h
		dw	offset DGROUP:DATA_2E0D
		db	't',000h
		dw	offset DGROUP:DATA_2E13
		db	't',000h
		dw	offset DGROUP:DATA_2E1A
		db	't',000h
		dw	offset DGROUP:DATA_2E1F
		db	't',000h
		dw	offset DGROUP:DATA_2E26
		db	't',000h
		dw	offset DGROUP:DATA_2E2D
		db	't',000h
		dw	offset DGROUP:DATA_2E35
		db	't',000h
		dw	offset DGROUP:DATA_2E3C
		db	't',000h
		dw	offset DGROUP:DATA_2E43
		db	't',000h
		dw	offset DGROUP:DATA_2E49
		db	't',000h
		dw	offset DGROUP:DATA_2E4F
		db	't',000h
		dw	offset DGROUP:DATA_2E57
		db	't',000h
		dw	offset DGROUP:DATA_2E5E
		db	't',000h
		dw	offset DGROUP:DATA_2E64
		db	't',000h
		dw	offset DGROUP:DATA_2E6B
		db	't',000h
		dw	offset DGROUP:DATA_2E71
		db	't',000h
		dw	offset DGROUP:DATA_2E75
		db	't',000h
		dw	offset DGROUP:DATA_2E7B
		db	't',000h
		dw	offset DGROUP:DATA_2E82
		db	't',000h
		dw	offset DGROUP:DATA_2E87
		db	't',000h
		dw	offset DGROUP:DATA_2E8D
		db	't',000h
		dw	offset DGROUP:DATA_2E92
		db	't',000h
		dw	offset DGROUP:DATA_2E98
		db	't',000h
		dw	offset DGROUP:DATA_2E9E
		db	't',000h
		dw	offset DGROUP:DATA_2EA5
		db	't',000h
		dw	offset DGROUP:DATA_2EAA
		db	't',000h
		dw	offset DGROUP:DATA_2EB0
		db	't',000h
		dw	offset DGROUP:DATA_2EB5
		db	't',000h
		dw	offset DGROUP:DATA_2EBA
		db	't',000h
		dw	offset DGROUP:DATA_2EC2
		db	't',000h
		dw	offset DGROUP:DATA_2EC8
		db	't',000h
		dw	offset DGROUP:DATA_2ED0
		db	't',000h
		dw	offset DGROUP:DATA_2D7A
		db	't',000h
		dw	offset DGROUP:DATA_2D8C
		db	't',000h
		dw	offset DGROUP:DATA_2ED4
		db	't',000h
		dw	offset DGROUP:DATA_2ED7
		db	't',000h
		dw	offset DGROUP:DATA_2EDB
		db	'v',000h
		dw	offset DGROUP:DATA_2EDF
		db	'v',000h
		dw	offset DGROUP:DATA_2EE4
		db	'v',000h
		dw	offset DGROUP:DATA_2E53
		db	't',000h
		dw	offset DGROUP:DATA_2EE9
		db	't',000h
		dw	offset DGROUP:DATA_2EEE
		db	't',000h
		dw	offset DGROUP:DATA_2EF3
		db	'w',005h
		dw	offset DGROUP:DATA_2EF6
		db	'w',009h
		dw	offset DGROUP:DATA_2EFA
		db	'w',004h
		dw	offset DGROUP:DATA_2EFD
		db	'w',008h
		dw	offset DGROUP:DATA_2F01
		db	'w',00Ch
		dw	offset DGROUP:DATA_2F04
		db	'w',016h
		dw	offset DGROUP:DATA_2F09
		db	'w',00Ah
		dw	offset DGROUP:DATA_2F0C
		db	'w',003h
		dw	offset DGROUP:DATA_2F0F
		db	'w',007h
		dw	offset DGROUP:DATA_2F13
		db	'w',002h
		dw	offset DGROUP:DATA_2F16
		db	'w',006h
		dw	offset DGROUP:DATA_2F1A
		db	'w',001h
		dw	offset DGROUP:DATA_2F1E
		db	'w',008h
		dw	offset DGROUP:DATA_2F22
		db	'w',004h
		dw	offset DGROUP:DATA_2F27
		db	'w',009h
		dw	offset DGROUP:DATA_2F2B
		db	'w',005h
		dw	offset DGROUP:DATA_2F30
		db	'w',00Dh
		dw	offset DGROUP:DATA_2F34
		db	'w',00Bh
		dw	offset DGROUP:DATA_2F38
		db	'w',006h
		dw	offset DGROUP:DATA_2F3C
		db	'w',002h
		dw	offset DGROUP:DATA_2F41
		db	'w',007h
		dw	offset DGROUP:DATA_2F45
		db	'w',003h
		dw	offset DGROUP:DATA_2F4A
		db	'w',00Fh
		dw	offset DGROUP:DATA_2F4E
		db	'w',013h
		dw	offset DGROUP:DATA_2F52
		db	'w',011h
		dw	offset DGROUP:DATA_2F56
		db	'w',00Bh
		dw	offset DGROUP:DATA_2F5A
		db	'w',00Eh
		dw	offset DGROUP:DATA_2F5D
		db	'w',012h
		dw	offset DGROUP:DATA_2F60
		db	'w',012h
		dw	offset DGROUP:DATA_2F64
		db	'w',013h
		dw	offset DGROUP:DATA_2F68
		db	'w',010h
		dw	offset DGROUP:DATA_2F6B
		db	'w',00Ah
		dw	offset DGROUP:DATA_2F6E
		db	't',000h
		dw	offset DGROUP:DATA_2F73
		db	't',000h
		dw	offset DGROUP:DATA_2F77
		db	't',000h
		dw	offset DGROUP:DATA_2F7B
		db	't',000h
		dw	offset DGROUP:DATA_2F7F
		db	't',000h
		dw	offset DGROUP:DATA_2F85
		db	't',000h
		dw	offset DGROUP:DATA_2F89
		db	'|',000h
		dw	offset DGROUP:DATA_2F8E
		db	'v',000h
		dw	offset DGROUP:DATA_2F93
		db	'v',000h
		dw	offset DGROUP:DATA_2F99
		db	'v',000h
		dw	offset DGROUP:DATA_2F9F
		db	'w',017h
		dw	offset DGROUP:DATA_2FA4
		db	'w',014h
		dw	offset DGROUP:DATA_2FAA
		db	'w',015h
		dw	offset DGROUP:DATA_2FB1
		db	'w',015h
		dw	offset DGROUP:DATA_2FB8
		db	'w',014h
		dw	offset DGROUP:DATA_2FBE
		db	't',000h
		dw	offset DGROUP:DATA_2FC2
		db	't',000h
		dw	offset DGROUP:DATA_2FC6
		db	'v',000h
		dw	offset DGROUP:DATA_2FCB
		db	'v',000h
		dw	offset DGROUP:DATA_2FD1
		db	'v',000h
		dw	offset DGROUP:DATA_2D8D
		db	't',000h
		dw	offset DGROUP:DATA_2FD7
		db	'~',000h
		dw	offset DGROUP:DATA_2FDC
		db	't',000h
		dw	offset DGROUP:DATA_2FE0
		db	't',000h
		dw	offset DGROUP:DATA_2E5B
		db	't',000h
		dw	offset DGROUP:DATA_2FE4
		db	't',000h
		dw	offset DGROUP:DATA_2FE8
		db	'v',000h
		dw	offset DGROUP:DATA_2FED
		db	'v',000h
		dw	offset DGROUP:DATA_2FF3
		db	'v',000h
		dw	offset DGROUP:DATA_2FF9
		db	't',000h
		dw	offset DGROUP:DATA_2FFD
		db	't',000h
		dw	offset DGROUP:DATA_3002
		db	't',000h
		dw	offset DGROUP:DATA_3007
		db	080h,000h
		dw	offset DGROUP:DATA_300B
		db	't',000h
		dw	offset DGROUP:DATA_3010
		db	't',000h
		dw	offset DGROUP:DATA_3016
		db	't',000h
		dw	offset DGROUP:DATA_301C
		db	't',000h
		dw	offset DGROUP:DATA_3020
		db	't',000h
		dw	offset DGROUP:DATA_3024
		db	'u',000h
		dw	offset DGROUP:DATA_3028
		db	'u',000h
		dw	offset DGROUP:DATA_302D
		db	'u',000h
		dw	offset DGROUP:DATA_3033
		db	'u',000h
		dw	offset DGROUP:DATA_3039
		db	'u',000h
		dw	offset DGROUP:DATA_2EEF
		db	't',000h
		dw	offset DGROUP:DATA_303E
		db	't',000h
		dw	offset DGROUP:DATA_3042
		db	't',000h
		dw	offset DGROUP:DATA_3046
		db	't',000h
		dw	offset DGROUP:DATA_304B
		db	't',000h
		dw	offset DGROUP:DATA_304F
		db	't',000h
		dw	offset DGROUP:DATA_3053
		db	't',000h
		dw	offset DGROUP:DATA_3057
		db	'v',000h
		dw	offset DGROUP:DATA_305C
		db	'v',000h
		dw	offset DGROUP:DATA_3062
		db	'v',000h
		dw	offset DGROUP:DATA_3068
		db	't',000h
		dw	offset DGROUP:DATA_306C
		db	07Fh,000h
		dw	offset DGROUP:DATA_3072
		db	't',000h
		dw	offset DGROUP:DATA_2D40
		db	'y',000h
		dw	offset DGROUP:DATA_3076
		db	't',000h
		dw	offset DGROUP:DATA_307B
		db	'y',000h
		dw	offset DGROUP:DATA_307E
		db	'y',000h
		dw	offset DGROUP:DATA_3081
		db	't',000h
		dw	offset DGROUP:DATA_3085
		db	't',000h
		dw	offset DGROUP:DATA_3089
		db	't',000h
		dw	offset DGROUP:DATA_308D
		db	'v',000h
		dw	offset DGROUP:DATA_3092
		db	'v',000h
		dw	offset DGROUP:DATA_3098
		db	'v',000h
		dw	offset DGROUP:DATA_2DAC
		db	't',000h
		dw	offset DGROUP:DATA_309E
		db	't',000h
		dw	offset DGROUP:DATA_30A3
		db	't',000h
		dw	offset DGROUP:DATA_30A8
		db	't',000h
		dw	offset DGROUP:DATA_2EAB
		db	't',000h
		dw	offset DGROUP:DATA_2CDC
		db	'x',000h
		dw	offset DGROUP:DATA_30AD
		db	't',000h
		dw	offset DGROUP:DATA_30B2
		db	't',000h
		dw	offset DGROUP:DATA_30B7
		db	't',000h
ASM_KEYWORD_COMPARE_FUNC	label	byte
		dd	BCC_NAME_COMPARE
DATA_2C42	label	byte
		db	'$',000h
DATA_2C44	label	byte
		db	'aaa',000h
DATA_2C48	label	byte
		db	'aad',000h
DATA_2C4C	label	byte
		db	'aam',000h
DATA_2C50	label	byte
		db	'aas',000h
DATA_2C54	label	byte
		db	'adc',000h
DATA_2C58	label	byte
		db	'a'
DATA_2C59	label	byte
		db	'dd',000h
DATA_2C5C	label	byte
		db	'ah',000h
DATA_2C5F	label	byte
		db	'al',000h
DATA_2C62	label	byte
		db	'and',000h
DATA_2C66	label	byte
		db	'ax',000h
DATA_2C69	label	byte
		db	'bh',000h
DATA_2C6C	label	byte
		db	'bl',000h
DATA_2C6F	label	byte
		db	'bound',000h
DATA_2C75	label	byte
		db	'bp',000h
DATA_2C78	label	byte
		db	'bx',000h
DATA_2C7B	label	byte
		db	'call',000h
DATA_2C80	label	byte
		db	'cbw',000h
DATA_2C84	label	byte
		db	'ch',000h
DATA_2C87	label	byte
		db	'cl',000h
DATA_2C8A	label	byte
		db	'clc',000h
DATA_2C8E	label	byte
		db	'cld',000h
DATA_2C92	label	byte
		db	'cli',000h
DATA_2C96	label	byte
		db	'cmc',000h
DATA_2C9A	label	byte
		db	'cmp',000h
DATA_2C9E	label	byte
		db	'cmps',000h
DATA_2CA3	label	byte
		db	'cmpsb',000h
DATA_2CA9	label	byte
		db	'cmpsw',000h
DATA_2CAF	label	byte
		db	'cs',000h
DATA_2CB2	label	byte
		db	'cwd',000h
DATA_2CB6	label	byte
		db	'cx',000h
DATA_2CB9	label	byte
		db	'daa',000h
DATA_2CBD	label	byte
		db	'das',000h
DATA_2CC1	label	byte
		db	'db',000h
DATA_2CC4	label	byte
		db	'dec',000h
DATA_2CC8	label	byte
		db	'dh',000h
DATA_2CCB	label	byte
		db	'di',000h
DATA_2CCE	label	byte
		db	'div',000h
DATA_2CD2	label	byte
		db	'dl',000h
DATA_2CD5	label	byte
		db	'ds',000h
DATA_2CD8	label	byte
		db	'dw',000h
DATA_2CDB	label	byte
		db	'd'
DATA_2CDC	label	byte
		db	'word',000h
DATA_2CE1	label	byte
		db	'dx',000h
DATA_2CE4	label	byte
		db	'enter',000h
DATA_2CEA	label	byte
		db	'es',000h
DATA_2CED	label	byte
		db	'extrn',000h
DATA_2CF3	label	byte
		db	'f2xm1',000h
DATA_2CF9	label	byte
		db	'fabs',000h
DATA_2CFE	label	byte
		db	'fadd',000h
DATA_2D03	label	byte
		db	'faddp',000h
DATA_2D09	label	byte
		db	'far',000h
DATA_2D0D	label	byte
		db	'fbld',000h
DATA_2D12	label	byte
		db	'fbstp',000h
DATA_2D18	label	byte
		db	'fchs',000h
DATA_2D1D	label	byte
		db	'fclex',000h
DATA_2D23	label	byte
		db	'fcom',000h
DATA_2D28	label	byte
		db	'fcomp',000h
DATA_2D2E	label	byte
		db	'fcompp',000h
DATA_2D35	label	byte
		db	'fdecstp',000h
DATA_2D3D	label	byte
		db	'fdi'
DATA_2D40	label	byte
		db	'si',000h
DATA_2D43	label	byte
		db	'fdiv',000h
DATA_2D48	label	byte
		db	'fdivp',000h
DATA_2D4E	label	byte
		db	'fdivr',000h
DATA_2D54	label	byte
		db	'fdivrp',000h
DATA_2D5B	label	byte
		db	'feni',000h
DATA_2D60	label	byte
		db	'ffree',000h
DATA_2D66	label	byte
		db	'fiadd',000h
DATA_2D6C	label	byte
		db	'ficom',000h
DATA_2D72	label	byte
		db	'ficomp',000h
DATA_2D79	label	byte
		db	'f'
DATA_2D7A	label	byte
		db	'idiv',000h
DATA_2D7F	label	byte
		db	'fidivr',000h
DATA_2D86	label	byte
		db	'fild',000h
DATA_2D8B	label	byte
		db	'f'
DATA_2D8C	label	byte
		db	'i'
DATA_2D8D	label	byte
		db	'mul',000h
DATA_2D91	label	byte
		db	'fincstp',000h
DATA_2D99	label	byte
		db	'finit',000h
DATA_2D9F	label	byte
		db	'fist',000h
DATA_2DA4	label	byte
		db	'fistp',000h
DATA_2DAA	label	byte
		db	'fi'
DATA_2DAC	label	byte
		db	'sub',000h
DATA_2DB0	label	byte
		db	'fisubr',000h
DATA_2DB7	label	byte
		db	'fld',000h
DATA_2DBB	label	byte
		db	'fld1',000h
DATA_2DC0	label	byte
		db	'fldcw',000h
DATA_2DC6	label	byte
		db	'fldenv',000h
DATA_2DCD	label	byte
		db	'fldl2e',000h
DATA_2DD4	label	byte
		db	'fldl2t',000h
DATA_2DDB	label	byte
		db	'fldlg2',000h
DATA_2DE2	label	byte
		db	'fldln2',000h
DATA_2DE9	label	byte
		db	'fldpi',000h
DATA_2DEF	label	byte
		db	'fldz',000h
DATA_2DF4	label	byte
		db	'fmul',000h
DATA_2DF9	label	byte
		db	'fmulp',000h
DATA_2DFF	label	byte
		db	'fnclex',000h
DATA_2E06	label	byte
		db	'fndisi',000h
DATA_2E0D	label	byte
		db	'fneni',000h
DATA_2E13	label	byte
		db	'fninit',000h
DATA_2E1A	label	byte
		db	'fnop',000h
DATA_2E1F	label	byte
		db	'fnsave',000h
DATA_2E26	label	byte
		db	'fnstcw',000h
DATA_2E2D	label	byte
		db	'fnstenv',000h
DATA_2E35	label	byte
		db	'fnstsw',000h
DATA_2E3C	label	byte
		db	'fpatan',000h
DATA_2E43	label	byte
		db	'fprem',000h
DATA_2E49	label	byte
		db	'fptan',000h
DATA_2E4F	label	byte
		db	'frnd'
DATA_2E53	label	byte
		db	'int',000h
DATA_2E57	label	byte
		db	'frst'
DATA_2E5B	label	byte
		db	'or',000h
DATA_2E5E	label	byte
		db	'fsave',000h
DATA_2E64	label	byte
		db	'fscale',000h
DATA_2E6B	label	byte
		db	'fsqrt',000h
DATA_2E71	label	byte
		db	'fst',000h
DATA_2E75	label	byte
		db	'fstcw',000h
DATA_2E7B	label	byte
		db	'fstenv',000h
DATA_2E82	label	byte
		db	'fstp',000h
DATA_2E87	label	byte
		db	'fstsw',000h
DATA_2E8D	label	byte
		db	'fsub',000h
DATA_2E92	label	byte
		db	'fsubp',000h
DATA_2E98	label	byte
		db	'fsubr',000h
DATA_2E9E	label	byte
		db	'fsubrp',000h
DATA_2EA5	label	byte
		db	'ftst',000h
DATA_2EAA	label	byte
		db	'f'
DATA_2EAB	label	byte
		db	'wait',000h
DATA_2EB0	label	byte
		db	'fxam',000h
DATA_2EB5	label	byte
		db	'fxch',000h
DATA_2EBA	label	byte
		db	'fxtract',000h
DATA_2EC2	label	byte
		db	'fyl2x',000h
DATA_2EC8	label	byte
		db	'fyl2xp1',000h
DATA_2ED0	label	byte
		db	'hlt',000h
DATA_2ED4	label	byte
		db	'in',000h
DATA_2ED7	label	byte
		db	'inc',000h
DATA_2EDB	label	byte
		db	'ins',000h
DATA_2EDF	label	byte
		db	'insb',000h
DATA_2EE4	label	byte
		db	'insw',000h
DATA_2EE9	label	byte
		db	'into',000h
DATA_2EEE	label	byte
		db	'i'
DATA_2EEF	label	byte
		db	'ret',000h
DATA_2EF3	label	byte
		db	'ja',000h
DATA_2EF6	label	byte
		db	'jae',000h
DATA_2EFA	label	byte
		db	'jb',000h
DATA_2EFD	label	byte
		db	'jbe',000h
DATA_2F01	label	byte
		db	'jc',000h
DATA_2F04	label	byte
		db	'jcxz',000h
DATA_2F09	label	byte
		db	'je',000h
DATA_2F0C	label	byte
		db	'jg',000h
DATA_2F0F	label	byte
		db	'jge',000h
DATA_2F13	label	byte
		db	'jl',000h
DATA_2F16	label	byte
		db	'jle',000h
DATA_2F1A	label	byte
		db	'jmp',000h
DATA_2F1E	label	byte
		db	'jna',000h
DATA_2F22	label	byte
		db	'jnae',000h
DATA_2F27	label	byte
		db	'jnb',000h
DATA_2F2B	label	byte
		db	'jnbe',000h
DATA_2F30	label	byte
		db	'jnc',000h
DATA_2F34	label	byte
		db	'jne',000h
DATA_2F38	label	byte
		db	'jng',000h
DATA_2F3C	label	byte
		db	'jnge',000h
DATA_2F41	label	byte
		db	'jnl',000h
DATA_2F45	label	byte
		db	'jnle',000h
DATA_2F4A	label	byte
		db	'jno',000h
DATA_2F4E	label	byte
		db	'jnp',000h
DATA_2F52	label	byte
		db	'jns',000h
DATA_2F56	label	byte
		db	'jnz',000h
DATA_2F5A	label	byte
		db	'jo',000h
DATA_2F5D	label	byte
		db	'jp',000h
DATA_2F60	label	byte
		db	'jpe',000h
DATA_2F64	label	byte
		db	'jpo',000h
DATA_2F68	label	byte
		db	'js',000h
DATA_2F6B	label	byte
		db	'jz',000h
DATA_2F6E	label	byte
		db	'lahf',000h
DATA_2F73	label	byte
		db	'lar',000h
DATA_2F77	label	byte
		db	'lds',000h
DATA_2F7B	label	byte
		db	'lea',000h
DATA_2F7F	label	byte
		db	'leave',000h
DATA_2F85	label	byte
		db	'les',000h
DATA_2F89	label	byte
		db	'lock',000h
DATA_2F8E	label	byte
		db	'lods',000h
DATA_2F93	label	byte
		db	'lodsb',000h
DATA_2F99	label	byte
		db	'lodsw',000h
DATA_2F9F	label	byte
		db	'loop',000h
DATA_2FA4	label	byte
		db	'loope',000h
DATA_2FAA	label	byte
		db	'loopne',000h
DATA_2FB1	label	byte
		db	'loopnz',000h
DATA_2FB8	label	byte
		db	'loopz',000h
DATA_2FBE	label	byte
		db	'lsl',000h
DATA_2FC2	label	byte
		db	'mov',000h
DATA_2FC6	label	byte
		db	'movs',000h
DATA_2FCB	label	byte
		db	'movsb',000h
DATA_2FD1	label	byte
		db	'movsw',000h
DATA_2FD7	label	byte
		db	'near',000h
DATA_2FDC	label	byte
		db	'neg',000h
DATA_2FE0	label	byte
		db	'not',000h
DATA_2FE4	label	byte
		db	'out',000h
DATA_2FE8	label	byte
		db	'outs',000h
DATA_2FED	label	byte
		db	'outsb',000h
DATA_2FF3	label	byte
		db	'outsw',000h
DATA_2FF9	label	byte
		db	'pop',000h
DATA_2FFD	label	byte
		db	'popa',000h
DATA_3002	label	byte
		db	'popf',000h
DATA_3007	label	byte
		db	'ptr',000h
DATA_300B	label	byte
		db	'push',000h
DATA_3010	label	byte
		db	'pusha',000h
DATA_3016	label	byte
		db	'pushf',000h
DATA_301C	label	byte
		db	'rcl',000h
DATA_3020	label	byte
		db	'rcr',000h
DATA_3024	label	byte
		db	'rep',000h
DATA_3028	label	byte
		db	'repe',000h
DATA_302D	label	byte
		db	'repne',000h
DATA_3033	label	byte
		db	'repnz',000h
DATA_3039	label	byte
		db	'repz',000h
DATA_303E	label	byte
		db	'rol',000h
DATA_3042	label	byte
		db	'ror',000h
DATA_3046	label	byte
		db	'sahf',000h
DATA_304B	label	byte
		db	'sal',000h
DATA_304F	label	byte
		db	'sar',000h
DATA_3053	label	byte
		db	'sbb',000h
DATA_3057	label	byte
		db	'scas',000h
DATA_305C	label	byte
		db	'scasb',000h
DATA_3062	label	byte
		db	'scasw',000h
DATA_3068	label	byte
		db	'shl',000h
DATA_306C	label	byte
		db	'short',000h
DATA_3072	label	byte
		db	'shr',000h
DATA_3076	label	byte
		db	'smsw',000h
DATA_307B	label	byte
		db	'sp',000h
DATA_307E	label	byte
		db	'ss',000h
DATA_3081	label	byte
		db	'stc',000h
DATA_3085	label	byte
		db	'std',000h
DATA_3089	label	byte
		db	'sti',000h
DATA_308D	label	byte
		db	'stos',000h
DATA_3092	label	byte
		db	'stosb',000h
DATA_3098	label	byte
		db	'stosw',000h
DATA_309E	label	byte
		db	'test',000h
DATA_30A3	label	byte
		db	'verr',000h
DATA_30A8	label	byte
		db	'verw',000h
DATA_30AD	label	byte
		db	'xchg',000h
DATA_30B2	label	byte
		db	'xlat',000h
DATA_30B7	label	byte
		db	'xor',000h
STR_CRLF_2	label	byte
		db	00Dh,00Ah,000h
STR_OPERATOR_NEW	label	byte
		db	'operator new',000h
STR_OPERATOR_DELETE	label	byte
		db	'operator delete',000h,000h
STR_FRIEND_4	label	byte
		db	'friend',000h
STR_VIRTUAL_4	label	byte
		db	'virtual',000h
STR_OPERATOR_5	label	byte
		db	'Operator',009h,'[]',000h
STR_STATIC_2	label	byte
		db	'static',000h
BCC_DEBUG_EMPTY	label	byte
		db	000h,000h
BINARY_PRIORITY_BY_TOKEN	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,001h,000h,000h,002h
		db	002h,002h,002h,002h,002h,002h,002h,002h,002h,002h,00Dh,00Dh
		db	00Eh,00Eh,00Eh,009h,007h,008h,00Ch,00Ch
TERNARY_ELSE_LEVEL	label	byte
		db	003h,000h,005h,006h,00Ah,00Ah,00Bh,00Bh,00Bh,00Bh
OPERATOR_BY_TOKEN	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,'*',000h,000h,012h,013h
		db	014h,015h,016h,017h,01Ah,01Bh,01Ch,018h,019h,008h,009h,00Ah
		db	00Bh,00Ch,00Fh,010h,011h,00Dh,00Eh,'%&(',027h,01Dh,01Eh,' '
		db	01Fh,'"!'
LEVEL_ASSOCIATIVITY	label	byte
		db	000h,001h,002h,002h,002h,001h,001h,001h,001h,001h,001h,001h
		db	001h,001h,001h,000h
TYPECHECK_OP_FLAGS	label	byte
		db	090h,'!',090h,' ',010h,' ',010h,' ',000h,' ',006h,' ',006h,' '
		db	000h,000h,000h,000h,000h,000h,0D1h,081h,091h,080h,091h,080h
		db	011h,080h,011h,080h,001h,080h,003h,080h,003h,080h,001h,080h
		db	001h,080h,001h,080h,098h,001h,098h,001h,098h,001h,098h,001h
		db	098h,001h,098h,001h,090h,080h,090h,080h,0F0h,001h,0F0h,001h
		db	090h,001h,090h,001h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,010h,' ',000h
OPERAND_KIND_MASK	label	byte
		db	' ',090h,001h,080h,001h
OPERAND_KIND_MESSAGE	label	byte
		db	0D0h,001h,000h,000h,010h,010h,010h,' ',080h,000h,080h,080h,080h
		db	080h,'@@',000h,000h,'.',000h,'.',000h,'.',000h,013h,000h,012h
		db	000h,012h,000h,012h,000h,012h
POST_TO_ASSIGN_OP	label	byte
		db	000h,012h,000h,012h,000h,'S',000h,'S',000h
STR_SUBSCRIPTING_2	label	byte
		db	'Subscripting',000h
STR_ARRAY_BOUNDS_2	label	byte
		db	'Array bounds',000h,013h,014h
EXPR_OP_HAS_EFFECT	label	byte
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,001h,001h,001h,001h,001h,001h
		db	001h,001h,001h,001h,001h,000h,000h,000h,000h,000h,000h,001h
		db	001h,001h,000h,001h,001h,001h,001h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,001h,000h,001h
STR_IF_4	label	byte
		db	'If',000h
STR_FOR_2	label	byte
		db	'For',000h
STR_DO_WHILE_2	label	byte
		db	'Do-while',000h
STR_WHILE_2	label	byte
		db	'While',000h
STR_SWITCH_2	label	byte
		db	'Switch',000h
STR_BREAK	label	byte
		db	'Break',000h
STR_CONTINUE	label	byte
		db	'Continue',000h
STR_RETURN	label	byte
		db	'Return',000h
STR_GOTO_2	label	byte
		db	'Goto',000h,000h
C_FRONTEND_HOOK_TABLE	label	byte
		dd	EMIT_HEX_BYTE_LIST
		dd	NEW_BITFIELD_NODE
		dd	NEW_CONSTANT_EXPR
		dd	NEW_EXPR_NODE
		dd	NEW_EXPR_NODE_MODE
		dd	EMIT_ASM_SYMBOL_NAME
		dd	DECLARE_UNNAMED_SYMBOL
		dd	RESET_EXPR_POOL
		dd	ENCODE_ASM_SYMBOL
		dd	COUNT_PARAMETERS
		dd	GET_TYPE_FLAGS
		dd	EMIT_LOCALS_DEBUG_INFO
		dd	FINISH_COMPILATION
		dd	TYPE_ALIGNMENT_OR_HUGE_PAD
		dd	FIND_NAMED_FUNCTION
		dd	TREE_HAS_SIDE_EFFECTS
		dd	PARSE_PP_IF_EXPRESSION
		dd	BCC_INTEGER_COERCE
		dd	IS_BASED_POINTER
		dd	STBIN10
		dd	GET_TYPE_QUALIFIERS
		dd	BEGIN_BACKEND_OUTPUT
		dd	GET_TYPE_FLAGS_ALT
		dd	KIND_TIMES_10
		dd	EMIT_GLOBALS_DEBUG_INFO
		dd	BCC_DEBUG_VALUE_MARK
		dd	EMIT_SCOPE_DEBUG_INFO
		dd	GET_SYMBOL_OFFSET
		dd	EMIT_ASM_EXTERNALS
		dd	EMIT_OBJ_SYMBOLS
		dd	PARSE_ASM_MEMBER_ALT
		dd	PARSE_ASM_JUMP_LABEL_ALT
		dd	EXPAND_COMPOUND_ASSIGN
		dd	EXPAND_POST_INC_DEC
		dd	GET_SYMBOL_SEGMENT
		dd	SET_SYMBOL_FLAG_20
		dd	SET_SYMBOL_OFFSET
		dd	SET_SYMBOL_SEGMENT
		dd	SET_SYMBOL_SEGMENT_FLAGGED
		dd	SET_SYMBOL_WORD_10
		dd	DECLARE_NAMED_GLOBAL
		dd	GET_SYMBOL_KIND
		dd	GET_STRING_LITERAL_SYMBOL
		dd	STCVTD
		dd	GET_TYPE_KIND
		dd	SYMBOL_ELEMENT_KIND
		dd	SIZE_OF_TYPE_CHECKED
		dd	GET_SYMBOL_TYPE
		dd	GET_SYMBOL_WORD_10
INITIAL_TYPE_POOL_IMAGE	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	001h,000h,002h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	002h,000h,008h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	003h,000h,004h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	004h,000h,00Ah,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	005h,000h,004h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	006h,000h,00Ah,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	007h,000h,006h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	008h,000h,00Ch,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	009h,000h,00Eh,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	00Ah,000h,00Fh,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	00Bh,000h,010h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	00Ch,000h,001h,000h,000h,000h,000h,000h,000h,000h,000h,000h
STR_S	label	byte
		db	's@',000h
STR_MAIN	label	byte
		db	'main',000h
STR_SETARGV	label	byte
		db	'_setargv__',000h
STR_SETARGV_2	label	byte
		db	'__setargv__',000h
STR_SETENVP	label	byte
		db	'_setenvp__',000h
STR_SETENVP_2	label	byte
		db	'__setenvp__',000h
STORAGE_CLASS_NAMES	label	byte
		db	000h,000h,000h,000h
		dw	offset DGROUP:DATA_3420
		dw	offset DGROUP:DATA_3427
		dw	offset DGROUP:DATA_3427
		dw	offset DGROUP:DATA_342E
		db	000h,000h,000h,000h
		dw	offset DGROUP:DATA_3433
		db	000h,000h,000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_343B
DATA_3420	label	byte
		db	'extern',000h
DATA_3427	label	byte
		db	'static',000h
DATA_342E	label	byte
		db	'auto',000h
DATA_3433	label	byte
		db	'typedef',000h
DATA_343B	label	byte
		db	'register',000h
STR_DEBUG_C	label	byte
		db	009h,'?debug',009h,'C ',000h
STR_DEBUG_C_2	label	byte
		db	'+',00Dh,00Ah,009h,'?debug',009h,'C ',000h
STR_CR_NL	label	byte
		db	00Dh,00Ah,000h
STR_EXTRN	label	byte
		db	009h,'extrn',009h,000h
STR_NEAR_3	label	byte
		db	'near',000h
STR_PUBLIC_2	label	byte
		db	009h,'public',009h,000h
STR_EQU_S	label	byte
		db	009h,'equ',009h,'s@+',000h
STR_EQU	label	byte
		db	009h,'equ',009h,000h
STR_01	label	byte
		db	'01',000h
STR_DEBUG_F	label	byte
		db	009h,'?debug',009h,'F ',000h
STR_D	label	byte
		db	'd@',000h
STR_B	label	byte
		db	'b@',000h,000h
STR_TURBOFLOAT_2	label	byte
		db	'__turboFloat',000h,000h
EXPR_RETYPE_SHAPE	label	byte
		db	000h,001h,003h,000h,001h,001h,001h,001h,'00',000h,000h,000h
		db	010h,000h,'000',000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,' 0',000h
		db	000h,010h,' ',000h,000h,000h,'00',000h,000h,000h,000h,000h,002h
		db	000h
EXPR_NARROW_SHAPE	label	byte
		db	000h
INVERT_COMPARE_TABLE	label	byte
		db	000h,003h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
MIRROR_COMPARE_TABLE	label	byte
		db	000h,'@',0C0h,0C0h,0C0h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,080h
		db	0C0h,000h,000h,'@',080h,000h,000h,000h,0C0h,0C0h,000h,000h,000h
		db	000h,000h,002h,000h
STR_COLON_2	label	byte
		db	':',000h
OUTPUT_FILE_HANDLE	label	byte
		db	0FFh,0FFh,01Eh,000h,01Dh,000h,'"',000h,'!',000h,' ',000h,01Fh
		db	000h,01Dh,000h,01Eh,000h,' ',000h,01Fh,000h,'"',000h,'!',000h
JUMP_CONDITION_INVERSE_TABLE	label	byte
		db	001h,000h,007h,006h,009h,008h,003h,002h,005h,004h,00Bh,00Ah
		db	00Dh,00Ch,00Fh,00Eh,011h,010h,013h,012h
KIND_INFO_TABLE	label	byte
		db	000h,000h,000h
KIND_SIZE_TABLE	label	byte
		db	000h,001h,001h,001h,001h,002h,001h,001h,001h,003h,003h,002h
BITFIELD_UNIT_BYTES	label	byte
		db	002h,004h,003h,002h,002h,003h,003h,002h,002h,004h,003h,002h
		db	002h,007h,007h,002h,004h,008h,007h,002h,004h,009h,009h,002h
		db	004h,00Ah,00Ah,002h,008h,00Bh,00Bh,002h,00Ah,00Ch,00Ch,001h
		db	000h,00Dh,003h,002h,002h,00Eh,003h,002h,002h,00Fh,007h,002h
		db	004h,010h,007h,002h,004h,011h,011h,001h,000h,012h,012h,001h
		db	000h,013h,013h,002h,000h
TYPE_RANGE_TABLE	label	byte
		db	014h,014h,002h,000h,015h,003h,002h,002h,080h,0FFh,0FFh,0FFh
		db	07Fh,000h,000h,000h,000h,000h,000h,000h
INT_LIMIT	label	byte
		db	0FFh,000h,000h,000h,000h,080h,0FFh,0FFh,0FFh,07Fh,000h,000h
		db	000h,000h,000h,000h
MASK_B	label	byte
		db	0FFh,0FFh,000h,000h,000h,080h,0FFh,0FFh
BCC_ENUM_LIMIT_LO	label	byte
		db	0FFh,07Fh,000h,000h,000h,000h,000h,000h
MASK_C	label	byte
		db	0FFh,0FFh,000h,000h,001h,000h,000h,080h
LONG_MAX_VALUE	label	byte
		db	0FFh,0FFh,0FFh,07Fh
OPERATOR_RULES	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,002h,002h
		db	002h,002h,002h,002h,003h,003h,002h,002h,002h,'3',002h,002h,003h
		db	003h,002h,002h,005h,005h,000h,006h,006h,006h,006h,006h,006h
		db	007h,007h,'3333',006h,006h,007h,007h,'3333',000h,'33333333'
		db	008h,008h,008h,'333333333',004h,004h,004h,004h,004h,004h,004h
		db	004h,004h,004h,004h,004h,004h,004h,004h,004h,004h,004h,004h
		db	004h,004h,000h,002h,002h,002h,002h,002h,002h,003h,003h,002h
		db	002h,002h,'3',002h,002h,003h,003h,002h,'3',009h,009h,000h,002h
		db	002h,002h,002h,002h,002h,003h,003h,002h,002h,002h,'3',002h,002h
		db	003h,003h,'33',009h,009h,'333333333333333333333',000h,00Ah,00Ah
		db	00Ah,00Ah,00Ah,00Ah,00Bh,00Bh,00Ch,00Ch,00Ch,'3',00Ah,'3',00Eh
		db	00Fh,'3333',000h,00Ah,00Ah,00Ah,00Ah,00Ah,00Ah,010h,010h,00Ch
		db	00Ch,00Ch,'3',00Ah,'3',00Eh,00Fh,'3333',000h,'33',011h,011h
		db	011h,011h,012h,012h,00Ch,00Ch,00Ch,'333333333',000h,'33',013h
		db	014h,013h,014h,'33',00Ch,00Ch,00Ch,'333333333',000h,'33',013h
		db	015h,013h,015h,'33333333333333',000h,00Ah,00Ah,00Ah,00Ah,00Ah
		db	00Ah,016h,016h,'333333333333',000h,017h,00Ah,017h,00Ah,017h
		db	00Ah,016h,016h,'333333333333',000h,00Ah,00Ah,00Ah,00Ah,00Ah
		db	00Ah,018h,018h,'333333333333',000h,00Ah,00Ah,00Ah,00Ah,00Ah
		db	00Ah,018h,018h,'333333333333',000h,00Ah,00Ah,00Ah,00Ah,00Ah
		db	00Ah,018h,018h,'333333333333',000h,019h,019h,019h,019h,019h
		db	019h,01Ah,01Ah,01Bh,01Bh,01Bh,'3',019h,019h,01Ah,01Ah,'3333'
		db	000h,019h,019h,019h,019h,019h,019h,01Ch,01Ch,00Dh,00Dh,00Dh
		db	'3',019h,'3',01Eh,01Fh,'3333',000h,019h,019h,019h,019h,019h
		db	019h,'  ',00Dh,00Dh,00Dh,'3',019h,'3',01Eh,01Fh,'3333',000h
		db	'!!""""33',00Dh,00Dh,00Dh,'333333333',000h,'#%333333',00Dh,00Dh
		db	00Dh,'333333333',000h,'$&333333333333333333',000h,019h,019h
		db	019h,019h,019h,019h,'33333333333333',000h,027h,019h,027h,019h
		db	027h,019h,'33333333333333',000h,019h,019h,019h,019h,019h,019h
		db	01Dh,01Dh,'333333333333',000h,019h,019h,019h,019h,019h,019h
		db	01Dh,01Dh,'333333333333',000h,019h,019h,019h,019h,019h,019h
		db	01Dh,01Dh,'3333333333333333333333333333333333333333','3333333333333333333333333333333333333333'
		db	'3333333333333333333333333333333333333333','3333333333333333333333333333333333333333'
		db	'3333333333333333333333333333333333333333','3333333333333333333333333333333333333333'
		db	'333333333333333333333333((((((((((((((((','((((()))))))))))))))))))))33333333333333'
		db	'3333333',000h,'33*3*3+3333333333333',000h,'33333333333333,33333'
		db	000h,'------..///333333333',000h,'------00333333333333',000h
		db	'1111113333333333333333333333333333333333','3333333333333333333333'
		db	000h,'33333333333333333333',000h,'33333333333333332333',001h
		db	001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,001h
		db	001h,001h,001h,001h,001h,001h,001h,001h,'333333333333333333333'
CONVERSION_RULES	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,001h,001h,003h,003h,003h,003h
		db	004h,004h,005h,005h,005h,001h,003h,003h,004h,004h,000h,001h
		db	001h,006h,006h,006h,006h,007h,007h,008h,008h,008h,001h,006h
		db	006h,007h,007h,000h,001h,001h,001h,001h,001h,001h,00Ah,00Ah
		db	00Bh,00Bh,00Bh,001h,001h,001h,00Ah,00Ah,000h,001h,001h,001h
		db	001h,001h,001h,00Dh,00Dh,00Eh,00Eh,00Eh,001h,001h,001h,00Dh
		db	00Dh,000h,001h,001h,001h,001h,001h,001h,00Ah,00Ah,00Bh,00Bh
		db	00Bh,001h,001h,001h,00Ah,00Ah,000h,001h,001h,001h,001h,001h
		db	001h,00Dh,00Dh,00Eh,00Eh,00Eh,001h,001h,001h,00Dh,00Dh,000h
		db	00Fh,00Fh,009h,009h,009h,009h,001h,001h,011h,011h,011h,001h
		db	009h,010h,001h,001h,000h,00Fh,00Fh,009h,009h,009h,009h,001h
		db	001h,012h,012h,012h,001h,009h,010h,001h,001h,000h,016h,016h
		db	016h,016h,016h,016h,018h,018h,001h,001h,001h,001h,016h,017h
		db	018h,018h,000h,016h,016h,016h,016h,016h,016h,018h,018h,002h
		db	001h,001h,001h,016h,017h,018h,018h,000h,016h,016h,016h,016h
		db	016h,016h,018h,018h,002h,002h,001h,001h,016h,017h,018h,018h
		db	019h,019h,019h,019h,019h,019h,019h,019h,019h,019h,019h,019h
		db	019h,019h,019h,019h,019h,000h,001h,001h,001h,001h,001h,001h
		db	013h,013h,014h,014h,014h,001h,001h,001h,013h,013h,000h,001h
		db	001h,001h,001h,001h,001h,015h,015h,00Ch,00Ch,00Ch,001h,001h
		db	001h,015h,015h,000h,00Fh,00Fh,009h,009h,009h,009h,001h,001h
		db	012h,012h,012h,001h,009h,010h,001h,001h,000h,00Fh,00Fh,009h
		db	009h,009h,009h,001h,001h,012h,012h,012h,001h,009h,010h,001h
		db	001h
STR_PADD	label	byte
		db	'padd@',000h
STR_PSUB	label	byte
		db	'psub@',000h
STR_PSBA	label	byte
		db	'psba@',000h
STR_PADA	label	byte
		db	'pada@',000h
STR_PSBP	label	byte
		db	'psbp@',000h
STR_SCOPY_2	label	byte
		db	'scopy@',000h
STR_FTOL	label	byte
		db	'ftol@',000h,000h
OPCODE_DESCRIPTOR_TABLE	label	byte
		db	01Dh,'M',001h,000h
CODE_OP_INFO_TABLE	label	byte
		db	000h,' ',000h,000h,000h
OPCODE_DESC_BYTE8	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	001h,004h,000h,000h,000h,010h,000h,010h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,001h,004h,000h,000h
		db	000h,010h,000h,010h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,008h,000h,003h,000h,002h,000h,000h,000h,010h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,008h
		db	000h,004h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,008h,000h,004h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,' ',000h,004h,000h,001h,000h,000h,000h,00Ch,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',000h,004h
		db	000h,002h,000h,000h,000h,010h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,008h,000h,000h,000h,001h,000h,000h
		db	000h,00Ch,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,008h,000h,000h,000h,002h,000h,000h,000h,00Ah,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,008h,000h,000h
		db	000h,003h,000h,000h,000h,00Ah,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,009h,000h,000h,000h,002h,000h,000h
		db	000h,00Ah,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,009h,000h,000h,000h,002h,000h,000h,000h,00Ah,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,008h,000h,000h
		db	000h,002h,000h,000h,000h,010h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,001h,000h,000h,000h,001h,000h,000h
		db	000h,00Ch,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,001h,000h,000h,000h,002h,000h,000h,000h,010h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,000h,000h
		db	000h,002h,000h,000h,000h,010h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,003h,000h,000h,000h,004h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,003h,000h,000h,000h,005h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,003h,000h,000h
		db	000h,006h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,003h,000h,001h,002h,00Eh
		db	015h,00Ch,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,003h,000h,002h,002h,00Eh,015h,010h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,003h
		db	000h,002h,002h,00Eh,015h,010h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,002h,000h,003h,000h,004h,002h,00Eh
		db	015h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,002h,000h,003h,000h,005h,002h,00Eh,015h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,002h,000h,003h
		db	000h,006h,002h,00Eh,015h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,003h,000h,002h,002h,00Eh
		db	015h,010h,000h,000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4D21
		db	0FEh,000h,000h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,000h,000h,004h,000h
		dw	offset DGROUP:DATA_4D21
		db	0FEh,000h,000h,0C1h,003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,001h,000h,005h,000h
		dw	offset DGROUP:DATA_4D21
		db	0FEh,000h,010h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,000h,000h,004h,000h
		dw	offset DGROUP:DATA_4D21
		db	0FEh,000h,010h,0C1h,003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,001h,000h,005h,000h
		dw	offset DGROUP:DATA_4D25
		db	003h,000h,012h,000h,003h,000h,004h,004h,000h,000h,000h,000h
		db	0DEh,0C1h,0D8h,0C0h,0D8h,000h
		dw	offset DGROUP:DATA_4D25
		db	003h,000h,012h,000h,003h,000h,005h,005h,000h,000h,000h,000h
		db	0DEh,0C1h,0D8h,0C0h,0DCh,000h
		dw	offset DGROUP:DATA_4D25
		db	003h,000h,012h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0C1h,0D8h,0C0h,0DCh,000h
		dw	offset DGROUP:DATA_4D2A
		db	0FEh,000h,010h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,010h,000h,014h,000h
		dw	offset DGROUP:DATA_4D2A
		db	0FEh,000h,010h,0C1h,003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,011h,000h,015h,000h
		dw	offset DGROUP:DATA_4D2E
		db	0FEh,000h,000h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,'(',000h,',',000h
		dw	offset DGROUP:DATA_4D2E
		db	0FEh,000h,000h,0C1h,003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,')',000h,'-',000h
		dw	offset DGROUP:DATA_4D2E
		db	0FEh,000h,000h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,'(',000h,',',000h
		dw	offset DGROUP:DATA_4D2E
		db	0FEh,000h,000h,0C1h,003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,')',000h,'-',000h
		dw	offset DGROUP:DATA_4D32
		db	003h,000h,002h,000h,003h,000h,004h,004h,000h,000h,000h,000h
		db	0DEh,0E9h,0D8h,0E0h,0D8h,' '
		dw	offset DGROUP:DATA_4D32
		db	003h,000h,002h,000h,003h,000h,005h,005h,000h,000h,000h,000h
		db	0DEh,0E9h,0D8h,0E0h,0DCh,' '
		dw	offset DGROUP:DATA_4D32
		db	003h,000h,002h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0E9h,0D8h,0E0h,0DCh,' '
		dw	offset DGROUP:DATA_4D37
		db	003h,000h,002h,000h,003h,000h,004h,004h,000h,000h,000h,000h
		db	0DEh,0E1h,0D8h,0E8h,0D8h,'('
		dw	offset DGROUP:DATA_4D37
		db	003h,000h,002h,000h,003h,000h,005h,005h,000h,000h,000h,000h
		db	0DEh,0E1h,0D8h,0E8h,0DCh,'('
		dw	offset DGROUP:DATA_4D37
		db	003h,000h,002h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0E1h,0D8h,0E8h,0DCh,'('
		dw	offset DGROUP:DATA_4D3D
		db	0FEh,000h,000h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,018h,000h,01Ch,000h
		dw	offset DGROUP:DATA_4D3D
		db	0FEh,000h,000h,0C1h,003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,019h,000h,01Dh,000h
		dw	offset DGROUP:DATA_4D41
		db	002h,000h,010h,000h,003h,000h,001h,001h,001h,01Bh,001h,000h
		db	0F6h,000h,'(',000h,000h,000h
		dw	offset DGROUP:DATA_4D41
		db	002h,000h,010h,000h,003h,000h,002h,002h,009h,019h,009h,001h
		db	000h,000h,'(',000h,000h,000h
		dw	offset DGROUP:DATA_4D46
		db	003h,000h,012h,000h,003h,000h,004h,004h,000h,000h,000h,000h
		db	0DEh,0C9h,0D8h,0C8h,0D8h,008h
		dw	offset DGROUP:DATA_4D46
		db	003h,000h,012h,000h,003h,000h,005h,005h,000h,000h,000h,000h
		db	0DEh,0C9h,0D8h,0C8h,0DCh,008h
		dw	offset DGROUP:DATA_4D46
		db	003h,000h,012h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0C9h,0D8h,0C8h,0DCh,008h
		dw	offset DGROUP:DATA_4D4B
		db	002h,000h,000h,000h,003h,000h,001h,001h,009h,01Ch,001h,000h
		db	0F6h,000h,'8',000h,000h,000h
		dw	offset DGROUP:DATA_4D4B
		db	002h,000h,000h,000h,003h,000h,002h,002h,009h,01Ah,009h,001h
		db	0F7h,000h,'8',000h,000h,000h
		dw	offset DGROUP:DATA_4D50
		db	003h,000h,002h,000h,003h,000h,004h,004h,000h,000h,000h,000h
		db	0DEh,0F9h,0D8h,0F0h,0D8h,'0'
		dw	offset DGROUP:DATA_4D50
		db	003h,000h,002h,000h,003h,000h,005h,005h,000h,000h,000h,000h
		db	0DEh,0F9h,0D8h,0F0h,0DCh,'0'
		dw	offset DGROUP:DATA_4D50
		db	003h,000h,002h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0F9h,0D8h,0F0h,0DCh,'0'
		dw	offset DGROUP:DATA_4D55
		db	003h,000h,002h,000h,003h,000h,004h,004h,000h,000h,000h,000h
		db	0DEh,0F1h,0D8h,0F8h,0D8h,'8'
		dw	offset DGROUP:DATA_4D55
		db	003h,000h,002h,000h,003h,000h,005h,005h,000h,000h,000h,000h
		db	0DEh,0F1h,0D8h,0F8h,0DCh,'8'
		dw	offset DGROUP:DATA_4D55
		db	003h,000h,002h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0F1h,0D8h,0F8h,0DCh,'8'
		dw	offset DGROUP:DATA_4D4C
		db	002h,000h,000h,000h,003h,000h,001h,001h,009h,01Ch,009h,001h
		db	0F6h,000h,'0',000h,000h,000h
		dw	offset DGROUP:DATA_4D4C
		db	002h,000h,000h,000h,003h,000h,002h,002h,009h,01Ah,009h,001h
		db	0F7h,000h,'0',000h,000h,000h
		dw	offset DGROUP:DATA_4D4C
		db	002h,000h,000h,000h,003h,000h,001h,001h,009h,01Ch,001h,001h
		db	0F6h,000h,'0',000h,000h,000h
		dw	offset DGROUP:DATA_4D4C
		db	002h,000h,000h,000h,003h,000h,002h,002h,009h,01Ah,00Bh,002h
		db	0F7h,000h,'0',000h,000h,000h
		dw	offset DGROUP:DATA_4D4B
		db	002h,000h,000h,000h,003h,000h,001h,001h,009h,01Ch,001h,000h
		db	0F6h,000h,'8',000h,000h,000h
		dw	offset DGROUP:DATA_4D4B
		db	002h,000h,000h,000h,003h,000h,002h,002h,009h,01Ah,00Bh,002h
		db	0F7h,000h,'8',000h,000h,000h
		dw	offset DGROUP:DATA_4D5B
		db	0FEh,000h,000h,001h,003h,000h,001h,001h,01Eh,007h,00Ch,000h
		db	000h,000h,000h,000h,' ',000h
		dw	offset DGROUP:DATA_4D5B
		db	0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h
		db	000h,000h,001h,000h,' ',000h
		dw	offset DGROUP:DATA_4D5F
		db	0FEh,000h,000h,001h,003h,000h,001h,001h,01Eh,007h,00Ch,000h
		db	000h,000h,000h,000h,'(',000h
		dw	offset DGROUP:DATA_4D5F
		db	0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h
		db	000h,000h,001h,000h,'(',000h
		dw	offset DGROUP:DATA_4D63
		db	0FEh,000h,000h,001h,003h,000h,001h,001h,01Eh,007h,00Ch,000h
		db	000h,000h,000h,000h,'8',000h
		dw	offset DGROUP:DATA_4D63
		db	0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h
		db	000h,000h,001h,000h,'8',000h
		dw	offset DGROUP:DATA_4D67
		db	0FEh,000h,010h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,' ',000h,'$',000h
		dw	offset DGROUP:DATA_4D67
		db	0FEh,000h,010h,'A',003h,000h,002h,002h,00Ah,00Ah,00Ah,000h,000h
		db	000h,'!',000h,'%',000h
		dw	offset DGROUP:DATA_4D6B
		db	0FEh,000h,010h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,008h,000h,00Ch,000h
		dw	offset DGROUP:DATA_4D6B
		db	0FEh,000h,010h,'A',003h,000h,002h,002h,00Ah,00Ah,00Ah,000h,000h
		db	000h,009h,000h,00Dh,000h
		dw	offset DGROUP:DATA_4D6E
		db	0FEh,000h,010h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,'0',000h,'4',000h
		dw	offset DGROUP:DATA_4D6E
		db	0FEh,000h,010h,'A',003h,000h,002h,002h,00Ah,00Ah,00Ah,000h,000h
		db	000h,'1',000h,'5',000h
		dw	offset DGROUP:DATA_4D72
		db	002h,000h,000h,001h,003h,000h,001h,001h,00Ch,000h,00Ch,000h
		db	0F6h,000h,018h,000h,000h,000h
		dw	offset DGROUP:DATA_4D72
		db	002h,000h,000h,001h,003h,000h,002h,002h,00Ah,000h,00Ah,000h
		db	0F7h,000h,018h,000h,000h,000h
		dw	offset DGROUP:DATA_4D76
		db	003h,000h,002h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0D9h,0E0h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4D7B
		db	0FEh,000h,000h,001h,003h,000h,001h,001h,00Ch,000h,00Ch,000h
		db	0F6h,000h,010h,000h,000h,000h
		dw	offset DGROUP:DATA_4D7B
		db	0FEh,000h,000h,001h,003h,000h,002h,002h,00Ah,000h,00Ah,000h
		db	0F7h,000h,010h,000h,000h,000h
		dw	offset DGROUP:DATA_4D7F
		db	0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h
		db	000h,000h,001h,000h,018h,000h
		dw	offset DGROUP:DATA_4D83
		db	0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h
		db	000h,000h,001h,000h,010h,000h
		dw	offset DGROUP:DATA_4D87
		db	002h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4D8D
		db	0FFh,000h,000h,001h,003h,000h,001h,001h,00Ch,000h,00Ch,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4D8D
		db	0FFh,000h,000h,001h,003h,000h,002h,002h,00Ah,000h,00Ah,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4D91
		db	0FFh,000h,000h,001h,003h,000h,001h,001h,00Ch,000h,00Ch,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4D91
		db	0FFh,000h,000h,001h,003h,000h,002h,002h,00Ah,000h,00Ah,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4D95
		db	003h,000h,002h,000h,000h,000h,004h,002h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DFh,000h
		dw	offset DGROUP:DATA_4D95
		db	003h,000h,002h,000h,000h,000h,005h,002h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DBh,000h
		dw	offset DGROUP:DATA_4D95
		db	003h,000h,002h,000h,000h,000h,006h,005h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DFh,'('
		dw	offset DGROUP:DATA_4D9A
		db	003h,000h,006h,000h,003h,000h,002h,004h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DFh,018h
		dw	offset DGROUP:DATA_4D9A
		db	003h,000h,006h,000h,003h,000h,003h,005h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DBh,018h
		dw	offset DGROUP:DATA_4D9A
		db	003h,000h,006h,000h,003h,000h,005h,006h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DFh,'8'
		dw	offset DGROUP:DATA_4DA0
		db	003h,000h,006h,000h,003h,000h,002h,002h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DFh,010h
		dw	offset DGROUP:DATA_4DA0
		db	003h,000h,006h,000h,003h,000h,003h,003h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DBh,018h
		dw	offset DGROUP:DATA_4DA0
		db	003h,000h,006h,000h,003h,000h,005h,005h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DA5
		db	003h,000h,002h,000h,000h,000h,004h,004h,000h,000h,000h,000h
		db	000h,000h,0D9h,0C0h,0D9h,000h
		dw	offset DGROUP:DATA_4DA5
		db	003h,000h,002h,000h,000h,000h,005h,005h,000h,000h,000h,000h
		db	000h,000h,0D9h,0C0h,0DDh,000h
		dw	offset DGROUP:DATA_4DA5
		db	003h,000h,002h,000h,000h,000h,006h,006h,000h,000h,000h,000h
		db	000h,000h,0D9h,0C0h,0DBh,'('
		dw	offset DGROUP:DATA_4DA9
		db	003h,000h,006h,000h,000h,000h,004h,004h,000h,000h,000h,000h
		db	000h,000h,0DDh,0D0h,0D9h,010h
		dw	offset DGROUP:DATA_4DA9
		db	003h,000h,006h,000h,000h,000h,005h,005h,000h,000h,000h,000h
		db	000h,000h,0DDh,0D0h,0DDh,010h
		dw	offset DGROUP:DATA_4DAD
		db	003h,000h,006h,000h,000h,000h,004h,004h,000h,000h,000h,000h
		db	000h,000h,0DDh,0D8h,0D9h,018h
		dw	offset DGROUP:DATA_4DAD
		db	003h,000h,006h,000h,000h,000h,005h,005h,000h,000h,000h,000h
		db	000h,000h,0DDh,0D8h,0DDh,018h
		dw	offset DGROUP:DATA_4DAD
		db	003h,000h,006h,000h,000h,000h,006h,006h,000h,000h,000h,000h
		db	000h,000h,0DDh,0D8h,0DBh,'8',000h,000h,000h,000h,000h,000h,003h
		db	000h,000h,000h,009h,000h,009h,001h,000h,000h,000h,000h,000h
		db	000h
		dw	offset DGROUP:DATA_4DB2
		db	002h,000h,000h,'@',000h,000h,002h,002h,00Bh,001h,000h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DB2
		db	002h,000h,000h,'@',000h,000h,002h,002h,00Bh,009h,000h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DB6
		db	002h,000h,000h,'@',000h,000h,002h,002h,001h,00Bh,001h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DB6
		db	002h,000h,000h,'@',000h,000h,002h,002h,009h,00Bh,009h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DB9
		db	002h,000h,008h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DBD
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,00Ah,000h
		db	09Ch,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DC3
		db	002h,000h,000h,004h,004h,000h,002h,002h,00Ah,000h,009h,000h
		db	0FFh,000h,010h,000h,000h,000h
		dw	offset DGROUP:DATA_4DC3
		db	002h,000h,000h,004h,004h,000h,002h,002h,010h,010h,009h,000h
		db	0FFh,000h,018h,000h,000h,000h
		dw	offset DGROUP:DATA_4DC3
		db	001h,000h,009h,004h,004h,000h,002h,000h,000h,000h,009h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DC3
		db	003h,000h,009h,004h,004h,000h,002h,000h,000h,000h,009h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DC8
		db	002h,000h,008h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DCB
		db	001h,000h,008h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DC8
		db	002h,000h,009h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DC8
		db	002h,000h,009h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	003h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h
		dw	offset DGROUP:DATA_4DCE
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0C9h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DD4
		db	0FFh,000h,000h,000h,000h,000h,002h,002h,000h,000h,010h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DD8
		db	0FEh,000h,'@@',004h,000h,001h,001h,00Ch,00Ch,000h,000h,000h
		db	000h,'8',000h,'<',000h
		dw	offset DGROUP:DATA_4DD8
		db	0FEh,000h,'@',0C0h,004h,000h,002h,002h,00Ah,00Ah,000h,000h,000h
		db	000h,'9',000h,'=',000h
		dw	offset DGROUP:DATA_4DDC
		db	003h,000h,002h,000h,004h,000h,004h,004h,000h,000h,000h,000h
		db	0DEh,0D9h,0D8h,0D8h,0D8h,018h
		dw	offset DGROUP:DATA_4DDC
		db	003h,000h,002h,000h,004h,000h,005h,005h,000h,000h,000h,000h
		db	0DEh,0D9h,0D8h,0D8h,0DCh,018h
		dw	offset DGROUP:DATA_4DDC
		db	003h,000h,002h,000h,004h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0D9h,0D8h,0D8h,0DCh,018h
		dw	offset DGROUP:DATA_4DE2
		db	0FEh,000h,'@@',004h,000h,001h,001h,00Ch,00Ch,000h,000h,000h
		db	000h,084h,000h,0A8h,000h
		dw	offset DGROUP:DATA_4DE2
		db	0FEh,000h,'@@',004h,000h,002h,002h,00Ah,00Ah,000h,000h,000h
		db	000h,085h,000h,0A9h,000h
		dw	offset DGROUP:DATA_4DE7
		db	003h,000h,002h,000h,004h,000h,004h,004h,000h,000h,000h,000h
		db	0D9h,0E4h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DE7
		db	003h,000h,002h,000h,004h,000h,005h,005h,000h,000h,000h,000h
		db	0D9h,0E4h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DE7
		db	003h,000h,002h,000h,004h,000h,006h,006h,000h,000h,000h,000h
		db	0D9h,0E4h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DEC
		db	003h,000h,002h,000h,000h,000h,004h,000h,000h,000h,000h,000h
		db	0D9h,0EEh,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DF1
		db	003h,000h,002h,000h,000h,000h,004h,000h,000h,000h,000h,000h
		db	0D9h,0E8h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DA5
		db	003h,000h,002h,000h,000h,000h,006h,006h,000h,000h,000h,000h
		db	000h,000h,0D9h,0C0h,000h,000h
		dw	offset DGROUP:DATA_4DF6
		db	003h,000h,002h,000h,000h,000h,006h,006h,000h,000h,000h,000h
		db	0DDh,0C0h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DFC
		db	003h,000h,002h,000h,000h,000h,006h,006h,000h,000h,000h,000h
		db	0D9h,0F6h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E03
		db	003h,000h,002h,000h,000h,000h,002h,002h,000h,000h,000h,000h
		db	000h,000h,0DFh,0E0h,0DDh,'8'
		dw	offset DGROUP:DATA_4E09
		db	002h,000h,002h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0DDh,0D8h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E14
		db	002h,000h,002h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0D9h,0C9h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E1F
		db	004h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0C8h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E25
		db	0FFh,000h,'@@',000h,000h,000h,001h,00Ch,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E25
		db	0FFh,000h,'@@',000h,000h,000h,002h,00Ah,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E2A
		db	002h,000h,000h,000h,003h,000h,002h,002h,000h,000h,00Ah,000h
		db	08Dh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E2E
		db	002h,000h,000h,000h,000h,000h,002h,003h,000h,000h,000h,000h
		db	0C4h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,000h,'@',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,000h,'@',003h,000h,002h,002h,00Ah,00Ah,010h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,000h,'A',003h,000h,002h,002h,010h,010h,010h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E36
		db	0FEh,000h,000h,000h,003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,085h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,004h,'@',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,004h,'@',003h,000h,002h,002h,010h,010h,010h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,004h,'@',003h,000h,003h,003h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,004h,000h,003h,000h,004h,004h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,004h,000h,003h,000h,005h,005h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	0FEh,000h,004h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E3B
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,0CAh,000h,0CBh,000h
		dw	offset DGROUP:DATA_4E3B
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,0C2h,000h,0C3h,000h
		dw	offset DGROUP:DATA_4E3F
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0CFh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4DC8
		db	002h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4D22
		db	004h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E44
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0FAh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E48
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0FBh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E4C
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,009h,000h
		db	09Fh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E51
		db	001h,000h,000h,000h,000h,000h,000h,000h,002h,000h,009h,000h
		db	09Eh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E32
		db	001h,000h,000h,001h,003h,000h,002h,001h,00Ch,000h,01Fh,000h
		db	098h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E56
		db	001h,000h,000h,001h,003h,000h,002h,001h,001h,000h,009h,000h
		db	098h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E5A
		db	001h,000h,000h,001h,003h,000h,003h,002h,009h,000h,009h,001h
		db	099h,000h,000h,000h,000h,000h,000h,000h,000h,000h,008h,000h
		db	004h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,008h,000h,004h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,008h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,008h,000h
		db	000h,000h,000h,000h,000h,000h,000h,005h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,008h,' ',004h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,008h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,002h,000h,000h
		db	000h,006h,006h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,002h,000h,004h,000h,006h,006h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,' ',004h,000h,000h,002h,009h,00Bh,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,000h
		db	002h,00Dh,00Fh,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,' ',004h,000h,000h,002h,009h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h
		db	000h,000h,002h,00Bh,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,' ',004h,000h,000h,002h,00Fh,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,' ',004h,000h,000h,001h,001h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,000h,001h
		db	003h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,' ',004h,000h,000h,001h,005h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h
		db	000h,001h,007h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,' ',004h,000h,000h,002h,00Dh,015h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	' ',004h,000h,000h,002h,011h,015h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,000h,002h,012h
		db	015h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,' ',004h,000h,000h,002h,012h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,002h
		db	000h,000h,000h,009h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,' ',004h,000h,002h,000h,000h,000h,00Bh,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h
		db	000h,002h,000h,000h,000h,00Fh,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,' ',004h,000h,002h,000h,000h,000h
		db	00Dh,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,' ',004h,000h,002h,000h,000h,000h,012h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,002h,000h
		db	000h,000h,015h,000h,000h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E5E
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0F3h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E62
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0F3h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E67
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0F2h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E6D
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0AEh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E73
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0A4h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E79
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0A5h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E7F
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0A6h,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E85
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0AAh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E8B
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0ABh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E91
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0FDh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E95
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0FCh,000h,000h,000h,000h,000h
		dw	offset DGROUP:DATA_4E99
		db	0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h
		db	000h,000h,001h,000h,000h,000h
		dw	offset DGROUP:DATA_4E9D
		db	0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h
		db	000h,000h,001h,000h,008h,000h
		dw	offset DGROUP:DATA_4EA1
		db	003h,000h,002h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0D9h,0E1h,000h,000h,000h,000h
REG_CLASS_MASK_TABLE	label	byte
		db	000h,000h,001h,000h,002h,000h,004h,000h,008h,000h,010h,000h
		db	' ',000h,'@',000h,080h,000h,001h,000h,'U',007h,004h,000h,0FFh
		db	000h,010h,000h,010h,003h,'@',000h,'U',0FFh,000h,001h,000h,002h
		db	000h,004h,000h,008h,000h,010h,000h,' ',000h,'@',000h,080h,'T'
		db	007h,'P',007h,0FCh,000h,0F0h,000h,015h,007h,'?',000h,'U',000h
		db	000h,003h
REG_CLASS_IS_WORD	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h,001h
		db	000h,001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,001h
		db	001h,001h,001h,000h,000h,001h,000h,001h,001h,000h
REGISTER_MASK_TABLE	label	byte
		db	000h,000h,004h,000h,001h,000h,'U',010h,001h,000h,010h,000h
OPERAND_BASE_BY_KIND	label	byte
		db	000h,00Fh,009h,000h,000h,00Fh,00Fh,00Fh,01Eh,027h,'16BDFJLN'
		db	09Ah,01Eh,027h,'16BDFJLN',000h,000h,000h,000h,000h,000h,01Eh
		db	027h,000h,000h,000h,000h,000h,000h,000h,027h,01Eh,'PS',000h
		db	015h,000h,000h,000h,000h,000h
LEAF_OPCODE_KIND_OFFSET	label	byte
		db	000h,000h,000h,001h,001h,001h,001h,002h,002h,003h,004h,005h
		db	001h,001h,001h,002h,002h,000h,001h,001h,001h,001h
OPER_OPCODE_KIND_OFFSET	label	byte
		db	000h,000h,000h,001h,001h,001h,001h,001h,001h,002h,003h,004h
		db	001h,001h,001h,001h,001h,000h,001h,001h,001h,001h,'nop',000h
DATA_4D21	label	byte
		db	'a'
DATA_4D22	label	byte
		db	'dd',000h
DATA_4D25	label	byte
		db	'FADD',000h
DATA_4D2A	label	byte
		db	'adc',000h
DATA_4D2E	label	byte
		db	'sub',000h
DATA_4D32	label	byte
		db	'FSUB',000h
DATA_4D37	label	byte
		db	'FSUBR',000h
DATA_4D3D	label	byte
		db	'sbb',000h
DATA_4D41	label	byte
		db	'imul',000h
DATA_4D46	label	byte
		db	'FMUL',000h
DATA_4D4B	label	byte
		db	'i'
DATA_4D4C	label	byte
		db	'div',000h
DATA_4D50	label	byte
		db	'FDIV',000h
DATA_4D55	label	byte
		db	'FDIVR',000h
DATA_4D5B	label	byte
		db	'shl',000h
DATA_4D5F	label	byte
		db	'shr',000h
DATA_4D63	label	byte
		db	'sar',000h
DATA_4D67	label	byte
		db	'and',000h
DATA_4D6B	label	byte
		db	'or',000h
DATA_4D6E	label	byte
		db	'xor',000h
DATA_4D72	label	byte
		db	'neg',000h
DATA_4D76	label	byte
		db	'FCHS',000h
DATA_4D7B	label	byte
		db	'not',000h
DATA_4D7F	label	byte
		db	'rcr',000h
DATA_4D83	label	byte
		db	'rcl',000h
DATA_4D87	label	byte
		db	'FWAIT',000h
DATA_4D8D	label	byte
		db	'inc',000h
DATA_4D91	label	byte
		db	'dec',000h
DATA_4D95	label	byte
		db	'FILD',000h
DATA_4D9A	label	byte
		db	'FISTP',000h
DATA_4DA0	label	byte
		db	'FIST',000h
DATA_4DA5	label	byte
		db	'FLD',000h
DATA_4DA9	label	byte
		db	'FST',000h
DATA_4DAD	label	byte
		db	'FSTP',000h
DATA_4DB2	label	byte
		db	'out',000h
DATA_4DB6	label	byte
		db	'in',000h
DATA_4DB9	label	byte
		db	'int',000h
DATA_4DBD	label	byte
		db	'pushf',000h
DATA_4DC3	label	byte
		db	'call',000h
DATA_4DC8	label	byte
		db	'dw',000h
DATA_4DCB	label	byte
		db	'db',000h
DATA_4DCE	label	byte
		db	'leave',000h
DATA_4DD4	label	byte
		db	'pop',000h
DATA_4DD8	label	byte
		db	'cmp',000h
DATA_4DDC	label	byte
		db	'FCOMP',000h
DATA_4DE2	label	byte
		db	'test',000h
DATA_4DE7	label	byte
		db	'FTST',000h
DATA_4DEC	label	byte
		db	'FLDZ',000h
DATA_4DF1	label	byte
		db	'FLD1',000h
DATA_4DF6	label	byte
		db	'FFREE',000h
DATA_4DFC	label	byte
		db	'FDECSP',000h
DATA_4E03	label	byte
		db	'FSTSW',000h
DATA_4E09	label	byte
		db	'FSTP',009h,'st(0)',000h
DATA_4E14	label	byte
		db	'FXCH',009h,'st(1)',000h
DATA_4E1F	label	byte
		db	'enter',000h
DATA_4E25	label	byte
		db	'push',000h
DATA_4E2A	label	byte
		db	'lea',000h
DATA_4E2E	label	byte
		db	'les',000h
DATA_4E32	label	byte
		db	'mov',000h
DATA_4E36	label	byte
		db	'xchg',000h
DATA_4E3B	label	byte
		db	'ret',000h
DATA_4E3F	label	byte
		db	'iret',000h
DATA_4E44	label	byte
		db	'cli',000h
DATA_4E48	label	byte
		db	'sti',000h
DATA_4E4C	label	byte
		db	'lahf',000h
DATA_4E51	label	byte
		db	'sahf',000h
DATA_4E56	label	byte
		db	'cbw',000h
DATA_4E5A	label	byte
		db	'cwd',000h
DATA_4E5E	label	byte
		db	'rep',000h
DATA_4E62	label	byte
		db	'repz',000h
DATA_4E67	label	byte
		db	'repnz',000h
DATA_4E6D	label	byte
		db	'scasb',000h
DATA_4E73	label	byte
		db	'movsb',000h
DATA_4E79	label	byte
		db	'movsw',000h
DATA_4E7F	label	byte
		db	'cmpsb',000h
DATA_4E85	label	byte
		db	'stosb',000h
DATA_4E8B	label	byte
		db	'stosw',000h
DATA_4E91	label	byte
		db	'std',000h
DATA_4E95	label	byte
		db	'cld',000h
DATA_4E99	label	byte
		db	'rol',000h
DATA_4E9D	label	byte
		db	'ror',000h
DATA_4EA1	label	byte
		db	'FABS'
REGISTER_NEED_TABLE	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,001h,001h
		db	001h,001h,001h,001h,002h,002h,001h,001h,001h,001h,001h,001h
		db	002h,002h,002h,001h,001h,001h,001h,001h,001h,002h,002h,002h
		db	002h,005h,005h,001h,001h,001h,001h,002h,002h,005h,005h,002h
		db	001h,001h,001h,002h,005h,005h,005h,005h,005h,005h,005h,005h
		db	005h,005h,005h,005h,005h,005h,005h,005h,005h,005h,005h,005h
		db	005h,000h
OPERATOR_CLASS_TABLE	label	byte
		db	000h,000h,000h,000h,000h,000h,000h,001h,001h,002h,002h,002h
		db	002h
OPERATOR_HELPER_NAME_TABLE	label	byte
		db	002h,001h,001h,001h,001h,001h,001h,002h,002h,002h,002h,002h
UNSIGNED_COMPARE_JUMP_KIND	label	byte
		db	001h,001h,001h,001h,001h,001h
SIGNED_COMPARE_JUMP_KIND	label	byte
		db	001h,001h,001h,001h,001h,000h,001h,001h,001h,001h,000h,000h
		db	001h,001h,001h,001h,001h,001h,001h,001h,001h,001h,003h,00Ah
		db	00Bh,005h,004h,009h,008h,00Ah,00Bh,003h,002h,007h,006h,000h
		dw	offset DGROUP:DATA_4F8D
		dw	offset DGROUP:DATA_4F8D
		dw	offset DGROUP:DATA_4F94
		dw	offset DGROUP:DATA_4F9A
		dw	offset DGROUP:DATA_4FA1
		dw	offset DGROUP:DATA_4FA7
		dw	offset DGROUP:DATA_4FAE
		dw	offset DGROUP:DATA_4FAE
		dw	offset DGROUP:DATA_4FB5
		dw	offset DGROUP:DATA_4FBC
STR_PCMP	label	byte
		db	'pcmp@',000h
STR_TEXT	label	byte
		db	'_TEXT',000h
STR_STKLEN_2	label	byte
		db	'_stklen',000h
STR_BRKLVL	label	byte
		db	'__brklvl',000h
STR_OVERFLOW	label	byte
		db	'overflow@',000h
STR_SPUSH	label	byte
		db	'spush@',000h
STR_SCOPY	label	byte
		db	'scopy@',000h
STR_N	label	byte
		db	'N_',000h
STR_F	label	byte
		db	'F_',000h
DATA_4F8D	label	byte
		db	'lxmul@',000h
DATA_4F94	label	byte
		db	'ldiv@',000h
DATA_4F9A	label	byte
		db	'ludiv@',000h
DATA_4FA1	label	byte
		db	'lmod@',000h
DATA_4FA7	label	byte
		db	'lumod@',000h
DATA_4FAE	label	byte
		db	'lxlsh@',000h
DATA_4FB5	label	byte
		db	'lxrsh@',000h
DATA_4FBC	label	byte
		db	'lxursh@',000h
STR_PDEA	label	byte
		db	'pdea@',000h
STR_PINA	label	byte
		db	'pina@',000h
REGISTER_ARGUMENT_LOAD_OPS	label	byte
		db	000h,0B6h,0B7h,0B5h,0B8h,000h,0B9h,0BAh,0BBh,0BCh
REGISTER_ARGUMENT_MASKS	label	byte
		db	001h,000h,004h,000h,010h,000h,'@',000h
EVAL_STACK_TOP	label	byte
		db	0FFh,0FFh
EVAL_STACK_MAX	label	byte
		db	0FFh,0FFh
EVAL_STACK_SPILLED	label	byte
		db	0FFh,0FFh
POOLED_NODE_TOP	label	byte
		db	0FFh,0FFh
SCRATCH_TEMP_VARIABLE	label	byte
		db	000h,000h
JUMP_KIND_REMAP_TABLE	label	byte
		db	000h,0FFh,0FFh,0FFh,005h,004h,0FFh,0FFh,009h,008h,00Ah,00Bh
		db	0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh,0FFh
		db	0FFh,000h
STR_SLXMUL	label	byte
		db	008h,'Plxmul@',000h,000h
REG_MASK_ES	label	byte
		db	000h,010h
REG_MASK_BX_SI_DI	label	byte
		db	010h,003h
REG_MASK_SI_DI	label	byte
		db	000h,003h
REG_MASK_CX	label	byte
		db	'@',000h
REG_MASK_HIGH_BYTES	label	byte
		db	0AAh,000h
REG_MASK_LOW_BYTES	label	byte
		db	'U',000h
SWITCH_BIT_200_FLAG	label	byte
		db	000h,000h
JUMP_MNEMONIC_TEXT	label	byte
		db	000h,000h
		dw	offset DGROUP:DATA_5066
		dw	offset DGROUP:DATA_506A
		dw	offset DGROUP:DATA_506D
		dw	offset DGROUP:DATA_5070
		dw	offset DGROUP:DATA_5073
		dw	offset DGROUP:DATA_5076
		dw	offset DGROUP:DATA_507A
		dw	offset DGROUP:DATA_507E
		dw	offset DGROUP:DATA_5082
		dw	offset DGROUP:DATA_5086
		dw	offset DGROUP:DATA_5089
		dw	offset DGROUP:DATA_508D
		dw	offset DGROUP:DATA_5090
		dw	offset DGROUP:DATA_5094
		dw	offset DGROUP:DATA_5097
		dw	offset DGROUP:DATA_509B
		dw	offset DGROUP:DATA_509E
		dw	offset DGROUP:DATA_50A2
		dw	offset DGROUP:DATA_50A5
		dw	offset DGROUP:DATA_50A9
		dw	offset DGROUP:DATA_50AF
		dw	offset DGROUP:DATA_50B6
		dw	offset DGROUP:DATA_50BB
JUMP_OPCODE_BYTE	label	byte
		db	000h,0EBh,'|',07Fh,'rw~}vsturspqxyz{',0E1h,0E0h,0E3h,0E2h
DATA_5066	label	byte
		db	'jmp',000h
DATA_506A	label	byte
		db	'jl',000h
DATA_506D	label	byte
		db	'jg',000h
DATA_5070	label	byte
		db	'jb',000h
DATA_5073	label	byte
		db	'ja',000h
DATA_5076	label	byte
		db	'jle',000h
DATA_507A	label	byte
		db	'jge',000h
DATA_507E	label	byte
		db	'jbe',000h
DATA_5082	label	byte
		db	'jae',000h
DATA_5086	label	byte
		db	'je',000h
DATA_5089	label	byte
		db	'jne',000h
DATA_508D	label	byte
		db	'jc',000h
DATA_5090	label	byte
		db	'jnc',000h
DATA_5094	label	byte
		db	'jo',000h
DATA_5097	label	byte
		db	'jno',000h
DATA_509B	label	byte
		db	'js',000h
DATA_509E	label	byte
		db	'jns',000h
DATA_50A2	label	byte
		db	'jp',000h
DATA_50A5	label	byte
		db	'jnp',000h
DATA_50A9	label	byte
		db	'loopz',000h
DATA_50AF	label	byte
		db	'loopnz',000h
DATA_50B6	label	byte
		db	'jcxz',000h
DATA_50BB	label	byte
		db	'loop',000h
STR_COLON_CR_NL	label	byte
		db	':'
STR_ASM_STATEMENT_CRLF	label	byte
		db	00Dh,00Ah,000h
STR_DEBUG_L	label	byte
		db	009h,'?debug',009h,'L ',000h
STR_DW	label	byte
		db	'dw',009h,000h
STR_SHORT	label	byte
		db	'short ',000h
STR_NEAR_PTR	label	byte
		db	'near ptr ',000h
STR_FAR_PTR	label	byte
		db	'far ptr ',000h
STR_TAB_AT_AT	label	byte
		db	009h,'@@',000h
STR_JMP	label	byte
		db	009h,'jmp',009h,000h
STR_BP	label	byte
		db	'[bp',000h,000h
INVERTED_JUMP_KIND	label	byte
		db	001h,000h,000h,000h,007h,000h,006h,000h,009h,000h,008h,000h
		db	003h,000h,002h,000h,005h,000h,004h,000h,00Bh,000h,00Ah,000h
		db	00Dh,000h,00Ch,000h,00Fh,000h,00Eh,000h,011h,000h,010h,000h
		db	013h,000h,012h,000h
OBJ_OUTPUT_DEFAULT_HOOKS	label	byte
		dd	OBJ_WRITE_FILE_STAMP
		dd	SET_SYMBOL_AT_CURRENT_POS
		dd	ALIGN_SEGMENT_EVEN
		dd	SELECT_SEGMENT
		dd	RESERVE_BYTES
		dd	EMIT_DATA_BYTE
		dd	EMIT_WORD_RELOC
		dd	EMIT_DWORD_RELOC
		dd	OBJ_WRITE_MODULE
		dd	ADD_LINENUM_ENTRY
		dd	ENCODE_ASM_INSTRUCTION
		dd	INSERT_OFFSET_MARK_FRAGMENT
		dd	INSERT_NODE_MARK_FRAGMENT
		dd	EMIT_LOAD_DATA_SEGMENT
		dd	OBJ_NOP
		dd	DEFINE_ASM_LABEL
		dd	ADD_ASM_JUMP
		dd	ADD_JUMP_18_NEXT_FRAGMENT_ALT
		dd	DEFINE_LABEL_ENTRY
		dd	EMIT_SWITCH_JUMP
		dd	EMIT_CS_JMP_BX_DISP
		dd	EMIT_SWITCH_TABLE_LOAD
		dd	EMIT_PUSH_RETURN_ADDRESS
		dd	EMIT_THIS_ADJUST_THUNK
REGISTER_ENCODING_TABLE	label	byte
		db	000h,004h,002h,006h,003h,007h,001h,005h,006h,007h,005h,004h
STR_OBJ_3	label	byte
		db	'.obj',000h
STR_DGROUP_2	label	byte
		db	'DGROUP@',000h
STR_FIARQQ	label	byte
		db	'FIARQQ',000h
STR_FJARQQ	label	byte
		db	'FJARQQ',000h
STR_FIERQQ	label	byte
		db	'FIERQQ',000h
STR_FISRQQ	label	byte
		db	'FISRQQ',000h
STR_FJSRQQ	label	byte
		db	'FJSRQQ',000h
STR_FICRQQ	label	byte
		db	'FICRQQ',000h
STR_FJCRQQ	label	byte
		db	'FJCRQQ',000h
STR_FIDRQQ	label	byte
		db	'FIDRQQ',000h
STR_FIWRQQ	label	byte
		db	'FIWRQQ',000h
FIXUP_CODE_TABLE	label	byte
		db	0C4h,0C4h,000h,0C8h,000h,0C4h,084h,0CCh,0CCh,0C8h,0C8h,0C4h
		db	000h,000h,000h,000h,0C4h
STR_TC86_BORLAND_TURBO_C_2_0	label	byte
		db	'TC86 Borland Turbo C++ 1.01',000h,000h
ASM_TEXT_DEFAULT_HOOKS	label	byte
		dd	EMIT_DEPENDENCY_RECORD
		dd	EMIT_PROC_OR_LABEL
		dd	ALIGN_ASM_DATA_EVEN
		dd	EMIT_PROC_BEGIN
		dd	RESERVE_DATA_BYTES
		dd	EMIT_DB_DATA
		dd	EMIT_DW_ADDRESS
		dd	EMIT_DD_ADDRESS
		dd	EMIT_ASM_TRAILER
		dd	EMIT_ASM_LINE_MARK
		dd	EMIT_ASM_INSTRUCTION
		dd	EMIT_DEBUG_B_DIRECTIVE
		dd	EMIT_DEBUG_E_DIRECTIVE
		dd	EMIT_LOAD_DATA_SEGMENT_ASM
		dd	EMIT_PROC_ENDP
		dd	DEFINE_LABEL_ASM
		dd	ADD_JUMP_ASM
		dd	ADD_JUMP_18_NEXT_FRAGMENT
		dd	EMIT_LOCAL_LABEL
		dd	EMIT_SWITCH_JUMP_ASM
		dd	EMIT_CS_JMP_BX_DISP_ASM
		dd	EMIT_SWITCH_TABLE_LOAD_ASM
		dd	EMIT_PUSH_RETURN_ADDRESS_ASM
		dd	EMIT_THIS_ADJUST_THUNK_ASM
ASM_OPERAND_FORMAT_MAP	label	byte
		db	000h,001h,005h,007h,009h,00Ah,00Bh
STR_DEBUG_B	label	byte
		db	009h,'?debug',009h,'B'
STR_DB_LINE_CRLF	label	byte
		db	00Dh,00Ah,000h
STR_DEBUG_E	label	byte
		db	009h,'?debug',009h,'E',00Dh,00Ah,000h
STR_MOV_BX_SP	label	byte
		db	009h,'mov',009h,'bx,sp',00Dh,00Ah,000h
STR_ADD_SS_BX	label	byte
		db	009h,'add',009h,'ss:[bx+',000h
STR_RBRACKET_COMMA	label	byte
		db	'],',000h
STR_JMP_FAR_PTR	label	byte
		db	00Dh,00Ah,009h,'jmp',009h,'far ptr ',000h
STR_JMP_NEAR_PTR	label	byte
		db	00Dh,00Ah,009h,'jmp',009h,'near ptr ',000h
STR_ASM_2	label	byte
		db	'.asm',000h
STR_286	label	byte
		db	009h,'.286',00Dh,00Ah,000h
STR_287	label	byte
		db	009h,'.287',00Dh,00Ah,000h
STR_286P	label	byte
		db	009h,'.286p',00Dh,00Ah,000h
STR_IFNDEF_VERSION_DEBUG_MACRO_E	label	byte
		db	009h,'ifndef',009h,'??version',00Dh,00Ah,'?debug',009h,'macro'
		db	00Dh,00Ah,009h,'endm',00Dh,00Ah,'$comm',009h,'macro',009h,'name,dist,size,count'
		db	00Dh,00Ah,009h,'comm',009h,'dist name:BYTE:count*size',00Dh
		db	00Ah,009h,'endm',00Dh,00Ah,009h,'else',00Dh,00Ah,'$comm',009h
		db	'macro',009h,'name,dist,size,count',00Dh,00Ah,009h,'comm',009h
		db	'dist name[size]:BYTE:count',00Dh,00Ah,009h,'endm',00Dh,00Ah
		db	009h,'endif',00Dh,00Ah,009h,'?debug',009h,'S "',000h
STR_QUOTE_CR_NL	label	byte
		db	'"',00Dh,00Ah,000h
STR_GROUP	label	byte
		db	009h,'group',009h,000h
STR_ASSUME_CS_2	label	byte
		db	009h,'assume',009h,'cs:',000h
STR_DS	label	byte
		db	',ds:',000h
STR_D_LABEL_BYTE_D_W_LABEL_WORD	label	byte
		db	'd@',009h,'label',009h,'byte',00Dh,00Ah,'d@w',009h,'label',009h
		db	'word',00Dh,00Ah,000h
STR_B_LABEL_BYTE_B_W_LABEL_WORD	label	byte
		db	'b@',009h,'label',009h,'byte',00Dh,00Ah,'b@w',009h,'label',009h
		db	'word',00Dh,00Ah,000h
STR_DEBUG_C_E9	label	byte
		db	009h,'?debug',009h,'C E9',00Dh,00Ah,000h
STR_S_LABEL_BYTE	label	byte
		db	's@',009h,'label',009h,'byte',00Dh,00Ah,000h
STR_DB	label	byte
		db	009h,'db',009h,000h
STR_EXTRN_DGROUP_WORD	label	byte
		db	009h,'extrn',009h,'DGROUP@:word',00Dh,00Ah,000h
STR_EXTRN_TURBOFLOAT_WORD	label	byte
		db	009h,'extrn',009h,'__turboFloat:word',00Dh,00Ah,000h
STR_END_CRLF_EOF	label	byte
		db	009h,'end',00Dh,00Ah,01Ah,000h
STR_JMP_WORD_PTR_CS	label	byte
		db	009h,'jmp',009h,'word ptr cs:@',000h
STR_C_6	label	byte
		db	'@C',000h
STR_BX	label	byte
		db	'[bx]',00Dh,00Ah,000h
STR_MOV_BX_OFFSET	label	byte
		db	009h,'mov',009h,'bx,offset ',000h
STR_MOV	label	byte
		db	009h,'mov',009h,000h
STR_CS_DGROUP	label	byte
		db	',cs:DGROUP@',00Dh,00Ah,000h
STR_JMP_WORD_PTR_CS_BX	label	byte
		db	009h,'jmp',009h,'word ptr cs:[bx+',000h
STR_MOV_CX_OFFSET_7_PUSH	label	byte
		db	009h,'mov',009h,'cx,offset $+7',00Dh,00Ah,009h,'push',009h,'cx'
		db	00Dh,00Ah,000h
STR_PUSH_OFFSET_6	label	byte
		db	009h,'push',009h,'offset $+6',00Dh,00Ah,000h
STR_DEBUG_C_3	label	byte
		db	009h,'?debug',009h,'C ',000h
STR_DEBUG_C_4	label	byte
		db	'+',00Dh,00Ah,009h,'?debug',009h,'C ',000h
STR_PUSH_CS_CALL	label	byte
		db	'push',009h,'cs',00Dh,00Ah,009h,'call',009h,000h
STR_DB_0CBH	label	byte
		db	'db',009h,'0cbh',00Dh,00Ah,000h
STR_FCOMPP	label	byte
		db	'FCOMPP',00Dh,00Ah,000h
STR_P_ST	label	byte
		db	'P',009h,'st(',000h
STR_ST_0	label	byte
		db	'),st(0)',00Dh,00Ah,000h
STR_ST_0_ST	label	byte
		db	'st(0),st(',000h
STR_0	label	byte
		db	',0',00Dh,00Ah,000h
STR_AX_AX	label	byte
		db	'ax,ax,',000h
STR_RPAREN	label	byte
		db	')',000h
STR_SEG	label	byte
		db	'seg ',000h
STR_BYTE_2	label	byte
		db	'byte',000h
STR_QWORD	label	byte
		db	'qword',000h
STR_DWORD	label	byte
		db	'dword',000h
STR_TBYTE	label	byte
		db	'tbyte',000h
STR_FAR_5	label	byte
		db	'far',000h
STR_NEAR_6	label	byte
		db	'near',000h,000h
DEBUG_STATE	label	byte
		db	0FFh,0FFh
ASM_TYPE_NAME_TABLE	label	byte
		dw	offset DGROUP:DATA_55B6
		dw	offset DGROUP:DATA_55B6
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:DATA_55C0
		dw	offset DGROUP:DATA_55C6
		dw	offset DGROUP:DATA_55C6
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:DATA_55C0
		dw	offset DGROUP:DATA_55C0
		db	000h,000h
		dw	offset DGROUP:STR_FAR_2
		dw	offset DGROUP:STR_WORD
		dw	offset DGROUP:STR_WORD
		db	0BBh
STR_BYTE	label	byte
		db	'U'
DATA_55B6	label	byte
		db	'byte',000h
STR_WORD	label	byte
		db	'word',000h
DATA_55C0	label	byte
		db	'dword',000h
DATA_55C6	label	byte
		db	'qword',000h
STR_FAR_2	label	byte
		db	'far',000h
STR_SEGMENT	label	byte
		db	009h,'segment ',000h
STR_PARA	label	byte
		db	'para',000h
STR_PUBLIC	label	byte
		db	' public ',000h
STR_CRLF_3	label	byte
		db	00Dh,00Ah,000h
STR_SEGMENT_VIRTUAL	label	byte
		db	009h,'segment',009h,'virtual',00Dh,00Ah,000h
STR_DB_2	label	byte
		db	009h,'db',009h,000h
STR_DUP_0	label	byte
		db	' dup (0)',00Dh,00Ah,000h
STR_DUP	label	byte
		db	' dup (?)',00Dh,00Ah,000h
STR_ASSUME_CS	label	byte
		db	009h,'assume',009h,'cs:',000h
STR_PROC	label	byte
		db	009h,'proc',009h,000h
STR_NEAR_2	label	byte
		db	'near',000h
STR_LABEL	label	byte
		db	009h,'label',009h,000h
STR_ENDP	label	byte
		db	009h,'endp',00Dh,00Ah,000h
STR_DW_2	label	byte
		db	009h,'dw',009h,000h
STR_DD	label	byte
		db	009h,'dd',009h,000h
STR_C_5	label	byte
		db	'@C',000h
STR_LABEL_WORD	label	byte
		db	009h,'label',009h,'word',00Dh,00Ah,000h
STR_ENDS	label	byte
		db	009h,'ends',00Dh,00Ah,000h
INTRINSIC_TABLE	label	byte
		dw	offset DGROUP:DATA_56B4
		db	00Ch,000h,001h,000h,005h,000h,000h,000h
		dw	offset DGROUP:DATA_56BC
		db	005h,000h,001h,000h,005h,000h,000h,000h
		dw	offset DGROUP:DATA_56C4
		db	00Ch,000h,002h,000h,005h,002h,000h,000h
		dw	offset DGROUP:DATA_56D1
		db	002h,000h,001h,000h,005h,000h,000h,000h
		dw	offset DGROUP:DATA_56DD
		db	00Ch,000h,002h,000h,005h,006h,000h,000h
		dw	offset DGROUP:DATA_56EA
		db	006h,000h,001h,000h,005h,000h,000h,000h
		dw	offset DGROUP:STR_EMIT
		db	00Ch,000h,0FFh,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h
DATA_56B4	label	byte
		db	'__int__',000h
DATA_56BC	label	byte
		db	'__abs__',000h
DATA_56C4	label	byte
		db	'__outportb__',000h
DATA_56D1	label	byte
		db	'__inportb__',000h
DATA_56DD	label	byte
		db	'__outportw__',000h
DATA_56EA	label	byte
		db	'__inportw__',000h
STR_EMIT	label	byte
		db	'__emit__',000h,000h
POW10_SMALL	label	byte
		db	001h,000h,000h,000h,00Ah,000h,000h,000h,'d',000h,000h,000h,0E8h
		db	003h,000h,000h,010h,027h,000h,000h,0A0h,086h,001h,000h,'@B'
		db	00Fh,000h,080h,096h,098h,000h
POW10_LARGE	label	byte
		db	000h,000h,000h,000h,000h,' ',0BCh,0BEh,019h,'@',000h,000h,000h
		db	004h,0BFh,0C9h,01Bh,08Eh,'4@',09Eh,0B5h,'p+',0A8h,0ADh,0C5h
		db	09Dh,'i@',0D5h,0A6h,0CFh,0FFh,'I',01Fh,'x',0C2h,0D3h,'@',0E0h
		db	08Ch,0E9h,080h,0C9h,'G',0BAh,093h,0A8h,'A',08Eh,0DEh,0F9h,09Dh
		db	0FBh,0EBh,'~',0AAh,'QC',0C7h,091h,00Eh,0A6h,0AEh,0A0h,019h,0E3h
		db	0A3h,'F',017h,00Ch,'u',081h,086h,'uv',0C9h,'HM',0E5h,']=',0C5h
		db	'];',08Bh,09Eh,092h,'Z',09Bh,097h,' ',08Ah,002h,'R`',0C4h,'%u'
_CTYPE	label	byte
		db	000h
CTYPE_BY_CHAR	label	byte
		db	'         !!                     ',001h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,002h
		db	002h,002h,002h,002h,002h,002h,002h,002h,002h,000h,000h,000h
		db	000h,000h,000h,000h,014h,014h,014h,014h,014h,014h,004h,004h
		db	004h,004h,004h,004h,004h,004h,004h,004h,004h,004h,004h,004h
		db	004h,004h,004h,004h,004h,004h,000h,000h,000h,000h,000h,000h
		db	018h,018h,018h,018h,018h,018h,008h,008h,008h,008h,008h,008h
		db	008h,008h,008h,008h,008h,008h,008h,008h,008h,008h,008h,008h
		db	008h,008h,000h,000h,000h,000h,' ',000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h
LONG_MIN_DIGITS	label	byte
		db	'2147483648',000h,000h
SEARCH_PATH_NAME	label	byte
		db	'PATH',000h
SEARCH_SEPARATOR	label	byte
		db	'/',000h,000h
; END-OF-DATA (new initialised data goes here; --pad-at END tests it)
_DATA		ends
_BSS		segment word public 'BSS'
BSS_START	label	byte
		db	4 dup (?)
SAVED_INT18_VECTOR	label	byte
		db	4 dup (?)
SAVED_INT1B_VECTOR	label	byte
		db	4 dup (?)
CTRL_BREAK_SEEN	label	byte
		db	2 dup (?)
HEAP_SIZE_PARAS	label	byte
		db	2 dup (?)
HEAP_HOOK_CALLSITE	label	byte
		db	4 dup (?)
HANDLE_RING_NODES	label	byte
		db	512 dup (?)
HEAP_DEFAULT_OWNER_TAG	label	byte
		db	2 dup (?)
HEAP_STATUS	label	byte
		db	2 dup (?)
BCC_TREE_FLAG	label	byte
		db	2 dup (?)
PARAM_LIST_DEPTH	label	byte
		db	2 dup (?)
C26_SCOPE_STACK	label	byte
		db	8 dup (?)
RECORDING_TOKENS	label	byte
		db	2 dup (?)
VECTOR_VNEW_SYMBOL	label	byte
		db	2 dup (?)
INIT_RECORD_POOL_SEG	label	byte
		db	8 dup (?)
DIAG_NAME_BUFFER	label	byte
		db	2 dup (?)
BCC_DEBUG_NAME	label	byte
		db	514 dup (?)
VTABLE_ENTRY_PTR_TYPE	label	byte
		db	2 dup (?)
INT_TYPE_SIZE	label	byte
		db	2 dup (?)
PENDING_DEFINITION_LIST	label	byte
		db	2 dup (?)
PENDING_INIT_LIST	label	byte
		db	2 dup (?)
INLINE_OPTION_BLOCK_FLAG	label	byte
		db	2 dup (?)
MEMBER_PTR_CLASS_TYPE	label	byte
		db	2 dup (?)
BCC_TREE_SPECIAL	label	byte
		db	2 dup (?)
CURRENT_FUNCTION_TYPE	label	byte
		db	2 dup (?)
RETURN_FORM_SEEN	label	byte
		db	2 dup (?)
STMT_SCOPE_BLOCK	label	byte
		db	2 dup (?)
STRUCT_RETURN_PARAM	label	byte
		db	1 dup (?)
STMT_NO_GOTO_OR_LABEL_FLAG	label	byte
		db	1 dup (?)
LOOP_NEST_FACTOR	label	byte
		db	2 dup (?)
ENCLOSING_STATEMENT_KIND	label	byte
		db	2 dup (?)
STATEMENT_NEST_DEPTH	label	byte
		db	2 dup (?)
CURRENT_SWITCH	label	byte
		db	6 dup (?)
SWITCH_STATE_SCOPE	label	byte
		db	12 dup (?)
LOOP_CONTEXT	label	byte
		db	4 dup (?)
LOOP_BREAK_SCOPE	label	byte
		db	6 dup (?)
PENDING_GOTO_LIST	label	byte
		db	2 dup (?)
LABEL_LIST_HEAD	label	byte
		db	2 dup (?)
BLOCK_NEST_LEVEL	label	byte
		db	2 dup (?)
DECL_INIT_SERIAL	label	byte
		db	2 dup (?)
BCC_PARSE_BUFFER	label	byte
		db	2 dup (?)
CTOR_DTOR_MODE	label	byte
		db	2 dup (?)
CTOR_THIS_SYMBOL	label	byte
		db	2 dup (?)
CTOR_THIS_ASSIGNED	label	byte
		db	1 dup (?)
CTOR_CHECK_THIS_ASSIGN	label	byte
		db	1 dup (?)
PACKED_INIT_EXPR	label	byte
		db	2 dup (?)
FNBODY_WORD_A_SAVE	label	byte
		db	2 dup (?)
FNBODY_WORD_B_SAVE	label	byte
		db	2 dup (?)
CPP_BODY_END_LABEL	label	byte
		db	2 dup (?)
FUNCTION_DEF_POSITION	label	byte
		db	4 dup (?)
FUNCTION_DEF_LINE	label	byte
		db	2 dup (?)
CURRENT_SOURCE_FILE	label	byte
		db	2 dup (?)
STARTUP_BODY_ACTIVE	label	byte
		db	1 dup (?)
SAW_RETURN_WITH_VALUE	label	byte
		db	1 dup (?)
SAW_RETURN_WITHOUT_VALUE	label	byte
		db	1 dup (?)
PRAGMA_NORETVAL_PENDING	label	byte
		db	1 dup (?)
LOCAL_INIT_EXPR_LIST	label	byte
		db	2 dup (?)
VTABLE_CLASS_LIST	label	byte
		db	2 dup (?)
STRING_TOKEN_PENDING	label	byte
		db	2 dup (?)
VECTOR_APPLY_SYMBOL	label	byte
		db	2 dup (?)
VTABLE_NEAR_FUNC_MEMBER	label	byte
		db	2 dup (?)
VTABLE_FAR_FUNC_MEMBER	label	byte
		db	2 dup (?)
TOKEN_RECORD_STREAM	label	byte
		db	2 dup (?)
NEAR_PURE_ERROR_SYMBOL	label	byte
		db	2 dup (?)
FAR_PURE_ERROR_SYMBOL	label	byte
		db	2 dup (?)
EXPAND_INLINES_FLAG	label	byte
		db	2 dup (?)
NON_CPP_CLEARED_WORD_A	label	byte
		db	2 dup (?)
MEMBER_PTR_OFFSET_MEMBER	label	byte
		db	2 dup (?)
MEMBER_PTR_VINDEX_MEMBER	label	byte
		db	2 dup (?)
MEMBER_PTR_NEAR_FUNC_MEMBER	label	byte
		db	2 dup (?)
MEMBER_PTR_FAR_FUNC_MEMBER	label	byte
		db	2 dup (?)
TOKEN_STREAM_POS	label	byte
		db	2 dup (?)
VECTOR_DELETE_SYMBOL	label	byte
		db	2 dup (?)
VECTOR_VAPPLY_SYMBOL	label	byte
		db	2 dup (?)
TOKEN_STREAM_HANDLE	label	byte
		db	2 dup (?)
TOKEN_NAMES	label	byte
		db	10 dup (?)
CTOR_NAME	label	byte
		db	2 dup (?)
DTOR_NAME	label	byte
		db	98 dup (?)
CONVERSION_FUNC_NAME	label	byte
		db	24 dup (?)
EXPR_CURRENT2	label	byte
		db	56 dup (?)
HIDDEN_RETURN_PARAM_NAME	label	byte
		db	20 dup (?)
OPERATOR_DELETE_NAME	label	byte
		db	6 dup (?)
OPERATOR_NEW_NAME	label	byte
		db	12 dup (?)
THIS_NAME	label	byte
		db	2 dup (?)
VTABLE_PTR_NAME	label	byte
		db	30 dup (?)
MEMBER_PTR_DELTA_MEMBER	label	byte
		db	2 dup (?)
STORAGE_POOL_SEG	label	byte
		db	4 dup (?)
FNBODY_WORD_B	label	byte
		db	2 dup (?)
FNBODY_CLEARED_WORD_B	label	byte
		db	2 dup (?)
INLINE_BODY_QUEUE	label	byte
		db	2 dup (?)
INLINE_EXPANSION_DEPTH	label	byte
		db	2 dup (?)
END_OF_INPUT_SEEN	label	byte
		db	2 dup (?)
FAR_VOID_PTR_TYPE	label	byte
		db	2 dup (?)
LONG_TYPE	label	byte
		db	2 dup (?)
VOID_TYPE	label	byte
		db	2 dup (?)
CPP_MODE	label	byte
		db	4 dup (?)
PLAIN_CHAR_TYPE	label	byte
		db	2 dup (?)
BASE_PATH_POOL_SEG	label	byte
		db	8 dup (?)
INLINE_FUNCTION_STACK	label	byte
		db	2 dup (?)
ENUMS_AS_INT_FLAG	label	byte
		db	2 dup (?)
DOUBLE_TYPE	label	byte
		db	2 dup (?)
LINKAGE_STACK_POOL_SEG	label	byte
		db	52 dup (?)
STRUCT_BODY_TYPE	label	byte
		db	2 dup (?)
ACTIVE_LIST	label	byte
		db	2 dup (?)
TYPE_SIZE_LOW	label	byte
		db	4 dup (?)
BITFIELD_ALIGN_BITS	label	byte
		db	2 dup (?)
CLASS_KEY_TOKEN	label	byte
		db	2 dup (?)
SCOPE_STATE	label	byte
		db	2 dup (?)
CURRENT_DECLARATOR_NAME	label	byte
		db	2 dup (?)
DECLARATOR_NAME_TOKEN	label	byte
		db	2 dup (?)
SPECIAL_MEMBER_KIND	label	byte
		db	2 dup (?)
STORAGE_CLASS_TOKEN	label	byte
		db	2 dup (?)
TYPE_EXPR	label	byte
		db	2 dup (?)
MEMBER_QUALIFIER_CLASS	label	byte
		db	2 dup (?)
PARSE_FLAG2	label	byte
		db	1 dup (?)
MEMBER_DECL_FRIEND	label	byte
		db	1 dup (?)
NO_THIS_PARAMETER	label	byte
		db	1 dup (?)
MEMBER_DECL_TYPE_NAMED	label	byte
		db	1 dup (?)
RETURN_TYPE_OMITTED	label	byte
		db	2 dup (?)
MEMBER_DECL_ATTRIBUTES	label	byte
		db	1 dup (?)
PARSE_CLASS	label	byte
		db	5 dup (?)
CLASS_VTABLE_SIZE	label	byte
		db	2 dup (?)
EXPR_OFFSET2	label	byte
		db	2 dup (?)
C9_TYPE_GRID	label	byte
		db	90 dup (?)
UNSIGNED_INT_TYPE	label	byte
		db	14 dup (?)
EMIT_INTRINSIC_SYMBOL	label	byte
		db	2 dup (?)
DOUBLE_TYPE_SIZE	label	byte
		db	4 dup (?)
CURRENT_TOKEN_RECORD	label	byte
		db	2 dup (?)
CURRENT_TOKEN_FLAGS	label	byte
		db	2 dup (?)
CURRENT_TOKEN_FILE	label	byte
		db	2 dup (?)
CURRENT_TOKEN_LINE	label	byte
		db	2 dup (?)
CURRENT_TOKEN_LOC_WORD3	label	byte
		db	2 dup (?)
CURRENT_TOKEN_VALUE	label	byte
		db	10 dup (?)
CHAR_TYPE	label	byte
		db	2 dup (?)
CURRENT_SCOPE	label	byte
		db	2 dup (?)
TYPE_POOL	label	byte
		db	4 dup (?)
TYPE_POOL_LENGTH	label	byte
		db	2 dup (?)
TYPE_POOL_WORD6	label	byte
		db	2 dup (?)
PARSER_RESET_BYTE_A	label	byte
		db	2 dup (?)
STRING_LITERAL_SYMBOL	label	byte
		db	2 dup (?)
TEMP_ENTRY_POOL_SEG	label	byte
		db	8 dup (?)
NO_ERRORS_YET	label	byte
		db	2 dup (?)
SHORT_TYPE	label	byte
		db	2 dup (?)
LABEL_POOL_SEG	label	byte
		db	4 dup (?)
FNBODY_WORD_A	label	byte
		db	2 dup (?)
FNBODY_CLEARED_WORD_A	label	byte
		db	2 dup (?)
MAIN_SYMBOL	label	byte
		db	2 dup (?)
CONDITIONAL_ARM_DEPTH	label	byte
		db	2 dup (?)
LINKAGE_STACK	label	byte
		db	2 dup (?)
GLOBAL_SCOPE	label	byte
		db	2 dup (?)
CSYM_POOL_SEG	label	byte
		db	8 dup (?)
TEMP_DESTRUCTOR_LIST	label	byte
		db	2 dup (?)
PARSER_INIT_MARK_A5	label	byte
		db	2 dup (?)
EXPR_TEMP2	label	byte
		db	4 dup (?)
NEW_OPERATOR_SYMBOL	label	byte
		db	2 dup (?)
TEMP_NAME_COUNTER	label	byte
		db	2 dup (?)
IMPLICIT_FUNC_TYPE	label	byte
		db	2 dup (?)
INT_FAR_FUNC_TYPE	label	byte
		db	2 dup (?)
RUNTIME_HELPER_FUNC_TYPE	label	byte
		db	2 dup (?)
GLOBAL_SCOPE_NAMES	label	byte
		db	2 dup (?)
INLINE_TOKEN_STREAM	label	byte
		db	2 dup (?)
PTRDIFF_TYPE	label	byte
		db	2 dup (?)
LIST_CELL_POOL_SEG	label	byte
		db	8 dup (?)
CONS_CELL_POOL_SEG	label	byte
		db	8 dup (?)
HIDDEN_RETURN_PARAM_RECORD	label	byte
		db	2 dup (?)
CPU_LEVEL_1_FLAG	label	byte
		db	1 dup (?)
CPU_IS_286	label	byte
		db	1 dup (?)
VTABLE_ENTRY_CLASS_TYPE	label	byte
		db	2 dup (?)
FILE_INIT_EXPR_QUEUE	label	byte
		db	2 dup (?)
EXPR_START_FLAG_MASK	label	byte
		db	2 dup (?)
CHAR_POINTER_TYPE	label	byte
		db	2 dup (?)
TYPE_LOCAL	label	byte
		db	2 dup (?)
ENUM_BODY_TREE_FLAG	label	byte
		db	2 dup (?)
PLAIN_CHAR_KIND	label	byte
		db	2 dup (?)
INT_NEAR_FUNC_TYPE	label	byte
		db	2 dup (?)
VOID_NOARG_FUNC_TYPE	label	byte
		db	2 dup (?)
BASE_LIST_SEG	label	byte
		db	8 dup (?)
SYMBOL_POOL_SEG	label	byte
		db	4 dup (?)
SCOPE_LINK10_MARK	label	byte
		db	2 dup (?)
SCOPE_LINK10_MARK_HIGH	label	byte
		db	2 dup (?)
VOID_POINTER_TYPE	label	byte
		db	2 dup (?)
IMPLICIT_FUNC_PTR_TYPE	label	byte
		db	2 dup (?)
BCC_TYPE_PTR	label	byte
		db	4 dup (?)
REPLAY_STREAM_1	label	byte
		db	2 dup (?)
REPLAY_STREAM_2	label	byte
		db	2 dup (?)
REPLAY_STREAM_3	label	byte
		db	2 dup (?)
FORMAL_POOL_SEG	label	byte
		db	8 dup (?)
PACKED_EXPR_POOL_SEG	label	byte
		db	8 dup (?)
CURRENT_CLASS_TYPE	label	byte
		db	2 dup (?)
WARNING_SWITCH_STATE	label	byte
		db	26 dup (?)
WARN_PRO_FLAG	label	byte
		db	34 dup (?)
TOKEN_MASK	label	byte
		db	2 dup (?)
IN_ERROR_RECOVERY	label	byte
		db	2 dup (?)
INT_NEAR_FUNC_PTR_TYPE	label	byte
		db	2 dup (?)
INT_FAR_FUNC_PTR_TYPE	label	byte
		db	2 dup (?)
CURRENT_LINKAGE	label	byte
		db	2 dup (?)
STORAGE_RECORD_COUNT	label	byte
		db	2 dup (?)
TYPE_DEBUG_ID_COUNTER	label	byte
		db	2 dup (?)
DEBUG_CLASS_INDEX_NEXT	label	byte
		db	2 dup (?)
DEBUG_MEMBER_COUNTER	label	byte
		db	2 dup (?)
PARSER_RESET_BYTE_B	label	byte
		db	2 dup (?)
DESTRUCTOR_ENTRY_SERIAL	label	byte
		db	2 dup (?)
DELETE_OPERATOR_SYMBOL	label	byte
		db	2 dup (?)
NON_CPP_CLEARED_WORD_B	label	byte
		db	2 dup (?)
CACHE_POOL	label	byte
		db	8 dup (?)
SIZE_T_TYPE	label	byte
		db	2 dup (?)
MEMBER_PTR_PAD_MEMBER	label	byte
		db	2 dup (?)
SCOPE_STACK_DEPTH	label	byte
		db	16 dup (?)
DEFAULT_CALL_CONVENTION	label	byte
		db	2 dup (?)
CACHE_HEAD	label	byte
		db	2 dup (?)
FUNCTION_BODY_DEPTH	label	byte
		db	2 dup (?)
CURRENT_TOKEN	label	byte
		db	2 dup (?)
VECTOR_NEW_SYMBOL	label	byte
		db	2 dup (?)
GLOBAL_SCOPE_TAGS	label	byte
		db	2 dup (?)
INT_TYPE	label	byte
		db	2 dup (?)
SUPPRESS_WARNINGS_DEPTH	label	byte
		db	2 dup (?)
NOT_ANSI_FLAG	label	byte
		db	2 dup (?)
SETARGV_SYMBOL	label	byte
		db	2 dup (?)
SETENVP_SYMBOL	label	byte
		db	2 dup (?)
TOKEN_STREAM_POOL_SEG	label	byte
		db	8 dup (?)
C13_BIND_BANK	label	byte
		db	8 dup (?)
C14_NAME_BUFFER	label	byte
		db	516 dup (?)
C28_LITERAL_PATCH	label	byte
		db	14 dup (?)
FUNCTION_NAME_TEXT	label	byte
		db	2 dup (?)
DIAG_FUNC_NAME_HIGH	label	byte
		db	2 dup (?)
CURRENT_FILE_NAME	label	byte
		db	2 dup (?)
LOGICAL_LINE	label	byte
		db	2 dup (?)
OPERAND_LIST_BASE	label	byte
		db	2 dup (?)
OPERATOR_STACK_OFFSET	label	byte
		db	2 dup (?)
OPERATOR_STACK_POOL	label	byte
		db	8 dup (?)
OPERAND_LIST_HEAD	label	byte
		db	2 dup (?)
OPERATOR_STACK_DEPTH	label	byte
		db	4 dup (?)
MEMBER_INIT_EXPR	label	byte
		db	2 dup (?)
COMPILE_FILE_COUNT	label	byte
		db	2 dup (?)
HEAP_RESERVE_BYTES	label	byte
		db	4 dup (?)
INIT_OPTION	label	byte
		db	2 dup (?)
PRAGMA_CODESEG_SEEN	label	byte
		db	2 dup (?)
TOKEN_TEXT_BUFFER	label	byte
		db	4094 dup (?)
EMIT_LIMIT	label	byte
		db	1 dup (?)
TOKEN_LIMIT	label	byte
		db	1 dup (?)
NAME_BUFFER	label	byte
		db	34 dup (?)
C_FUNC_START_CLEARED_WORD	label	byte
		db	2 dup (?)
PENDING_POOL	label	byte
		db	14 dup (?)
MACRO_MODE	label	byte
		db	1 dup (?)
MODEL_FAR_CODE	label	byte
		db	1 dup (?)
MODEL_FAR_DATA	label	byte
		db	2 dup (?)
CURRENT_LINE	label	byte
		db	2 dup (?)
LEX_FILE_SERIAL_NODE	label	byte
		db	2 dup (?)
MACRO_EXPANSION_DEPTH	label	byte
		db	2 dup (?)
PRAGMA_SAVEREGS_PENDING	label	byte
		db	1 dup (?)
MACRO_MARK_FC_PENDING	label	byte
		db	1 dup (?)
MACRO_NAME_UNEXPANDED	label	byte
		db	1 dup (?)
MACRO_MARK_FE_SEEN	label	byte
		db	1 dup (?)
TYPE_POOL_LENGTH_MARK	label	byte
		db	2 dup (?)
PRAGMA_ARGSUSED_PENDING	label	byte
		db	4 dup (?)
PLAIN_INT_TYPE	label	byte
		db	2 dup (?)
STRING_CHAR_TYPE	label	byte
		db	2 dup (?)
IMPLICIT_FUNCTION_TYPE	label	byte
		db	2 dup (?)
C_HELPER_FUNC_TYPE	label	byte
		db	2 dup (?)
BACKEND_OUTPUT_BEGUN_FLAG	label	byte
		db	2 dup (?)
LOOP_BLOCK_WEIGHT	label	byte
		db	2 dup (?)
CURRENT_LOOP_CONTEXT	label	byte
		db	4 dup (?)
CURRENT_SWITCH_CONTEXT	label	byte
		db	4 dup (?)
SWITCH_CASE_LIST	label	byte
		db	2 dup (?)
SWITCH_DEFAULT_LABEL	label	byte
		db	2 dup (?)
STATEMENT_LABELED_FLAG	label	byte
		db	2 dup (?)
COMPILER_TABLES_INIT_FLAG	label	byte
		db	1 dup (?)
TOKEN_PUSHED_BACK	label	byte
		db	13 dup (?)
BITFIELD_INIT_PENDING	label	byte
		db	2 dup (?)
BITFIELD_INIT_BITS	label	byte
		db	2 dup (?)
BITFIELD_INIT_OFFSET	label	byte
		db	3 dup (?)
C_FUNC_DEF_SET_ONLY_FLAG	label	byte
		db	15 dup (?)
C_STRING_LITERAL_SYMBOL	label	byte
		db	2 dup (?)
SCOPE_POOL_SEG	label	byte
		db	4 dup (?)
PARAM_SCOPE_MARK	label	byte
		db	2 dup (?)
PARAM_SCOPE_MARK_AUX	label	byte
		db	2 dup (?)
NAME_POOL_SEG	label	byte
		db	8 dup (?)
HASH_CHAIN_LINK_SEG	label	byte
		db	8 dup (?)
SEARCH_LIST	label	byte
		db	4 dup (?)
STRING_POOL_SEG	label	byte
		db	8 dup (?)
C31_BANKS	label	byte
		db	64 dup (?)
ERROR_JUMP_BUFFER	label	byte
		db	14 dup (?)
MEMBER_SEGMENT	label	byte
		db	8 dup (?)
NAME_HASH_TABLE	label	byte
		db	2048 dup (?)
OBJ_RECORD_HOOK	label	byte
		db	4 dup (?)
NEW_BITFIELD_NODE_HOOK	label	byte
		db	4 dup (?)
NEW_CONST_NODE_HOOK	label	byte
		db	4 dup (?)
NEW_EXPR_NODE_HOOK	label	byte
		db	4 dup (?)
NEW_SYMBOL_NODE_HOOK	label	byte
		db	4 dup (?)
NAME_HOOK	label	byte
		db	4 dup (?)
NEW_TEMPORARY_HOOK	label	byte
		db	4 dup (?)
RESET_EXPR_POOL_HOOK	label	byte
		db	4 dup (?)
ASM_IDENTIFIER_HOOK	label	byte
		db	4 dup (?)
CALL_ARG_SPLIT_HOOK	label	byte
		db	4 dup (?)
FLAG_HOOK	label	byte
		db	4 dup (?)
EMIT_LOCALS_DEBUG_HOOK	label	byte
		db	4 dup (?)
FINISH_COMPILATION_HOOK	label	byte
		db	4 dup (?)
TYPE_ALIGNMENT_HOOK	label	byte
		db	4 dup (?)
PRAGMA_FUNC_LOOKUP_HOOK	label	byte
		db	4 dup (?)
TREE_HAS_SIDE_EFFECTS_HOOK	label	byte
		db	4 dup (?)
EVAL_EXPRESSION	label	byte
		db	4 dup (?)
TOKEN_CONVERT	label	byte
		db	4 dup (?)
IS_BASED_POINTER_HOOK	label	byte
		db	8 dup (?)
CALL_KIND_HOOK	label	byte
		db	4 dup (?)
BEGIN_BACKEND_OUTPUT_HOOK	label	byte
		db	4 dup (?)
GET_TYPE_FLAGS_ALT_HOOK	label	byte
		db	4 dup (?)
MODE_HOOK	label	byte
		db	4 dup (?)
DEBUG_HEADER_DONE_HOOK	label	byte
		db	4 dup (?)
OBJ_FRAGMENT_LABEL_HOOK	label	byte
		db	4 dup (?)
OBJ_FRAGMENT_NODE_HOOK	label	byte
		db	4 dup (?)
SYMBOL_INDEX_HOOK	label	byte
		db	4 dup (?)
ASM_TRAILER_HOOK	label	byte
		db	4 dup (?)
OBJ_WRITE_MODULE_HOOK	label	byte
		db	4 dup (?)
ASM_TOKEN_2F_HOOK	label	byte
		db	4 dup (?)
ASM_INSTRUCTION_HOOK	label	byte
		db	4 dup (?)
EXPAND_COMPOUND_ASSIGN_HOOK	label	byte
		db	4 dup (?)
EXPAND_INC_DEC_HOOK	label	byte
		db	4 dup (?)
GET_SYMBOL_SEGMENT_HOOK	label	byte
		db	4 dup (?)
FRAME_SYMBOL_MARK_HOOK	label	byte
		db	4 dup (?)
SET_SYMBOL_OFFSET_HOOK	label	byte
		db	4 dup (?)
SET_SYMBOL_SEGMENT_HOOK	label	byte
		db	4 dup (?)
REGVAR_ASSIGNED_HOOK	label	byte
		db	4 dup (?)
SET_SYMBOL_VARIABLE_HOOK	label	byte
		db	4 dup (?)
DECLARE_NAMED_GLOBAL_HOOK	label	byte
		db	4 dup (?)
GET_SYMBOL_KIND_HOOK	label	byte
		db	4 dup (?)
STRING_LITERAL_SYMBOL_HOOK	label	byte
		db	4 dup (?)
DECAY_TO_POINTER_HOOK	label	byte
		db	4 dup (?)
GET_TYPE_KIND_HOOK	label	byte
		db	4 dup (?)
SYMBOL_ELEMENT_KIND_HOOK	label	byte
		db	4 dup (?)
SIZE_OF_TYPE_CHECKED_HOOK	label	byte
		db	4 dup (?)
TYPE_HOOK	label	byte
		db	4 dup (?)
GET_SYMBOL_VARIABLE_HOOK	label	byte
		db	4 dup (?)
DEFINE_LIST_TAIL	label	byte
		db	4 dup (?)
DEFINE_LIST_HEAD	label	byte
		db	4 dup (?)
INCLUDE_DIR_LIST	label	byte
		db	4 dup (?)
CONTEXT_PTR	label	byte
		db	2 dup (?)
DECLARATOR_NODE_POOL_SEG	label	byte
		db	8 dup (?)
EXPR_POOL_SEG	label	byte
		db	4 dup (?)
EXPR_POOL_UNIT	label	byte
		db	2 dup (?)
EXPR_POOL_USED	label	byte
		db	2 dup (?)
SRCFILE_POOL_SEG	label	byte
		db	4 dup (?)
SEGMENT_POOL_USED	label	byte
		db	4 dup (?)
C_PARAM_POOL_SEG	label	byte
		db	8 dup (?)
SAVED_OPTION_BLOCK	label	byte
		db	134 dup (?)
SOURCE_FILE_LIST	label	byte
		db	2 dup (?)
C_DECL_SCOPE	label	byte
		db	2 dup (?)
CURRENT_BANK_INDEX	label	byte
		db	2 dup (?)
LINE_RECORD	label	byte
		db	6 dup (?)
DIRECTIVE_MODE	label	byte
		db	2 dup (?)
TOKEN_POSITION	label	byte
		db	4 dup (?)
POOL_A	label	byte
		db	2 dup (?)
POOL_A_STEP	label	byte
		db	2 dup (?)
POOL_A_UNIT	label	byte
		db	1 dup (?)
LINKER_Y_SWITCH_FLAGS	label	byte
		db	1 dup (?)
POOL_A_USED	label	byte
		db	2 dup (?)
TOKEN_POOL	label	byte
		db	2 dup (?)
TOKEN_POOL_STEP	label	byte
		db	2 dup (?)
TOKEN_POOL_UNIT	label	byte
		db	2 dup (?)
TOKEN_POOL_USED	label	byte
		db	6 dup (?)
CHAR_CLASS_PTR	label	byte
		db	2 dup (?)
TOKEN_PTR	label	byte
		db	2 dup (?)
PENDING_STRING_TEXT	label	byte
		db	2 dup (?)
LINE_POOL	label	byte
		db	2 dup (?)
LINE_POOL_STEP	label	byte
		db	2 dup (?)
CONDITION_MARK	label	byte
		db	2 dup (?)
CONDITION_STATE	label	byte
		db	2 dup (?)
TOKEN_TYPE	label	byte
		db	2 dup (?)
TOKEN_AUX	label	byte
		db	2 dup (?)
TOKEN_FILE_NODE	label	byte
		db	2 dup (?)
TOKEN_LINE	label	byte
		db	2 dup (?)
TOKEN_LENGTH	label	byte
		db	2 dup (?)
TOKEN_CONST_VALUE	label	byte
		db	10 dup (?)
CONTEXT_SEG	label	byte
		db	2 dup (?)
CONTEXT_SEG_STEP	label	byte
		db	2 dup (?)
CONTEXT_SEG_UNIT	label	byte
		db	2 dup (?)
CONTEXT_SEG_USED	label	byte
		db	2 dup (?)
INPUT_ACTIVE	label	byte
		db	2 dup (?)
FREE_MACRO_CONTEXT_LIST	label	byte
		db	2 dup (?)
INPUT_UNGET_FLAG	label	byte
		db	2 dup (?)
CURRENT_FILE_CONTEXT	label	byte
		db	2 dup (?)
LEXER_INIT_CLEARED_WORD	label	byte
		db	2 dup (?)
INPUT_UNGET_CHAR	label	byte
		db	2 dup (?)
STRING_DATA	label	byte
		db	2 dup (?)
INPUT_LIMIT	label	byte
		db	2 dup (?)
INPUT_FILE_POS	label	byte
		db	4 dup (?)
INPUT_INDEX	label	byte
		db	2 dup (?)
ECHO_NEXT_LINE	label	byte
		db	2 dup (?)
INPUT_BUFFER	label	byte
		db	2 dup (?)
CURRENT_SYMBOL	label	byte
		db	2 dup (?)
BREAK_POLL_COUNTER	label	byte
		db	2 dup (?)
CURRENT_TIME	label	byte
		db	4 dup (?)
COMPILE_FAILED	label	byte
		db	2 dup (?)
CURRENT_DATE	label	byte
		db	4 dup (?)
C51_Y_LINK_OPTIONS	label	byte
		db	26 dup (?)
TOKEN_TEXT	label	byte
		db	6 dup (?)
CODE_SEGMENT_NAME	label	byte
		db	2 dup (?)
BSS_GROUP_NAME	label	byte
		db	2 dup (?)
DATA_BSS_GROUPS_DIFFER	label	byte
		db	2 dup (?)
SYMBOL_A1	label	byte
		db	2 dup (?)
CODE_GROUP_NAME	label	byte
		db	2 dup (?)
BSS_SEGMENT_SEPARATE	label	byte
		db	2 dup (?)
BSS_CLASS_NAME	label	byte
		db	2 dup (?)
SYMBOL_A2	label	byte
		db	2 dup (?)
CODE_CLASS_NAME	label	byte
		db	2 dup (?)
C52_MODULE_NAME	label	byte
		db	10 dup (?)
PSEUDO_REG_BP_SYMBOL	label	byte
		db	2 dup (?)
PSEUDO_REG_SP_SYMBOL	label	byte
		db	2 dup (?)
DATA_SEGMENT_NAME	label	byte
		db	2 dup (?)
SYMBOL_B1	label	byte
		db	2 dup (?)
DATA_GROUP_NAME	label	byte
		db	2 dup (?)
BACKEND_MODE3_TYPE	label	byte
		db	2 dup (?)
SYMBOL_B2	label	byte
		db	2 dup (?)
DATA_CLASS_NAME	label	byte
		db	2 dup (?)
BSS_SEGMENT_NAME	label	byte
		db	2 dup (?)
C52_FAR_SERIAL	label	byte
		db	2 dup (?)
MALLOC_POOL_SEG	label	byte
		db	4 dup (?)
MALLOC_POOL_LENGTH	label	byte
		db	2 dup (?)
MALLOC_POOL_WORD6	label	byte
		db	2 dup (?)
MALLOC_POOL_LENGTH_MARK	label	byte
		db	2 dup (?)
BCC_LINE_OFFSET	label	byte
		db	2 dup (?)
BCC_LINE_SEGMENT	label	byte
		db	2 dup (?)
PENDING_EXTERN_RECORD_TYPE	label	byte
		db	2 dup (?)
ASM_MNEMONIC_FLAGS	label	byte
		db	1 dup (?)
ASM_STATEMENT_BUFFER	label	byte
		db	513 dup (?)
ASM_STATEMENT_CURSOR	label	byte
		db	4 dup (?)
CALL_ARGUMENT_NUMBER	label	byte
		db	2 dup (?)
CALL_FUNCTION_EXPR	label	byte
		db	2 dup (?)
C_UNNAMED_GLOBAL_LIST	label	byte
		db	2 dup (?)
C_GLOBAL_SCOPE	label	byte
		db	2 dup (?)
C_FUNCTION_NAME_BUFFER	label	byte
		db	34 dup (?)
C_FUNCTION_SCOPE	label	byte
		db	2 dup (?)
C_OLD_STYLE_PARAM_LIST	label	byte
		db	2 dup (?)
PARAM_NAME	label	byte
		db	2 dup (?)
C_DECL_CALL_CONVENTION	label	byte
		db	2 dup (?)
C_DECL_DISTANCE	label	byte
		db	2 dup (?)
C_DECLARATOR_NAME	label	byte
		db	2 dup (?)
C_DECL_STORAGE_CLASS	label	byte
		db	2 dup (?)
C_DECL_SOURCE_LINE	label	byte
		db	2 dup (?)
C_DECL_START_POSITION	label	byte
		db	2 dup (?)
C_DECL_START_POSITION_HIGH	label	byte
		db	2 dup (?)
C_CURRENT_FUNCTION_SYMBOL	label	byte
		db	2 dup (?)
C_DECL_SYMBOL_FLAGS	label	byte
		db	2 dup (?)
C_DECL_SOURCE_FILE	label	byte
		db	2 dup (?)
C_DECL_MODIFIERS	label	byte
		db	4 dup (?)
DECLARATOR_NAME	label	byte
		db	2 dup (?)
PARAM_LIST_KIND	label	byte
		db	2 dup (?)
DECLARATOR_NAME_LINE	label	byte
		db	2 dup (?)
DECLARATOR_NAME_FILE	label	byte
		db	2 dup (?)
OUTPUT_BUFFER_FILL	label	byte
		db	2 dup (?)
CURRENT_OWNER_TAG	label	byte
		db	2 dup (?)
OUTPUT_BUFFER_SEG	label	byte
		db	2 dup (?)
ERROR_COUNT	label	byte
		db	2 dup (?)
ASM_OUTPUT_PATH	label	byte
		db	2 dup (?)
BACKEND_OWNER_TAG	label	byte
		db	2 dup (?)
BACKEND_SPARE_POOL_SEG	label	byte
		db	8 dup (?)
BSS_SEGMENT_ID	label	byte
		db	2 dup (?)
FLOW_BLOCK_POOL_SEG	label	byte
		db	4 dup (?)
CODE_NODE_POOL_UNIT	label	byte
		db	2 dup (?)
CODE_NODE_POOL_USED	label	byte
		db	2 dup (?)
CODE_SEGMENT_ID	label	byte
		db	2 dup (?)
REG_HISTORY_POOL_SEG	label	byte
		db	4 dup (?)
HISTORY_END_OFFSET	label	byte
		db	2 dup (?)
REG_HISTORY_POOL_FREE_LIST	label	byte
		db	2 dup (?)
VARIABLE_TABLE_SEG	label	byte
		db	4 dup (?)
VARIABLE_TABLE_END	label	byte
		db	2 dup (?)
VARIABLE_TABLE_FREE_LIST	label	byte
		db	2 dup (?)
DEFAULT_CODE_SEGMENT_ID	label	byte
		db	2 dup (?)
CODE_OP_POOL_SEG	label	byte
		db	4 dup (?)
CODE_OP_POOL_UNIT	label	byte
		db	2 dup (?)
CODE_OP_POOL_USED	label	byte
		db	2 dup (?)
CASE_ENTRY_POOL_SEG	label	byte
		db	4 dup (?)
CASE_ENTRY_POOL_UNIT	label	byte
		db	2 dup (?)
CASE_ENTRY_POOL_USED	label	byte
		db	2 dup (?)
POOL_E	label	byte
		db	2 dup (?)
POOL_E_STEP	label	byte
		db	2 dup (?)
POOL_E_UNIT	label	byte
		db	2 dup (?)
POOL_E_USED	label	byte
		db	2 dup (?)
CODE_OPERAND_POOL_SEG	label	byte
		db	4 dup (?)
CODE_OPERAND_POOL_UNIT	label	byte
		db	2 dup (?)
CODE_OPERAND_POOL_USED	label	byte
		db	2 dup (?)
POOL_F	label	byte
		db	2 dup (?)
POOL_F_STEP	label	byte
		db	2 dup (?)
POOL_F_UNIT	label	byte
		db	2 dup (?)
POOL_F_USED	label	byte
		db	2 dup (?)
DATA_BYTE_POOL_SEG	label	byte
		db	4 dup (?)
DATA_BYTE_POOL_LENGTH	label	byte
		db	2 dup (?)
DATA_BYTE_POOL_WORD6	label	byte
		db	2 dup (?)
LINE_NUMBER_POOL_SEG	label	byte
		db	4 dup (?)
LINE_NUMBER_POOL_USED	label	byte
		db	4 dup (?)
LIVE_VALUE_POOL_SEG	label	byte
		db	4 dup (?)
LIVE_VALUE_POOL_USED	label	byte
		db	2 dup (?)
LIVE_VALUE_POOL_FREE_LIST	label	byte
		db	2 dup (?)
DATA_SEGMENT_ID	label	byte
		db	2 dup (?)
NODE_SERIAL_COUNTER	label	byte
		db	2 dup (?)
DEBUG_TYPE_COUNTER	label	byte
		db	2 dup (?)
SELECTED_SEGMENT_ID	label	byte
		db	2 dup (?)
SEGMENT_COUNT	label	byte
		db	2 dup (?)
CODE_OUTPUT_FLAGS	label	byte
		db	2 dup (?)
CODEGEN_FUNCTION_SYMBOL	label	byte
		db	2 dup (?)
FUNCTION_CODE_SEGMENT	label	byte
		db	2 dup (?)
FUNCTION_SOURCE_FILE	label	byte
		db	2 dup (?)
FUNCTION_START_LINE	label	byte
		db	2 dup (?)
FUNCTION_SOURCE_POS_LOW	label	byte
		db	2 dup (?)
FUNCTION_SOURCE_POS_HIGH	label	byte
		db	2 dup (?)
CODE_BLOCK_LIST_HEAD	label	byte
		db	2 dup (?)
CODE_BLOCK_LIST_TAIL	label	byte
		db	2 dup (?)
FUNCTION_RETURN_LABEL	label	byte
		db	2 dup (?)
FRAME_LOCALS_SIZE	label	byte
		db	2 dup (?)
CODEGEN_PARAMS_SIZE	label	byte
		db	2 dup (?)
FRAME_HEADER_SIZE	label	byte
		db	2 dup (?)
FUNCTION_OUTER_SCOPE_BLOCK	label	byte
		db	2 dup (?)
CODEGEN_RETURN_TYPE	label	byte
		db	2 dup (?)
CODEGEN_PARAM_LIST	label	byte
		db	2 dup (?)
CODEGEN_CALL_CONV	label	byte
		db	2 dup (?)
CODEGEN_FUNCTION_FLAGS	label	byte
		db	2 dup (?)
FUNCTION_SERIAL	label	byte
		db	2 dup (?)
CURRENT_CODE_BLOCK	label	byte
		db	2 dup (?)
CODE_OP_NEXT_INDEX	label	byte
		db	2 dup (?)
CODEGEN_USED_REG_MASK	label	byte
		db	2 dup (?)
FUNCTION_CLAIMED_REG_MASK	label	byte
		db	2 dup (?)
SAVED_REG_MASK	label	byte
		db	4 dup (?)
LIVE_VALUE_SPILL_END	label	byte
		db	2 dup (?)
LIVE_VALUE_END	label	byte
		db	2 dup (?)
CURRENT_SCOPE_BLOCK	label	byte
		db	6 dup (?)
JUMP_OPT_KEEP_EMPTY_BLOCKS	label	byte
		db	2 dup (?)
JUMP_OPT_CHANGED	label	byte
		db	2 dup (?)
RESOLVED_REQUEST_COUNT	label	byte
		db	2 dup (?)
CURRENT_INSN_INDEX	label	byte
		db	2 dup (?)
BLOCK_CLAIMED_REG_MASK	label	byte
		db	2 dup (?)
ALLOCATABLE_REGISTER_MASK	label	byte
		db	4 dup (?)
REGALLOC_SCOPE_NODE	label	byte
		db	4 dup (?)
PENDING_REQUESTS	label	byte
		db	50 dup (?)
PENDING_REGISTER_MASK	label	byte
		db	2 dup (?)
BLOCK_FREE_REGISTER_MASK	label	byte
		db	4 dup (?)
PENDING_RESULT_REGISTER	label	byte
		db	2 dup (?)
PENDING_REQUEST_COUNT	label	byte
		db	2 dup (?)
SPILLED_REQUEST_COUNT	label	byte
		db	2 dup (?)
CROSS_JUMP_CHANGED	label	byte
		db	2 dup (?)
PEEPHOLE_STORE_STAMP	label	byte
		db	98 dup (?)
PEEPHOLE_MEMORY_STORE_STAMP	label	byte
		db	2 dup (?)
CODEGEN_UNUSED_POOL_NINE	label	byte
		db	8 dup (?)
EMIT_DEPENDENCY_HOOK	label	byte
		db	4 dup (?)
DEFINE_SYMBOL_HERE_HOOK	label	byte
		db	4 dup (?)
ALIGN_OUTPUT_HOOK	label	byte
		db	4 dup (?)
STREAM_HOOK	label	byte
		db	4 dup (?)
RESERVE_BYTES_HOOK	label	byte
		db	4 dup (?)
BYTE_HOOK	label	byte
		db	4 dup (?)
WORD_HOOK	label	byte
		db	4 dup (?)
ALT_HOOK	label	byte
		db	4 dup (?)
FINISH_OUTPUT_HOOK	label	byte
		db	4 dup (?)
LINE_NUMBER_HOOK	label	byte
		db	4 dup (?)
EMIT_INSTRUCTION_HOOK	label	byte
		db	4 dup (?)
SCOPE_ENTER_DEBUG_HOOK	label	byte
		db	4 dup (?)
SCOPE_EXIT_DEBUG_HOOK	label	byte
		db	4 dup (?)
EMIT_LOAD_DGROUP_HOOK	label	byte
		db	4 dup (?)
EPILOGUE_DONE_HOOK	label	byte
		db	4 dup (?)
BLOCK_START_HOOK	label	byte
		db	4 dup (?)
BLOCK_JUMP_HOOK	label	byte
		db	4 dup (?)
EMIT_LABEL_WORD_HOOK	label	byte
		db	4 dup (?)
DEFINE_NODE_LABEL_HOOK	label	byte
		db	4 dup (?)
RETURN_BLOCK_WORD20_HOOK	label	byte
		db	4 dup (?)
EMIT_OP_AF_HOOK	label	byte
		db	4 dup (?)
EMIT_OP_B0_HOOK	label	byte
		db	4 dup (?)
EMIT_OP_76_HOOK	label	byte
		db	4 dup (?)
EMIT_THIS_ADJUST_THUNK_HOOK	label	byte
		db	4 dup (?)
CODEGEN_UNUSED_POOL_ONE	label	byte
		db	8 dup (?)
CODEGEN_UNUSED_POOL_TWO	label	byte
		db	8 dup (?)
CODE_BYTE_POOL_SEG	label	byte
		db	2 dup (?)
OUTPUT_BUFFER_LIMIT	label	byte
		db	2 dup (?)
OUTPUT_BUFFER_POS	label	byte
		db	2 dup (?)
CODE_BYTE_POOL_FREE_LIST	label	byte
		db	2 dup (?)
CODE_FRAGMENT_POOL_SEG	label	byte
		db	4 dup (?)
CODE_FRAGMENT_POOL_USED	label	byte
		db	2 dup (?)
CODE_FRAGMENT_POOL_FREE_LIST	label	byte
		db	2 dup (?)
CODEGEN_UNUSED_POOL_EIGHT	label	byte
		db	8 dup (?)
SEG_DATA_BLOCK_POOL_SEG	label	byte
		db	8 dup (?)
CODEGEN_UNUSED_POOL_FIVE	label	byte
		db	8 dup (?)
CODEGEN_UNUSED_POOL_THREE	label	byte
		db	8 dup (?)
CODEGEN_UNUSED_POOL_SIX	label	byte
		db	8 dup (?)
CODEGEN_UNUSED_POOL_SEVEN	label	byte
		db	8 dup (?)
RELOCATION_POOL_SEG	label	byte
		db	8 dup (?)
CODEGEN_UNUSED_POOL_FOUR	label	byte
		db	8 dup (?)
SEGDEF_POOL_SEG	label	byte
		db	10 dup (?)
SEGMENT_LIST_HEAD	label	byte
		db	2 dup (?)
SEGMENT_LIST_TAIL	label	byte
		db	2 dup (?)
SELECTED_SEGDEF_ENTRY	label	byte
		db	2 dup (?)
SELECTED_SEGDEF_COPY	label	byte
		db	2 dup (?)
GROUP_LIST_HEAD	label	byte
		db	2 dup (?)
GROUP_LIST_TAIL	label	byte
		db	2 dup (?)
GROUP_COUNT	label	byte
		db	2 dup (?)
ASM_OUTPUT_FLAGS	label	byte
		db	2 dup (?)
PARAM_FRAME_BASE	label	byte
		db	2 dup (?)
INSN_57_PENDING	label	byte
		db	1 dup (?)
INSN_9C_DEFERRED	label	byte
		db	4 dup (?)
STACK_BALANCE_NEEDED	label	byte
		db	1 dup (?)
FRAME_PUSHED_REG_BYTES	label	byte
		db	4 dup (?)
CALL_ARG_SPLIT_COUNT	label	byte
		db	2 dup (?)
EVAL_STACK_VALUES	label	byte
		db	2 dup (?)
EVAL_STACK_TEMP_NODES	label	byte
		db	398 dup (?)
POOLED_NODE_STACK	label	byte
		db	200 dup (?)
SWAP_OPCODE_FLAG	label	byte
		db	2 dup (?)
OUTER_SCOPE_EXIT_VALUE	label	byte
		db	2 dup (?)
REGISTER_HISTORY_CURSOR	label	byte
		db	2 dup (?)
SWITCH_TABLE_LIST	label	byte
		db	2 dup (?)
LOCAL_LABEL_SERIAL	label	byte
		db	2 dup (?)
CURRENT_CODE_FRAGMENT	label	byte
		db	2 dup (?)
LAST_LINE_MARK_ID	label	byte
		db	2 dup (?)
INSN_9C_DEFERRED_OPERAND	label	byte
		db	10 dup (?)
FIRST_ASM_OPERAND	label	byte
		db	10 dup (?)
SECOND_ASM_OPERAND	label	byte
		db	20 dup (?)
OBJ_RECORD_CURSOR	label	byte
		db	2 dup (?)
OBJ_RECORD_CHECKSUM	label	byte
		db	2 dup (?)
LINE_MARK_LAST_FILE	label	byte
		db	2 dup (?)
SAVE_SS	label	byte
		db	2 dup (?)
SAVE_SP	label	byte
		db	2 dup (?)
ENV_BUFFER	label	byte
		db	128 dup (?)
SEARCH_BUFFER	label	byte
		db	128 dup (?)
_BSS		ends
_BSSEND		segment byte public 'BSSEND'
BSS_CLEAR_END	label	byte
		db	4 dup (?)
_BSSEND		ends
_STACK		segment para stack 'STACK'
		db	700 dup (?)
STACK_LIMIT	label	byte
		db	5444 dup (?)
STACK_TOP	label	byte
_STACK		ends
_DGEND		segment para public 'DGEND'
DGROUP_END	label	far
_DGEND		ends
		end
