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
   FIRST_ASM_OPERAND and SECOND_ASM_OPERAND as in 1.01's DATA.H.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EMIT_INSN_OPTIMIZED (the same but for names and constants).

   1.01: the code ops 2.0 numbers 80h and up one lower (OPC_CMP_B 7Fh ... OPC_CALLEE_POPPED
   ADh), as 1.01's source names them; the operand record is 10 bytes, its value at +6 and
   symbol at +8. */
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

#define INSN_57_PENDING B(INSN_57_PENDING_P)

#define INSN_9C_DEFERRED B(INSN_9C_DEFERRED_P)

#define DEFERRED FP_OFF(INSN_9C_DEFERRED_OPERAND_P)

#define SEG(o) SB(DSPTR((o) + 2))

#define INDEX(o) SB(DSPTR((o) + 3))

#define REG(o) SB(DSPTR((o) + 4))

#define NUMBER(o) SW(DSPTR((o) + 6))    /* 1.01: value at +6 (2.0: +5) */

#define SYMBOL(o) W(DSPTR((o) + 8))     /* 1.01: symbol at +8 (2.0: +7) */

#define OPERAND_SIZE 10                 /* 1.01: struct Operand is 10 bytes (2.0: 9) */

static void hook(u16 kind)
{
    CALL_FAR(EMIT_INSTRUCTION_HOOK, A16(kind));
}

static void copy_bytes(u16 to, u16 from, u16 n)
{
    for (u16 i = 0; i < n; ++i)
        B(DSPTR(to + i)) = B(DSPTR(from + i));
}

/* last-moment rewrites of instruction kind with the operands already in place, then the
   output hook.  A MOV ES,memory is held back in INSN_9C_DEFERRED_OPERAND; if the next
   instruction is MOV word reg,[same address-2] the pair becomes LES reg,[address], otherwise
   the held move is emitted first.  FWAIT is only noted in INSN_57_PENDING and emitted
   before the next instruction that needs it.  Size optimisations: compare with 0 becomes
   4Ch/4Dh (OR of the register with itself), MOV reg,0 becomes 4Fh (XOR), a move of a
   register to itself is dropped, ADD/SUB by 1, -1 (and 2 for word registers) become INC/DEC
   instructions, and AEh/B1h emit nothing */
void EMIT_INSN_OPTIMIZED(i16 kind)
{
    if (INSN_9C_DEFERRED) {
        if (kind == 0x9B /* 1.01: OPC_MOV_W (2.0: 9Ch) */ && REG(DEFERRED) == REG(SECOND) && INDEX(DEFERRED) == INDEX(SECOND) && SEG(DEFERRED) == SEG(SECOND)
            && SYMBOL(DEFERRED) == SYMBOL(SECOND) && (i16)(NUMBER(SECOND) + 2) == NUMBER(DEFERRED))
            kind = 0x95 /* 1.01: OPC_LES (2.0: 96h) */;
        else {
            u8 saved[0x1E /* 1.01 (2.0: 1Bh) */];
            for (int i = 0; i < 0x1E /* 1.01 (2.0: 1Bh) */; ++i)
                saved[i] = B(DSPTR(FIRST + i));
            KIND(FIRST) = 1;
            FIRST_OPERAND_REG = 12;
            copy_bytes(SECOND, DEFERRED, OPERAND_SIZE);
            hook(0x9B /* 1.01: OPC_MOV_W (2.0: 9Ch) */);
            for (int i = 0; i < 0x1E /* 1.01 (2.0: 1Bh) */; ++i)
                B(DSPTR(FIRST + i)) = saved[i];
        }
        INSN_9C_DEFERRED = 0;
    }
    switch (kind) {
    case 0x57:
        INSN_57_PENDING = 1;
        return;
    case 0x7F /* 1.01: OPC_CMP_B (2.0: 80h) */:
    case 0x80 /* 1.01: OPC_CMP_W (2.0: 81h) */:
        if (KIND(FIRST) == 1 && KIND(SECOND) == 4 && NUMBER(SECOND) == 0) {
            kind -= 0x33 /* 1.01 (2.0: 34h) */;
            KIND(SECOND) = 1;
            REG(SECOND) = (i8)FIRST_OPERAND_REG;
        }
        break;
    case 0x92 /* 1.01: OPC_PUSH_B (2.0: 93h) */:
        kind = 0x93 /* 1.01: OPC_PUSH_W (2.0: 94h) */;
        break;
    case 0x97 /* 1.01: OPC_COPY_W (2.0: 98h) */:
    case 0x98 /* 1.01: OPC_COPY_ANY_W (2.0: 99h) */:
    case 0x9B /* 1.01: OPC_MOV_W (2.0: 9Ch) */:
        if (KIND(FIRST) == 1 && FIRST_OPERAND_REG == 12 && KIND(SECOND) == 5) {
            copy_bytes(DEFERRED, SECOND, OPERAND_SIZE);
            INSN_9C_DEFERRED = 1;
            return;
        }
        if (KIND(FIRST) == 1 && KIND(SECOND) == 4 && NUMBER(SECOND) == 0) {
            kind = 0x4F;
            KIND(SECOND) = 1;
            REG(SECOND) = (i8)FIRST_OPERAND_REG;
            break;
        }
        /* fall through */
    case 0x96 /* 1.01: OPC_COPY_B (2.0: 97h) */:
    case 0x9A /* 1.01: OPC_MOV_B (2.0: 9Bh) */:
        /* MOV between registers: a move to the same register dropped; a byte move whose source
           is register 8 or above (no byte form) made a word MOV */
        if (KIND(FIRST) == 1 && KIND(SECOND) == 1) {
            if ((i8)FIRST_OPERAND_REG == REG(SECOND))
                return;
            if (kind != 0x9B /* 1.01: OPC_MOV_W (2.0: 9Ch) */ && kind != 0x97 /* 1.01: OPC_COPY_W (2.0: 98h) */ && REG(SECOND) > 7)
                kind = 0x9B /* 1.01: OPC_MOV_W (2.0: 9Ch) */;
        }
        break;
    case 0x1E:
    case 0x1F:
    case 0x27:
    case 0x28: {
        /* ADD (1Eh/1Fh) by 1 -> INC (58h/59h), by -1 -> DEC (5Ah/5Bh), a word register by 2 ->
           two INCs; SUB (27h/28h) the same with INC and DEC exchanged */
        u8 add = kind == 0x1E || kind == 0x1F;
        if (KIND(SECOND) == 4) {
            if (NUMBER(SECOND) == 1) {
                KIND(SECOND) = 0;
                kind += add ? 0x3A : 0x33;
            } else if (NUMBER(SECOND) == 2 && KIND(FIRST) == 1 && kind == (add ? 0x1F : 0x28)) {
                KIND(SECOND) = 0;
                kind += add ? 0x3A : 0x33;
                EMIT_INSN_OPTIMIZED(kind);
            } else if (NUMBER(SECOND) == -1) {
                KIND(SECOND) = 0;
                kind += add ? 0x3C : 0x31;
            }
        }
        break;
    }
    case 0xAD /* 1.01: OPC_CALLEE_POPPED (2.0: AEh) */:
    case 0xB0 /* 1.01 (2.0: B1h) */:
        return;
    }
    FLUSH_PENDING_MARKER((u16)kind);
    hook((u16)kind);
}
