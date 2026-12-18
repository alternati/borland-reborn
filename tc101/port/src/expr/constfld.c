/* constfld.c: from tc101/tcc/src/expr/CONSTFLD.C (overlay ovr127): tree simplification and
   constant folding for the C front end.  FOLD_STATEMENT_EXPR first moves x += c and x++ on
   simple variables out of a statement's expression (HOIST_SIDE_EFFECTS), then folds the tree
   (FOLD_EXPRESSION).

   Carried from bc20/port/src/expr/constfld.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): FOLD_STATEMENT_EXPR (1.01's source calling FOLD_EXPRESSION where 2.0's
   names the in-overlay FOLD_EXPRESSION_BODY); the file's other functions are not translated
   yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "overflow.h"
#include "longops.h"

#define KIND(n) EXPR_W((n), EXPR_KIND)

/* simplifies the expression of an expression statement (its value unused): side effects
   moved out, then the tree folded */
u16 FOLD_STATEMENT_EXPR(u16 node)
{
    if (!node || KIND(node) == 0)
        return node;
    u16 mark = scratch_mark();
    farptr slot = scratch_alloc(2);
    W(slot) = node;
    HOIST_SIDE_EFFECTS(slot, slot, node, 3);
    node = W(slot);
    scratch_release(mark);
    return FOLD_EXPRESSION(node);
}
