/* storage.c: from tc101/tcc/src/codegen/STORAGE.C (overlay ovr054): small services the back
   end asks of the front end, outside the back-end overlays.  Most take a storage handle: the
   prepared storage record of a symbol (PREPARE_SYMBOL).  Records of autos and parameters live
   in STORAGE_POOL_SEG and the handle is the record offset with bit 0 set; all others live in
   CSYM_POOL_SEG and the handle is the plain offset.  The 10-byte record is {head, value,
   extra, symbol, flags}: value the segment id, extra the intrinsic number of an intrinsic
   function, symbol the front-end symbol, flags a flag word.  The rest are type queries,
   declaration of run-time helper symbols, the parameter count of a function type, an
   address-of node builder and a temporary allocator.

   Carried from bc20/port/src/codegen/storage.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BASIC_TYPE_FOR_KIND, IS_STRING_LITERAL_STORAGE, STORAGE_IDENTITY,
   STORAGE_TYPE_SIZE, STRING_LITERAL_STORAGE, SYMBOL_CATEGORY, SYMBOL_TYPE_OF_STORAGE,
   TEMP_STORAGE_FOR_TYPE (the source the same); TYPE_ATTR_BYTE_0C (the source the same but for
   names and constants); SET_STORAGE_FLAG_20, STORAGE_FIRST_WORD, STORAGE_INTRINSIC_NUMBER,
   STORAGE_SEGMENT (1.01's source naming fields and constants that 2.0's wrote as offsets and
   numbers); the file's other functions are not translated yet.

   1.01: 1.01's fields.h names a function type's bytes 0Ch and 0Dh TYPE_CALL_CONV and
   TYPE_FUNC_FLAGS, where 2.0's names 0Bh and 0Ch so: the byte TYPE_ATTR_BYTE_0C reads, 0Ch,
   is TYPE_CALL_CONV here (TCC.EXE's code reads the same byte as BCC.EXE's).

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   IS_BASED_NEAR_PTR, NEAR_PTR_SUBKIND (the source the same); MAKE_ADDRESS_OF_TYPED (the
   same but for names and constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   TYPE_ATTR_BYTE_0B (the same but for names and constants).

   1.01: TYPE_ATTR_BYTE_0B reads TYPE_FUNC_FLAGS, 0Dh, as 1.01's source names it
   (bc20/port's C: TYPE_CALL_CONV). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "msg.h"
#include "token.h"
#include "exprop.h"

#define TYPE_PTR(i) W(fp_add(D(BCC_TYPE_PTR_P), (i) * 2))

/* the storage class of the record's symbol */
u16 SYMBOL_CATEGORY(u16 storage)
{
    return SYM_B(GET_PREPARED_SYMBOL(storage), SYM_STORAGE_CLASS) >> 3;
}

i16 TYPE_ATTR_BYTE_0C(u16 type)
{
    return TYPE_B(type, TYPE_CALL_CONV);    /* 1.01's name for byte 0Ch (2.0: TYPE_FUNC_FLAGS) */
}

i32 STORAGE_TYPE_SIZE(u16 type)
{
    return TYPE_SIZE(type);
}

u16 BASIC_TYPE_FOR_KIND(u8 index)
{
    return TYPE_PTR(index);
}

/* the type of the record's symbol */
u16 SYMBOL_TYPE_OF_STORAGE(u16 storage)
{
    return SYM_W(GET_PREPARED_SYMBOL(storage), SYM_TYPE);
}

i16 IS_STRING_LITERAL_STORAGE(u16 storage)
{
    return PREPARE_SYMBOL(STRING_LITERAL_SYMBOL) == storage;
}

u16 STRING_LITERAL_STORAGE(void)
{
    return PREPARE_SYMBOL(STRING_LITERAL_SYMBOL);
}

/* creates a local temporary of type and returns its storage record */
u16 TEMP_STORAGE_FOR_TYPE(u16 type)
{
    return PREPARE_SYMBOL(CREATE_LOCAL_TEMP(type));
}

u16 STORAGE_IDENTITY(u16 value)
{
    return value;
}

/* the word at offset of storage record storage, in whichever pool holds it */
static farptr storage_word(u16 storage, u16 offset)
{
    if (storage & 1)
        return MK_FP(STORAGE_POOL_SEG, (storage & 0xFFFE) + offset);
    return MK_FP(CSYM_POOL_SEG, storage + offset);
}

u16 STORAGE_INTRINSIC_NUMBER(u16 storage)
{
    return W(storage_word(storage, 4));
}

u16 STORAGE_SEGMENT(u16 storage)
{
    return W(storage_word(storage, 2));
}

u16 STORAGE_FIRST_WORD(u16 storage)
{
    return W(storage_word(storage, 0));
}

void SET_STORAGE_FLAG_20(u16 storage)
{
    W(storage_word(storage, 8)) |= 0x20;
}


/* &expression (token 1Bh) whose type is a pointer to type: pointer mode 10h with force,
   0Fh when the expression is a symbol whose storage flags have 10h, else 0.  The address
   of an auto, parameter or register variable (ops 4, 5, 7) when DS is not SS gives pointer
   mode 3, an SS-relative pointer */
u16 MAKE_ADDRESS_OF_TYPED(u16 type, u16 expression, u16 force)
{
    u16 mode = 0;
    u16 node = MAKE_UNARY_NODE(0x1B, expression);
    EXPR_B(node, EXPR_NODE_FLAGS) = 0;
    EXPR_B(node, EXPR_NODE_FLAGS2) = 0;
    if (EXPR_W(expression, EXPR_OP) == 1 && (GET_PREPARED_FLAGS(EXPR_W(expression, EXPR_LEFT)) & 0x10))
        mode = 0x0F;
    u16 pointer = MAKE_POINTER_TYPE(type, force ? 0x10 : mode, 0);
    EXPR_W(node, EXPR_TYPE) = pointer;
    if ((EXPR_W(expression, EXPR_OP) == 5 || EXPR_W(expression, EXPR_OP) == 4 || EXPR_W(expression, EXPR_OP) == 7)
        && MODEL_FAR_DATA == 0 && OPTION_DS_NOT_SS)
        TYPE_B(EXPR_W(node, EXPR_TYPE), TYPE_PTR_MODE) = 3;
    u16 kind = (u16)CALL_FAR(GET_TYPE_KIND_HOOK, A16(EXPR_W(node, EXPR_TYPE)));
    EXPR_W(node, EXPR_KIND) = kind;
    return node;
}


/* true for a near pointer with a base */
i16 IS_BASED_NEAR_PTR(u16 type)
{
    return TYPE_W(type, TYPE_KIND) == TK_NEAR_PTR && TYPE_W(type, TYPE_PTR_BASE) != 0;
}

/* the pointer mode byte of a near pointer, else 0 */
i16 NEAR_PTR_SUBKIND(u16 type)
{
    if (TYPE_W(type, TYPE_KIND) == TK_NEAR_PTR)
        return TYPE_SC(type, TYPE_PTR_MODE);
    return 0;
}

i16 TYPE_ATTR_BYTE_0B(u16 type)
{
    return TYPE_B(type, TYPE_FUNC_FLAGS);
}
