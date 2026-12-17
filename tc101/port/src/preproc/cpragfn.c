/* cpragfn.c: from tc101/tcc/src/preproc/CPRAGFN.C (overlay ovr126): the C front end's #if
   evaluator and #pragma startup/exit lookup, reached through function pointers.

   Carried from bc20/port/src/preproc/cpragfn.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): PARSE_PP_IF_EXPRESSION (the source the same); the file's other
   functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"

/* the #if expression, parsed by the C front end's constant-expression parser (5 is
   probably the expected type, TK_INT).  The original is declared void and leaves
   PARSE_CONSTANT_EXPR's result in AX for its caller through EVAL_EXPRESSION; the port
   returns it (genadapters.py, RETURN_OVERRIDES). */
i16 PARSE_PP_IF_EXPRESSION(void)
{
    return (i16)PARSE_CONSTANT_EXPR(5);
}
