/* objsyms.c: from tc101/tcc/src/output/OBJSYMS.C (overlay ovr134): symbol and Turbo Debugger
   records of the object file for C compiles; the C front end's twin of OBJPUBS.C and
   DEBUGREC.C.  It reads the C symbol records (CSYM_POOL_SEG, the C global scope's list
   SCOPE_C_SYMBOLS) and C-layout types (offset 3 is the pointee, or an array count as a long).
   - EMIT_OBJ_SYMBOLS (end of module): EXTDEF/COMDEF records for used externals, the extra
   "__turboFloat" external when floating point was used, PUBDEF for publics, LPUBDEF for far
   static functions (overlay or Windows code), export COMENTs, and with -v the debug records of
   all module-level symbols.  - EMIT_SCOPE_DEBUG_INFO, EMIT_LOCALS_DEBUG_INFO,
   BCC_DEBUG_VALUE_MARK and EMIT_GLOBALS_DEBUG_INFO write -v records as code is generated,
   through the hook table.  Turbo Debugger information travels in COMENT (88h) records whose
   class byte follows a 0 attribute byte: E0h type of an external, E1h type of a public, E2h
   struct members, E3h a type definition, E4h enum members, E5h a scope start, E6h a list of
   symbols, E7h end of a scope, EBh an external with type, ECh a public with type.  Every type
   written gets a debug index (TYPE_C_DEBUG_INDEX) from DEBUG_TYPE_COUNTER.  In an E6h list
   each symbol is: name, type index, a storage byte (0 static: group, segment, offset follow; 2
   auto: frame offset; 4 register: register code; 6 typedef; 7 tag; 10 parameter: frame offset;
   12 register parameter), and lists are cut every 63 entries.  C symbol classes used: 1
   public, 2 external, 3 static, 4 static local, 5 auto, 6 parameter, 8 typedef, 9 enum
   constant, 11 tag.  CSYM_FLAGS: 80h used, 800h communal, 1000h in a register, 400h pascal
   name, 2000h '@' name, 100h address taken, 20h for the function flag byte.

   Carried from bc20/port/src/output/objsyms.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_DEBUG_VALUE_MARK, WRITE_DEBUG_NAME (the source the same); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

/* COMENT E5h with the code segment and offset value, probably the start of a debug scope
   (block) */
void BCC_DEBUG_VALUE_MARK(u16 value)
{
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE500);
    OBJ_PUT_BYTE(B(CODE_SEGMENT_ID_P));
    OBJ_PUT_WORD(value);
    OBJ_WRITE_RECORD(0x88);
}

/* appends the text of NAME_POOL record node as a length-prefixed name (copied through
   BCC_DEBUG_NAME) */
void WRITE_DEBUG_NAME(u16 node)
{
    STRING_COPY(BCC_DEBUG_NAME_P, MK_FP(W(DSPTR(NAME_W(node, NAME_TEXT_BANK))), NAME_W(node, NAME_TEXT_OFFSET)));
    OBJ_PUT_NAME(BCC_DEBUG_NAME_P);
}
