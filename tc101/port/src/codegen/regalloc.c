/* regalloc.c: from tc101/tcc/src/codegen/REGALLOC.C (overlay ovr154): the register allocator,
   run once per function by GENERATE_FUNCTION_CODE after register variables are chosen.  It is
   a local allocator: it walks each code and switch block's ops in order and gives every op
   whose result is used a register (COP_REGISTER) from the class its CODE_OP_INFO_TABLE entry
   allows.  It never rewrites the ops: when a value must move it appends register history
   entries (RECORD_REGISTER_MOVE: 1 push, 2 pop, 3 move, 6 exchange; 4/5 come from SAVEREGS.C
   for the 8087), which the emitter replays.  Register classes are indexes into
   REG_CLASS_MASK_TABLE (allowed registers) and REG_CLASS_IS_WORD; an op's wanted class is
   COP_REG_CLASS (low 6 bits), first filled backwards from its users by COLLECT_REGISTER_HINTS.
   The table entry gives the operand classes (left, right), the result class and the set of
   registers the op destroys (REGISTER_MASK_TABLE).  Values computed but not yet used are live:
   LIVE_VALUE_POOL_SEG holds 4-byte entries (op, remaining uses) up to LIVE_VALUE_END; those
   below LIVE_VALUE_SPILL_END were pushed to free their register and are popped back in reverse
   order.  ALLOCATABLE_REGISTER_MASK is the set free right now, BLOCK_FREE_REGISTER_MASK the
   set the current scope allows; CLAIM_REGISTERS takes registers and records them in
   BLOCK_CLAIMED_REG_MASK, FUNCTION_CLAIMED_REG_MASK and the scope masks.  Before each op, the
   registers its operands must be in are pending requests (PENDING_REQUESTS at DS:8724, 12-byte
   entries); RESOLVE_PENDING_REGISTERS satisfies them with moves, exchanges and pops.  When no
   register is free, SPILL_REGISTER pushes the oldest live value.  Special ops: 2 carries a
   value to the join of a ?: (the second arm's op 2 names the first arm's as the register to
   use), 3 is the joined value, 5 and 6 carry a mask of registers that must be free.  Running
   out of registers or leaving values live at the end is fatal (MSG_REGISTER_ALLOCATION).
   Shifts of 1 by a register number use the count mod 32, as the 80186 does, so a missing
   register (FFh) gives an empty mask.

   Carried from bc20/port/src/codegen/regalloc.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): HIGH_BIT_INDEX (the source the same); ADD_LIVE_VALUE, CLAIM_REGISTERS,
   RESOLVE_PENDING_NEXT_BLOCK (1.01's source naming fields and constants that 2.0's wrote as
   offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ACQUIRE_VALUE_REGISTER, COUNT_REGISTER_USES (the same but for names and constants).

   1.01: the code-op information table has entries of OPINFO_RECSIZE, 20 bytes (2.0: 19), so
   OP_FLAGS steps by it.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ENSURE_REGISTERS_FREE (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#include "fields.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"

#define BIT(n) ((u16)(1u << ((n) & 31)))

/* the number of the highest set bit of value (FFh for 0) */
u8 HIGH_BIT_INDEX(u16 value)
{
    u8 result = 0xFF;
    for (; value != 0; value >>= 1)
        result++;
    return result;
}

/* when values are still live at the end of block node, resolves the requests of the
   first op of the next non-empty block now, recording the moves with the negated op
   number so they are replayed at the end of node */
void RESOLVE_PENDING_NEXT_BLOCK(u16 node)
{
    if (LIVE_VALUE_END) {
        node = CNODE_W(node, CNODE_NEXT);
        if (CNODE_W(node, CNODE_OP_COUNT) == 0)
            node = CNODE_W(node, CNODE_NEXT);
        CURRENT_INSN_INDEX = (u16)-CURRENT_INSN_INDEX;
        RESOLVE_PENDING_REGISTERS(CNODE_W(node, CNODE_FIRST_OP), 0);
    }
}

/* takes the registers in flags out of the free set and records them as used in the
   block, the function and every scope from the current one outwards */
void CLAIM_REGISTERS(u16 flags)
{
    BLOCK_CLAIMED_REG_MASK |= flags;
    FUNCTION_CLAIMED_REG_MASK |= flags;
    ALLOCATABLE_REGISTER_MASK &= ~flags;
    for (u16 cursor = REGALLOC_SCOPE_NODE; cursor; cursor = CNODE_W(cursor, CNODE_SCOPE_PARENT))
        CNODE_W(cursor, CNODE_SCOPE_REG_MASK) |= flags;
}

/* op value now holds register reg with uses ahead: the register is claimed and the value
   appended to the live list */
void ADD_LIVE_VALUE(u16 value, u8 reg)
{
    CLAIM_REGISTERS(BIT(reg));
    u16 entry = POOL_ALLOC(LIVE_VALUE_POOL_SEG_P, 4);
    LVAL_W(entry, LVAL_OP) = value;
    LVAL_W(entry, LVAL_USE_COUNT) = 1;
    LIVE_VALUE_END = entry + 4;
}

#define OP_FLAGS(op) D(fp_add(CODE_OP_INFO_TABLE_P, (op) * OPINFO_RECSIZE))   /* 1.01: 20-byte entries (2.0: 19) */
#define CLASS_MASK(c) REG_CLASS_MASK_TABLE_AT(c)
#define CLASS_IS_WORD(c) B(fp_add(REG_CLASS_IS_WORD_P, (i16)(c)))

#define SLOT(r) LVAL_W((r), LVAL_OP)

/* takes the live entry at offset off the live list */
static void remove_live(u16 offset)
{
    LIVE_VALUE_END -= 4;
    RTL_MEMMOVE(MK_FP(LIVE_VALUE_POOL_SEG, offset), MK_FP(LIVE_VALUE_POOL_SEG, offset + 4),
                LIVE_VALUE_END - offset);
    LIVE_VALUE_POOL_FREE_LIST = 0;
    LIVE_VALUE_POOL_USED = LIVE_VALUE_END;
}

/* the register value op node will be read from, taking it off the live list: spilled
   values are popped back (with every value pushed after it, in reverse order); a value
   whose register does not fit its wanted class is moved to one that does (or to class
   hint) */
u8 ACQUIRE_VALUE_REGISTER(u16 node, u16 hint)
{
    u8 selected;
    for (u16 offset = LIVE_VALUE_END; offset;) {
        offset -= 4;
        if (SLOT(offset) != node)
            continue;
        if (offset < LIVE_VALUE_SPILL_END) {
            do {
                LIVE_VALUE_SPILL_END -= 4;
                u16 wanted = CLASS_MASK(COP_B(SLOT(LIVE_VALUE_SPILL_END) * 4, COP_REG_CLASS) & 0x3F);
                if (ALLOCATABLE_REGISTER_MASK & wanted)
                    selected = PICK_FREE_REGISTER(wanted, wanted);
                else
                    selected = FREE_REGISTER_FROM(wanted);
                RECORD_REGISTER_MOVE(2, 0, selected, SLOT(LIVE_VALUE_SPILL_END), 0);
                CLAIM_REGISTERS(BIT(selected));
            } while (offset < LIVE_VALUE_SPILL_END);
        } else
            selected = FIND_VALUE_REGISTER(node);
        remove_live(offset);
        return selected;
    }
    u16 index = node * 4;
    selected = FIND_VALUE_REGISTER(node);
    if (selected == 0xFF)
        return selected;
    u16 type = COP_B(index, COP_REG_CLASS) & 0x3F;
    u16 mask = CLASS_MASK(type);
    if ((BIT(selected) & mask) == 0 &&
        ((mask & ALLOCATABLE_REGISTER_MASK) != 0 || (BIT(selected) & CLASS_MASK(hint)) == 0)) {
        u8 replacement = PICK_FREE_REGISTER(mask, CLASS_MASK(hint));
        RECORD_REGISTER_MOVE(3, CLASS_IS_WORD(type), replacement, node, 0);
        ALLOCATABLE_REGISTER_MASK |= BIT(selected) & BLOCK_FREE_REGISTER_MASK;
        PENDING_REGISTER_MASK &= ~BIT(selected);
        PENDING_REGISTER_MASK |= BIT(replacement);
        CLAIM_REGISTERS(BIT(replacement));
        selected = replacement;
    }
    return selected;
}

/* adds one expected use to the live value of op node, or, for an op without a register,
   to the live values in its operand tree */
void COUNT_REGISTER_USES(u16 node)
{
    if (!node)
        return;
    u16 record = node * 4;
    if (COP_B(record, COP_REGISTER) != 0xFF) {
        for (u16 cursor = 0; cursor < LIVE_VALUE_END; cursor += 4)
            if (LVAL_W(cursor, LVAL_OP) == node) {
                ++LVAL_W(cursor, LVAL_USE_COUNT);
                break;
            }
    } else if ((OP_FLAGS(COP_B(record, COP_OPCODE)) & 0x29) == 0) {
        COUNT_REGISTER_USES(OPND_W(record, OPND_LEFT));
        COUNT_REGISTER_USES(OPND_W(record, OPND_RIGHT));
    }
}

/* spills live values until all registers in flags are free, then marks them used for the
   scope chain without taking them out of the free set */
void ENSURE_REGISTERS_FREE(u16 flags)
{
    while (LIVE_VALUE_SPILL_END < LIVE_VALUE_END && (ALLOCATABLE_REGISTER_MASK & flags) != flags)
        SPILL_REGISTER();
    u16 saved = ALLOCATABLE_REGISTER_MASK;
    CLAIM_REGISTERS(flags);
    ALLOCATABLE_REGISTER_MASK = saved;
}
