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
   C56_EMIT_NAME (the same but for names and constants).

   Stage 10c part 9 writes the rest from 1.01's source, bc20/port's C read beside it:
   NEEDS_CPP_MANGLING, DUMP_ONE, DUMP_ALL, DUMP_NODE, DUMP_FINISH (carry.tsv: similar).
   1.01 differences: the linkage word at 10h (2.0 11h); the COMM line written here, always
   "\t$comm\tname,far|near,size,count" (2.0 calls EMIT_COMM_DECLARATION, which has a shorter
   form for one scalar), a count of 10000h or more in hex; no "publicdll"; ASM_TYPE_NAME_TABLE
   holds near pointers from kind 1; DUMP_ALL counts STORAGE_RECORD_COUNT records (2.0 compares
   the offset with NODE_COUNT); the debug id read in place; a class's members in its type
   record; the function flags tested as a byte. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

#define DEBUG_STATE SW(DEBUG_STATE_P)
#define OPTION_SOURCE_DEBUG B(OPTION_SOURCE_DEBUG_P)
#define OPTION_MEMORY_MODEL B(OPTION_MEMORY_MODEL_P)
#define SC_GLOBAL 1
#define SC_EXTERN 2
#define SC_STATIC 3
#define SC_TAG 11
#define SYF_USED 4
#define SYF_COMPILER_MADE 0x20
#define CC_INTERRUPT 4
#define MBF_KIND 3
#define MBK_FUNCTION 3
/* 1.01's ASM_TYPE_NAME_TABLE: near pointers, from kind 1 */
#define ASM_TYPE_NAME(kind) DSPTR(ASM_TYPE_NAME_TABLE_AT((kind) - 1))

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

static void name_of(u16 name) { CALL_FAR(NAME_HOOK, A16(name)); }

/* nonzero when symbol node gets a C++ mangled name: in C++ mode, a class member (flag 10h)
   or a function with C++ linkage (SYM_LINKAGE 1).  1.01: the linkage word at 10h */
i16 NEEDS_CPP_MANGLING(u16 node)
{
    return CPP_MODE &&
           ((SYM_B(node, SYM_FLAGS) & 16) ||
            (TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND) == TK_FUNCTION && SYM_W(node, SYM_LINKAGE) == 1));
}

/* the declarations for one symbol of class 1, 2 or 3 that has storage and is used (flag
   bits 2/4) or communal: "extrn name:type", or a COMM line with element size and count, for
   externals; "public name" for publics, which then fall into the class-3 case; "name equ
   s@+n" for a non-function in segment 0; and, for a defined symbol whose public spelling
   differs from its plain name (pascal name with lower case, or -u on a non-mangled name),
   "public-spelling equ name".  The class byte is set to 1 and back to 3 so NAME_HOOK writes
   the two spellings.  1.01: the COMM line written here, in one form; no publicdll */
void DUMP_ONE(u16 node)
{
    u8 state = STORAGE_CLASS(node);
    if (state != SC_EXTERN && state != SC_GLOBAL && state != SC_STATIC)
        return;
    if (SYM_W(node, SYM_STORAGE) == 0)
        return;
    u16 name = PREPARE_SYMBOL(node);
    u16 flags = GET_PREPARED_FLAGS(name);
    if ((SYM_B(node, SYM_FLAGS) & 6) == 0 && !(flags & 128))
        return;
    switch (STORAGE_CLASS(node)) {
    case SC_EXTERN: {
        u16 type = SYM_W(node, SYM_TYPE);
        if (flags & 128) {
            PUT_CODE_STRING(C56_COMM_P);
            name_of(name);
            PUT_CODE_CHAR(',');
            if (flags & 16)
                PUT_CODE_STRING(C56_FAR_COMMA_P);
            else
                PUT_CODE_STRING(C56_NEAR_COMMA_P);
            u32 count = 1;
            while (TYPE_W(type, TYPE_KIND) == TK_ARRAY) {
                count *= (u32)TYPE_L(type, TYPE_ARRAY_COUNT);
                type = TYPE_W(type, TYPE_TARGET);
            }
            EMIT_DECIMAL((u16)TYPE_SIZE(type));
            PUT_CODE_CHAR(',');
            if (count >= 0x10000UL) {
                EMIT_HEX_BYTE((u16)(count >> 24));
                EMIT_HEX_BYTE((u16)(count >> 16));
                EMIT_HEX_BYTE((u16)(count >> 8));
                EMIT_HEX_BYTE((u16)count);
                PUT_CODE_CHAR('H');
            } else
                EMIT_DECIMAL((u16)count);
        } else {
            PUT_CODE_STRING(C56_EXTERN_P);
            name_of(name);
            PUT_CODE_CHAR(':');
            i16 kind = (i16)CALL_FAR(SYMBOL_ELEMENT_KIND_HOOK, A16(name));
            if (kind == TK_FUNCTION && symbol_segment(name) != -1)
                PUT_CODE_STRING(C56_NEAR_P);
            else
                PUT_CODE_STRING(ASM_TYPE_NAME(kind));
        }
        PUT_CODE_STRING(DEBUG_SUFFIX_P);
        break;
    }
    case SC_GLOBAL:
        PUT_CODE_STRING(C56_PUBLIC_P);
        name_of(name);
        PUT_CODE_STRING(DEBUG_SUFFIX_P);
        /* fall through */
    case SC_STATIC:
        if (symbol_segment(name) != 0 || TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND) == TK_FUNCTION ||
            ((SYM_B(node, SYM_FLAGS) & SYF_COMPILER_MADE) != 0 && !(SYM_B(node, SYM_FLAGS) & SYF_USED)))
            break;
        name_of(name);
        PUT_CODE_STRING(C56_STACK_EQU_P);
        EMIT_SIGNED_DECIMAL((i16)symbol_index(name));
        PUT_CODE_STRING(DEBUG_SUFFIX_P);
        break;
    }
    if (STORAGE_CLASS(node) != SC_STATIC || symbol_segment(name) == 0)
        return;
    if (flags & 64) {
        farptr text = name_text(SYM_W(node, SYM_NAME));
        while (SB(text) && !(CTYPE(SB(text)) & 8))
            text = fp_add(text, 1);
        if (SB(text) == 0)
            return;
    } else if (OPTION_UNDERSCORES == 0 || NEEDS_CPP_MANGLING(node))
        return;
    SYM_B(node, SYM_STORAGE_CLASS) = (SYM_B(node, SYM_STORAGE_CLASS) & 7) | 8;
    name_of(name);
    PUT_CODE_STRING(C56_EQU_P);
    SYM_B(node, SYM_STORAGE_CLASS) = (SYM_B(node, SYM_STORAGE_CLASS) & 7) | 24;
    name_of(name);
    PUT_CODE_STRING(DEBUG_SUFFIX_P);
}

/* end of module: declarations for every prepared symbol, then the -v debug lines.  1.01:
   STORAGE_RECORD_COUNT records of CSYM_PREP_RECSIZE bytes, from the second */
void DUMP_ALL(void)
{
    u16 node = CSYM_PREP_RECSIZE;
    for (u16 i = 1; i <= STORAGE_RECORD_COUNT; i++, node += CSYM_PREP_RECSIZE)
        DUMP_ONE(GET_PREPARED_SYMBOL(node));
    if (OPTION_SOURCE_DEBUG)
        DUMP_FINISH();
}

/* writes "\t?debug\tF name typeindex flags" for function symbol node, unless its prepared
   flags have 100h.  flags is 18h, or 98h for an interrupt function, for symbols with
   prepared flag 20h; else 0.  1.01: the debug id read in place */
void DUMP_NODE(u16 node)
{
    u16 name = PREPARE_SYMBOL(node);
    u16 flags = GET_PREPARED_FLAGS(name);
    if (flags & 0x100)
        return;
    u8 kind = 0;
    if (flags & 0x20)
        kind = TYPE_B(SYM_W(node, SYM_TYPE), TYPE_CALL_CONV) == CC_INTERRUPT ? 0x98 : 0x18;
    PUT_CODE_STRING(DEBUG_NODE_PREFIX_P);
    name_of(name);
    PUT_CODE_CHAR(' ');
    EMIT_DECIMAL(TYPE_W(SYM_W(node, SYM_TYPE), TYPE_DEBUG_ID));
    PUT_CODE_CHAR(' ');
    EMIT_DECIMAL(kind);
    PUT_CODE_STRING(DEBUG_SUFFIX_P);
}

/* writes "\t?debug\tC EA" + version ("05" in C++, "01" in C) + memory model with the -u
   flag in bit 3, calls DEBUG_HEADER_DONE_HOOK, then walks every name of the name hash
   table and writes a ?debug F line for each function (class 3) and, in C++, each overload
   of it.  For a class tag with class flag 1, member functions (member kind 3, not flag 80h)
   are walked too and their overloads with inline kind 1 and function flag 2 are written.
   1.01: the members in the type record; the function flags a byte */
void DUMP_FINISH(void)
{
    PUT_CODE_STRING(DEBUG_PREFIX_P);
    EMIT_HEX_BYTE(234);
    PUT_CODE_STRING(CPP_MODE ? C56_VERSION_EXTENDED_P : C56_VERSION_BASE_P);
    EMIT_HEX_BYTE((u16)((i16)(i8)OPTION_MEMORY_MODEL | ((i16)(i8)OPTION_UNDERSCORES << 3)));
    PUT_CODE_STRING(DEBUG_SUFFIX_P);
    CALL_FAR0(DEBUG_HEADER_DONE_HOOK);
    for (i16 bucket = 0; bucket < 1024; ++bucket)
        for (u16 chain = NAME_HASH_TABLE_AT(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 head = NAME_W(chain, NAME_SYMBOLS); head; head = SYM_W(head, SYM_NEXT)) {
                u16 node = head;
                do {
                    switch (STORAGE_CLASS(node)) {
                    case SC_STATIC:
                        if (TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND) == TK_FUNCTION)
                            DUMP_NODE(node);
                        break;
                    case SC_TAG: {
                        u16 type = SYM_W(node, SYM_TYPE);
                        if (!CPP_MODE || !(EXPR_FLAGS_AT(TYPE_W(type, TYPE_KIND)) & KF_STRUCT) ||
                            !(TYPE_B(type, TAG_CLASS_FLAGS) & 1))
                            break;
                        for (u16 member = TAG_W(type, TAG_MEMBERS); member; member = MEMBER_W(member, MEMB_NEXT)) {
                            if ((MEMBER_B(member, MEMB_FLAGS) & MBF_KIND) != MBK_FUNCTION ||
                                (MEMBER_B(member, MEMB_FLAGS) & 128) != 0)
                                continue;
                            for (u16 associated = MEMBER_W(member, MEMB_VALUE); associated;
                                 associated = SYM_W(associated, SYM_NEXT_OVERLOAD))
                                if ((SYM_B(associated, SYM_INLINE_ACCESS) & 3) == 1 &&
                                    (SYM_B(associated, SYM_FUNC_FLAGS) & 2))
                                    DUMP_NODE(associated);
                        }
                        break;
                    }
                    }
                } while (CPP_MODE && TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND) == TK_FUNCTION &&
                         (node = SYM_W(node, SYM_NEXT_OVERLOAD)) != 0);
            }
}
