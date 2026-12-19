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
#include "codeop.h"
#include "backend.h"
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


/* Stage 10c part 8, written from 1.01's source with bc20/port's C beside it (carry.tsv:
   similar): EMIT_INSN_REG_REG, EMIT_INSN_REG_NODE, EMIT_INSN_LOCAL, FLUSH_PENDING_MARKER,
   OPERAND_FROM_NODE, ASSIGN_NODE_REGISTER, ADD_NODE_TO_OPERAND, SET_SEGMENT_OVERRIDE.  1.01:
   a move between two segment registers is always PUSH/POP, even of a register to itself (2.0
   tests that they differ); EMIT_INSN_REG_NODE emits directly (2.0 sends an operand in a
   register through EMIT_INSN_REG_REG); the flags long of a code op is at
   CODE_OP_INFO_TABLE + op*20; a register variable's 8087 register adds the op's class byte as
   it is (2.0 masks it with 3Fh and also adjusts registers from 16 up). */

#define OP_FLAGS(op) D(fp_add(CODE_OP_INFO_TABLE_P, (u16)(op) * OPINFO_RECSIZE))
#define SC_AUTO 5
#define SC_PARAM 6

/* value with register operands second (destination) and third.  When both are segment
   registers there is no such move on the x86: PUSH third / POP second */
void EMIT_INSN_REG_REG(u16 value, i8 second, i8 third)
{
    if (second >= REG_ES && third >= REG_ES) {
        EMIT_INSN_REG(OPC_PUSH_W, (u8)third);
        EMIT_INSN_REG(OPC_POP, (u8)second);
        return;
    }
    KIND(FIRST) = OPK_REGISTER;
    FIRST_OPERAND_REG = (u8)second;
    KIND(SECOND) = OPK_REGISTER;
    SECOND_OPERAND_REG = (u8)third;
    EMIT_INSN_OPTIMIZED((i16)value);
}

/* value with register mode and code op flags (an op number) */
void EMIT_INSN_REG_NODE(u16 value, u8 mode, u16 flags)
{
    KIND(FIRST) = OPK_REGISTER;
    FIRST_OPERAND_REG = mode;
    OPERAND_FROM_NODE(SECOND, flags);
    EMIT_INSN_OPTIMIZED((i16)value);
}

/* value1 with one operand, the frame slot [BP+offset] of variable-table entry value2 (8087
   spill temporaries) */
void EMIT_INSN_LOCAL(u16 value1, u16 value2)
{
    RTL_MEMSET(FIRST_ASM_OPERAND_P, 0, OPERAND_SIZE);
    KIND(FIRST) = OPK_MEMORY;
    FIRST_OPERAND_REG = REG_BP;
    FIRST_OPERAND_INDEX_REG = 0xFF;
    FIRST_OPERAND_SEG_REG = 0xFF;
    FIRST_OPERAND_VALUE = VAR_W(value2, VAR_FRAME_OFFSET);
    KIND(SECOND) = OPK_NONE;
    EMIT_INSN_OPTIMIZED((i16)value1);
}

/* if an FWAIT is pending, decides before instruction kind whether it must be emitted now:
   when kind touches memory, is LEAVE, POP, IRET, RET or RETF, or uses SP.  The FWAIT itself
   is skipped when kind is an 8087 op (OPDF_FPU), which waits by itself; either way the
   pending mark is then cleared */
void FLUSH_PENDING_MARKER(u16 kind)
{
    if (!INSN_57_PENDING)
        return;
    if (KIND(FIRST) == OPK_MEMORY || KIND(SECOND) == OPK_MEMORY || kind == OPC_LEAVE || kind == OPC_POP
        || kind == OPC_IRET || kind == OPC_RET || kind == OPC_RETF
        || (KIND(FIRST) == OPK_REGISTER && FIRST_OPERAND_REG == REG_SP)) {
        if ((OP_FLAGS(kind) & OPDF_FPU) == 0) {
            u16 first = KIND(FIRST), second = KIND(SECOND);
            KIND(FIRST) = OPK_NONE;
            KIND(SECOND) = OPK_NONE;
            hook(OPC_FWAIT);
            KIND(FIRST) = first;
            KIND(SECOND) = second;
        }
        INSN_57_PENDING = 0;
    }
}

/* fills the operand record at output for code op node.  An op with an assigned register is
   a register operand.  Otherwise by opcode: register ops; OPC_ARG_SLOT a stack slot
   relative to the frame; the address of a variable (its BP-relative frame slot for autos
   and parameters, else the symbol's offset); the segment of a symbol; variables and direct
   calls, a variable with offset or the register of a register variable (adjusted by the op's
   register class for 8087 forms); the parameter area; indirect operands built from the
   address op, with the right operand's register as segment override (OPC_IND_W_NEXT reads
   the word at +2); constants as immediates */
void OPERAND_FROM_NODE(u16 output, u16 node)
{
    RTL_MEMSET(DSPTR(output), 0, OPERAND_SIZE);
    SEG(output) = -1;
    REG(output) = -1;
    INDEX(output) = -1;
    u16 cell = node * 4;
    if (COP_B(cell, COP_REGISTER) != REG_NONE) {
        KIND(output) = OPK_REGISTER;
        REG(output) = (i8)COP_B(cell, COP_REGISTER);
        return;
    }
    switch (COP_B(cell, COP_OPCODE)) {
    case OPC_REG_B:
    case OPC_REG_W:
        KIND(output) = OPK_REGISTER;
        REG(output) = (i8)OPND_B(cell, OPND_LEFT);
        return;
    case OPC_ARG_SLOT:
        NUMBER(output) = (i16)(OPND_W(cell, OPND_LEFT) - FRAME_LOCALS_SIZE - FRAME_PUSHED_REG_BYTES);
        REG(output) = REG_BP;
        break;
    case OPC_ADDR_OFF:
    case OPC_DW_OFF:
        KIND(output) = OPK_OFFSET;
        NUMBER(output) = (i16)OPND_W(cell, OPND_RIGHT);
        if (VAR_B(OPND_W(cell, OPND_LEFT), VAR_SYMBOL_KIND) == SC_AUTO || VAR_B(OPND_W(cell, OPND_LEFT), VAR_SYMBOL_KIND) == SC_PARAM) {
            REG(output) = REG_BP;
            NUMBER(output) = (i16)(NUMBER(output) + VAR_W(OPND_W(cell, OPND_LEFT), VAR_FRAME_OFFSET));
            break;
        }
        SYMBOL(output) = VAR_W(OPND_W(cell, OPND_LEFT), VAR_SYMBOL);
        return;
    case OPC_ADDR_SEG:
    case OPC_DW_SEG:
        KIND(output) = OPK_SEGMENT;
        SYMBOL(output) = VAR_W(OPND_W(cell, OPND_LEFT), VAR_SYMBOL);
        return;
    case OPC_VAR_B: case OPC_VAR_W: case OPC_VAR_HIGH_W: case OPC_VAR_FLT: case OPC_VAR_DBL: case OPC_VAR_LDBL:
    case OPC_CALL_NEAR: case OPC_CALL_FAR: {
        u16 symbol = OPND_W(cell, OPND_LEFT);
        if (VAR_B(symbol, VAR_SYMBOL_KIND) == SC_AUTO || VAR_B(symbol, VAR_SYMBOL_KIND) == SC_PARAM) {
            if (VAR_B(symbol, VAR_FLAGS) & VARF_IN_REGISTER) {
                REG(output) = (i8)VAR_B(symbol, VAR_REGISTER);
                KIND(output) = OPK_REGISTER;
                if (OP_FLAGS(COP_B(cell, COP_OPCODE)) & OPDF_FPU)
                    REG(output) = (i8)(COP_B(cell, COP_REG_CLASS) + REG(output) + 0xF0);
                return;
            }
            NUMBER(output) = (i16)(OPND_W(cell, OPND_RIGHT) + VAR_W(symbol, VAR_FRAME_OFFSET));
            REG(output) = REG_BP;
            break;
        }
        SYMBOL(output) = VAR_W(OPND_W(cell, OPND_LEFT), VAR_SYMBOL);
        NUMBER(output) = (i16)OPND_W(cell, OPND_RIGHT);
        break;
    }
    case OPC_PARAMS_ADDR:
        NUMBER(output) = (i16)(CODEGEN_PARAMS_SIZE + PARAM_FRAME_BASE);
        REG(output) = REG_BP;
        break;
    case OPC_IND_B: case OPC_IND_W: case OPC_IND_HIGH_W: case OPC_IND_FLT: case OPC_IND_DBL: case OPC_IND_LDBL:
    case OPC_IND_W_NEXT:
        ADD_NODE_TO_OPERAND(output, OPND_W(cell, OPND_LEFT));
        if (COP_B(cell, COP_OPCODE) == OPC_IND_W_NEXT)
            NUMBER(output) = (i16)(NUMBER(output) + 2);
        if (OPND_W(cell, OPND_RIGHT)) {
            u16 child = OPND_W(cell, OPND_RIGHT) * 4;
            ASSIGN_NODE_REGISTER(child);
            SET_SEGMENT_OVERRIDE(output, COP_B(child, COP_REGISTER));
        }
        /* a segment override equal to the default dropped: DS unless the base is BP, SS when
           the base is BP */
        if (SEG(output) == REG_DS) {
            if (REG(output) != REG_BP)
                SEG(output) = -1;
        } else if (SEG(output) == REG_SS && REG(output) == REG_BP)
            SEG(output) = -1;
        break;
    case OPC_CONST_B:
    case OPC_CONST_W:
    case OPC_CONST_DW:
        KIND(output) = OPK_IMMEDIATE;
        NUMBER(output) = (i16)OPND_W(cell, OPND_LEFT);
        return;
    }
    KIND(output) = OPK_MEMORY;
}

/* for op record value (an offset) with no register yet, copies in the register of a
   register op or of a register variable named by a leaf OPC_VAR_W/OPC_VAR_HIGH_W */
void ASSIGN_NODE_REGISTER(u16 value)
{
    if (COP_B(value, COP_REGISTER) != REG_NONE)
        return;
    u8 reg;
    if (COP_B(value, COP_OPCODE) == OPC_REG_W)
        reg = OPND_B(value, OPND_REGISTER);
    else {
        if (COP_B(value, COP_OPCODE) != OPC_VAR_W && COP_B(value, COP_OPCODE) != OPC_VAR_HIGH_W)
            return;
        if ((VAR_B(OPND_W(value, OPND_VARIABLE), VAR_FLAGS) & VARF_IN_REGISTER) == 0)
            return;
        reg = VAR_B(OPND_W(value, OPND_VARIABLE), VAR_REGISTER);
    }
    COP_B(value, COP_REGISTER) = reg;
}

/* adds address op node into operand record output: a register op gives the base (BP or BX)
   or index (SI or DI); a constant adds to the displacement; a variable address adds its
   frame offset with BP as base, or sets the symbol; OPC_ADD_W adds both sides recursively */
void ADD_NODE_TO_OPERAND(u16 output, u16 node)
{
    u16 cursor = node * 4;
    ASSIGN_NODE_REGISTER(cursor);
    u8 reg = COP_B(cursor, COP_REGISTER);
    if (reg != REG_NONE) {
        if (reg == REG_BP || reg == REG_BX)
            REG(output) = (i8)reg;
        else if (reg == REG_SI || reg == REG_DI)
            INDEX(output) = (i8)reg;
        return;
    }
    switch (COP_B(cursor, COP_OPCODE)) {
    case OPC_CONST_B:
    case OPC_CONST_W:
    case OPC_CONST_DW:
        NUMBER(output) = (i16)(NUMBER(output) + OPND_W(cursor, OPND_LEFT));
        break;
    case OPC_ADDR_OFF:
        NUMBER(output) = (i16)(NUMBER(output) + OPND_W(cursor, OPND_RIGHT));
        if (VAR_B(OPND_W(cursor, OPND_LEFT), VAR_SYMBOL_KIND) == SC_AUTO || VAR_B(OPND_W(cursor, OPND_LEFT), VAR_SYMBOL_KIND) == SC_PARAM) {
            REG(output) = REG_BP;
            NUMBER(output) = (i16)(NUMBER(output) + VAR_W(OPND_W(cursor, OPND_LEFT), VAR_FRAME_OFFSET));
        } else
            SYMBOL(output) = VAR_W(OPND_W(cursor, OPND_LEFT), VAR_SYMBOL);
        break;
    case OPC_ADD_W:
        ADD_NODE_TO_OPERAND(output, OPND_W(cursor, OPND_LEFT));
        ADD_NODE_TO_OPERAND(output, OPND_W(cursor, OPND_RIGHT));
        break;
    }
}

/* stores value as the segment override register of the operand record at node */
void SET_SEGMENT_OVERRIDE(u16 node, u8 value)
{
    B(DSPTR(node + 2)) = value;
}