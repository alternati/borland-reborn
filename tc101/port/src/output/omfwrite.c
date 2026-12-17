/* omfwrite.c: from tc101/tcc/src/output/OMFWRITE.C (overlay ovr141): the OMF object writer.
   So far only OBJ_PUT_WORD, carried unchanged from bc20/port/src/output/omfwrite.c (TCC.EXE's
   code is BCC.EXE's, ../tcc/map/carry.tsv).  OBJ_PUT_BYTE is not translated yet, so replay
   answers its two calls from the recording (a stand-in, generated/adapters.c). */
#include "port.h"
#include "protos.h"

/* append a word, low byte first, to the object record body */
void OBJ_PUT_WORD(u16 value)
{
    OBJ_PUT_BYTE((u8)value);
    OBJ_PUT_BYTE((u8)(value >> 8));
}
