/* CODEOP.H: code ops (COP_OPCODE of a code op record) and instruction numbers (the first
   argument of the EMIT_INSN_ functions): one numbering, the index into TCC.EXE's
   OPCODE_DESCRIPTOR_TABLE. Written by tools/codes101.py --write from that table; do not
   edit it by hand.
   A name is the entry's mnemonic; when several entries share one, a suffix from the entry's
   size bytes follows: _B byte, _W word, _DW dword, _FLT, _DBL, _LDBL the 8087 types (result
   then operands when they differ: OPC_MOV_W_B is the MOV that widens a byte with a zero).
   Where the sizes do not tell entries apart, and where the entry has no mnemonic (an op
   that is no instruction), the comment says what shows the meaning: another byte of the
   entry, or the function that uses the op. OPC_TO_ and OPC_FROM_ ops tie values to fixed
   registers, named from the entry's register classes.
   No name, because nothing shows what they do: 0x04, 0x6D, 0x7C, 0xB0. Jump kinds
   (CNODE_JUMP_KIND) are another numbering (BACKEND.H). */
#ifndef CODEOP_H
#define CODEOP_H
#define OPC_NOP 0x00            /* nop */
#define OPC_LINE 0x01           /* source line mark (EMIT_BLOCK_INSTRUCTIONS gives it to
                                   LINE_NUMBER_HOOK) */
#define OPC_ARM_VALUE 0x02      /* an arm's value of a ?:, carried to the join
                                   (REGALLOC.C) */
#define OPC_JOINED_VALUE 0x03   /* the value after the join of a ?: (REGALLOC.C) */
#define OPC_CALL_REGS 0x05      /* mask of the registers a call uses, before an indirect
                                   call; no code (EMIT_CALL_INSTRUCTION; the meaning of the
                                   mask is inferred) */
#define OPC_LOST_REGS 0x06      /* mask of the registers a call or helper destroys; no code
                                   (GENERATE_CALL; inferred) */
#define OPC_REG_B 0x07          /* the byte in register OPND_LEFT
                                   (EMIT_BLOCK_INSTRUCTIONS) */
#define OPC_REG_W 0x08          /* the word in register OPND_LEFT
                                   (EMIT_BLOCK_INSTRUCTIONS) */
#define OPC_CONST_B 0x09        /* constant (size byte) */
#define OPC_CONST_W 0x0A        /* constant (size byte) */
#define OPC_CONST_DW 0x0B       /* constant (size byte) */
#define OPC_ADDR_SEG 0x0C       /* segment of a variable's address (OPERAND_FROM_NODE) */
#define OPC_ADDR_OFF 0x0D       /* offset of a variable's address (OPERAND_FROM_NODE) */
#define OPC_PARAMS_ADDR 0x0E    /* address of the parameter area (OPERAND_FROM_NODE) */
#define OPC_VAR_B 0x0F          /* a variable (OPERAND_FROM_NODE; size byte) */
#define OPC_VAR_W 0x10          /* a variable (OPERAND_FROM_NODE; size byte) */
#define OPC_VAR_HIGH_W 0x11     /* a variable, the high or segment word of a pair
                                   (GENERATE_OPERATOR) */
#define OPC_VAR_FLT 0x12        /* a variable (OPERAND_FROM_NODE; size byte) */
#define OPC_VAR_DBL 0x13        /* a variable (OPERAND_FROM_NODE; size byte) */
#define OPC_VAR_LDBL 0x14       /* a variable (OPERAND_FROM_NODE; size byte) */
#define OPC_IND_B 0x15          /* what a pointer points to (OPERAND_FROM_NODE; size
                                   byte) */
#define OPC_IND_W 0x16          /* what a pointer points to (OPERAND_FROM_NODE; size
                                   byte) */
#define OPC_IND_HIGH_W 0x17     /* the same, the high or segment word of a pair (by place,
                                   as 0x11) */
#define OPC_IND_FLT 0x18        /* what a pointer points to (OPERAND_FROM_NODE; size
                                   byte) */
#define OPC_IND_DBL 0x19        /* what a pointer points to (OPERAND_FROM_NODE; size
                                   byte) */
#define OPC_IND_LDBL 0x1A       /* what a pointer points to (OPERAND_FROM_NODE; size
                                   byte) */
#define OPC_IND_W_NEXT 0x1B     /* the word 2 bytes after the address (OPERAND_FROM_NODE
                                   adds 2) */
#define OPC_ADD_LOW_B 0x1C      /* add: the low part of a long sum, kept for the carry
                                   (EMIT_INSN_OPTIMIZED makes INC of 0x1E and 0x1F only) */
#define OPC_ADD_LOW_W 0x1D      /* add: as 0x1C (GENERATE_OPERATOR pairs it with ADC,
                                   0x24) */
#define OPC_ADD_B 0x1E          /* add, byte */
#define OPC_ADD_W 0x1F          /* add, word */
#define OPC_FADD_FLT 0x20       /* FADD, float */
#define OPC_FADD_DBL 0x21       /* FADD, double */
#define OPC_FADD_LDBL 0x22      /* FADD, long double */
#define OPC_ADC_B 0x23          /* adc, byte */
#define OPC_ADC_W 0x24          /* adc, word */
#define OPC_SUB_LOW_B 0x25      /* sub: as 0x1C (DEC is made of 0x27 and 0x28 only) */
#define OPC_SUB_LOW_W 0x26      /* sub: as 0x1C (GENERATE_OPERATOR pairs it with SBB,
                                   0x30) */
#define OPC_SUB_B 0x27          /* sub, byte */
#define OPC_SUB_W 0x28          /* sub, word */
#define OPC_FSUB_FLT 0x29       /* FSUB, float */
#define OPC_FSUB_DBL 0x2A       /* FSUB, double */
#define OPC_FSUB_LDBL 0x2B      /* FSUB, long double */
#define OPC_FSUBR_FLT 0x2C      /* FSUBR, float */
#define OPC_FSUBR_DBL 0x2D      /* FSUBR, double */
#define OPC_FSUBR_LDBL 0x2E     /* FSUBR, long double */
#define OPC_SBB_B 0x2F          /* sbb, byte */
#define OPC_SBB_W 0x30          /* sbb, word */
#define OPC_IMUL_B 0x31         /* imul, byte */
#define OPC_IMUL_W 0x32         /* imul, word */
#define OPC_FMUL_FLT 0x33       /* FMUL, float */
#define OPC_FMUL_DBL 0x34       /* FMUL, double */
#define OPC_FMUL_LDBL 0x35      /* FMUL, long double */
#define OPC_IDIV_B 0x36         /* idiv, byte */
#define OPC_IDIV_W 0x37         /* idiv, word */
#define OPC_FDIV_FLT 0x38       /* FDIV, float */
#define OPC_FDIV_DBL 0x39       /* FDIV, double */
#define OPC_FDIV_LDBL 0x3A      /* FDIV, long double */
#define OPC_FDIVR_FLT 0x3B      /* FDIVR, float */
#define OPC_FDIVR_DBL 0x3C      /* FDIVR, double */
#define OPC_FDIVR_LDBL 0x3D     /* FDIVR, long double */
#define OPC_DIV_B 0x3E          /* div, byte */
#define OPC_DIV_W 0x3F          /* div, word */
#define OPC_DIV_REM_B 0x40      /* div: the remainder (by place, as 0x41) */
#define OPC_DIV_REM_W 0x41      /* div: the remainder, its result class is DX (0x3F's is
                                   AX) */
#define OPC_IDIV_REM_B 0x42     /* idiv: the remainder (by place, as 0x43) */
#define OPC_IDIV_REM_W 0x43     /* idiv: the remainder, its result class is DX (0x37's is
                                   AX) */
#define OPC_SHL_B 0x44          /* shl, byte */
#define OPC_SHL_W 0x45          /* shl, word */
#define OPC_SHR_B 0x46          /* shr, byte */
#define OPC_SHR_W 0x47          /* shr, word */
#define OPC_SAR_B 0x48          /* sar, byte */
#define OPC_SAR_W 0x49          /* sar, word */
#define OPC_AND_B 0x4A          /* and, byte */
#define OPC_AND_W 0x4B          /* and, word */
#define OPC_OR_B 0x4C           /* or, byte */
#define OPC_OR_W 0x4D           /* or, word */
#define OPC_XOR_B 0x4E          /* xor, byte */
#define OPC_XOR_W 0x4F          /* xor, word */
#define OPC_NEG_B 0x50          /* neg, byte */
#define OPC_NEG_W 0x51          /* neg, word */
#define OPC_FCHS 0x52           /* FCHS */
#define OPC_NOT_B 0x53          /* not, byte */
#define OPC_NOT_W 0x54          /* not, word */
#define OPC_RCR 0x55            /* rcr */
#define OPC_RCL 0x56            /* rcl */
#define OPC_FWAIT 0x57          /* FWAIT */
#define OPC_INC_B 0x58          /* inc, byte */
#define OPC_INC_W 0x59          /* inc, word */
#define OPC_DEC_B 0x5A          /* dec, byte */
#define OPC_DEC_W 0x5B          /* dec, word */
#define OPC_FILD_W 0x5C         /* FILD of a word integer (opcode DF /0) */
#define OPC_FILD_DW 0x5D        /* FILD of a dword integer (opcode DB /0) */
#define OPC_FILD_QW 0x5E        /* FILD of a qword integer (opcode DF /5) */
#define OPC_FISTP_W 0x5F        /* FISTP to a word integer (result size, opcode DF) */
#define OPC_FISTP_DW 0x60       /* FISTP to a dword integer (result size, opcode DB) */
#define OPC_FISTP_QW 0x61       /* FISTP to a qword integer (opcode DF) */
#define OPC_FIST_W 0x62         /* FIST to a word integer (result size, opcode DF) */
#define OPC_FIST_DW 0x63        /* FIST to a dword integer (result size, opcode DB) */
#define OPC_FIST_QW 0x64        /* FIST to a qword integer (by place, after 0x63) */
#define OPC_FLD_FLT 0x65        /* FLD, float */
#define OPC_FLD_DBL 0x66        /* FLD, double */
#define OPC_FLD_LDBL 0x67       /* FLD, long double */
#define OPC_FST_FLT 0x68        /* FST, float */
#define OPC_FST_DBL 0x69        /* FST, double */
#define OPC_FSTP_FLT 0x6A       /* FSTP, float */
#define OPC_FSTP_DBL 0x6B       /* FSTP, double */
#define OPC_FSTP_LDBL 0x6C      /* FSTP, long double */
#define OPC_OUT_B 0x6E          /* out: operand class AL */
#define OPC_OUT_W 0x6F          /* out: operand class AX */
#define OPC_IN_B 0x70           /* in: result class AL */
#define OPC_IN_W 0x71           /* in: result class AX */
#define OPC_INT 0x72            /* int */
#define OPC_PUSHF 0x73          /* pushf */
#define OPC_CALL_IND_NEAR 0x74  /* call near through a pointer (EMIT_CALL_INSTRUCTION) */
#define OPC_CALL_IND_FAR 0x75   /* call far through a pointer (EMIT_CALL_INSTRUCTION) */
#define OPC_CALL_NEAR 0x76      /* call near, direct (EMIT_CALL_INSTRUCTION) */
#define OPC_CALL_FAR 0x77       /* call far, direct (EMIT_CALL_INSTRUCTION) */
#define OPC_DW 0x78             /* dw: a constant word of __emit__ (INTRINS.C) */
#define OPC_DB 0x79             /* db */
#define OPC_DW_SEG 0x7A         /* dw: the segment of a variable's address
                                   (OPERAND_FROM_NODE) */
#define OPC_DW_OFF 0x7B         /* dw: the offset of a variable's address
                                   (OPERAND_FROM_NODE) */
#define OPC_LEAVE 0x7D          /* leave */
#define OPC_POP 0x7E            /* pop */
#define OPC_CMP_B 0x7F          /* cmp, byte */
#define OPC_CMP_W 0x80          /* cmp, word */
#define OPC_FCOMP_FLT 0x81      /* FCOMP, float */
#define OPC_FCOMP_DBL 0x82      /* FCOMP, double */
#define OPC_FCOMP_LDBL 0x83     /* FCOMP, long double */
#define OPC_TEST_B 0x84         /* test, byte */
#define OPC_TEST_W 0x85         /* test, word */
#define OPC_FTST_FLT 0x86       /* FTST, float */
#define OPC_FTST_DBL 0x87       /* FTST, double */
#define OPC_FTST_LDBL 0x88      /* FTST, long double */
#define OPC_FLDZ 0x89           /* FLDZ */
#define OPC_FLD1 0x8A           /* FLD1 */
#define OPC_FLD_ST 0x8B         /* FLD of 8087 stack register OPND_LEFT (opcode D9 C0) */
#define OPC_FFREE 0x8C          /* FFREE */
#define OPC_FDECSTP 0x8D        /* opcode D9 F6 (the table's text is FDECSP) */
#define OPC_FSTSW 0x8E          /* FSTSW */
#define OPC_FSTP_ST0 0x8F       /* FSTP st(0), in the text: the top of the 8087 stack is
                                   dropped */
#define OPC_FXCH 0x90           /* FXCH st(1) */
#define OPC_ENTER 0x91          /* enter */
#define OPC_PUSH_B 0x92         /* push, byte */
#define OPC_PUSH_W 0x93         /* push, word */
#define OPC_LEA 0x94            /* lea */
#define OPC_LES 0x95            /* les */
#define OPC_COPY_B 0x96         /* mov: a copy in a register (no table flag 4, writes its
                                   left operand) */
#define OPC_COPY_W 0x97         /* mov: a copy in a register (no table flag 4, writes its
                                   left operand) */
#define OPC_COPY_ANY_W 0x98     /* mov: as 0x97, its classes hold every word register,
                                   segments too */
#define OPC_XCHG 0x99           /* xchg */
#define OPC_MOV_B 0x9A          /* mov, byte */
#define OPC_MOV_W 0x9B          /* mov, word */
#define OPC_MOV_DW 0x9C         /* mov, dword */
#define OPC_MOV_FLT 0x9D        /* mov, float */
#define OPC_MOV_DBL 0x9E        /* mov, double */
#define OPC_MOV_LDBL 0x9F       /* mov, long double */
#define OPC_RETF 0xA0           /* ret: opcode CB */
#define OPC_RET 0xA1            /* ret: opcode C3 */
#define OPC_IRET 0xA2           /* iret */
#define OPC_DW_ADDR 0xA3        /* dw: a word with a symbol's address (its case calls
                                   EMIT_WORD_RELOC) */
#define OPC_DD 0xA4             /* dd */
#define OPC_CLI 0xA5            /* cli */
#define OPC_STI 0xA6            /* sti */
#define OPC_LAHF 0xA7           /* lahf */
#define OPC_SAHF 0xA8           /* sahf */
#define OPC_MOV_W_B 0xA9        /* mov, word from byte */
#define OPC_CBW 0xAA            /* cbw */
#define OPC_CWD 0xAB            /* cwd */
#define OPC_ADD_SP 0xAC         /* SP adjustment after a call (EMIT_BLOCK_INSTRUCTIONS) */
#define OPC_CALLEE_POPPED 0xAD  /* bytes the called function removes from the stack; no code
                                   (GENERATE_CALL) */
#define OPC_SWITCH_JUMP 0xAE    /* jump through the switch table
                                   (LOWER_SWITCH_TABLE_SCAN) */
#define OPC_SWITCH_TABLE 0xAF   /* a switch table's address into BX
                                   (LOWER_SWITCH_TABLE_SCAN) */
#define OPC_ARG_SLOT 0xB1       /* stack slot of a floating argument
                                   (PUSH_FLOAT_ARGUMENT) */
#define OPC_FPU_RESULT 0xB2     /* a call's result on the 8087 stack (GENERATE_CALL) */
#define OPC_FPU_ARG 0xB3        /* a value left on the 8087 stack for the helper called
                                   next; no code (CGEXPR.C, CGOPER.C; inferred) */
#define OPC_TO_AX_DX 0xB4       /* puts its operands in AX and DX; no code of its own */
#define OPC_TO_BX_CX 0xB5       /* puts its operands in BX and CX; no code of its own */
#define OPC_TO_AX 0xB6          /* puts its operand in AX; no code of its own */
#define OPC_TO_DX 0xB7          /* puts its operand in DX; no code of its own */
#define OPC_TO_CX 0xB8          /* puts its operand in CX; no code of its own */
#define OPC_TO_AL 0xB9          /* puts its operand in AL; no code of its own */
#define OPC_TO_DL 0xBA          /* puts its operand in DL; no code of its own */
#define OPC_TO_BL 0xBB          /* puts its operand in BL; no code of its own */
#define OPC_TO_CL 0xBC          /* puts its operand in CL; no code of its own */
#define OPC_TO_BX_ES 0xBD       /* puts its operands in BX and ES; no code of its own */
#define OPC_TO_SI_ES 0xBE       /* puts its operands in SI and ES; no code of its own */
#define OPC_TO_DI_ES 0xBF       /* puts its operands in DI and ES; no code of its own */
#define OPC_TO_DI 0xC0          /* puts its operand in DI; no code of its own */
#define OPC_FROM_AX 0xC1        /* the value an earlier op left in AX; no code of its own */
#define OPC_FROM_DX 0xC2        /* the value an earlier op left in DX; no code of its own */
#define OPC_FROM_CX 0xC3        /* the value an earlier op left in CX; no code of its own */
#define OPC_FROM_BX 0xC4        /* the value an earlier op left in BX; no code of its own */
#define OPC_FROM_DI 0xC5        /* the value an earlier op left in DI; no code of its own */
#define OPC_FROM_ES 0xC6        /* the value an earlier op left in ES; no code of its own */
#define OPC_REP 0xC7            /* rep */
#define OPC_REPZ 0xC8           /* repz */
#define OPC_REPNZ 0xC9          /* repnz */
#define OPC_SCASB 0xCA          /* scasb */
#define OPC_MOVSB 0xCB          /* movsb */
#define OPC_MOVSW 0xCC          /* movsw */
#define OPC_CMPSB 0xCD          /* cmpsb */
#define OPC_STOSB 0xCE          /* stosb */
#define OPC_STOSW 0xCF          /* stosw */
#define OPC_STD 0xD0            /* std */
#define OPC_CLD 0xD1            /* cld */
#define OPC_ROL 0xD2            /* rol */
#define OPC_ROR 0xD3            /* ror */
#define OPC_FABS 0xD4           /* FABS */
#endif
