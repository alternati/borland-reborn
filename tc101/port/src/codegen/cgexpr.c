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
   that 2.0's wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   GENERATE_INDIRECT_LOAD, RESULT_SETS_FLAGS (the same but for names and constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   DEFAULT_SEGMENT_NODE, GEN_DEREF_FAR_ADD_ASSIGN, SEGMENT_REGISTER_CODE (the same but for
   names and constants).

   1.01: OPC_COPY_W 97h, OPC_COPY_ANY_W 98h (2.0: 98h, 99h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "variadic.h"
#include "fields.h"
#include "token.h"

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

#define PAIR(low, high) ((u32)(u16)(low) | (u32)(u16)(high) << 16)

static u16 constant(u8 kind, u16 value) { return NEW_CONSTANT_NODE(kind, 0, value); }

/* non-zero when the instruction that computes signed or plain node node already leaves
   the zero flag matching its result, so no compare with 0 is needed: add or subtract (by
   1 as INC/DEC, 4), or, xor, the in-place forms (3 for += 1 and -= 1).  0 for unsigned
   kinds (EXPR_FLAGS 20h) */
u16 RESULT_SETS_FLAGS(u16 node)
{
    if (EXPR_FLAGS_AT(KIND(node)) & 0x20)
        return 0;
    u16 right;
    switch (OP(node)) {
    case 8:
    case 9:
        right = RIGHT(node);
        if (OP(right) == EOP_CONST && RIGHT(right) == 0 && LEFT(right) == 1)
            return 4;
        /* fall through */
    case 0x10:
    case 0x11:
        return 2;
    case 0x13:
    case 0x14:
        right = RIGHT(node);
        if (OP(right) == EOP_CONST && RIGHT(right) == 0 && LEFT(right) == 1)
            return 3;
        /* fall through */
    case 0x1A:
    case 0x1B:
    case 0x1C:
        return 1;
    }
    return 0;
}

/* reads the object node points to, given the address as offset op low and segment op high
   (0 for the default): one indirect op of the node's kind, or two (16h low word, 1Bh high
   word) for 32-bit values; a struct or union result is the address itself (with the
   segment its near pointer type implies, or offset 0 for a _seg pointer) */
u32 GENERATE_INDIRECT_LOAD(u16 node, u16 high, u16 low)
{
    switch (KIND(node)) {
    default:
        if (!high)
            high = DEFAULT_SEGMENT_NODE(node);
        return PAIR(NEW_CODE_NODE(CODE_OP_FOR_NODE(node), 0, low, high), 0);
    case 7: case 8: case 15: case 16: {
        if (!high)
            high = DEFAULT_SEGMENT_NODE(node);
        u16 result_high = NEW_CODE_NODE(0x1B, 0, low, high);
        u16 result_low = NEW_CODE_NODE(0x16, 0, low, high);
        return PAIR(result_low, result_high);
    }
    case 19: case 20: {
        u16 pointer = LEFT(node);
        if (KIND(pointer) == 13) {
            u16 flags = (u16)CALL_FAR(GET_TYPE_FLAGS_ALT_HOOK, A16(EXPR_W(pointer, EXPR_TYPE)));
            u16 reg = (u16)(i16)SEGMENT_REGISTER_CODE(flags);
            return PAIR(low, NEW_CODE_NODE(8, 0, reg, 0));
        }
        if (KIND(pointer) == 14)
            return PAIR(constant(10, 0), low);
        return PAIR(low, high);
    }
    }
}

/* for a dereference node through a near pointer whose type names a segment (type flags 1
   ES, 2 CS, 3 SS), a register op for that segment register; else 0 (the default DS) */
u16 DEFAULT_SEGMENT_NODE(u16 node)
{
    if (KIND(LEFT(node)) == 13) {
        u16 kind = (u16)CALL_FAR(GET_TYPE_FLAGS_ALT_HOOK, A16(EXPR_W(LEFT(node), EXPR_TYPE)));
        switch (kind) {
        case 2: return NEW_CODE_NODE(8, 0, 14, 0);
        case 3: return NEW_CODE_NODE(8, 0, 15, 0);
        case 1: return NEW_CODE_NODE(8, 0, 12, 0);
        }
    }
    return 0;
}

#define LO(v) ((u16)(v))

#define HI(v) ((u16)((v) >> 16))

/* for *(p += n) or *(p -= n) with a far pointer p, adds in place and returns a copy of
   p's new value as the address; returns low word 0 when node is not that shape (the high
   word is then left unset, as in the original, and not compared) */
u32 GEN_DEREF_FAR_ADD_ASSIGN(u16 node)
{
    if (KIND(node) != 15 || (OP(node) != 0x13 && OP(node) != 0x14)) {
        UNSET_RETURN(1u << R_DX);
        return 0;
    }
    u32 right = GENERATE_EXPRESSION(RIGHT(node), 1);
    u32 left = GENERATE_EXPRESSION(LEFT(node), 1);
    NEW_CODE_NODE(CODE_OP_FOR_NODE(node), 2, LO(left), LO(right));
    u16 high = NEW_CODE_NODE(0x97 /* 1.01: OPC_COPY_W (2.0: 98h) */, 0, HI(left), 0);
    u16 low = NEW_CODE_NODE(0x98 /* 1.01: OPC_COPY_ANY_W (2.0: 99h) */, 0, LO(left), 0);
    return PAIR(low, high);
}

/* the segment register a pointer of segment kind value (from the type flags) is relative
   to: 1 ES (12), 2 CS (14), 3 SS (15), 4 DS (13), else FFh */
i8 SEGMENT_REGISTER_CODE(u16 value)
{
    switch (value) {
    case 2: return 0x0E;
    case 4: return 0x0D;
    case 1: return 0x0C;
    case 3: return 0x0F;
    default: return (i8)0xFF;
    }
}
