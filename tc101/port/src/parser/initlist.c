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
   the file's other functions are not translated yet. */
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
