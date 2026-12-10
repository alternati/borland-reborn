; DGROUP.ASM: TCC.EXE's data segment (DGROUP), as source.
;
; Not matched by the gate (it has no target line): the exact link (tools/link.py) assembles
; it as the data segment, and the link is compared with the original byte for byte.
;
; Written by tools/gendata.py from the original image, as bc20/bcc's DGROUP.ASM.  Every
; DGROUP name of symbols.tsv is public at its original offset: the C and assembly sources
; refer to their data by these names, never by number.  Far pointers are written as the
; functions they point at (TLINK points them through the overlay stubs for overlaid code),
; segment words as DGROUP.  Other words are kept as bytes: their types are not known, and a
; near pointer that is still a number stays right only while what it points at keeps its
; offset (tc101 has no map/data-pointers.tsv yet).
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
		public	BLOCK_NEST_LEVEL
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
		public	STACK_PRECEDENCE_BY_OP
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
		public	STR_ASM_2
		public	STR_ASM_EXT
		public	STR_ASM_STATEMENT_CRLF
		public	STR_ASSUME_CS
		public	STR_ASSUME_CS_2
		public	STR_AX_AX
		public	STR_A_MEMBER_FUNCTION
		public	STR_A_POINTER_TYPE
		public	STR_A_SCALAR_TYPE
		public	STR_A_SIMPLE_TYPE
		public	STR_A_STANDARD_CONVERSION
		public	STR_B
		public	STR_BACKSLASH
		public	STR_BLANK_COMMENT_LINE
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
		public	STR_FOR
		public	STR_FOR_2
		public	STR_FP87_LIB
		public	STR_FRIEND
		public	STR_FRIEND_2
		public	STR_FRIEND_3
		public	STR_FRIEND_4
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
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h
PROGRAM_PSP	label	byte
		db	000h,000h
ENVIRONMENT_SEG	label	byte
		db	000h,000h
_PSP	label	byte
		db	000h,000h,'Turbo C++  Version 1.01 Copyright (c) 19','90 Borland International'
		db	00Dh,00Ah,000h,00Dh,00Ah,009h,'Available memory %ld',00Dh,00Ah
		db	000h,'Syntax is: TCC [ options ] file[s]     *',' = default; -x- = turn switch x off'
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
		db	000h,'.asm',000h,'.obj',000h,000h,'$*$*$*',000h,007h,009h,000h
		db	'YOM',000h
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
		db	000h,000h,000h,000h,'friend',000h,'virtual',000h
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
		db	000h,000h,'r',000h,000h,000h,'s',000h
C9_TOKEN_END	label	byte
		db	'>',00Bh
		dw	DGROUP
C9_TYPE_SIZES	label	byte
		db	000h,002h,008h,004h,00Ah,004h,00Ah,006h,00Ch,00Eh,00Fh,010h
		db	001h,000h
C33_TYPE_NAMES	label	byte
		db	0CAh,00Bh,0D4h,00Bh,0D9h,00Bh,0E7h,00Bh,0EDh,00Bh,0FCh,00Bh
		db	000h,00Ch,00Dh,00Ch,012h,00Ch,' ',00Ch,'&',00Ch,'-',00Ch,'9'
		db	00Ch,'>',00Ch,'C',00Ch,'H',00Ch,'L',00Ch,'Q',00Ch,'Y',00Ch,'m'
		db	00Ch,'u',00Ch,'|',00Ch
C18_OPERATOR_TOKENS	label	byte
		db	081h,'123111',009h,016h,017h,018h,019h,01Ah,01Eh,01Fh,01Bh,01Ch
		db	01Dh,00Bh,00Ch,00Dh,00Eh,00Fh,010h,014h,015h,011h,012h,013h
		db	'$%',027h,'&)(',081h,081h,' !#"',081h,008h,081h,081h,081h,017h
		db	'+*',018h,01Bh,081h,081h,081h,081h,081h,081h,081h,003h,'/d0f-.l'
		db	01Bh,'i,k',081h,005h,081h,016h,'undefined',000h,'char',000h
		db	'unsigned char',000h,'short',000h,'unsigned short',000h,'int'
		db	000h,'unsigned int',000h,'long',000h,'unsigned long',000h,'float'
		db	000h,'double',000h,'long double',000h,'void',000h,'near',000h
		db	'_seg',000h,'far',000h,'huge',000h,'array [',000h,'function returning'
		db	009h,000h,'struct ',000h,'union ',000h,'enum ',000h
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
		db	0D6h,00Dh
		dw	DGROUP
		db	0D8h,00Dh
		dw	DGROUP
		db	0DBh,00Dh
		dw	DGROUP
		db	0DEh,00Dh
		dw	DGROUP
		db	0E0h,00Dh
		dw	DGROUP
		db	0E3h,00Dh
		dw	DGROUP
		db	0E5h,00Dh
		dw	DGROUP
		db	0E8h,00Dh
		dw	DGROUP
		db	0EAh,00Dh
		dw	DGROUP
		db	0EDh,00Dh
		dw	DGROUP
		db	0EFh,00Dh
		dw	DGROUP
		db	0F1h,00Dh
		dw	DGROUP
		db	0F3h,00Dh
		dw	DGROUP
		db	0D6h,00Dh
		dw	DGROUP
		db	0F5h,00Dh
		dw	DGROUP
		db	0D6h,00Dh
		dw	DGROUP
		db	0F8h,00Dh
		dw	DGROUP
		db	0D6h,00Dh
		dw	DGROUP
		db	0D6h,00Dh
		dw	DGROUP
		db	0D6h,00Dh
		dw	DGROUP
		db	0D6h,00Dh
		dw	DGROUP
		db	0D6h,00Dh
		dw	DGROUP
C14_ARGUMENT_CODES	label	byte
		db	0FBh,00Dh
		dw	DGROUP
STR_QUEST	label	byte
		db	'?',000h,'zc',000h,'uc',000h,'s',000h,'us',000h,'i',000h,'ui'
		db	000h,'l',000h,'ul',000h,'f',000h,'d',000h,'g',000h,'v',000h
		db	'ur',000h,'up',000h,'0123456789abcdefghijklmnopqrstuvwxyz',000h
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
		db	'Fatal',000h,' in function %s',000h
STR_WARNING	label	byte
		db	'Warning',000h
STR_ERROR	label	byte
		db	'Error',000h
DIAGNOSTIC_COUNT	label	byte
		db	000h,000h,' %s',000h,' %ld',000h,': ',000h,00Ah,000h
C33_POINTER_QUALIFIERS	label	byte
		db	000h,000h,000h,000h,0B6h,010h
		dw	DGROUP
		db	0BCh,010h
		dw	DGROUP
		db	0C2h,010h
		dw	DGROUP
		db	0C8h,010h
		dw	DGROUP
		db	' _es ',000h,' _cs ',000h,' _ss ',000h,' _ds ',000h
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
		db	000h,000h,'$*$*$*',00Ch,08Ch,009h,002h,'TURBOC',000h,000h,001h
		db	000h,01Ch,01Bh,002h,000h,01Dh,01Bh,003h,000h,01Fh,01Bh,004h
		db	000h,' ',01Bh,005h,000h,'"',01Bh,006h,000h,'$',01Bh,007h,000h
		db	'&',01Bh,008h,000h,'(',01Bh,009h,000h,'*',01Bh,00Bh,000h,'.'
		db	01Bh,00Ch,000h,'0',01Bh,00Dh,000h,'3',01Bh,00Eh,000h,'6',01Bh
		db	00Fh,000h,'9',01Bh,010h,000h,'<',01Bh,011h,000h,'?',01Bh,012h
		db	000h,'B',01Bh,013h,000h,'E',01Bh,014h,000h,'H',01Bh,015h,000h
		db	'L',01Bh,016h,000h,'P',01Bh,017h,000h,'R',01Bh,018h,000h,'T'
		db	01Bh,019h,000h,'V',01Bh,01Ah,000h,'X',01Bh,01Bh,000h,'Z',01Bh
		db	01Ch,000h,'\',01Bh,01Dh,000h,'^',01Bh,01Eh,000h,'`',01Bh,01Fh
		db	000h,'c',01Bh,' ',000h,'f',01Bh,'!',000h,'h',01Bh,'"',000h,'j'
		db	01Bh,'#',000h,'m',01Bh,'$',000h,'p',01Bh,'%',000h,'s',01Bh,'&'
		db	000h,'a',01Bh,027h,000h,'d',01Bh,'(',000h,'I',01Bh,')',000h
		db	'M',01Bh,'*',000h,'v',01Bh,'+',000h,'x',01Bh,'-',000h,'z',01Bh
		db	'.',000h,'}',01Bh,'/',000h,',',01Bh,'0',000h,080h,01Bh,'d',000h
		db	083h,01Bh,'f',000h,086h,01Bh,'g',000h,08Ah,01Bh,'h',000h,08Dh
		db	01Bh,'i',000h,093h,01Bh,'j',000h,09Ah,01Bh,'k',000h,0A1h,01Bh
		db	'l',000h,0A8h,01Bh,'m',000h,0ACh,01Bh,'n',000h,0B5h,01Bh,'o'
		db	000h,0BEh,01Bh,'p',000h,0C6h,01Bh,'q',000h,0D0h,01Bh,'r',000h
		db	0D7h,01Bh,'s',000h,0DCh,01Bh,'Q',000h,0E4h,01Bh,'R',000h,0E8h
		db	01Bh,'S',000h,0ECh,01Bh,'U',000h,0F0h,01Bh,'T',000h,0F5h,01Bh
		db	'W',000h,0F9h,01Bh,'H',000h,0FDh,01Bh,'N',000h,003h,01Ch,'P'
		db	000h,00Bh,01Ch,'V',000h,00Fh,01Ch,'F',000h,014h,01Ch,'L',000h
		db	01Eh,01Ch,'O',000h,'&',01Ch,'G',000h,'+',01Ch,'M',000h,'2',01Ch
		db	'J',000h,'<',01Ch,'>',000h,'B',01Ch,'K',000h,'I',01Ch,'D',000h
		db	'R',01Ch,'E',000h,'W',01Ch,'9',000h,'\',01Ch,'`',000h,'a',01Ch
		db	'c',000h,'g',01Ch,':',000h,'l',01Ch,'a',000h,'q',01Ch,'b',000h
		db	'z',01Ch,']',000h,082h,01Ch,'A',000h,085h,01Ch,'Z',000h,08Ch
		db	01Ch,'6',000h,091h,01Ch,'@',000h,098h,01Ch,'[',000h,09Eh,01Ch
		db	'X',000h,0A2h,01Ch,'Y',000h,0A7h,01Ch,'<',000h,0AAh,01Ch,'?'
		db	000h,0AEh,01Ch,'8',000h,0B3h,01Ch,'_',000h,0BCh,01Ch,';',000h
		db	0C3h,01Ch,',',000h,0C9h,01Ch,'5',000h,0D0h,01Ch,'B',000h,0D7h
		db	01Ch,'^',000h,0DEh,01Ch,'7',000h,0E5h,01Ch,'C',000h,0EDh,01Ch
		db	'=',000h,0F3h,01Ch,'\',000h,0FCh,01Ch
C31_KEYWORD_GROUPS	label	byte
		db	09Eh,015h
		dw	DGROUP
		db	00Fh,000h,0DAh,015h
		dw	DGROUP
		db	003h,000h,0E6h,015h
		dw	DGROUP
		db	002h,000h,0EEh,015h
		dw	DGROUP
		db	01Bh,000h,0AAh,014h
		dw	DGROUP
		db	'1',000h,'n',015h
		dw	DGROUP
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
		db	000h,000h,001h
OPTION_ERROR_LIMIT	label	byte
		db	019h
OPTION_WARNING_LIMIT	label	byte
		db	'd'
NAME_LIMIT	label	byte
		db	' '
C51_SKIP_LINK	label	byte
		db	000h,000h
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
		db	'T',01Bh
		dw	DGROUP
C52_CODE_GROUP_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_CODE_CLASS_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_DATA_NAME_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_DATA_GROUP_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_DATA_CLASS_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_BSS_NAME_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_BSS_GROUP_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_BSS_CLASS_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_FAR_NAME_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_FAR_GROUP_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
C52_FAR_CLASS_OPTION	label	byte
		db	'T',01Bh
		dw	DGROUP
OPTION_OUTPUT_DIR	label	byte
		db	01Eh,01Bh
		dw	DGROUP
OPTION_OBJECT_NAME	label	byte
		db	000h,000h,000h,000h,01Eh,01Bh
		dw	DGROUP
INCLUDE_OPTION_TEXT_PTR	label	byte
		db	01Eh,01Bh
		dw	DGROUP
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
		db	'A',002h,'Z',005h,0CCh,018h,000h,000h,'f',002h,'Z',005h,00Ch
		db	019h,000h,000h,'m',001h,'Z',005h,084h,019h,000h,000h,'r',002h
		db	'Z',005h,0ECh,019h,000h,000h,'z',002h,'Z',005h,01Ch,01Ah,000h
		db	000h,'1',002h,095h,003h,080h,016h,000h,000h,'2',002h,'r',005h
		db	080h,016h,002h,000h,'C',002h,095h,003h,087h,016h,000h,000h,'G'
		db	002h,095h,003h,092h,016h,000h,000h,'K',002h,095h,003h,086h,016h
		db	000h,000h,'N',002h,095h,003h,08Fh,016h,000h,000h,'O',002h,'Z'
		db	005h,'L',019h,000h,000h,'Z',002h,095h,003h,094h,016h,000h,000h
		db	'a',002h,095h,003h,082h,016h,000h,000h,'b',002h,095h,003h,0F4h
		db	016h,000h,000h,'d',002h,095h,003h,098h,016h,000h,000h,'k',002h
		db	095h,003h,096h,016h,000h,000h,'p',002h,'Z',005h,084h,018h,000h
		db	000h,'u',001h,095h,003h,0A6h,016h,000h,000h,'v',002h,'Z',005h
		db	0ACh,01Ah,000h,000h,'y',002h,095h,003h,091h,016h,000h,000h,'n'
		db	001h,097h,005h,0DAh,016h,000h,000h,'o',001h,097h,005h,0DEh,016h
		db	000h,000h,'g',002h,0E2h,005h,08Ah,016h,0FFh,000h,'i',001h,0E2h
		db	005h,08Bh,016h,' ',000h,'j',002h,0E2h,005h,089h,016h,0FFh,000h
		db	'w',002h,'D',004h,000h,000h,000h,000h,'Y',001h,'Z',005h,09Ch
		db	018h,000h,000h,'B',000h,095h,003h,0A5h,016h,000h,000h,'S',000h
		db	095h,003h,0A4h,016h,000h,000h,'y',000h,095h,003h,0B1h,'"',000h
		db	000h,'E',000h,097h,005h,09Eh,'"',000h,000h,'M',000h,095h,003h
		db	08Dh,016h,001h,000h,'M',000h,095h,003h,0B2h,'"',000h,000h,'M'
		db	000h,008h,004h,0BDh,'"',000h,000h,'c',000h,095h,003h,08Ch,016h
		db	000h,000h,'e',000h,097h,005h,0EEh,016h,000h,000h,'D',000h,0DAh
		db	007h,000h,000h,000h,000h,'I',000h,0AEh,008h,000h,000h,000h,000h
		db	'L',000h,0D2h,008h,000h,000h,000h,000h,'U',000h,097h,008h,000h
		db	000h,000h,000h,'l',000h,0D2h,006h,000h,000h,000h,000h,'T',000h
		db	'0',006h,000h,000h,000h,000h,'P',000h,095h,003h,0F2h,016h,000h
		db	000h,'X',000h,095h,003h,08Eh,016h,000h,000h,'V',000h,'Z',005h
		db	084h,01Ah,000h,000h,'Q',000h,'Z',005h,0FCh,01Ah,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,002h,'r',005h,095h,016h
		db	001h,000h,'-',002h,'r',005h,095h,016h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,001h,'r',005h,099h,016h,001h,000h
		db	'-',001h,'r',005h,099h,016h,000h,000h,'f',001h,'r',005h,099h
		db	016h,001h,000h,'n',001h,'r',005h,099h,016h,002h,000h,'o',001h
		db	095h,003h,000h,017h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,002h,'r',005h,085h,016h,001h,000h,'+',002h,'r'
		db	005h,085h,016h,001h,000h,'K',002h,'r',005h,085h,016h,003h,000h
		db	'T',002h,'r',005h,085h,016h,000h,000h,'U',002h,'r',005h,085h
		db	016h,002h,000h,'-',002h,'r',005h,085h,016h,000h,000h,'.',002h
		db	'+',005h,085h,016h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,001h,'r',005h,083h,016h,001h,000h,'+',001h,'r',005h
		db	083h,016h,001h,000h,'2',001h,'r',005h,083h,016h,003h,000h,'8'
		db	001h,'r',005h,083h,016h,002h,000h,'-',001h,'r',005h,083h,016h
		db	000h,000h,'.',001h,'+',005h,083h,016h,000h,000h,'f',002h,095h
		db	003h,084h,016h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,002h,'r',005h,093h,016h,001h,000h,'0',002h,'r',005h
		db	093h,016h,000h,000h,'1',002h,'r',005h,093h,016h,001h,000h,'2'
		db	002h,'r',005h,093h,016h,002h,000h,'-',002h,'r',005h,093h,016h
		db	000h,000h,'.',002h,'+',005h,093h,016h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,'c',001h,'r',005h,07Fh,016h,003h,000h
		db	'h',001h,'r',005h,07Fh,016h,005h,000h,'l',001h,'r',005h,07Fh
		db	016h,004h,000h,'m',001h,'r',005h,07Fh,016h,002h,000h,'s',001h
		db	'r',005h,07Fh,016h,001h,000h,'t',001h,'r',005h,07Fh,016h,000h
		db	000h,'m',001h,'Z',005h,0D4h,019h,000h,000h,'s',001h,'Z',005h
		db	0D4h,019h,000h,000h,'t',001h,'Z',005h,0D4h,019h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,001h,08Bh,005h,000h
		db	000h,000h,000h,'!',001h,095h,003h,0A3h,016h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,'d',002h,'r',005h,097h,016h,002h
		db	000h,'-',002h,'r',005h,097h,016h,000h,000h,'+',002h,'r',005h
		db	097h,016h,001h,000h,000h,002h,'r',005h,097h,016h,001h,000h,'.'
		db	002h,'+',005h,097h,016h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,'D',001h,097h,005h,0C2h,016h,000h,000h,'G',001h,097h
		db	005h,0C6h,016h,000h,000h,'B',001h,097h,005h,0CAh,016h,000h,000h
		db	'C',001h,097h,005h,0AAh,016h,000h,000h,'P',001h,097h,005h,0AEh
		db	016h,000h,000h,'A',001h,097h,005h,0B2h,016h,000h,000h,'R',001h
		db	097h,005h,0B6h,016h,000h,000h,'S',001h,097h,005h,0BAh,016h,000h
		db	000h,'T',001h,097h,005h,0BEh,016h,000h,000h,'E',002h,097h,005h
		db	0CEh,016h,000h,000h,'H',002h,097h,005h,0D2h,016h,000h,000h,'F'
		db	002h,097h,005h,0D6h,016h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,'r',005h,0F3h,016h,003h,000h,'0',000h
		db	'r',005h,0F3h,016h,001h,000h,'1',000h,'r',005h,0F3h,016h,002h
		db	000h,'s',000h,'r',005h,0F3h,016h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,002h,'r',005h,090h,016h,001h,000h,'-'
		db	002h,'r',005h,090h,016h,000h,000h,'.',002h,'+',005h,090h,016h
		db	000h,000h,000h,002h,'r',005h,001h,017h,000h,000h,'-',002h,'r'
		db	005h,001h,017h,001h,000h,'.',002h,'+',005h,001h,017h,000h,000h
		db	'i',002h,095h,003h,001h,017h,000h,000h,'-',000h,'r',005h,0BBh
		db	'"',000h,000h,000h,000h,'r',005h,0BBh,'"',001h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,'e',000h,0C2h,00Dh,000h,000h,000h
		db	000h,'x',000h,0F4h,00Dh,000h,000h,000h,000h,'s',000h,095h,003h
		db	002h,017h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	'()'
STR_EMPTY_MACRO_VALUE	label	byte
		db	000h,'[]',000h,'{',000h,'}',000h,';',000h,',',000h,'...',000h
		db	'=',000h,'+=',000h,'-=',000h,'*=',000h,'/=',000h,'%=',000h,'&='
		db	000h,'|=',000h,'^=',000h,'<<=',000h,'>>=',000h,'+',000h,'-'
		db	000h,'*',000h,'/',000h,'%',000h,'&',000h,'|',000h,'^',000h,'<<'
		db	000h,'>>',000h,'?',000h,':',000h,'||',000h,'&&',000h,'==',000h
		db	'!=',000h,'!',000h,'~',000h,'++',000h,'--',000h,'->',000h,'.*'
		db	000h,'->*',000h,'::',000h,'class',000h,'delete',000h,'friend'
		db	000h,'inline',000h,'new',000h,'operator',000h,'overload',000h
		db	'private',000h,'protected',000h,'public',000h,'this',000h,'virtual'
		db	000h,'_cs',000h,'_ds',000h,'_es',000h,'_se'
STR_INCLUDE_GIVEN_MARK	label	byte
		db	'g',000h,'_ss',000h,'asm',000h,'cdecl',000h,'_export',000h,'far'
		db	000h,'huge',000h,'interrupt',000h,'_loadds',000h,'near',000h
		db	'pascal',000h,'_saveregs',000h,'const',000h,'signed',000h,'volatile'
		db	000h,'enum',000h,'void',000h,'auto',000h,'break',000h,'case'
		db	000h,'char',000h,'continue',000h,'default',000h,'do',000h,'double'
		db	000h,'else',000h,'extern',000h,'float',000h,'for',000h,'goto'
		db	000h,'if',000h,'int',000h,'long',000h,'register',000h,'return'
		db	000h,'short',000h,'sizeof',000h,'static',000h,'struct',000h
		db	'switch',000h,'typedef',000h,'union',000h,'unsigned',000h,'while'
		db	000h
STR_CPP	label	byte
		db	'.cpp',000h
STR_BACKSLASH	label	byte
		db	'\',000h,000h
		dd	SCAN_EMPTY
DIRECTIVE_TABLE	label	byte
		db	'~',01Dh,00Bh,000h,0F5h,005h,085h,01Dh,00Ch,000h,'Z',006h,08Bh
		db	01Dh,001h,000h,'9',007h,093h,01Dh,002h,000h,019h,009h,09Ah,01Dh
		db	003h,000h,'m',00Bh,0A0h,01Dh,007h,000h,0FAh,00Bh,0A3h,01Dh,004h
		db	000h,0BEh,00Ch,0A9h,01Dh,005h,000h,0D1h,00Ch,0B0h,01Dh,008h
		db	000h,0E3h,00Ch,0B5h,01Dh,00Ah,000h,'2',00Dh,0BAh,01Dh,006h,000h
		db	090h,00Dh,0C0h,01Dh,009h,000h,0C3h,00Dh
PRAGMA_TABLE	label	byte
		db	'2',001h,0F2h,01Dh,0EEh,001h,0F7h,01Dh,'(',003h,0FEh,01Dh,'9'
		db	003h,007h,01Eh,003h,003h,00Eh,01Eh,015h,003h,016h,01Eh,0F0h
		db	003h,01Bh,01Eh,001h,004h,'$',01Eh,']',004h,'-',01Eh,000h,000h
		db	000h,000h
STR_PRAGMA	label	byte
		db	'pragma',000h,'error',000h,'include',000h
STR_DEFINE	label	byte
		db	'define',000h,'undef',000h,'if',000h,'ifdef',000h,'ifndef',000h
		db	'else',000h,'elif',000h,'endif',000h
STR_LINE	label	byte
		db	'line',000h
STR_MISSING_FUNCTION	label	byte
		db	'missing function identifier',000h
STR_PRAGMA_DIRECTIVE	label	byte
		db	'pragma directive',000h,'warn',000h,'inline',000h,'saveregs'
		db	000h,'option',000h,'startup',000h,'exit',000h,'argsused',000h
		db	'noretval',000h,'codeseg',000h,000h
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
		db	0DAh,'"',0E2h,'"',0E9h,'"',0F3h,'"',0E2h,'"',0E9h,'"',0FBh,'"'
		db	003h,'#',00Ah,'#',014h,'#',01Ch,'###-#5#<#F#N#U#'
C51_OS2_LIBRARIES	label	byte
		db	'_#i#r#}#i#r#',087h,'#',091h,'#',09Ah,'#',0A5h,'#',0AFh,'#'
		db	0B8h,'#',0C3h,'#',0CDh,'#',0D6h,'#',0E1h,'#',0EBh,'#',0F4h,'#'
TASM_PROGRAM_NAME	label	byte
		db	0FFh,'#'
		dw	DGROUP
C53_OPTION_PATH	label	byte
		db	008h,'$'
		dw	DGROUP
LINKER_SWITCH_FLAGS	label	byte
		db	000h,000h,001h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,001h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	'``````TC1.01',000h,000h
LINK_LIBRARY_ARG_SEEN	label	byte
		db	000h,000h,'c0t'
STR_OBJ_2	label	byte
		db	'.obj',000h,'cs'
SPECIAL_NAME	label	byte
		db	'.lib',000h,'maths.lib',000h,'c0s.obj',000h,'c0m.obj',000h,'cm.lib'
		db	000h,'mathm.lib',000h,'c0c.obj',000h,'cc.lib',000h,'mathc.lib'
		db	000h,'c0l.obj',000h,'cl.lib',000h,'mathl.lib',000h,'c0h.obj'
		db	000h,'ch.lib',000h,'mathh.lib',000h,'c0t2s.obj',000h,'cs2s.lib'
		db	000h,'maths2.lib',000h,'c0s2s.obj',000h,'c0m2s.obj',000h,'cm2s.lib'
		db	000h,'mathm2.lib',000h,'c0c2s.obj',000h,'cc2s.lib',000h,'mathc2.lib'
		db	000h,'c0l2s.obj',000h,'cl2s.lib',000h,'mathl2.lib',000h,'c0h2s.obj'
		db	000h,'ch2s.lib',000h,'mathh2.lib',000h,'tasm.exe',000h,'turboc.cfg'
		db	000h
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
		db	'R&'
		dw	DGROUP
		db	000h,000h,'[&'
		dw	DGROUP
		db	000h,000h,'e&'
		dw	DGROUP
		db	000h,001h,'p&'
		dw	DGROUP
		db	001h,000h,'|&'
		dw	DGROUP
		db	001h,001h,086h,'&'
		dw	DGROUP
		db	001h,001h
PSEUDO_REGISTER_TABLE	label	byte
		db	08Fh,'&',000h,000h,006h,000h,000h,000h,093h,'&',002h,000h,006h
		db	002h,006h,000h,097h,'&',004h,000h,006h,003h,002h,000h,09Bh,'&'
		db	006h,000h,006h,001h,004h,000h,09Fh,'&',008h,000h,006h,006h,00Ah
		db	000h,0A3h,'&',009h,000h,006h,007h,00Ch,000h,0A7h,'&',00Ah,000h
		db	006h,005h,008h,000h,0ABh,'&',00Bh,000h,006h,004h,018h,000h,0AFh
		db	'&',00Ch,000h,006h,010h,010h,000h,0B3h,'&',00Dh,000h,006h,013h
		db	00Eh,000h,0B7h,'&',00Eh,000h,006h,011h,014h,000h,0BBh,'&',00Fh
		db	000h,006h,012h,01Ah,000h,0BFh,'&',000h,000h,002h,008h,000h,000h
		db	0C3h,'&',004h,000h,002h,00Bh,002h,000h,0C7h,'&',006h,000h,002h
		db	009h,004h,000h,0CBh,'&',002h,000h,002h,00Ah,006h,000h,0CFh,'&'
		db	001h,000h,002h,00Ch,001h,000h,0D3h,'&',005h,000h,002h,00Fh,003h
		db	000h,0D7h,'&',007h,000h,002h,00Dh,005h,000h,0DBh,'&',003h,000h
		db	002h,00Eh,007h,000h,0DFh,'&',0FFh,0FFh,006h,000h,016h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,'__TINY__'
STR_EMPTY_3	label	byte
		db	000h,'__SMALL__',000h,'__MEDIUM__',000h,'__COMPACT__',000h,'__LARGE__'
		db	000h,'__HUGE__',000h,'_AX',000h,'_DX',000h,'_BX',000h,'_CX'
		db	000h,'_SI',000h,'_DI',000h,'_BP',000h,'_SP',000h,'_ES',000h
		db	'_DS',000h,'_CS',000h,'_SS',000h,'_AL',000h,'_BL',000h,'_CL'
		db	000h,'_DL',000h,'_AH',000h,'_BH',000h,'_CH',000h,'_DH',000h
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
		db	'B,y',000h,'D,t',000h,'H,t',000h,'L,t',000h,'P,t',000h,'T,t'
		db	000h,'X,t',000h,'\,y',000h,'_,y',000h,'b,t',000h,'f,y',000h
		db	'i,y',000h,'l,y',000h,'o,t',000h,'u,y',000h,'x,y',000h,'{,t'
		db	000h,080h,',t',000h,084h,',y',000h,087h,',y',000h,08Ah,',t'
		db	000h,08Eh,',t',000h,092h,',t',000h,096h,',t',000h,09Ah,',t'
		db	000h,09Eh,',v',000h,0A3h,',v',000h,0A9h,',v',000h,0AFh,',y'
		db	000h,0B2h,',t',000h,0B6h,',y',000h,0B9h,',t',000h,0BDh,',t'
		db	000h,0C1h,',t',000h,'Y,t',000h,0C4h,',t',000h,0C8h,',y',000h
		db	0CBh,',y',000h,0CEh,',t',000h,0D2h,',y',000h,0D5h,',y',000h
		db	0D8h,',t',000h,0DBh,',x',000h,0E1h,',y',000h,0E4h,',t',000h
		db	0EAh,',y',000h,0EDh,',t',000h,0F3h,',t',000h,0F9h,',t',000h
		db	0FEh,',t',000h,003h,'-t',000h,009h,'-}',000h,00Dh,'-t',000h
		db	012h,'-t',000h,018h,'-t',000h,01Dh,'-t',000h,'#-t',000h,'(-t'
		db	000h,'.-t',000h,'5-t',000h,'=-t',000h,'C-t',000h,'H-t',000h
		db	'N-t',000h,'T-t',000h,'[-t',000h,'`-t',000h,'f-t',000h,'l-t'
		db	000h,'r-t',000h,'y-t',000h,07Fh,'-t',000h,086h,'-t',000h,08Bh
		db	'-t',000h,091h,'-t',000h,099h,'-t',000h,09Fh,'-t',000h,0A4h
		db	'-t',000h,0AAh,'-t',000h,0B0h,'-t',000h,0B7h,'-t',000h,0BBh
		db	'-t',000h,0C0h,'-t',000h,0C6h,'-t',000h,0CDh,'-t',000h,0D4h
		db	'-t',000h,0DBh,'-t',000h,0E2h,'-t',000h,0E9h,'-t',000h,0EFh
		db	'-t',000h,0F4h,'-t',000h,0F9h,'-t',000h,0FFh,'-t',000h,006h
		db	'.t',000h,00Dh,'.t',000h,013h,'.t',000h,01Ah,'.t',000h,01Fh
		db	'.t',000h,'&.t',000h,'-.t',000h,'5.t',000h,'<.t',000h,'C.t'
		db	000h,'I.t',000h,'O.t',000h,'W.t',000h,'^.t',000h,'d.t',000h
		db	'k.t',000h,'q.t',000h,'u.t',000h,'{.t',000h,082h,'.t',000h,087h
		db	'.t',000h,08Dh,'.t',000h,092h,'.t',000h,098h,'.t',000h,09Eh
		db	'.t',000h,0A5h,'.t',000h,0AAh,'.t',000h,0B0h,'.t',000h,0B5h
		db	'.t',000h,0BAh,'.t',000h,0C2h,'.t',000h,0C8h,'.t',000h,0D0h
		db	'.t',000h,'z-t',000h,08Ch,'-t',000h,0D4h,'.t',000h,0D7h,'.t'
		db	000h,0DBh,'.v',000h,0DFh,'.v',000h,0E4h,'.v',000h,'S.t',000h
		db	0E9h,'.t',000h,0EEh,'.t',000h,0F3h,'.w',005h,0F6h,'.w',009h
		db	0FAh,'.w',004h,0FDh,'.w',008h,001h,'/w',00Ch,004h,'/w',016h
		db	009h,'/w',00Ah,00Ch,'/w',003h,00Fh,'/w',007h,013h,'/w',002h
		db	016h,'/w',006h,01Ah,'/w',001h,01Eh,'/w',008h,'"/w',004h,027h
		db	'/w',009h,'+/w',005h,'0/w',00Dh,'4/w',00Bh,'8/w',006h,'</w'
		db	002h,'A/w',007h,'E/w',003h,'J/w',00Fh,'N/w',013h,'R/w',011h
		db	'V/w',00Bh,'Z/w',00Eh,']/w',012h,'`/w',012h,'d/w',013h,'h/w'
		db	010h,'k/w',00Ah,'n/t',000h,'s/t',000h,'w/t',000h,'{/t',000h
		db	07Fh,'/t',000h,085h,'/t',000h,089h,'/|',000h,08Eh,'/v',000h
		db	093h,'/v',000h,099h,'/v',000h,09Fh,'/w',017h,0A4h,'/w',014h
		db	0AAh,'/w',015h,0B1h,'/w',015h,0B8h,'/w',014h,0BEh,'/t',000h
		db	0C2h,'/t',000h,0C6h,'/v',000h,0CBh,'/v',000h,0D1h,'/v',000h
		db	08Dh,'-t',000h,0D7h,'/~',000h,0DCh,'/t',000h,0E0h,'/t',000h
		db	'[.t',000h,0E4h,'/t',000h,0E8h,'/v',000h,0EDh,'/v',000h,0F3h
		db	'/v',000h,0F9h,'/t',000h,0FDh,'/t',000h,002h,'0t',000h,007h
		db	'0',080h,000h,00Bh,'0t',000h,010h,'0t',000h,016h,'0t',000h,01Ch
		db	'0t',000h,' 0t',000h,'$0u',000h,'(0u',000h,'-0u',000h,'30u'
		db	000h,'90u',000h,0EFh,'.t',000h,'>0t',000h,'B0t',000h,'F0t',000h
		db	'K0t',000h,'O0t',000h,'S0t',000h,'W0v',000h,'\0v',000h,'b0v'
		db	000h,'h0t',000h,'l0',07Fh,000h,'r0t',000h,'@-y',000h,'v0t',000h
		db	'{0y',000h,'~0y',000h,081h,'0t',000h,085h,'0t',000h,089h,'0t'
		db	000h,08Dh,'0v',000h,092h,'0v',000h,098h,'0v',000h,0ACh,'-t'
		db	000h,09Eh,'0t',000h,0A3h,'0t',000h,0A8h,'0t',000h,0ABh,'.t'
		db	000h,0DCh,',x',000h,0ADh,'0t',000h,0B2h,'0t',000h,0B7h,'0t'
		db	000h
ASM_KEYWORD_COMPARE_FUNC	label	byte
		dd	BCC_NAME_COMPARE
		db	'$',000h,'aaa',000h,'aad',000h,'aam',000h,'aas',000h,'adc',000h
		db	'add',000h,'ah',000h,'al',000h,'and',000h,'ax',000h,'bh',000h
		db	'bl',000h,'bound',000h,'bp',000h,'bx',000h,'call',000h,'cbw'
		db	000h,'ch',000h,'cl',000h,'clc',000h,'cld',000h,'cli',000h,'cmc'
		db	000h,'cmp',000h,'cmps',000h,'cmpsb',000h,'cmpsw',000h,'cs',000h
		db	'cwd',000h,'cx',000h,'daa',000h,'das',000h,'db',000h,'dec',000h
		db	'dh',000h,'di',000h,'div',000h,'dl',000h,'ds',000h,'dw',000h
		db	'dword',000h,'dx',000h,'enter',000h,'es',000h,'extrn',000h,'f2xm1'
		db	000h,'fabs',000h,'fadd',000h,'faddp',000h,'far',000h,'fbld'
		db	000h,'fbstp',000h,'fchs',000h,'fclex',000h,'fcom',000h,'fcomp'
		db	000h,'fcompp',000h,'fdecstp',000h,'fdisi',000h,'fdiv',000h,'fdivp'
		db	000h,'fdivr',000h,'fdivrp',000h,'feni',000h,'ffree',000h,'fiadd'
		db	000h,'ficom',000h,'ficomp',000h,'fidiv',000h,'fidivr',000h,'fild'
		db	000h,'fimul',000h,'fincstp',000h,'finit',000h,'fist',000h,'fistp'
		db	000h,'fisub',000h,'fisubr',000h,'fld',000h,'fld1',000h,'fldcw'
		db	000h,'fldenv',000h,'fldl2e',000h,'fldl2t',000h,'fldlg2',000h
		db	'fldln2',000h,'fldpi',000h,'fldz',000h,'fmul',000h,'fmulp',000h
		db	'fnclex',000h,'fndisi',000h,'fneni',000h,'fninit',000h,'fnop'
		db	000h,'fnsave',000h,'fnstcw',000h,'fnstenv',000h,'fnstsw',000h
		db	'fpatan',000h,'fprem',000h,'fptan',000h,'frndint',000h,'frstor'
		db	000h,'fsave',000h,'fscale',000h,'fsqrt',000h,'fst',000h,'fstcw'
		db	000h,'fstenv',000h,'fstp',000h,'fstsw',000h,'fsub',000h,'fsubp'
		db	000h,'fsubr',000h,'fsubrp',000h,'ftst',000h,'fwait',000h,'fxam'
		db	000h,'fxch',000h,'fxtract',000h,'fyl2x',000h,'fyl2xp1',000h
		db	'hlt',000h,'in',000h,'inc',000h,'ins',000h,'insb',000h,'insw'
		db	000h,'into',000h,'iret',000h,'ja',000h,'jae',000h,'jb',000h
		db	'jbe',000h,'jc',000h,'jcxz',000h,'je',000h,'jg',000h,'jge',000h
		db	'jl',000h,'jle',000h,'jmp',000h,'jna',000h,'jnae',000h,'jnb'
		db	000h,'jnbe',000h,'jnc',000h,'jne',000h,'jng',000h,'jnge',000h
		db	'jnl',000h,'jnle',000h,'jno',000h,'jnp',000h,'jns',000h,'jnz'
		db	000h,'jo',000h,'jp',000h,'jpe',000h,'jpo',000h,'js',000h,'jz'
		db	000h,'lahf',000h,'lar',000h,'lds',000h,'lea',000h,'leave',000h
		db	'les',000h,'lock',000h,'lods',000h,'lodsb',000h,'lodsw',000h
		db	'loop',000h,'loope',000h,'loopne',000h,'loopnz',000h,'loopz'
		db	000h,'lsl',000h,'mov',000h,'movs',000h,'movsb',000h,'movsw'
		db	000h,'near',000h,'neg',000h,'not',000h,'out',000h,'outs',000h
		db	'outsb',000h,'outsw',000h,'pop',000h,'popa',000h,'popf',000h
		db	'ptr',000h,'push',000h,'pusha',000h,'pushf',000h,'rcl',000h
		db	'rcr',000h,'rep',000h,'repe',000h,'repne',000h,'repnz',000h
		db	'repz',000h,'rol',000h,'ror',000h,'sahf',000h,'sal',000h,'sar'
		db	000h,'sbb',000h,'scas',000h,'scasb',000h,'scasw',000h,'shl'
		db	000h,'short',000h,'shr',000h,'smsw',000h,'sp',000h,'ss',000h
		db	'stc',000h,'std',000h,'sti',000h,'stos',000h,'stosb',000h,'stosw'
		db	000h,'test',000h,'verr',000h,'verw',000h,'xchg',000h,'xlat'
		db	000h,'xor',000h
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
		db	000h,000h,000h,000h,' 4',027h,'4',027h,'4.4',000h,000h,000h
		db	000h,'34',000h,000h,000h,000h,000h,000h,000h,000h,';4extern'
		db	000h,'static',000h,'auto',000h,'typedef',000h,'register',000h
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
		db	001h,'padd@',000h,'psub@',000h,'psba@',000h,'pada@',000h,'psbp@'
		db	000h
STR_SCOPY_2	label	byte
		db	'scopy@',000h,'ftol@',000h,000h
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
		db	015h,010h,000h,000h,000h,000h,000h,000h,000h,'!M',0FEh,000h
		db	000h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,000h
		db	000h,004h,000h,'!M',0FEh,000h,000h,0C1h,003h,000h,002h,002h
		db	00Ah,00Ah,00Ah,000h,000h,000h,001h,000h,005h,000h,'!M',0FEh
		db	000h,010h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h
		db	000h,000h,004h,000h,'!M',0FEh,000h,010h,0C1h,003h,000h,002h
		db	002h,00Ah,00Ah,00Ah,000h,000h,000h,001h,000h,005h,000h,'%M'
		db	003h,000h,012h,000h,003h,000h,004h,004h,000h,000h,000h,000h
		db	0DEh,0C1h,0D8h,0C0h,0D8h,000h,'%M',003h,000h,012h,000h,003h
		db	000h,005h,005h,000h,000h,000h,000h,0DEh,0C1h,0D8h,0C0h,0DCh
		db	000h,'%M',003h,000h,012h,000h,003h,000h,006h,006h,000h,000h
		db	000h,000h,0DEh,0C1h,0D8h,0C0h,0DCh,000h,'*M',0FEh,000h,010h
		db	'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,010h,000h
		db	014h,000h,'*M',0FEh,000h,010h,0C1h,003h,000h,002h,002h,00Ah
		db	00Ah,00Ah,000h,000h,000h,011h,000h,015h,000h,'.M',0FEh,000h
		db	000h,'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,'('
		db	000h,',',000h,'.M',0FEh,000h,000h,0C1h,003h,000h,002h,002h,00Ah
		db	00Ah,00Ah,000h,000h,000h,')',000h,'-',000h,'.M',0FEh,000h,000h
		db	'A',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,'(',000h
		db	',',000h,'.M',0FEh,000h,000h,0C1h,003h,000h,002h,002h,00Ah,00Ah
		db	00Ah,000h,000h,000h,')',000h,'-',000h,'2M',003h,000h,002h,000h
		db	003h,000h,004h,004h,000h,000h,000h,000h,0DEh,0E9h,0D8h,0E0h
		db	0D8h,' 2M',003h,000h,002h,000h,003h,000h,005h,005h,000h,000h
		db	000h,000h,0DEh,0E9h,0D8h,0E0h,0DCh,' 2M',003h,000h,002h,000h
		db	003h,000h,006h,006h,000h,000h,000h,000h,0DEh,0E9h,0D8h,0E0h
		db	0DCh,' 7M',003h,000h,002h,000h,003h,000h,004h,004h,000h,000h
		db	000h,000h,0DEh,0E1h,0D8h,0E8h,0D8h,'(7M',003h,000h,002h,000h
		db	003h,000h,005h,005h,000h,000h,000h,000h,0DEh,0E1h,0D8h,0E8h
		db	0DCh,'(7M',003h,000h,002h,000h,003h,000h,006h,006h,000h,000h
		db	000h,000h,0DEh,0E1h,0D8h,0E8h,0DCh,'(=M',0FEh,000h,000h,'A'
		db	003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,018h,000h
		db	01Ch,000h,'=M',0FEh,000h,000h,0C1h,003h,000h,002h,002h,00Ah
		db	00Ah,00Ah,000h,000h,000h,019h,000h,01Dh,000h,'AM',002h,000h
		db	010h,000h,003h,000h,001h,001h,001h,01Bh,001h,000h,0F6h,000h
		db	'(',000h,000h,000h,'AM',002h,000h,010h,000h,003h,000h,002h,002h
		db	009h,019h,009h,001h,000h,000h,'(',000h,000h,000h,'FM',003h,000h
		db	012h,000h,003h,000h,004h,004h,000h,000h,000h,000h,0DEh,0C9h
		db	0D8h,0C8h,0D8h,008h,'FM',003h,000h,012h,000h,003h,000h,005h
		db	005h,000h,000h,000h,000h,0DEh,0C9h,0D8h,0C8h,0DCh,008h,'FM'
		db	003h,000h,012h,000h,003h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0C9h,0D8h,0C8h,0DCh,008h,'KM',002h,000h,000h,000h,003h
		db	000h,001h,001h,009h,01Ch,001h,000h,0F6h,000h,'8',000h,000h,000h
		db	'KM',002h,000h,000h,000h,003h,000h,002h,002h,009h,01Ah,009h
		db	001h,0F7h,000h,'8',000h,000h,000h,'PM',003h,000h,002h,000h,003h
		db	000h,004h,004h,000h,000h,000h,000h,0DEh,0F9h,0D8h,0F0h,0D8h
		db	'0PM',003h,000h,002h,000h,003h,000h,005h,005h,000h,000h,000h
		db	000h,0DEh,0F9h,0D8h,0F0h,0DCh,'0PM',003h,000h,002h,000h,003h
		db	000h,006h,006h,000h,000h,000h,000h,0DEh,0F9h,0D8h,0F0h,0DCh
		db	'0UM',003h,000h,002h,000h,003h,000h,004h,004h,000h,000h,000h
		db	000h,0DEh,0F1h,0D8h,0F8h,0D8h,'8UM',003h,000h,002h,000h,003h
		db	000h,005h,005h,000h,000h,000h,000h,0DEh,0F1h,0D8h,0F8h,0DCh
		db	'8UM',003h,000h,002h,000h,003h,000h,006h,006h,000h,000h,000h
		db	000h,0DEh,0F1h,0D8h,0F8h,0DCh,'8LM',002h,000h,000h,000h,003h
		db	000h,001h,001h,009h,01Ch,009h,001h,0F6h,000h,'0',000h,000h,000h
		db	'LM',002h,000h,000h,000h,003h,000h,002h,002h,009h,01Ah,009h
		db	001h,0F7h,000h,'0',000h,000h,000h,'LM',002h,000h,000h,000h,003h
		db	000h,001h,001h,009h,01Ch,001h,001h,0F6h,000h,'0',000h,000h,000h
		db	'LM',002h,000h,000h,000h,003h,000h,002h,002h,009h,01Ah,00Bh
		db	002h,0F7h,000h,'0',000h,000h,000h,'KM',002h,000h,000h,000h,003h
		db	000h,001h,001h,009h,01Ch,001h,000h,0F6h,000h,'8',000h,000h,000h
		db	'KM',002h,000h,000h,000h,003h,000h,002h,002h,009h,01Ah,00Bh
		db	002h,0F7h,000h,'8',000h,000h,000h,'[M',0FEh,000h,000h,001h,003h
		db	000h,001h,001h,01Eh,007h,00Ch,000h,000h,000h,000h,000h,' ',000h
		db	'[M',0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah
		db	000h,000h,000h,001h,000h,' ',000h,'_M',0FEh,000h,000h,001h,003h
		db	000h,001h,001h,01Eh,007h,00Ch,000h,000h,000h,000h,000h,'(',000h
		db	'_M',0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah
		db	000h,000h,000h,001h,000h,'(',000h,'cM',0FEh,000h,000h,001h,003h
		db	000h,001h,001h,01Eh,007h,00Ch,000h,000h,000h,000h,000h,'8',000h
		db	'cM',0FEh,000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah
		db	000h,000h,000h,001h,000h,'8',000h,'gM',0FEh,000h,010h,'A',003h
		db	000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,' ',000h,'$',000h
		db	'gM',0FEh,000h,010h,'A',003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,'!',000h,'%',000h,'kM',0FEh,000h,010h,'A',003h,000h
		db	001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,008h,000h,00Ch,000h
		db	'kM',0FEh,000h,010h,'A',003h,000h,002h,002h,00Ah,00Ah,00Ah,000h
		db	000h,000h,009h,000h,00Dh,000h,'nM',0FEh,000h,010h,'A',003h,000h
		db	001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,'0',000h,'4',000h,'nM'
		db	0FEh,000h,010h,'A',003h,000h,002h,002h,00Ah,00Ah,00Ah,000h,000h
		db	000h,'1',000h,'5',000h,'rM',002h,000h,000h,001h,003h,000h,001h
		db	001h,00Ch,000h,00Ch,000h,0F6h,000h,018h,000h,000h,000h,'rM'
		db	002h,000h,000h,001h,003h,000h,002h,002h,00Ah,000h,00Ah,000h
		db	0F7h,000h,018h,000h,000h,000h,'vM',003h,000h,002h,000h,003h
		db	000h,006h,006h,000h,000h,000h,000h,0D9h,0E0h,000h,000h,000h
		db	000h,'{M',0FEh,000h,000h,001h,003h,000h,001h,001h,00Ch,000h
		db	00Ch,000h,0F6h,000h,010h,000h,000h,000h,'{M',0FEh,000h,000h
		db	001h,003h,000h,002h,002h,00Ah,000h,00Ah,000h,0F7h,000h,010h
		db	000h,000h,000h,07Fh,'M',0FEh,000h,000h,001h,003h,000h,002h,002h
		db	01Dh,007h,00Ah,000h,000h,000h,001h,000h,018h,000h,083h,'M',0FEh
		db	000h,000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h,000h
		db	000h,001h,000h,010h,000h,087h,'M',002h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	08Dh,'M',0FFh,000h,000h,001h,003h,000h,001h,001h,00Ch,000h,00Ch
		db	000h,000h,000h,000h,000h,000h,000h,08Dh,'M',0FFh,000h,000h,001h
		db	003h,000h,002h,002h,00Ah,000h,00Ah,000h,000h,000h,000h,000h
		db	000h,000h,091h,'M',0FFh,000h,000h,001h,003h,000h,001h,001h,00Ch
		db	000h,00Ch,000h,000h,000h,000h,000h,000h,000h,091h,'M',0FFh,000h
		db	000h,001h,003h,000h,002h,002h,00Ah,000h,00Ah,000h,000h,000h
		db	000h,000h,000h,000h,095h,'M',003h,000h,002h,000h,000h,000h,004h
		db	002h,000h,000h,000h,000h,000h,000h,000h,000h,0DFh,000h,095h
		db	'M',003h,000h,002h,000h,000h,000h,005h,002h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0DBh,000h,095h,'M',003h,000h,002h,000h,000h
		db	000h,006h,005h,000h,000h,000h,000h,000h,000h,000h,000h,0DFh
		db	'(',09Ah,'M',003h,000h,006h,000h,003h,000h,002h,004h,000h,000h
		db	000h,000h,000h,000h,000h,000h,0DFh,018h,09Ah,'M',003h,000h,006h
		db	000h,003h,000h,003h,005h,000h,000h,000h,000h,000h,000h,000h
		db	000h,0DBh,018h,09Ah,'M',003h,000h,006h,000h,003h,000h,005h,006h
		db	000h,000h,000h,000h,000h,000h,000h,000h,0DFh,'8',0A0h,'M',003h
		db	000h,006h,000h,003h,000h,002h,002h,000h,000h,000h,000h,000h
		db	000h,000h,000h,0DFh,010h,0A0h,'M',003h,000h,006h,000h,003h,000h
		db	003h,003h,000h,000h,000h,000h,000h,000h,000h,000h,0DBh,018h
		db	0A0h,'M',003h,000h,006h,000h,003h,000h,005h,005h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,0A5h,'M',003h,000h,002h,000h
		db	000h,000h,004h,004h,000h,000h,000h,000h,000h,000h,0D9h,0C0h
		db	0D9h,000h,0A5h,'M',003h,000h,002h,000h,000h,000h,005h,005h,000h
		db	000h,000h,000h,000h,000h,0D9h,0C0h,0DDh,000h,0A5h,'M',003h,000h
		db	002h,000h,000h,000h,006h,006h,000h,000h,000h,000h,000h,000h
		db	0D9h,0C0h,0DBh,'(',0A9h,'M',003h,000h,006h,000h,000h,000h,004h
		db	004h,000h,000h,000h,000h,000h,000h,0DDh,0D0h,0D9h,010h,0A9h
		db	'M',003h,000h,006h,000h,000h,000h,005h,005h,000h,000h,000h,000h
		db	000h,000h,0DDh,0D0h,0DDh,010h,0ADh,'M',003h,000h,006h,000h,000h
		db	000h,004h,004h,000h,000h,000h,000h,000h,000h,0DDh,0D8h,0D9h
		db	018h,0ADh,'M',003h,000h,006h,000h,000h,000h,005h,005h,000h,000h
		db	000h,000h,000h,000h,0DDh,0D8h,0DDh,018h,0ADh,'M',003h,000h,006h
		db	000h,000h,000h,006h,006h,000h,000h,000h,000h,000h,000h,0DDh
		db	0D8h,0DBh,'8',000h,000h,000h,000h,000h,000h,003h,000h,000h,000h
		db	009h,000h,009h,001h,000h,000h,000h,000h,000h,000h,0B2h,'M',002h
		db	000h,000h,'@',000h,000h,002h,002h,00Bh,001h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0B2h,'M',002h,000h,000h,'@',000h,000h,002h
		db	002h,00Bh,009h,000h,000h,000h,000h,000h,000h,000h,000h,0B6h
		db	'M',002h,000h,000h,'@',000h,000h,002h,002h,001h,00Bh,001h,000h
		db	000h,000h,000h,000h,000h,000h,0B6h,'M',002h,000h,000h,'@',000h
		db	000h,002h,002h,009h,00Bh,009h,000h,000h,000h,000h,000h,000h
		db	000h,0B9h,'M',002h,000h,008h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,0BDh,'M',001h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,00Ah,000h,09Ch,000h,000h
		db	000h,000h,000h,0C3h,'M',002h,000h,000h,004h,004h,000h,002h,002h
		db	00Ah,000h,009h,000h,0FFh,000h,010h,000h,000h,000h,0C3h,'M',002h
		db	000h,000h,004h,004h,000h,002h,002h,010h,010h,009h,000h,0FFh
		db	000h,018h,000h,000h,000h,0C3h,'M',001h,000h,009h,004h,004h,000h
		db	002h,000h,000h,000h,009h,000h,000h,000h,000h,000h,000h,000h
		db	0C3h,'M',003h,000h,009h,004h,004h,000h,002h,000h,000h,000h,009h
		db	000h,000h,000h,000h,000h,000h,000h,0C8h,'M',002h,000h,008h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,0CBh,'M',001h,000h,008h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,0C8h,'M',002h,000h
		db	009h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0C8h,'M',002h,000h,009h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,003h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,0CEh,'M',001h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,0C9h,000h,000h,000h
		db	000h,000h,0D4h,'M',0FFh,000h,000h,000h,000h,000h,002h,002h,000h
		db	000h,010h,000h,000h,000h,000h,000h,000h,000h,0D8h,'M',0FEh,000h
		db	'@@',004h,000h,001h,001h,00Ch,00Ch,000h,000h,000h,000h,'8',000h
		db	'<',000h,0D8h,'M',0FEh,000h,'@',0C0h,004h,000h,002h,002h,00Ah
		db	00Ah,000h,000h,000h,000h,'9',000h,'=',000h,0DCh,'M',003h,000h
		db	002h,000h,004h,000h,004h,004h,000h,000h,000h,000h,0DEh,0D9h
		db	0D8h,0D8h,0D8h,018h,0DCh,'M',003h,000h,002h,000h,004h,000h,005h
		db	005h,000h,000h,000h,000h,0DEh,0D9h,0D8h,0D8h,0DCh,018h,0DCh
		db	'M',003h,000h,002h,000h,004h,000h,006h,006h,000h,000h,000h,000h
		db	0DEh,0D9h,0D8h,0D8h,0DCh,018h,0E2h,'M',0FEh,000h,'@@',004h,000h
		db	001h,001h,00Ch,00Ch,000h,000h,000h,000h,084h,000h,0A8h,000h
		db	0E2h,'M',0FEh,000h,'@@',004h,000h,002h,002h,00Ah,00Ah,000h,000h
		db	000h,000h,085h,000h,0A9h,000h,0E7h,'M',003h,000h,002h,000h,004h
		db	000h,004h,004h,000h,000h,000h,000h,0D9h,0E4h,000h,000h,000h
		db	000h,0E7h,'M',003h,000h,002h,000h,004h,000h,005h,005h,000h,000h
		db	000h,000h,0D9h,0E4h,000h,000h,000h,000h,0E7h,'M',003h,000h,002h
		db	000h,004h,000h,006h,006h,000h,000h,000h,000h,0D9h,0E4h,000h
		db	000h,000h,000h,0ECh,'M',003h,000h,002h,000h,000h,000h,004h,000h
		db	000h,000h,000h,000h,0D9h,0EEh,000h,000h,000h,000h,0F1h,'M',003h
		db	000h,002h,000h,000h,000h,004h,000h,000h,000h,000h,000h,0D9h
		db	0E8h,000h,000h,000h,000h,0A5h,'M',003h,000h,002h,000h,000h,000h
		db	006h,006h,000h,000h,000h,000h,000h,000h,0D9h,0C0h,000h,000h
		db	0F6h,'M',003h,000h,002h,000h,000h,000h,006h,006h,000h,000h,000h
		db	000h,0DDh,0C0h,000h,000h,000h,000h,0FCh,'M',003h,000h,002h,000h
		db	000h,000h,006h,006h,000h,000h,000h,000h,0D9h,0F6h,000h,000h
		db	000h,000h,003h,'N',003h,000h,002h,000h,000h,000h,002h,002h,000h
		db	000h,000h,000h,000h,000h,0DFh,0E0h,0DDh,'8',009h,'N',002h,000h
		db	002h,000h,000h,000h,000h,000h,000h,000h,000h,000h,0DDh,0D8h
		db	000h,000h,000h,000h,014h,'N',002h,000h,002h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,0D9h,0C9h,000h,000h,000h,000h,01Fh
		db	'N',004h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0C8h,000h,000h,000h,000h,000h,'%N',0FFh,000h,'@@',000h,000h
		db	000h,001h,00Ch,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	'%N',0FFh,000h,'@@',000h,000h,000h,002h,00Ah,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,'*N',002h,000h,000h,000h,003h
		db	000h,002h,002h,000h,000h,00Ah,000h,08Dh,000h,000h,000h,000h
		db	000h,'.N',002h,000h,000h,000h,000h,000h,002h,003h,000h,000h
		db	000h,000h,0C4h,000h,000h,000h,000h,000h,'2N',0FEh,000h,000h
		db	'@',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,000h,000h
		db	000h,000h,'2N',0FEh,000h,000h,'@',003h,000h,002h,002h,00Ah,00Ah
		db	010h,000h,000h,000h,000h,000h,000h,000h,'2N',0FEh,000h,000h
		db	'A',003h,000h,002h,002h,010h,010h,010h,000h,000h,000h,000h,000h
		db	000h,000h,'6N',0FEh,000h,000h,000h,003h,000h,002h,002h,00Ah
		db	00Ah,00Ah,000h,000h,000h,085h,000h,000h,000h,'2N',0FEh,000h
		db	004h,'@',003h,000h,001h,001h,00Ch,00Ch,00Ch,000h,000h,000h,000h
		db	000h,000h,000h,'2N',0FEh,000h,004h,'@',003h,000h,002h,002h,010h
		db	010h,010h,000h,000h,000h,000h,000h,000h,000h,'2N',0FEh,000h
		db	004h,'@',003h,000h,003h,003h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,'2N',0FEh,000h,004h,000h,003h,000h,004h,004h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,'2N',0FEh
		db	000h,004h,000h,003h,000h,005h,005h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,'2N',0FEh,000h,004h,000h,003h,000h
		db	006h,006h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	';N',001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,0CAh,000h,0CBh,000h,';N',001h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,0C2h,000h
		db	0C3h,000h,'?N',001h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,0CFh,000h,000h,000h,000h,000h,0C8h,'M',002h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,'"M',004h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,'DN'
		db	001h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0FAh,000h,000h,000h,000h,000h,'HN',001h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,0FBh,000h,000h,000h,000h
		db	000h,'LN',001h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	009h,000h,09Fh,000h,000h,000h,000h,000h,'QN',001h,000h,000h
		db	000h,000h,000h,000h,000h,002h,000h,009h,000h,09Eh,000h,000h
		db	000h,000h,000h,'2N',001h,000h,000h,001h,003h,000h,002h,001h
		db	00Ch,000h,01Fh,000h,098h,000h,000h,000h,000h,000h,'VN',001h
		db	000h,000h,001h,003h,000h,002h,001h,001h,000h,009h,000h,098h
		db	000h,000h,000h,000h,000h,'ZN',001h,000h,000h,001h,003h,000h
		db	003h,002h,009h,000h,009h,001h,099h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,008h,000h,004h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	008h,000h,004h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,008h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,008h,000h,000h,000h,000h,000h,000h,000h
		db	000h,005h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	008h,' ',004h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,008h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,002h,000h,000h,000h,006h,006h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,002h
		db	000h,004h,000h,006h,006h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,000h,002h
		db	009h,00Bh,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,' ',004h,000h,000h,002h,00Dh,00Fh,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h
		db	000h,002h,009h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,' ',004h,000h,000h,002h,00Bh,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	' ',004h,000h,000h,002h,00Fh,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,000h,001h,001h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,' ',004h,000h,000h,001h,003h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,000h
		db	001h,005h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,' ',004h,000h,000h,001h,007h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h
		db	000h,000h,002h,00Dh,015h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,' ',004h,000h,000h,002h,011h,015h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,' ',004h,000h,000h,002h,012h,015h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,000h,002h
		db	012h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,' ',004h,000h,002h,000h,000h,000h,009h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,' ',004h,000h
		db	002h,000h,000h,000h,00Bh,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,' ',004h,000h,002h,000h,000h,000h,00Fh
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	' ',004h,000h,002h,000h,000h,000h,00Dh,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,' ',004h,000h,002h,000h,000h
		db	000h,012h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,' ',004h,000h,002h,000h,000h,000h,015h,000h,000h,000h
		db	000h,000h,000h,000h,'^N',000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,0F3h,000h,000h,000h,000h,000h,'bN'
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	0F3h,000h,000h,000h,000h,000h,'gN',000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,0F2h,000h,000h,000h,000h
		db	000h,'mN',000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,0AEh,000h,000h,000h,000h,000h,'sN',000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,0A4h,000h,000h
		db	000h,000h,000h,'yN',000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,0A5h,000h,000h,000h,000h,000h,07Fh,'N',000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,0A6h
		db	000h,000h,000h,000h,000h,085h,'N',000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,0AAh,000h,000h,000h,000h,000h
		db	08Bh,'N',000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,0ABh,000h,000h,000h,000h,000h,091h,'N',000h,000h,000h,000h
		db	000h,000h,000h,000h,000h,000h,000h,000h,0FDh,000h,000h,000h
		db	000h,000h,095h,'N',000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,0FCh,000h,000h,000h,000h,000h,099h,'N',0FEh,000h
		db	000h,001h,003h,000h,002h,002h,01Dh,007h,00Ah,000h,000h,000h
		db	001h,000h,000h,000h,09Dh,'N',0FEh,000h,000h,001h,003h,000h,002h
		db	002h,01Dh,007h,00Ah,000h,000h,000h,001h,000h,008h,000h,0A1h
		db	'N',003h,000h,002h,000h,003h,000h,006h,006h,000h,000h,000h,000h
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
		db	'add',000h,'FADD',000h,'adc',000h,'sub',000h,'FSUB',000h,'FSUBR'
		db	000h,'sbb',000h,'imul',000h,'FMUL',000h,'idiv',000h,'FDIV',000h
		db	'FDIVR',000h,'shl',000h,'shr',000h,'sar',000h,'and',000h,'or'
		db	000h,'xor',000h,'neg',000h,'FCHS',000h,'not',000h,'rcr',000h
		db	'rcl',000h,'FWAIT',000h,'inc',000h,'dec',000h,'FILD',000h,'FISTP'
		db	000h,'FIST',000h,'FLD',000h,'FST',000h,'FSTP',000h,'out',000h
		db	'in',000h,'int',000h,'pushf',000h,'call',000h,'dw',000h,'db'
		db	000h,'leave',000h,'pop',000h,'cmp',000h,'FCOMP',000h,'test'
		db	000h,'FTST',000h,'FLDZ',000h,'FLD1',000h,'FFREE',000h,'FDECSP'
		db	000h,'FSTSW',000h,'FSTP',009h,'st(0)',000h,'FXCH',009h,'st(1)'
		db	000h,'enter',000h,'push',000h,'lea',000h,'les',000h,'mov',000h
		db	'xchg',000h,'ret',000h,'iret',000h,'cli',000h,'sti',000h,'lahf'
		db	000h,'sahf',000h,'cbw',000h,'cwd',000h,'rep',000h,'repz',000h
		db	'repnz',000h,'scasb',000h,'movsb',000h,'movsw',000h,'cmpsb'
		db	000h,'stosb',000h,'stosw',000h,'std',000h,'cld',000h,'rol',000h
		db	'ror',000h,'FABS'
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
		db	08Dh,'O',08Dh,'O',094h,'O',09Ah,'O',0A1h,'O',0A7h,'O',0AEh,'O'
		db	0AEh,'O',0B5h,'O',0BCh,'O'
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
		db	'F_',000h,'lxmul@',000h,'ldiv@',000h,'ludiv@',000h,'lmod@',000h
		db	'lumod@',000h,'lxlsh@',000h,'lxrsh@',000h,'lxursh@',000h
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
		db	0FFh,000h,008h,'Plxmul@',000h,000h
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
		db	000h,000h,'fPjPmPpPsPvPzP~P',082h,'P',086h,'P',089h,'P',08Dh
		db	'P',090h,'P',094h,'P',097h,'P',09Bh,'P',09Eh,'P',0A2h,'P',0A5h
		db	'P',0A9h,'P',0AFh,'P',0B6h,'P',0BBh,'P'
JUMP_OPCODE_BYTE	label	byte
		db	000h,0EBh,'|',07Fh,'rw~}vsturspqxyz{',0E1h,0E0h,0E3h,0E2h,'jmp'
		db	000h,'jl',000h,'jg',000h,'jb',000h,'ja',000h,'jle',000h,'jge'
		db	000h,'jbe',000h,'jae',000h,'je',000h,'jne',000h,'jc',000h,'jnc'
		db	000h,'jo',000h,'jno',000h,'js',000h,'jns',000h,'jp',000h,'jnp'
		db	000h,'loopz',000h,'loopnz',000h,'jcxz',000h,'loop',000h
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
		db	'DGROUP@',000h,'FIARQQ',000h,'FJARQQ',000h,'FIERQQ',000h,'FISRQQ'
		db	000h,'FJSRQQ',000h,'FICRQQ',000h,'FJCRQQ',000h,'FIDRQQ',000h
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
		db	0B6h,'U',0B6h,'U',0BBh,'U',0BBh,'U',0BBh,'U',0BBh,'U',0BBh,'U'
		db	0BBh,'U',0C0h,'U',0C6h,'U',0C6h,'U',0BBh,'U',0BBh,'U',0BBh,'U'
		db	0C0h,'U',0C0h,'U',000h,000h,0CCh,'U',0BBh,'U',0BBh,'U',0BBh
STR_BYTE	label	byte
		db	'Ubyte',000h
STR_WORD	label	byte
		db	'word',000h,'dword',000h,'qword',000h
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
		db	0B4h,'V',00Ch,000h,001h,000h,005h,000h,000h,000h,0BCh,'V',005h
		db	000h,001h,000h,005h,000h,000h,000h,0C4h,'V',00Ch,000h,002h,000h
		db	005h,002h,000h,000h,0D1h,'V',002h,000h,001h,000h,005h,000h,000h
		db	000h,0DDh,'V',00Ch,000h,002h,000h,005h,006h,000h,000h,0EAh,'V'
		db	006h,000h,001h,000h,005h,000h,000h,000h,0F6h,'V',00Ch,000h,0FFh
		db	000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h,000h
		db	000h,000h,000h,'__int__',000h,'__abs__',000h,'__outportb__'
		db	000h,'__inportb__',000h,'__outportw__',000h,'__inportw__',000h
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
		db	12 dup (?)
EMIT_LABEL_WORD_HOOK	label	byte
		db	4 dup (?)
DEFINE_NODE_LABEL_HOOK	label	byte
		db	8 dup (?)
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
		db	4 dup (?)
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
		db	6144 dup (?)
_STACK		ends
_DGEND		segment para public 'DGEND'
DGROUP_END	label	far
_DGEND		ends
		end
