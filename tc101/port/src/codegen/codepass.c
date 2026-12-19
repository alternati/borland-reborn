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
   RESERVE_ALL_REGISTERS (the source the same).

   Stage 10c part 9 writes from 1.01's source, bc20/port's C read beside it:
   SIMPLIFY_BLOCK_ZERO_CONSTS (1.01: the copies are ops 96h/98h). */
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


/* Stage 10c part 8, written from 1.01's source with bc20/port's C beside it (carry.tsv:
   similar): BLOCK_FREE_REGISTERS, OP3_REGISTER_HINT, IS_OP_97_98_OR_LONG_PAIR,
   MAP_SEGMENTS_MARK_OPERANDS, MARK_BLOCK_OPERANDS, MARK_OPERAND_FOR_MODE,
   NODE_REGISTER_NUMBER, HAS_CONSTANT_ADDRESS_PART, IS_FRAME_VARIABLE_NODE,
   MARK_SEGMENT_REGISTER_OPERAND, MARK_ADDRESS_REGISTERS.  1.01: code op table entries of 20
   bytes and 1.01's op numbers; a variable's flag 1 keeps its segment op even in the code
   segment; an address sum with BX on the left is handled as one with BP (2.0 leaves it
   alone). */

#define OPTION_OVERLAY_CODE B(OPTION_OVERLAY_CODE_P)
#define OPTION_TARGET_CPU B(OPTION_TARGET_CPU_P)
#define CODE_SEGMENT_ID W(CODE_SEGMENT_ID_P)
#define SC_AUTO 5
#define SC_PARAM 6

/* an op's table entry: its flag word, operand size byte and the byte after it */
#define OP_FLAG_WORD(op) W(fp_add(CODE_OP_INFO_TABLE_P, (u16)(op) * OPINFO_RECSIZE))
#define OP_SIZE(op) B(fp_add(CODE_OP_INFO_TABLE_P, (u16)(op) * OPINFO_RECSIZE + OPINFO_SIZE - OPINFO_FLAGS))
#define OP_INFO(op) B(fp_add(CODE_OP_INFO_TABLE_P, (u16)(op) * OPINFO_RECSIZE + OPINFO_SIZE - OPINFO_FLAGS + 1))

/* the allocatable registers not taken by the register variables of scope block node */
u16 BLOCK_FREE_REGISTERS(u16 node)
{
    return 0x1355 & ~CNODE_W(node, CNODE_SCOPE_OWN_REGS);
}

/* the register class for an op of size mode whose class was value: 11 for operands bigger
   than a byte, else 9 when class value is a word class (REG_CLASS_IS_WORD), else 1 */
i16 OP3_REGISTER_HINT(i16 mode, u16 value)
{
    if (mode > 1)
        return 11;
    if (B(DSPTR(value + FP_OFF(REG_CLASS_IS_WORD_P))) != 0)
        return 9;
    return 1;
}

/* for op record node: true for the register copies, and for a live pair high word
   OPC_IND_W_NEXT, low word OPC_IND_W of an indirect long read when one of them is folded or
   the first one's register class is not 15h */
u16 IS_OP_97_98_OR_LONG_PAIR(u16 node)
{
    if (COP_B(node, COP_OPCODE) == OPC_COPY_W || COP_B(node, COP_OPCODE) == OPC_COPY_B)
        return 1;
    if (COP_B(node, COP_OPCODE) != OPC_IND_W_NEXT || COP_B(node + COP_RECSIZE, COP_OPCODE) != OPC_IND_W)
        return 0;
    if ((COP_B(node, COP_FLAGS) & COPF_DEAD) || (COP_B(node + COP_RECSIZE, COP_FLAGS) & COPF_DEAD))
        return 0;
    if ((COP_B(node + COP_RECSIZE, COP_FLAGS) & COPF_IN_OPERAND) || (COP_B(node, COP_FLAGS) & COPF_IN_OPERAND))
        return 1;
    return COP_B(node, COP_REG_CLASS) != 0x15;
}

/* first, every segment-of-symbol op (OPC_ADDR_SEG) whose variable has no flag 1 and lives in
   the code segment becomes register op CS (not with overlays, where code can move), one in
   DGROUP data or BSS becomes DS.  Then MARK_BLOCK_OPERANDS runs on every code and switch
   block */
void MAP_SEGMENTS_MARK_OPERANDS(void)
{
    u16 slot = 4;
    for (u16 count = CODE_OP_NEXT_INDEX - 1; count; count--, slot += COP_RECSIZE) {
        if (COP_B(slot, COP_OPCODE) != OPC_ADDR_SEG || VAR_W(OPND_W(slot, OPND_VARIABLE), VAR_SYMBOL) == 0)
            continue;
        u16 variable = OPND_W(slot, OPND_VARIABLE);
        if (VAR_B(variable, VAR_FLAGS) & 1)
            continue;
        if (VAR_W(variable, VAR_SEGMENT) == CODE_SEGMENT_ID) {
            if (OPTION_OVERLAY_CODE)
                continue;
            OPND_W(slot, OPND_LEFT) = REG_CS;
        } else {
            if (VAR_W(variable, VAR_SEGMENT) != DATA_SEGMENT_ID &&
                (VAR_W(variable, VAR_SEGMENT) != BSS_SEGMENT_ID || DATA_BSS_GROUPS_DIFFER != 0))
                continue;
            OPND_W(slot, OPND_LEFT) = REG_DS;
        }
        COP_B(slot, COP_OPCODE) = OPC_REG_W;
    }
    for (u16 node = CODE_BLOCK_LIST_HEAD; node; node = CNODE_W(node, CNODE_NEXT))
        switch (CNODE_W(node, CNODE_KIND)) {
        case CNK_CODE:
        case CNK_SWITCH:
            MARK_BLOCK_OPERANDS(node);
        }
}

/* the two halves of a far pointer called through stay folded only when both are folded and
   are the two words of the same thing: indirect reads OPC_IND_W/OPC_IND_W_NEXT of the same
   address and segment, or leaves OPC_VAR_W/OPC_VAR_HIGH_W of the same variable at offsets 2
   apart */
static int far_halves_paired(u16 left, u16 right)
{
    if (COP_B(left, COP_OPCODE) == OPC_IND_W && COP_B(right, COP_OPCODE) == OPC_IND_W_NEXT &&
        OPND_W(right, OPND_LEFT) == OPND_W(left, OPND_LEFT) &&
        OPND_W(right, OPND_RIGHT) == OPND_W(left, OPND_RIGHT) &&
        (COP_B(right, COP_FLAGS) & COPF_IN_OPERAND) && (COP_B(left, COP_FLAGS) & COPF_IN_OPERAND))
        return 1;
    if (COP_B(left, COP_OPCODE) == OPC_VAR_W && COP_B(right, COP_OPCODE) == OPC_VAR_HIGH_W &&
        OPND_W(left, OPND_VARIABLE) == OPND_W(right, OPND_VARIABLE) &&
        OPND_W(left, OPND_RIGHT) == (u16)(OPND_W(right, OPND_RIGHT) - 2) &&
        (COP_B(right, COP_FLAGS) & COPF_IN_OPERAND) && (COP_B(left, COP_FLAGS) & COPF_IN_OPERAND))
        return 1;
    return 0;
}

/* for each op of block node (last to first): clears its register and register class for
   the allocator, then (unless it is folded, dead, a leaf, a constant or a raw-word op)
   marks the operands its instruction can take directly.  info is the byte after the op's
   operand size; operands of another small size are not folded.  8087 ops take one memory
   operand; indirect accesses fold their address and segment parts; shifts fold a constant
   count (any count on a 186, up to 3 on the 8086) or a count in CL; POP, PUSH (an immediate
   only on a 186), calls, LEA and MOV allow the forms the x86 has; compares take the
   operand with the higher op number first; other ops fold the left operand first when
   they work in place, else the right one */
void MARK_BLOCK_OPERANDS(u16 node)
{
    u16 count = CNODE_W(node, CNODE_OP_COUNT);
    u16 cursor = (CNODE_W(node, CNODE_FIRST_OP) + count - 1) * 4;
    for (; count; --count, cursor -= COP_RECSIZE) {
        COP_B(cursor, COP_REGISTER) = REG_NONE;
        COP_B(cursor, COP_REG_CLASS) = 0;
        if (COP_B(cursor, COP_FLAGS) & COPF_NO_CODE)
            continue;
        u8 op = COP_B(cursor, COP_OPCODE);
        u16 flags = OP_FLAG_WORD(op);
        i16 info = OP_INFO(op);
        if (flags & 0x29)
            continue;
        u16 mode = 7;
#define MARK(v, m) MARK_OPERAND_FOR_MODE((v), (m), flags, info)
        switch (op) {
        case OPC_FADD_LDBL: case OPC_FSUB_LDBL: case OPC_FSUBR_LDBL: case OPC_FMUL_LDBL:
        case OPC_FDIV_LDBL: case OPC_FDIVR_LDBL: case OPC_FCOMP_LDBL:
            if (COP_B(cursor, COP_FLAGS) & COPF_IN_PLACE)
                MARK(OPND_W(cursor, OPND_LEFT), 5);
            else
                MARK(OPND_W(cursor, OPND_RIGHT), 1);
            break;
        case OPC_FADD_FLT: case OPC_FADD_DBL: case OPC_FSUB_FLT: case OPC_FSUB_DBL:
        case OPC_FSUBR_FLT: case OPC_FSUBR_DBL: case OPC_FMUL_FLT: case OPC_FMUL_DBL:
        case OPC_FDIV_FLT: case OPC_FDIV_DBL: case OPC_FDIVR_FLT: case OPC_FDIVR_DBL:
        case OPC_FCOMP_FLT: case OPC_FCOMP_DBL:
            if (COP_B(cursor, COP_FLAGS) & COPF_IN_PLACE)
                MARK(OPND_W(cursor, OPND_LEFT), 5);
            else
                MARK(OPND_W(cursor, OPND_RIGHT), 5);
            break;
        case OPC_FISTP_W: case OPC_FISTP_DW: case OPC_FISTP_QW: case OPC_FIST_W: case OPC_FIST_DW:
        case OPC_FIST_QW: case OPC_FST_FLT: case OPC_FST_DBL: case OPC_FSTP_FLT: case OPC_FSTP_DBL:
        case OPC_FSTP_LDBL:
            MARK(OPND_W(cursor, OPND_LEFT), 5);
            break;
        case OPC_IND_B: case OPC_IND_W: case OPC_IND_HIGH_W: case OPC_IND_FLT: case OPC_IND_DBL:
        case OPC_IND_LDBL: case OPC_IND_W_NEXT:
            MARK_ADDRESS_REGISTERS(OPND_W(cursor, OPND_LEFT));
            MARK_SEGMENT_REGISTER_OPERAND(OPND_W(cursor, OPND_RIGHT));
            break;
        case OPC_SHL_B: case OPC_SHL_W: case OPC_SHR_B: case OPC_SHR_W: case OPC_SAR_B: case OPC_SAR_W:
        case OPC_RCR: case OPC_RCL: case OPC_ROL: case OPC_ROR: {
            u16 right = OPND_W(cursor, OPND_RIGHT) * 4;
            if (COP_B(right, COP_OPCODE) == OPC_CONST_B || COP_B(right, COP_OPCODE) == OPC_CONST_W) {
                if (OPTION_TARGET_CPU || OPND_UL(right, OPND_CONST_VALUE) <= 3)
                    COP_B(right, COP_FLAGS) |= COPF_IN_OPERAND;
            } else if (NODE_REGISTER_NUMBER(right) == REG_CX)
                COP_B(right, COP_FLAGS) |= COPF_IN_OPERAND;
            if ((COP_B(cursor, COP_FLAGS) & COPF_IN_PLACE) == 0)
                mode = 0;
            MARK(OPND_W(cursor, OPND_LEFT), mode);
            break;
        }
        case OPC_POP:
            MARK(OPND_W(cursor, OPND_LEFT), 13);
            break;
        case OPC_CALL_IND_FAR: {
            u16 right = OPND_W(cursor, OPND_RIGHT) * 4;
            u16 left = OPND_W(cursor, OPND_LEFT) * 4;
            MARK(OPND_W(cursor, OPND_RIGHT), 4);
            MARK(OPND_W(cursor, OPND_LEFT), 4);
            if (far_halves_paired(left, right))
                break;
            COP_B(right, COP_FLAGS) &= 0xFE;
            COP_B(left, COP_FLAGS) &= 0xFE;
            break;
        }
        case OPC_PUSH_B:
            MARK(OPND_W(cursor, OPND_LEFT), OPTION_TARGET_CPU == 0 ? 9 : 11);
            break;
        case OPC_PUSH_W:
            mode = OPTION_TARGET_CPU == 0 ? 13 : 15;
            /* fall through */
        case OPC_CALL_IND_NEAR: case OPC_CALL_NEAR: case OPC_CALL_FAR: case OPC_LEA:
            MARK(OPND_W(cursor, OPND_LEFT), mode);
            break;
        case OPC_COPY_W:
            MARK(OPND_W(cursor, OPND_LEFT), 15);
            break;
        case OPC_CMP_B:
        case OPC_CMP_W:
            if (OPND_W(cursor, OPND_LEFT) < OPND_W(cursor, OPND_RIGHT)) {
                mode = MARK(OPND_W(cursor, OPND_RIGHT), mode);
                if ((flags & 4) && (COP_B(cursor, COP_FLAGS) & COPF_USED))
                    break;
                MARK(OPND_W(cursor, OPND_LEFT), mode & 0xFFFD);
            } else {
                mode = MARK(OPND_W(cursor, OPND_LEFT), mode & 0xFFFD);
                if ((flags & 4) && (COP_B(cursor, COP_FLAGS) & COPF_USED))
                    break;
                MARK(OPND_W(cursor, OPND_RIGHT), mode);
            }
            break;
        case OPC_ARM_VALUE: case OPC_JOINED_VALUE: case OPC_OUT_B: case OPC_OUT_W: case OPC_IN_B:
        case OPC_IN_W: case OPC_TO_AX_DX: case OPC_TO_BX_CX: case OPC_TO_CL: case OPC_TO_BX_ES:
        case OPC_TO_SI_ES: case OPC_TO_DI_ES:
            break;
        case OPC_MOV_W:
            mode = 13;
            /* fall through */
        default:
            if ((flags & 0x40) || (COP_B(cursor, COP_FLAGS) & COPF_IN_PLACE)) {
                mode = MARK(OPND_W(cursor, OPND_LEFT), mode & 0xFFFD);
                if ((flags & 4) && (COP_B(cursor, COP_FLAGS) & COPF_USED))
                    break;
                MARK(OPND_W(cursor, OPND_RIGHT), mode);
            } else {
                MARK(OPND_W(cursor, OPND_RIGHT), mode);
                MARK(OPND_W(cursor, OPND_LEFT), 0);
            }
            break;
        }
#undef MARK
    }
}

/* folds operand op node into its parent if its form is allowed by flags and returns the
   forms left for the other operand.  other is the parent's table flags (bit 4000h: it
   accepts an immediate), expected the parent's operand size.  Stack slots, indirect
   accesses, memory variables and register variables are handled by kind; frame variable
   addresses are never folded as immediates */
u16 MARK_OPERAND_FOR_MODE(u16 node, u16 flags, u16 other, i16 expected)
{
    if (!node)
        return 7;
    u16 entry = node * 4;
    u8 op = COP_B(entry, COP_OPCODE);
    if (op == OPC_ARG_SLOT) {
        if (flags & 4) {
            COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
            return 3;
        }
        return 7;
    }
    i16 kind = OP_SIZE(op);
    if (expected && kind != expected && kind <= 3 && expected <= 3)
        return 7;
    u16 symbol;
    switch (op) {
    case OPC_ADDR_OFF:
        symbol = OPND_W(entry, OPND_LEFT);
        if (VAR_B(symbol, VAR_SYMBOL_KIND) == SC_AUTO || VAR_B(symbol, VAR_SYMBOL_KIND) == SC_PARAM)
            return 7;
        /* fall through */
    case OPC_CONST_B: case OPC_CONST_W: case OPC_ADDR_SEG:
        if ((flags & 2) && (other & 0x4000))
            COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
        return 7;
    case OPC_REG_W:
        if (OPND_W(entry, OPND_LEFT) >= REG_ES && OPND_W(entry, OPND_LEFT) <= REG_SS) {
            if (flags & 8)
                COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
            return 5;
        }
        /* fall through */
    case OPC_REG_B:
        if (flags & 1)
            COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
        return 7;
    case OPC_IND_B: case OPC_IND_W: case OPC_IND_HIGH_W: case OPC_IND_FLT: case OPC_IND_DBL:
    case OPC_IND_LDBL: case OPC_IND_W_NEXT:
        if (flags & 4) {
            COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
            MARK_ADDRESS_REGISTERS(OPND_W(entry, OPND_LEFT));
            MARK_SEGMENT_REGISTER_OPERAND(OPND_W(entry, OPND_RIGHT));
            return (flags & 9) | 2;
        }
        break;
    case OPC_VAR_B:
        symbol = OPND_W(entry, OPND_LEFT);
        if (VAR_B(symbol, VAR_FLAGS) & VARF_IN_REGISTER) {
            if (VAR_SC(symbol, VAR_REGISTER) > REG_CH)
                return 7;
            if (flags & 1)
                COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
            return 7;
        }
        if (flags & 4) {
            COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
            return 3;
        }
        break;
    case OPC_VAR_W: case OPC_VAR_HIGH_W: case OPC_VAR_FLT: case OPC_VAR_DBL: case OPC_VAR_LDBL:
        symbol = OPND_W(entry, OPND_LEFT);
        if (VAR_B(symbol, VAR_FLAGS) & VARF_IN_REGISTER) {
            if (VAR_SC(symbol, VAR_REGISTER) >= REG_ES && VAR_SC(symbol, VAR_REGISTER) <= REG_SS) {
                if (flags & 8)
                    COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
                return 5;
            }
            if (flags & 1)
                COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
            return (flags & 9) | 7;
        }
        if (flags & 4) {
            COP_B(entry, COP_FLAGS) |= COPF_IN_OPERAND;
            return (flags & 9) | 2;
        }
        break;
    }
    return (flags & 9) | 7;
}

/* the register of op record value when it is a register op or a byte/word leaf of a
   register variable; else 0 (which is also AX's number) */
u16 NODE_REGISTER_NUMBER(u16 value)
{
    u8 op = COP_B(value, COP_OPCODE);
    if (op == OPC_REG_W || op == OPC_REG_B)
        return OPND_W(value, OPND_REGISTER);
    if ((op == OPC_VAR_W || op == OPC_VAR_HIGH_W || op == OPC_VAR_B) &&
        (VAR_B(OPND_W(value, OPND_VARIABLE), VAR_FLAGS) & VARF_IN_REGISTER))
        return (u16)(i16)VAR_SC(OPND_W(value, OPND_VARIABLE), VAR_REGISTER);
    return 0;
}

/* true when op record value can be the displacement of an address: a word constant, a
   symbol segment or the address of a global */
i16 HAS_CONSTANT_ADDRESS_PART(u16 value)
{
    if (COP_B(value, COP_OPCODE) == OPC_CONST_W || COP_B(value, COP_OPCODE) == OPC_ADDR_SEG)
        return 1;
    if (COP_B(value, COP_OPCODE) == OPC_ADDR_OFF) {
        u8 kind = VAR_B(OPND_W(value, OPND_VARIABLE), VAR_SYMBOL_KIND);
        return !(kind == SC_AUTO || kind == SC_PARAM);
    }
    return 0;
}

/* true when op record value is the address of an auto or parameter, BP plus a constant */
i16 IS_FRAME_VARIABLE_NODE(u16 value)
{
    if (COP_B(value, COP_OPCODE) != OPC_ADDR_OFF)
        return 0;
    u8 kind = VAR_B(OPND_W(value, OPND_VARIABLE), VAR_SYMBOL_KIND);
    return kind == SC_AUTO || kind == SC_PARAM;
}

/* folds segment op value (an op number) when it is already in a segment register, so it
   becomes a segment override */
void MARK_SEGMENT_REGISTER_OPERAND(u16 value)
{
    if (value) {
        u16 slot = value << 2;
        if (NODE_REGISTER_NUMBER(slot) >= REG_ES && NODE_REGISTER_NUMBER(slot) <= REG_SS)
            COP_B(slot, COP_FLAGS) |= COPF_IN_OPERAND;
    }
}

/* folds the parts of address op node that the addressing mode can hold: a register op or
   register variable in BX, SI, DI or BP, a constant or variable address, and for an
   addition (unless COPF_PAIR_FIRST) one base register, one index register and a constant
   part.  A frame variable address may join SI or DI (BP+SI/DI+offset) */
void MARK_ADDRESS_REGISTERS(u16 node)
{
    u16 cursor = node * 4;
    if (COP_B(cursor, COP_FLAGS) & COPF_IN_PLACE)
        return;
    switch (COP_B(cursor, COP_OPCODE)) {
    case OPC_REG_W:
        switch (OPND_W(cursor, OPND_REGISTER)) {
        case REG_BX: case REG_SI: case REG_DI: case REG_BP:
            COP_B(cursor, COP_FLAGS) |= COPF_IN_OPERAND;
            COP_B(cursor, COP_REGISTER) = OPND_B(cursor, OPND_REGISTER);
        }
        return;
    case OPC_VAR_W: {
        u16 variable = OPND_W(cursor, OPND_VARIABLE);
        if (VAR_B(variable, VAR_FLAGS) & VARF_IN_REGISTER)
            switch (VAR_SC(variable, VAR_REGISTER)) {
            case REG_BX: case REG_SI: case REG_DI: case REG_BP:
                COP_B(cursor, COP_FLAGS) |= COPF_IN_OPERAND;
            }
        return;
    }
    case OPC_CONST_W:
    case OPC_ADDR_OFF:
        COP_B(cursor, COP_FLAGS) |= COPF_IN_OPERAND;
        return;
    case OPC_ADD_W:
        break;
    default:
        return;
    }
    if (COP_B(cursor, COP_FLAGS) & COPF_PAIR_FIRST)
        return;
    u16 left = OPND_W(cursor, OPND_LEFT) * 4;
    u16 right = OPND_W(cursor, OPND_RIGHT) * 4;
    if (HAS_CONSTANT_ADDRESS_PART(right)) {
        MARK_ADDRESS_REGISTERS(OPND_W(cursor, OPND_LEFT));
        goto mark_right;
    }
    if (HAS_CONSTANT_ADDRESS_PART(left)) {
        MARK_ADDRESS_REGISTERS(OPND_W(cursor, OPND_RIGHT));
        COP_B(left, COP_FLAGS) |= COPF_IN_OPERAND;
        goto mark_current;
    }
    switch (NODE_REGISTER_NUMBER(left)) {
    case REG_SI:
    case REG_DI:
        if (IS_FRAME_VARIABLE_NODE(right))
            COP_B(right, COP_FLAGS) |= COPF_IN_OPERAND;
        COP_B(left, COP_FLAGS) |= COPF_IN_OPERAND;
        goto mark_current;
    case REG_BX:
    case REG_BP: {
        u16 kind = NODE_REGISTER_NUMBER(right);
        if (kind == REG_SI || kind == REG_DI)
            COP_B(right, COP_FLAGS) |= COPF_IN_OPERAND;
        COP_B(left, COP_FLAGS) |= COPF_IN_OPERAND;
        goto mark_current;
    }
    }
    switch (NODE_REGISTER_NUMBER(right)) {
    case REG_SI:
    case REG_DI:
        if (IS_FRAME_VARIABLE_NODE(left))
            COP_B(left, COP_FLAGS) |= COPF_IN_OPERAND;
        /* fall through */
    case REG_BX:
    case REG_BP:
        goto mark_right;
    }
    return;
mark_right:
    COP_B(right, COP_FLAGS) |= COPF_IN_OPERAND;
mark_current:
    COP_B(cursor, COP_FLAGS) |= COPF_IN_OPERAND;
}
/* ---- stage 10c part 9, from 1.01's source (carry.tsv: absent) ---- */

#define COPF_IN_PLACE 2         /* COP_FLAGS bits, ../tcc/src/include/CODEGEN.H */
#define COPF_DEAD 0x40

static int zero_constant(u16 slot)
{
    return (COP_B(slot, COP_OPCODE) == OPC_CONST_W || COP_B(slot, COP_OPCODE) == OPC_CONST_B) &&
           OPND_UL(slot, OPND_CONST_VALUE) == 0;
}

/* walks the ops of block node from the last to the first, skipping ops that work in place.
   x AND 0 becomes the zero constant itself (its value copied), and x OR 0 / x XOR 0 a plain
   copy of x (OPC_COPY_ANY_W for words, OPC_COPY_B for bytes, by the op's size byte); the
   zero constant is marked dead and, for AND, x no longer counts as used.  The block's first
   op (count 1) is left alone.  OPC_PARAMS_ADDR sets ASM_OUTPUT_FLAGS bit 4, which makes
   EMIT_PROLOGUE build a BP frame.  1.01: a static near function compiled without -O; the
   copies are 96h/98h (2.0 97h/99h) */
void SIMPLIFY_BLOCK_ZERO_CONSTS(u16 node)
{
    u16 count = CNODE_W(node, CNODE_OP_COUNT);
    u16 slot = (CNODE_W(node, CNODE_FIRST_OP) + count - 1) * 4;
    for (; count; count--, slot -= 4) {
        u8 op = COP_B(slot, COP_OPCODE);
        if (COP_B(slot, COP_FLAGS) & COPF_IN_PLACE)
            continue;
        switch (op) {
        case OPC_PARAMS_ADDR:
            ASM_OUTPUT_FLAGS |= 4;
            break;
        case OPC_AND_B:
        case OPC_AND_W: {
            if (count <= 1)
                break;
            u16 right = OPND_W(slot, OPND_RIGHT) * 4;
            u16 left = OPND_W(slot, OPND_LEFT) * 4;
            if (zero_constant(right)) {
                COP_B(right, COP_FLAGS) |= COPF_DEAD;
                COP_B(left, COP_FLAGS) &= 0xF7;
                COP_B(slot, COP_OPCODE) = COP_B(right, COP_OPCODE);
                OPND_UL(slot, OPND_CONST_VALUE) = OPND_UL(right, OPND_CONST_VALUE);
                break;
            }
            if (!zero_constant(left))
                break;
            COP_B(left, COP_FLAGS) |= COPF_DEAD;
            COP_B(right, COP_FLAGS) &= 0xF7;
            COP_B(slot, COP_OPCODE) = COP_B(left, COP_OPCODE);
            OPND_UL(slot, OPND_CONST_VALUE) = OPND_UL(left, OPND_CONST_VALUE);
            break;
        }
        case OPC_OR_W:
        case OPC_XOR_W: {
            if (count <= 1)
                break;
            u16 right = OPND_W(slot, OPND_RIGHT) * 4;
            u16 left = OPND_W(slot, OPND_LEFT) * 4;
            if (zero_constant(right)) {
                COP_B(right, COP_FLAGS) |= COPF_DEAD;
                OPND_W(slot, OPND_RIGHT) = 0;
                COP_B(slot, COP_OPCODE) = OP_SIZE(op) == 2 ? OPC_COPY_ANY_W : OPC_COPY_B;
                break;
            }
            if (zero_constant(left)) {
                COP_B(left, COP_FLAGS) |= COPF_DEAD;
                OPND_W(slot, OPND_LEFT) = OPND_W(slot, OPND_RIGHT);
                OPND_W(slot, OPND_RIGHT) = 0;
                COP_B(slot, COP_OPCODE) = OP_SIZE(op) == 2 ? OPC_COPY_ANY_W : OPC_COPY_B;
            }
        }
        }
    }
}
