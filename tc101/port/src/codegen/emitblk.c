/* emitblk.c: from tc101/tcc/src/codegen/EMITBLK.C (part of overlay ovr159, the instruction
   emitter): the heart of the instruction emitter.  EMIT_FUNCTION_BODY calls
   EMIT_BLOCK_INSTRUCTIONS for each code or switch block once registers are allocated; it
   walks the block's run of code ops and turns each into x86 instructions through the
   EMIT_INSN_* builders, which fill FIRST_ASM_OPERAND and SECOND_ASM_OPERAND and pass an
   instruction number to EMIT_INSTRUCTION_HOOK.  Code-op numbers and instruction numbers
   share one numbering, so a plain op is often emitted with its own opcode as the
   instruction number.  Before each op the register history for it is replayed.  The op's
   table entry (CODE_OP_INFO_TABLE-OPINFO_FLAGS+op*OPINFO_RECSIZE) gives its flag long at
   OPINFO_FLAGS and its operand-size byte at OPINFO_SIZE (1 byte, 2 word: size+99h is MOV
   byte 9Ah or MOV word 9Bh).

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's
   src/codegen/emitblk.c beside it (carry.tsv: similar): EMIT_BLOCK_INSTRUCTIONS, a near
   static in 1.01 that EMIT_FUNCTION_BODY calls through the name
   EMIT_BLOCK_INSTRUCTIONS_ENTRY (the same address).  1.01: code ops and instruction numbers
   above 73h one lower than 2.0's, which inserted a POPF at 74h (no POPF case here); table
   entries of 20 bytes; an operand record of 10 bytes. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "codeop.h"
#include "backend.h"

#define OPTION_OPTIMIZE_SPEED B(OPTION_OPTIMIZE_SPEED_P)
#define OPTION_TARGET_CPU B(OPTION_TARGET_CPU_P)
#define SWAP_OPCODE_FLAG B(SWAP_OPCODE_FLAG_P)
#define INSN_57_PENDING B(INSN_57_PENDING_P)
#define INSN_9C_DEFERRED B(INSN_9C_DEFERRED_P)
#define OPERAND_SIZE 10
#define SC_AUTO 5
#define SC_PARAM 6
#define COP_SC(r, o) SB(MK_FP(CODE_OP_POOL_SEG, (r) + (o)))
#define VALUE(op) D(MK_FP(CODE_OPERAND_POOL_SEG, (op)))

/* the op at record op emitted as reg,memory with its register cleared around the call, so
   the builder sees the op as a memory operand, not as the register itself */
static void load_into(u16 insn, u16 op, u16 number)
{
    u8 saved = COP_B(op, COP_REGISTER);
    COP_B(op, COP_REGISTER) = REG_NONE;
    EMIT_INSN_REG_NODE(insn, saved, number);
    COP_B(op, COP_REGISTER) = saved;
}

/* the generic two-operand shapes: operand,operand / operand / no operands */
static void emit_operands(u16 op)
{
    if (OPND_W(op, OPND_RIGHT))
        EMIT_INSN_NODE_NODE(COP_B(op, COP_OPCODE), OPND_W(op, OPND_LEFT), OPND_W(op, OPND_RIGHT));
    else if (OPND_W(op, OPND_LEFT))
        EMIT_INSN_NODE(COP_B(op, COP_OPCODE), OPND_W(op, OPND_LEFT));
    else
        EMIT_INSN_NO_OPERANDS(COP_B(op, COP_OPCODE));
}

/* the generic path, by the op's table flags: an 8087 op, a load of a leaf (flags 9), or an
   integer op emitted as reg,operand / reg / operand,operand / operand / no operands,
   depending on which operands it has and whether its result is used */
static void emit_default(u16 node, u16 op, u16 number, u16 count, u16 descriptor)
{
    u32 flags = D(DSPTR(descriptor + OPINFO_FLAGS));
    u8 hint = B(DSPTR(descriptor + OPINFO_SIZE));
    if (flags & OPDF_FPU) {
        if (flags & OPDF_LEAF) {
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                EMIT_INSN_NODE(hint + 0x61, number);
        } else if (COP_B(op, COP_FLAGS) & COPF_IN_PLACE) {
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                EMIT_EVAL_STACK_INSN(op);
            else if (COP_B(op, COP_FLAGS) & COPF_DONE)
                EMIT_INSN_NO_OPERANDS(OPC_FSTP_ST0);
            else if (flags & OPDF_WRITES_LEFT)
                EMIT_INSN_NODE(COP_B(op, COP_OPCODE), OPND_W(op, OPND_LEFT));
            else
                EMIT_FPU_OP_ON_OPERAND(COP_B(op, COP_OPCODE), OPND_W(op, OPND_LEFT));
        } else {
            u16 right = OPND_W(op, OPND_RIGHT);
            if (right && (COP_B(right << 2, COP_FLAGS) & COPF_IN_OPERAND))
                EMIT_INSN_NODE(COP_B(op, COP_OPCODE), OPND_W(op, OPND_RIGHT));
            else if (SWAP_OPCODE_FLAG)
                EMIT_INSN_NO_OPERANDS((u16)SWAP_OPERAND_OPCODE(COP_B(op, COP_OPCODE)));
            else
                EMIT_INSN_NO_OPERANDS(COP_B(op, COP_OPCODE));
            if ((COP_B(op, COP_FLAGS) & COPF_USED) == 0)
                EMIT_INSN_NO_OPERANDS(OPC_FSTP_ST0);
        }
        SWAP_OPCODE_FLAG = 0;
        return;
    }
    if (flags & 9) {
        if ((COP_B(op, COP_FLAGS) & COPF_USED) == 0) {
            /* an unused leaf as the block's last op before a conditional jump: compare it
               with 0 */
            if (count > 1)
                return;
            u16 kind = CNODE_W(node, CNODE_JUMP_KIND) & JMP_KIND_MASK;
            if (kind == JMP_ALWAYS || kind == 0)
                return;
            EMIT_INSN_NODE_IMM(hint + 0x7E, number, 0);
            return;
        }
        load_into(hint + 0x99, op, number);
        return;
    }
    GET_ASSIGNED_REGISTER(OPND_W(op, OPND_LEFT));
    if ((COP_B(op, COP_FLAGS) & COPF_IN_PLACE) == 0) {
        if (COP_B(op, COP_FLAGS) & COPF_USED) {
            if (OPND_W(op, OPND_RIGHT))
                EMIT_INSN_REG_NODE(COP_B(op, COP_OPCODE), COP_B(op, COP_REGISTER), OPND_W(op, OPND_RIGHT));
            else if (OPND_W(op, OPND_LEFT))
                EMIT_INSN_REG(COP_B(op, COP_OPCODE), COP_B(op, COP_REGISTER));
            else
                EMIT_INSN_NO_OPERANDS(COP_B(op, COP_OPCODE));
            return;
        }
        emit_operands(op);
        return;
    }
    if (COP_B(op, COP_FLAGS) & COPF_USED) {
        if (OPND_W(op, OPND_RIGHT))
            EMIT_REG_ASSIGNED_BINARY(op, descriptor);
        else if (OPND_W(op, OPND_LEFT))
            EMIT_INSN_NODE(COP_B(op, COP_OPCODE), OPND_W(op, OPND_LEFT));
        else
            EMIT_INSN_NO_OPERANDS(COP_B(op, COP_OPCODE));
        return;
    }
    if (COP_B(op, COP_FLAGS) & COPF_DONE)
        return;
    emit_operands(op);
}

/* emits all code ops of flow block node, setting CURRENT_INSN_INDEX to each op number in
   turn.  Ops folded into an operand or dead are skipped except line marks (OPC_LINE), which
   go to LINE_NUMBER_HOOK (file, line) */
void EMIT_BLOCK_INSTRUCTIONS(u16 node)
{
    u16 count = CNODE_W(node, CNODE_OP_COUNT), number = CNODE_W(node, CNODE_FIRST_OP);
    for (u16 op = number * 4; count; --count, ++number, op += COP_RECSIZE) {
        CURRENT_INSN_INDEX = number;
        EMIT_REGISTER_HISTORY(number);
        if (COP_B(op, COP_FLAGS) & COPF_NO_CODE) {
            if (COP_B(op, COP_OPCODE) == OPC_LINE)
                CALL_FAR(LINE_NUMBER_HOOK, A16(OPND_W(op, OPND_LEFT)), A16(OPND_W(op, OPND_SOURCE_LINE)));
            continue;
        }
        u16 descriptor = (u16)(FP_OFF(CODE_OP_INFO_TABLE_P) - OPINFO_FLAGS + COP_B(op, COP_OPCODE) * OPINFO_RECSIZE);
        u32 flags = D(DSPTR(descriptor + OPINFO_FLAGS));
        u8 hint = B(DSPTR(descriptor + OPINFO_SIZE));
        if (flags & OPDF_NO_CODE)
            continue;
        if (flags & OPDF_HELPER) {
            EMIT_HELPER_CALL_FOR_NODE(op, descriptor);
            continue;
        }
        switch (COP_B(op, COP_OPCODE)) {
        case OPC_REG_B:
        case OPC_REG_W:
            /* register ops: move the value when the allocator gave the op another register */
            if ((COP_B(op, COP_FLAGS) & COPF_USED) == 0 || (u16)(i16)COP_SC(op, COP_REGISTER) == OPND_W(op, OPND_LEFT))
                break;
            EMIT_INSN_REG_REG((u16)REG_MOVE_OPCODE(COP_B(op, COP_OPCODE)), (i8)COP_B(op, COP_REGISTER), (i8)OPND_B(op, OPND_LEFT));
            break;
        case OPC_SWITCH_JUMP:
            CALL_FAR(EMIT_OP_AF_HOOK, A16(OPND_W(op, OPND_LEFT)));
            break;
        case OPC_ADD_SP:
            /* stack adjust after a call: ADD SP,n, or when optimising for size and n is 2 or 4,
               one or two POP CX */
            if (!VALUE(op))
                break;
            if (OPTION_OPTIMIZE_SPEED || VALUE(op) > 4) {
                EMIT_INSN_REG_IMM(OPC_ADD_W, REG_SP, OPND_W(op, OPND_LEFT));
                break;
            }
            if (VALUE(op) > 2)
                EMIT_INSN_REG(OPC_POP, REG_CX);
            EMIT_INSN_REG(OPC_POP, REG_CX);
            break;
        case OPC_PUSHF:
            EMIT_INSN_NO_OPERANDS(OPC_PUSHF);
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                EMIT_INSN_REG(OPC_POP, COP_B(op, COP_REGISTER));
            break;
        case OPC_INT:
            /* INT n: the op becomes a constant and is emitted as its own immediate operand */
            COP_B(op, COP_OPCODE) = OPC_CONST_W;
            EMIT_INSN_NODE(OPC_INT, number);
            break;
        case OPC_COPY_B:
        case OPC_COPY_W:
        case OPC_COPY_ANY_W:
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                EMIT_INSN_REG_NODE(hint + 0x99, COP_B(op, COP_REGISTER), OPND_W(op, OPND_LEFT));
            break;
        case OPC_LEA:
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                EMIT_INSN_REG_NODE(COP_B(op, COP_OPCODE), COP_B(op, COP_REGISTER), OPND_W(op, OPND_LEFT));
            break;
        case OPC_PARAMS_ADDR:
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                load_into(OPC_LEA, op, number);
            break;
        case OPC_DB:
            CALL_FAR(BYTE_HOOK, A16(OPND_B(op, OPND_LEFT)));
            break;
        case OPC_DW:
            CALL_FAR(BYTE_HOOK, A16(OPND_B(op, OPND_LEFT)));
            CALL_FAR(BYTE_HOOK, A16((u8)(VALUE(op) >> 8)));
            break;
        case OPC_DW_SEG:
        case OPC_DW_OFF:
            EMIT_INSN_NODE(COP_B(op, COP_OPCODE), number);
            break;
        case OPC_VAR_HIGH_W:
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                load_into(OPC_MOV_W, op, number);
            break;
        case OPC_IND_W_NEXT: {
            /* a far pointer's segment word loaded into ES followed by an op that loads its
               offset: merged into one LES; the next op is marked dead, its history replayed
               now, and this op becomes OPC_IND_W */
            if ((COP_B(op, COP_FLAGS) & COPF_USED) == 0)
                break;
            u16 next = op + COP_RECSIZE;
            i8 saved = (i8)COP_B(op, COP_REGISTER);
            COP_B(op, COP_REGISTER) = REG_NONE;
            if ((COP_B(next, COP_FLAGS) & 0x49) == 8 && saved == REG_ES) {
                COP_B(next, COP_FLAGS) |= COPF_DEAD;
                EMIT_REGISTER_HISTORY(number + 1);
                if (COP_B(op, COP_OPCODE) == OPC_IND_W_NEXT)
                    COP_B(op, COP_OPCODE) = OPC_IND_W;
                else
                    OPND_W(op, OPND_RIGHT) -= 2;
                EMIT_INSN_REG_NODE(OPC_LES, COP_B(next, COP_REGISTER), number);
            } else
                EMIT_INSN_REG_NODE(OPC_MOV_W, (u8)saved, number);
            COP_B(op, COP_REGISTER) = (u8)saved;
            break;
        }
        case OPC_IND_B:
        case OPC_IND_W:
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                load_into(hint + 0x99, op, number);
            break;
        case OPC_SWITCH_TABLE:
            CALL_FAR(EMIT_OP_B0_HOOK, A16(OPND_W(op, OPND_LEFT)));
            break;
        case OPC_FLD_ST:
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                EMIT_INSN_REG(COP_B(op, COP_OPCODE), OPND_B(op, OPND_LEFT));
            break;
        case OPC_FFREE:
        case OPC_FDECSTP:
            EMIT_INSN_REG(COP_B(op, COP_OPCODE), OPND_B(op, OPND_LEFT));
            break;
        case OPC_FSTSW:
            EMIT_INSN_NODE(COP_B(op, COP_OPCODE), OPND_W(op, OPND_LEFT));
            break;
        case OPC_FPU_RESULT:
            if ((COP_B(op, COP_FLAGS) & COPF_USED) == 0)
                EMIT_INSN_NO_OPERANDS(OPC_FSTP_ST0);
            break;
        case OPC_FSTP_ST0:
        case OPC_FXCH:
        case OPC_CBW:
        case OPC_CWD:
            EMIT_INSN_NO_OPERANDS(COP_B(op, COP_OPCODE));
            break;
        case OPC_JOINED_VALUE: {
            /* the joined value, whose value is its left operand: when unused and the right
               operand is on the 8087 stack, OPC_FSTP_ST0 drops it; when used, the left
               operand's register moved into the result register */
            if ((COP_B(op, COP_FLAGS) & COPF_USED) == 0) {
                if (FPU_STACK_OPERAND_OR_ZERO(OPND_W(OPND_W(op, OPND_RIGHT) << 2, OPND_LEFT)))
                    EMIT_INSN_NO_OPERANDS(OPC_FSTP_ST0);
                break;
            }
            u8 saved = GET_ASSIGNED_REGISTER(OPND_W(op, OPND_LEFT));
            if (COP_B(op, COP_REGISTER) != saved)
                EMIT_INSN_REG_REG(OPC_MOV_W, (i8)COP_B(op, COP_REGISTER), (i8)saved);
            break;
        }
        case OPC_IND_FLT:
        case OPC_IND_DBL:
        case OPC_IND_LDBL:
            if (COP_B(op, COP_FLAGS) & COPF_USED)
                EMIT_INSN_NODE(hint + 0x61, number);
            break;
        case OPC_FCOMP_FLT:
        case OPC_FCOMP_DBL:
        case OPC_FCOMP_LDBL: {
            /* 8087 compares: a folded right operand is taken directly; otherwise the
               operand-less form, and unless a reload swapped the operands the block's
               conditional jump kind is remapped */
            u16 right = OPND_W(op, OPND_RIGHT);
            if (right && (COP_B(right << 2, COP_FLAGS) & COPF_IN_OPERAND))
                EMIT_INSN_NODE(COP_B(op, COP_OPCODE), OPND_W(op, OPND_RIGHT));
            else {
                if (!SWAP_OPCODE_FLAG && (CNODE_W(node, CNODE_JUMP_KIND) & JMP_KIND_MASK)) {
                    u16 kind = (u16)REMAP_JUMP_KIND(CNODE_W(node, CNODE_JUMP_KIND));
                    CNODE_W(node, CNODE_JUMP_KIND) = kind;
                }
                EMIT_INSN_NO_OPERANDS(COP_B(op, COP_OPCODE));
            }
            SWAP_OPCODE_FLAG = 0;
            break;
        }
        case OPC_MOV_W_B:
            /* zero-extend a byte: MOV the high half (register+1) to 0 */
            EMIT_INSN_REG_IMM(OPC_MOV_B, (u8)(COP_B(op, COP_REGISTER) + 1), 0);
            break;
        case OPC_ADDR_OFF:
            /* the address of an auto or parameter: LEA of its frame slot (the op made leaf
               OPC_VAR_W for the operand); globals go to the default path */
            if ((COP_B(op, COP_FLAGS) & COPF_USED) == 0)
                break;
            if (VAR_B(OPND_W(op, OPND_VARIABLE), VAR_SYMBOL_KIND) != SC_AUTO &&
                VAR_B(OPND_W(op, OPND_VARIABLE), VAR_SYMBOL_KIND) != SC_PARAM) {
                emit_default(node, op, number, count, descriptor);
                break;
            }
            {
                u8 saved = COP_B(op, COP_REGISTER);
                COP_B(op, COP_REGISTER) = REG_NONE;
                COP_B(op, COP_OPCODE) = OPC_VAR_W;
                EMIT_INSN_REG_NODE(OPC_LEA, saved, number);
                COP_B(op, COP_REGISTER) = saved;
            }
            break;
        case OPC_CALL_IND_FAR:
            /* a far call through a pointer that is not a simple memory operand: PUSH CS, the
               hook's part, the two pointer words pushed, then RETF to them */
            if ((COP_B(OPND_W(op, OPND_LEFT) * 4, COP_FLAGS) & COPF_IN_OPERAND) == 0) {
                EMIT_INSN_REG(OPC_PUSH_W, REG_CS);
                CALL_FAR0(EMIT_OP_76_HOOK);
                EMIT_INSN_NODE(OPC_PUSH_W, OPND_W(op, OPND_RIGHT));
                EMIT_INSN_NODE(OPC_PUSH_W, OPND_W(op, OPND_LEFT));
                EMIT_INSN_NO_OPERANDS(OPC_RETF);
                break;
            }
            /* fall through */
        case OPC_CALL_IND_NEAR:
            EMIT_INSN_NODE(COP_B(op, COP_OPCODE), OPND_W(op, OPND_LEFT));
            break;
        case OPC_CALL_NEAR:
        case OPC_CALL_FAR: {
            u8 saved = COP_B(op, COP_REGISTER);
            COP_B(op, COP_REGISTER) = REG_NONE;
            OPND_W(op, OPND_RIGHT) = 0;
            EMIT_INSN_NODE(COP_B(op, COP_OPCODE), number);
            COP_B(op, COP_REGISTER) = saved;
            break;
        }
        case OPC_SHL_B: case OPC_SHL_W: case OPC_SHR_B: case OPC_SHR_W: case OPC_SAR_B:
        case OPC_SAR_W: case OPC_RCR: case OPC_RCL: case OPC_ROL: case OPC_ROR: {
            /* shifts by a constant on the 8086: count shifts by 1, then a move if the op and
               its left operand ended up in different registers */
            u16 child = OPND_W(op, OPND_RIGHT) * 4;
            if (COP_B(child, COP_OPCODE) != OPC_CONST_B || (COP_B(child, COP_FLAGS) & COPF_IN_OPERAND) == 0 ||
                OPTION_TARGET_CPU) {
                emit_default(node, op, number, count, descriptor);
                break;
            }
            for (u16 amount = OPND_W(child, OPND_LEFT); amount > 0; --amount)
                EMIT_INSN_NODE_IMM(COP_B(op, COP_OPCODE), OPND_W(op, OPND_LEFT), 1);
            if ((COP_B(op, COP_FLAGS) & 10) != 10)
                break;
            u16 amount = GET_ASSIGNED_REGISTER(OPND_W(op, OPND_LEFT));
            if ((u16)(i16)COP_SC(op, COP_REGISTER) == amount)
                break;
            EMIT_INSN_REG_NODE(hint + 0x99, COP_B(op, COP_REGISTER), OPND_W(op, OPND_LEFT));
            break;
        }
        case OPC_ARM_VALUE:
        case OPC_CALL_REGS:
        case OPC_LOST_REGS:
        case OPC_CALLEE_POPPED:
        case OPC_FPU_ARG:
            break;
        default:
            emit_default(node, op, number, count, descriptor);
            break;
        }
    }
    /* block end: a pending FWAIT and a deferred MOV ES,memory flushed, then the history
       entries tagged with the negated last op number replayed */
    if (INSN_57_PENDING) {
        W(FIRST_ASM_OPERAND_P) = OPK_NONE;
        W(SECOND_ASM_OPERAND_P) = OPK_NONE;
        CALL_FAR(EMIT_INSTRUCTION_HOOK, A16(OPC_FWAIT));
        INSN_57_PENDING = 0;
    }
    if (INSN_9C_DEFERRED) {
        W(FIRST_ASM_OPERAND_P) = OPK_REGISTER;
        FIRST_OPERAND_REG = REG_ES;
        for (int i = 0; i < OPERAND_SIZE; ++i)
            B(fp_add(SECOND_ASM_OPERAND_P, i)) = B(fp_add(INSN_9C_DEFERRED_OPERAND_P, i));
        CALL_FAR(EMIT_INSTRUCTION_HOOK, A16(OPC_MOV_W));
        INSN_9C_DEFERRED = 0;
    }
    EMIT_REGISTER_HISTORY((u16)-number);
}
