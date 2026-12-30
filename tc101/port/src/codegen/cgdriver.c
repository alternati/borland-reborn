/* cgdriver.c: from tc101/tcc/src/codegen/CGDRIVER.C (overlay ovr148): the per-function
   back-end driver.  When a function ends, FINISH_FUNCTION_BLOCKS calls GENERATE_FUNCTION_CODE,
   which runs the back-end passes in order: jump optimisation, start of the code stream, switch
   lowering, zero-constant simplification, loop-weighted use counts, register variables (chosen
   once with all registers reserved and once after allocation), segment mapping, register
   allocation, stack balancing, cross-jumping and redundant-load removal, frame layout, then
   prologue, body, epilogue and switch tables, and finally jump shortening and output.  value
   is the function's closing source position (file and line words as one far pointer argument),
   handed on to EMIT_EPILOGUE.

   Carried from bc20/port/src/codegen/cgdriver.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BACKEND_NOOP_HOOK (the source the same); LOWER_SWITCHES (1.01's source
   naming fields and constants that 2.0's wrote as offsets and numbers); the file's other
   functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "explain.h"
#include "stages.h"

/* Stage 10c part 8, written from 1.01's source (bc20/port's C beside it).

   generates and outputs the machine code of the current function from its flow-block
   list.  1.01 calls the jump and cross-jump passes through their overlay stubs
   (RESOLVE_JUMP_TARGETS_STUB, CROSS_JUMP_PASS_STUB); the port calls the translated passes,
   which the recorder runs through as it runs through the stubs; no
   Windows modes, so locals always start at 0 and FRAME_LOCALS_SIZE is not adjusted (2.0
   keeps a word below BP for the Windows prologue) */
void GENERATE_FUNCTION_CODE(farptr value)
{
    EXPLAIN("function name=%s", explain_symbol(CODEGEN_FUNCTION_SYMBOL));
    BACKEND_NOOP_HOOK();
    STAGE_POINT('O');
    if (OPTIMIZE_ENABLED) {
        RESOLVE_JUMP_TARGETS();
        OPTIMIZE_JUMPS();
    }
    BEGIN_CODE_STREAM();
    LOWER_SWITCHES();
    if (OPTIMIZE_ENABLED)
        SIMPLIFY_ZERO_CONST_INSNS();
    STAGE_POINT('A');
    TALLY_WEIGHTED_USES();
    if (OPTION_REGISTER_VARS) {
        u16 saved = RESERVE_ALL_REGISTERS();
        ASSIGN_REGISTER_VARIABLES();
        RESTORE_RESERVED_REGISTERS(saved);
    }
    MAP_SEGMENTS_MARK_OPERANDS();
    ALLOCATE_REGISTERS(1);
    if (OPTION_REGISTER_VARS)
        ASSIGN_REGISTER_VARIABLES();
    STAGE_POINT('B');
    RESOLVE_STACK_BALANCE();
    if (OPTIMIZE_ENABLED) {
        CROSS_JUMP_PASS();
        ELIMINATE_REDUNDANT_LOADS();
    }
    /* ASSIGN_LOCAL_OFFSETS runs twice over the scope tree: first for variables of up to 10
       bytes, nearest to BP, then for the larger ones below them */
    if (FUNCTION_OUTER_SCOPE_BLOCK) {
        ASSIGN_LOCAL_OFFSETS(FUNCTION_OUTER_SCOPE_BLOCK, 0, 0);
        ASSIGN_LOCAL_OFFSETS(FUNCTION_OUTER_SCOPE_BLOCK, (u16)-FRAME_LOCALS_SIZE, 1);
        COMPUTE_PARAMS_SIZE();
    }
    EMIT_PROLOGUE();
    EMIT_FUNCTION_BODY();
    EMIT_EPILOGUE(FP_SEG(value), FP_OFF(value));
    EMIT_SWITCH_TABLES();
    SHRINK_JUMPS_AND_EMIT();
    STAGE_POINT('F');
    RELEASE_VARIABLE_TABLE();
    CLEAR_VARIABLE_TABLE();
}

/* empty; called first by GENERATE_FUNCTION_CODE */
void BACKEND_NOOP_HOOK(void)
{
}

/* clears SWITCH_TABLE_LIST and runs LOWER_SWITCH on every switch block (kind 4) of the
   function.  The next block is read first because lowering splices new blocks in after the
   switch block */
void LOWER_SWITCHES(void)
{
    SWITCH_TABLE_LIST = 0;
    for (u16 node = CODE_BLOCK_LIST_HEAD; node != 0;) {
        u16 next = CNODE_W(node, CNODE_NEXT);
        if (CNODE_W(node, CNODE_KIND) == 4)
            LOWER_SWITCH(node);
        node = next;
    }
}
