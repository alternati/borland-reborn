/* BACKEND.H: names for the numbers in the code generator's records: registers, operand
   kinds, jump kinds, block kinds and flags, op flags, variable flags, fixup kinds.  1.01's,
   named in the readability pass; each group says what shows its meaning.  The fields are
   FIELDS.H's, code ops and instruction numbers are in CODEOP.H. */
#ifndef BACKEND_H
#define BACKEND_H
/* The two words of a long or far pointer variable.  The volatile pair makes TCC read the words
   again at every use, as the original does in some functions. */
#define LOW_WORD(v) (((unsigned int near *)&(v))[0])
#define HIGH_WORD(v) (((unsigned int near *)&(v))[1])
#define VOLATILE_LOW(v) (((volatile unsigned int near *)&(v))[0])
#define VOLATILE_HIGH(v) (((volatile unsigned int near *)&(v))[1])
/* Register numbers (COP_REGISTER, VAR_REGISTER, struct Operand's registers, the register
   arguments of the EMIT_INSN_ functions).  From REGISTER_ENCODING_TABLE (the numbers an
   instruction holds) and REG_CLASS_MASK_TABLE, where bit n is register n.  0 to 7 are the
   byte registers; the even ones are also AX, DX, BX, CX, by the size of the op. */
#define REG_AX 0       /* or AL */
#define REG_AH 1
#define REG_DX 2       /* or DL */
#define REG_DH 3
#define REG_BX 4       /* or BL */
#define REG_BH 5
#define REG_CX 6       /* or CL */
#define REG_CH 7
#define REG_SI 8
#define REG_DI 9
#define REG_BP 10
#define REG_SP 11
#define REG_ES 12
#define REG_DS 13
#define REG_CS 14
#define REG_SS 15
#define REG_NONE 0xFF  /* no register assigned */
/* struct Operand's kind (OPERAND_FROM_NODE and the EMIT_INSN_ functions fill it). */
#define OPK_NONE 0
#define OPK_REGISTER 1   /* reg */
#define OPK_OFFSET 2     /* a symbol's offset */
#define OPK_SEGMENT 3    /* a symbol's segment */
#define OPK_IMMEDIATE 4  /* value */
#define OPK_MEMORY 5
/* Jump kinds (CNODE_JUMP_KIND, FRAG_JUMP_KIND): the index into JUMP_MNEMONIC_TEXT, which
   gives the mnemonics.  JMP_SHORT_BIT is added in a fragment; alone it means no jump. */
#define JMP_NONE 0
#define JMP_ALWAYS 1          /* jmp */
#define JMP_L 2
#define JMP_G 3
#define JMP_B 4
#define JMP_A 5
#define JMP_LE 6
#define JMP_GE 7
#define JMP_BE 8
#define JMP_AE 9
#define JMP_E 0x0A
#define JMP_NE 0x0B
#define JMP_C 0x0C
#define JMP_NC 0x0D
#define JMP_O 0x0E
#define JMP_NO 0x0F
#define JMP_S 0x10
#define JMP_NS 0x11
#define JMP_P 0x12
#define JMP_NP 0x13
#define JMP_LOOPZ 0x14
#define JMP_LOOPNZ 0x15
#define JMP_CXZ 0x16          /* jcxz */
#define JMP_LOOP 0x17
#define JMP_SHORT_BIT 0x100
#define JMP_DATA_WORD 0x118   /* a word with a label's offset (dw), in a fragment */
#define JMP_KIND_MASK 0xF8FF  /* the kind without the bits 0x0700 */
/* CNODE_KIND and CNODE_FLAGS of a flow block (FLOWBLK.C, SWITCH.C, JUMPOPT.C). */
#define CNK_CODE 0
#define CNK_SCOPE_ENTRY 1
#define CNK_SCOPE_EXIT 2
#define CNK_LABEL 3
#define CNK_SWITCH 4
#define CNK_ASM_LABEL 5
/* CNODE_KIND of a switch table, a record of the same pool that is on SWITCH_TABLE_LIST and not
   among the blocks (EMIT_SWITCH_TABLES, SWITCH.C). */
#define SWT_VALUES 1               /* the case values, then their labels, scanned by the code */
#define SWT_JUMPS 2                /* labels, indexed by the selector */
#define CNF_LONG_SWITCH 4          /* the selector is a long */
#define CNF_PENDING 8              /* the next block is resolved later
                                      (RESOLVE_PENDING_NEXT_BLOCK) */
#define CNF_REGS_UNKNOWN 0x10      /* the register contents are not known at the start */
#define CNF_JUMP_FIXED 0x100       /* the jump is left as it is (JUMPOPT.C) */
#define CNF_UNSIGNED_SWITCH 0x200
/* COP_FLAGS of a code op (NEW_CODE_NODE's second argument): EMITBLK.C and REGALLOC.C. */
#define COPF_IN_OPERAND 1      /* part of its parent's operand, no code of its own */
#define COPF_IN_PLACE 2        /* works on its left operand, where it is */
#define COPF_WRITTEN 4         /* written (an operand of a storing op) */
#define COPF_USED 8            /* its result is used */
#define COPF_PAIR_FIRST 0x10   /* first op of a pair: ADD before ADC, CWD before IDIV
                                  (inferred) */
#define COPF_PAIR_SECOND 0x20  /* second op of a pair; nothing tests it (inferred) */
#define COPF_DEAD 0x40         /* no code */
#define COPF_DONE 0x80         /* already handled */
#define COPF_NO_CODE 0x41      /* COPF_IN_OPERAND or COPF_DEAD */
/* Flags of an op in OPCODE_DESCRIPTOR_TABLE (longs), as the passes read them. */
#define OPDF_LEAF 0x1L           /* a variable */
#define OPDF_FPU 0x2L            /* an 8087 op */
#define OPDF_WRITES_LEFT 0x4L    /* writes its left operand */
#define OPDF_NO_OPERANDS 0x20L   /* its operand words are not ops */
#define OPDF_IN_LEFT_REG 0x100L  /* leaves its value in its left operand's register */
#define OPDF_FORGETS 0x400L      /* a call: the register contents are lost */
#define OPDF_HELPER 0x1000L      /* done by a run-time helper */
#define OPDF_NO_CODE 0x2000L     /* never gives code */
#define OPDF_SHORT_IMM 0x8000L   /* has the form with a byte immediate */
/* RHIST_ACTION (EMIT_REGISTER_HISTORY). */
#define RHA_PUSH 1
#define RHA_POP 2
#define RHA_MOVE 3
#define RHA_SPILL 4     /* store in a temporary */
#define RHA_RELOAD 5
#define RHA_EXCHANGE 6
/* VAR_FLAGS of a variable table entry (REGVARS.C, overview). */
#define VARF_IN_REGISTER 2    /* VAR_REGISTER is its register */
#define VARF_IN_MEMORY 4      /* must stay in memory */
#define VARF_REGISTER_DECL 8  /* declared register (probably) */
#define VARF_ASSIGNED 0x20
#define VARF_READ 0x40
#define VARF_VOLATILE 0x80    /* volatile (probably) */
/* Fixup kinds (ADD_FIXUP, ADD_RELOCATION, RELOC_KIND): the ADD_*_FIXUP helpers of ASMCODE.C
   and OBJ_WRITE_FIXUP (OMFWRITE.C). */
#define FIX_OFFSET 1         /* a symbol's offset */
#define FIX_SEGMENT 3        /* a symbol's segment */
#define FIX_CODE_OFFSET 5    /* an offset in the segment itself */
#define FIX_NEAR_CALL 6      /* self-relative */
#define FIX_FAR_PTR 7        /* offset and segment */
#define FIX_DATA_SEGMENT 10  /* the data group */
#define FIX_HELPER 11        /* an external named in the code: the 8087 emulator and other
                                helpers */
#define FIX_OWN_OFFSET 16    /* the word's own offset is added */
#endif
