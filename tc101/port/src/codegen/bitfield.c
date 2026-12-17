/* bitfield.c: from tc101/tcc/src/codegen/BITFIELD.C (overlay ovr174): code for bit-field
   accesses, called from GENERATE_EXPRESSION for a bit-field node (EXPR_OP 33h: EXPR_LEFT the
   containing storage unit, EXPR_BIT_SHIFT the bit offset, EXPR_BIT_WIDTH the width).  A field
   that fits in the low byte (shift+width <= 8) is accessed as a char, otherwise as an int.
   Loading extracts the field with shifts (signed: left to the top, then arithmetic right) or
   shift and mask (unsigned kinds, EXPR_FLAGS 20h).  Storing clears the field with AND and sets
   it with OR; increments read, add, mask and merge.  Results are an op pair packed in a long
   (low word the value's op; high word 0).  Code ops: 45h SHL, 47h SHR, 49h SAR, 4Ah/4Bh AND
   byte/word, 4Ch/4Dh OR byte/word, 1Fh ADD, 28h SUB, 98h a copy into a register, constants 9
   (byte, also shift counts) and 10 (word).  COP_FLAGS 2 on an AND/OR means it works on its
   left operand in place.

   Carried from bc20/port/src/codegen/bitfield.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): GENERATE_BITFIELD_OP_ASSIGN (the source the same); the file's other
   functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "exprop.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"

/* compound assignment to a bit-field: rewritten into field = field op value and generated
   normally; second is the keep-result flag */
u32 GENERATE_BITFIELD_OP_ASSIGN(u16 first, u16 second)
{
    u16 node = (u16)CALL_FAR(EXPAND_COMPOUND_ASSIGN_HOOK, A16(first));
    return UNSET_PASS(GENERATE_EXPRESSION(node, second));
}
