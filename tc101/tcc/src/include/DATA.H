/* DATA.H: the compiler's global data in DGROUP, one declaration per item, in about address
   order.  DS:xxxx is the item's offset in TCC.EXE (symbols.tsv).  The storage is
   data/DGROUP.ASM's. Items that sources declare in different ways (different views of the
   same bytes) are declared in each source as it compiled, not here. */
#ifndef DATA_H
#define DATA_H
extern unsigned int HEAP_START_SEG;                     /* DS:0006 */
extern unsigned int HEAP_END_SEG;                     /* DS:000E */
extern unsigned int PROGRAM_PSP;                    /* DS:001C */
extern char STR_BORLAND_C_VERSION_2_0[];                            /* DS:0022 */
extern char STR_AVAILABLE_MEMORY[];                            /* DS:0065 */
extern char STR_SYNTAX_IS_BCC_OPTIONS[];                            /* DS:007F */
extern char STR_ASM[];                            /* DS:0655 */
extern char STR_OBJ[];                            /* DS:065A */
extern unsigned char HEAP_DEFAULT_OWNER_TAG;                   /* DS:5AAE */
extern unsigned int HEAP_SAVED_TOP_KEY;                     /* DS:066E */
extern unsigned char HANDLE_RING_NEWEST;             /* DS:0670 */
extern unsigned char HANDLE_RING_TAG_CURSOR;                   /* DS:0672 */
extern unsigned char HANDLE_RING_UNTAG_CURSOR;                   /* DS:0674 */
extern unsigned int HEAP_DESCRIPTOR_SEGMENTS[];     /* DS:0676 */
extern unsigned int OWNER_TAG_BITMAP[16];            /* DS:0686 */
extern unsigned char HEAP_CPU_TYPE;                 /* DS:06A6 */
extern char near POINTER_TEXT[];                    /* DS:06CC */
extern char near STR_STATIC_VARIABLES[];                       /* DS:06D4 */
extern char near STR_FRIEND[];                       /* DS:06E5 */
extern char near STR_VIRTUAL[];                       /* DS:06EC */
extern char near STR_GOTO[];                       /* DS:06F4 */
extern char near STR_IF[];                       /* DS:06F9 */
extern char near STR_SWITCH[];                       /* DS:06FC */
extern char near STR_WHILE[];                       /* DS:0703 */
extern char near STR_DO_WHILE[];                       /* DS:0709 */
extern char near STR_FOR[];                       /* DS:0712 */
extern unsigned char near EXPR_OP_FLAGS[];             /* DS:0716 */
extern unsigned int near TYPE_FLAGS[];              /* DS:0762 */
extern unsigned char WARNING_SWITCH_TABLE[];                  /* DS:0866 */
extern unsigned char EXPR_FLAGS[];                  /* DS:0973 */
extern unsigned char near C9_TYPE_SIZES[];          /* DS:0B46 */
extern unsigned char near C18_OPERATOR_TOKENS[];    /* DS:0B80 */
extern char near STR___EMIT__[];                    /* DS:0C82 */
extern char near STR_S_2[];                    /* DS:0C8B */
extern char near STR_MAIN_2[];                    /* DS:0C8E */
extern char near STR__SETARGV__[];                    /* DS:0C93 */
extern char near STR___SETARGV__[];                    /* DS:0C9E */
extern char near STR__SETENVP__[];                    /* DS:0CAA */
extern char near STR___SETENVP__[];                    /* DS:0CB5 */
extern char near STR_NEW[];                    /* DS:0CC1 */
extern char near STR__VECTOR_NEW_[];                    /* DS:0CC5 */
extern char near STR__VECTOR_VNEW_[];                    /* DS:0CD2 */
extern char near STR_DELETE[];                    /* DS:0CE0 */
extern char near STR__VECTOR_DELETE_[];                    /* DS:0CE7 */
extern char near STR__VECTOR_APPLY_[];                    /* DS:0CF7 */
extern char near STR__VECTOR_VAPPLY_[];                    /* DS:0D06 */
extern char near STR__FPURE_ERROR_[];                    /* DS:0D16 */
extern char near STR__NPURE_ERROR_[];                    /* DS:0D24 */
extern char near STR_FAR_FUNC[];                    /* DS:0D32 */
extern char near STR_NEAR_FUNC[];                    /* DS:0D3B */
extern char near STR_DELTA[];                    /* DS:0D45 */
extern char near STR_VINDEX[];                    /* DS:0D4B */
extern char near STR_OFFSET[];                    /* DS:0D52 */
extern char near STR_PAD[];                    /* DS:0D59 */
extern char near STR_EMPTY_2[];                   /* DS:0D5E */
extern char near STR__STCON_[];                   /* DS:0D60 */
extern char near STR__STDES_[];                   /* DS:0D68 */
extern char near STR_VSF[];                   /* DS:0D70 */
extern char near STR_VSN[];                   /* DS:0D75 */
extern char near STR_QUEST[];                   /* DS:0DD6 */
extern char near STR_ADD[];                   /* DS:0E20 */
extern char near STR_SUB[];                   /* DS:0E24 */
extern char near STR_MUL[];                   /* DS:0E28 */
extern char near STR_DIV[];                   /* DS:0E2C */
extern char near STR_MOD[];                   /* DS:0E30 */
extern char near STR_X[];                   /* DS:0E34 */
extern char near STR_OR[];                   /* DS:0E35 */
extern char near STR_AND[];                   /* DS:0E38 */
extern char near STR_CMP[];                   /* DS:0E3C */
extern char near STR_ASG[];                   /* DS:0E40 */
extern char near STR_LSS[];                   /* DS:0E44 */
extern char near STR_GTR[];                   /* DS:0E48 */
extern char near STR_RPLU[];                   /* DS:0E4C */
extern char near STR_RMIN[];                   /* DS:0E51 */
extern char near STR_RMUL[];                   /* DS:0E56 */
extern char near STR_RDIV[];                   /* DS:0E5B */
extern char near STR_RMOD[];                   /* DS:0E60 */
extern char near STR_RXOR[];                   /* DS:0E65 */
extern char near STR_RAND[];                   /* DS:0E6A */
extern char near STR_ROR[];                   /* DS:0E6F */
extern char near STR_LSH[];                   /* DS:0E73 */
extern char near STR_RSH[];                   /* DS:0E77 */
extern char near STR_RLSH[];                   /* DS:0E7B */
extern char near STR_RRSH[];                   /* DS:0E80 */
extern char near STR_EQL[];                   /* DS:0E85 */
extern char near STR_NEQ[];                   /* DS:0E89 */
extern char near STR_LEQ[];                   /* DS:0E8D */
extern char near STR_GEQ[];                   /* DS:0E91 */
extern char near STR_LAND[];                   /* DS:0E95 */
extern char near STR_LOR[];                   /* DS:0E9A */
extern char near STR_CALL[];                   /* DS:0E9E */
extern char near STR_SUBS[];                   /* DS:0EA3 */
extern char near STR_NEW_2[];                   /* DS:0EA8 */
extern char near STR_DELE[];                   /* DS:0EAC */
extern char near STR_AROW[];                   /* DS:0EB1 */
extern char near STR_COMA[];                   /* DS:0EB6 */
extern char near STR_ARWM[];                   /* DS:0EBB */
extern char near STR_IND[];                   /* DS:0EC0 */
extern char near STR_ADR[];                   /* DS:0EC4 */
extern char near STR_NOT[];                   /* DS:0EC8 */
extern char near STR_INC[];                   /* DS:0ECC */
extern char near STR_DEC[];                   /* DS:0ED0 */
extern char near STR_CTR[];                   /* DS:0ED4 */
extern char near STR_DTR[];                   /* DS:0ED8 */
extern char near STR_ZYXWVUTSRQPONMLKJIHGFEDC[];                   /* DS:0EDC */
extern char near STR_LOCAL_DESTRUCTORS[];                       /* DS:0F1C */
extern char near STR_ARRAY_BOUNDS[];                   /* DS:0F2E */
extern char near STR_A_MEMBER_FUNCTION[];                   /* DS:0F3C */
extern char near STR_FRIEND_2[];                       /* DS:0F4E */
extern char near STR_VIRTUAL_2[];                       /* DS:0F55 */
extern char near STR_OPERATOR[];                       /* DS:0F5D */
extern char near STR_OPERATOR_2[];                       /* DS:0F69 */
extern char near STR_REFERENCE[];                       /* DS:0F76 */
extern char near C25_EMPTY_NAME[];                  /* DS:0F80 */
extern char near C27_STATIC_TEXT[];                 /* DS:0F82 */
extern char near STR_COLON[];                       /* DS:104E */
extern char near STR_ERRORS_IN_COMPILE[];                       /* DS:1050 */
extern char STR_FATAL[];                            /* DS:106E */
extern char STR_IN_FUNCTION[];                            /* DS:1074 */
extern char STR_WARNING[];                            /* DS:1084 */
extern char STR_ERROR[];                            /* DS:108C */
extern char STR_FMT_SPACE_STRING[];                            /* DS:1094 */
extern char STR_FMT_SPACE_LONG[];                            /* DS:1098 */
extern char STR_COLON_SPACE[];                            /* DS:109D */
extern char STR_DIAG_NEWLINE[];                            /* DS:10A0 */
extern char near STR_VOID[];                   /* DS:10CE */
extern char near STR_DOT_DOT_DOT[];                   /* DS:10D3 */
extern char near STR_CONST[];                   /* DS:10D7 */
extern char near STR_VOLATILE[];                   /* DS:10DE */
extern char near STR_ENUM[];                   /* DS:10E8 */
extern char near STR_ENUM_2[];                   /* DS:10EE */
extern char near STR_FAR[];                   /* DS:10F3 */
extern char near STR_NEAR[];                   /* DS:10F9 */
extern char near STR_COLON_COLON[];                   /* DS:1100 */
extern char near STR_STAR_RPAREN[];                   /* DS:1103 */
extern char near STR_CONST_2[];                   /* DS:1106 */
extern char near STR_VOLATILE_2[];                   /* DS:110E */
extern char near STR_STRUCT[];                   /* DS:1119 */
extern char near STR_UNION[];                   /* DS:1120 */
extern char near STR_OPERATOR_3[];                   /* DS:1126 */
extern char near STR_LPAREN_RPAREN[];                   /* DS:1130 */
extern char near STR_CONST_3[];                   /* DS:1133 */
extern char near STR_VOLATILE_3[];                   /* DS:113A */
extern char near STR_OPERATOR_4[];                   /* DS:1144 */
extern char near STR_AN_INTEGRAL_TYPE[];                   /* DS:114E */
extern char near STR_A_POINTER_TYPE[];                   /* DS:115F */
extern char near STR_A_SCALAR_TYPE[];                   /* DS:116E */
extern char near STR_AN_ARITHMETIC_TYPE[];                   /* DS:117C */
extern char near STR_A_SIMPLE_TYPE[];                   /* DS:118F */
extern char near STR_C_3[];                   /* DS:119D */
extern char near STR_C_4[];                   /* DS:11A1 */
extern char near STR_PASCAL_2[];                   /* DS:11A3 */
extern char near STR_TYPE_CONVERSION[];                   /* DS:11AA */
extern unsigned char near BINARY_PRECEDENCE_BY_TOKEN[];             /* DS:11BA */
extern unsigned char near STACK_PRECEDENCE_BY_OP[];             /* DS:123C */
extern unsigned char near PREFIX_PRECEDENCE_BY_TOKEN[];             /* DS:12BE */
extern char near STR_SUBSCRIPTING[];                       /* DS:1340 */
extern char near STR_FRIEND_3[];                       /* DS:134D */
extern char near STR_VIRTUAL_3[];                       /* DS:1354 */
extern unsigned char near TOKEN_OPERATOR_CODE[];             /* DS:135C */
extern unsigned int near COMPARE_NEGATION_TABLE[];              /* DS:13BE */
extern char near STR_IF_2[];                       /* DS:13DE */
extern char near STR_A_STANDARD_CONVERSION[];                   /* DS:13E2 */
extern int near COMPARE_NEGATE_TABLE[];                       /* DS:13F8 */
extern signed char TYPE_RECORD_SIZE[];                    /* DS:1454 */
extern signed char MEMBER_RECORD_SIZE[];                    /* DS:1480 */
extern unsigned char OPTION_FLOAT_MODE;                    /* DS:1683 */
extern unsigned char OPTION_FAST_FLOAT;                    /* DS:1684 */
extern char COMMENT_NESTED;                         /* DS:1687 */
extern unsigned char OPTION_ERROR_LIMIT;                    /* DS:1689 */
extern unsigned char OPTION_WARNING_LIMIT;                    /* DS:168A */
extern unsigned char C51_SKIP_LINK;                 /* DS:168C */
extern unsigned char OPTION_NO_AUTODEPEND;                    /* DS:168E */
extern unsigned char OPTION_STACK_CHECK;                    /* DS:168F */
extern unsigned char OPTIMIZE_ENABLED;                    /* DS:1693 */
extern signed char OPTION_SUPPRESS_RELOADS;                     /* DS:1694 */
extern unsigned char OPTION_STANDARD_FRAME;                    /* DS:1696 */
extern unsigned char OPTION_REGISTER_VARS;                    /* DS:1697 */
extern unsigned char OPTION_MERGE_STRINGS;                 /* DS:1698 */
extern unsigned char C52_OS2_OPTION;                /* DS:169A */
extern unsigned char C52_MULTITHREAD_OPTION;        /* DS:169B */
extern unsigned char C52_DLL_OPTION;                /* DS:169C */
extern unsigned char OPTION_DS_NOT_SS;                    /* DS:16A3 */
extern unsigned char VTABLE_MODE;                 /* DS:16F3 */
extern int EMS_PAGE_LIMIT;                              /* DS:16F6 */
extern long EXT_MEMORY_BASE;                             /* DS:16F8 */
extern unsigned long EXT_MEMORY_BANK_SIZE;                    /* DS:16FC */
extern unsigned char OPTION_LINK_OVERLAY;                    /* DS:1700 */
extern unsigned char OPTION_EXPAND_INLINES;                    /* DS:1701 */
extern char near STR_EMPTY_MACRO_VALUE[];                       /* DS:1B1E */
extern char STR_INCLUDE_GIVEN_MARK[];                           /* DS:1BF3 */
extern char near STR_CPP[];                       /* DS:1D02 */
extern char near STR_BACKSLASH[];                       /* DS:1D07 */
extern char STR_PRAGMA[];                            /* DS:1D7E */
extern char STR_DEFINE[];                            /* DS:1D93 */
extern char STR_LINE[];                            /* DS:1DC0 */
extern char near STR_MISSING_FUNCTION[];                       /* DS:1DC5 */
extern char near STR_PRAGMA_DIRECTIVE[];                       /* DS:1DE1 */
extern unsigned char TOKEN_START_FLAGS[];                  /* DS:1E5E */
extern unsigned char SINGLE_CHAR_TOKEN_TABLE[];                  /* DS:1EDF */
extern unsigned char OP_ASSIGN_TOKEN_TABLE[];                  /* DS:1EE8 */
extern unsigned char DOUBLED_CHAR_TOKEN_TABLE[];                  /* DS:1EF1 */
extern signed char LEX_READ_MODE0_CLASSES[];                    /* DS:1FF9 */
extern signed char LEX_READ_MODE1_CLASSES[];                    /* DS:20F9 */
extern char PREDEFINED_1[];                         /* DS:21FA */
extern char PRED_NAME_1[];                          /* DS:2204 */
extern char PRED_NAME_2[];                          /* DS:220B */
extern char PRED_NAME_3[];                          /* DS:2215 */
extern char PRED_NAME_4[];                          /* DS:221C */
extern char PRED_NAME_5[];                          /* DS:2223 */
extern char PRED_NAME_6[];                          /* DS:222A */
extern char STR_DEFINED[];                            /* DS:2231 */
extern char near EOF_BUFFER_TEXT[];                       /* DS:223A */
extern char near STR_NEWLINE_INPUT[];                       /* DS:223C */
extern char near STR_DOUBLE_QUOTE[];                       /* DS:223E */
extern char near STR_BLANK_COMMENT_LINE[];                       /* DS:2240 */
extern char near STR_CRLF_ECHO[];                       /* DS:2245 */
extern char near STR_COMMENT_INDENT[];                       /* DS:2248 */
extern unsigned int LINK_LIBRARY_ARG_SEEN;                 /* DS:22D8 */
extern char near STR_OBJ_2[];                       /* DS:22DD */
extern char near SPECIAL_NAME[];                    /* DS:22E4 */
extern char near STR_COLON_CRLF[];                      /* DS:2413 */
extern char near STR_ASM_EXT[];                      /* DS:2417 */
extern char near STR_CPP_EXT[];                      /* DS:241C */
extern char near STR_O[];                       /* DS:2424 */
extern char near STR_D_TINY[];                       /* DS:2427 */
extern char near STR_D_SMALL[];                       /* DS:2433 */
extern char near STR_D_MEDIUM[];                       /* DS:2440 */
extern char near STR_D_COMPACT[];                       /* DS:244E */
extern char near STR_D_LARGE[];                       /* DS:245D */
extern char near STR_D_HUGE[];                       /* DS:246A */
extern char near STR_D_PASCAL[];                       /* DS:2476 */
extern char near STR_D_FASTCALL[];                       /* DS:2484 */
extern char near STR_D_CDECL[];                       /* DS:2494 */
extern char near STR_E[];                       /* DS:24A1 */
extern char near STR_R[];                       /* DS:24A4 */
extern char near STR_ZI[];                       /* DS:24A7 */
extern char near STR_ML[];                       /* DS:24AB */
extern char near STR_SPACE_SLASH[];                       /* DS:24AF */
extern char near STR_SPACE_COMMA[];                       /* DS:24B2 */
extern char near STR_SPACE_SPACE_SEMI[];                       /* DS:24B5 */
extern char near STR_PLUS_CRLF[];                       /* DS:24B9 */
extern char near STR_TURBOC_LN[];                   /* DS:24BD */
extern char near STR_Y[];                   /* DS:24D8 */
extern char near STR_O_3[];                   /* DS:24E1 */
extern char near STR_OVERLAY_LIB[];                   /* DS:24E8 */
extern char near STR_EMU_LIB[];                   /* DS:2509 */
extern char near STR_FP87_LIB[];                   /* DS:2511 */
extern char near STR_DEF[];                   /* DS:2534 */
extern char near STR_TLINK_EXE[];                   /* DS:2539 */
extern char near STR_TURBOC_LN_2[];                   /* DS:2543 */
extern unsigned int INTEGRAL_PROMOTION_KIND[];                   /* DS:2550 */
extern unsigned int ASM_STATEMENT_FLAG;                     /* DS:257C */
extern char near STR_EMPTY_3[];                   /* DS:265A */
extern char near STR__TEXT[];                   /* DS:26E6 */
extern char near STR_CODE[];                   /* DS:26EC */
extern char near STR__[];                   /* DS:26F1 */
extern char near STR_DATA[];                   /* DS:26F2 */
extern char near STR_DGROUP[];                   /* DS:26F7 */
extern char near STR_X5F_2[];                   /* DS:26FE */
extern char near STR_BSS[];                   /* DS:26FF */
extern char near STR_FAR_DATA[];                   /* DS:27A1 */
extern char near STR_TEXT_2[];                   /* DS:2703 */
extern char near STR_1[];                   /* DS:2709 */
extern char near STR_XFB[];                   /* DS:270A */
extern char near STR___MULTI_THREAD__[];                   /* DS:270C */
extern char near STR___SINGLE_THREAD__[];                   /* DS:271D */
extern char near STR___DLL__[];                   /* DS:272F */
extern char near STR___OS2__[];                   /* DS:2737 */
extern char near STR___MSDOS__[];                   /* DS:273F */
extern char near STR___TURBOC__[];                   /* DS:2749 */
extern char near STR___TCPLUSPLUS__[];                   /* DS:275C */
extern char near STR___OVERLAY__[];                   /* DS:2773 */
extern char near STR___PASCAL__[];                   /* DS:277F */
extern char near STR___FASTCALL__[];                   /* DS:278A */
extern char near STR___CDECL__[];                   /* DS:2797 */
extern char near STR__FAR[];                   /* DS:27AA */
extern char near NAME_A1[];                         /* DS:27AF */
extern char near NAME_A2[];                         /* DS:27B6 */
extern char near NAME_B1[];                         /* DS:27BF */
extern char near NAME_B2[];                         /* DS:27C6 */
extern long MIN_FREE_HEAP;                             /* DS:27D0 */
extern char near C53_COMMAND_LINE[];                /* DS:27D4 */
extern char near C53_CONFIG_FILE[];                 /* DS:27E1 */
extern char near DEBUG_PREFIX[];                    /* DS:27F4 */
extern char near DEBUG_MORE[];                      /* DS:27FF */
extern char near DEBUG_SUFFIX[];                    /* DS:280D */
extern char near C56_EXTERN[];                      /* DS:2823 */
extern char near C56_NEAR[];                        /* DS:282B */
extern char near C56_PUBLIC[];                      /* DS:2830 */
extern char near C56_STACK_EQU[];                   /* DS:2839 */
extern char near C56_PLUS[];                        /* DS:2840 */
extern char near C56_EQU[];                         /* DS:2842 */
extern char near DEBUG_NODE_PREFIX[];               /* DS:2848 */
extern char near C56_VERSION_EXTENDED[];            /* DS:2853 */
extern char near C56_VERSION_BASE[];                /* DS:2856 */
extern char near C56_DATA_MARK[];                   /* DS:2859 */
extern char near STR_BSS_BASE_LABEL[];                   /* DS:285C */
extern char near C56_WORD_MARK[];                   /* DS:285F */
extern unsigned int OBJ_EXTERN_INDEX;                     /* DS:2862 */
extern char near STR_TURBOFLOAT[];                       /* DS:2864 */
extern char near STR_CRLF_2[];                       /* DS:30BB */
extern char STR_OPERATOR_NEW[];                            /* DS:30BE */
extern char STR_OPERATOR_DELETE[];                            /* DS:30CB */
extern char STR_FRIEND_4[];                         /* DS:30DC */
extern char STR_VIRTUAL_4[];                         /* DS:30E3 */
extern char STR_OPERATOR_5[];                         /* DS:30EB */
extern char STR_STATIC_2[];                         /* DS:30F7 */
extern char near BCC_DEBUG_EMPTY[];                 /* DS:30FE */
extern signed char BINARY_PRIORITY_BY_TOKEN[];                    /* DS:3100 */
extern signed char TERNARY_ELSE_LEVEL;                      /* DS:3120 */
extern signed char OPERATOR_BY_TOKEN[];                    /* DS:312A */
extern signed char LEVEL_ASSOCIATIVITY[];                    /* DS:3154 */
extern unsigned int TYPECHECK_OP_FLAGS[];                   /* DS:3164: flags of ops 8..0x33, indexed [op-8]; the -a pad after LEVEL_ASSOCIATIVITY's 15 bytes is before it */
extern unsigned char OPERAND_KIND_MASK[];                  /* DS:31B3 */
extern unsigned int OPERAND_KIND_MESSAGE[];                   /* DS:31B8 */
extern signed char near POST_TO_ASSIGN_OP[];               /* DS:31D9 */
extern char STR_SUBSCRIPTING_2[];                           /* DS:31E2 */
extern signed char near EXPR_OP_HAS_EFFECT[];               /* DS:31FE */
extern char near STR_IF_4[];                       /* DS:3235 */
extern char near STR_FOR_2[];                       /* DS:3238 */
extern char near STR_DO_WHILE_2[];                       /* DS:323C */
extern char near STR_WHILE_2[];                       /* DS:3245 */
extern char near STR_SWITCH_2[];                       /* DS:324B */
extern char near STR_BREAK[];                       /* DS:3252 */
extern char near STR_CONTINUE[];                       /* DS:3258 */
extern char near STR_RETURN[];                       /* DS:3261 */
extern char near STR_GOTO_2[];                       /* DS:3268 */
extern unsigned char INITIAL_TYPE_POOL_IMAGE[];                  /* DS:3332 */
extern char near STR_S[];                       /* DS:33CE */
extern char near STR_MAIN[];                       /* DS:33D1 */
extern char STR_SETARGV[];                            /* DS:33D6 */
extern char STR_SETARGV_2[];                            /* DS:33E1 */
extern char STR_SETENVP[];                            /* DS:33ED */
extern char STR_SETENVP_2[];                            /* DS:33F8 */
extern char near *STORAGE_CLASS_NAMES[];                     /* DS:3404 */
extern char STR_DEBUG_C[];                         /* DS:3444 */
extern char STR_CR_NL[];                         /* DS:345D */
extern char STR_01[];                         /* DS:3485 */
extern char STR_DEBUG_F[];                         /* DS:3488 */
extern signed char EXPR_RETYPE_SHAPE[];                    /* DS:34A8 */
extern signed char EXPR_NARROW_SHAPE[];                    /* DS:34DF */
extern unsigned int INVERT_COMPARE_TABLE[];                   /* DS:34E0 */
extern unsigned int MIRROR_COMPARE_TABLE[];                   /* DS:34EC */
extern int OUTPUT_FILE_HANDLE;                              /* DS:3518 */
extern char JUMP_CONDITION_INVERSE_TABLE[];                           /* DS:3532 */
extern signed char KIND_SIZE_TABLE[];                    /* DS:3549 */
extern signed char BITFIELD_UNIT_BYTES;                      /* DS:3555 */
extern long INT_LIMIT;                              /* DS:35AA */
extern long MASK_B;                                 /* DS:35BA */
extern unsigned long LONG_MAX_VALUE;                    /* DS:35D2 */
extern unsigned char near OPERATOR_RULES[];         /* DS:35D6 */
extern unsigned char near CONVERSION_RULES[];       /* DS:3A59 */
extern unsigned char CODE_OP_INFO_TABLE[];                  /* DS:3BAA: entry + 4 of OPCODE_DESCRIPTOR_TABLE (DS:3BA6, 20-byte entries under -a; tools/codes101.py) */
extern unsigned char OPCODE_DESC_BYTE8[];                  /* DS:3BAF: entry + 9 */
extern unsigned int REG_CLASS_MASK_TABLE[];                   /* DS:4C4A */
extern unsigned char near REG_CLASS_IS_WORD[];             /* DS:4C8C */
extern unsigned int REGISTER_MASK_TABLE[];                   /* DS:4CAE */
extern unsigned char OPERAND_BASE_BY_KIND[];                  /* DS:4CBA */
extern unsigned char LEAF_OPCODE_KIND_OFFSET[];                  /* DS:4CF1 */
extern unsigned char OPER_OPCODE_KIND_OFFSET[];                  /* DS:4D07 */
extern signed char near OPERATOR_CLASS_TABLE[];      /* DS:4EFB */
extern unsigned int near OPERATOR_HELPER_NAME_TABLE[];              /* DS:4F08 (end of file) */
extern signed char near UNSIGNED_COMPARE_JUMP_KIND[];  /* DS:4F14 */
extern signed char near SIGNED_COMPARE_JUMP_KIND[];    /* DS:4F1A */
extern char near STR_PCMP[];                       /* DS:4F52 */
extern char near STR_OVERFLOW[];                       /* DS:4F6F */
extern char near STR_SPUSH[];                       /* DS:4F79 */
extern char near STR_SCOPY[];                       /* DS:4F80 */
extern char near STR_PDEA[];                       /* DS:4FC4 */
extern char near STR_PINA[];                       /* DS:4FCA */
extern int EVAL_STACK_TOP;                              /* DS:4FE2 */
extern int EVAL_STACK_MAX;                              /* DS:4FE4 */
extern int EVAL_STACK_SPILLED;                              /* DS:4FE6 */
extern int POOLED_NODE_TOP;                              /* DS:4FE8 */
extern unsigned int SCRATCH_TEMP_VARIABLE;                     /* DS:4FEA */
extern char JUMP_KIND_REMAP_TABLE[];                           /* DS:4FEC */
extern unsigned int REG_MASK_ES;                     /* DS:5010 */
extern unsigned int REG_MASK_BX_SI_DI;                     /* DS:5012 */
extern unsigned int REG_MASK_SI_DI;                     /* DS:5014 */
extern unsigned int REG_MASK_CX;                     /* DS:5016 */
extern unsigned int REG_MASK_HIGH_BYTES;                     /* DS:5018 */
extern unsigned int REG_MASK_LOW_BYTES;                     /* DS:501A */
extern unsigned int SWITCH_BIT_200_FLAG;                     /* DS:501C */
extern unsigned int LOCAL_LABEL_SERIAL;                     /* DS:8534 */
extern unsigned int LAST_LINE_MARK_ID;                     /* DS:8538 */
extern char near *JUMP_MNEMONIC_TEXT[];                     /* DS:501E */
extern unsigned char JUMP_OPCODE_BYTE[];                  /* DS:504E */
extern char STR_ASM_STATEMENT_CRLF[];                            /* DS:50C1 */
extern char STR_BP[];                            /* DS:50F7 */
extern unsigned int INVERTED_JUMP_KIND[];                   /* DS:50FC */
extern signed char REGISTER_ENCODING_TABLE[];                    /* DS:5184 */
extern signed char FIXUP_CODE_TABLE[];                    /* DS:51DC */
extern char ASM_OPERAND_FORMAT_MAP[];                           /* DS:526A */
extern char STR_DEBUG_B;                              /* DS:5271 */
extern char STR_DB_LINE_CRLF;                              /* DS:527A */
extern char STR_DEBUG_E;                              /* DS:527D */
extern char STR_DB;                              /* DS:5439 */
extern char STR_MOV_CX_OFFSET_7_PUSH;                              /* DS:54CE */
extern char STR_PUSH_OFFSET_6;                              /* DS:54ED */
extern char STR_ENDP;                              /* DS:5639 */
extern char STR_ENDS[];                            /* DS:565C */
extern char near STR_EMIT[];                       /* DS:56F6 */
extern unsigned char CTYPE_BY_CHAR[];                  /* DS:5785 */
extern char near SEARCH_PATH_NAME[];                /* DS:5892 */
extern char near SEARCH_SEPARATOR[];                /* DS:5897 */
extern unsigned int CTRL_BREAK_SEEN;                 /* DS:58A6 */
extern unsigned int HEAP_SIZE_PARAS;                     /* DS:58A8 */
extern unsigned int SCOPE_STACK_DEPTH;                     /* DS:6062 */
extern unsigned int CACHE_HEAD;                     /* DS:6074 */
extern unsigned int CURRENT_TOKEN;                     /* DS:6078 */
extern unsigned int VECTOR_NEW_SYMBOL;                     /* DS:607A */
extern unsigned int GLOBAL_SCOPE_TAGS;                   /* DS:607C */
extern unsigned int INT_TYPE;                  /* DS:607E */
extern unsigned int SUPPRESS_WARNINGS_DEPTH;                     /* DS:6080 */
extern unsigned char NOT_ANSI_FLAG;                    /* DS:6082 */
extern unsigned int SETARGV_SYMBOL;                     /* DS:6084 */
extern unsigned int SETENVP_SYMBOL;                     /* DS:6086 */
extern unsigned int TOKEN_STREAM_POOL_SEG;                     /* DS:6088 */
extern unsigned int BCC_TREE_FLAG;                  /* DS:5AB2 */
extern unsigned int CURRENT_FUNCTION_TYPE;                 /* DS:5CDC */
extern unsigned int STMT_SCOPE_BLOCK;                     /* DS:5CE0, the same word as BCC_TREE_LINK */
#define BCC_TREE_LINK STMT_SCOPE_BLOCK              /* DS:5CE0: one word with STMT_SCOPE_BLOCK (end of file) */
extern unsigned int STRUCT_RETURN_PARAM;                     /* DS:5CE2 */
#define CODE_UNREACHABLE (*(unsigned char *)&STRUCT_RETURN_PARAM) /* DS:5CE2, the low byte of STRUCT_RETURN_PARAM (end of file) */
extern unsigned char STMT_NO_GOTO_OR_LABEL_FLAG;                    /* DS:5CE3 */
extern unsigned int LOOP_NEST_FACTOR;                     /* DS:5CE4 */
extern unsigned int ENCLOSING_STATEMENT_KIND;                     /* DS:5CE6 */
extern unsigned int STATEMENT_NEST_DEPTH;                     /* DS:5CE8 */
extern unsigned int SWITCH_STATE_SCOPE;                     /* DS:5CF0 */
extern unsigned int LOOP_BREAK_SCOPE;                     /* DS:5D00 */
extern unsigned int PENDING_GOTO_LIST;                     /* DS:5D06 */
extern unsigned int LABEL_LIST_HEAD;                     /* DS:5D08 */
extern unsigned int BLOCK_NEST_LEVEL;                     /* DS:5D0A */
extern int DECL_INIT_SERIAL;                              /* DS:5D0C */
extern unsigned int BCC_PARSE_BUFFER;               /* DS:5D0E */
extern unsigned int CTOR_DTOR_MODE;                     /* DS:5D10 */
extern unsigned int CTOR_THIS_SYMBOL;                     /* DS:5D12 */
extern unsigned char CTOR_THIS_ASSIGNED;                    /* DS:5D14 */
extern unsigned char CTOR_CHECK_THIS_ASSIGN;                    /* DS:5D15 */
extern unsigned int PACKED_INIT_EXPR;                     /* DS:5D16 */
extern unsigned int FNBODY_WORD_A_SAVE;                     /* DS:5D18 */
extern unsigned int FNBODY_WORD_B_SAVE;                     /* DS:5D1A */
extern unsigned int CPP_BODY_END_LABEL;                     /* DS:5D1C */
extern unsigned int FUNCTION_DEF_LINE;                     /* DS:5D22 */
extern unsigned int CURRENT_SOURCE_FILE;                     /* DS:5D24 */
extern unsigned char STARTUP_BODY_ACTIVE;                    /* DS:5D26 */
extern unsigned char SAW_RETURN_WITH_VALUE;                    /* DS:5D27 */
extern unsigned char SAW_RETURN_WITHOUT_VALUE;                    /* DS:5D28 */
extern unsigned int LOCAL_INIT_EXPR_LIST;                     /* DS:5D2A */
extern unsigned int PARAM_LIST_DEPTH;                     /* DS:5AB4 */
extern unsigned int near C26_SCOPE_STACK[];         /* DS:5AB6 */
extern unsigned char RECORDING_TOKENS;                    /* DS:5ABE */
extern unsigned int VECTOR_VNEW_SYMBOL;                     /* DS:5AC0 */
extern unsigned int TAG_BODY_POOL_SEG;                   /* 2.0 only (end of file) */
extern unsigned int INIT_RECORD_POOL_SEG;                     /* DS:5AC2 */
extern char BCC_DEBUG_NAME[];                       /* DS:5ACC */
extern unsigned int VTABLE_ENTRY_PTR_TYPE;                     /* DS:5CCE */
extern unsigned int INT_TYPE_SIZE;                     /* DS:5CD0 */
extern unsigned int PENDING_DEFINITION_LIST;                     /* DS:5CD2 */
extern unsigned int PENDING_INIT_LIST;                     /* DS:5CD4 */
extern unsigned char INLINE_OPTION_BLOCK_FLAG;                    /* DS:5CD6 */
extern unsigned int MEMBER_PTR_CLASS_TYPE;                     /* DS:5CD8 */
extern unsigned int VTABLE_CLASS_LIST;                     /* DS:5D2C */
extern unsigned char STRING_TOKEN_PENDING;                    /* DS:5D2E */
extern unsigned int VECTOR_APPLY_SYMBOL;                     /* DS:5D30 */
extern unsigned int VTABLE_NEAR_FUNC_MEMBER;                     /* DS:5D32 */
extern unsigned int VTABLE_FAR_FUNC_MEMBER;                     /* DS:5D34 */
extern unsigned int NEAR_PURE_ERROR_SYMBOL;                     /* DS:5D38 */
extern unsigned int FAR_PURE_ERROR_SYMBOL;                     /* DS:5D3A */
extern unsigned char EXPAND_INLINES_FLAG;                    /* DS:5D3C */
extern unsigned int NON_CPP_CLEARED_WORD_A;                     /* DS:5D3E */
extern unsigned int MEMBER_PTR_OFFSET_MEMBER;                     /* DS:5D40 */
extern unsigned int MEMBER_PTR_VINDEX_MEMBER;                     /* DS:5D42 */
extern unsigned int MEMBER_PTR_NEAR_FUNC_MEMBER;                     /* DS:5D44 */
extern unsigned int MEMBER_PTR_FAR_FUNC_MEMBER;                     /* DS:5D46 */
extern unsigned int VECTOR_DELETE_SYMBOL;                     /* DS:5D4A */
extern unsigned int VECTOR_VAPPLY_SYMBOL;                     /* DS:5D4C */
extern unsigned int TOKEN_STREAM_HANDLE;                     /* DS:5D4E */
extern unsigned int TOKEN_NAMES[];                  /* DS:5D50 */
extern unsigned int CTOR_NAME;             /* DS:5D5A */
extern unsigned int DTOR_NAME;               /* DS:5D5C */
extern unsigned int CONVERSION_FUNC_NAME;                     /* DS:5DBE */
extern unsigned int EXPR_CURRENT2;                  /* DS:5DD6 */
extern unsigned int HIDDEN_RETURN_PARAM_NAME;                     /* DS:5E0E */
extern unsigned int OPERATOR_DELETE_NAME;                     /* DS:5E22 */
extern unsigned int OPERATOR_NEW_NAME;                     /* DS:5E28 */
extern unsigned int THIS_NAME;                   /* DS:5E34 */
extern unsigned int VTABLE_PTR_NAME;                   /* DS:5E36 */
extern unsigned int MEMBER_PTR_DELTA_MEMBER;                     /* DS:5E54 */
extern unsigned int STORAGE_POOL_SEG;                     /* DS:5E56 */
extern unsigned int FNBODY_WORD_B;                     /* DS:5E5A */
extern unsigned int FNBODY_CLEARED_WORD_B;                     /* DS:5E5C */
extern unsigned int INLINE_BODY_QUEUE;                     /* DS:5E5E */
extern unsigned int INLINE_EXPANSION_DEPTH;                     /* DS:5E60 */
extern unsigned char END_OF_INPUT_SEEN;                    /* DS:5E62 */
extern unsigned int FAR_VOID_PTR_TYPE;                     /* DS:5E64 */
extern unsigned int LONG_TYPE;                     /* DS:5E66 */
extern unsigned int VOID_TYPE;                     /* DS:5E68 */
extern unsigned char CPP_MODE;              /* DS:5E6A */
extern unsigned int PLAIN_CHAR_TYPE;                     /* DS:5E6E */
extern unsigned int BASE_PATH_POOL_SEG;                     /* DS:5E70 */
extern unsigned int INLINE_FUNCTION_STACK;                     /* DS:5E78 */
extern unsigned char ENUMS_AS_INT_FLAG;                    /* DS:5E7A */
extern unsigned int DOUBLE_TYPE;                     /* DS:5E7C */
extern unsigned int LINKAGE_STACK_POOL_SEG;                     /* DS:5E7E */
extern unsigned int STRUCT_BODY_TYPE;                     /* DS:5EB2 */
extern unsigned int ACTIVE_LIST;                    /* DS:5EB4 */
extern int BITFIELD_ALIGN_BITS;                              /* DS:5EBA */
extern unsigned int CLASS_KEY_TOKEN;                     /* DS:5EBC */
extern unsigned int SCOPE_STATE;                    /* DS:5EBE */
extern unsigned int CURRENT_DECLARATOR_NAME;                     /* DS:5EC0 */
extern unsigned int DECLARATOR_NAME_TOKEN;                     /* DS:5EC2 */
extern unsigned int SPECIAL_MEMBER_KIND;                     /* DS:5EC4 */
extern unsigned int STORAGE_CLASS_TOKEN;                     /* DS:5EC6 */
extern unsigned int TYPE_EXPR;                      /* DS:5EC8 */
extern unsigned int MEMBER_QUALIFIER_CLASS;                     /* DS:5ECA */
extern unsigned char PARSE_FLAG2;                   /* DS:5ECC */
extern unsigned char MEMBER_DECL_FRIEND;                    /* DS:5ECD */
extern unsigned char NO_THIS_PARAMETER;                    /* DS:5ECE */
extern unsigned char MEMBER_DECL_TYPE_NAMED;                    /* DS:5ECF */
extern unsigned char RETURN_TYPE_OMITTED;                    /* DS:5ED0 */
extern unsigned char PARSE_CLASS;                   /* DS:5ED3 */
extern unsigned int CLASS_VTABLE_SIZE;                     /* DS:5ED8 */
extern unsigned int EXPR_OFFSET2;                   /* DS:5EDA */
extern unsigned int UNSIGNED_INT_TYPE;                     /* DS:5F36 */
extern unsigned int EMIT_INTRINSIC_SYMBOL;                     /* DS:5F44 */
extern unsigned int DOUBLE_TYPE_SIZE;                     /* DS:5F46 */
extern signed char CURRENT_TOKEN_FLAGS;                      /* DS:5F4C */
extern unsigned int CURRENT_TOKEN_FILE;                     /* DS:5F4E */
extern unsigned int CURRENT_TOKEN_LINE;                     /* DS:5F50 */
extern unsigned int CURRENT_TOKEN_LOC_WORD3;                     /* DS:5F52 */
extern unsigned int CHAR_TYPE;                   /* DS:5F5E */
extern unsigned int CURRENT_SCOPE;                     /* DS:5F60 */
extern unsigned int TYPE_POOL;                      /* DS:5F62 */
extern unsigned int TYPE_POOL_LENGTH;                     /* DS:5F66 */
extern unsigned int TYPE_POOL_WORD6;                     /* DS:5F68 */
extern unsigned char PARSER_RESET_BYTE_A;                    /* DS:5F6A */
extern unsigned int STRING_LITERAL_SYMBOL;                     /* DS:5F6C */
extern unsigned int TEMP_ENTRY_POOL_SEG;                     /* DS:5F6E */
extern unsigned char NO_ERRORS_YET;                 /* DS:5F76 */
extern unsigned int SHORT_TYPE;                     /* DS:5F78 */
extern unsigned int LABEL_POOL_SEG;                     /* DS:5F7A */
extern unsigned int FNBODY_WORD_A;                     /* DS:5F7E */
extern unsigned int FNBODY_CLEARED_WORD_A;                     /* DS:5F80 */
extern unsigned int MAIN_SYMBOL;                     /* DS:5F82 */
extern unsigned int CONDITIONAL_ARM_DEPTH;                     /* DS:5F84 */
extern unsigned int LINKAGE_STACK;                     /* DS:5F86 */
extern unsigned int GLOBAL_SCOPE;                     /* DS:5F88 */
extern unsigned int CSYM_POOL_SEG;                /* DS:5F8A */
extern unsigned int TEMP_DESTRUCTOR_LIST;                     /* DS:5F92 */
extern unsigned char PARSER_INIT_MARK_A5;                    /* DS:5F94 */
extern unsigned int NEW_OPERATOR_SYMBOL;                     /* DS:5F9A */
extern unsigned int TEMP_NAME_COUNTER;                     /* DS:5F9C */
extern unsigned int IMPLICIT_FUNC_TYPE;                     /* DS:5F9E */
extern unsigned int INT_FAR_FUNC_TYPE;                     /* DS:5FA0 */
extern unsigned int RUNTIME_HELPER_FUNC_TYPE;                     /* DS:5FA2 */
extern unsigned int GLOBAL_SCOPE_NAMES;                   /* DS:5FA4 */
extern unsigned int INLINE_TOKEN_STREAM;                     /* DS:5FA6 */
extern unsigned int PTRDIFF_TYPE;                     /* DS:5FA8 */
extern unsigned int LIST_CELL_POOL_SEG;                     /* DS:5FAA */
extern unsigned int CONS_CELL_POOL_SEG;                     /* DS:5FB2 */
extern unsigned int HIDDEN_RETURN_PARAM_RECORD;                     /* DS:5FBA */
extern unsigned char CPU_LEVEL_1_FLAG;                    /* DS:5FBC */
extern unsigned char CPU_IS_286;                    /* DS:5FBD */
extern unsigned int VTABLE_ENTRY_CLASS_TYPE;                     /* DS:5FBE */
extern unsigned int FILE_INIT_EXPR_QUEUE;                     /* DS:5FC0 */
extern unsigned int EXPR_START_FLAG_MASK;                     /* DS:5FC2 */
extern unsigned int CHAR_POINTER_TYPE;                     /* DS:5FC4 */
extern unsigned int TYPE_LOCAL;                     /* DS:5FC6 */
extern unsigned char ENUM_BODY_TREE_FLAG;                    /* DS:5FC8 */
extern unsigned int PLAIN_CHAR_KIND;                     /* DS:5FCA */
extern unsigned int INT_NEAR_FUNC_TYPE;                     /* DS:5FCC */
extern unsigned int VOID_NOARG_FUNC_TYPE;                     /* DS:5FCE */
extern unsigned int BASE_LIST_SEG;                  /* DS:5FD0 */
extern unsigned int SYMBOL_POOL_SEG;                   /* DS:5FD8 */
extern unsigned int SCOPE_LINK10_MARK;                     /* DS:5FDC */
extern unsigned int SCOPE_LINK10_MARK_HIGH;                     /* DS:5FDE */
extern unsigned int VOID_POINTER_TYPE;                     /* DS:5FE0 */
extern unsigned int IMPLICIT_FUNC_PTR_TYPE;                     /* DS:5FE2 */
extern unsigned int REPLAY_STREAM_2;                     /* DS:5FEA */
extern unsigned int REPLAY_STREAM_3;                     /* DS:5FEC */
extern unsigned int FORMAL_POOL_SEG;            /* DS:5FEE */
extern unsigned int PACKED_EXPR_POOL_SEG;                     /* DS:5FF6 */
extern unsigned int CURRENT_CLASS_TYPE;                     /* DS:5FFE */
extern unsigned char WARNING_SWITCH_STATE[];                  /* DS:6000 */
extern unsigned char WARN_PRO_FLAG;                    /* DS:601A */
extern unsigned int TOKEN_MASK;                     /* DS:603C */
extern unsigned char IN_ERROR_RECOVERY;                   /* DS:603E */
extern unsigned int INT_NEAR_FUNC_PTR_TYPE;                     /* DS:6040 */
extern unsigned int INT_FAR_FUNC_PTR_TYPE;                     /* DS:6042 */
extern unsigned int CURRENT_LINKAGE;                     /* DS:6044 */
extern unsigned int STORAGE_RECORD_COUNT;                     /* DS:6046 */
extern unsigned int TYPE_DEBUG_ID_COUNTER;                     /* DS:6048 */
extern unsigned int DEBUG_CLASS_INDEX_NEXT;                     /* DS:604A */
extern unsigned int DEBUG_MEMBER_COUNTER;                     /* DS:604C */
extern unsigned char PARSER_RESET_BYTE_B;                    /* DS:604E */
extern unsigned int DESTRUCTOR_ENTRY_SERIAL;                     /* DS:6050 */
extern unsigned int DELETE_OPERATOR_SYMBOL;                     /* DS:6052 */
extern unsigned int NON_CPP_CLEARED_WORD_B;                     /* DS:6054 */
extern unsigned int CACHE_POOL;                     /* DS:6056 */
extern unsigned int SIZE_T_TYPE;                     /* DS:605E */
extern unsigned int MEMBER_PTR_PAD_MEMBER;                     /* DS:6060 */
extern int C28_LITERAL_PATCH;                       /* DS:629C */
extern unsigned int LOGICAL_LINE;                   /* DS:62B0 */
extern unsigned int DIAG_FUNC_NAME_HIGH;                     /* DS:62AC */
extern unsigned int CURRENT_FILE_NAME;                     /* DS:62AE */
extern unsigned int OPERAND_LIST_BASE;                     /* DS:62B2 */
extern unsigned int OPERATOR_STACK_OFFSET;                     /* DS:62B4 */
extern unsigned int OPERATOR_STACK_POOL;                     /* DS:62B6 */
extern unsigned int OPERAND_LIST_HEAD;                     /* DS:62BE */
extern int OPERATOR_STACK_DEPTH;                              /* DS:62C0 */
extern unsigned int MEMBER_INIT_EXPR;                     /* DS:62C4 */
extern unsigned int COMPILE_FILE_COUNT;                     /* DS:62C6 */
extern unsigned int C_DECL_SCOPE;                     /* DS:7D4A */
extern char TOKEN_TEXT_BUFFER[];                          /* DS:62D0 */
extern char EMIT_LIMIT;                             /* DS:72CE */
extern char near NAME_BUFFER[];                     /* DS:72D0 */
extern unsigned int C_FUNC_START_CLEARED_WORD;                     /* DS:72F2 */
extern unsigned char MACRO_MODE;                    /* DS:7302 */
extern unsigned char MODEL_FAR_DATA;                  /* DS:7304 */
extern unsigned int CURRENT_LINE;                   /* DS:7306 */
extern unsigned int LEX_FILE_SERIAL_NODE;                     /* DS:7308 */
extern char MACRO_NAME_UNEXPANDED;                             /* DS:730E */
extern unsigned char MACRO_MARK_FE_SEEN;                    /* DS:730F */
extern unsigned int TYPE_POOL_LENGTH_MARK;                     /* DS:7310 */
extern unsigned int PLAIN_INT_TYPE;                     /* DS:7316 */
extern unsigned int STRING_CHAR_TYPE;                     /* DS:7318 */
extern unsigned int IMPLICIT_FUNCTION_TYPE;                     /* DS:731A */
extern unsigned int C_HELPER_FUNC_TYPE;                     /* DS:731C */
extern unsigned int BACKEND_OUTPUT_BEGUN_FLAG;                     /* DS:731E */
extern unsigned int SWITCH_CASE_LIST;                     /* DS:732A */
extern unsigned int SWITCH_DEFAULT_LABEL;                     /* DS:732C */
extern int STATEMENT_LABELED_FLAG;                              /* DS:732E */
extern unsigned char COMPILER_TABLES_INIT_FLAG;                    /* DS:7330 */
extern unsigned int BITFIELD_INIT_PENDING;                     /* DS:733E */
extern unsigned int BITFIELD_INIT_BITS;                     /* DS:7340 */
extern unsigned int BITFIELD_INIT_OFFSET;                     /* DS:7342 */
extern unsigned char C_FUNC_DEF_SET_ONLY_FLAG;                    /* DS:7345 */
extern unsigned int C_STRING_LITERAL_SYMBOL;                     /* DS:7354 */
extern long HEAP_RESERVE_BYTES;                             /* DS:62C8 */
extern unsigned int SCOPE_POOL_SEG;                       /* DS:7356 */
extern unsigned int PARAM_SCOPE_MARK;                     /* DS:735A */
extern unsigned int PARAM_SCOPE_MARK_AUX;                     /* DS:735C */
extern unsigned int STRING_POOL_SEG;                      /* DS:7372 */
extern unsigned int MEMBER_SEGMENT;                 /* DS:73C8 */
extern unsigned int CONTEXT_PTR;                    /* DS:7CA0 */
extern unsigned int DECLARATOR_NODE_POOL_SEG;                     /* DS:7CA2 */
extern unsigned int EXPR_POOL_UNIT;                     /* DS:7CAE */
extern unsigned int EXPR_POOL_USED;                     /* DS:7CB0 */
extern unsigned int SEGMENT_POOL_USED;                     /* DS:7CB6 */
extern unsigned int C_PARAM_POOL_SEG;                     /* DS:7CBA */
extern char SAVED_OPTION_BLOCK[];                           /* DS:7CC2 */
extern unsigned int SOURCE_FILE_LIST;                     /* DS:7D48 */
extern unsigned int CURRENT_BANK_INDEX;                     /* DS:7D4C */
extern unsigned int DIRECTIVE_MODE;                 /* DS:7D54 */
extern unsigned int LINE_RECORD;                    /* DS:7D4E */
extern unsigned int POOL_A;                         /* DS:7D5A */
extern unsigned int POOL_A_STEP;                    /* DS:7D5C */
extern unsigned int POOL_A_UNIT;                    /* DS:7D5E */
extern char LINKER_Y_SWITCH_FLAGS[];                           /* DS:7D5F */
extern unsigned int POOL_A_USED;                    /* DS:7D60 */
extern unsigned int TOKEN_POOL;                     /* DS:7D62 */
extern unsigned int TOKEN_POOL_STEP;                /* DS:7D64 */
extern unsigned int TOKEN_POOL_UNIT;                /* DS:7D66 */
extern unsigned int TOKEN_POOL_USED;                /* DS:7D68 */
extern unsigned int LINE_POOL;                      /* DS:7D74 */
extern unsigned int LINE_POOL_STEP;                 /* DS:7D76 */
extern unsigned int CONDITION_MARK;                 /* DS:7D78 */
extern unsigned int CONDITION_STATE;                /* DS:7D7A */
extern unsigned int TOKEN_FILE_NODE;                     /* DS:7D80 */
extern unsigned int TOKEN_LINE;                     /* DS:7D82 */
extern unsigned int TOKEN_LENGTH;                     /* DS:7D84 */
extern unsigned int CONTEXT_SEG;                    /* DS:7D90 */
extern unsigned int CONTEXT_SEG_STEP;               /* DS:7D92 */
extern unsigned int CONTEXT_SEG_UNIT;               /* DS:7D94 */
extern unsigned int CONTEXT_SEG_USED;               /* DS:7D96 */
extern unsigned int INPUT_BUFFER;                   /* DS:7DB0 */
extern unsigned int INPUT_ACTIVE;                   /* DS:7D98 */
extern unsigned int FREE_MACRO_CONTEXT_LIST;                     /* DS:7D9A */
extern unsigned int INPUT_UNGET_FLAG;               /* DS:7D9C */
extern unsigned int CURRENT_FILE_CONTEXT;                     /* DS:7D9E */
extern unsigned int LEXER_INIT_CLEARED_WORD;                     /* DS:7DA0 */
extern int INPUT_UNGET_CHAR;                        /* DS:7DA2 */
extern unsigned int STRING_DATA;                    /* DS:7DA4 */
extern long INPUT_FILE_POS;                         /* DS:7DA8 */
extern unsigned int ECHO_NEXT_LINE;                     /* DS:7DAE */
extern unsigned int CURRENT_SYMBOL;                 /* DS:7DB2 */
extern unsigned int BREAK_POLL_COUNTER;                  /* DS:7DB4 */
extern unsigned int COMPILE_FAILED;                     /* DS:7DBA */
extern unsigned char C51_Y_LINK_OPTIONS[26];        /* DS:7DC0 */
extern char near TOKEN_TEXT[3];                     /* DS:7DDA */
extern unsigned int BSS_SEGMENT_NAME;                     /* DS:7E0C */
extern unsigned int C52_FAR_SERIAL;                 /* DS:7E0E */
extern unsigned int CODE_SEGMENT_NAME;                     /* DS:7DE0 */
extern unsigned int BSS_GROUP_NAME;                     /* DS:7DE2 */
extern unsigned int DATA_BSS_GROUPS_DIFFER;                     /* DS:7DE4 */
extern unsigned int SYMBOL_A1;                      /* DS:7DE6 */
extern unsigned int CODE_GROUP_NAME;                     /* DS:7DE8 */
extern unsigned int BSS_SEGMENT_SEPARATE;                     /* DS:7DEA */
extern unsigned int BSS_CLASS_NAME;                     /* DS:7DEC */
extern unsigned int SYMBOL_A2;                      /* DS:7DEE */
extern unsigned int CODE_CLASS_NAME;                     /* DS:7DF0 */
extern char near C52_MODULE_NAME[];                 /* DS:7DF2 */
extern unsigned int PSEUDO_REG_BP_SYMBOL;                     /* DS:7DFC */
extern unsigned int PSEUDO_REG_SP_SYMBOL;                     /* DS:7DFE */
extern unsigned int DATA_SEGMENT_NAME;                     /* DS:7E00 */
extern unsigned int SYMBOL_B1;                      /* DS:7E02 */
extern unsigned int DATA_GROUP_NAME;                     /* DS:7E04 */
extern unsigned int BACKEND_MODE3_TYPE;                     /* DS:7E06 */
extern unsigned int SYMBOL_B2;                      /* DS:7E08 */
extern unsigned int DATA_CLASS_NAME;                     /* DS:7E0A */
extern unsigned int MALLOC_POOL_LENGTH_MARK;                     /* DS:7E18 */
extern unsigned int MALLOC_POOL_SEG;                     /* DS:7E10 */
extern unsigned int MALLOC_POOL_LENGTH;                     /* DS:7E14 */
extern unsigned int MALLOC_POOL_WORD6;                     /* DS:7E16 */
extern unsigned int BCC_LINE_OFFSET;                /* DS:7E1A */
extern unsigned int BCC_LINE_SEGMENT;               /* DS:7E1C */
extern unsigned int PENDING_EXTERN_RECORD_TYPE;                     /* DS:7E1E */
extern unsigned char ASM_MNEMONIC_FLAGS;                    /* DS:7E20 */
extern char ASM_STATEMENT_BUFFER[];                           /* DS:7E21 */
extern unsigned int PREAMBLE_POOL_SEG;                     /* 2.0 only: precompiled headers */
extern unsigned int MACRO_SNAPSHOT_POOL_SEG;                     /* 2.0 only: precompiled headers */
extern unsigned int PCH_INDEX_POOL_SEG;                     /* 2.0 only: precompiled headers */
extern unsigned int PCH_DEPENDENCY_POOL_SEG;                     /* 2.0 only: precompiled headers */
extern unsigned int CALL_ARGUMENT_NUMBER;                     /* DS:8026 */
extern unsigned int CALL_FUNCTION_EXPR;                     /* DS:8028 */
extern unsigned int C_UNNAMED_GLOBAL_LIST;                     /* DS:802A */
extern unsigned int C_GLOBAL_SCOPE;                     /* DS:802C */
extern char C_FUNCTION_NAME_BUFFER[];                            /* DS:802E */
extern unsigned int C_FUNCTION_SCOPE;                     /* DS:8050 */
extern unsigned int C_OLD_STYLE_PARAM_LIST;                     /* DS:8052 */
extern unsigned int PARAM_NAME;                     /* DS:8054 */
extern unsigned int C_DECL_CALL_CONVENTION;                     /* DS:8056 */
extern unsigned int C_DECL_DISTANCE;                     /* DS:8058 */
extern unsigned int C_DECLARATOR_NAME;                     /* DS:805A */
extern unsigned int C_DECL_SOURCE_LINE;                     /* DS:805E */
extern unsigned long C_DECL_START_POSITION;                    /* DS:8060 */
extern unsigned int C_DECL_START_POSITION_HIGH;                     /* DS:8062 */
extern unsigned int C_CURRENT_FUNCTION_SYMBOL;                     /* DS:8064 */
extern unsigned int C_DECL_SOURCE_FILE;                     /* DS:8068 */
extern unsigned int DECLARATOR_NAME_FILE;                     /* DS:8074 */
extern unsigned int DECLARATOR_NAME;                     /* DS:806E */
extern unsigned int DECLARATOR_NAME_LINE;                     /* DS:8072 */
extern unsigned int OUTPUT_BUFFER_FILL;                     /* DS:8076 */
extern unsigned int OUTPUT_BUFFER_SEG;                     /* DS:807A */
extern unsigned int ASM_OUTPUT_PATH;                     /* DS:807E */
extern unsigned int BACKEND_OWNER_TAG;                     /* DS:8080 */
extern unsigned int BSS_SEGMENT_ID;                     /* DS:808A */
extern unsigned int CODE_NODE_POOL_UNIT;                     /* DS:8090 */
extern unsigned int CODE_NODE_POOL_USED;                     /* DS:8092 */
extern unsigned int REG_HISTORY_POOL_SEG;                     /* DS:8096 */
extern unsigned int HISTORY_END_OFFSET;                     /* DS:809A */
extern unsigned int REG_HISTORY_POOL_FREE_LIST;                     /* DS:809C */
extern unsigned int VARIABLE_TABLE_END;                     /* DS:80A2 */
extern unsigned int VARIABLE_TABLE_FREE_LIST;                     /* DS:80A4 */
extern unsigned int DEFAULT_CODE_SEGMENT_ID;                     /* DS:80A6 */
extern unsigned int CODE_OP_POOL_SEG;                     /* DS:80A8 */
extern unsigned int CODE_OP_POOL_UNIT;                     /* DS:80AC */
extern unsigned int CODE_OP_POOL_USED;                     /* DS:80AE */
extern unsigned int CASE_ENTRY_POOL_SEG;                     /* DS:80B0 */
extern unsigned int CASE_ENTRY_POOL_UNIT;                     /* DS:80B4 */
extern unsigned int CASE_ENTRY_POOL_USED;                     /* DS:80B6 */
extern unsigned int POOL_E;                         /* DS:80B8 */
extern unsigned int POOL_E_STEP;                    /* DS:80BA */
extern unsigned int POOL_E_UNIT;                    /* DS:80BC */
extern unsigned int POOL_E_USED;                    /* DS:80BE */
extern unsigned int CODE_OPERAND_POOL_SEG;                     /* DS:80C0 */
extern unsigned int CODE_OPERAND_POOL_UNIT;                     /* DS:80C4 */
extern unsigned int CODE_OPERAND_POOL_USED;                     /* DS:80C6 */
extern unsigned int POOL_F;                         /* DS:80C8 */
extern unsigned int POOL_F_STEP;                    /* DS:80CA */
extern unsigned int POOL_F_UNIT;                    /* DS:80CC */
extern unsigned int POOL_F_USED;                    /* DS:80CE */
extern unsigned int DATA_BYTE_POOL_LENGTH;                     /* DS:80D4 */
extern unsigned int DATA_BYTE_POOL_WORD6;                     /* DS:80D6 */
extern unsigned int LINE_NUMBER_POOL_SEG;                     /* DS:80D8 */
extern unsigned int LINE_NUMBER_POOL_USED;                     /* DS:80DC */
extern unsigned int LIVE_VALUE_POOL_SEG;                     /* DS:80E0 */
extern unsigned int LIVE_VALUE_POOL_USED;                     /* DS:80E4 */
extern unsigned int LIVE_VALUE_POOL_FREE_LIST;                     /* DS:80E6 */
extern unsigned int DATA_SEGMENT_ID;                     /* DS:80E8 */
extern unsigned int DEBUG_TYPE_COUNTER;                     /* DS:80EC */
extern unsigned int SELECTED_SEGMENT_ID;                     /* DS:80EE */
extern unsigned int SEGMENT_COUNT;                     /* DS:80F0 */
extern unsigned int CODE_OUTPUT_FLAGS;                     /* DS:80F2 */
extern unsigned int CODEGEN_FUNCTION_SYMBOL;                     /* DS:80F4 */
extern unsigned int FUNCTION_CODE_SEGMENT;                     /* DS:80F6 */
extern unsigned int FUNCTION_SOURCE_FILE;                     /* DS:80F8 */
extern unsigned int FUNCTION_START_LINE;                     /* DS:80FA */
extern unsigned int FUNCTION_SOURCE_POS_LOW;                     /* DS:80FC */
extern unsigned int FUNCTION_SOURCE_POS_HIGH;                     /* DS:80FE */
extern unsigned int CODE_BLOCK_LIST_HEAD;                     /* DS:8100 */
extern unsigned int CODE_BLOCK_LIST_TAIL;                     /* DS:8102 */
extern unsigned int FUNCTION_RETURN_LABEL;                     /* DS:8104 */
extern unsigned int FRAME_LOCALS_SIZE;                     /* DS:8106 */
extern unsigned int CODEGEN_PARAMS_SIZE;                     /* DS:8108 */
extern unsigned int FRAME_HEADER_SIZE;                     /* DS:810A */
extern unsigned int FUNCTION_OUTER_SCOPE_BLOCK;                     /* DS:810C */
extern unsigned int CODEGEN_RETURN_TYPE;                     /* DS:810E */
extern unsigned int CODEGEN_PARAM_LIST;                     /* DS:8110 */
extern unsigned char CODEGEN_CALL_CONV;                    /* DS:8112 */
extern unsigned int CODEGEN_FUNCTION_FLAGS;                     /* DS:8114 */
extern unsigned int FUNCTION_SERIAL;                     /* DS:8116 */
extern unsigned int CURRENT_CODE_BLOCK;                     /* DS:8118 */
extern unsigned int CODE_OP_NEXT_INDEX;                     /* DS:811A */
extern unsigned int CODEGEN_USED_REG_MASK;                     /* DS:811C */
extern unsigned int FUNCTION_CLAIMED_REG_MASK;                     /* DS:811E */
extern unsigned int SAVED_REG_MASK;                     /* DS:8120 */
extern unsigned int LIVE_VALUE_SPILL_END;                     /* DS:8124 */
extern unsigned int LIVE_VALUE_END;                     /* DS:8126 */
extern unsigned int CURRENT_SCOPE_BLOCK;                     /* DS:8128 */
extern unsigned int JUMP_OPT_KEEP_EMPTY_BLOCKS;                     /* DS:812E */
extern signed char RESOLVED_REQUEST_COUNT;                      /* DS:8132 */
extern unsigned int CURRENT_INSN_INDEX;                     /* DS:8134 */
extern unsigned int BLOCK_CLAIMED_REG_MASK;                     /* DS:8136 */
extern unsigned int ALLOCATABLE_REGISTER_MASK;                     /* DS:8138 */
extern unsigned int REGALLOC_SCOPE_NODE;                     /* DS:813C */
extern unsigned int PENDING_REGISTER_MASK;                     /* DS:8172 */
extern unsigned int BLOCK_FREE_REGISTER_MASK;                     /* DS:8174 */
extern signed char PENDING_RESULT_REGISTER;                      /* DS:8178 */
extern int PENDING_REQUEST_COUNT;                              /* DS:817A */
extern signed char SPILLED_REQUEST_COUNT;                      /* DS:817C */
extern unsigned int CROSS_JUMP_CHANGED;                     /* DS:817E */
extern unsigned int PEEPHOLE_STORE_STAMP;                     /* DS:8180 */
extern unsigned int PEEPHOLE_MEMORY_STORE_STAMP;                     /* DS:81E2 */
extern unsigned int OUTPUT_BUFFER_LIMIT;                     /* DS:825E */
extern unsigned int OUTPUT_BUFFER_POS;                     /* DS:8260 */
extern unsigned int CODE_BYTE_POOL_FREE_LIST;                     /* DS:8262 */
extern unsigned int CODE_FRAGMENT_POOL_SEG;                     /* DS:8264 */
extern unsigned int CODE_FRAGMENT_POOL_USED;                     /* DS:8268 */
extern unsigned int CODE_FRAGMENT_POOL_FREE_LIST;                     /* DS:826A */
extern unsigned int QUEUED_WORD_POOL_SEG;                     /* 2.0 only */
extern unsigned int SEG_DATA_BLOCK_POOL_SEG;                     /* DS:8274 */
extern unsigned int RELOCATION_POOL_SEG;                     /* DS:829C */
extern unsigned int SEGDEF_POOL_SEG;                     /* DS:82AC */
extern unsigned int SEGMENT_LIST_TAIL;                     /* DS:82B8 */
extern unsigned int SELECTED_SEGDEF_ENTRY;                     /* DS:82BA */
extern unsigned int SELECTED_SEGDEF_COPY;                     /* DS:82BC */
extern unsigned int GROUP_LIST_HEAD;                     /* DS:82BE */
extern unsigned int GROUP_LIST_TAIL;                     /* DS:82C0 */
extern unsigned int GROUP_COUNT;                     /* DS:82C2 */
extern unsigned int ASM_OUTPUT_FLAGS;                     /* DS:82C4 */
extern unsigned int PARAM_FRAME_BASE;                     /* DS:82C6 */
extern unsigned char STACK_BALANCE_NEEDED;                    /* DS:82CD */
extern unsigned int FRAME_PUSHED_REG_BYTES;                     /* DS:82CE */
extern int CALL_ARG_SPLIT_COUNT;                              /* DS:82D2 */
extern unsigned int near EVAL_STACK_VALUES[];              /* DS:82D4 */
extern unsigned int near EVAL_STACK_TEMP_NODES[];              /* DS:82D6 */
extern unsigned int POOLED_NODE_STACK[];                   /* DS:8464 */
extern unsigned int OUTER_SCOPE_EXIT_VALUE;                     /* DS:852E */
extern unsigned int REGISTER_HISTORY_CURSOR;                     /* DS:8530 */
extern unsigned int SWITCH_TABLE_LIST;                     /* DS:8532 */
extern unsigned int CURRENT_CODE_FRAGMENT;                     /* DS:8536 */
/* 1.01: fields of the asm operand records FIRST_ASM_OPERAND (DS:8544) and
   SECOND_ASM_OPERAND (DS:854E), which the sources that use these names declare; 10 bytes
   under -a (end comment). */
#define OPERAND_FIELD(r,t,o) (*(t near *)((char near *)&(r)+(o)))
#define FIRST_OPERAND_SEG_REG    OPERAND_FIELD(FIRST_ASM_OPERAND,unsigned char,2)  /* DS:8546 */
#define FIRST_OPERAND_INDEX_REG  OPERAND_FIELD(FIRST_ASM_OPERAND,unsigned char,3)  /* DS:8547 */
#define FIRST_OPERAND_REG        OPERAND_FIELD(FIRST_ASM_OPERAND,unsigned char,4)  /* DS:8548 */
#define FIRST_OPERAND_VALUE      OPERAND_FIELD(FIRST_ASM_OPERAND,unsigned int,6)   /* DS:854A */
#define SECOND_OPERAND_SEG_REG   OPERAND_FIELD(SECOND_ASM_OPERAND,unsigned char,2) /* DS:8550 */
#define SECOND_OPERAND_INDEX_REG OPERAND_FIELD(SECOND_ASM_OPERAND,unsigned char,3) /* DS:8551 */
#define SECOND_OPERAND_REG       OPERAND_FIELD(SECOND_ASM_OPERAND,unsigned char,4) /* DS:8552 */
#define SECOND_OPERAND_VALUE     OPERAND_FIELD(SECOND_ASM_OPERAND,unsigned int,6)  /* DS:8554 */
extern unsigned char near *OBJ_RECORD_CURSOR;              /* DS:8562 */
extern unsigned int OBJ_RECORD_CHECKSUM;                     /* DS:8564 */
extern unsigned int LINE_MARK_LAST_FILE;                     /* DS:8566 */
extern unsigned int SAVE_SS;                        /* DS:8568 */
extern unsigned int SAVE_SP;                        /* DS:856A */
extern char near ENV_BUFFER[];                      /* DS:856C */
extern char near SEARCH_BUFFER[];                   /* DS:85EC */

/* Strings the code reaches by address (names made from their text by
   tools/namestrings.py; the original passes their DS offsets). */
extern char STR_C_7[];                              /* DS:06BF "C++" */
extern char STR_C_8[];                              /* DS:06C3 "C" */
extern char STR_ARRAY_BOUNDS_2[];                   /* DS:31EF "Array bounds" */
extern char STR_DEBUG_C_2[];                        /* DS:344F "+\r\n\t?debug\tC " */
extern char STR_EXTRN[];                            /* DS:3460 "\textrn\t" */
extern char STR_NEAR_3[];                           /* DS:3468 "near" */
extern char STR_PUBLIC_2[];                         /* DS:346D "\tpublic\t" */
extern char STR_EQU_S[];                            /* DS:3476 "\tequ\ts@+" */
extern char STR_EQU[];                              /* DS:347F "\tequ\t" */
extern char STR_D[];                                /* DS:3493 "d@" */
extern char STR_B[];                                /* DS:3496 "b@" */
extern char STR_TURBOFLOAT_2[];                     /* DS:349A "__turboFloat" */
extern char STR_COLON_2[];                          /* DS:3516 ":" */
extern char STR_SCOPY_2[];                          /* DS:3B98 "scopy@" */
extern char STR_FTOL[];                             /* DS:3B9F "ftol@" */
extern char STR_TEXT[];                             /* DS:4F58 "_TEXT" */
extern char STR_STKLEN_2[];                         /* DS:4F5E "_stklen" */
extern char STR_BRKLVL[];                           /* DS:4F66 "__brklvl" */
extern char STR_N[];                                /* DS:4F87 "N_" */
extern char STR_F[];                                /* DS:4F8A "F_" */
extern char STR_SLXMUL[];                           /* DS:5006: near pointer to 533A, "lxmul@" */
extern char STR_COLON_CR_NL[];                      /* DS:50C0 ":\r\n" */
extern char STR_DEBUG_L[];                          /* DS:50C4 "\t?debug\tL " */
extern char STR_DW[];                               /* DS:50CF "dw\t" */
extern char STR_SHORT[];                            /* DS:50D3 "short " */
extern char STR_NEAR_PTR[];                         /* DS:50DA "near ptr " */
extern char STR_FAR_PTR[];                          /* DS:50E4 "far ptr " */
extern char STR_TAB_AT_AT[];                        /* DS:50ED "\t@@" */
extern char STR_JMP[];                              /* DS:50F1 "\tjmp\t" */
extern char STR_OBJ_3[];                            /* DS:5190 ".obj" */
extern char STR_DGROUP_2[];                         /* DS:5195 "DGROUP@" */
extern char STR_TC86_BORLAND_TURBO_C_2_0[];         /* DS:51ED "TC86 Borland Turbo C++ 1.01" */
extern char STR_MOV_BX_SP[];                        /* DS:5289 "\tmov\tbx,sp\r\n" */
extern char STR_ADD_SS_BX[];                        /* DS:5296 "\tadd\tss:[bx+" */
extern char STR_RBRACKET_COMMA[];                   /* DS:52A3 "]," */
extern char STR_JMP_FAR_PTR[];                      /* DS:52A6 "\r\n\tjmp\tfar ptr " */
extern char STR_JMP_NEAR_PTR[];                     /* DS:52B6 "\r\n\tjmp\tnear ptr " */
extern char STR_ASM_2[];                            /* DS:52C7 ".asm" */
extern char STR_286[];                              /* DS:52CC "\t.286\r\n" */
extern char STR_287[];                              /* DS:52D4 "\t.287\r\n" */
extern char STR_286P[];                             /* DS:52DC "\t.286p\r\n" */
extern char STR_IFNDEF_VERSION_DEBUG_MACRO_E[];     /* DS:52E5 "\tifndef\t??version\r\n?debug\tmacro\r\n" */
extern char STR_QUOTE_CR_NL[];                      /* DS:53BD ""\r\n" */
extern char STR_GROUP[];                            /* DS:53C1 "\tgroup\t" */
extern char STR_ASSUME_CS_2[];                      /* DS:53C9 "\tassume\tcs:" */
extern char STR_DS[];                               /* DS:53D5 ",ds:" */
extern char STR_D_LABEL_BYTE_D_W_LABEL_WORD[];      /* DS:53DA "d@\tlabel\tbyte\r\nd@w\tlabel\tword\r\n" */
extern char STR_B_LABEL_BYTE_B_W_LABEL_WORD[];      /* DS:53FA "b@\tlabel\tbyte\r\nb@w\tlabel\tword\r\n" */
extern char STR_DEBUG_C_E9[];                       /* DS:541A "\t?debug\tC E9\r\n" */
extern char STR_S_LABEL_BYTE[];                     /* DS:5429 "s@\tlabel\tbyte\r\n" */
extern char STR_EXTRN_DGROUP_WORD[];                /* DS:543E "\textrn\tDGROUP@:word\r\n" */
extern char STR_EXTRN_TURBOFLOAT_WORD[];            /* DS:5454 "\textrn\t__turboFloat:word\r\n" */
extern char STR_JMP_WORD_PTR_CS[];                  /* DS:5477 "\tjmp\tword ptr cs:@" */
extern char STR_C_6[];                              /* DS:548A "@C" */
extern char STR_BX[];                               /* DS:548D "[bx]\r\n" */
extern char STR_MOV_BX_OFFSET[];                    /* DS:5494 "\tmov\tbx,offset " */
extern char STR_MOV[];                              /* DS:54A4 "\tmov\t" */
extern char STR_CS_DGROUP[];                        /* DS:54AA ",cs:DGROUP@\r\n" */
extern char STR_JMP_WORD_PTR_CS_BX[];               /* DS:54B8 "\tjmp\tword ptr cs:[bx+" */
extern char STR_DEBUG_C_3[];                        /* DS:5500 "\t?debug\tC " */
extern char STR_DEBUG_C_4[];                        /* DS:550B "+\r\n\t?debug\tC " */
extern char STR_PUSH_CS_CALL[];                     /* DS:5519 "push\tcs\r\n\tcall\t" */
extern char STR_DB_0CBH[];                          /* DS:5529 "db\t0cbh\r\n" */
extern char STR_FCOMPP[];                           /* DS:5533 "FCOMPP\r\n" */
extern char STR_P_ST[];                             /* DS:553C "P\tst(" */
extern char STR_ST_0[];                             /* DS:5542 "),st(0)\r\n" */
extern char STR_ST_0_ST[];                          /* DS:554C "st(0),st(" */
extern char STR_0[];                                /* DS:5556 ",0\r\n" */
extern char STR_AX_AX[];                            /* DS:555B "ax,ax," */
extern char STR_BYTE[];                             /* DS:55B6 "byte" */
extern char STR_WORD[];                             /* DS:55BB "word" */
extern char STR_FAR_2[];                            /* DS:55CC "far" */
extern char STR_SEGMENT[];                          /* DS:55D0 "\tsegment " */
extern char STR_PARA[];                             /* DS:55DA "para" */
extern char STR_PUBLIC[];                           /* DS:55DF " public " */
extern char STR_CRLF_3[];                           /* DS:55E8 "\r\n" */
extern char STR_SEGMENT_VIRTUAL[];                  /* DS:55EB "\tsegment\tvirtual\r\n" */
extern char STR_DB_2[];                             /* DS:55FE "\tdb\t" */
extern char STR_DUP_0[];                            /* DS:5603 " dup (0)\r\n" */
extern char STR_DUP[];                              /* DS:560E " dup (?)\r\n" */
extern char STR_ASSUME_CS[];                        /* DS:5619 "\tassume\tcs:" */
extern char STR_PROC[];                             /* DS:5625 "\tproc\t" */
extern char STR_NEAR_2[];                           /* DS:562C "near" */
extern char STR_LABEL[];                            /* DS:5631 "\tlabel\t" */
extern char STR_DW_2[];                             /* DS:5641 "\tdw\t" */
extern char STR_DD[];                               /* DS:5646 "\tdd\t" */
extern char STR_C_5[];                              /* DS:564B "@C" */
extern char STR_LABEL_WORD[];                       /* DS:564E "\tlabel\tword\r\n" */
extern char STR_FIARQQ[];                           /* DS:519D "FIARQQ" */
extern char STR_FJARQQ[];                           /* DS:51A4 "FJARQQ" */
extern char STR_FIERQQ[];                           /* DS:51AB "FIERQQ" */
extern char STR_FISRQQ[];                           /* DS:51B2 "FISRQQ" */
extern char STR_FJSRQQ[];                           /* DS:51B9 "FJSRQQ" */
extern char STR_FICRQQ[];                           /* DS:51C0 "FICRQQ" */
extern char STR_FJCRQQ[];                           /* DS:51C7 "FJCRQQ" */
extern char STR_FIDRQQ[];                           /* DS:51CE "FIDRQQ" */

/* Strings the code reaches by address (names made from their text by
   tools/namestrings.py; the original passes their DS offsets). */
extern char STR_RPAREN[];                           /* DS:5562 ")" */
extern char STR_SEG[];                              /* DS:5564 "seg " */
extern char STR_BYTE_2[];                           /* DS:5569 "byte" */
extern char STR_QWORD[];                            /* DS:556E "qword" */
extern char STR_DWORD[];                            /* DS:5574 "dword" */
extern char STR_TBYTE[];                            /* DS:557A "tbyte" */
extern char STR_FAR_5[];                            /* DS:5580 "far" */
extern char STR_NEAR_6[];                           /* DS:5584 "near" */

extern signed char REGISTER_NEED_TABLE[];           /* DS:4EA5: register need by operator class (x21) and value kind */
extern char STR_END_CRLF_EOF[];                     /* DS:546F "\tend\r\n\x1a" */

/* Turbo C++ 1.01: this is bc20/bcc's DATA.H, with TCC.EXE's addresses and without the data
   2.0 added for code 1.01 does not have, so that a carried source that uses it fails to
   compile: the sign that 1.01 lacks that code path (src/include/README.md).
   OPTION_SS_EQUALS_DS the SS==DS test of near pointer modes 3 and 4 (1.01 tests
   OPTION_DS_NOT_SS and MODEL_FAR_DATA only) POOL_HASH the bank of based-pointer base names
   (1.01 keeps them in STRING_POOL_SEG, declared above) DEFAULT_SOURCE_EXT the default
   source extension set by -P (1.01's driver/DRVLINK.C picks ".cpp" or ".c" by OPTION_FLAGS)
   OPTION_WINDOWS_MODE is 2.0-only too, but module headers and sources declare it, not this
   file. TYPECHECK_OP_FLAGS names the flag table itself (DS:3164), indexed [op-8] as TCC.EXE
   does (expr/EXPRPARS.C), where 2.0's code indexes [op] from a base 16 bytes lower.
   BCC_TREE_LINK is STMT_SCOPE_BLOCK (#define): in 1.01 both are the word at DS:5CE0. The C
   front end (STMTC.C, CDECL.C) and the C++ front end (FUNCDEF.C, CPPSCOPE.C, CTORBODY.C,
   DEBUGREC.C) lay out their per-function state over the same bytes: the C one as char
   RETURN_FORM_SEEN, int STMT_SCOPE_BLOCK, int STRUCT_RETURN_PARAM; the C++ one as int
   RETURN_FORM_SEEN, int BCC_TREE_LINK, char CODE_UNREACHABLE, char
   STMT_NO_GOTO_OR_LABEL_FLAG, int LOOP_NEST_FACTOR. 2.0 packs bytes, so its C words are one
   byte below its C++ words; 1.01's -a pads the char, and both names land on DS:5CE0
   (TCC.EXE: FUNCDEF writes [5CE0] from CURRENT_SCOPE, STMTC and CDECL save and set it,
   CPPSCOPE compares with it, DEBUGREC reads it). Neither 2.0 name is a mislabel.
   CODE_UNREACHABLE is the low byte of STRUCT_RETURN_PARAM (#define), the same overlay one
   word on: 1.01's C++ char at DS:5CE2 is the C word's first byte (STMTCPP.C).
   TAG_BODY_POOL_SEG is 2.0's too (1.01 keeps tag bodies in TYPE_POOL; POOL.H's TAG_W reads
   that), but stays declared: 18 carried sources name it, and removing it stops 13 of them
   from compiling (docs/TOOLCHAIN.md). A source must not use it. FIRST_OPERAND_* and
   SECOND_OPERAND_* are #defines, not externs: they name fields of FIRST_ASM_OPERAND and
   SECOND_ASM_OPERAND, which 2.0 packs into 9 bytes (kind word 0, segment override 2, index
   3, register 4, value 5, symbol 7) and 1.01's -a lays out in 10 (value 6, symbol 8;
   TCC.EXE clears 0Ah bytes and copies the records with cx=0Ah). bc20/bcc declared each
   field as a variable at 2.0's address; the macros give 1.01's offsets from the record,
   which each source that uses them declares (EMITINSN.C as a struct Operand, EMITBLK.C as a
   word), so carried sources compile unchanged. SCOPE_POOL_SEG is declared here (bc20/bcc
   left it to the sources and module headers, since INITPOOL.H declares it as a struct Pool,
   as with STRING_POOL_SEG). OPERATOR_HELPER_NAME_TABLE is the address EMIT_OPERATOR_HELPER
   (CGEXPR.C) indexes by operator*4 + value kind*2: DS:4F08, 36h before the first name
   pointer. In 2.0 that is also where EXPR_REGISTER_NEED's operator class table starts
   (FLOWBLK.C reads it [op-1]), and COMPARE_OP_TO_JUMP's two jump kind tables are +45 and
   +51 from it (indexed by compare ops 1Dh..22h); 2.0's sources write them so. 1.01 orders
   the data differently (class table at DS:4EFB, then the jump kinds, a pad byte, the name
   pointers at DS:4F3E), so the class table and the jump kind tables have names of their
   own: OPERATOR_CLASS_TABLE (DS:4EFB), UNSIGNED_COMPARE_JUMP_KIND (DS:4F14) and
   SIGNED_COMPARE_JUMP_KIND (DS:4F1A). The two jump kind names, like
   OPERATOR_HELPER_NAME_TABLE, are the biased bases the code indexes, not the first byte of
   their data. */

#endif
