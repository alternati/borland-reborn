/* clsmemb.c: from tc101/tcc/src/cpp/CLSMEMB.C (overlay ovr118): the body of a struct, union
   or class: the member declarations between the braces, their layout, and enum bodies.
   Members are declared newest first; TYPE_REVERSE puts a member list in order.

   Carried from bc20/port/src/cpp/clsmemb.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): TYPE_REVERSE (1.01's source naming fields and constants that 2.0's
   wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   TYPE_SKIP2 (the source the same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ADD_BITFIELD_MEMBER (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "exprop.h"

/* reverses a member list in place (members are declared newest first) and returns the new
   head */
u16 TYPE_REVERSE(u16 member)
{
    u16 previous = 0;
    while (member != 0) {
        u16 next = W(MK_FP(MEMBER_SEGMENT, member));
        W(MK_FP(MEMBER_SEGMENT, member)) = previous;
        previous = member;
        member = next;
    }
    return previous;
}


/* reports and skips extra ';' between member declarations */
void TYPE_SKIP2(void)
{
    if (CURRENT_TOKEN == TOK_SEMICOLON) {
        REPORT_CURRENT_TOKEN(MSG_DECLARATION_TERMINATED);
        while (CURRENT_TOKEN == TOK_SEMICOLON)
            ADVANCE_TOKEN();
    }
}

#define TYPE_SIZE_LOW SD(TYPE_SIZE_LOW_P)

#define TYPE_PTR(i) W(fp_add(D(BCC_TYPE_PTR_P), (i) * 2))

#define UNION_KEY 0x43

/* the current declarator is "name : width" (current token ':').  The type must be
   integral (in strict C int or unsigned only; anything else is reported and replaced by
   unsigned, BCC_TYPE_PTR[6]); the width at most 16, positive, or 0 for an unnamed padding
   field.  A named field is declared as a member with flag 40h and its shift and width in
   MEMB_BITFIELD; an unnamed one only takes space */
void ADD_BITFIELD_MEMBER(void)
{
    /* the original frame from BP-0Eh: align, offset at 2, width at 6, shift at 0Ah, result
       at 0Ch */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x0E);
    farptr align = v, offset = fp_add(v, 2), width = fp_add(v, 6), shift = fp_add(v, 0x0A), result = fp_add(v, 0x0C);
    if (CLASS_KEY_TOKEN == UNION_KEY) {
        SD(offset) = 0;
        SW(align) = 0;
    } else {
        SD(offset) = TYPE_SIZE_LOW;
        SW(align) = BITFIELD_ALIGN_BITS;
    }
    if (TYPE_SIZE(TYPE_EXPR) == 0)
        REPORT_NAME_DIAGNOSTIC(MSG_SIZE_UNKNOWN_ZERO, CURRENT_DECLARATOR_NAME);
    ADVANCE_TOKEN();
    if (EXPR_FLAGS_AT(TYPE_W(TYPE_EXPR, TYPE_KIND)) & 1) {
        if (NOT_ANSI_FLAG == 0 && CPP_MODE == 0 && TYPES_COMPATIBLE(TYPE_EXPR, INT_TYPE, 1) == 0 && TYPES_COMPATIBLE(TYPE_EXPR, TYPE_PTR(6), 1) == 0)
            REPORT_CURRENT_TOKEN(MSG_BIT_FIELDS_MUST_SIGNED_334);
    } else {
        REPORT_CURRENT_TOKEN(MSG_BIT_FIELDS_MUST_SIGNED);
        TYPE_EXPR = TYPE_PTR(6);
    }
    CONST_EXPR_VALUE_BODY(7, width);
    if (SD(width) > 16) {
        REPORT_CURRENT_TOKEN(MSG_BIT_FIELD_TOO_LARGE);
        SD(width) = 16;
    } else if (SD(width) < 0 || (!SD(width) && CURRENT_DECLARATOR_NAME)) {
        REPORT_CURRENT_TOKEN(MSG_BIT_FIELDS_MUST);
        SD(width) = 1;
    }
    PLACE_BITFIELD_MEMBER((i16)SD(width), offset, align, result, shift);
    if (CLASS_KEY_TOKEN == UNION_KEY) {
        SD(offset) = (i32)((u32)SD(offset) + (u32)(i32)((SW(align) + 7) / 8));
        if (SD(offset) > TYPE_SIZE_LOW)
            TYPE_SIZE_LOW = SD(offset);
    } else {
        TYPE_SIZE_LOW = SD(offset);
        BITFIELD_ALIGN_BITS = SW(align);
    }
    if (CURRENT_DECLARATOR_NAME) {
        u16 member = DECLARE_MEMBER(CURRENT_DECLARATOR_NAME, 0);
        MEMBER_B(member, MEMB_FLAGS) = (MEMBER_B(member, MEMB_FLAGS) & 0xE3) | (((u8)SCOPE_STATE & 7) << 2);
        MEMBER_W(member, MEMB_TYPE) = TYPE_EXPR;
        MEMBER_W(member, MEMB_VALUE) = W(result);
        MEMBER_W(member, MEMB_CLASS) = STRUCT_BODY_TYPE;
        MEMBER_B(member, MEMB_FLAGS) |= 0x40;
        MEMBER_B(member, MEMB_BITFIELD) = (MEMBER_B(member, MEMB_BITFIELD) & 0xF8) | ((u8)W(shift) & 7);
        MEMBER_B(member, MEMB_BITFIELD) = (MEMBER_B(member, MEMB_BITFIELD) & 7) | (((u8)SD(width) & 0x1F) << 3);
    }
    scratch_release(mark);
}
