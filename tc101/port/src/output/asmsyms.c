/* asmsyms.c: from tc101/tcc/src/output/ASMSYMS.C (overlay ovr111): the C++ front end's twin of ASMEXTRN.C.  When
   BCC writes assembly text (-S, or -B for TASM), these write the end-of-module declarations
   and the symbol spellings, reading the C++ symbol records (SYMBOL_POOL_SEG).
   - DEBUG_NUMBERS writes a debug record as "?debug C xx,xx,..." lines (the same code as
     EMIT_HEX_BYTE_LIST).
   - DUMP_ALL walks every prepared storage record (GET_PREPARED_SYMBOL, 10 bytes apart) and
     DUMP_ONE writes extrn, COMM, public, publicdll and equ lines for it; with -v
     DUMP_FINISH then writes the Turbo Debugger header and one "?debug F" line per
     function.
   - C56_EMIT_NAME writes the assembly spelling of a symbol: the mangled name for C++ names,
     the upper-case name for pascal ones, "_name" under -u, "d@+n"/"b@+n" for static data
     addressed from the data or BSS base labels.
   The storage class is byte 7 >> 3 of a symbol; as used here: 1 public, 2 external, 3
   defined here, 4 static data at d@/b@, 11 a struct/class tag.  Prepared-symbol flags: 16
   initialized data (passed to the COMM writer), 64 pascal name, 128 communal (COMM), 256
   written with a leading '@'.  Symbol offsets: 0 next, 2 name, 4 type, 6 flags, 7 storage
   class, 8 storage, 10 function flags, 12 inline access, 17 linkage, 19 next overload.
   C56_STACK_EQU is "\tequ\ts@+" (an offset in the string-literal block s@, not the
   stack).

   Carried from bc20/port/src/output/asmsyms.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): DEBUG_NUMBERS (the source the same); the file's
   other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"

#define DEBUG_STATE SW(DEBUG_STATE_P)

/* writes the current object record buffer (skipping its first byte, the COMENT attribute)
   as hex values after "\t?debug\tC ", 20 per line, continuing with "+\r\n\t?debug\tC ";
   count is the record length, so count - 1 bytes are written (at least one).  DEBUG_STATE
   is -1 while writing unless the comment class is E6h */
void DEBUG_NUMBERS(i16 count)
{
    i16 saved = DEBUG_STATE;
    u16 p = OBJ_RECORD_BUFFER() + 1;
    if (SB(DSPTR(p)) != (i8)0xE6)
        DEBUG_STATE = -1;
    PUT_CODE_STRING(DEBUG_PREFIX_P);
    i16 printed = 0;
    for (;;) {
        EMIT_HEX_BYTE((u16)(i16)SB(DSPTR(p)));
        ++printed;
        ++p;
        --count;
        if (count <= 1)
            break;
        if (printed >= 20) {
            PUT_CODE_STRING(DEBUG_MORE_P);
            printed = 0;
        }
    }
    PUT_CODE_STRING(DEBUG_SUFFIX_P);
    DEBUG_STATE = saved;
}
