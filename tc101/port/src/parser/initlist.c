/* initlist.c: from tc101/tcc/src/parser/INITLIST.C (overlay ovr089): initializers in the C++
   front end ("= value" and "= { ... }" after a declarator).  A static object's initial value
   is written as data bytes into the object's segment as it is parsed; position (a long passed
   by address everywhere) is the offset reached inside the object, and PAD_INIT_DATA fills gaps
   with zero bytes.  INIT_DECLARATOR is the entry for one declarator: it selects the object's
   output stream, calls INIT_OBJECT, pads to the full size and restores the stream.
   INIT_OBJECT dispatches on the type: arrays (sized and unsized, the second also fixing the
   element count of "x[] = ..."), structs (packing bitfields into bytes), unions (first data
   member only) and scalars.  A scalar is analysed as the assignment "temporary = value"; a
   constant or an address constant goes out as data, anything else becomes, in C++, an
   assignment queued to run at start-up, and in C an error.  Locals (storage class 5) are
   always initialised by code.  Far arrays (type attribute 0x40) go through NEXT_DATA_BANK and
   EMIT_DATA_SPANS.  The long locals whose addresses are passed on live in the scratch area
   (one per function).

   Carried from bc20/port/src/parser/initlist.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BITFIELD_UNIT_SIZE (the source the same but for names and constants);
   the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   END_BRACE_INIT, PAD_INIT_DATA (the source the same); IS_CONSTANT_INITIALIZER (the same
   but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

/* the bytes of the storage unit holding the bitfield member: the distance to the next
   member at another offset, or to the end of the struct, at most an int.  Non-data
   members are skipped */
u16 BITFIELD_UNIT_SIZE(u16 type, u16 member)
{
    u16 offset = MEMBER_W(member, MEMB_VALUE);
    while (MEMBER_W(member, MEMB_NEXT) != 0 && ((MEMBER_B(member, MEMB_FLAGS) & 3) || MEMBER_W(member, MEMB_VALUE) == offset))
        member = MEMBER_W(member, MEMB_NEXT);
    if (MEMBER_W(member, MEMB_VALUE) != offset)
        return MEMBER_W(member, MEMB_VALUE) - offset;
    u16 space = (u16)TYPE_SIZE(type) - offset;
    if (space > INT_TYPE_SIZE)
        return INT_TYPE_SIZE;
    return space;
}


static int is_local(u16 symbol)
{
    return (SYM_B(symbol, SYM_STORAGE_CLASS) >> 3) == 5;
}

/* nonzero if the expression can be emitted as data: a constant (operators EOP_CONST, 3 and
   48h), or the address of a static object or function, optionally plus or minus a
   constant.  Operator 35h nodes (casts) are looked through.  A local's address is not
   constant.  A function whose address is taken is queued with QUEUE_DEFERRED_SYMBOL */
u8 IS_CONSTANT_INITIALIZER(u16 expression)
{
    while (EXPR_W(expression, EXPR_OP) == 0x35)
        expression = EXPR_W(expression, EXPR_LEFT);
    if (EXPR_W(expression, EXPR_OP) == EOP_CONST || EXPR_W(expression, EXPR_OP) == 3 || EXPR_W(expression, EXPR_OP) == 0x48)
        return 1;
    if (EXPR_W(expression, EXPR_OP) == EOP_ADD) {
        if (EXPR_W(EXPR_W(expression, EXPR_LEFT), EXPR_OP) == EOP_CONST)
            expression = EXPR_W(expression, EXPR_RIGHT);
        else
            expression = EXPR_W(expression, EXPR_LEFT);
    } else if (EXPR_W(expression, EXPR_OP) == EOP_SUB && EXPR_W(EXPR_W(expression, EXPR_RIGHT), EXPR_OP) == EOP_CONST)
        expression = EXPR_W(expression, EXPR_LEFT);
    if (EXPR_W(expression, EXPR_OP) != EOP_ADDR)
        return 0;
    expression = EXPR_W(expression, EXPR_LEFT);
    if (EXPR_W(expression, EXPR_OP) == 1) {
        if (is_local(EXPR_W(expression, EXPR_LEFT)))
            return 0;
        if (TYPE_W(EXPR_W(expression, EXPR_TYPE), TYPE_KIND) == TK_FUNCTION)
            QUEUE_DEFERRED_SYMBOL(EXPR_W(expression, EXPR_LEFT));
        return 1;
    }
    return 0;
}

#define POS SD                                  /* a position: a long reached by address */

/* the '}' closing a brace initializer.  Anything else is reported (as "too many
   initializers" if it could start another value) and skipped up to a synchronising token */
void END_BRACE_INIT(void)
{
    if (CURRENT_TOKEN != TOK_RBRACE) {
        REPORT_CURRENT_TOKEN((TYPE_FLAGS_AT(CURRENT_TOKEN) & EXPR_START_FLAG_MASK) ? MSG_TOO_MANY_INITIALIZERS : MSG_EXPECTED_230);
        IN_ERROR_RECOVERY = 1;
        while (!(TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x200))
            ADVANCE_TOKEN();
    }
    if (CURRENT_TOKEN == TOK_RBRACE)
        ADVANCE_TOKEN();
}

/* zero bytes from *position up to target; *position advances to it */
void PAD_INIT_DATA(i32 target, farptr position)
{
    if (POS(position) < target) {
        EMIT_ZERO_BYTES((u16)(target - POS(position)));
        POS(position) = target;
    }
}
