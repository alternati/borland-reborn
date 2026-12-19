/* emithelp.c: from tc101/tcc/src/codegen/EMITHELP.C (part of overlay ovr159, the instruction
   emitter): a code op done by a run-time helper (op table flag OPDF_HELPER) turned into a
   call of that helper.

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's
   src/codegen/emitsmall.c beside it (carry.tsv: similar): EMIT_HELPER_CALL_FOR_NODE, a near
   static in 1.01 that EMIT_BLOCK_INSTRUCTIONS calls through the name
   EMIT_HELPER_CALL_FOR_NODE_ENTRY (the same address).

   1.01: the opcode is set to OPC_VAR_W (10h) before the register is saved (2.0 after); the
   descriptor's helper number is its word at 0Eh (struct Descriptor's prefix; 2.0 0Dh); PUSH
   word, near CALL and far CALL are OPC_PUSH_W, OPC_CALL_NEAR and OPC_CALL_FAR, 93h, 76h, 77h
   (2.0: 94h, 77h, 78h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "codeop.h"
#include "backend.h"

#define OPTION_MEMORY_MODEL SB(OPTION_MEMORY_MODEL_P)
#define NEAR_HELPER_CALLS SB(NEAR_HELPER_CALLS_P)

/* rewrites code op node into a call of the run-time helper named by the descriptor's helper
   number (a table of near name pointers at STR_SLXMUL) and emits the call for the op
   CURRENT_INSN_INDEX.  The op's opcode and operands are overwritten for good; only
   COP_REGISTER is restored.  In the tiny model CS is pushed and the call is near */
void EMIT_HELPER_CALL_FOR_NODE(u16 node, u16 descriptor)
{
    COP_B(node, COP_OPCODE) = OPC_VAR_W;
    u8 saved = COP_B(node, COP_REGISTER);
    COP_B(node, COP_REGISTER) = REG_NONE;
    u16 name = W(fp_add(STR_SLXMUL_P, W(DSPTR(descriptor + 0x0E)) * 2));
    u16 symbol = (u16)CALL_FAR(DECLARE_NAMED_GLOBAL_HOOK, A16(name), A16(1));
    u16 variable = FIND_OR_ADD_VARIABLE(symbol, 0, 16);
    OPND_W(node, OPND_LEFT) = variable;
    OPND_W(node, OPND_RIGHT) = 0;
    if (OPTION_MEMORY_MODEL == 0) {                 /* MM_TINY */
        EMIT_INSN_REG(OPC_PUSH_W, REG_CS);
        EMIT_INSN_NODE(OPC_CALL_NEAR, CURRENT_INSN_INDEX);
    } else
        EMIT_INSN_NODE(NEAR_HELPER_CALLS ? OPC_CALL_NEAR : OPC_CALL_FAR, CURRENT_INSN_INDEX);
    COP_B(node, COP_REGISTER) = saved;
}
