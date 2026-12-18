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
   is TYPE_CALL_CONV here (TCC.EXE's code reads the same byte as BCC.EXE's). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"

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
