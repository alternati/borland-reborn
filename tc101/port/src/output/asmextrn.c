/* asmextrn.c: from tc101/tcc/src/output/ASMEXTRN.C (overlay ovr111): pieces of the
   assembly-text writer used when BCC writes a .asm file (-S, or -B where TASM assembles
   it), reached through the back end's hook table.  ASMSYMS.C does the same work on the C++
   symbol records; this file reads the C front end's records (CSYM_POOL_SEG).  Text goes out
   through PUT_CODE_STRING/PUT_CODE_CHAR.
   - EMIT_HEX_BYTE_LIST writes a debug record as "?debug C xx,xx,..." lines, the TASM
     directive that copies bytes into an object COMENT record.
   - EMIT_ASM_EXTERNALS walks the module's symbol records (the C_GLOBAL_SCOPE list) at the
     end of the file and writes extrn, COMM, public, publicdll and equ lines, then the
     per-function ?debug lines when -v is on.
   - EMIT_ASM_SYMBOL_NAME writes how a symbol is spelled in the assembly text.
   CSYM_CLASS values as this file uses them: 1 public, 2 external, 3 defined here and
   written under its plain name, 4 static data addressed from the d@ / b@ base labels.
   CSYM_FLAGS bits used: 80h/40h used or assigned, 400h pascal name (upper case), 800h
   communal (COMM), 2000h name written with a leading '@' (probably a C++ mangled name).

   Carried from bc20/port/src/output/asmextrn.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): EMIT_HEX_BYTE_LIST (the source the same); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"

#define DEBUG_STATE W(DEBUG_STATE_P)

/* writes the bytes of the current object record buffer (skipping its first byte, the
   COMENT attribute) as hex values after "\t?debug\tC ", 20 per line, continued with
   "+\r\n\t?debug\tC ", ending with "\r\n"; count is the record length, so count - 1 bytes
   are written (at least one).  Unless the first byte written (the comment class) is E6h,
   DEBUG_STATE is FFFFh while the bytes are written, and restored after */
void EMIT_HEX_BYTE_LIST(i16 count)
{
    u16 saved = DEBUG_STATE;
    u16 byte = OBJ_RECORD_BUFFER() + 1;
    if (B(DSPTR(byte)) != 0xE6)
        DEBUG_STATE = 0xFFFF;
    PUT_CODE_STRING(STR_DEBUG_C_P);
    i16 out_count = 0;
    for (;;) {
        EMIT_HEX_BYTE((u16)(i16)SB(DSPTR(byte)));
        out_count++;
        byte++;
        count--;
        if (count <= 1)
            break;
        if (out_count >= 20) {
            PUT_CODE_STRING(STR_DEBUG_C_2_P);
            out_count = 0;
        }
    }
    PUT_CODE_STRING(STR_CR_NL_P);
    DEBUG_STATE = saved;
}
