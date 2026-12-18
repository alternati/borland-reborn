/* objpubs.c: from tc101/tcc/src/output/OBJPUBS.C (overlay ovr112): the external and public symbol records of an
   OMF object file, written at the end of a C++ compile (EMIT_EXTDEF_PUBDEF_RECORDS, reached
   through the back end's hook table; OBJSYMS.C has the C version).  Records are built with
   the OMFWRITE.C helpers: OBJ_RESET_RECORD starts a record body, OBJ_PUT_BYTE/WORD/INDEX/
   NAME add to it and OBJ_WRITE_RECORD(type) writes it.  Record types used: 8Ch EXTDEF, B0h
   COMDEF (communal variables), 90h PUBDEF, B6h LPUBDEF (local public), 88h COMENT.  The
   COMENT records carry Turbo Debugger information when -v is on: class E0h (type of an
   external), E1h (type of a public), ECh (a function), and A0h subtype 2 (an export
   definition, for _export functions).
   Several names are packed into one EXTDEF or COMDEF record.  PENDING_EXTERN_RECORD_TYPE
   holds the type of the record being filled (0 none); it is written out when the type
   changes, when debug records must come in between, after 128 entries, and at the end.
   External names are numbered from 1 in output order (OBJ_EXTERN_INDEX), and each
   external's index is stored as its symbol offset.  Virtual segments draw from the same
   counter, since they are written as B0h records too; their segment id is 4000h + that
   index.
   Symbols are visited through the prepared storage records (node, 10 bytes apart, up to
   NODE_COUNT); GET_PREPARED_SYMBOL gives the C++ symbol behind each.  Storage classes
   (SYM_STORAGE_CLASS >> 3): 1 public, 2 external, 3 defined here.  Prepared flags
   (CSYM_PREP_FLAGS): 80h communal, 100h function needing only a debug record, 200h
   exported, 20h used for the debug flag byte.

   Carried from bc20/port/src/output/objpubs.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): OBJ_PUT_SYMBOL_NAME (the same but for names and
   constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"
#define OPTION_UNDERSCORES B(OPTION_UNDERSCORES_P)

/* adds the object-file spelling of C++ symbol symbol to the record as a length-prefixed
   name: the mangled name for members and C++-linkage functions, the upper-case name for
   pascal names (SYM_FLAGS 40h), else the name with a leading '_' under -u unless flag is
   set.  The plain name is copied to BCC_DEBUG_NAME first */
void OBJ_PUT_SYMBOL_NAME(u16 symbol, i16 flag)
{
    int special = CPP_MODE && ((SYM_B(symbol, SYM_FLAGS) & 0x10) ||
                               (TYPE_W(SYM_W(symbol, SYM_TYPE), TYPE_KIND) == 0x12 && SYM_W(symbol, SYM_LINKAGE) == 1));
    farptr p;
    if (special)
        p = MANGLE_SYMBOL_NAME(symbol);
    else {
        u16 name = SYM_W(symbol, SYM_NAME);
        p = STRING_COPY(BCC_DEBUG_NAME_P, MK_FP(W(DSPTR(NAME_W(name, NAME_TEXT_BANK))), NAME_W(name, NAME_TEXT_OFFSET)));
    }
    if (SYM_B(symbol, SYM_FLAGS) & 0x40) {
        OBJ_PUT_BYTE((u8)STRING_LENGTH(p));
        for (; SB(p); p = fp_add(p, 1))
            OBJ_PUT_BYTE((u8)RTL_TOUPPER(SB(p)));
    } else {
        if (!special && !flag && OPTION_UNDERSCORES) {
            OBJ_PUT_BYTE((u8)(STRING_LENGTH(p) + 1));
            OBJ_PUT_BYTE('_');
        } else
            OBJ_PUT_BYTE((u8)STRING_LENGTH(p));
        for (; SB(p); p = fp_add(p, 1))
            OBJ_PUT_BYTE(B(p));
    }
}
