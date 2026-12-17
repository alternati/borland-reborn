/* saveregs.c: from tc101/tcc/src/codegen/SAVEREGS.C (overlay ovr155): the code generator's
   8087 support.  It builds floating-point code ops (binary ops, compares, stores, float
   arguments, x++ on floats, constants) and keeps track of the 8087 register stack while the
   register allocator walks the ops (REGALLOC.C calls PUSH_EVAL_STACK, POP_EVAL_STACK_OPERANDS
   and SPILL_EVAL_STACK_TO_TEMPS).  The 8087 has eight registers, so values that must leave it
   are spilled into 10-byte temporaries and reloaded later; spills and reloads are register
   history entries (actions 4 and 5) that EMIT_REGISTER_HISTORY replays.  A reloaded value can
   end up below the other operand, so the reload records that the next op must use its
   operand-swapped form (SWAP_OPERAND_OPCODE).  State: EVAL_STACK_TOP (top level, -1 when
   empty), EVAL_STACK_SPILLED (levels up to this one are in temporaries), EVAL_STACK_VALUES and
   EVAL_STACK_TEMP_NODES (two interleaved word arrays, level*2 indexes both), EVAL_STACK_MAX;
   POOLED_NODE_STACK and POOLED_NODE_TOP (free spill temporaries); SCRATCH_TEMP_VARIABLE (one
   temporary for conversions).  The file also resolves the stack offsets of pushed float
   arguments (RESOLVE_STACK_BALANCE) and emits the 8087 slots of SAVED_REG_MASK around the
   function body (called from FRAME.C).  Probable meanings of the ops: 57h FWAIT, 67h FLD and
   6Ch FSTP of a memory operand (plus OPERAND_KIND_OPCODE_DELTA for its size), 8Ah FLDZ, 8Bh
   FLD1, 8Ch FLD ST(i), 90h discard the top, 84h compare, 8Fh FSTSW, 29h-2Eh and 38h-3Dh the
   subtract and divide families in normal and reversed form.

   Carried from bc20/port/src/codegen/saveregs.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): COMPARE_TEN_BYTES, PUSH_EVAL_STACK, RELEASE_POOLED_NODE,
   REMAP_JUMP_KIND, RESET_TEMP_POOL (the source the same); SWAP_OPERAND_OPCODE (the source the
   same but for names and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

/* the operand-reversed form of 8087 op value (29h-2Bh and 38h-3Ah up by 3, 2Ch-2Eh and
   3Bh-3Dh down by 3; probably FSUB/FSUBR and FDIV/FDIVR); other ops unchanged */
i16 SWAP_OPERAND_OPCODE(i16 value)
{
    if ((value >= 0x29 && value <= 0x2B) || (value >= 0x38 && value <= 0x3A))
        return value + 3;
    if ((value >= 0x2C && value <= 0x2E) || (value >= 0x3B && value <= 0x3D))
        return value - 3;
    return value;
}

/* 0 when the two 10-byte long doubles are identical, else 1 */
i16 COMPARE_TEN_BYTES(farptr first, farptr second)
{
    for (i16 count = 10; --count >= 0;) {
        if (B(first) != B(second))
            return 1;
        first = fp_add(first, 1);
        second = fp_add(second, 1);
    }
    return 0;
}

/* forgets the spill temporaries, the scratch temporary and the 8087 stack depth (after
   each function) */
void RESET_TEMP_POOL(void)
{
    POOLED_NODE_TOP = -1;
    SCRATCH_TEMP_VARIABLE = 0;
    EVAL_STACK_MAX = -1;
}

/* returns spill temporary value for reuse (at most 100 are kept) */
void RELEASE_POOLED_NODE(u16 value)
{
    if (POOLED_NODE_TOP < 99) {
        POOLED_NODE_TOP++;
        POOLED_NODE_STACK_AT(POOLED_NODE_TOP) = value;
    }
}

/* op value leaves its result on the 8087 stack */
void PUSH_EVAL_STACK(u16 value)
{
    EVAL_STACK_TOP++;
    EVAL_STACK_VALUES_AT(EVAL_STACK_TOP * 2) = value;
    if (EVAL_STACK_TOP > EVAL_STACK_MAX)
        EVAL_STACK_MAX = EVAL_STACK_TOP;
}

/* the jump kind to use after an 8087 compare, from JUMP_KIND_REMAP_TABLE (probably the
   signed conditions to the unsigned ones that SAHF's carry and zero flags need) */
i16 REMAP_JUMP_KIND(u16 index)
{
    return JUMP_KIND_REMAP_TABLE_AT(index);
}
