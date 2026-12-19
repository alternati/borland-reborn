/* codeop.c: from tc101/tcc/src/codegen/CODEOP.C (overlay ovr173): the code op for an
   expression node.  Code ops come in families, one per expression operator, with one member
   per value type, so the op is OPERAND_BASE_BY_KIND[operator] plus an offset by the node's
   value kind from LEAF_OPCODE_KIND_OFFSET (leaves: operators up to EOP_ELLIPSIS and
   EOP_DEREF) or OPER_OPCODE_KIND_OFFSET (operators); OPERAND_BASE_BY_KIND is indexed by
   operator, not by kind.

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's
   src/codegen/codeop.c beside it (carry.tsv: similar): CODE_OP_FOR_NODE.  The file's other
   functions (REFINE_KIND_10_OPERAND_STUB, 1.01's public form of 2.0's static, and
   HIGHEST_SET_BIT and LOWEST_SET_BIT, which 2.0 has not) are not translated yet.

   Stage 10d writes REFINE_KIND_10_OPERAND_STUB from 1.01's source, bc20/port's
   REFINE_KIND_10_OPERAND read beside it.  HIGHEST_SET_BIT and LOWEST_SET_BIT (1.01's own
   publics, with overlay stub entries) are left out: nothing in TCC calls them (no call in
   ../tcc/src, none through their stubs over the corpus), as bc20/port leaves out what BCC
   never calls (POOL_SET_USED, RETURN_MINUS_ONE_STUB). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "fields.h"
#include "exprop.h"
#include "codeop.h"
#include "backend.h"

/* the code op number for expression node value (operator EXPR_OP, value kind EXPR_KIND).
   1.01: the same statements as 2.0's (only the registers differ) */
u16 CODE_OP_FOR_NODE(u16 value)
{
    u16 kind = EXPR_W(value, EXPR_OP), index = EXPR_W(value, EXPR_KIND);
    if ((i16)kind <= EOP_ELLIPSIS || kind == EOP_DEREF)
        return (u16)(OPERAND_BASE_BY_KIND_AT(kind) + LEAF_OPCODE_KIND_OFFSET_AT(index));
    return (u16)(OPERAND_BASE_BY_KIND_AT(kind) + OPER_OPCODE_KIND_OFFSET_AT(index));
}

/* kind is an operand's register class from the op table and value the operand op number.
   Classes other than 10 come back unchanged.  For class 10 the result is 13 when the operand
   is already in SI or DI (a register variable leaf OPC_VAR_W or an OPC_REG_W), 32 when it is
   the address (OPC_ADDR_OFF) of an auto or parameter, otherwise 14.  1.01: public, with its
   own overlay stub entry, which gives it the name (2.0: the static REFINE_KIND_10_OPERAND);
   the same tests as 2.0's, 1.01's code op numbers by name */
#define SC_AUTO 5                   /* SYMKIND.H */
#define SC_PARAM 6
u16 REFINE_KIND_10_OPERAND_STUB(u16 kind, u16 value)
{
    if (kind != 10)
        return kind;
    if (value == 0)
        return 14;
    u16 op = value << 2;
    if (COP_B(op, COP_OPCODE) == OPC_VAR_W && (VAR_B(OPND_W(op, OPND_VARIABLE), VAR_FLAGS) & VARF_IN_REGISTER)) {
        u8 reg = VAR_B(OPND_W(op, OPND_VARIABLE), VAR_REGISTER);
        return reg == REG_SI || reg == REG_DI ? 13 : 14;
    }
    if (COP_B(op, COP_OPCODE) == OPC_REG_W) {
        u8 reg = B(MK_FP(CODE_OPERAND_POOL_SEG, op + OPND_REGISTER));
        if (reg == REG_SI || reg == REG_DI)
            return 13;
    }
    if (COP_B(op, COP_OPCODE) == OPC_ADDR_OFF
        && (VAR_B(OPND_W(op, OPND_VARIABLE), VAR_SYMBOL_KIND) == SC_AUTO || VAR_B(OPND_W(op, OPND_VARIABLE), VAR_SYMBOL_KIND) == SC_PARAM))
        return 32;
    return 14;
}
