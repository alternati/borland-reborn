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
   other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   C56_EMIT_NAME (the same but for names and constants). */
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

#define OPTION_UNDERSCORES B(OPTION_UNDERSCORES_P)

#define STORAGE_CLASS(node) (SYM_B((node), 7) >> 3)

static i16 symbol_segment(u16 name) { return (i16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(name)); }

static u16 symbol_index(u16 name) { return (u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(name)); }

static u8 element_kind(u16 name) { return (u8)CALL_FAR(SYMBOL_ELEMENT_KIND_HOOK, A16(name)); }

/* the text of name record name */
static farptr name_text(u16 name)
{
    return MK_FP(W(DSPTR(NAME_W(name, 4))), NAME_W(name, 2));
}

/* writes the assembly spelling of prepared symbol name (see the overview).  Class 3 is
   written as is (after an optional '@'); class 4 as "d@+n", "b@+n", or with "w+" for kinds
   above 2; a pascal name (C56_NAME_FLAGS 64) in upper case; else '_' is added under -u
   unless the name is mangled */
void C56_EMIT_NAME(u16 name)
{
    u16 node = GET_PREPARED_SYMBOL(name);
    i16 special = NEEDS_CPP_MANGLING(node);
    farptr text = special ? MANGLE_SYMBOL_NAME(node) : STRING_COPY(BCC_DEBUG_NAME_P, name_text(SYM_W(node, SYM_NAME)));
    if (GET_PREPARED_FLAGS(name) & 256)
        PUT_CODE_CHAR('@');
    if (STORAGE_CLASS(node) == 3) {
        PUT_CODE_STRING(text);
        return;
    }
    if (STORAGE_CLASS(node) == 4) {
        if (symbol_segment(name) == (i16)DATA_SEGMENT_ID)
            PUT_CODE_STRING(C56_DATA_MARK_P);
        else
            PUT_CODE_STRING(STR_BSS_BASE_LABEL_P);
        if (element_kind(name) <= 2)
            PUT_CODE_STRING(C56_PLUS_P);
        else
            PUT_CODE_STRING(C56_WORD_MARK_P);
        EMIT_DECIMAL(symbol_index(name));
        return;
    }
    if (C56_NAME_FLAGS(name) & 64) {
        for (; SB(text); text = fp_add(text, 1))
            PUT_CODE_CHAR((i16)RTL_TOUPPER(SB(text)));
        return;
    }
    if (!special && OPTION_UNDERSCORES)
        PUT_CODE_CHAR('_');
    PUT_CODE_STRING(text);
}
