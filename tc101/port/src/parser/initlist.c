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
   but for names and constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   INIT_SIZED_ARRAY, PARSE_SCALAR_INITIALIZER (the same but for names and constants).

   1.01: message numbers one lower. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"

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

static int starts_value(void)
{
    return CURRENT_TOKEN == TOK_LBRACE || (TYPE_FLAGS_AT(CURRENT_TOKEN) & EXPR_START_FLAG_MASK);
}

/* the next element of a brace list follows unless it is closed */
static void element_separator(void)
{
    REQUIRE_TOKEN_BODY(8, 0xCA);
    if (CURRENT_TOKEN == TOK_COMMA)
        REPORT_CURRENT_TOKEN(MSG_EXPRESSION_EXPECTED);
}

static void close_braces(u8 braced)
{
    if (braced) {
        if (CURRENT_TOKEN == TOK_COMMA)
            ADVANCE_TOKEN();
        END_BRACE_INIT();
    }
}

static u8 open_braces(void)
{
    if (CURRENT_TOKEN != TOK_LBRACE)
        return 0;
    ADVANCE_TOKEN();
    if (CURRENT_TOKEN == TOK_RBRACE)
        REPORT_CURRENT_TOKEN(MSG_EXPRESSION_EXPECTED);
    return 1;
}

static int is_char_kind(u16 type)
{
    return TYPE_W(type, TYPE_KIND) == TK_CHAR || TYPE_W(type, TYPE_KIND) == TK_UCHAR;
}

/* an array of count elements of type (size bytes each): from string literals for char
   arrays (too long is an error; in C++ also when only the closing 0 does not fit), or from
   a brace list.  In C++ the elements left over in an array of class objects with
   constructors are constructed by CONSTRUCT_ARRAY_ELEMENTS */
void INIT_SIZED_ARRAY(u16 symbol, u16 type, u8 advance, u8 empty, i32 count, i32 size, farptr position)
{
    i32 target = POS(position);
    u8 braced = open_braces();
    if (CURRENT_TOKEN == 0x34 && is_char_kind(type)) {
        u16 characters = 0;
        while (CURRENT_TOKEN == 0x34) {
            u16 index = 0;
            i16 value;
            while ((value = NEXT_LITERAL_CHAR(index++)) != -1) {
                ++characters;
                if ((i32)characters <= count)
                    EMIT_BYTE_IF_ENABLED((u8)value);
            }
            if (characters == 0 && count > 0) {
                characters = 1;
                EMIT_BYTE_IF_ENABLED(0);
            }
            ADVANCE_TOKEN();
        }
        if ((i32)characters > count || (CPP_MODE && (i32)characters > count - 1))
            REPORT_CURRENT_TOKEN(MSG_ILLEGAL_INITIALIZATION);
        else if ((i32)characters < count)
            count = characters;
        POS(position) += count;
    } else {
        if (!braced)
            REPORT_CURRENT_TOKEN(MSG_INITIALIZATION_ONLY);
        while (count > 0 && starts_value()) {
            if (is_local(symbol))
                POS(position) = target;
            else
                PAD_INIT_DATA(target, position);
            INIT_OBJECT(symbol, type, position, advance, empty);
            count = count - 1;
            target = target + size;
            if (count > 0 && CURRENT_TOKEN != TOK_RBRACE)
                element_separator();
        }
        if (CPP_MODE && count > 0 && (TYPE_B(type, TYPE_ATTRS) & 4)) {
            if (is_local(symbol))
                POS(position) = target;
            else
                PAD_INIT_DATA(target, position);
            CONSTRUCT_ARRAY_ELEMENTS(count, symbol, type, position, advance, empty);
        }
    }
    close_braces(braced);
}

/* a scalar initializer, optionally in braces, for symbol, of type initializer: used where
   the type is known to be scalar */
void PARSE_SCALAR_INITIALIZER(u16 symbol, u16 initializer)
{
    u16 saved = 0;
    u8 braced = 0;
    u16 mark = scratch_mark();
    farptr position = scratch_alloc(4);
    POS(position) = 0;
    if (CURRENT_TOKEN == TOK_LBRACE) {
        braced = 1;
        ADVANCE_TOKEN();
    }
    if (!is_local(symbol))
        saved = SELECT_SYMBOL_STREAM(symbol);
    INIT_SCALAR(symbol, initializer, position, 0);
    if (!is_local(symbol))
        SET_STREAM(saved);
    close_braces(braced);
    scratch_release(mark);
}
