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
   file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EMIT_LOCAL_LABEL, EMIT_ASM_LINE_MARK, EMIT_PROC_ENDP, EMIT_SEGMENT_END (the source the
   same). */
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


/* the definition of local jump label value of the current function:
   "@<FUNCTION_SERIAL>@C<value>\tlabel\tword" */
void EMIT_LOCAL_LABEL(u16 value)
{
    PUT_CODE_CHAR('@');
    EMIT_DECIMAL(FUNCTION_SERIAL);
    PUT_CODE_STRING(STR_C_5_P);
    EMIT_DECIMAL(value);
    PUT_CODE_STRING(STR_LABEL_WORD_P);
}


#define DEBUG_STATE SW(DEBUG_STATE_P)
#define OPTION_SOURCE_DEBUG B(OPTION_SOURCE_DEBUG_P)

static void put_pool_string(u16 offset) { PUT_FAR_STRING(offset, FP_OFF(STRING_POOL_SEG_P)); }
static void name_of(u16 symbol) { CALL_FAR(NAME_HOOK, A16(symbol)); }

/* writes "name endp" for the function being generated */
void EMIT_PROC_ENDP(void)
{
    name_of(CODEGEN_FUNCTION_SYMBOL);
    PUT_CODE_STRING(STR_ENDP_P);
}

/* marks source line value of file record node (a SRCSEGS.C serial) in the code text: a
   7-byte marker FFh, 01h, the line as four letters 'a'..'p' (one per hex digit) and '1' if
   node is the function's own file, else '0'.  With -v a file-name record is written first
   when the file changes */
void EMIT_ASM_LINE_MARK(u16 node, u16 value)
{
    u16 found = FIND_NODE_BY_SERIAL(node);
    if (!found)
        return;
    if (OPTION_SOURCE_DEBUG && LINE_MARK_LAST_FILE != found) {
        OBJ_WRITE_FILE_ENTRY(found);
        LINE_MARK_LAST_FILE = found;
    }
    PUT_CODE_CHAR(0xFF);
    PUT_CODE_CHAR(1);
    PUT_CODE_CHAR(((value >> 12) & 15) + 'a');
    PUT_CODE_CHAR(((value >> 8) & 15) + 'a');
    PUT_CODE_CHAR(((value >> 4) & 15) + 'a');
    PUT_CODE_CHAR((value & 15) + 'a');
    PUT_CODE_CHAR((node == FUNCTION_SOURCE_FILE) + '0');
}

/* closes the open segment: "name ends", and "parent ends" for a virtual segment */
void EMIT_SEGMENT_END(void)
{
    if (SELECTED_SEGDEF_ENTRY == 0)
        return;
    put_pool_string(SEGDEF_W(SELECTED_SEGDEF_ENTRY, SEGDEF_NAME));
    PUT_CODE_STRING(STR_ENDS_P);
    if (SEGDEF_W(SELECTED_SEGDEF_ENTRY, SEGDEF_PARENT_ID) != 0) {
        u16 selected = FIND_SEGMENT(SEGDEF_W(SELECTED_SEGDEF_ENTRY, SEGDEF_PARENT_ID) & 0x7FFF);
        put_pool_string(SEGDEF_W(selected, SEGDEF_NAME));
        PUT_CODE_STRING(STR_ENDS_P);
    }
    SELECTED_SEGDEF_ENTRY = 0;
    DEBUG_STATE = 0;
}
