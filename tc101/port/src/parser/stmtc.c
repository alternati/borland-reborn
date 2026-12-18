/* stmtc.c: from tc101/tcc/src/parser/STMTC.C (overlay ovr129): the statement parser of the C
   front end (the one COMPILE_C_SOURCE runs for .c files; C++ has its own in STMTCPP.C).  It
   reads tokens straight from the lexer (next_token: LEX_NEXT_TOKEN, or the one token pushed
   back with TOKEN_PUSHED_BACK); the code is in TOKEN_TYPE and an identifier's name or a
   constant's value in TOKEN_CONST_VALUE.  Statements are not built into a tree: each one
   becomes flow blocks appended at once to the function's block chain (APPEND_BLOCK_CHAIN(
   BCC_TREE_SPECIAL, block, LOOP_BLOCK_WEIGHT)): labels, expression blocks, conditional
   branches, jumps, switch and return blocks.  LOOP_BLOCK_WEIGHT triples inside each loop when
   optimising for speed.

   Each PARSE_STATEMENT_C call gets *flag, whether the point before the statement can be
   reached; it is updated for the point after it, and a statement where it is 0 gets the
   "unreachable code" warning.  Loops and switches keep their break and continue labels in a
   loop context (14 bytes: far pointers to the enclosing loop and switch contexts, break label,
   continue label, kind byte, broken byte) on the original's stack, linked through
   CURRENT_LOOP_CONTEXT and CURRENT_SWITCH_CONTEXT; here it lives in the scratch area, as does
   PARSE_BLOCK_BODY's reachability flag.  case values are kept sorted in SWITCH_CASE_LIST.  The
   last two functions walk finished expression trees to warn about expressions without effect
   and to mark variables used or assigned.

   The original passes an unset local (line3) to NEW_BRANCH_BLOCK for a for loop whose test
   starts on the line of its initialisation; the replay is told so (UNSET_ARGS).

   Carried from bc20/port/src/parser/stmtc.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BRANCH_IF_FALSE, BRANCH_IF_TRUE, EMIT_JUMP, ENTER_LOOP_WEIGHT,
   LEAVE_LOOP_WEIGHT (the source the same); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   WARN_IF_UNREACHABLE (the source the same); CHECK_EXPRESSION_EFFECT,
   MARK_SYMBOLS_REFERENCED (the same but for names and constants).

   1.01: MARK_SYMBOLS_REFERENCED decays an array through the C layout's fields,
   TYPE_C_ELEMENT and TYPE_C_KIND; bc20/port's TYPE_TARGET and TYPE_KIND are the C++
   record's in 1.01's fields.h (8, 2).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   COPY_STRUCT_RETURN (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
#define LOOP_BLOCK_WEIGHT SW(LOOP_BLOCK_WEIGHT_P)
#define OPTION_OPTIMIZE_SPEED B(OPTION_OPTIMIZE_SPEED_P)
#define BCC_TREE_SPECIAL W(BCC_TREE_SPECIAL_P)

static void append(u16 block)
{
    APPEND_BLOCK_CHAIN(BCC_TREE_SPECIAL, block, (u16)LOOP_BLOCK_WEIGHT);
}

/* entering a loop body: triples the block weight (when optimising for speed, up to a
   limit) */
void ENTER_LOOP_WEIGHT(void)
{
    if (OPTION_OPTIMIZE_SPEED != 0 && LOOP_BLOCK_WEIGHT <= 8191)
        LOOP_BLOCK_WEIGHT *= 3;
}

/* leaving a loop body: undoes ENTER_LOOP_WEIGHT */
void LEAVE_LOOP_WEIGHT(void)
{
    if (LOOP_BLOCK_WEIGHT > 1)
        LOOP_BLOCK_WEIGHT /= 3;
}

/* code that goes to label first when the condition node is false: nothing if it is always
   true, a jump if always false, else a branch block.  second to fifth are the file and
   line positions of the start and end of the condition.  Returns the classification */
i16 BRANCH_IF_FALSE(u16 node, u16 first, u16 second, u16 third, u16 fourth, u16 fifth)
{
    node = STBIN3(node);
    node = FOLD_EXPRESSION(node);
    i16 classification = CLASSIFY_CONDITION(node);
    MARK_SYMBOLS_REFERENCED(node);
    if (classification < 0)
        EMIT_JUMP(first, second, third, fourth, fifth);
    else if (classification == 0) {
        u16 temporary = NEW_BRANCH_BLOCK(0, node, first, second, third, fourth, fifth);
        append(temporary);
    }
    return classification;
}

/* the same, going to label first when the condition is true */
i16 BRANCH_IF_TRUE(u16 node, u16 first, u16 second, u16 third, u16 fourth, u16 fifth)
{
    node = STBIN3(node);
    node = FOLD_EXPRESSION(node);
    i16 classification = CLASSIFY_CONDITION(node);
    if (classification > 0)
        EMIT_JUMP(first, second, third, fourth, fifth);
    else if (classification == 0) {
        u16 temporary = NEW_BRANCH_BLOCK(1, node, first, second, third, fourth, fifth);
        append(temporary);
    }
    return classification;
}

/* a jump to label first (second to fifth: source positions) */
void EMIT_JUMP(u16 first, u16 second, u16 third, u16 fourth, u16 fifth)
{
    u16 chain = BCC_TREE_SPECIAL;                   /* pascal: read before the call */
    u16 block = NEW_JUMP_BLOCK(first, second, third, fourth, fifth);
    APPEND_BLOCK_CHAIN(chain, block, (u16)LOOP_BLOCK_WEIGHT);
}


/* an expression used as a statement.  Warns "code has no effect" for an operator without
   side effects (EXPR_OP_HAS_EFFECT) whose value is not void, looking into comma and ?:
   operands.  As the value is discarded, x++ and x-- become x += and x -= (the step amount
   is in the node already).  Then marks the symbols used */
void CHECK_EXPRESSION_EFFECT(u16 node)
{
    u16 child;
    if (node == 0)
        return;
    if (EXPR_W(node, EXPR_KIND) == TK_UNDEFINED)
        return;
    if (EXPR_W(node, EXPR_OP) == EOP_COMMA) {
        CHECK_EXPRESSION_EFFECT(EXPR_W(node, EXPR_LEFT));
        CHECK_EXPRESSION_EFFECT(EXPR_W(node, EXPR_RIGHT));
    } else if (EXPR_W(node, EXPR_OP) == EOP_QUESTION) {
        if (EXPR_W(node, EXPR_RIGHT) == 0)
            return;
        child = EXPR_W(EXPR_W(node, EXPR_RIGHT), EXPR_LEFT);
        if (EXPR_W(child, EXPR_OP) == 0x35 && EXPR_W(child, EXPR_KIND) != TK_VOID)
            child = EXPR_W(child, EXPR_LEFT);
        CHECK_EXPRESSION_EFFECT(child);
        child = EXPR_W(EXPR_W(node, EXPR_RIGHT), EXPR_RIGHT);
        if (EXPR_W(child, EXPR_OP) == 0x35 && EXPR_W(child, EXPR_KIND) != TK_VOID)
            child = EXPR_W(child, EXPR_LEFT);
        CHECK_EXPRESSION_EFFECT(child);
        MARK_SYMBOLS_REFERENCED(EXPR_W(node, EXPR_LEFT));
    } else {
        if (EXPR_W(node, EXPR_OP) == EOP_POSTINC)
            EXPR_W(node, EXPR_OP) = EOP_ADD_ASSIGN;
        else if (EXPR_W(node, EXPR_OP) == EOP_POSTDEC)
            EXPR_W(node, EXPR_OP) = EOP_SUB_ASSIGN;
        else {
            if (EXPR_W(node, EXPR_OP) == 5 && CSYM_W(EXPR_W(node, EXPR_LEFT), CSYM_NAME) == 0)
                return;
            if (EXPR_W(node, EXPR_KIND) != TK_VOID && !EXPR_OP_HAS_EFFECT_AT(EXPR_W(node, EXPR_OP)))
                REPORT_WARNING(MSG_CODE_HAS_NO_EFFECT);
        }
        MARK_SYMBOLS_REFERENCED(node);
    }
}

/* walks an expression and sets the C symbol flags of the variables in it: 80h used, 40h
   assigned, 100h address taken.  A local read before anything was assigned to it gets the
   "possibly used before definition" warning.  Operators 5 and 6 are local and register
   variable nodes, 1 other symbols, 33h a field selection that is looked through.  Taking
   the address of an array also changes that node's type to the element type */
void MARK_SYMBOLS_REFERENCED(u16 input)
{
    u16 child, node = input;
    for (;;) {
        if (!node)
            return;
        if (EXPR_I(node, EXPR_KIND) == TK_UNDEFINED)
            return;
        switch (EXPR_I(node, EXPR_OP)) {
        case 5:
        case 6:
            if (!(CSYM_W(EXPR_I(node, EXPR_LEFT), CSYM_FLAGS) & 0x40))
                WARN_USE_BEFORE_ASSIGN(EXPR_I(node, EXPR_LEFT));
            /* fall through */
        case 1:
            CSYM_W(EXPR_I(node, EXPR_LEFT), CSYM_FLAGS) |= 0x80;
            return;
        case EOP_ASSIGN:
            if (EXPR_I(node, EXPR_RIGHT))
                MARK_SYMBOLS_REFERENCED(EXPR_I(node, EXPR_RIGHT));
            child = EXPR_I(node, EXPR_LEFT);
            if (EXPR_I(child, EXPR_OP) == 0x33)
                child = EXPR_I(child, EXPR_LEFT);
            if (EXPR_I(child, EXPR_OP) == 1) {
                CSYM_W(EXPR_I(child, EXPR_LEFT), CSYM_FLAGS) |= 0xC0;
                return;
            }
            if (EXPR_I(child, EXPR_OP) == 6 || EXPR_I(child, EXPR_OP) == 5) {
                CSYM_W(EXPR_I(child, EXPR_LEFT), CSYM_FLAGS) |= 0x40;
                return;
            }
            node = child;
            continue;
        case EOP_COMMA:
            CHECK_EXPRESSION_EFFECT(EXPR_I(node, EXPR_LEFT));
            node = EXPR_I(node, EXPR_RIGHT);
            continue;
        case 0x33:
            node = EXPR_I(node, EXPR_LEFT);
            continue;
        case EOP_ADDR:
            child = EXPR_I(node, EXPR_LEFT);
            if (EXPR_I(child, EXPR_OP) == 1 || EXPR_I(child, EXPR_OP) == 6 || EXPR_I(child, EXPR_OP) == 5)
                CSYM_W(EXPR_I(child, EXPR_LEFT), CSYM_FLAGS) |= 0x1C0;
            if (EXPR_I(child, EXPR_KIND) == TK_ARRAY) {
                /* 1.01: the C layout's element word and kind byte (TYPE_C_ELEMENT, TYPE_C_KIND) */
                EXPR_I(child, EXPR_TYPE) = TYPE_W(EXPR_I(child, EXPR_TYPE), TYPE_C_ELEMENT);
                EXPR_I(child, EXPR_KIND) = TYPE_B(EXPR_I(child, EXPR_TYPE), TYPE_C_KIND);
            }
            /* fall through */
        default:
            if (EXPR_I(node, EXPR_LEFT))
                MARK_SYMBOLS_REFERENCED(EXPR_I(node, EXPR_LEFT));
            node = EXPR_I(node, EXPR_RIGHT);
            continue;
        case EOP_CONST:
        case 3:
        case 4:
        case 7:
            return;
        }
    }
}


/* "unreachable code" when the reachability flag is 0 */
void WARN_IF_UNREACHABLE(farptr value)
{
    if (W(value) == 0)
        REPORT_WARNING(MSG_UNREACHABLE_CODE);
}

/* for a function returning a struct whose size is not 1, 2 or 4: the return value
   becomes "*hidden = value, *hidden" through the hidden return pointer
   STRUCT_RETURN_PARAM, so the value is copied to the caller's buffer (operators 31h
   dereference, 12h assignment, 2Ah comma).  Smaller structs come back in registers */
u16 COPY_STRUCT_RETURN(u16 node)
{
    if (!node || !EXPR_W(node, EXPR_OP))
        return node;
    u16 kind = TYPE_W(CURRENT_FUNCTION_TYPE, TYPE_C_SIZE);
    if (kind == 1 || kind == 2 || kind == 4)
        return node;
    u16 result = (u16)CALL_FAR(NEW_SYMBOL_NODE_HOOK, A16(5), A16(CSYM_W(STRUCT_RETURN_PARAM, CSYM_TYPE)),
                               A16(STRUCT_RETURN_PARAM), A16(0), A16(0));
    result = (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(0x31), A16(CURRENT_FUNCTION_TYPE), A16(result), A16(0));
    node = (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(0x12), A16(CURRENT_FUNCTION_TYPE), A16(result), A16(node));
    result = (u16)CALL_FAR(NEW_SYMBOL_NODE_HOOK, A16(5), A16(CSYM_W(STRUCT_RETURN_PARAM, CSYM_TYPE)),
                           A16(STRUCT_RETURN_PARAM), A16(0), A16(0));
    result = (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(0x31), A16(CURRENT_FUNCTION_TYPE), A16(result), A16(0));
    node = (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(0x2A), A16(CURRENT_FUNCTION_TYPE), A16(node), A16(result));
    return node;
}
