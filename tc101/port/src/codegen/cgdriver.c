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
   (tools/carrylist.py): BACKEND_NOOP_HOOK (the source the same); the file's other functions
   are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"

/* empty; called first by GENERATE_FUNCTION_CODE */
void BACKEND_NOOP_HOOK(void)
{
}
