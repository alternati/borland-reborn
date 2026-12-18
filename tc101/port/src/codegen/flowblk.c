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
   constants); APPEND_BLOCK_CHAIN, EMIT_COND_JUMP_FALSE, EMIT_COND_JUMP_TRUE, NEW_LABEL,
   NEW_SCOPE_EXIT_BLOCK, SET_SWITCH_BLOCK_INFO (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   FINISH_FUNCTION_BLOCKS (the source the same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   INIT_FUNCTION_STATE (the same but for names and constants); SPLICE_BLOCK_CHAIN (the
   source the same).

   1.01: INIT_FUNCTION_STATE clears 22h bytes from CODEGEN_FUNCTION_SYMBOL on (2.0: 21h). */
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

/* the op count of block: the ops made since its first */
static void close_ops(u16 block)
{
    CNODE_W(block, CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(block, CNODE_FIRST_OP);
}

/* the scope exit block (kind 2) for scope entry block entry, returning to the enclosing
   scope */
u16 NEW_SCOPE_EXIT_BLOCK(u16 entry)
{
    u16 result = NEW_BLOCK();
    CNODE_W(result, CNODE_KIND) = 2;
    CNODE_W(result, CNODE_SCOPE_ENTRY) = entry;
    CURRENT_SCOPE_BLOCK = CNODE_W(entry, CNODE_SCOPE_PARENT);
    return result;
}

/* finds the first switch block from start along CNODE_NEXT and sets its default target
   (CNODE_TARGET, with jump kind 1) and its case list */
void SET_SWITCH_BLOCK_INFO(u16 start, u16 target, u16 cases)
{
    u16 node = start;
    while (CNODE_W(node, CNODE_KIND) != 4)
        node = CNODE_W(node, CNODE_NEXT);
    CNODE_W(node, CNODE_TARGET) = target;
    CNODE_W(node, CNODE_JUMP_KIND) = 1;
    CNODE_W(node, CNODE_CASE_LIST) = cases;
}

/* an empty label block (kind 3), a jump target */
u16 NEW_LABEL(void)
{
    u16 value = NEW_BLOCK();
    CNODE_W(value, CNODE_KIND) = 3;
    return value;
}

/* appends the chain containing block chain (rewound to its first block) to the end of the
   function's list, merging where possible, and gives the appended blocks loop weight
   weight.  The first parameter is not used.  Appending the outermost scope's entry block
   (kind 1 with no parent) also emits the stack check */
void APPEND_BLOCK_CHAIN(u16 unused, u16 chain, u16 weight)
{
    (void)unused;
    if (chain == 0)
        return;
    while (CNODE_W(chain, CNODE_PREV) != 0)
        chain = CNODE_W(chain, CNODE_PREV);
    MARK_VARIABLE_ACCESS(chain);
    CNODE_W(chain, CNODE_LOOP_WEIGHT) = weight;
    if (CODE_BLOCK_LIST_HEAD != 0)
        JOIN_BLOCK_CHAINS(CODE_BLOCK_LIST_TAIL, chain);
    else {
        CODE_BLOCK_LIST_HEAD = chain;
        CODE_BLOCK_LIST_TAIL = chain;
    }
    while (CNODE_W(CODE_BLOCK_LIST_TAIL, CNODE_NEXT) != 0) {
        CODE_BLOCK_LIST_TAIL = CNODE_W(CODE_BLOCK_LIST_TAIL, CNODE_NEXT);
        CNODE_W(CODE_BLOCK_LIST_TAIL, CNODE_LOOP_WEIGHT) = weight;
    }
    if (CNODE_W(chain, CNODE_KIND) == 1 && CNODE_W(chain, CNODE_SCOPE_PARENT) == 0)
        EMIT_STACK_CHECK();
}

/* ends block with a jump of kind (0 none) to target */
static u16 end_block(u16 block, u16 kind, u16 target)
{
    close_ops(block);
    CNODE_W(block, CNODE_JUMP_KIND) = kind;
    if (kind)
        CNODE_W(block, CNODE_TARGET) = target;
    return block;
}

/* expr compared with 0 of its own type, as a != node */
static u16 compare_with_zero(u16 expr)
{
    u16 type = (u16)CALL_FAR(MODE_HOOK, A16(5));
    u16 zero = (u16)CALL_FAR(NEW_CONST_NODE_HOOK, A16(EXPR_W(expr, EXPR_TYPE)), A16(0), A16(0));
    return (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(0x1E), A16(type), A16(expr), A16(zero));
}

/* ends CURRENT_CODE_BLOCK with code for: jump to block target if expression expr is true,
   and returns the first block made.  Constants decide at compile time; &x is always true;
   !x becomes jump if x is false; a && b skips over the test of b when a is false; a || b
   tests both; comparisons go to EMIT_COMPARE; integer values are compared with 0, others
   tested by EMIT_TEST_ZERO and jump kind 0Bh */
u16 EMIT_COND_JUMP_TRUE(u16 expr, u16 target)
{
    u16 current = CURRENT_CODE_BLOCK;
    switch (EXPR_I(expr, EXPR_OP)) {
    case 2:
        if (EXPR_L(expr, EXPR_LEFT))
            return end_block(current, 1, target);
        return end_block(current, 0, 0);
    case 0x32:
        return end_block(current, 1, target);
    case 0x30:
        return EMIT_COND_JUMP_FALSE(EXPR_W(expr, EXPR_LEFT), target);
    case 0x27: {
        u16 skip = NEW_LABEL();
        EMIT_COND_JUMP_FALSE(EXPR_W(expr, EXPR_LEFT), skip);
        CURRENT_CODE_BLOCK = NEW_BLOCK();
        u16 result = EMIT_COND_JUMP_TRUE(EXPR_W(expr, EXPR_RIGHT), target);
        JOIN_BLOCK_CHAINS(result, skip);
        JOIN_BLOCK_CHAINS(current, result);
        return current;
    }
    case 0x28: {
        EMIT_COND_JUMP_TRUE(EXPR_W(expr, EXPR_LEFT), target);
        CURRENT_CODE_BLOCK = NEW_BLOCK();
        u16 result = EMIT_COND_JUMP_TRUE(EXPR_W(expr, EXPR_RIGHT), target);
        JOIN_BLOCK_CHAINS(current, result);
        return current;
    }
    case 0x1D: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22:
        break;
    default:
        if (EXPR_I(expr, EXPR_KIND) <= 6) {
            expr = compare_with_zero(expr);
            break;
        }
        EMIT_TEST_ZERO(expr);
        end_block(CURRENT_CODE_BLOCK, 0x0B, target);
        return current;
    }
    EMIT_COMPARE(expr, target);
    return current;
}

/* the same for jump if false: && and || change roles, a comparison is inverted and handed
   to EMIT_COND_JUMP_TRUE, and a plain test jumps with kind 0Ah */
u16 EMIT_COND_JUMP_FALSE(u16 expr, u16 target)
{
    u16 current = CURRENT_CODE_BLOCK;
    switch (EXPR_I(expr, EXPR_OP)) {
    case 2:
        if (EXPR_L(expr, EXPR_LEFT))
            return end_block(current, 0, 0);
        return end_block(current, 1, target);
    case 0x32:
        return end_block(current, 0, 0);
    case 0x30:
        return EMIT_COND_JUMP_TRUE(EXPR_W(expr, EXPR_LEFT), target);
    case 0x28: {
        u16 skip = NEW_LABEL();
        EMIT_COND_JUMP_TRUE(EXPR_W(expr, EXPR_LEFT), skip);
        CURRENT_CODE_BLOCK = NEW_BLOCK();
        u16 result = EMIT_COND_JUMP_FALSE(EXPR_W(expr, EXPR_RIGHT), target);
        JOIN_BLOCK_CHAINS(result, skip);
        JOIN_BLOCK_CHAINS(current, result);
        return current;
    }
    case 0x27: {
        EMIT_COND_JUMP_FALSE(EXPR_W(expr, EXPR_LEFT), target);
        CURRENT_CODE_BLOCK = NEW_BLOCK();
        u16 result = EMIT_COND_JUMP_FALSE(EXPR_W(expr, EXPR_RIGHT), target);
        JOIN_BLOCK_CHAINS(current, result);
        return current;
    }
    case 0x1D: case 0x1E: case 0x1F: case 0x20: case 0x21: case 0x22:
        break;
    default:
        if (EXPR_I(expr, EXPR_KIND) <= 6) {
            expr = compare_with_zero(expr);
            break;
        }
        EMIT_TEST_ZERO(expr);
        end_block(CURRENT_CODE_BLOCK, 0x0A, target);
        return current;
    }
    u16 op = INVERT_COMPARE_OP(EXPR_W(expr, EXPR_OP));
    EXPR_W(expr, EXPR_OP) = op;
    return EMIT_COND_JUMP_TRUE(expr, target);
}

#define ERROR_COUNT W(ERROR_COUNT_P)

/* ends the function: appends FUNCTION_RETURN_LABEL, generates the code when there were no
   errors (with segment:offset the closing source position), records the lowest free heap
   seen in MIN_FREE_HEAP and empties the code-op, operand, code-node and case pools.  The
   first parameter is not used */
void FINISH_FUNCTION_BLOCKS(u16 unused, u16 position_high, u16 position_low)
{
    (void)unused;
    APPEND_BLOCK_CHAIN(0, FUNCTION_RETURN_LABEL, 1);
    if (ERROR_COUNT == 0)
        GENERATE_FUNCTION_CODE(MK_FP(position_high, position_low));
    i32 value = HEAP_SPACE_BELOW_LIMIT() - HEAP_RESERVE_BYTES;
    if (value < MIN_FREE_HEAP)
        MIN_FREE_HEAP = value;
    CODE_OP_POOL_USED = 0;
    CODE_OP_POOL_UNIT = 4;
    CODE_OPERAND_POOL_USED = 0;
    CODE_OPERAND_POOL_UNIT = 4;
    CODE_NODE_POOL_USED = 0;
    CODE_NODE_POOL_UNIT = 2;
    CASE_ENTRY_POOL_USED = 0;
    CASE_ENTRY_POOL_UNIT = 2;
}

/* starts a new function for the back end: clears the per-function globals from
   CODEGEN_FUNCTION_SYMBOL up to CODEGEN_FUNCTION_FLAGS (21h bytes at DS:86D4), counts
   FUNCTION_SERIAL, stores the function's symbol, return type, parameters, calling
   convention, flags, code segment and source position, makes FUNCTION_RETURN_LABEL,
   restarts op numbering at 1 and clears the register masks.  Always returns 1 */
u16 INIT_FUNCTION_STATE(u16 symbol, u16 return_type, u16 params, u8 call_conv, u8 flags,
                        u16 segment, u16 file, u16 line, u16 position_high, u16 position_low)
{
    RTL_MEMSET(CODEGEN_FUNCTION_SYMBOL_P, 0, 0x22 /* 1.01 (2.0: 21h) */);
    FUNCTION_SERIAL++;
    CODEGEN_FUNCTION_SYMBOL = symbol;
    CODEGEN_RETURN_TYPE = return_type;
    CODEGEN_PARAM_LIST = params;
    CODEGEN_CALL_CONV = call_conv;
    CODEGEN_FUNCTION_FLAGS = flags;
    FUNCTION_CODE_SEGMENT = segment;
    FUNCTION_SOURCE_FILE = file;
    FUNCTION_START_LINE = line;
    FUNCTION_SOURCE_POS_HIGH = position_high;
    FUNCTION_SOURCE_POS_LOW = position_low;
    u16 label = NEW_LABEL();
    FUNCTION_RETURN_LABEL = label;
    CODE_OP_NEXT_INDEX = 1;
    CODEGEN_USED_REG_MASK = 0;
    FUNCTION_CLAIMED_REG_MASK = 0;
    return 1;
}

/* inserts the block chain chain after block after (at the list head when after is 0),
   giving its blocks loop weight weight and recording their variable accesses */
void SPLICE_BLOCK_CHAIN(u16 after, u16 chain, u16 weight)
{
    if (chain == 0)
        return;
    MARK_VARIABLE_ACCESS(chain);
    CNODE_W(chain, CNODE_LOOP_WEIGHT) = weight;
    CNODE_W(chain, CNODE_PREV) = after;
    u16 previous;
    if (after == 0) {
        previous = CODE_BLOCK_LIST_HEAD;
        CODE_BLOCK_LIST_HEAD = chain;
    } else {
        previous = CNODE_W(after, CNODE_NEXT);
        CNODE_W(after, CNODE_NEXT) = chain;
    }
    while (CNODE_W(chain, CNODE_NEXT) != 0) {
        chain = CNODE_W(chain, CNODE_NEXT);
        CNODE_W(chain, CNODE_LOOP_WEIGHT) = weight;
    }
    CNODE_W(chain, CNODE_NEXT) = previous;
    CNODE_W(previous, CNODE_PREV) = chain;
}
