/* clsmemb.c: from tc101/tcc/src/cpp/CLSMEMB.C (overlay ovr118): the body of a struct, union
   or class: the member declarations between the braces, their layout, and enum bodies.
   Members are declared newest first; TYPE_REVERSE puts a member list in order.

   Carried from bc20/port/src/cpp/clsmemb.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): TYPE_REVERSE (1.01's source naming fields and constants that 2.0's
   wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   TYPE_SKIP2 (the source the same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ADD_BITFIELD_MEMBER (the same but for names and constants).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it: TYPE_LOOP_FAR
   (1.01's differences in the comment above each). */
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

/* ---- stage 10c part 6 ---- */

/* the declarator list of one member declaration: for each declarator (the declaration's
   type and attributes restored) a dispatch on BCC_TYPE_FINISH(_FAR): 2 bit field, 3 data
   member, 4-7 the C++ cases (1.01's BCC_TYPE_FINISH_FAR and BCC_DECL_CASE0/2/3/4 are
   TYPE_DISPATCH, TYPE_APPLY, TYPE_ARRAY, TYPE_RECORD and TYPE_VIRTUAL; count the declarator's position); the
   ',' between declarators and a missing ';'.  1 when the rest was skipped.  1.01: the
   attributes are a 4-byte C16Spec (-a), saved and restored whole; no dispatch-number flag */
u8 TYPE_LOOP_FAR(void)
{
    u16 active = TYPE_EXPR;
    u16 saved_low = W(MEMBER_DECL_ATTRIBUTES_P), saved_high = W(fp_add(MEMBER_DECL_ATTRIBUTES_P, 2));
    for (u16 count = 1; CURRENT_TOKEN == TOK_TILDE || CURRENT_TOKEN == TOK_COLON || (TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10); ++count) {
        TYPE_EXPR = active;
        W(MEMBER_DECL_ATTRIBUTES_P) = saved_low;
        W(fp_add(MEMBER_DECL_ATTRIBUTES_P, 2)) = saved_high;
        switch (CPP_MODE ? TYPE_DISPATCH() : BCC_TYPE_FINISH()) {
        case 4:
            TYPE_APPLY();
            break;
        case 5:
            if (TYPE_ARRAY(count))
                return 1;
            break;
        case 6:
            if (TYPE_RECORD(count))
                return 1;
            break;
        case 7:
            TYPE_VIRTUAL();
            break;
        case 2:
            ADD_BITFIELD_MEMBER();
            break;
        case 3:
            ADD_DATA_MEMBER();
            break;
        }
        if (CURRENT_TOKEN == TOK_COMMA) {
            ADVANCE_TOKEN();
            if (!(TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10)) {
                REPORT_CURRENT_TOKEN(MSG_DECLARATION_WAS);
                SKIP_BRACE_GROUP();
                return 1;
            }
        } else if (CURRENT_TOKEN != TOK_SEMICOLON && CURRENT_TOKEN != TOK_RBRACE) {
            if (TYPE_FLAGS_AT(CURRENT_TOKEN) & 0x10) {
                REPORT_CURRENT_TOKEN(MSG_EXPECTED_202);
                count = 1;
            } else {
                REPORT_CURRENT_TOKEN(CURRENT_TOKEN == TOK_ASSIGN ? MSG_CANNOT_INITIALIZE_199 : MSG_USE_TERMINATE);
                SKIP_BRACE_GROUP();
                return 1;
            }
        }
    }
    return 0;
}
