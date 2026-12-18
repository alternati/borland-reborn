/* cgexpr.c: from tc101/tcc/src/codegen/CGEXPR.C (overlay ovr145): the entry to expression code
   generation.  GENERATE_EXPRESSION turns an analysed expression tree (EXPR_POOL_SEG nodes,
   after LABEL_REGISTER_NEED has filled the register-need byte) into code ops for the current
   flow block and returns the result as an op pair packed in a long (low word: the op holding
   the value or its low word; high word: the op holding the high word or segment, 0 if none).
   It handles the shapes that need special code itself (comma lists, dereferences, struct and
   bit-field assignment, address-of, x++/x--, long division and shifts, comparisons and ?: as
   values, calls) and sends everything else to GENERATE_OPERATOR.  mode 0 means the value is
   not needed (expression statement), 1 that it is.  The file also has the condition code used
   by FLOWBLK.C's EMIT_COND_JUMP_*: EMIT_COMPARE (a comparison that ends the current block with
   a conditional jump, long comparisons split over several blocks) and EMIT_TEST_ZERO; the
   function-entry stack check; struct pushes and copies through run-time helpers; and loads
   through pointers.  Jump kinds set here (CNODE_JUMP_KIND): 1 always, 3 signed greater, 5
   unsigned above, 0Ah equal, 0Bh not equal, 12-19 jump on a CPU flag, probably.  Probable op
   meanings: 80h/81h CMP byte/word, 85h/86h TEST byte/word, 4Dh OR word, B5h/B6h load DX:AX /
   CX:BX, B4h a value for the 8087, BEh a far address for a helper, C2h/C3h a helper's result
   in AX/DX.  The original checks the stack at the top of GENERATE_EXPRESSION (MSG_OUT_MEMORY
   below SP 8F0Ch, since the generator is deeply recursive); STACK_CHECK does the same with the
   native build's model of that stack (native/stack.c).

   Carried from bc20/port/src/codegen/cgexpr.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): NARROW_STRUCT_TO_SCALAR (the source the same but for names and
   constants); IS_IMMEDIATE_OPERAND, SET_BLOCK_JUMP (1.01's source naming fields and constants
   that 2.0's wrote as offsets and numbers); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "variadic.h"

#define OP(n) EXPR_W((n), EXPR_OP)
#define KIND(n) EXPR_W((n), EXPR_KIND)
#define LEFT(n) EXPR_W((n), EXPR_LEFT)
#define RIGHT(n) EXPR_W((n), EXPR_RIGHT)

static u16 size_of_type(u16 type) { return (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(type)); }

/* retypes struct node node of 1, 2 or 4 bytes as unsigned char, unsigned int or unsigned
   long, and does the same through struct assignments (op 34h becomes plain assignment
   12h) to both sides */
void NARROW_STRUCT_TO_SCALAR(u16 node)
{
    u16 size = size_of_type(EXPR_W(node, EXPR_TYPE));
    u8 kind;
    if (size == 1)
        kind = 2;
    else if (size == 2)
        kind = 6;
    else if (size == 4)
        kind = 8;
    else
        return;
    u16 type = (u16)CALL_FAR(MODE_HOOK, A16(kind));
    EXPR_W(node, EXPR_TYPE) = type;
    KIND(node) = kind;
    if (OP(node) == 0x34)
        OP(node) = 0x12;
    if (OP(node) == 0x12) {
        NARROW_STRUCT_TO_SCALAR(LEFT(node));
        NARROW_STRUCT_TO_SCALAR(RIGHT(node));
    }
}

static void close_ops(u16 block)
{
    CNODE_W(block, CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(block, CNODE_FIRST_OP);
}

/* closes CURRENT_CODE_BLOCK's op run with jump kind kind to block target; returns the
   block */
u16 SET_BLOCK_JUMP(u16 kind, u16 target)
{
    u16 block = CURRENT_CODE_BLOCK;
    close_ops(block);
    CNODE_W(block, CNODE_JUMP_KIND) = kind;
    CNODE_W(block, CNODE_TARGET) = target;
    return CURRENT_CODE_BLOCK;
}

/* looking through casts, 1 for a constant, 3 for the address of a symbol, else 0 */
i16 IS_IMMEDIATE_OPERAND(u16 value)
{
    while (OP(value) == 0x35)
        value = LEFT(value);
    if (OP(value) == EOP_CONST)
        return 1;
    if (OP(value) != EOP_ADDR)
        return 0;
    if (OP(LEFT(value)) == 1)
        return 3;
    return 0;
}
