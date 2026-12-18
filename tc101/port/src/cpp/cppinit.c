/* cppinit.c: from tc101/tcc/src/cpp/CPPINIT.C (overlay ovr082): initializers of C++
   declarations.  Anything needing code at run time (constructor calls, non-constant values)
   is reserved as zero bytes and its initialisation expression is queued by QUEUE_INIT_EXPR:
   on FILE_INIT_EXPR_QUEUE at file scope, or on LOCAL_INIT_EXPR_LIST inside a function.

   Carried from bc20/port/src/cpp/cppinit.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): QUEUE_INIT_EXPR (1.01's source naming fields and constants that 2.0's
   wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   PAD_TO_POSITION (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

#define FUNCTION_ROOT W(BCC_TREE_SPECIAL_P)            /* the function being compiled */

/* packs initialisation expression (consumed) into a PACKED_EXPR_POOL_SEG record and links
   it (word 10 of the record) in front of FILE_INIT_EXPR_QUEUE outside functions or
   LOCAL_INIT_EXPR_LIST inside one */
void QUEUE_INIT_EXPR(u16 expression)
{
    expression = MAKE_LIST_NODE(expression, 0);
    u16 record = PACK_EXPR_TREE(expression);
    FREE_EXPR_TREE(expression);
    if (!FUNCTION_ROOT) {
        W(MK_FP(PACKED_EXPR_POOL_SEG, record + 10)) = FILE_INIT_EXPR_QUEUE;
        FILE_INIT_EXPR_QUEUE = record;
    } else {
        W(MK_FP(PACKED_EXPR_POOL_SEG, record + 10)) = LOCAL_INIT_EXPR_LIST;
        LOCAL_INIT_EXPR_LIST = record;
    }
}


/* zero bytes until the data position *cursor reaches end */
void PAD_TO_POSITION(i32 end, farptr cursor)
{
    if (SD(cursor) < end) {
        EMIT_ZERO_BYTES((u16)(end - SD(cursor)));
        SD(cursor) = end;
    }
}
