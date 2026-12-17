/* exprpack.c: from tc101/tcc/src/expr/EXPRPACK.C (overlay ovr097): expression trees packed
   into PACKED_EXPR_POOL_SEG and unpacked again (for inline function bodies and default
   arguments kept past the statement that made them).  A packed record has a 10-byte header
   (kind byte, flags byte, type, the 6-byte source position) and then, by kind, the constant's
   long, the operand words, or the packed operands.  The pool's descriptor words are segment,
   capacity, used, and a word cleared on reset.

   Carried from bc20/port/src/expr/exprpack.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): EXPR_BANK_MARK, EXPR_BANK_RESET (the source the same); the file's
   other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "exprop.h"
#include "protos.h"
#define BANK_USED W(fp_add(PACKED_EXPR_POOL_SEG_P, 4))
#define BANK_WORD6 W(fp_add(PACKED_EXPR_POOL_SEG_P, 6))

/* the packed pool's fill position, for EXPR_BANK_RESET */
u16 EXPR_BANK_MARK(void) { return BANK_USED; }

/* free every packed record allocated after position */
void EXPR_BANK_RESET(u16 position)
{
    BANK_WORD6 = 0;
    BANK_USED = position;
}
