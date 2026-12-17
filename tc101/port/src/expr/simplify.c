/* simplify.c: from tc101/tcc/src/expr/SIMPLIFY.C (overlay ovr096): the tree simplifier.  So
   far only FOLD_ADD_SIGNED, the constant arithmetic SIMPLIFY_* reaches through the *_FN code
   pointers, carried unchanged from bc20/port/src/expr/simplify.c (TCC.EXE's code is
   BCC.EXE's, ../tcc/map/carry.tsv).  The sum wraps as the 8086's 32-bit add does. */
#include "port.h"
#include "protos.h"

i32 FOLD_ADD_SIGNED(i32 left, i32 right) { return (i32)((u32)left + (u32)right); }
