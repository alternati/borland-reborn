/* target: ovr159_STAG001 */
/* opts: -mm -G -O -Z -p -Y -a */
/* Role: code generation: picks one of two register-to-register opcodes for a code op from
   the opcode descriptor table. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: one small helper of the instruction emitter (overlay ovr159, with EMITBLK.C,
   EMITBIN.C, EMITFPU.C, EMITHELP.C and EMITHIST.C). OPCODE_DESCRIPTOR_TABLE is the same
   table as CODE_OP_INFO_TABLE (20 bytes per op), seen from 4 bytes earlier (DS:3BA6 and
   DS:3BAA), so 'flags' here is the op's flag long and bytes8[0] is the op's operand-size
   byte (1 byte, 2 word; EMITBLK.C reads the same byte as HINT). Instruction numbers and
   code-op numbers share one numbering: 0x9A and 0x9B are the byte and word forms of MOV
   (EMITBLK.C forms them as HINT+0x99). */
#include "STRUCTS.H"
/* REG_MOVE_OPCODE: returns the register-to-register move instruction for code op 'kind':
   0x9A (MOV byte) when the op's operand size is 1, otherwise 0x9B (MOV word). Used by
   EMIT_BLOCK_INSTRUCTIONS for register ops 7 and 8 whose value sits in a different register
   from the one the allocator gave the op. */
static int near pascal REG_MOVE_OPCODE(int kind)
{
    return OPCODE_DESCRIPTOR_TABLE[kind].bytes8[0]!=1 ? 0x9B : 0x9A;
}
