/* codepass.c: from tc101/tcc/src/codegen/CODEPASS.C (overlay ovr152): passes over the code ops
   that run before register allocation, and the register masks the allocators use.  Register
   masks have bit n for register n (0 AX, 1 AH, 2 DX, 3 DH, 4 BX, 5 BH, 6 CX, 7 CH, 8 SI, 9 DI,
   10 BP, 11 SP, 12 ES, 13 DS, 14 CS, 15 SS, probably; a word register's low byte shares its
   number).  1355h (AX, DX, BX, CX, SI, DI, ES) are the registers the allocator may hand out,
   55h those with byte halves.  CODEGEN_USED_REG_MASK collects the registers the function uses.
   SIMPLIFY_ZERO_CONST_INSNS removes AND/OR/XOR with a zero constant.
   MAP_SEGMENTS_MARK_OPERANDS replaces segment-of-symbol ops by the segment register that
   already holds it, then decides for every op which operands the x86 instruction can take
   directly (a register variable, an immediate, one memory operand, a segment register) instead
   of a separate load: such operand ops are marked folded (COP_FLAGS 1) and emitted inside
   their parent's instruction.  Address arithmetic under an indirect access is folded into the
   addressing mode [BX|BP + SI|DI + displacement] by MARK_ADDRESS_REGISTERS.  The mode masks
   passed to MARK_OPERAND_FOR_MODE are, probably: 1 register operand, 2 immediate, 4 memory, 8
   segment register; it returns the forms still allowed for the other operand (an x86
   instruction has at most one memory operand).

   Carried from bc20/port/src/codegen/codepass.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): ALL_REGISTERS_MASK, BYTE_REGISTERS_MASK, FREE_REGISTER_MASK,
   RESTORE_RESERVED_REGISTERS (the source the same); the file's other functions are not
   translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"

/* puts back the mask RESERVE_ALL_REGISTERS saved, keeping the SI/DI bits the
   register-variable round set */
void RESTORE_RESERVED_REGISTERS(u16 value)
{
    CODEGEN_USED_REG_MASK &= 0x0300;
    CODEGEN_USED_REG_MASK |= value;
}

/* the allocatable registers not used yet.  A used high byte marks its whole register used,
   and the registers never handed out (high bytes, BP, SP, DS, CS, SS: ECAAh) are added to
   CODEGEN_USED_REG_MASK */
u16 FREE_REGISTER_MASK(void)
{
    CODEGEN_USED_REG_MASK |= (CODEGEN_USED_REG_MASK & 0xAA) >> 1;
    CODEGEN_USED_REG_MASK |= 0xECAA;
    return 0x1355 & ~CODEGEN_USED_REG_MASK;
}

/* the allocatable registers: AX, DX, BX, CX, SI, DI, ES */
i16 ALL_REGISTERS_MASK(void)
{
    return 0x1355;
}

/* the registers with byte halves: AX, DX, BX, CX */
i16 BYTE_REGISTERS_MASK(void)
{
    return 0x55;
}
