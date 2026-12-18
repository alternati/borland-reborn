/* emitinsn.c: from tc101/tcc/src/codegen/EMITINSN.C (overlay ovr158): the bottom of the
   code generator's emit path.  Every instruction the back end produces goes through one of
   the EMIT_INSN_* builders here: each fills the two operand records FIRST_ASM_OPERAND and
   SECOND_ASM_OPERAND and passes an instruction number to EMIT_INSN_OPTIMIZED, which applies
   a few last-moment rewrites and calls EMIT_INSTRUCTION_HOOK.  An operand record is 10
   bytes: kind word (0 none, 1 register, 2 offset of a symbol plus displacement, 3 segment of
   a symbol, 4 immediate, 5 memory), segment override register (+2), index register (+3),
   base or plain register (+4), displacement or immediate (+6); FFh means no register.
   Registers: 0 AX, 2 DX, 4 BX, 6 CX, 8 SI, 9 DI, 10 BP, 11 SP, 12 ES, 13 DS, 14 CS, 15 SS.
   OPERAND_FROM_NODE turns a code op into an operand record.  Operand records are passed by
   their DS offsets.

   Carried from bc20/port/src/codegen/emitinsn.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): EMIT_INSN_NODE_NODE, INVERT_JUMP_KIND (the
   source the same); EMIT_INSN_NODE, EMIT_INSN_NODE_IMM, EMIT_INSN_NODE_REG,
   EMIT_INSN_NO_OPERANDS, EMIT_INSN_REG, EMIT_INSN_REG_IMM, EMIT_INSN_STACK_REG (the same
   but for names and constants); the file's other functions are not translated yet.

   1.01: the operand record is 10 bytes, its value word at +6 (2.0's 9 bytes, the value at
   +5), so EMIT_INSN_STACK_REG clears 10 bytes, and the field names are data.h's, over
   FIRST_ASM_OPERAND and SECOND_ASM_OPERAND as in 1.01's DATA.H. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#define FIRST FP_OFF(FIRST_ASM_OPERAND_P)
#define SECOND FP_OFF(SECOND_ASM_OPERAND_P)
#define KIND(o) W(DSPTR(o))

/* instruction value with no operands */
void EMIT_INSN_NO_OPERANDS(u16 value)
{
    KIND(FIRST) = 0;
    KIND(SECOND) = 0;
    EMIT_INSN_OPTIMIZED((i16)value);
}

/* instruction value1 with operands [BP+value2] and register value3 */
void EMIT_INSN_STACK_REG(u16 value1, u16 value2, u8 value3)
{
    RTL_MEMSET(FIRST_ASM_OPERAND_P, 0, 10);     /* 1.01: a 10-byte record (2.0: 9) */
    FIRST_OPERAND_INDEX_REG = 0xFF;
    FIRST_OPERAND_SEG_REG = 0xFF;
    KIND(FIRST) = 5;
    FIRST_OPERAND_REG = 10;
    FIRST_OPERAND_VALUE = value2;
    KIND(SECOND) = 1;
    SECOND_OPERAND_REG = value3;
    EMIT_INSN_OPTIMIZED((i16)value1);
}

/* instruction value with the single register operand mode */
void EMIT_INSN_REG(u16 value, u8 mode)
{
    KIND(FIRST) = 1;
    FIRST_OPERAND_REG = mode;
    KIND(SECOND) = 0;
    EMIT_INSN_OPTIMIZED((i16)value);
}

/* instruction first whose one operand is code op second */
void EMIT_INSN_NODE(u16 first, u16 second)
{
    OPERAND_FROM_NODE(FIRST, second);
    KIND(SECOND) = 0;
    EMIT_INSN_OPTIMIZED((i16)first);
}

/* value with register mode and immediate detail */
void EMIT_INSN_REG_IMM(u16 value, u8 mode, u16 detail)
{
    KIND(FIRST) = 1;
    FIRST_OPERAND_REG = mode;
    KIND(SECOND) = 4;
    SECOND_OPERAND_VALUE = detail;
    EMIT_INSN_OPTIMIZED((i16)value);
}

/* value with code op index then register mode */
void EMIT_INSN_NODE_REG(u16 value, u16 index, u8 mode)
{
    OPERAND_FROM_NODE(FIRST, index);
    KIND(SECOND) = 1;
    SECOND_OPERAND_REG = mode;
    EMIT_INSN_OPTIMIZED((i16)value);
}

/* instruction third with code ops second (first operand) and first (second operand) */
void EMIT_INSN_NODE_NODE(u16 third, u16 second, u16 first)
{
    OPERAND_FROM_NODE(FIRST, second);
    OPERAND_FROM_NODE(SECOND, first);
    EMIT_INSN_OPTIMIZED((i16)third);
}

/* value with code op index and immediate detail */
void EMIT_INSN_NODE_IMM(u16 value, u16 index, u16 detail)
{
    OPERAND_FROM_NODE(FIRST, index);
    KIND(SECOND) = 4;
    SECOND_OPERAND_VALUE = detail;
    EMIT_INSN_OPTIMIZED((i16)value);
}


/* the jump kind with the opposite condition */
u16 INVERT_JUMP_KIND(u16 index)
{
    return INVERTED_JUMP_KIND_AT(index);
}
