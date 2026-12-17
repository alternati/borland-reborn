/* flowblk.c: from tc101/tcc/src/codegen/FLOWBLK.C (overlay ovr143): the flow graph the back
   end works on.  A function is a doubly linked list of flow blocks (FLOW_BLOCK_POOL_SEG, 2Eh
   bytes, fields CNODE_*; list in CODE_BLOCK_LIST_HEAD/TAIL, links CNODE_NEXT/CNODE_PREV).  A
   code block (kind 0) owns a run of code ops (CNODE_FIRST_OP, CNODE_OP_COUNT: ops are numbered
   in creation order, so a block records CODE_OP_NEXT_INDEX before and after generating its
   expression) and may end in a jump (CNODE_JUMP_KIND: 0 none, 1 always, 0Ah jump if zero, 0Bh
   if not zero, other conditions from EMIT_COMPARE; CNODE_TARGET the target block).  Other
   kinds: 1 scope entry and 2 scope exit, 3 label (an empty target), 4 switch, 5 inline
   assembler.  The statement layer calls the NEW_* builders here and links their results with
   APPEND_BLOCK_CHAIN, SPLICE_BLOCK_CHAIN and JOIN_BLOCK_CHAINS; JOIN_BLOCK_CHAINS merges a
   code block into the one before it when nothing separates them.  When a chain enters the list
   its loop weight is set and its variables' access flags are recorded (MARK_VARIABLE_ACCESS).
   Conditions become jumps through EMIT_COND_JUMP_TRUE/FALSE, which split && and || into
   several blocks.  LABEL_REGISTER_NEED labels an expression tree with the registers each node
   needs before it is generated.  When source debugging, line numbers or assembler output are
   on, each new block starts with line-mark ops (op 1, COP_FLAGS 40h) for the statement's
   location (file, line) and the current token's location (token_file, token_line).

   Carried from bc20/port/src/codegen/flowblk.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): INVERT_COMPARE_OP, MIRROR_COMPARE_OP (the source the same);
   JOIN_BLOCK_CHAINS, NEW_BLOCK, NEW_SCOPE_ENTER_BLOCK (the source the same but for names and
   constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"

/* a zeroed flow block (kind 0) whose op run starts at the next op number, with no code
   fragment yet (CNODE_FRAGMENT FFFFh) */
u16 NEW_BLOCK(void)
{
    u16 node = POOL_ALLOC_REUSE(FLOW_BLOCK_POOL_SEG_P, 0x2E);
    RTL_MEMSET(MK_FP(FLOW_BLOCK_POOL_SEG, node), 0, 0x2E);
    CNODE_W(node, CNODE_FIRST_OP) = CODE_OP_NEXT_INDEX;
    CNODE_W(node, CNODE_FRAGMENT) = 0xFFFF;
    return node;
}

/* the scope entry block for scope record value under the entry block node of the
   enclosing scope, linked as node's first child.  The first one becomes
   FUNCTION_OUTER_SCOPE_BLOCK; it becomes CURRENT_SCOPE_BLOCK */
u16 NEW_SCOPE_ENTER_BLOCK(u16 value, u16 node)
{
    u16 result = NEW_BLOCK();
    CNODE_W(result, CNODE_KIND) = 1;
    CNODE_W(result, CNODE_SCOPE_PARENT) = node;
    if (CNODE_W(node, CNODE_SCOPE_CHILD) != 0)
        CNODE_W(result, CNODE_SCOPE_SIBLING) = CNODE_W(node, CNODE_SCOPE_CHILD);
    CNODE_W(node, CNODE_SCOPE_CHILD) = result;
    CNODE_W(result, CNODE_SCOPE_INFO) = value;
    CNODE_W(result, CNODE_SCOPE_REG_MASK) = 0;
    if (FUNCTION_OUTER_SCOPE_BLOCK == 0)
        FUNCTION_OUTER_SCOPE_BLOCK = result;
    CURRENT_SCOPE_BLOCK = result;
    return result;
}

/* appends the chain second after the last block of the chain containing first.  While
   both ends are plain code blocks and the first does not jump, they are merged: an empty
   block just hands over its jump, and a block whose ops directly follow the previous
   block's ops extends it; merged blocks are freed */
void JOIN_BLOCK_CHAINS(u16 first, u16 second)
{
    u16 destination = first, source = second;
    if (!source)
        return;
    while (CNODE_W(destination, CNODE_NEXT))
        destination = CNODE_W(destination, CNODE_NEXT);
    while (source) {
        if (CNODE_W(destination, CNODE_KIND) != 0 || CNODE_W(source, CNODE_KIND) != 0 ||
            CNODE_W(destination, CNODE_JUMP_KIND) != 0 ||
            (CNODE_W(source, CNODE_OP_COUNT) != 0 &&
             CNODE_W(destination, CNODE_FIRST_OP) + CNODE_W(destination, CNODE_OP_COUNT) !=
                 CNODE_W(source, CNODE_FIRST_OP))) {
            CNODE_W(source, CNODE_PREV) = destination;
            break;
        }
        if (CNODE_W(source, CNODE_OP_COUNT) != 0)
            CNODE_W(destination, CNODE_OP_COUNT) += CNODE_W(source, CNODE_OP_COUNT);
        CNODE_W(destination, CNODE_JUMP_KIND) = CNODE_W(source, CNODE_JUMP_KIND);
        CNODE_W(destination, CNODE_TARGET) = CNODE_W(source, CNODE_TARGET);
        CNODE_W(destination, CNODE_FLAGS) |= CNODE_W(source, CNODE_FLAGS);
        u16 next = CNODE_W(source, CNODE_NEXT);
        POOL_FREE_ITEM(FLOW_BLOCK_POOL_SEG_P, source);
        source = next;
    }
    CNODE_W(destination, CNODE_NEXT) = source;
}

/* the comparison operator with the opposite result (== for !=) */
u16 INVERT_COMPARE_OP(u16 index)
{
    return INVERT_COMPARE_TABLE_AT(index);
}

/* the comparison operator for swapped operands (> for <) */
u16 MIRROR_COMPARE_OP(u16 index)
{
    return MIRROR_COMPARE_TABLE_AT(index);
}
