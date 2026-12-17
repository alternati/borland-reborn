/* jumpopt.c: from tc101/tcc/src/codegen/JUMPOPT.C (overlay ovr167): jump optimisation on the
   flow-block list, run first when OPTIMIZE_ENABLED is set, before any code is laid out.
   RESOLVE_JUMP_TARGETS points every jump and case at the block that really holds code,
   counting references in CNODE_JUMP_REFS, and removes the label blocks.  OPTIMIZE_JUMPS then
   repeats, until JUMP_OPT_CHANGED stays 0: jumps to blocks that only jump are sent straight to
   the final target; unreachable blocks after an unconditional jump are unlinked; a jump to the
   next block is dropped; a block that falls into an empty unconditional jump takes that jump
   over; a target reached only by one jump is moved right after it; "conditional jump over an
   unconditional jump" becomes one inverted conditional jump; switch cases that go to the
   default are removed.  Blocks with CNODE_FLAGS 100h (jump fixed) keep their jump.  Scope
   entry and exit blocks (kinds 1 and 2) are skipped over when looking for the next or previous
   block of code.

   Carried from bc20/port/src/codegen/jumpopt.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): UNLINK_NODE (the source the same); the file's other functions are not
   translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"

#define JUMP_OPT_CHANGED W(JUMP_OPT_CHANGED_P)

/* takes block value out of the function's list (fixing the head and tail) and, if it was a
   jump-only block, drops its reference on its target.  The block is not freed */
void UNLINK_NODE(u16 value)
{
    if (value == CODE_BLOCK_LIST_HEAD)
        CODE_BLOCK_LIST_HEAD = CNODE_W(value, CNODE_NEXT);
    if (value == CODE_BLOCK_LIST_TAIL)
        CODE_BLOCK_LIST_TAIL = CNODE_W(value, CNODE_PREV);
    if (IS_JUMP_ONLY_BLOCK(value))
        DROP_TARGET_REF(value);
    if (CNODE_W(value, CNODE_PREV) != 0)
        CNODE_W(CNODE_W(value, CNODE_PREV), CNODE_NEXT) = CNODE_W(value, CNODE_NEXT);
    if (CNODE_W(value, CNODE_NEXT) != 0)
        CNODE_W(CNODE_W(value, CNODE_NEXT), CNODE_PREV) = CNODE_W(value, CNODE_PREV);
    JUMP_OPT_CHANGED = 1;
}
