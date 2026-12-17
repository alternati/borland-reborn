/* omfwrite.c: from tc101/tcc/src/output/OMFWRITE.C (overlay ovr141): the OMF (Intel/Microsoft
   object module format) writer that produces the .obj file when TCC compiles straight to an
   object (COMPILER_MODE 0).  Building records: a record body is collected in a near buffer
   that reuses TOKEN_TEXT_BUFFER (OBJ_RECORD_BUFFER returns it; OBJ_RECORD_CURSOR is the near
   pointer to the next byte); OBJ_RESET_RECORD empties it, OBJ_PUT_BYTE / WORD / INDEX / NAME
   append, and OBJ_WRITE_RECORD(type) writes "type, length, body, checksum" through the
   buffered output file (OUTPUT_CHAR).  When assembly text is written instead (COMPILER_MODE
   set) OBJ_WRITE_RECORD hands the body to OBJ_RECORD_HOOK, which writes it as a "?debug C"
   line, so debug records reach TASM unchanged.  OBJ_BEGIN_RECORD / OBJ_OUT_BYTE /
   OBJ_END_RECORD write a record directly to the file, keeping the checksum, for records too
   big for the buffer (LEDATA, file stamps).  Record types used: 80h THEADR, 88h COMENT, 8Ah
   MODEND, 94h LINNUM, 96h LNAMES, 98h SEGDEF, 9Ah GRPDEF, 9Ch FIXUPP, A0h LEDATA, B0h COMDEF.
   COMENT classes (the second byte; the first, attribute, is 0): 00h translator name, E8h
   source file, E9h dependency (file time and name), EAh Turbo Debugger version and memory
   model, EEh a list of code offsets, A1h written for overlay code.  OBJ_WRITE_MODULE writes
   the whole module at the end: the string literals into the data segment, LNAMES, SEGDEF,
   GRPDEF, the external and public records (OBJ_WRITE_MODULE_HOOK), the data of every segment
   with its fixups, the line numbers, and MODEND.

   Carried from bc20/port/src/output/omfwrite.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): OBJ_BEGIN_RECORD, OBJ_END_RECORD, OBJ_NOP, OBJ_OUT_BYTE, OBJ_PUT_BYTE,
   OBJ_PUT_INDEX, OBJ_PUT_NAME, OBJ_PUT_WORD, OBJ_RECORD_LENGTH, OBJ_RESET_RECORD (the source
   the same); OBJ_WRITE_LINE_NUMBERS (the source the same but for names and constants); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#define NODE_SERIAL_COUNTER W(NODE_SERIAL_COUNTER_P)

#define CURSOR OBJ_RECORD_CURSOR
#define BUFFER FP_OFF(TOKEN_TEXT_BUFFER_P)

/* the next record byte, as an lvalue, then the cursor moves past it */
static void put_raw_byte(u8 value) { B(DSPTR(CURSOR)) = value; CURSOR++; }

static void put_raw_word(u16 value) { W(DSPTR(CURSOR)) = value; CURSOR += 2; }

/* starts a new record body at the start of the buffer */
void OBJ_RESET_RECORD(void)
{
    CURSOR = BUFFER;
}

void OBJ_PUT_BYTE(u8 value)
{
    put_raw_byte(value);
}

/* appends an OMF index: one byte below 128, else two bytes with bit 7 set in the first
   (high byte first) */
void OBJ_PUT_INDEX(u16 value)
{
    if (value > 127) {
        OBJ_PUT_BYTE((u8)(0x80 | (value >> 8)));
        value &= 0xFF;
    }
    OBJ_PUT_BYTE((u8)value);
}

/* the number of bytes in the record body so far */
i16 OBJ_RECORD_LENGTH(void)
{
    return (i16)(CURSOR - BUFFER);
}

/* appends a length-prefixed name */
void OBJ_PUT_NAME(farptr text)
{
    OBJ_PUT_BYTE((u8)STRING_LENGTH(text));
    for (; SB(text); text = fp_add(text, 1))
        OBJ_PUT_BYTE(B(text));
}

void OBJ_PUT_WORD(u16 value)
{
    OBJ_PUT_BYTE((u8)value);
    OBJ_PUT_BYTE((u8)(value >> 8));
}

/* a LINNUM body: group and segment index */
static void begin_line_numbers(u16 section, u16 segment)
{
    CURSOR = BUFFER;
    OBJ_PUT_INDEX(section);
    OBJ_PUT_INDEX(segment);
}

/* writes the LINNUM records: code segments in ascending order; for each source file record
   with lines in that segment, a file entry and then (line, offset) pairs, at most 1000 per
   record, preceded by group and segment index.  Clears each record's line count as it
   goes.  With no lines at all only the main file's entry (record 2) is written.
   NODE_SERIAL_COUNTER is reset to 0 here */
void OBJ_WRITE_LINE_NUMBERS(void)
{
    i16 any = 0;
    NODE_SERIAL_COUNTER = 0;
    for (u16 node = 2; node < SEGMENT_POOL_USED; node += 14) {
        if (SRCFILE_W(node, SRCFILE_LINE_COUNT)) {
            any = 1;
            break;
        }
        SRCFILE_W(node, SRCFILE_SERIAL) = 0;
    }
    if (!any && SEGMENT_POOL_USED > 2) {
        OBJ_WRITE_FILE_ENTRY(2);
        return;
    }
    for (;;) {
        u16 minimum = 0xFFFF, node = 0;
        for (u16 index = 2; index < SEGMENT_POOL_USED; index += 14)
            if (SRCFILE_W(index, SRCFILE_LINE_COUNT) && SRCFILE_W(index, SRCFILE_SEGMENT) < minimum) {
                node = index;
                minimum = SRCFILE_W(index, SRCFILE_SEGMENT);
            }
        if (!node)
            break;
        for (; node < SEGMENT_POOL_USED; node += 14) {
            if (!SRCFILE_W(node, SRCFILE_LINE_COUNT) || SRCFILE_W(node, SRCFILE_SEGMENT) != minimum)
                continue;
            i16 remaining = (i16)SRCFILE_W(node, SRCFILE_LINE_COUNT);
            SRCFILE_W(node, SRCFILE_LINE_COUNT) = 0;
            OBJ_WRITE_FILE_ENTRY(node);
            i16 count = 0;
            u16 record = FIND_SEGMENT(SRCFILE_W(node, SRCFILE_SEGMENT));
            u16 section = record && SEGDEF_W(record, SEGDEF_GROUP) ? SEGDEF_W(SEGDEF_W(record, SEGDEF_GROUP), SEGDEF_GROUP) : 0;
            begin_line_numbers(section, SRCFILE_W(node, SRCFILE_SEGMENT));
            u16 position = SRCFILE_W(node, SRCFILE_FIRST_LINE);
            while (--remaining >= 0) {
                if (count >= 1000) {
                    OBJ_WRITE_RECORD(0x94);
                    begin_line_numbers(section, SRCFILE_W(node, SRCFILE_SEGMENT));
                    count = 0;
                }
                put_raw_word(LINENUM_W(position, LINENUM_LINE));
                put_raw_word(LINENUM_W(position, LINENUM_OFFSET));
                position += 4;
                ++count;
            }
            OBJ_WRITE_RECORD(0x94);
        }
    }
}

/* an empty hook entry */
void OBJ_NOP(void)
{
}

/* starts writing a record directly to the file: type and length (body + checksum) */
void OBJ_BEGIN_RECORD(u8 type, u16 length)
{
    OBJ_RECORD_CHECKSUM = 0;
    OBJ_OUT_BYTE(type);
    OBJ_OUT_BYTE((u8)(length & 0xFF));
    OBJ_OUT_BYTE((u8)(length >> 8));
}

/* writes one byte of a directly written record and adds it to the checksum */
void OBJ_OUT_BYTE(u8 value)
{
    OBJ_RECORD_CHECKSUM += value;
    OUTPUT_CHAR((i8)value);
}

/* writes the checksum byte that makes the record's bytes sum to 0 */
void OBJ_END_RECORD(void)
{
    u16 checksum = (u16)(-OBJ_RECORD_CHECKSUM) & 0xFF;
    OBJ_OUT_BYTE((u8)checksum);
}
