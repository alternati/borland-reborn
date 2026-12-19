/* emitfpu.c: from tc101/tcc/src/codegen/EMITFPU.C (part of overlay ovr159, the instruction
   emitter): the instructions of a floating op whose value stays on the 8087 stack because it
   is used again.

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's
   src/codegen/emitsmall.c beside it (carry.tsv: similar): EMIT_EVAL_STACK_INSN, a near static
   in 1.01 that EMIT_BLOCK_INSTRUCTIONS calls through the name EMIT_EVAL_STACK_INSN_ENTRY (the
   same address).

   1.01: the store is OPC_FSTP_LDBL, 6Ch, and its one-instruction form OPC_FST_FLT, 68h (as
   2.0's numbers); the copy of the stack top is OPC_FLD_ST, 8Bh (2.0: 8Ch); the op table's
   flag long at OPINFO_RECSIZE (20) steps. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "fields.h"
#include "codeop.h"
#include "backend.h"

#define OP_FLAGS(op) D(fp_add(CODE_OP_INFO_TABLE_P, (op) * OPINFO_RECSIZE))

/* the instruction(s) for floating op node (its CODE_OP_POOL_SEG offset).  Nothing for an op
   with COPF_DONE.  A store to a variable held in a register is one instruction; otherwise a
   copy of the stack top and the store.  Other ops: one instruction op-2 with fast floating
   point, else op and op-5 */
void EMIT_EVAL_STACK_INSN(u16 node)
{
    if (COP_B(node, COP_FLAGS) & COPF_DONE)
        return;
    if (COP_B(node, COP_OPCODE) == OPC_FSTP_LDBL) {
        u16 child = OPND_W(node, OPND_LEFT) * 4;
        if ((OP_FLAGS(COP_B(child, COP_OPCODE)) & OPDF_LEAF)
            && (VAR_B(OPND_W(child, OPND_VARIABLE), VAR_FLAGS) & VARF_IN_REGISTER)) {
            EMIT_INSN_NODE(OPC_FST_FLT, OPND_W(node, OPND_LEFT));
            return;
        }
        EMIT_INSN_REG(OPC_FLD_ST, 0);
        EMIT_INSN_NODE(COP_B(node, COP_OPCODE), OPND_W(node, OPND_LEFT));
    } else if (OPTION_FAST_FLOAT != 0)
        EMIT_INSN_NODE(COP_B(node, COP_OPCODE) - 2, OPND_W(node, OPND_LEFT));
    else {
        EMIT_INSN_NODE(COP_B(node, COP_OPCODE), OPND_W(node, OPND_LEFT));
        EMIT_INSN_NODE(COP_B(node, COP_OPCODE) - 5, OPND_W(node, OPND_LEFT));
    }
}
