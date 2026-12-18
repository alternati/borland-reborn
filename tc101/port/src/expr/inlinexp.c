/* inlinexp.c: from tc101/tcc/src/expr/INLINEXP.C (overlay ovr090): the expansion of calls to
   C++ inline functions (and compiler-made special members) into the calling expression.
   EXPAND_INLINE_CALL is reached from CHECK_CALL_ARGUMENTS.  The body was saved as tokens;
   REPLAY_FUNCTION_BODY seeks the token stream to it and parses it again with a statement
   parser that makes one expression of it: an expression statement becomes (void)e, a block a
   comma list, a declaration its initialisation, "return e" a cast of e to the return type (&e
   for a reference) after which the path is dead, "if" cond ? a : b (when only one branch
   returns, the statements after the if go into the other).  Then BIND_INLINE_PARAMETERS puts
   the call's arguments in for the parameters, directly (a copy) when used at most once or
   trivial, else through a temporary.  Constructors and destructors get extra work.
   INLINE_FUNCTION_STACK lists the functions being expanded, so that a recursive call stays a
   call.

   The statement context is a 6-byte structure passed by pointer (+0 returned: a return was
   seen on this path; +1 the return type; +3 returns a reference; +4 the conditionals that
   still need the code after them), and the binding table a 9Fh-byte one (17 entries of 9
   bytes: +0 name, +2 type, +4 value, +6 temporary, +8 by reference; +99h count, +9Bh setup
   list, +9Dh result), both in the scratch area.  The flags the PARSE_INLINE_* functions give
   mean "this part contains a return".

   PARSE_INLINE_STATEMENT returns an unset register for a stray "else" or a token that cannot
   start a statement; the port returns 0 there (README, decisions for the native build).
   SUBSTITUTE_PARAMETERS' "out of memory" stack check is STACK_CHECK (stack.h).

   Carried from bc20/port/src/expr/inlinexp.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): MAKE_RVALUE (the source the same); FIND_LVALUE_SYMBOL,
   FINISH_CONSTRUCTOR_BODY, SAVE_THIS_ARG_IN_TEMP (the source the same but for names and
   constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ASSIGNS_TO_THIS, EXPAND_FUNCTION_BODY, EXPAND_SPECIAL_MEMBER_BODY,
   PARSE_INLINE_STATEMENTS, SUBSTITUTE_PARAMETERS (the same but for names and constants).

   1.01: EXPAND_FUNCTION_BODY's "{ expected" is MSG_EXPECTED_216 (215 in 1.01; bc20/port
   wrote 2.0's D8h). SUBSTITUTE_PARAMETERS' stack check is TCC's (892Ch, stack.h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "token.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "stack.h"

#define OP(n) EXPR_W((n), EXPR_OP)
#define LEFT(n) EXPR_W((n), EXPR_LEFT)
#define RIGHT(n) EXPR_W((n), EXPR_RIGHT)
#define TYPE_OF(n) EXPR_W((n), EXPR_TYPE)

/* the symbol under an lvalue (the right side of commas, the left of everything else) */
u16 FIND_LVALUE_SYMBOL(u16 node)
{
    while (OP(node) != 1)
        node = OP(node) == EOP_COMMA ? RIGHT(node) : LEFT(node);
    return LEFT(node);
}

/* for a constructor that assigns to this: the call's object argument stored in a new
   temporary (CTOR_THIS_SYMBOL) and *(temp = arg, &this) passed instead, so that the caller
   sees the assignment */
u16 SAVE_THIS_ARG_IN_TEMP(u16 node)
{
    u16 type = TYPE_OF(RIGHT(RIGHT(node)));
    CTOR_THIS_SYMBOL = CREATE_LOCAL_TEMP(TYPE_OF(RIGHT(RIGHT(node))));
    u16 list = MAKE_BINARY_NODE(5, MAKE_SYMBOL_NODE(CTOR_THIS_SYMBOL), RIGHT(RIGHT(node)));
    list = JOIN_COMMA_EXPR(list, MAKE_ADDRESS_OF(BUILD_THIS_NODE(CTOR_THIS_SYMBOL)));
    u16 object = ANALYZE_AND_DECAY(MAKE_UNARY_NODE(0x18, list), 0);
    RIGHT(RIGHT(node)) = object;
    EXPR_W(RIGHT(RIGHT(node)), EXPR_TYPE) = type;
    return node;
}

/* an expanded constructor body *list completed: when the object argument is a null
   pointer (construct on the heap) the body runs only if BUILD_THIS_ALLOCATION succeeds;
   member initialisers go in front; the value of the whole is "this".  flag: the class
   probably assigns to this (TAG_CLASS_FLAGS 2) */
void FINISH_CONSTRUCTOR_BODY(u8 flag, farptr list, farptr call)
{
    u16 mark = scratch_mark();
    farptr changed = scratch_alloc(2);
    B(changed) = 0;
    u16 node = RIGHT(RIGHT(W(call)));
    if (OP(node) == 0x35) {
        u16 left = CHECK_NULL_CONSTANT(LEFT(node), changed);
        LEFT(node) = left;
    } else if (OP(node) == EOP_ADDR && OP(LEFT(node)) == EOP_DEREF) {
        u16 left = CHECK_NULL_CONSTANT(LEFT(LEFT(node)), changed);
        LEFT(LEFT(node)) = left;
    }
    u8 null_object = B(changed);
    scratch_release(mark);
    if (flag && ASSIGNS_TO_THIS(W(list)))
        W(call) = SAVE_THIS_ARG_IN_TEMP(W(call));
    else {
        if (null_object) {
            node = BUILD_THIS_ALLOCATION(CTOR_THIS_SYMBOL, CURRENT_CLASS_TYPE);
            W(list) = JOIN_COMMA_EXPR(MEMBER_INIT_EXPR, W(list));
            W(list) = MAKE_CONDITIONAL_NODE(0x6B, node, W(list), MAKE_INT_CONSTANT(INT_TYPE, 0));
        } else {
            W(list) = JOIN_COMMA_EXPR(MEMBER_INIT_EXPR, W(list));
            if (flag && ASSIGNS_TO_THIS(MEMBER_INIT_EXPR))
                W(call) = SAVE_THIS_ARG_IN_TEMP(W(call));
        }
        MEMBER_INIT_EXPR = 0;
    }
    W(list) = JOIN_COMMA_EXPR(W(list), BUILD_THIS_NODE(CTOR_THIS_SYMBOL));
}

/* the expanded body made no lvalue ("0," in front), so that the call cannot be assigned */
u16 MAKE_RVALUE(u16 list)
{
    if (IS_LVALUE(list))
        list = JOIN_COMMA_EXPR(MAKE_INT_CONSTANT(INT_TYPE, 0), list);
    return list;
}

#define LOOKAHEAD_KIND W(TOKEN_TYPE_P)

static u16 peek_kind(void)
{
    PEEK_TOKEN();
    return LOOKAHEAD_KIND;
}

/* statements and declarations up to the end of the block (while the token can start
   one, TYPE_FLAGS 108h) joined with commas; *flag set when one of them returns */
u16 PARSE_INLINE_STATEMENTS(farptr flag, farptr context)
{
    u16 list = 0;
    B(flag) = 0;
    while (TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x108) {
        u16 item;
        if (TOKEN_IS_TYPE_START_BODY(CURRENT_TOKEN_RECORD_P) && peek_kind() != 0x67 && peek_kind() != 1) {
            IN_ERROR_RECOVERY = 0;
            item = PARSE_DECLARATION(1);
        } else {
            u16 mark = scratch_mark();
            farptr sub = scratch_alloc(2);
            item = PARSE_INLINE_STATEMENT(sub, context);
            if (B(sub))
                B(flag) = 1;
            scratch_release(mark);
        }
        list = JOIN_COMMA_EXPR(list, item);
    }
    return list;
}

/* every parameter use in the body substituted; the targets of assignments, ++, -- and &
   through SUBSTITUTE_LVALUE_PARAM */
u16 SUBSTITUTE_PARAMETERS(u16 node, farptr map)
{
    STACK_CHECK(SUBSTITUTE_PARAMETERS);     /* if(_SP<0x892C) REPORT_FATAL(MSG_OUT_MEMORY): stack.h */
    if (!node || OP(node) == 0)
        return node;
    if (OP(node) == 1)
        return SUBSTITUTE_PARAMETER(node, map);
    if (EXPR_OP_FLAGS_AT(OP(node)) & 4)
        return node;
    u16 operand;
    if (OP(node) == EOP_INC || OP(node) == EOP_DEC ||
        (EXPR_I(node, EXPR_OP) >= EOP_ASSIGN && EXPR_I(node, EXPR_OP) <= EOP_XOR_ASSIGN))
        operand = SUBSTITUTE_LVALUE_PARAM(LEFT(node), map, 1);
    else if (OP(node) == EOP_ADDR && OP(LEFT(node)) == 1)
        operand = SUBSTITUTE_LVALUE_PARAM(LEFT(node), map, 0);
    else
        operand = SUBSTITUTE_PARAMETERS(LEFT(node), map);
    LEFT(node) = operand;
    operand = SUBSTITUTE_PARAMETERS(RIGHT(node), map);
    RIGHT(node) = operand;
    return node;
}

/* the statements of a body in braces, with a flag slot of their own */
static u16 body_statements(farptr context)
{
    u16 mark = scratch_mark();
    farptr sub = scratch_alloc(2);
    u16 body = PARSE_INLINE_STATEMENTS(sub, context);
    scratch_release(mark);
    return body;
}

/* an ordinary inline function's body ({ expected), with the call's arguments bound */
u16 EXPAND_FUNCTION_BODY(u16 call, farptr context)
{
    IN_ERROR_RECOVERY = 0;
    TREE_INVOKE(5, MSG_EXPECTED_216, 0, 0);
    BLOCK_NEST_LEVEL++;
    u16 body = body_statements(context);
    if (!body)
        body = MAKE_INT_CONSTANT(INT_TYPE, 0);
    return BIND_INLINE_PARAMETERS(call, body);
}

/* 1 when the tree assigns to the "this" symbol (CTOR_THIS_SYMBOL), the old C++ way for a
   constructor to choose its own storage */
u8 ASSIGNS_TO_THIS(u16 node)
{
    if (!node || OP(node) == 0 || (EXPR_OP_FLAGS_AT(OP(node)) & 4))
        return 0;
    if ((OP(node) == EOP_ASSIGN || OP(node) == 5) && LEFT(node) && OP(LEFT(node)) == 1 &&
        (EXPR_B(LEFT(node), EXPR_NODE_FLAGS) & 1))
        return LEFT(LEFT(node)) == CTOR_THIS_SYMBOL;
    return ASSIGNS_TO_THIS(LEFT(node)) || ASSIGNS_TO_THIS(RIGHT(node));
}

/* FINISH_CONSTRUCTOR_BODY with the body and call in slots of their own */
static void finish_constructor(u8 flag, u16 *body, u16 *call)
{
    u16 mark = scratch_mark();
    farptr slots = scratch_alloc(4);
    W(slots) = *body;
    W(fp_add(slots, 2)) = *call;
    FINISH_CONSTRUCTOR_BODY(flag, slots, fp_add(slots, 2));
    *body = W(slots);
    *call = W(fp_add(slots, 2));
    scratch_release(mark);
}

/* a compiler-made special member expanded (its body from BUILD_SPECIAL_MEMBER_BODY, not
   from saved tokens) */
u16 EXPAND_SPECIAL_MEMBER_BODY(u16 call)
{
    u16 body = BUILD_SPECIAL_MEMBER_BODY(LEFT(LEFT(call)));
    if (SYM_W(LEFT(LEFT(call)), SYM_FUNC_KIND) == 3)
        finish_constructor(0, &body, &call);
    body = ANALYZE_AND_DECAY(BIND_INLINE_PARAMETERS(call, body), 0);
    POP_SCOPE(1);
    return body;
}
