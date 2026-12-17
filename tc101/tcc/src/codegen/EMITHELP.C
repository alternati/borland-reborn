/* target: ovr159_STAOV0F5 */
/* opts: -mm -G -O -Z -p -Y -a */
/* Role: code generation: replaces a code node with a call to a named run-time helper and
   emits the near or far call. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: part of the instruction emitter overlay (ovr159). Some code ops have no inline
   x86 form and are done by a call to a run-time helper (CODE_OP_INFO_TABLE flag 0x1000,
   tested in EMIT_BLOCK_INSTRUCTIONS). This file turns such a code op into a call: it makes
   the op a leaf op (OPC_VAR_W) naming the helper symbol, emits the call, then puts back the
   op's assigned register. 'Descriptor' is the op's CODE_OP_INFO_TABLE entry seen from 4
   bytes earlier (the caller passes CODE_OP_INFO_TABLE-4+opcode*20), so 'prefix' is the word
   at +0Eh: the helper's number in the table of near name pointers at STR_SLXMUL (a table,
   whatever the name says). Instruction numbers used: 0x93 PUSH, 0x76 near CALL, 0x77 far
   CALL; register 14 is CS (see EMIT_INSN_REG_REG, which moves segment registers 12 and up
   through the stack). */
#include <dos.h>
#include "DATA.H"
#include "POOL.H"
#include "STRUCTS.H"
#include "CODEGEN.H"
#include "BACKEND.H"
#include "CODEOP.H"
#include "SYMKIND.H"
extern signed char OPTION_MEMORY_MODEL,NEAR_HELPER_CALLS;
extern unsigned int (far pascal *DECLARE_NAMED_GLOBAL_HOOK)(char near *,unsigned int);
extern unsigned int far pascal FIND_OR_ADD_VARIABLE(unsigned int,unsigned char,unsigned char);
extern void far pascal EMIT_INSN_REG(unsigned int,unsigned char);

/* EMIT_HELPER_CALL_FOR_NODE: rewrites code op 'node' (its CODE_OP_POOL_SEG offset, op
   number*4) into a call of the run-time helper named by descriptor->prefix and emits the
   call for the op CURRENT_INSN_INDEX. The helper symbol is declared through
   DECLARE_NAMED_GLOBAL_HOOK and entered in the variable table by FIND_OR_ADD_VARIABLE.
   The op's opcode and operands are overwritten for good; only COP_REGISTER is restored.
   Called from EMIT_BLOCK_INSTRUCTIONS (through EMIT_HELPER_CALL_FOR_NODE_ENTRY). */
/* 1.01: 'descriptor' is not a register parameter (TCC.EXE reads it from [bp+4]), and the
   opcode is set to OPC_VAR_W before the register is saved. */
static void near pascal EMIT_HELPER_CALL_FOR_NODE(register unsigned int node,
                               struct Descriptor near *descriptor)
{
    unsigned char saved;
    COP_B(node,COP_OPCODE)=OPC_VAR_W;
    saved=COP_B(node,COP_REGISTER);
    /* Clear the register so EMIT_INSN_NODE emits a memory/symbol operand, not a register. */
    COP_B(node,COP_REGISTER)=REG_NONE;
    OPND_W(node,OPND_LEFT)=FIND_OR_ADD_VARIABLE(DECLARE_NAMED_GLOBAL_HOOK(((char near * near *)(STR_SLXMUL))[descriptor->prefix],1),0,16);
    OPND_W(node,OPND_RIGHT)=0;
    /* Tiny model: push CS and make a near call, so a helper that returns far still works
       inside the single segment. Otherwise a near or far call as NEAR_HELPER_CALLS says. */
    if(OPTION_MEMORY_MODEL==MM_TINY) {
        EMIT_INSN_REG(OPC_PUSH_W,REG_CS);
        EMIT_INSN_NODE(OPC_CALL_NEAR,CURRENT_INSN_INDEX);
    } else EMIT_INSN_NODE(NEAR_HELPER_CALLS ? OPC_CALL_NEAR : OPC_CALL_FAR,CURRENT_INSN_INDEX);
    COP_B(node,COP_REGISTER)=saved;
}
