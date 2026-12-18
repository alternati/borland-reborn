/* hugedata.c: from tc101/tcc/src/output/HUGEDATA.C (overlay ovr070): data for objects bigger than one 64 KB
   segment (huge arrays), and the segment-by-segment output of initialized far data.  Such
   an object gets a run of far data segments defined one after another, so their ids are
   consecutive: the stream for the next 64 KB is id + 1.  Output goes to the back end
   through hooks: STREAM_HOOK selects the segment written to (and returns the previous one),
   RESERVE_BYTES_HOOK adds that many zero bytes, DEFINE_SYMBOL_HERE_HOOK places the symbol
   at the current offset.  A count of 64 KB does not fit in a word, so a full segment is
   reserved as two halves of 8000h.
   An element must not straddle a segment boundary.  When the element size is not a power
   of two, 10000h % size bytes of padding are put in front of the array so the first segment
   ends exactly at an element boundary (padding at the front can line up only one segment
   boundary, which is probably why more than 128 KB with padding is refused as "Array size
   too large").  Nothing is written once NO_ERRORS_YET is cleared by an error.

   Carried from bc20/port/src/output/hugedata.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): DEFINE_HUGE_DATA_SEGMENTS, EMIT_DATA_SPANS,
   NEXT_DATA_BANK (the source the same); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"

static u16 stream(u16 segment) { return (u16)CALL_FAR(STREAM_HOOK, A16(segment)); }
static void reserve(u16 bytes) { CALL_FAR(RESERVE_BYTES_HOOK, A16(bytes)); }

/* defines as many far data segments as an object of type type needs (at least one) and
   returns the id of the first.  The padding word C17MEASURE writes sits at bp-6 in BCC's
   frame (6 bytes) */
u16 DEFINE_HUGE_DATA_SEGMENTS(u16 type)
{
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(6);
    i32 length = C17MEASURE(type, v);
    u16 result = DEFINE_FAR_SEGMENT();
    while (length > 0x10000L) {
        DEFINE_FAR_SEGMENT();
        length -= 0x10000L;
    }
    scratch_release(mark);
    return result;
}

/* reserves chunk zero bytes, a full 64 KB as two halves */
static void reserve_chunk(i32 chunk)
{
    if (chunk == 0x10000L) {
        reserve(0x8000);
        reserve(0x8000);
    } else
        reserve((u16)chunk);
}

/* if the current segment is full (64 KB), continues in the next one: a newly defined far
   segment when advance is set, else the next segment of the run (id + 1) */
void NEXT_DATA_BANK(u8 advance)
{
    if (CURRENT_SEGMENT_SIZE() == 0x10000L) {
        if (advance)
            stream(DEFINE_FAR_SEGMENT());
        else {
            u16 previous = stream(0);
            stream(previous + 1);
        }
    }
}

/* adds remaining zero bytes to the data being written (the uninitialized tail of an
   initialized array), filling the current segment and moving on with NEXT_DATA_BANK; one
   span is written even when remaining starts at 0 */
void EMIT_DATA_SPANS(i32 remaining, u8 advance)
{
    if (!NO_ERRORS_YET)
        return;
    i32 chunk = 0x10000L - CURRENT_SEGMENT_SIZE();
    for (;;) {
        if (chunk > remaining)
            chunk = remaining;
        reserve_chunk(chunk);
        remaining -= chunk;
        if (!remaining)
            break;
        chunk = 0x10000L;
        NEXT_DATA_BANK(advance);
    }
}
