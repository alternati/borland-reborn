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
   file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   OBJ_WRITE_MODULE_HEADER, OBJ_WRITE_FILE_STAMP, OBJ_WRITE_RECORD (the source the same);
   OBJ_WRITE_MODULE (the same but for names and constants).

   1.01: OBJ_WRITE_MODULE's segment name is SEGDEF_NAME, 12h (2.0: 11h).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   OBJ_WRITE_SEGMENT_DATA (the same but for names and constants).

   1.01: OBJ_WRITE_SEGMENT_DATA also sums the bytes written, a total nothing reads. */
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

#define OPTION_OVERLAY_CODE B(OPTION_OVERLAY_CODE_P)
#define OPTION_MEMORY_MODEL B(OPTION_MEMORY_MODEL_P)
#define OPTION_UNDERSCORES B(OPTION_UNDERSCORES_P)
#define OPTION_FLAGS B(OPTION_FLAGS_P)
#define STRING_POOL_SEG W(STRING_POOL_SEG_P)
#define DATA_BYTE_POOL_SEG W(DATA_BYTE_POOL_SEG_P)
#define SEGMENT_LIST_HEAD W(SEGMENT_LIST_HEAD_P)
/* a string-pool name whose offset is at offset o of segment record n (11h SEGDEF_NAME, 0Ah
   SEGDEF_CLASS_NAME, 4 a group's name) */
#define NAME(n, o) MK_FP(STRING_POOL_SEG, SEGDEF_W((n), (o)))

/* starts the object file: THEADR with the module name text, a translator COMENT "TC86
   Borland Turbo C++ 2.0", and for overlay code a COMENT class A1h with the bytes 01h, 'T',
   'D' */
void OBJ_WRITE_MODULE_HEADER(farptr text)
{
    CURSOR = BUFFER;
    OBJ_PUT_NAME(text);
    OBJ_WRITE_RECORD(0x80);
    CURSOR = BUFFER;
    put_raw_word(0);
    OBJ_PUT_NAME(STR_TC86_BORLAND_TURBO_C_2_0_P);
    OBJ_WRITE_RECORD(0x88);
    if (OPTION_OVERLAY_CODE) {
        CURSOR = BUFFER;
        put_raw_word(0xA100);
        put_raw_byte(1);
        put_raw_word(0x4454);
        OBJ_WRITE_RECORD(0x88);
    }
}

/* writes everything after the code.  The literal pool (DATA_BYTE_POOL_SEG) is appended to
   the data segment and the string-literal symbol placed at its start; saved, the data
   segment size before that, is passed to the extern/public writer.  An empty E9h COMENT
   ends the dependency list (unless OPTION_NO_AUTODEPEND).  LNAMES holds "", then name and
   class of every real segment, then the group names, so segment k's names are indexes 2k
   and 2k+1 and the groups follow.  SEGDEF attribute byte: alignment in bits 5-7 (paragraph
   alignment 16 is stored as 3), 2 = exactly 64 KB, 8 = public combine.  A virtual segment
   (SEGDEF_PARENT_ID set) is written as a B0h record naming its parent segment.  A group
   over 64 KB is fatal ("Group overflowed maximum size"); its name is copied to the 64-byte
   buffer at bp-4Ch in BCC's frame for the message */
void OBJ_WRITE_MODULE(void)
{
    SELECT_SEGMENT(DATA_SEGMENT_ID);
    SET_SYMBOL_AT_CURRENT_POS((u16)CALL_FAR0(STRING_LITERAL_SYMBOL_HOOK));
    u16 saved = SEGDEF_W(SELECTED_SEGDEF_ENTRY, SEGDEF_SIZE);
    for (u16 position = 0, count = 0; count < DATA_BYTE_POOL_LENGTH; ++position, ++count)
        EMIT_DATA_BYTE(B(MK_FP(DATA_BYTE_POOL_SEG, position)));
    if (!OPTION_NO_AUTODEPEND) {
        CURSOR = BUFFER;
        put_raw_word(0xE900);
        OBJ_WRITE_RECORD(0x88);
    }
    CURSOR = BUFFER;
    put_raw_word(0xEA00);
    put_raw_byte(OPTION_FLAGS ? 5 : 1);
    put_raw_byte((u8)(OPTION_MEMORY_MODEL | (OPTION_UNDERSCORES << 3)));
    OBJ_WRITE_RECORD(0x88);
    CURSOR = BUFFER;
    put_raw_byte(0);
    for (u16 node = SEGMENT_LIST_HEAD; node; node = SEGDEF_W(node, SEGDEF_NEXT))
        if (!SEGDEF_W(node, SEGDEF_PARENT_ID)) {
            OBJ_PUT_NAME(NAME(node, SEGDEF_NAME));     /* 1.01: 12h (2.0: 11h) */
            OBJ_PUT_NAME(NAME(node, 10));
        }
    for (u16 group = GROUP_LIST_HEAD; group; group = SEGDEF_W(group, SEGDEF_NEXT))
        OBJ_PUT_NAME(NAME(group, 4));
    OBJ_WRITE_RECORD(0x96);
    u16 index = 2;
    for (u16 node = SEGMENT_LIST_HEAD; node; node = SEGDEF_W(node, SEGDEF_NEXT)) {
        if (SEGDEF_W(node, SEGDEF_PARENT_ID))
            continue;
        CURSOR = BUFFER;
        if (SEGDEF_B(node, SEGDEF_ALIGN) == 16)
            SEGDEF_B(node, SEGDEF_ALIGN) = 3;
        put_raw_byte((u8)((SEGDEF_B(node, SEGDEF_ALIGN) << 5) + (SEGDEF_L(node, SEGDEF_SIZE) == 0x10000L ? 2 : 0) + 8));
        put_raw_word(SEGDEF_W(node, SEGDEF_SIZE));
        OBJ_PUT_INDEX(index);
        OBJ_PUT_INDEX(index + 1);
        put_raw_byte(1);
        OBJ_WRITE_RECORD(0x98);
        index += 2;
    }
    for (u16 node = SEGMENT_LIST_HEAD; node; node = SEGDEF_W(node, SEGDEF_NEXT)) {
        if (!SEGDEF_W(node, SEGDEF_PARENT_ID))
            continue;
        CURSOR = BUFFER;
        OBJ_PUT_NAME(NAME(node, SEGDEF_NAME));     /* 1.01: 12h (2.0: 11h) */
        put_raw_byte(0);
        OBJ_PUT_INDEX(SEGDEF_W(node, SEGDEF_PARENT_ID) & 0x7FFF);
        if (SEGDEF_L(node, SEGDEF_SIZE) <= 128L)
            put_raw_byte((u8)SEGDEF_L(node, SEGDEF_SIZE));
        else {
            put_raw_byte(0x81);
            put_raw_word(SEGDEF_W(node, SEGDEF_SIZE));
        }
        OBJ_WRITE_RECORD(0xB0);
    }
    for (u16 group = GROUP_LIST_HEAD; group; group = SEGDEF_W(group, SEGDEF_NEXT), ++index) {
        CURSOR = BUFFER;
        OBJ_PUT_INDEX(index);
        i32 total = 0;
        for (u16 node = SEGMENT_LIST_HEAD; node; node = SEGDEF_W(node, SEGDEF_NEXT))
            if (SEGDEF_W(node, SEGDEF_GROUP) == group) {
                total += SEGDEF_L(node, SEGDEF_SIZE);
                put_raw_byte(0xFF);
                OBJ_PUT_INDEX(SEGDEF_W(node, SEGDEF_INDEX));
            }
        if (total > 0x10000L) {
            farptr path = scratch_alloc(0x4C);
            STRING_COPY(path, NAME(group, 4));
            REPORT_FATAL(MSG_GROUP_OVERFLOWED, path);
        }
        OBJ_WRITE_RECORD(0x9A);
    }
    CALL_FAR(OBJ_WRITE_MODULE_HOOK, A16(saved));
    for (u16 node = SEGMENT_LIST_HEAD; node; node = SEGDEF_W(node, SEGDEF_NEXT))
        OBJ_WRITE_SEGMENT_DATA(node);
    OBJ_WRITE_LINE_NUMBERS();
    CURSOR = BUFFER;
    put_raw_byte(0);
    OBJ_WRITE_RECORD(0x8A);
}


#define COMPILER_MODE B(COMPILER_MODE_P)
#define OBJ_RECORD_HOOK D(OBJ_RECORD_HOOK_P)

/* writes the collected body as a record of type type (nothing if the body is empty).  The
   length field counts the body plus the checksum byte.  In assembly mode the body goes to
   OBJ_RECORD_HOOK with its length instead.  Does not reset the buffer */
void OBJ_WRITE_RECORD(u8 type)
{
    i16 length = (i16)(CURSOR - BUFFER);
    if (length <= 0)
        return;
    if (COMPILER_MODE)
        CALL_FAR(OBJ_RECORD_HOOK, A16(length));
    else {
        OBJ_BEGIN_RECORD(type, length + 1);
        for (u16 p = BUFFER; CURSOR > p; ++p)
            OBJ_OUT_BYTE(B(DSPTR(p)));
        OBJ_END_RECORD();
    }
}

/* writes a dependency COMENT (class E9h: file time, name length, name) for source file
   text, unless auto-dependencies are off */
void OBJ_WRITE_FILE_STAMP(farptr text)
{
    if (OPTION_NO_AUTODEPEND != 0)
        return;
    u16 length = STRING_LENGTH(text);
    OBJ_BEGIN_RECORD(0x88, length + 8);
    OBJ_OUT_BYTE(0);
    OBJ_OUT_BYTE(0xE9);
    u32 stamp = (u32)FILE_TIME(text);
    OBJ_OUT_BYTE((u8)stamp);
    OBJ_OUT_BYTE((u8)(stamp >> 8));
    OBJ_OUT_BYTE((u8)(stamp >> 16));
    OBJ_OUT_BYTE((u8)(stamp >> 24));
    OBJ_OUT_BYTE((u8)length);
    for (farptr p = text; SB(p); p = fp_add(p, 1))
        OBJ_OUT_BYTE(B(p));
    OBJ_END_RECORD();
}

/* the segment word of a segment's data buffer, through its heap handle */
#define BUFFER_SEGMENT(r) W(D(MK_FP(SEGDEF_POOL_SEG, (r) + SEGDEF_BUFFER_HANDLE)))

/* writes the data of segment record node, one LEDATA per data block (at most 1 KB): first
   the block's fixups are built in the record buffer (OBJ_WRITE_FIXUP, which may also patch
   the data bytes), then the LEDATA is written directly from the segment's in-memory buffer
   (segment index, start offset, bytes), then the FIXUPP from the record buffer */
void OBJ_WRITE_SEGMENT_DATA(u16 node)
{
    for (u16 block = SEGDEF_W(node, SEGDEF_FIRST_BLOCK); block; block = SEGBLK_W(block, SEGBLK_NEXT)) {
        u16 amount = SEGBLK_W(block, SEGBLK_LENGTH);
        CURSOR = BUFFER;
        for (u16 link = SEGBLK_W(block, SEGBLK_RELOCS); link; link = RELOC_W(link, RELOC_NEXT))
            OBJ_WRITE_FIXUP(node, block, link);
        i16 index = (i16)SEGDEF_W(node, SEGDEF_INDEX);
        if (index > 127) {
            OBJ_BEGIN_RECORD(0xA0, amount + 5);
            OBJ_OUT_BYTE((u8)((index >> 8) | 0x80));
        } else
            OBJ_BEGIN_RECORD(0xA0, amount + 4);
        OBJ_OUT_BYTE((u8)SEGDEF_W(node, SEGDEF_INDEX));
        u16 start = SEGBLK_W(block, SEGBLK_START);
        OBJ_OUT_BYTE((u8)(start & 0xFF));
        OBJ_OUT_BYTE((u8)(start >> 8));
        u16 relative = start - SEGDEF_W(node, SEGDEF_BUFFER_BASE);
        while (amount > 0) {
            --amount;
            OBJ_OUT_BYTE(B(MK_FP(BUFFER_SEGMENT(node), relative)));
            ++relative;
        }
        OBJ_END_RECORD();
        OBJ_WRITE_RECORD(0x9C);
    }
}
