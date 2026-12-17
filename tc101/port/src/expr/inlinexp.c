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
   SUBSTITUTE_PARAMETERS' "out of memory" stack check is STACK_CHECK (native/stack.c).

   Carried from bc20/port/src/expr/inlinexp.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): MAKE_RVALUE (the source the same); FIND_LVALUE_SYMBOL,
   FINISH_CONSTRUCTOR_BODY, SAVE_THIS_ARG_IN_TEMP (the source the same but for names and
   constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "token.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"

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
