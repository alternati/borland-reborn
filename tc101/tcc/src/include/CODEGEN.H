/* CODEGEN.H: the code generator's functions and data that more than their own file uses. */
#ifndef CODEGEN_H
#define CODEGEN_H

/* BLKLAYOT.C: block layout, jump shortening, assembly or object byte output */
void far pascal BEGIN_CODE_STREAM(void);
void far pascal START_NEXT_FRAGMENT(void);
void far pascal ADD_FIXUP(unsigned int first, unsigned int second);
void far pascal SHRINK_JUMPS_AND_EMIT(void);
void far pascal EMIT_ASM_STATEMENT(unsigned int text);

/* CGEXPR.C: x86 code generation: expression generator */
void far pascal EMIT_RETURN_VALUE(unsigned int node);
void far pascal EMIT_TEST_ZERO(unsigned int node);
void far pascal EMIT_COMPARE(unsigned int node,unsigned int value);
void far pascal EMIT_STACK_CHECK(void);

/* CODENODE.C: code-node allocators */
void far pascal MARK_VARIABLE_ACCESS(unsigned int list);

/* CODEPASS.C: code-node passes and register masks */
void far pascal SIMPLIFY_ZERO_CONST_INSNS(void);
unsigned int far pascal RESERVE_ALL_REGISTERS(void);
void far pascal RESTORE_RESERVED_REGISTERS(unsigned int value);
unsigned int far pascal FREE_REGISTER_MASK(void);
void far pascal MAP_SEGMENTS_MARK_OPERANDS(void);

/* EMITFUNC.C: code generation: emits a function body block by block (instruction blocks,
   inline asm, scope debug hooks, jumps and returns) */
void far pascal EMIT_FUNCTION_BODY(void);

/* EMITINSN.C: instruction emitters (EMIT_INSN_*) */
void far pascal EMIT_INSN_NO_OPERANDS(unsigned int value);
void far pascal EMIT_INSN_STACK_REG(unsigned int value1, unsigned int value2, unsigned char value3);
void far pascal EMIT_INSN_NODE(unsigned int first, unsigned int second);
void far pascal EMIT_INSN_REG_NODE(unsigned int value,unsigned char mode,unsigned int flags);
void far pascal EMIT_INSN_NODE_REG(unsigned int value, unsigned int index, unsigned char mode);
void far pascal EMIT_INSN_NODE_NODE(unsigned int third, unsigned int second, unsigned int first);
void far pascal EMIT_INSN_NODE_IMM(unsigned int value, unsigned int index, unsigned int detail);
void far pascal EMIT_INSN_LOCAL(unsigned int value1, unsigned int value2);
unsigned int far pascal INVERT_JUMP_KIND(unsigned int index);

/* FLOWBLK.C: flow-graph blocks for the code generator */
unsigned int far pascal LABEL_REGISTER_NEED(unsigned int node);
unsigned int far pascal INVERT_COMPARE_OP(unsigned int index);
unsigned int far pascal MIRROR_COMPARE_OP(unsigned int index);

/* FRAME.C: prologue/epilogue and frame offsets */
void far pascal EMIT_PROLOGUE(void);
void far pascal CLEAR_VARIABLE_TABLE(void);
void far pascal COMPUTE_PARAMS_SIZE(void);

/* INTRINS.C: intrinsic calls, __emit__ */
void far pascal CHECK_EMIT_ARGUMENTS(unsigned int kind, unsigned int value);

/* JUMPOPT.C: jump optimisation */
void far pascal OPTIMIZE_JUMPS(void);

/* PEEPHOLE.C: peephole pass over the code-node list */
void far pascal ELIMINATE_REDUNDANT_LOADS(void);

/* REGALLOC.C: register allocator */
void far pascal ALLOCATE_REGISTERS(unsigned int unused);

/* REGVARS.C: register variable allocation */
void far pascal ASSIGN_REGISTER_VARIABLES(void);
void far pascal RELEASE_VARIABLE_TABLE(void);

/* SAVEREGS.C: code generation: 8087 support (floating-point operations, compares, stores,
   the 8087 register stack) and the saved-register pushes */
void far pascal GEN_FPU_COMPARE(unsigned int other,unsigned int value);
void far pascal RESOLVE_STACK_BALANCE(void);
void far pascal RESET_TEMP_POOL(void);
void far pascal SPILL_EVAL_STACK_TO_TEMPS(unsigned int value);
void far pascal POP_EVAL_STACK_OPERANDS(unsigned int node,unsigned int value);
void far pascal PUSH_EVAL_STACK(unsigned int value);
void far pascal EMIT_FPU_OP_ON_OPERAND(unsigned int kind,unsigned int value);
void far pascal EMIT_SAVED_REG_POPS(unsigned int mode);

/* SWITCH.C: switch lowering (compare tree, table scan, jump table) */
void far pascal LOWER_SWITCH(unsigned int node);
void far pascal EMIT_SWITCH_TABLES(void);

/* VARUSES.C: registers: tallies loop-weighted uses of each variable over the code-node
   list, probably to score register-variable candidates */
void far pascal TALLY_WEIGHTED_USES(void);

/* Defined outside the C sources: data in data/DGROUP.ASM, assembly modules, and second
   names of a function (symbols.tsv). */
extern void (far pascal *EMIT_INSTRUCTION_HOOK)(unsigned int);
extern struct Operand INSN_9C_DEFERRED_OPERAND;
void far pascal RTL_LDOUBLE_ROUND_TO_FLOAT(void far *);
void far pascal RTL_LDOUBLE_TO_DOUBLE(void far *,void far *);
void far pascal RTL_LDOUBLE_TO_FLOAT(void far *,void far *);
void far pascal RTL_LONG_TO_LDOUBLE(long,void far *);
extern void (far pascal *SCOPE_EXIT_DEBUG_HOOK)(unsigned int);
extern struct Operand SECOND_ASM_OPERAND;
extern unsigned int (far pascal *STRING_LITERAL_SYMBOL_HOOK)(void);

#endif
