/* bytepool.c: from tc101/tcc/src/codegen/BYTEPOOL.C (overlay ovr146): the data byte pool, a
   far pool (DATA_BYTE_POOL_SEG, its length in DATA_BYTE_POOL_LENGTH) that collects data bytes
   one at a time.  EMIT_VALUE appends a byte; after a byte string has been appended,
   MERGE_DUPLICATE_BYTES looks for an identical earlier copy in the pool and, if there is one,
   drops the new copy and returns the old offset, so identical strings are stored once (string
   literals with -d).  The search is inline assembly in the original (repne scasb for the first
   byte, repe cmpsb for the rest); the port spells it in C.

   Carried from bc20/port/src/codegen/bytepool.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BYTE_POOL_LENGTH, EMIT_VALUE (the source the same).
   MERGE_DUPLICATE_BYTES is not carried: in 1.01 it is compiled C where 2.0's is inline
   assembly. */
#include "port.h"
#include "data.h"
#include "protos.h"

#define DATA_BYTE_POOL_SEG W(DATA_BYTE_POOL_SEG_P)
#define POOL_BYTE(i) B(MK_FP(DATA_BYTE_POOL_SEG, (i)))

/* the number of bytes in the data byte pool, which is also the offset the next byte will
   get */
u16 BYTE_POOL_LENGTH(void)
{
    return DATA_BYTE_POOL_LENGTH;
}

/* appends one byte to the data byte pool */
void EMIT_VALUE(i8 value)
{
    u16 position = POOL_ALLOC(DATA_BYTE_POOL_SEG_P, 1);
    POOL_BYTE(position) = (u8)value;
}
