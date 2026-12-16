/* target: ovr148_C220UNIT */
/* Role: per-function back-end driver (GENERATE_FUNCTION_CODE). Entry points:
   GENERATE_FUNCTION_CODE, BACKEND_NOOP_HOOK, LOWER_SWITCHES. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Original CO05B (ovr_1d69_a3c6) as one source. */
/* opts: -mm -O -Z -p -Y -y -a */
/* Overview: the per-function back-end driver. The statement layer builds a function as a
   list of flow blocks (FLOWBLK.C, STMTBLK.C) holding code ops (CODENODE.C); when the
   function ends, FINISH_FUNCTION_BLOCKS calls GENERATE_FUNCTION_CODE (if there were no
   errors), which runs the back-end passes in order: jump optimisation (with
   OPTIMIZE_ENABLED), start of the code stream, switch lowering (LOWER_SWITCHES here),
   zero-constant simplification, loop-weighted use counts, register variables
   (OPTION_REGISTER_VARS; ASSIGN_REGISTER_VARIABLES runs once with all registers reserved
   to choose candidates and once after allocation), segment mapping, register allocation,
   stack balancing, cross-jumping and redundant-load removal (with OPTIMIZE_ENABLED), frame
   layout, then prologue, body, epilogue and switch tables, and finally jump shortening and
   output, and the variable table is released. The '_STUB' names are the overlay entry
   stubs of the passes. 'value' is the function's closing source position, the file and
   line words FINISH_FUNCTION_BLOCKS passes in, handed on to EMIT_EPILOGUE. */
#include <dos.h>
#include "DATA.H"
#include "CODEGEN.H"
#include "BACKEND.H"

void far pascal BACKEND_NOOP_HOOK(void);
void far pascal LOWER_SWITCHES(void);
extern void far pascal RESOLVE_JUMP_TARGETS_STUB(void);
extern void far pascal CROSS_JUMP_PASS_STUB(void);
extern void far pascal ASSIGN_LOCAL_OFFSETS(unsigned int,int,unsigned int);
extern void far pascal EMIT_EPILOGUE(void far *);

/* ---- STAOV06B (listing ovr_1d69_a3c6:3C60) ---- */
/* GENERATE_FUNCTION_CODE: generates and outputs the machine code of the current function
   from its flow-block list (CODE_BLOCK_LIST_HEAD); see the overview for the pass order. */
void far pascal GENERATE_FUNCTION_CODE(void far *value)
{
    unsigned int saved;
    BACKEND_NOOP_HOOK();
    if(OPTIMIZE_ENABLED) {
        RESOLVE_JUMP_TARGETS_STUB();
        OPTIMIZE_JUMPS();
    }
    BEGIN_CODE_STREAM();
    LOWER_SWITCHES();
    if(OPTIMIZE_ENABLED) SIMPLIFY_ZERO_CONST_INSNS();
    TALLY_WEIGHTED_USES();
    if(OPTION_REGISTER_VARS) {
        saved=RESERVE_ALL_REGISTERS();
        ASSIGN_REGISTER_VARIABLES();
        RESTORE_RESERVED_REGISTERS(saved);
    }
    MAP_SEGMENTS_MARK_OPERANDS();
    ALLOCATE_REGISTERS(1);
    if(OPTION_REGISTER_VARS) ASSIGN_REGISTER_VARIABLES();
    RESOLVE_STACK_BALANCE();
    if(OPTIMIZE_ENABLED) {
        CROSS_JUMP_PASS_STUB();
        ELIMINATE_REDUNDANT_LOADS();
    }
    /* Frame layout. ASSIGN_LOCAL_OFFSETS runs twice over the scope tree: first for
       variables of up to 10 bytes, nearest to BP, then for the larger ones below them.
       Then the parameter block size is computed.
       1.01: no Windows modes, so locals always start at 0 (xor ax,ax; push ax; push ax)
       and FRAME_LOCALS_SIZE is not adjusted; 2.0 keeps a word below BP for the Windows
       prologue (offset -2 by OPTION_WINDOWS_MODE and CODEGEN_FUNCTION_FLAGS). */
    if(FUNCTION_OUTER_SCOPE_BLOCK) {
        ASSIGN_LOCAL_OFFSETS(FUNCTION_OUTER_SCOPE_BLOCK,0,0);
        ASSIGN_LOCAL_OFFSETS(FUNCTION_OUTER_SCOPE_BLOCK,-FRAME_LOCALS_SIZE,1);
        COMPUTE_PARAMS_SIZE();
    }
    EMIT_PROLOGUE();
    EMIT_FUNCTION_BODY();
    EMIT_EPILOGUE(value);
    EMIT_SWITCH_TABLES();
    SHRINK_JUMPS_AND_EMIT();
    RELEASE_VARIABLE_TABLE();
    CLEAR_VARIABLE_TABLE();
}

/* ---- BACKEND_NOOP_HOOK (listing ovr_1d69_a3c6:3D80) ---- */
/* BACKEND_NOOP_HOOK: empty; called first by GENERATE_FUNCTION_CODE. */
void far pascal BACKEND_NOOP_HOOK(void)
{
}

extern unsigned int FLOW_BLOCK_POOL_SEG;

/* ---- STAOV06D (listing ovr_1d69_a3c6:3D85) ---- */
/* LOWER_SWITCHES: clears SWITCH_TABLE_LIST and runs LOWER_SWITCH (SWITCH.C) on every
   switch block (kind 4) of the function. The next block is read first (word 6 is
   CNODE_NEXT) because lowering splices new blocks in after the switch block. */
void far pascal LOWER_SWITCHES(void)
{
    register unsigned int node;
    register unsigned int next;

    SWITCH_TABLE_LIST = 0;
    node = CODE_BLOCK_LIST_HEAD;
    while (node != 0) {
        next = ((unsigned int far *)MK_FP(FLOW_BLOCK_POOL_SEG, node))[6];
        if (*(unsigned int far *)MK_FP(FLOW_BLOCK_POOL_SEG, node) == CNK_SWITCH)
            LOWER_SWITCH(node);
        node = next;
    }
}
