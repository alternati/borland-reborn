/* bytepool.c: from tc101/tcc/src/codegen/BYTEPOOL.C (overlay ovr146): the data byte pool.
   So far only BYTE_POOL_LENGTH, carried unchanged from bc20/port/src/codegen/bytepool.c
   (TCC.EXE's code is BCC.EXE's, ../tcc/map/carry.tsv).  MERGE_DUPLICATE_BYTES is not
   carried: in 1.01 it is compiled C where 2.0's is inline assembly. */
#include "port.h"
#include "data.h"
#include "protos.h"

u16 BYTE_POOL_LENGTH(void)
{
    return DATA_BYTE_POOL_LENGTH;
}
