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
   RESTORE_RESERVED_REGISTERS (the source the same); IS_LONG_MEM_PAIR, IS_MARKED_MEM_OPERAND,
   SIMPLIFY_ZERO_CONST_INSNS (1.01's source naming fields and constants that 2.0's wrote as
   offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   REGISTER_HINT_CODE (the source the same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   RESERVE_ALL_REGISTERS (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "msg.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"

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

/* SIMPLIFY_BLOCK_ZERO_CONSTS on every code and switch block of the current function */
void SIMPLIFY_ZERO_CONST_INSNS(void)
{
    for (u16 node = CODE_BLOCK_LIST_HEAD; node; node = CNODE_W(node, CNODE_NEXT))
        switch (CNODE_W(node, CNODE_KIND)) {
        case 0:
        case 4:
            SIMPLIFY_BLOCK_ZERO_CONSTS(node);
        }
}

/* true when op value is a folded indirect memory operand (ops 15h-1Bh, COP_FLAGS 1) and
   mode has any of bits 310h */
u16 IS_MARKED_MEM_OPERAND(u16 mode, u16 value)
{
    u16 slot = value << 2;
    return COP_B(slot, COP_OPCODE) >= 0x15 && COP_B(slot, COP_OPCODE) <= 0x1B &&
           (COP_B(slot, COP_FLAGS) & 1) && (mode & 0x310);
}

/* the live pair high word 1Bh, low word 16h of an indirect long read at op record node,
   when one of them is folded or the first one's register class is not 15h */
static u16 long_mem_pair(u16 node, int check_first_dead)
{
    if (COP_B(node, COP_OPCODE) != 0x1B || COP_B(node + 4, COP_OPCODE) != 0x16)
        return 0;
    if (check_first_dead && (COP_B(node, COP_FLAGS) & 0x40))
        return 0;
    if (COP_B(node + 4, COP_FLAGS) & 0x40)
        return 0;
    if (check_first_dead && (COP_B(node, COP_FLAGS) & 1))
        return 1;
    if (COP_B(node + 4, COP_FLAGS) & 1)
        return 1;
    if (COP_B(node, COP_REG_CLASS) != 0x15)
        return 1;
    return 0;
}

/* the same test for the 1Bh/16h pair alone (only the second op's flags are looked at) */
u16 IS_LONG_MEM_PAIR(u16 node)
{
    return long_mem_pair(node, 0);
}


/* the register class meaning exactly register value: value+1 for a 1-byte operand (mode
   1), value+9 otherwise */
i16 REGISTER_HINT_CODE(i8 value, u16 mode)
{
    if (mode == 1)
        return value + 1;
    return value + 9;
}

/* marks every register but SI and DI as used and returns the old mask (around the first
   ASSIGN_REGISTER_VARIABLES, so that round can only hand out SI and DI) */
u16 RESERVE_ALL_REGISTERS(void)
{
    u16 value = CODEGEN_USED_REG_MASK;
    CODEGEN_USED_REG_MASK |= 0xFCFF;
    return value;
}
