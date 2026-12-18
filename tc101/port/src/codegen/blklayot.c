/* blklayot.c: from tc101/tcc/src/codegen/BLKLAYOT.C (overlay ovr150): the last stage of a
   function's code: collecting the emitted bytes into code fragments, shortening jumps, and
   writing object bytes or assembler text.  While the body is emitted, the output layer appends
   the instruction bytes (or, with COMPILER_MODE, the assembler text, through PUT_CODE_CHAR) to
   the current fragment.  A fragment (CODE_FRAGMENT_POOL_SEG, 18h bytes, FRAG_*) is a run of
   bytes that ends with at most one jump; every label (DEFINE_LABEL) and every jump (ADD_JUMP)
   ends one, so jumps can change size without moving anything inside a fragment.  Fixups inside
   a fragment are 6-byte records allocated right after it (ADD_FIXUP).  Mark fragments
   (FRAG_FIXUP_COUNT FFFFh) only record a position for the output layer.  Jumps start in their
   long form (a near JMP is 3 bytes; a conditional jump is 5: the inverted short jump over a
   near JMP), except those that only have a short form or are fixed short.
   SHRINK_JUMPS_AND_EMIT then turns every jump whose target is in reach into a 2-byte short
   jump, repeating while that makes more of them fit, adds the final offsets to the line-number
   records and writes the function.  Jump kinds in a fragment: the block jump kind plus bit
   100h short (100h alone: no jump), and 118h, a data word holding a label's offset (for jump
   tables).  Text records of inline assembler and line marks start with FFh, 1, four letters
   'a' to 'p' giving a 16-bit line number in hex digits, and a '0'/'1' flag.

   Carried from bc20/port/src/codegen/blklayot.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): DEFINE_LABEL_ENTRY (the source the same); ADD_FIXUP, ADD_JUMP,
   CLOSE_CODE_FRAGMENT, DEFINE_LABEL, INSERT_OFFSET_MARK_FRAGMENT, NEW_CODE_FRAGMENT,
   PUT_CODE_CHAR, PUT_CODE_STRING, PUT_FAR_STRING, START_NEXT_FRAGMENT (1.01's source naming
   fields and constants that 2.0's wrote as offsets and numbers); the file's other functions
   are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BEGIN_CODE_STREAM (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

#define COMPILER_MODE SB(COMPILER_MODE_P)
#define CODE_SEGMENT_ID W(CODE_SEGMENT_ID_P)
#define CODE_BYTE_POOL_SEG W(CODE_BYTE_POOL_SEG_P)
#define CUR CURRENT_CODE_FRAGMENT
#define SEL_W(o) W(MK_FP(SEGDEF_POOL_SEG, SELECTED_SEGDEF_ENTRY + (o)))
#define SEL_D(o) D(MK_FP(SEGDEF_POOL_SEG, SELECTED_SEGDEF_ENTRY + (o)))
#define CODE_BYTE(r) B(MK_FP(CODE_BYTE_POOL_SEG, (r)))

/* an entry point for DEFINE_LABEL */
void DEFINE_LABEL_ENTRY(u16 value)
{
    DEFINE_LABEL(value);
}

/* opens a new current fragment starting at the segment's current size and output
   position, with no jump (kind 100h), no fixups (their records will follow it in the pool)
   and no line records */
void NEW_CODE_FRAGMENT(void)
{
    u16 fragment = POOL_ALLOC(CODE_FRAGMENT_POOL_SEG_P, 0x18);
    CUR = fragment;
    FRAG_W(CUR, FRAG_START_OFFSET) = SEL_W(SEGDEF_SIZE);
    FRAG_W(CUR, FRAG_CODE_START) = OUTPUT_BUFFER_POS;
    FRAG_W(CUR, FRAG_FIXUP_COUNT) = 0;
    FRAG_W(CUR, FRAG_FIXUPS) = CODE_FRAGMENT_POOL_USED;
    FRAG_W(CUR, FRAG_NEXT) = 0;
    FRAG_W(CUR, FRAG_JUMP_KIND) = 0x100;
    FRAG_W(CUR, FRAG_LINE_COUNT) = 0;
    FRAG_W(CUR, 0x14) = 0;
    FRAG_W(CUR, FRAG_FLAGS) = 0;
}

/* sets the current fragment's size from the segment size (and in assembler mode its text
   length); nothing for a mark fragment */
void CLOSE_CODE_FRAGMENT(void)
{
    if (FRAG_W(CUR, FRAG_FIXUP_COUNT) != 0xFFFF) {
        FRAG_W(CUR, FRAG_SIZE) = SEL_W(SEGDEF_SIZE) - FRAG_W(CUR, FRAG_START_OFFSET);
        if (COMPILER_MODE != 0)
            FRAG_W(CUR, FRAG_TEXT_LENGTH) = OUTPUT_BUFFER_POS - FRAG_W(CUR, FRAG_CODE_START);
    }
}

/* closes the current fragment and chains a new one after it, unless the current one is
   still empty (and not a mark) */
void START_NEXT_FRAGMENT(void)
{
    if ((u32)FRAG_W(CUR, FRAG_START_OFFSET) == SEL_D(SEGDEF_SIZE) &&
        FRAG_W(CUR, FRAG_FIXUP_COUNT) != 0xFFFF)
        return;
    u16 node = CUR;
    CLOSE_CODE_FRAGMENT();
    NEW_CODE_FRAGMENT();
    FRAG_W(node, FRAG_NEXT) = CUR;
}

/* records a fixup of kind to target at the current position of the current fragment */
void ADD_FIXUP(u16 kind, u16 target)
{
    u16 record = POOL_ALLOC(CODE_FRAGMENT_POOL_SEG_P, 6);
    FRAG_W(record, FRAGFIX_OFFSET) = SEL_W(SEGDEF_SIZE) - FRAG_W(CUR, FRAG_START_OFFSET);
    FRAG_W(record, FRAGFIX_TARGET) = target;
    FRAG_W(record, FRAGFIX_KIND) = kind;
    ++FRAG_W(CUR, FRAG_FIXUP_COUNT);
}

/* inserts a mark fragment with value FFFFh, which reports the code offset at this point to
   the output layer (OBJ_FRAGMENT_LABEL_HOOK) */
void INSERT_OFFSET_MARK_FRAGMENT(void)
{
    START_NEXT_FRAGMENT();
    FRAG_W(CUR, FRAG_FIXUP_COUNT) = 0xFFFF;
    FRAG_W(CUR, FRAG_MARK_VALUE) = 0xFFFF;
    START_NEXT_FRAGMENT();
}

/* ends the current fragment with a jump of kind to block node.  Kinds 14h to 18h, or flag
   set (a jump fixed short), get the short form (bit 100h, 2 bytes); others are counted
   long: 3 bytes for an unconditional jump, 5 for a conditional one.  The segment size grows
   by that much.  If the target block already has its fragment (a backward jump) that is the
   target; otherwise the fragment is chained on the block's list of pending jumps, which
   DEFINE_LABEL resolves */
void ADD_JUMP(u16 kind, u16 node, u16 flag)
{
    u16 size = 2;
    if (kind == 0x18 || (kind >= 0x14 && kind <= 0x17) || flag != 0) {
        kind |= 0x100;
        kind &= 0xFDFF;
    } else
        size = kind == 1 ? 3 : 5;
    FRAG_W(CUR, FRAG_JUMP_KIND) = kind;
    SEL_D(SEGDEF_SIZE) += size;
    if (CNODE_W(node, CNODE_FRAGMENT) != 0xFFFF)
        FRAG_W(CUR, FRAG_JUMP_TARGET) = CNODE_W(node, CNODE_FRAGMENT);
    else {
        FRAG_W(CUR, FRAG_JUMP_TARGET) = CNODE_W(node, CNODE_PENDING_JUMPS);
        CNODE_W(node, CNODE_PENDING_JUMPS) = CUR;
    }
}

/* places block node's label here: starts a new fragment, records it as the block's
   CNODE_FRAGMENT and points every pending jump to it */
void DEFINE_LABEL(u16 node)
{
    START_NEXT_FRAGMENT();
    CNODE_W(node, CNODE_FRAGMENT) = CUR;
    for (u16 cursor = CNODE_W(node, CNODE_PENDING_JUMPS); cursor != 0;) {
        u16 next = FRAG_W(cursor, FRAG_JUMP_TARGET);
        FRAG_W(cursor, FRAG_JUMP_TARGET) = CUR;
        cursor = next;
    }
}

/* assembler-text output of one character: into the current fragment's text (the output
   buffer, then the code byte pool when the buffer is full) while code is being collected
   for the code segment, otherwise straight to the output */
void PUT_CODE_CHAR(i16 value)
{
    if ((CODE_OUTPUT_FLAGS & 4) != 0 && SEL_W(SEGDEF_INDEX) == CODE_SEGMENT_ID) {
        if (OUTPUT_BUFFER_POS >= OUTPUT_BUFFER_LIMIT) {
            u16 place = POOL_ALLOC(CODE_BYTE_POOL_SEG_P, 1);
            CODE_BYTE(place) = (u8)value;
        } else {
            CODE_BYTE(OUTPUT_BUFFER_POS) = (u8)value;
            OUTPUT_BUFFER_POS++;
        }
        return;
    }
    OUTPUT_CHAR((i8)value);
}

/* PUT_CODE_CHAR for each character of text (to the output directly when no code is being
   collected) */
void PUT_CODE_STRING(farptr text)
{
    if ((CODE_OUTPUT_FLAGS & 4) != 0 && SEL_W(SEGDEF_INDEX) == CODE_SEGMENT_ID) {
        for (; SB(text) != 0; text = fp_add(text, 1))
            PUT_CODE_CHAR(SB(text));
        return;
    }
    BCC_OUTPUT_STRING(text);
}

/* the same for the string at position in the segment held in the word at DS:segment */
void PUT_FAR_STRING(u16 position, u16 segment)
{
    if ((CODE_OUTPUT_FLAGS & 4) != 0 && SEL_W(SEGDEF_INDEX) == CODE_SEGMENT_ID) {
        for (; SB(MK_FP(W(DSPTR(segment)), position)) != 0; position++)
            PUT_CODE_CHAR(SB(MK_FP(W(DSPTR(segment)), position)));
        return;
    }
    for (; SB(MK_FP(W(DSPTR(segment)), position)) != 0; position++)
        OUTPUT_CHAR(SB(MK_FP(W(DSPTR(segment)), position)));
}


/* starts collecting a function's code: empties the fragment and byte pools, switches
   output to the function's code segment (STREAM_HOOK), opens the first fragment (offset 2
   in the pool) and sets CODE_OUTPUT_FLAGS bit 4 (bytes go into fragments) */
void BEGIN_CODE_STREAM(void)
{
    LAST_LINE_MARK_ID = 0;
    CODE_FRAGMENT_POOL_FREE_LIST = 0;
    CODE_FRAGMENT_POOL_USED = 2;
    OUTPUT_BUFFER_POS = 0;
    CODE_BYTE_POOL_FREE_LIST = 0;
    CALL_FAR(STREAM_HOOK, A16(FUNCTION_CODE_SEGMENT));
    NEW_CODE_FRAGMENT();
    CODE_OUTPUT_FLAGS |= 4;
}
