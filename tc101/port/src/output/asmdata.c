/* asmdata.c: from tc101/tcc/src/output/ASMDATA.C (overlay ovr177): small writers of the
   assembly-text output (TCC's .asm file under -S or -B), reached mostly through the back end's
   hook table.  They keep the segment records (SEGDEF_POOL_SEG) up to date while writing, so
   the assembly path tracks segment sizes the same way the object path does.  - EMIT_PROC_BEGIN
   switches the text to another segment: "name ends" for the open one (EMIT_SEGMENT_END), then
   "name\tsegment byte|word|para public 'class'".  A virtual segment (SEGDEF_PARENT_ID set) is
   opened inside its parent code segment as "name\tsegment\tvirtual".  - RESERVE_DATA_BYTES,
   EMIT_DB_DATA, EMIT_DW_ADDRESS, EMIT_DD_ADDRESS write db/dw/dd data and grow the segment's
   size, with the fatal "Too much global data defined in file" past 64 KB.  SEGDEF_FIRST_BLOCK
   is used here only as a "has initialized data" mark: reserved space is written as "dup (0)"
   after real data, "dup (?)" before.  - EMIT_PROC_OR_LABEL writes the label line of a public
   or static symbol: for a function "assume cs:group" and "name\tproc\tfar|near", else
   "name\tlabel\ttype".  - EMIT_LOCAL_LABEL writes a jump label "@<function
   serial>@C<n>\tlabel\tword", EMIT_ASM_LINE_MARK a source-line marker.  - EMIT_DECIMAL and
   EMIT_SIGNED_DECIMAL print numbers.  Segment and class names are passed to PUT_FAR_STRING as
   offsets in the string pool with the address of the string-pool segment word.

   Carried from bc20/port/src/output/asmdata.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): EMIT_SIGNED_DECIMAL (the source the same); ADD_JUMP_18_NEXT_FRAGMENT
   (1.01's source naming fields and constants that 2.0's wrote as offsets and numbers); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

/* value in decimal with a '-' when negative */
void EMIT_SIGNED_DECIMAL(i16 value)
{
    if (value < 0) {
        PUT_CODE_CHAR('-');
        value = (i16)-value;
    }
    EMIT_DECIMAL((u16)value);
}

/* adds a jump (kind 18h) to flow block value, passing the block's flag 100h, and starts a
   new code fragment */
void ADD_JUMP_18_NEXT_FRAGMENT(u16 value)
{
    ADD_JUMP(0x18, value, CNODE_W(value, CNODE_FLAGS) & 0x100);
    START_NEXT_FRAGMENT();
}
