/* emitbin.c: from tc101/tcc/src/codegen/EMITBIN.C (part of overlay ovr159, the instruction
   emitter): a binary op that works in place on its left operand and whose result is used
   again, emitted with the registers the allocator gave its operands, adding a move when the
   result must end up in another register.

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's
   src/codegen/emitsmall.c beside it (carry.tsv: similar): EMIT_REG_ASSIGNED_BINARY, a near
   static in 1.01 that EMIT_BLOCK_INSTRUCTIONS calls through the name
   EMIT_REG_ASSIGNED_BINARY_ENTRY (the same address).

   1.01: the descriptor is a 20-byte struct Descriptor (2.0: 19), its size byte at 8 (2.0:
   7), and MOV byte and word are OPC_MOV_B and OPC_MOV_W, 9Ah and 9Bh (2.0: 9Bh, 9Ch), so the
   move is size + 99h; the op table's flag long at OPINFO_RECSIZE (20) steps. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "fields.h"
#include "codeop.h"
#include "backend.h"

#define OP_FLAGS(op) D(fp_add(CODE_OP_INFO_TABLE_P, (op) * OPINFO_RECSIZE))
#define DESCRIPTOR_SIZE(descriptor) B(DSPTR((descriptor) + 8))      /* bytes8[0] */

/* binary op node (its CODE_OP_POOL_SEG offset); descriptor its op table entry (a near
   pointer).  The byte at offset 0 read in the last case but one is the op's opcode, as in
   the original (ES holds CODE_OP_POOL_SEG there) */
void EMIT_REG_ASSIGNED_BINARY(u16 node, u16 descriptor)
{
    u8 right = GET_ASSIGNED_REGISTER(OPND_W(node, OPND_RIGHT));
    u8 left = GET_ASSIGNED_REGISTER(OPND_W(node, OPND_LEFT));
    u16 move = DESCRIPTOR_SIZE(descriptor) + 0x99;
    if (OP_FLAGS(COP_B(node, COP_OPCODE)) & OPDF_WRITES_LEFT) {
        if ((COP_B(node, COP_FLAGS) & COPF_DONE) == 0)
            EMIT_INSN_NODE_NODE(COP_B(node, COP_OPCODE), OPND_W(node, OPND_LEFT), OPND_W(node, OPND_RIGHT));
        if (COP_B(node, COP_REGISTER) != right) {
            if (right != 0xFF)
                EMIT_INSN_REG_REG(move, (i8)COP_B(node, COP_REGISTER), (i8)right);
            else
                EMIT_INSN_REG_NODE(move, COP_B(node, COP_REGISTER), OPND_W(node, OPND_LEFT));
        }
    } else if (left != 0xFF) {
        EMIT_INSN_REG_NODE(COP_B(node, COP_OPCODE), left, OPND_W(node, OPND_RIGHT));
        if (COP_B(node, COP_REGISTER) != left)
            EMIT_INSN_REG_REG(move, (i8)COP_B(node, COP_REGISTER), (i8)left);
    } else if (COP_B(node, COP_REGISTER) != REG_NONE) {
        EMIT_INSN_NODE_NODE(COP_B(node, OPND_LEFT), OPND_W(node, OPND_LEFT), OPND_W(node, OPND_RIGHT));
        EMIT_INSN_REG_NODE(move, COP_B(node, COP_REGISTER), OPND_W(node, OPND_LEFT));
    } else
        EMIT_INSN_REG_NODE(COP_B(node, COP_OPCODE), left, OPND_W(node, OPND_RIGHT));
}
