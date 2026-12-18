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
