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
   (tools/carrylist.py): HIGH_BIT_INDEX (the source the same); the file's other functions are
   not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

/* the number of the highest set bit of value (FFh for 0) */
u8 HIGH_BIT_INDEX(u16 value)
{
    u8 result = 0xFF;
    for (; value != 0; value >>= 1)
        result++;
    return result;
}
