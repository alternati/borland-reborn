/* typerec.c: from tc101/tcc/src/types/TYPEREC.C (overlay ovr133): the C-mode type records
   (TYPE_POOL records in the "C layout", TYPE_C_* fields) and the storage of huge arrays.

   Carried from bc20/port/src/types/typerec.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): GET_TYPE_FLAGS_ALT (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet.

   1.01: the C layout's fields after the kind byte are one byte further on than 2.0's
   (../tcc/src/include/README.md): GET_TYPE_FLAGS_ALT reads TYPE_C_FUNC_FLAGS, byte 9 here
   (byte 8 in 2.0), by its name in fields.h.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_INTEGER_COERCE, ADVANCE_IF_SEGMENT_FULL, ALLOC_ARRAY_SEGMENTS, RESERVE_ARRAY_STORAGE
   (the source the same); PARAMS_UNCHANGED_BY_PROMOTE (the same but for names and
   constants).

   1.01: PARAMS_UNCHANGED_BY_PROMOTE is a static near function with no row in the target
   table; tools/record.py's INNER_BODIES gives its offset (ovr133:02B8).

   1.01: ARRAY_DATA_LENGTH is a static far function with no row in the target table;
   tools/record.py's INNER_BODIES gives its offset (ovr133:06FD), so that
   ALLOC_ARRAY_SEGMENTS' and RESERVE_ARRAY_STORAGE's recordings stop at it.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   TYPE_ALIGNMENT_OR_HUGE_PAD, RESERVE_ARRAY_REMAINDER, KIND_TIMES_10, MAKE_ENUM_TYPE,
   NEW_FUNCTION_TYPE (the same but for names and constants).

   1.01: the C layout by its names (TYPE_C_KIND 0, TYPE_C_ELEMENT 8, TYPE_C_ARRAY_HUGE 0Ah);
   KIND_TIMES_10 multiplies by 12 (2.0: 10); MAKE_ENUM_TYPE's and NEW_FUNCTION_TYPE's
   records (struct Cell10, Cell10_STOVR101) are 12 bytes under -a, their words at 4 and 6
   and their bytes at 8 and 9 (2.0: 10 bytes; 3, 5, 7, 8). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"

#define TP(n) MK_FP(TYPE_POOL, (n))

i16 GET_TYPE_FLAGS_ALT(u16 node) { return SB(TP(node + TYPE_C_FUNC_FLAGS)); }

#define MASK_C SD(MASK_C_P)
#define LANGUAGE_MODE B(LANGUAGE_MODE_P)

/* 1 when every parameter of the function type keeps its type under the default argument
   promotions: float parameters never do; char and short (kind below TK_INT) only fail in
   strict ANSI mode */
i16 PARAMS_UNCHANGED_BY_PROMOTE(u16 node)
{
    for (u16 item = TYPE_W(node, TYPE_C_PARAMS); item; item = CPARM_W(item, CPARM_NEXT)) {
        u8 kind = B(TP(FAR_W(C_PARAM_POOL_SEG, item, CPARM_TYPE)));
        if (kind < 5) {
            if (LANGUAGE_MODE == 1)
                return 0;
        } else if (kind == 9)
            return 0;
    }
    return 1;
}

/* truncate a constant to an integer width: 1/2 signed/unsigned int, 3/4 char, 5/6 long
   (the same as CODE_MASK in expr/TRUNCVAL.C) */
i32 BCC_INTEGER_COERCE(i32 value, u8 mode)
{
    switch (mode) {
    case 1:
        value &= INT_LIMIT;
        if (value & ((INT_LIMIT + 1) >> 1))
            value |= ~INT_LIMIT;
        break;
    case 2:
        value &= INT_LIMIT;
        break;
    case 3:
        value &= MASK_B;
        if (value & ((MASK_B + 1) >> 1))
            value |= ~MASK_B;
        break;
    case 4:
        value &= MASK_B;
        break;
    case 5:
        value &= MASK_C;
        if (value & (i32)((u32)(MASK_C + 1) >> 1))
            value |= ~MASK_C;
        break;
    case 6:
        value &= MASK_C;
        break;
    }
    return value;
}


/* one far segment for each started 64K of the array type; the first one is returned */
u16 ALLOC_ARRAY_SEGMENTS(u16 node)
{
    u16 mark = scratch_mark();
    i32 length = ARRAY_DATA_LENGTH(node, scratch_alloc(2));
    scratch_release(mark);
    u16 result = DEFINE_FAR_SEGMENT();
    while (length > 0x10000) {
        DEFINE_FAR_SEGMENT();
        length -= 0x10000;
    }
    return result;
}

/* reserve 64K or less through the hook, which takes a 16-bit count: a full 64K as two
   8000h pieces */
static void reserve(i32 chunk)
{
    if (chunk == 0x10000) {
        CALL_FAR(RESERVE_BYTES_HOOK, A16(0x8000));
        CALL_FAR(RESERVE_BYTES_HOOK, A16(0x8000));
    } else
        CALL_FAR(RESERVE_BYTES_HOOK, A16((u16)chunk));
}

/* uninitialised storage for the huge array variable node (a C symbol): the padding, the
   label, then the bytes in 64K pieces, each in the next segment from CSYM_SEGMENT */
void RESERVE_ARRAY_STORAGE(u16 node)
{
    u16 mark = scratch_mark();
    farptr adjustment_p = scratch_alloc(2);
    i32 remaining = ARRAY_DATA_LENGTH(CSYM_W(node, CSYM_TYPE), adjustment_p);
    u16 adjustment = W(adjustment_p);
    scratch_release(mark);
    i32 chunk;
    if (adjustment) {
        CALL_FAR(RESERVE_BYTES_HOOK, A16(adjustment));
        chunk = 0x10000 - adjustment;
        remaining -= adjustment;
    } else
        chunk = 0x10000;
    CALL_FAR(DEFINE_SYMBOL_HERE_HOOK, A16(node));
    u16 item = CSYM_W(node, CSYM_SEGMENT);
    while (remaining) {
        CALL_FAR(STREAM_HOOK, A16(item));
        if (chunk > remaining)
            chunk = remaining;
        reserve(chunk);
        remaining -= chunk;
        chunk = 0x10000;
        item++;
    }
}

/* when the current output segment holds exactly 64K, switch to the next one */
void ADVANCE_IF_SEGMENT_FULL(void)
{
    if (CURRENT_SEGMENT_SIZE() == 0x10000) {
        i16 stream = (i16)CALL_FAR(STREAM_HOOK, A16(0));
        CALL_FAR(STREAM_HOOK, A16(stream + 1));
    }
}

#define KIND_INFO(i) SB(fp_add(KIND_INFO_TABLE_P, (i)))

/* for a huge array its padding byte count, else the alignment of its innermost kind */
i16 TYPE_ALIGNMENT_OR_HUGE_PAD(u16 node)
{
    if (TYPE_B(node, TYPE_C_KIND) == TK_ARRAY && TYPE_B(node, TYPE_C_ARRAY_HUGE) != 0) {
        u16 mark = scratch_mark();
        farptr result = scratch_alloc(2);
        ARRAY_DATA_LENGTH(node, result);
        i16 value = (i16)W(result);
        scratch_release(mark);
        return value;
    }
    while (TYPE_B(node, TYPE_C_KIND) == TK_ARRAY)
        node = TYPE_W(node, TYPE_C_ELEMENT);
    return KIND_INFO(TYPE_B(node, TYPE_C_KIND) * 4 + 2);
}

/* after an initialiser filled the first offset elements of the huge array type, reserve
   the rest, filling the current segment first */
void RESERVE_ARRAY_REMAINDER(u16 node, u16 offset)
{
    u16 mark = scratch_mark();
    farptr adjustment_p = scratch_alloc(2);
    i32 remaining = ARRAY_DATA_LENGTH(TYPE_W(node, TYPE_C_ELEMENT), adjustment_p);
    remaining -= W(adjustment_p);
    scratch_release(mark);
    remaining = (i32)((u32)remaining * (u32)(TYPE_L(node, TYPE_C_SIZE) - offset));
    i32 chunk = 0x10000 - CURRENT_SEGMENT_SIZE();
    for (;;) {
        if (chunk > remaining)
            chunk = remaining;
        reserve(chunk);
        remaining -= chunk;
        if (!remaining)
            break;
        chunk = 0x10000;
        ADVANCE_IF_SEGMENT_FULL();
    }
}

/* probably the offset of a kind's 10-byte entry in some per-kind table */
i16 KIND_TIMES_10(u8 kind)
{
    return (i16)(kind * 12);    /* 1.01: 12 (2.0: 10), whatever the name says */
}

/* a fresh 10-byte record in TYPE_POOL, zeroed */
/* 1.01: TYPEREC.C's struct Cell10 and Cell10_STOVR101, padded under -a: 12 bytes (2.0: 10),
   their words at +4 and +6 (2.0: +3 and +5), the bytes after them at +8 and +9 (2.0: +7, +8) */
static u16 new_record(void)
{
    u16 node = POOL_ALLOC_REUSE(TYPE_POOL_P, 12);
    RTL_MEMSET(TP(node), 0, 12);
    return node;
}

/* a new enum type (kind 15h, size 2) with value in the word at +6 */
u16 MAKE_ENUM_TYPE(u16 value)
{
    u16 node = new_record();
    B(TP(node)) = 0x15;
    W(TP(node + 6)) = value;
    W(TP(node + 4)) = 2;
    return node;
}

/* a function type: return type, parameter list, calling convention, flags */
u16 NEW_FUNCTION_TYPE(u16 first, u16 second, u8 third, i16 fourth)
{
    u16 node = new_record();
    B(TP(node)) = 0x12;
    W(TP(node + 4)) = first;
    W(TP(node + 6)) = second;
    B(TP(node + 9)) = (u8)fourth;
    B(TP(node + 8)) = third;
    return node;
}
