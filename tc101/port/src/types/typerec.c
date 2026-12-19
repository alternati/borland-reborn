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
   and their bytes at 8 and 9 (2.0: 10 bytes; 3, 5, 7, 8).

   Stage 10c part 4 carries ARRAY_DATA_LENGTH, COUNT_PARAMETERS, GET_TYPE_FLAGS,
   GET_TYPE_KIND, IS_BASED_POINTER, and NEW_ARRAY_TYPE, NEW_POINTER_TYPE, NEW_STRUCT_TYPE,
   SIZE_OF_TYPE_CHECKED and TYPE_RECORDS_COMPATIBLE written with 1.01's C-layout names
   (TYPE_C_TARGET 4, TYPE_C_PTR_BASE 6, TYPE_C_ELEMENT 8, TYPE_C_ARRAY_HUGE and
   TYPE_C_STRUCT_KIND Ah, the 12-byte record). 1.01: SIZE_OF_TYPE_CHECKED has no enum case;
   based-pointer names are in STRING_POOL_SEG.

   Stage 10c part 9 writes from 1.01's source, bc20/port's C read beside it:
   GET_TYPE_QUALIFIERS. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"

#define TP(n) MK_FP(TYPE_POOL, (n))


/* the size of a type, through the front end's hook (SIZE_OF_TYPE_CHECKED here): its low
   word, as the original declares the hook */
static u16 size_hook(u16 type)
{
    return (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(type));
}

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

/* the bytes of an array type, all dimensions times the element size.  Over 64K it is a
   huge array in 64K segments: when the element size is not a power of two an element would
   straddle a boundary, so 10000h % size padding bytes go in front (*adjustment; 0
   otherwise), and over 128K with padding is too large. */
i32 ARRAY_DATA_LENGTH(u16 node, farptr adjustment)
{
    u16 current = node;
    i32 length = 1;
    while (TYPE_B(current, TYPE_C_KIND) == TK_ARRAY) {
        length = (i32)((u32)length * (u32)TYPE_L(current, TYPE_C_SIZE));
        current = TYPE_W(current, TYPE_C_ELEMENT);
    }
    u16 alignment = size_hook(current);
    length = (i32)((u32)length * alignment);
    W(adjustment) = 0;
    if (length <= 0x10000)
        return length;
    i16 padding = LOG2_POWER_OF_TWO(alignment);
    if (padding < 0) {
        padding = (i16)(0x10000 % (i32)alignment);
        if (length + padding > 0x20000)
            REPORT_ERROR(MSG_ARRAY_SIZE_TOO_LARGE);
        length += padding;
        W(adjustment) = (u16)padding;
    }
    return length;
}

/* the number of parameters of a function type, 7FFFh without a prototype (any count);
   one more for the hidden return-slot pointer when it returns a struct that is not 1, 2
   or 4 bytes */
i16 COUNT_PARAMETERS(u16 input)
{
    u16 node = input;
    if (TYPE_B(node, TYPE_C_FUNC_FLAGS) & 8)
        return 0x7FFF;
    i16 count = 0;
    for (u16 item = TYPE_W(node, TYPE_C_PARAMS); item; item = W(MK_FP(C_PARAM_POOL_SEG, item + CPARM_NEXT)))
        count++;
    node = TYPE_W(node, TYPE_C_TARGET);
    if (TYPE_B(node, TYPE_C_KIND) == TK_STRUCT && (TYPE_W(node, TYPE_C_SIZE) > 4 || TYPE_W(node, TYPE_C_SIZE) == 3))
        count++;
    return count;
}

/* small accessors of the C layout */
i16 GET_TYPE_FLAGS(u16 node) { return SB(TP(node + TYPE_C_FUNC_FLAGS)); }

u8 GET_TYPE_KIND(u16 node) { return B(TP(node)); }

i16 IS_BASED_POINTER(u16 node)
{
    return B(TP(node)) == 0x0D && W(TP(node + TYPE_C_PARAMS)) != 0;
}

/* a new array type of extent elements of type; flag (huge) allows up to FFFFFFh bytes,
   otherwise FFFFh.  1.01: the 12-byte record, the element type at TYPE_C_ELEMENT (8) and
   the huge flag at TYPE_C_ARRAY_HUGE (Ah) */
u16 NEW_ARRAY_TYPE(i32 extent, u16 type, u16 flag)
{
    i32 size = size_hook(type);
    if (flag) {
        if ((i32)((u32)size * (u32)extent) > 0xFFFFFF)
            REPORT_ERROR(MSG_ARRAY_SIZE_TOO_LARGE);
    } else if ((i32)((u32)size * (u32)extent) > 0xFFFF)
        REPORT_ERROR(MSG_ARRAY_SIZE_TOO_LARGE);
    u16 node = new_record();
    TYPE_B(node, TYPE_C_KIND) = TK_ARRAY;
    TYPE_W(node, TYPE_C_ELEMENT) = type;
    TYPE_L(node, TYPE_C_SIZE) = extent;
    TYPE_B(node, TYPE_C_ARRAY_HUGE) = (u8)flag;
    return node;
}

/* a new pointer type of kind to owner, with its qualifiers, base name and segment mode */
u16 NEW_POINTER_TYPE(u16 owner, u8 kind, i16 qualifier, u16 value, i16 flags)
{
    u16 node = new_record();
    TYPE_B(node, TYPE_C_KIND) = kind;
    TYPE_B(node, TYPE_C_PTR_QUALS) = (u8)qualifier;
    TYPE_W(node, TYPE_C_PTR_BASE) = value;
    TYPE_B(node, TYPE_C_FUNC_FLAGS) = (u8)flags;
    TYPE_W(node, TYPE_C_TARGET) = owner;
    return node;
}

/* a new struct type (value 1 struct, 2 union, at TYPE_C_STRUCT_KIND) */
u16 NEW_STRUCT_TYPE(i8 value)
{
    u16 node = new_record();
    TYPE_B(node, TYPE_C_KIND) = TK_STRUCT;
    TYPE_B(node, TYPE_C_STRUCT_KIND) = (u8)value;
    return node;
}

/* the size of a type in bytes (1 for none); an undefined struct gets "undefined structure"
   and size 1.  1.01: no enum case, an enum's size comes from KIND_INFO_TABLE like the other
   kinds (2.0 read the enum record's size) */
i32 SIZE_OF_TYPE_CHECKED(u16 node)
{
    if (!node)
        return 1;
    u16 current = node;
    i32 length = 1;
    while (TYPE_B(current, TYPE_C_KIND) == TK_ARRAY) {
        length = (i32)((u32)length * (u32)TYPE_L(current, TYPE_C_SIZE));
        current = TYPE_W(current, TYPE_C_ELEMENT);
    }
    u16 factor;
    switch (TYPE_B(current, TYPE_C_KIND)) {
    case TK_STRUCT:
    case TK_UNION:
        factor = TYPE_W(current, TYPE_C_SIZE);
        if (!factor) {
            W(DIAG_NAME_BUFFER_P) = 0;
            REPORT_ERROR(MSG_UNDEFINED_STRUCTURE,
                         NAME_TEXT_COPY(CSYM_W(TYPE_W(current, TYPE_C_TAG_SYMBOL), CSYM_NAME)));
            TYPE_W(current, TYPE_C_SIZE) = 1;
        }
        break;
    default:
        factor = (u16)KIND_INFO(TYPE_B(current, TYPE_C_KIND) * 4 + 3);
    }
    return (i32)((u32)length * factor);
}

/* C type compatibility: mode 0 exact, 1 the right side may add qualifiers, 2 as 1 below
   the top level, 3 pointer-to-void matches pointer-to-char.  1.01: based-pointer names are
   in STRING_POOL_SEG (2.0: a pool of their own); the 1.01 record's target at TYPE_C_TARGET
   (4), element at TYPE_C_ELEMENT (8), base name at TYPE_C_PTR_BASE (6) */
i16 TYPE_RECORDS_COMPATIBLE(u16 left, u16 right, i8 mode)
{
#define K(n) TYPE_B((n), TYPE_C_KIND)
    do {
        if (left == right)
            return 1;
        if (K(left) != K(right))
            return 0;
        switch (K(left)) {
        case TK_ARRAY:
            if (TYPE_L(left, TYPE_C_SIZE) != TYPE_L(right, TYPE_C_SIZE) && TYPE_L(left, TYPE_C_SIZE) &&
                TYPE_L(right, TYPE_C_SIZE))
                return 0;
            left = TYPE_W(left, TYPE_C_ELEMENT);
            right = TYPE_W(right, TYPE_C_ELEMENT);
            break;
        case TK_STRUCT: case TK_UNION: case TK_ENUM:
            return 0;
        case TK_FUNCTION: {
            if (TYPE_SC(left, TYPE_C_CALL_CONV) != TYPE_SC(right, TYPE_C_CALL_CONV))
                return 0;
            i8 a = TYPE_SC(left, TYPE_C_FUNC_FLAGS), b = TYPE_SC(right, TYPE_C_FUNC_FLAGS);
            if (a & 8) {
                if ((a & ~8) != (b & ~8))
                    return 0;
                if (!(b & 8) && !PARAMS_UNCHANGED_BY_PROMOTE(right))
                    return 0;
            } else if (b & 8) {
                if ((b & ~8) != (a & ~8))
                    return 0;
                if (!(a & 8) && !PARAMS_UNCHANGED_BY_PROMOTE(left))
                    return 0;
            } else {
                if (a != b)
                    return 0;
                i8 nested = mode == 3 ? 3 : 0;
                u16 p, q;
                for (p = TYPE_W(left, TYPE_C_PARAMS), q = TYPE_W(right, TYPE_C_PARAMS); p && q;
                     p = CPARM_W(p, CPARM_NEXT), q = CPARM_W(q, CPARM_NEXT))
                    if (!TYPE_RECORDS_COMPATIBLE(CPARM_W(p, CPARM_TYPE), CPARM_W(q, CPARM_TYPE), nested))
                        return 0;
                if (p != q)
                    return 0;
            }
            goto children;
        }
        case TK_NEAR_PTR:   /* based pointers need the same base name */
            if (!TYPE_W(left, TYPE_C_PTR_BASE)) {
                if (TYPE_W(right, TYPE_C_PTR_BASE))
                    return 0;
            } else {
                if (!TYPE_W(right, TYPE_C_PTR_BASE))
                    return 0;
                if (COMPARE_NAME(MK_FP(W(STRING_POOL_SEG_P), TYPE_W(left, TYPE_C_PTR_BASE)),
                                 MK_FP(W(STRING_POOL_SEG_P), TYPE_W(right, TYPE_C_PTR_BASE))))
                    return 0;
            }
            /* fall through */
        case TK_SEG_PTR: case TK_FAR_PTR: case TK_HUGE_PTR: {
            if (TYPE_SC(left, TYPE_C_FUNC_FLAGS) != TYPE_SC(right, TYPE_C_FUNC_FLAGS))
                return 0;
            i8 lq = TYPE_SC(left, TYPE_C_PTR_QUALS), rq = TYPE_SC(right, TYPE_C_PTR_QUALS);
            if (mode == 0 && lq != rq)
                return 0;
            if (mode == 3) {
                if (lq != rq)
                    return 0;
                u8 lk = K(TYPE_W(left, TYPE_C_TARGET)), rk = K(TYPE_W(right, TYPE_C_TARGET));
                if ((lk == TK_VOID && rk <= TK_UCHAR) || (lk <= TK_UCHAR && rk == TK_VOID))
                    return 1;
            } else if (mode == 1) {
                if ((lq & 1) > (rq & 1) || (lq & 2) > (rq & 2))
                    return 0;
            }
        }
        children:
            left = TYPE_W(left, TYPE_C_TARGET);
            right = TYPE_W(right, TYPE_C_TARGET);
        }
        if (mode == 2)
            mode = 1;
    } while (left && right);
    return left == right;
#undef K
}

/* ---- stage 10c part 9, from 1.01's source (carry.tsv: absent) ---- */

/* a C pointer type's qualifier byte (1 const, 2 volatile), sign-extended */
i16 GET_TYPE_QUALIFIERS(u16 node)
{
    return TYPE_SC(node, TYPE_C_PTR_QUALS);
}
