/* baseconv.c: from tc101/tcc/src/cpp/BASECONV.C (overlay ovr162): expression rewrites the
   C++ front end needs for references, class hierarchies and temporaries.  Base class
   conversion adds up subobject offsets; each virtual base on the path adds a read of the
   virtual base pointer to a chain, built inside out by BUILD_BASE_ADJUST_EXPR.  Pointer
   offsets are added as (char *)p + n with token-coded nodes (16h '+').

   Carried from bc20/port/src/cpp/baseconv.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BUILD_BASE_ADJUST_EXPR (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"

#define E(n, o) EXPR_W((n), (o))
#define OP_CAST 0x35

/* (char *)third + value (no addition when value is 0).  If node, a chain of virtual base
   pointer reads, is given, the result is stored in the chain's innermost empty cast and
   the chain is returned, so the new expression becomes the address the deepest read
   starts from */
u16 BUILD_BASE_ADJUST_EXPR(u16 node, i16 value, u16 third)
{
    third = MAKE_CAST_NODE(CHAR_POINTER_TYPE, third);
    if (value)
        third = MAKE_BINARY_NODE(0x16, third, MAKE_INT_CONSTANT(INT_TYPE, value));
    if (node == 0)
        return third;
    u16 original = node;
    while (E(node, EXPR_OP) != OP_CAST || E(node, EXPR_LEFT) != 0)
        node = E(node, EXPR_LEFT);
    E(node, EXPR_LEFT) = third;
    return original;
}
