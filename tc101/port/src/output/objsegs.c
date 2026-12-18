/* objsegs.c: from tc101/tcc/src/output/OBJSEGS.C (overlay ovr142): the segment and group table
   of the module being compiled, and the in-memory image of each segment's data, kept until
   OBJ_WRITE_MODULE writes it out.  Records live in SEGDEF_POOL_SEG (SEGDEF_* for segments,
   SEGGRP_* for the 6-byte group records).  Segment ids are numbered from 1 (SEGMENT_COUNT) and
   are the OMF segment indexes; group ids likewise (GROUP_COUNT).  Segments are listed from
   SEGMENT_LIST_HEAD, groups from GROUP_LIST_HEAD.  One segment is selected
   (SELECTED_SEGMENT_ID and its record SELECTED_SEGDEF_ENTRY); data and relocations go to it.
   Its data is a chain of data blocks (SEG_DATA_BLOCK_POOL_SEG, 10 bytes: start offset, length
   up to 400h, relocation list, next), each written later as one LEDATA record; the bytes
   themselves are in one heap buffer per segment (SEGDEF_BUFFER_HANDLE), grown 1 KB at a time.
   A segment without data blocks only counts its size (uninitialized data).  Relocations
   (RELOCATION_POOL_SEG, 8 bytes: next, offset in block, symbol or value, kind) become FIXUPP
   entries.  While code is being generated (CODE_OUTPUT_FLAGS bit 2) bytes go to the code
   buffer instead (EMIT_CODE_BYTE).  ADD_LINENUM_ENTRY records line numbers per source-file
   record for the LINNUM records.  Every segment is limited to 64 KB.

   Carried from bc20/port/src/output/objsegs.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): ADD_LINENUM_ENTRY, ADD_RELOCATION, EMIT_DWORD_RELOC, EMIT_WORD_RELOC
   (the source the same but for names and constants); ADD_JUMP_18_NEXT_FRAGMENT_ALT,
   ALIGN_SEGMENT_EVEN, CURRENT_SEGMENT_SIZE (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   SELECT_SEGMENT (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#define CODE_SEGMENT_ID W(CODE_SEGMENT_ID_P)

/* records that source line value of the file with serial name starts at the current
   offset of the selected segment.  A file record's line entries must be contiguous in
   LINE_NUMBER_POOL_SEG, so if a later record already has lines, a new record for the same
   file and the current code segment is made first.  A line equal to the last one, or a
   smaller line already recorded, is not added again.  The stored offset is made relative
   to the current code fragment, which counts its lines, because fragments still move when
   jumps are shortened */
void ADD_LINENUM_ENTRY(u16 name, u16 value)
{
    u16 file = FIND_NODE_BY_SERIAL(name);
    if (!file)
        return;
    for (u16 later = file + 14; later < SEGMENT_POOL_USED; later += 14)
        if (SRCFILE_W(later, SRCFILE_LINE_COUNT) != 0) {
            u16 copy = POOL_ALLOC(SRCFILE_POOL_SEG_P, 14);
            SRCFILE_W(copy, SRCFILE_NAME) = SRCFILE_W(file, SRCFILE_NAME);
            SRCFILE_W(copy, SRCFILE_SEGMENT) = CODE_SEGMENT_ID;
            SRCFILE_W(copy, SRCFILE_FIRST_NODE) = SRCFILE_W(file, SRCFILE_FIRST_NODE);
            SRCFILE_W(copy, SRCFILE_LINE_COUNT) = 0;
            SRCFILE_W(copy, SRCFILE_SERIAL) = SRCFILE_W(file, SRCFILE_SERIAL);
            SRCFILE_W(copy, SRCFILE_DEBUG_INDEX) = SRCFILE_W(file, SRCFILE_DEBUG_INDEX);
            file = copy;
            break;
        }
    u16 saved = SEGDEF_W(SELECTED_SEGDEF_ENTRY, SEGDEF_SIZE);
    u16 limit = LINE_NUMBER_POOL_USED;
    if (SRCFILE_W(file, SRCFILE_LINE_COUNT) == 0)
        SRCFILE_W(file, SRCFILE_FIRST_LINE) = limit;
    else if (SRCFILE_W(file, SRCFILE_FIRST_LINE) < limit) {
        limit -= 4;
        if (LINENUM_W(limit, LINENUM_LINE) == value)
            return;
        if (LINENUM_W(limit, LINENUM_LINE) > value)
            for (u16 slot = SRCFILE_W(file, SRCFILE_FIRST_LINE); slot <= limit; slot += 4)
                if (LINENUM_W(slot, LINENUM_LINE) == value)
                    return;
    }
    u16 slot = POOL_ALLOC(LINE_NUMBER_POOL_SEG_P, 4);
    SRCFILE_W(file, SRCFILE_LINE_COUNT)++;
    LINENUM_W(slot, LINENUM_LINE) = value;
    LINENUM_W(slot, LINENUM_OFFSET) = saved;
    if (FRAG_W(CURRENT_CODE_FRAGMENT, FRAG_LINE_COUNT) == 0)
        FRAG_W(CURRENT_CODE_FRAGMENT, FRAG_FIRST_LINE) = slot;
    FRAG_W(CURRENT_CODE_FRAGMENT, FRAG_LINE_COUNT)++;
    LINENUM_W(slot, LINENUM_OFFSET) -= FRAG_W(CURRENT_CODE_FRAGMENT, FRAG_START_OFFSET);
}

/* adds a relocation of kind kind for target value at the current end of the selected
   segment's last data block.  A new block is started first if the bytes the fixup covers
   (4 for kind 7, a far pointer; 2 otherwise) would not fit, so a fixup never spans two
   LEDATA records.  The caller writes the bytes next */
void ADD_RELOCATION(u16 kind, u16 value)
{
    u16 current = SELECTED_SEGDEF_ENTRY;
    u16 block = SEGDEF_W(current, SEGDEF_FIRST_BLOCK) == 0 ? ALLOCATE_DATA_BLOCK(current)
                                                            : SEGDEF_W(current, SEGDEF_LAST_BLOCK);
    if (SEGBLK_W(block, SEGBLK_LENGTH) > (kind == 7 ? 0x3FC : 0x3FE))
        block = ALLOCATE_DATA_BLOCK(current);
    u16 reloc = POOL_ALLOC(RELOCATION_POOL_SEG_P, 8);
    RELOC_W(reloc, RELOC_KIND) = kind;
    RELOC_W(reloc, RELOC_OFFSET) = SEGBLK_W(block, SEGBLK_LENGTH);
    RELOC_W(reloc, RELOC_SYMBOL) = value;
    RELOC_W(reloc, RELOC_NEXT) = SEGBLK_W(block, SEGBLK_RELOCS);
    SEGBLK_W(block, SEGBLK_RELOCS) = reloc;
}

/* writes a 16-bit address of target mode plus value (relocation kind 1) */
void EMIT_WORD_RELOC(u16 mode, u16 value)
{
    ADD_RELOCATION(1, mode);
    EMIT_DATA_BYTE((u8)value);
    EMIT_DATA_BYTE((u8)(value >> 8));
}

/* writes a 32-bit far address of target mode with offset value (relocation kind 7); the
   segment word is left 0 for the linker */
void EMIT_DWORD_RELOC(u16 mode, u16 value)
{
    ADD_RELOCATION(7, mode);
    EMIT_DATA_BYTE((u8)value);
    EMIT_DATA_BYTE((u8)(value >> 8));
    EMIT_DATA_BYTE(0);
    EMIT_DATA_BYTE(0);
}

/* the size so far (the location counter) of the selected segment */
i32 CURRENT_SEGMENT_SIZE(void)
{
    return SEGDEF_L(SELECTED_SEGDEF_ENTRY, SEGDEF_SIZE);
}

/* for an alignment of 2 or more, makes the selected segment's size even: a 0 code byte, a
   size round-up (no data yet), or a 0 data byte */
void ALIGN_SEGMENT_EVEN(i16 value)
{
    if (value < 2)
        return;
    u16 node = SELECTED_SEGDEF_ENTRY;
    if (CODE_OUTPUT_FLAGS & 4) {
        if (SEGDEF_L(node, SEGDEF_SIZE) & 1)
            EMIT_CODE_BYTE(0);
    } else if (SEGDEF_W(node, SEGDEF_FIRST_BLOCK) == 0) {
        SEGDEF_L(node, SEGDEF_SIZE) += 1;
        SEGDEF_L(node, SEGDEF_SIZE) &= (i32)0xFFFFFFFEu;
    } else if (SEGDEF_L(node, SEGDEF_SIZE) & 1)
        EMIT_DATA_BYTE(0);
}

/* the same as ADD_JUMP_18_NEXT_FRAGMENT in ASMDATA.C, for the object-file hook table: a
   jump (kind 18h) to flow block value, then a new code fragment */
void ADD_JUMP_18_NEXT_FRAGMENT_ALT(u16 value)
{
    ADD_JUMP(0x18, value, CNODE_W(value, CNODE_FLAGS) & 0x100);
    START_NEXT_FRAGMENT();
}

/* makes segment id value the selected one (value 0 changes nothing) and returns the
   previously selected id */
u16 SELECT_SEGMENT(u16 value)
{
    u16 old = SELECTED_SEGMENT_ID;
    if (!value)
        return old;
    u16 record = FIND_SEGMENT(value);
    SELECTED_SEGDEF_ENTRY = record;
    SELECTED_SEGDEF_COPY = record;
    SELECTED_SEGMENT_ID = value;
    return old;
}
