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
#include "fields.h"
#include "codeop.h"
#include "backend.h"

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


/* Stage 10c part 8, written from 1.01's source (bc20/port's C beside it). */

/* 1.01: the code-op information entries are OPINFO_RECSIZE, 20 bytes (2.0: 19); the flag
   long at OPINFO_FLAGS of the entry, which CODE_OP_INFO_TABLE names for entry 0 */
#define OP_FLAGS(op) D(fp_add(CODE_OP_INFO_TABLE_P, (op) * OPINFO_RECSIZE))

/* appends op kind with COP_FLAGS flags and operands left and right (op numbers, 0 for
   none); returns the new op number.  Side effects on the operand ops: COPF_WRITTEN on left
   when the op writes its left operand, COPF_IN_OPERAND on left when flags has
   COPF_IN_PLACE, and COPF_USED on both operands unless the op's operand words are not ops
   or it is a line mark (OPC_LINE) */
u16 NEW_CODE_NODE(u16 kind, u8 flags, u16 left, u16 right)
{
    u16 record = new_op((u8)kind, flags);
    if (OP_FLAGS(kind) & OPDF_WRITES_LEFT)
        COP_B(left * 4, COP_FLAGS) |= COPF_WRITTEN;
    if (flags & COPF_IN_PLACE)
        COP_B(left * 4, COP_FLAGS) |= COPF_IN_OPERAND;
    if ((OP_FLAGS(kind) & OPDF_NO_OPERANDS) == 0 && COP_B(record, COP_OPCODE) != OPC_LINE) {
        if (left)
            COP_B(left * 4, COP_FLAGS) |= COPF_USED;
        if (right)
            COP_B(right * 4, COP_FLAGS) |= COPF_USED;
    }
    OP_WORD(record, COP_REGISTER) = 0;
    OPND_W(record, OPND_LEFT) = left;
    OPND_W(record, OPND_RIGHT) = right;
    return next_index();
}

/* appends leaf op kind whose left operand is the variable-table entry for symbol value1
   (value3 the last argument of FIND_OR_ADD_VARIABLE) and whose right operand is value2;
   returns the op number */
u16 NEW_VARIABLE_NODE(u8 kind, u16 value1, u16 value2, u16 value3)
{
    u16 record = new_op(kind, 0);
    OP_WORD(record, COP_REGISTER) = 0;
    u16 result = FIND_OR_ADD_VARIABLE(value1, 0, (u8)value3);
    OPND_W(record, OPND_VARIABLE) = result;
    OPND_W(record, OPND_RIGHT) = value2;
    return next_index();
}

/* appends op kind carrying a long constant, which arrives as two words, value1 the high
   word and value2 the low word, stored so the long reads back little-endian at
   OPND_CONST_VALUE */
u16 NEW_CONSTANT_NODE(u8 kind, u16 value1, u16 value2)
{
    u16 record = new_op(kind, 0);
    OP_WORD(record, COP_REGISTER) = 0;
    OPND_W(record, OPND_CONST_VALUE) = value2;
    OPND_W(record, OPND_RIGHT) = value1;
    return next_index();
}

/* walks the block chain starting at list and, for each variable leaf op in a code block
   or switch block, sets bits in the variable's VAR_FLAGS: 34h when the op takes its
   address (table flag 8), else VARF_ASSIGNED when it is written to, else VARF_READ.
   1.01: the table's flags read as an int, the entry's low word (2.0: the long) */
void MARK_VARIABLE_ACCESS(u16 list)
{
    for (; list; list = CNODE_W(list, CNODE_NEXT)) {
        if (CNODE_W(list, CNODE_KIND) != CNK_CODE && CNODE_W(list, CNODE_KIND) != CNK_SWITCH)
            continue;
        u16 cursor = CNODE_W(list, CNODE_FIRST_OP) * 4;
        for (u16 count = CNODE_W(list, CNODE_OP_COUNT); count; count--, cursor += COP_RECSIZE) {
            u16 attributes = W(fp_add(CODE_OP_INFO_TABLE_P, COP_B(cursor, COP_OPCODE) * OPINFO_RECSIZE));
            if (!(attributes & OPDF_LEAF))
                continue;
            if (attributes & 8)
                VAR_B(OPND_W(cursor, OPND_LEFT), VAR_FLAGS) |= 0x34;
            else if (COP_B(cursor, COP_FLAGS) & COPF_WRITTEN)
                VAR_B(OPND_W(cursor, OPND_LEFT), VAR_FLAGS) |= VARF_ASSIGNED;
            else
                VAR_B(OPND_W(cursor, OPND_LEFT), VAR_FLAGS) |= VARF_READ;
        }
    }
}
