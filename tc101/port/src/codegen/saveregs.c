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
   same but for names and constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EMIT_FPU_OP_ON_OPERAND, EMIT_SAVED_REG_POPS, GEN_FLOAT_POSTINC_DEC (the same but for
   names and constants).

   1.01: the floating code ops are one less than 2.0's: OPC_FSTP_ST0 8Fh, OPC_FLD_ST 8Bh,
   OPC_FLD1 8Ah (2.0: 90h, 8Ch, 8Bh).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EMIT_SAVED_REG_PUSHES (the same but for names and constants).

   1.01: OPC_FLDZ is 89h (2.0: 8Ah). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"
#include "fields.h"
#include "msg.h"
#include "token.h"
#include "exprop.h"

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


/* x++ or x-- on a floating x: loads x (the result), adds or subtracts 1 to a copy (FLD
   ST(0), FLD1 and the op of the compound assignment EXPAND_COMPOUND_ASSIGN_HOOK builds) and
   stores it back.  The second parameter is not used */
u16 GEN_FLOAT_POSTINC_DEC(u16 node, u16 unused)
{
    (void)unused;
    EXPR_W(node, EXPR_KIND) = TK_LDOUBLE;
    u16 kind = CODE_OP_FOR_NODE(node);
    node = (u16)CALL_FAR(EXPAND_COMPOUND_ASSIGN_HOOK, A16(node));
    u16 result = (u16)GENERATE_EXPRESSION(EXPR_W(EXPR_W(node, EXPR_RIGHT), EXPR_LEFT), 1);
    result = NEW_CODE_NODE(OPERAND_KIND_OPCODE_DELTA(result) + 0x67, 0, 0, result);
    u16 first = NEW_CONSTANT_NODE(0x8B, 0, 0);     /* 1.01: OPC_FLD_ST 8Bh, OPC_FLD1 8Ah (2.0: 8Ch, 8Bh) */
    u16 second = NEW_CONSTANT_NODE(0x8A, 0, 0);
    first = NEW_CODE_NODE(kind, 0, first, second);
    u16 value = (u16)GENERATE_EXPRESSION(EXPR_W(node, EXPR_LEFT), 1);
    NEW_CODE_NODE(OPERAND_KIND_OPCODE_DELTA(value) + 0x6C, 2, value, first);
    return result;
}

/* emits 8087 op kind working in place on memory operand value.  A register variable
   (VAR_FLAGS 2) is the op's second operand.  Otherwise the reversed op is applied with the
   memory operand and the result stored back with FSTP (for a leaf op 14h the operand is
   loaded with FLD first and the reversed op has no operand) */
void EMIT_FPU_OP_ON_OPERAND(u16 kind, u16 value)
{
    u16 offset = value * 4;
    u16 item = OPND_W(offset, OPND_LEFT);
    if (VAR_B(item, VAR_FLAGS) & 2)
        EMIT_INSN_NODE_REG(kind, value, 0);
    else if (COP_B(offset, COP_OPCODE) == 0x14) {
        EMIT_INSN_NODE(0x67, value);
        EMIT_INSN_NO_OPERANDS((u16)SWAP_OPERAND_OPCODE((i16)kind));
        EMIT_INSN_NODE(0x6C, value);
    } else {
        EMIT_INSN_NODE((u16)SWAP_OPERAND_OPCODE((i16)kind), value);
        EMIT_INSN_NODE(OPERAND_KIND_OPCODE_DELTA(value) + 0x6C, value);
    }
}

/* removes those slots at function exit: one discard (90h) per slot, except that when mode
   says the function returns a floating value the first is 6Ch with the slot count
   (probably FSTP ST(count)), which moves the result into the deepest slot so it stays on
   top when the rest are dropped */
void EMIT_SAVED_REG_POPS(u16 mode)
{
    i16 count = 0;
    for (u16 bits = SAVED_REG_MASK; bits != 0; bits >>= 1)
        count += bits & 1;
    if (mode != 0 && count > 0) {
        EMIT_INSN_REG(0x6C, (u8)count);
        count--;
    }
    while (count != 0) {
        EMIT_INSN_NO_OPERANDS(0x8F);     /* 1.01: OPC_FSTP_ST0 is 8Fh (2.0: 90h) */
        count--;
    }
}

/* one FLDZ (8Ah) per bit of SAVED_REG_MASK, probably reserving 8087 stack slots at
   function entry */
void EMIT_SAVED_REG_PUSHES(void)
{
    for (u16 state = SAVED_REG_MASK; state != 0; state >>= 1)
        if (state & 1)
            EMIT_INSN_NO_OPERANDS(0x89 /* 1.01: OPC_FLDZ (2.0: 8Ah) */);
}
