/* codenode.c: from tc101/tcc/src/codegen/CODENODE.C (overlay ovr144): allocators for code
   ops, the back end's intermediate code.  Each op takes one 4-byte record in
   CODE_OP_POOL_SEG (opcode, COP_FLAGS, COP_REGISTER, COP_REG_CLASS) and one at the same
   offset in CODE_OPERAND_POOL_SEG (two operand words), and is named by its number: record
   offset = number*4.  Numbers come from CODE_OP_NEXT_INDEX, reset to 1 for each function.

   Carried from bc20/port/src/codegen/codenode.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): NEW_PLAIN_CODE_NODE (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"

#define OP_WORD(r, o) W(MK_FP(CODE_OP_POOL_SEG, (r) + (o)))

/* a new op record and its operand record; the op number's record offset */
static u16 new_op(u8 kind, u8 flags)
{
    u16 record = POOL_ALLOC(CODE_OP_POOL_SEG_P, 4);
    POOL_ALLOC(CODE_OPERAND_POOL_SEG_P, 4);
    COP_B(record, COP_OPCODE) = kind;
    COP_B(record, COP_FLAGS) = flags;
    return record;
}

static u16 next_index(void)
{
    return CODE_OP_NEXT_INDEX++;
}

/* appends op kind with the raw operand words value1 (left) and value2 (right) */
u16 NEW_PLAIN_CODE_NODE(u8 kind, u16 value1, u16 value2)
{
    u16 record = new_op(kind, 0);
    OP_WORD(record, COP_REGISTER) = 0;
    OPND_W(record, OPND_LEFT) = value1;
    OPND_W(record, OPND_RIGHT) = value2;
    return next_index();
}
