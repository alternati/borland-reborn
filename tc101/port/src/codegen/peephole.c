/* peephole.c: from tc101/tcc/src/codegen/PEEPHOLE.C (overlay ovr169): the redundant-load
   pass, run after register allocation when optimising.  It walks the function's code ops in
   block order and keeps, for each of the 16 registers, a slot (struct Slot, 4 bytes: the op
   whose value the register holds and the store stamp at that moment), the slots following
   PEEPHOLE_STORE_STAMP in DGROUP (TCC: DS:8182; BCC: DS:8762).  PEEPHOLE_STORE_STAMP counts
   stores and PEEPHOLE_MEMORY_STORE_STAMP is that of the last store through a pointer.

   Carried from bc20/port/src/codegen/peephole.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): CLEAR_REGISTER_SLOTS, CLEAR_SLOTS_BY_MASK (1.01's source stepping
   through struct Slot records where 2.0's stepped a word pointer by 2).

   Stage 10c part 8 carries, written from 1.01's source with bc20/port's C beside it
   (carry.tsv: similar): REGISTER_HOLDS_VALUE, FIND_ASSIGNED_REGISTER (near statics in 1.01),
   MARK_REDUNDANT_OPERAND (a static far function), ELIMINATE_REDUNDANT_LOADS.  1.01: the op
   table entry is a 20-byte struct Descriptor (2.0: 19) seen from OPCODE_DESCRIPTOR_TABLE,
   its flag long at 4 and bytes8[] at 8 (the operand classes bytes8[2] and [3], the
   destroyed set bytes8[5]); a register history entry RHIST_RECSIZE, 0Ah (2.0: 9); a variable
   entry VAR_RECSIZE, 1Eh (2.0: 29); the register copies OPC_COPY_B to OPC_COPY_ANY_W, 96h to
   98h (2.0: 97h to 99h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "fields.h"
#include "codeop.h"
#include "backend.h"
#include "explain.h"

#define SLOT_VALUE(n) W(fp_add(PEEPHOLE_STORE_STAMP_P, 2 + (i16)(n) * 4))
#define SLOT_STAMP(n) W(fp_add(PEEPHOLE_STORE_STAMP_P, 4 + (i16)(n) * 4))
#define COP_SC(r, o) SB(MK_FP(CODE_OP_POOL_SEG, (r) + (o)))
#define ENTRY(op) fp_add(OPCODE_DESCRIPTOR_TABLE_P, (op) * OPINFO_RECSIZE)
#define ENTRY_FLAGS(e) D(fp_add((e), 4))
#define ENTRY_BYTES8(e, i) B(fp_add((e), 8 + (i)))

/* forgets the contents of all 16 register slots and the last pointer store */
void CLEAR_REGISTER_SLOTS(void)
{
    for (i16 n = 0; n < 16; ++n)
        SLOT_VALUE(n) = 0;
    PEEPHOLE_MEMORY_STORE_STAMP = 0;
}

/* forgets the slots of the registers whose bits are set in mask */
void CLEAR_SLOTS_BY_MASK(u16 mask)
{
    for (i16 n = 0; mask; ++n, mask >>= 1)
        if (mask & 1)
            SLOT_VALUE(n) = 0;
}

/* true when op right computes the same value as op left, the value a register was loaded
   with when the store stamp was limit.  Only leaves count: the same opcode (not an
   OPDF_FORGETS op) and either the same variable and offset (always true for a constant
   address; otherwise only if the variable was not stored since, not hit by a later pointer
   store when it lives in memory, and not volatile) or, for constants, the same long value */
i16 REGISTER_HOLDS_VALUE(u16 left, u16 right, u16 limit)
{
    if (left == 0)
        return 0;
    u16 a = left << 2, b = right << 2;
    if (COP_B(a, COP_OPCODE) != COP_B(b, COP_OPCODE))
        return 0;
    u32 flags = ENTRY_FLAGS(ENTRY(COP_B(a, COP_OPCODE)));
    if (flags & OPDF_FORGETS)
        return 0;
    if (flags & OPDF_LEAF) {
        if (OPND_W(a, OPND_LEFT) != OPND_W(b, OPND_LEFT) || OPND_W(a, OPND_RIGHT) != OPND_W(b, OPND_RIGHT))
            return 0;
        if (flags & 8)
            return 1;
        u16 variable = OPND_W(a, OPND_LEFT);
        if (VAR_W(variable, VAR_STORE_STAMP) > limit)
            return 0;
        if ((VAR_B(variable, VAR_FLAGS) & VARF_IN_MEMORY) && PEEPHOLE_MEMORY_STORE_STAMP > limit)
            return 0;
        if (VAR_B(variable, VAR_FLAGS) & VARF_VOLATILE)
            return 0;
        return 1;
    }
    if (flags & 8)
        return D(MK_FP(CODE_OPERAND_POOL_SEG, a + OPND_CONST_VALUE)) == D(MK_FP(CODE_OPERAND_POOL_SEG, b + OPND_CONST_VALUE));
    return 0;
}

/* the register op value occupies at its own position: the last history entry at or before
   it that moves the value (following exchanges backwards to the partner op), or else its
   COP_REGISTER */
u8 FIND_ASSIGNED_REGISTER(u16 value)
{
    for (u16 entry = HISTORY_END_OFFSET; entry;) {
        entry -= RHIST_RECSIZE;
        if (RHIST_W(entry, RHIST_INSN_INDEX) > value)
            continue;
        if (RHIST_W(entry, RHIST_VALUE_OP) == value) {
            if (RHIST_B(entry, RHIST_ACTION) == RHA_EXCHANGE) {
                value = RHIST_W(entry, RHIST_PARTNER);
                continue;
            }
            return RHIST_B(entry, RHIST_REGISTER);
        }
        if (RHIST_B(entry, RHIST_ACTION) == RHA_EXCHANGE && RHIST_W(entry, RHIST_PARTNER) == value)
            value = RHIST_W(entry, RHIST_VALUE_OP);
    }
    return COP_B(value << 2, COP_REGISTER);
}

/* folded operand op second may use registers of class first.  If one of them already holds
   its value, the operand becomes that register: COP_REGISTER is set and the op is marked
   dead apart from its folded flag */
void MARK_REDUNDANT_OPERAND(u16 second, u16 first)
{
    u16 mask = REG_CLASS_MASK_TABLE_AT(first);
    for (i16 n = 0; mask; ++n, mask >>= 1) {
        if ((mask & 1) && SLOT_VALUE(n) && REGISTER_HOLDS_VALUE(SLOT_VALUE(n), second, SLOT_STAMP(n))) {
            u16 entry = second << 2;
            COP_B(entry, COP_REGISTER) = FIND_ASSIGNED_REGISTER(second);
            COP_B(entry, COP_FLAGS) &= COPF_IN_OPERAND;
            COP_B(entry, COP_FLAGS) |= COPF_DEAD;
            EXPLAIN("peephole removed_load op=%u value_in=%s", second, explain_register(COP_B(entry, COP_REGISTER)));
            return;
        }
    }
}

/* folded operand operand of an op that may use registers of class class */
static void redundant_operand(u16 operand, u8 class)
{
    if (operand && (COP_B(operand << 2, COP_FLAGS) & COPF_IN_OPERAND))
        MARK_REDUNDANT_OPERAND(operand, class);
}

/* the pass over the current function (the file's overview in ../tcc).  Stamps start at 0
   for every variable */
void ELIMINATE_REDUNDANT_LOADS(void)
{
    CLEAR_REGISTER_SLOTS();
    PEEPHOLE_STORE_STAMP = 0;
    for (u16 node = 2; node < VARIABLE_TABLE_END; node += VAR_RECSIZE)
        VAR_W(node, VAR_STORE_STAMP) = 0;
    for (u16 current = CODE_BLOCK_LIST_HEAD; current; current = CNODE_W(current, CNODE_NEXT)) {
        if (CNODE_W(current, CNODE_FLAGS) & CNF_REGS_UNKNOWN)
            CLEAR_REGISTER_SLOTS();
        if (CNODE_W(current, CNODE_KIND) == CNK_ASM_LABEL)
            CLEAR_REGISTER_SLOTS();
        if (CNODE_W(current, CNODE_KIND) != CNK_CODE && CNODE_W(current, CNODE_KIND) != CNK_SWITCH)
            continue;
        u16 index = CNODE_W(current, CNODE_FIRST_OP), count = CNODE_W(current, CNODE_OP_COUNT);
        u16 op = index << 2, history = CNODE_W(current, CNODE_HISTORY);
        for (; count; ++index, --count, op += COP_RECSIZE) {
            for (; history < HISTORY_END_OFFSET && RHIST_W(history, RHIST_INSN_INDEX) == index; history += RHIST_RECSIZE) {
                switch (RHIST_B(history, RHIST_ACTION)) {
                case RHA_EXCHANGE:
                    SLOT_VALUE(COP_SC(RHIST_W(history, RHIST_VALUE_OP) << 2, COP_REGISTER)) = 0;
                    /* fall through */
                case RHA_POP:
                case RHA_MOVE:
                    SLOT_VALUE(SB(MK_FP(REG_HISTORY_POOL_SEG, history + RHIST_REGISTER))) = 0;
                    break;
                }
            }
            if (COP_B(op, COP_FLAGS) & COPF_NO_CODE)
                continue;
            farptr entry = ENTRY(COP_B(op, COP_OPCODE));
            u32 flags = ENTRY_FLAGS(entry);
            if (COP_B(op, COP_REGISTER) != REG_NONE) {
                /* an op computed into a register: dropped if the register already holds the
                   same value, else the register now holds it (for the register copies the
                   value is their left operand) */
                u16 value = index;
                i8 reg = (i8)FIND_ASSIGNED_REGISTER(index);
                if (COP_B(op, COP_OPCODE) >= OPC_COPY_B && COP_B(op, COP_OPCODE) <= OPC_COPY_ANY_W)
                    value = OPND_W(op, OPND_LEFT);
                if (REGISTER_HOLDS_VALUE(SLOT_VALUE(reg), value, SLOT_STAMP(reg)))
                    COP_B(op, COP_FLAGS) |= COPF_DEAD;
                else {
                    SLOT_VALUE(reg) = value;
                    SLOT_STAMP(reg) = PEEPHOLE_STORE_STAMP;
                }
            } else if (flags & OPDF_IN_LEFT_REG) {
                /* the op leaves its own value in its left operand's register */
                i8 reg = (i8)GET_ASSIGNED_REGISTER(OPND_W(op, OPND_LEFT));
                if (reg != -1) {
                    if (REGISTER_HOLDS_VALUE(SLOT_VALUE(reg), index, SLOT_STAMP(reg)))
                        COP_B(op, COP_FLAGS) |= COPF_DEAD;
                    else {
                        SLOT_VALUE(reg) = index;
                        SLOT_STAMP(reg) = PEEPHOLE_STORE_STAMP;
                    }
                }
            }
            if (COP_B(op, COP_FLAGS) & COPF_IN_PLACE) {
                /* a store: a variable target gets the new stamp and loses any register copy;
                   when the op writes the value of a right operand in a register, that register
                   now holds the variable.  A register target forgets its slot; any other target
                   is a store through a pointer */
                ++PEEPHOLE_STORE_STAMP;
                u16 left = OPND_W(op, OPND_LEFT) << 2;
                u32 target_flags = ENTRY_FLAGS(ENTRY(COP_B(left, COP_OPCODE)));
                if (target_flags & OPDF_LEAF) {
                    u16 node = OPND_W(left, OPND_LEFT);
                    VAR_W(node, VAR_STORE_STAMP) = PEEPHOLE_STORE_STAMP;
                    if (VAR_B(node, VAR_FLAGS) & VARF_IN_REGISTER)
                        SLOT_VALUE((i8)VAR_B(node, VAR_REGISTER)) = 0;
                    u16 right = OPND_W(op, OPND_RIGHT);
                    if ((flags & OPDF_WRITES_LEFT) && right && COP_B(right << 2, COP_REGISTER) != REG_NONE) {
                        i8 reg = (i8)FIND_ASSIGNED_REGISTER(right);
                        SLOT_VALUE(reg) = OPND_W(op, OPND_LEFT);
                        SLOT_STAMP(reg) = PEEPHOLE_STORE_STAMP;
                    }
                } else if (target_flags & OPDF_NO_OPERANDS)
                    SLOT_VALUE(OPND_W(left, OPND_LEFT)) = 0;
                else if (!OPTION_SUPPRESS_RELOADS)
                    PEEPHOLE_MEMORY_STORE_STAMP = PEEPHOLE_STORE_STAMP;
                redundant_operand(OPND_W(op, OPND_RIGHT), ENTRY_BYTES8(entry, 3));
            } else if (!(flags & 0x429) && (COP_B(op, COP_OPCODE) < OPC_COPY_B || COP_B(op, COP_OPCODE) > OPC_COPY_ANY_W)) {
                /* an ordinary operation: folded memory operands become registers holding the
                   same value */
                redundant_operand(OPND_W(op, OPND_LEFT), ENTRY_BYTES8(entry, 2));
                redundant_operand(OPND_W(op, OPND_RIGHT), ENTRY_BYTES8(entry, 3));
            }
            if (flags & OPDF_FORGETS)
                CLEAR_REGISTER_SLOTS();
            else if (ENTRY_BYTES8(entry, 5))
                CLEAR_SLOTS_BY_MASK(REGISTER_MASK_TABLE_AT(ENTRY_BYTES8(entry, 5)));
        }
    }
}
