/* asmextrn.c: from tc101/tcc/src/output/ASMEXTRN.C (overlay ovr165): pieces of the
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
   file's other functions are not translated yet.

   Stage 10c part 9 writes the rest from 1.01's source, bc20/port's C read beside it:
   EMIT_ASM_FUNCTION_DEBUG, EMIT_ASM_SYMBOL_NAME (carry.tsv: similar) and EMIT_ASM_EXTERNALS
   (carry.tsv: absent, the code rewritten).  1.01 differences: externals are always "extrn
   name:type" and publics "public name" (2.0 also writes COMM and publicdll lines);
   ASM_TYPE_NAME_TABLE holds near pointers from kind 1; a CSF_AT_NAME name gets a '$' after
   it (2.0 an '@' before); the function's flags tested by CSF_DEFINED; the C layout's
   TYPE_C_KIND, TYPE_C_CALL_CONV and TYPE_C_DEBUG_INDEX. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

#define DEBUG_STATE W(DEBUG_STATE_P)
#define OPTION_SOURCE_DEBUG B(OPTION_SOURCE_DEBUG_P)
#define OPTION_UNDERSCORES SB(OPTION_UNDERSCORES_P)
#define OPTION_MEMORY_MODEL SB(OPTION_MEMORY_MODEL_P)
#define SC_GLOBAL 1
#define SC_EXTERN 2
#define SC_STATIC 3
#define SC_LOCAL_STATIC 4
#define CSF_DEFINED 0x20
#define CSF_PASCAL 0x400
#define CSF_AT_NAME 0x2000
#define CSF_USED_ASSIGNED 0xC0
#define CC_INTERRUPT 4
/* 1.01's ASM_TYPE_NAME_TABLE: near pointers, from kind 1 */
#define ASM_TYPE_NAME(kind) DSPTR(ASM_TYPE_NAME_TABLE_AT((kind) - 1))

static void name_of(u16 symbol) { CALL_FAR(NAME_HOOK, A16(symbol)); }
static u8 element_kind(u16 symbol) { return (u8)CALL_FAR(SYMBOL_ELEMENT_KIND_HOOK, A16(symbol)); }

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

/* end-of-module declarations for every used or assigned symbol of the C global scope:
   external (class 2) "\textrn\tname:type", with "near" for a function placed in a segment;
   public (class 1) "\tpublic\tname", falling into the class-3 case; class 3 at segment 0
   "name\tequ\ts@+n"; then a class-3 symbol whose public spelling differs from its plain name
   (a pascal name with lower-case letters, or any name under -u) gets
   "public-spelling\tequ\tname", the class byte set to 1 and back to 3 so NAME_HOOK writes
   both spellings.  Then, under -v, the function debug lines.  1.01: no COMM or publicdll */
void EMIT_ASM_EXTERNALS(void)
{
    u16 first = SCOPE_W(C_GLOBAL_SCOPE, SCOPE_C_SYMBOLS);
    for (u16 sym = first; sym; sym = CSYM_W(sym, CSYM_NEXT)) {
        if (!(CSYM_W(sym, CSYM_FLAGS) & CSF_USED_ASSIGNED))
            continue;
        switch (CSYM_B(sym, CSYM_CLASS)) {
        case SC_EXTERN: {
            PUT_CODE_STRING(STR_EXTRN_P);
            name_of(sym);
            PUT_CODE_CHAR(':');
            i16 number = element_kind(sym);
            if (number == TK_FUNCTION && CSYM_W(sym, CSYM_SEGMENT) != 0xFFFF)
                PUT_CODE_STRING(STR_NEAR_3_P);
            else
                PUT_CODE_STRING(ASM_TYPE_NAME(number));
            PUT_CODE_STRING(STR_CR_NL_P);
            break;
        }
        case SC_GLOBAL:
            PUT_CODE_STRING(STR_PUBLIC_2_P);
            name_of(sym);
            PUT_CODE_STRING(STR_CR_NL_P);
            /* fall through */
        case SC_STATIC:
            if (CSYM_W(sym, CSYM_SEGMENT) == 0 && TYPE_B(CSYM_W(sym, CSYM_TYPE), TYPE_C_KIND) != TK_FUNCTION) {
                name_of(sym);
                PUT_CODE_STRING(STR_EQU_S_P);
                EMIT_SIGNED_DECIMAL((i16)CSYM_W(sym, CSYM_OFFSET));
                PUT_CODE_STRING(STR_CR_NL_P);
            }
            break;
        }
        if (CSYM_B(sym, CSYM_CLASS) != SC_STATIC || CSYM_W(sym, CSYM_SEGMENT) == 0)
            continue;
        if (CSYM_W(sym, CSYM_FLAGS) & CSF_PASCAL) {
            u16 name = CSYM_W(sym, CSYM_NAME);
            farptr p = MK_FP(W(DSPTR(NAME_W(name, NAME_TEXT_BANK))), NAME_W(name, NAME_TEXT_OFFSET));
            while (SB(p) && !(CTYPE_BY_CHAR_AT((i16)SB(p)) & 8))
                p = fp_add(p, 1);
            if (SB(p) == 0)
                continue;
        } else if (OPTION_UNDERSCORES == 0)
            continue;
        CSYM_B(sym, CSYM_CLASS) = SC_GLOBAL;
        name_of(sym);
        PUT_CODE_STRING(STR_EQU_P);
        CSYM_B(sym, CSYM_CLASS) = SC_STATIC;
        name_of(sym);
        PUT_CODE_STRING(STR_CR_NL_P);
    }
    if (OPTION_SOURCE_DEBUG)
        EMIT_ASM_FUNCTION_DEBUG(first);
}

/* with -v: "\t?debug\tC EA01mm" (the Turbo Debugger header comment: class EAh, version 01,
   memory model with the -u flag in bit 3), DEBUG_HEADER_DONE_HOOK, then one
   "\t?debug\tF name typeindex flags" line per function of class 3 in the list records;
   flags is 18h, or 98h for an interrupt function, for a defined one, else 0 */
void EMIT_ASM_FUNCTION_DEBUG(u16 records)
{
    PUT_CODE_STRING(STR_DEBUG_C_P);
    EMIT_HEX_BYTE(0xEA);
    PUT_CODE_STRING(STR_01_P);
    EMIT_HEX_BYTE((u16)(OPTION_MEMORY_MODEL | (OPTION_UNDERSCORES << 3)));
    PUT_CODE_STRING(STR_CR_NL_P);
    CALL_FAR0(DEBUG_HEADER_DONE_HOOK);
    for (u16 record = records; record != 0; record = CSYM_W(record, CSYM_NEXT)) {
        if (CSYM_B(record, CSYM_CLASS) != SC_STATIC)
            continue;
        if (TYPE_B(CSYM_W(record, CSYM_TYPE), TYPE_C_KIND) != TK_FUNCTION)
            continue;
        u8 flag = 0;
        if (CSYM_W(record, CSYM_FLAGS) & CSF_DEFINED)
            flag |= TYPE_B(CSYM_W(record, CSYM_TYPE), TYPE_C_CALL_CONV) == CC_INTERRUPT ? 0x98 : 0x18;
        PUT_CODE_STRING(STR_DEBUG_F_P);
        PUT_CODE_STRING(NAME_TEXT_COPY(CSYM_W(record, CSYM_NAME)));
        PUT_CODE_CHAR(' ');
        EMIT_DECIMAL(TYPE_W(CSYM_W(record, CSYM_TYPE), TYPE_C_DEBUG_INDEX));
        PUT_CODE_CHAR(' ');
        EMIT_DECIMAL(flag);
        PUT_CODE_STRING(STR_CR_NL_P);
    }
}

/* writes the assembly spelling of C symbol record node: class 4 "d@+n" (data segment) or
   "b@+n" (BSS), with "w" before the "+" for a kind above unsigned char; the name copied to
   BCC_DEBUG_NAME; class 3 as it is; a pascal name in upper case; a CSF_AT_NAME name with
   '$' after it; else with '_' before it under -u.  1.01: '$' after (2.0 '@' before) */
void EMIT_ASM_SYMBOL_NAME(u16 node)
{
    u16 name = CSYM_W(node, CSYM_NAME);
    farptr p = STRING_COPY(BCC_DEBUG_NAME_P,
                           MK_FP(W(DSPTR(NAME_W(name, NAME_TEXT_BANK))), NAME_W(name, NAME_TEXT_OFFSET)));
    if (CSYM_B(node, CSYM_CLASS) == SC_STATIC)
        PUT_CODE_STRING(p);
    else if (CSYM_B(node, CSYM_CLASS) == SC_LOCAL_STATIC) {
        if (CSYM_W(node, CSYM_SEGMENT) == DATA_SEGMENT_ID)
            PUT_CODE_STRING(STR_D_P);
        else
            PUT_CODE_STRING(STR_B_P);
        if (element_kind(node) > TK_UCHAR)
            PUT_CODE_CHAR('w');
        PUT_CODE_CHAR('+');
        EMIT_DECIMAL(CSYM_W(node, CSYM_OFFSET));
    } else if (CSYM_W(node, CSYM_FLAGS) & CSF_PASCAL) {
        for (; SB(p); p = fp_add(p, 1))
            PUT_CODE_CHAR((i16)RTL_TOUPPER(SB(p)));
    } else if (CSYM_W(node, CSYM_FLAGS) & CSF_AT_NAME) {
        PUT_CODE_STRING(p);
        PUT_CODE_CHAR('$');
    } else {
        if (OPTION_UNDERSCORES)
            PUT_CODE_CHAR('_');
        PUT_CODE_STRING(p);
    }
}
