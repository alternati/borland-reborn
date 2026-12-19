/* bytepool.c: from tc101/tcc/src/codegen/BYTEPOOL.C (overlay ovr146): the data byte pool, a
   far pool (DATA_BYTE_POOL_SEG, its length in DATA_BYTE_POOL_LENGTH) that collects data bytes
   one at a time.  EMIT_VALUE appends a byte; after a byte string has been appended,
   MERGE_DUPLICATE_BYTES looks for an identical earlier copy in the pool and, if there is one,
   drops the new copy and returns the old offset, so identical strings are stored once (string
   literals with -d).

   Carried from bc20/port/src/codegen/bytepool.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BYTE_POOL_LENGTH, EMIT_VALUE (the source the same).
   MERGE_DUPLICATE_BYTES is not carried: in 1.01 it is compiled C where 2.0's is inline
   assembly; stage 10c part 9 writes it from 1.01's source. */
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

/* ---- stage 10c part 9, from 1.01's source (carry.tsv: absent) ---- */

/* the byte string at offset value (it ends at DATA_BYTE_POOL_LENGTH) looked up among the
   bytes before it.  If an earlier copy exists, the pool is cut back to value and the copy's
   offset is returned; otherwise value.  1.01: plain C that tries every start in turn and
   compares the whole string (2.0: inline assembly, with a test for an empty string; here
   an empty one compares on until two bytes differ, as in TCC.EXE) */
u16 MERGE_DUPLICATE_BYTES(u16 value)
{
    u16 length = (u16)(DATA_BYTE_POOL_LENGTH - value);
    u16 old = 0, start = 0;
    if (value < length)
        return value;
    for (;;) {
        if ((u16)(value - length) < start)
            break;
        u16 p = value, q = old;
        i16 count = (i16)length;
        while (POOL_BYTE(p++) == POOL_BYTE(q++)) {
            if (--count == 0) {
                DATA_BYTE_POOL_WORD6 = 0;
                DATA_BYTE_POOL_LENGTH = value;
                return start;
            }
        }
        start++;
        old++;
    }
    return value;
}
