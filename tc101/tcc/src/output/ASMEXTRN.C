/* target: ovr165_C218UNIT */
/* Role: assembly text output (-S): externals and COMM declarations, function debug
   information, hex byte lists, symbol names. Entry points: EMIT_HEX_BYTE_LIST,
   EMIT_ASM_EXTERNALS, EMIT_ASM_SYMBOL_NAME. Map of all sources: docs/SOURCE-MAP.md. */
/* Original CO06D (ovr_1dbb_afa6) as one source. */
/* opts: -mm -G -O -Z -p -Y -a */
#include <dos.h>
#include "RTL.H"
#include "DATA.H"
#include "POOL.H"
#include "SYMKIND.H"



/* Overview: pieces of the assembly-text writer used when BCC writes a .asm file (-S, or
   -B where TASM assembles it). They are reached through the back end's hook table, not
   called by name. ASMSYMS.C does the same work on the C++ symbol records; this file
   reads the C front end's records (CSYM_POOL_SEG). Text goes out through
   PUT_CODE_STRING/PUT_CODE_CHAR; most literal strings are named by their DS offset
   (TEXT(0x....)), with their contents noted below.
   - EMIT_HEX_BYTE_LIST writes a debug record as "?debug C xx,xx,..." lines, the TASM
     directive that copies bytes into an object COMENT record.
   - EMIT_ASM_EXTERNALS walks the module's symbol records (the C_GLOBAL_SCOPE list in
     CSYM_POOL_SEG) at the end of the file and writes extrn, COMM, public, publicdll and
     equ lines, then the per-function ?debug lines when -v is on.
   - EMIT_ASM_SYMBOL_NAME writes how a symbol is spelled in the assembly text.
   CSYM_CLASS values as this file uses them: 1 public, 2 external, 3 defined here and
   written under its plain name (probably the module's own functions and variables),
   4 static data addressed from the d@ / b@ base labels. CSYM_FLAGS bits
   used: 0x80/0x40 used or assigned, 0x400 pascal name (upper case), 0x800 communal
   (COMM), 0x2000 name written with a leading '@' (probably a C++ mangled name).
   The register pseudo-variables (_SI, _DI, _BX, _ES) are kept as written for byte
   matching; ES_W/ES_B read a word or byte at ES:offset.
   1.01 (TCC.EXE ovr165, the whole segment): no COMM and no publicdll lines; flag 0x2000
   writes a '$' after the name instead of an '@' before it. This file's strings are
   DS:3444-3498 in 1.01, in the order the code first uses them. */
extern unsigned int DEBUG_STATE;
extern unsigned int far pascal OBJ_RECORD_BUFFER(void);
extern void far pascal PUT_CODE_STRING(char far *text);
extern void far pascal EMIT_HEX_BYTE(int value);

/* ---- EMIT_HEX_BYTE_LIST (listing ovr_1dbb_afa6:FA60) ---- */
/* Writes the bytes of the current object record buffer (OBJ_RECORD_BUFFER, skipping its
   first byte) as hex values after "\t?debug\tC ", 20 per line, continued with
   "+\r\n\t?debug\tC ", ending with "\r\n". count is the record length
   (OBJ_WRITE_RECORD calls this through OBJ_RECORD_HOOK in assembly mode); the first byte,
   the COMENT attribute, is skipped, so count - 1 bytes are written. Unless the first
   byte written (the comment class) is E6h, DEBUG_STATE is set to FFFFh while the bytes
   are written, and restored after. */
void far pascal EMIT_HEX_BYTE_LIST(int count)
{
    unsigned int saved;
    register int out_count;

    saved = DEBUG_STATE;
    _AX = OBJ_RECORD_BUFFER();
    _AX++;
    _SI = _AX;
    if (*((unsigned char near *)_SI) != 0xE6)
        DEBUG_STATE = 0xFFFF;
    PUT_CODE_STRING((char far *)MK_FP(_DS, (unsigned)STR_DEBUG_C));
    out_count = 0;
output_loop:
    EMIT_HEX_BYTE(*((signed char near *)_SI));
    out_count++;
    _SI++;
    count--;
    if (count <= 1)
        goto done;
    if (out_count < 20)
        goto output_loop;
    PUT_CODE_STRING((char far *)MK_FP(_DS, (unsigned)(STR_DEBUG_C_2)));
    out_count = 0;
    goto output_loop;
done:
    PUT_CODE_STRING((char far *)MK_FP(_DS, (unsigned)STR_CR_NL));
    DEBUG_STATE = saved;
}

static void near pascal EMIT_ASM_FUNCTION_DEBUG(unsigned int records);
extern unsigned int SCOPE_POOL_SEG; extern unsigned int NAME_POOL_SEG;
extern unsigned char OPTION_SOURCE_DEBUG;
extern signed char OPTION_UNDERSCORES;

/* ---- EMIT_ASM_EXTERNALS (listing ovr_1dbb_afa6:FAC3) ---- */
/* 1.01: near pointers, starting at kind 1 (push ds; push word [bx+558Ah] with bx the
   kind times 2; the table is DS:558C), as ASMSYMS.H declares it. */
extern char near * near ASM_TYPE_NAME_TABLE[];
extern void (far pascal *NAME_HOOK)(unsigned int);
extern unsigned char (far pascal *SYMBOL_ELEMENT_KIND_HOOK)(unsigned int);
extern void far pascal PUT_CODE_CHAR(unsigned int);
extern void far pascal PUT_CODE_STRING(char far *);
extern void far pascal EMIT_SIGNED_DECIMAL(unsigned int);
#define TEXT(n) ((char near *)(n))
/* End-of-module declarations for every used or assigned symbol (flags 0xC0):
   external (class 2): "\textrn\tname:type" with the type word from ASM_TYPE_NAME_TABLE
   ("near" for a function placed in a segment), or a COMM declaration for a communal
   variable, with the element size and count of an array; public (class 1):
   "\tpublic\tname" or "\tpublicdll\tname" for an exported function (type flag 0x80); it
   then falls into the class-3 case on purpose. Class 3 at segment 0: "name\tequ\ts@+n",
   a name inside the string-literal block s@. Last, a class-3 symbol whose public
   assembly spelling differs from its plain name (a pascal name with lower-case letters,
   or any name under -u) gets "public-spelling\tequ\tname"; the class byte is changed to 1
   and back to 3 so NAME_HOOK writes both spellings. */
/* 1.01: no COMM declarations (no CSYM_FLAGS 0x800 test, no EMIT_COMM_DECLARATION) and no
   publicdll (no _export): externals are always "extrn name:type" (00AB) and publics
   "public name" (00F5). The C type record's kind is TYPE_C_KIND (cmp byte [es:bx],12h).
   number is no longer in a frame slot (the compiler gives it DI, which the COMM loop
   used in 2.0: sub sp,6), and it is an int: table[number-1] is then
   push word [bx+558Ah], where an unsigned index adds a dec bx. */
void far pascal EMIT_ASM_EXTERNALS(void)
{
    int number;
    unsigned int first;
    char far *p;
    _BX=C_GLOBAL_SCOPE;
    _ES=SCOPE_POOL_SEG;
    first=ES_W(_BX,SCOPE_TAGS);
    _SI=first;
    while (_SI) {
        _ES=CSYM_POOL_SEG;
        if (!(ES_W(_SI,CSYM_FLAGS)&CSF_USED_ASSIGNED)) goto next;
        _ES=CSYM_POOL_SEG;
            /* Note: case 1 has no break and continues into case 3. */
        switch ((unsigned int)ES_B(_SI,CSYM_CLASS)) {
        case SC_EXTERN:
            PUT_CODE_STRING(TEXT(STR_EXTRN));
            NAME_HOOK(_SI);
            PUT_CODE_CHAR(0x3A);
            number=SYMBOL_ELEMENT_KIND_HOOK(_SI);
            if (number==18 && CSYM_W(_SI,CSYM_SEGMENT)!=0xFFFF)
                PUT_CODE_STRING(TEXT(STR_NEAR_3));
            else PUT_CODE_STRING(ASM_TYPE_NAME_TABLE[number-1]);
            PUT_CODE_STRING(TEXT(STR_CR_NL));
            break;
        case SC_GLOBAL:
            PUT_CODE_STRING(TEXT(STR_PUBLIC_2));
            NAME_HOOK(_SI);
            PUT_CODE_STRING(TEXT(STR_CR_NL));
        case SC_STATIC:
            _ES=CSYM_POOL_SEG;
            if (ES_W(_SI,CSYM_SEGMENT)==0) {
                _BX=CSYM_W(_SI,CSYM_TYPE);
                _ES=TYPE_POOL;
                if (ES_B(_BX,TYPE_C_KIND)!=TK_FUNCTION) {
                    NAME_HOOK(_SI);
                    PUT_CODE_STRING(TEXT(STR_EQU_S));
                    _ES=CSYM_POOL_SEG;
                    EMIT_SIGNED_DECIMAL(ES_W(_SI,CSYM_OFFSET));
                    PUT_CODE_STRING(TEXT(STR_CR_NL));
                }
            }
            break;
        }
        _ES=CSYM_POOL_SEG;
        if (ES_B(_SI,CSYM_CLASS)!=SC_STATIC) goto next;
        if (ES_W(_SI,CSYM_SEGMENT)==0) goto next;
        if (ES_W(_SI,CSYM_FLAGS)&CSF_PASCAL) {
            _BX=ES_W(_SI,CSYM_NAME);
            _ES=NAME_POOL_SEG;
            _BX=ES_W(_BX,NAME_TEXT_BANK);
            _AX=*((unsigned int near *)_BX);
            _BX=CSYM_W(_SI,CSYM_NAME);
            _ES=NAME_POOL_SEG;
            _DX=ES_W(_BX,NAME_TEXT_OFFSET);
            p=(char far *)MK_FP(_AX,_DX);
            while (*p) {
                if (CTYPE_BY_CHAR[(int)*p]&8) break;
                ++p;
            }
            if (*p==0) goto next;
        } else if (OPTION_UNDERSCORES==0) goto next;
        _ES=CSYM_POOL_SEG;
        ES_B(_SI,CSYM_CLASS)=SC_GLOBAL;
        NAME_HOOK(_SI);
        PUT_CODE_STRING(TEXT(STR_EQU));
        _ES=CSYM_POOL_SEG;
        ES_B(_SI,CSYM_CLASS)=SC_STATIC;
        NAME_HOOK(_SI);
        PUT_CODE_STRING(TEXT(STR_CR_NL));
next:
        _ES=CSYM_POOL_SEG;
        _SI=ES_W(_SI,CSYM_NEXT);
    }
    /* first: the head of the symbol list walked above. */
    if (OPTION_SOURCE_DEBUG) EMIT_ASM_FUNCTION_DEBUG(first);
}
#undef TEXT

extern signed char  OPTION_MEMORY_MODEL;
extern void (far pascal *DEBUG_HEADER_DONE_HOOK)(void);
extern void far pascal PUT_CODE_STRING(char far *);
extern char far *far pascal NAME_TEXT_COPY(unsigned int);
extern void far pascal PUT_CODE_CHAR(unsigned int);
extern void far pascal EMIT_DECIMAL(unsigned int);

/* ---- EMIT_ASM_FUNCTION_DEBUG (listing ovr_1dbb_afa6:FD26) ---- */
#define RECORD_TYPE(r) FAR_W(CSYM_POOL_SEG,(r),CSYM_TYPE)
/* With -v: writes "\t?debug\tC EA01mm" (a Turbo Debugger header comment: class EAh,
   version 01, memory model with the -u flag in bit 3), calls DEBUG_HEADER_DONE_HOOK, then
   one "\t?debug\tF name typeindex flags" line per function of class 3 in the list
   records. flags is 18h or 98h (type pointer qualifier 4) for symbols with CSYM_FLAGS
   bit 0x20, else 0. */
static void near pascal EMIT_ASM_FUNCTION_DEBUG(unsigned int records)
{
    unsigned char flag;
    register unsigned int record;
    PUT_CODE_STRING(STR_DEBUG_C);
    EMIT_HEX_BYTE(0xEA);
    PUT_CODE_STRING(STR_01);
    EMIT_HEX_BYTE(OPTION_MEMORY_MODEL|(OPTION_UNDERSCORES<<3));
    PUT_CODE_STRING(STR_CR_NL);
    DEBUG_HEADER_DONE_HOOK();
    for(record=records;record!=0;record=CSYM_W(record,CSYM_NEXT)) {
        if(CSYM_B(record,CSYM_CLASS)!=SC_STATIC) continue;
        if(TYPE_B(RECORD_TYPE(record),TYPE_C_KIND)!=TK_FUNCTION) continue;  /* 1.01: TYPE_C_KIND (cmp byte [es:bx],12h) */
        flag=0;
        if(CSYM_W(record,CSYM_FLAGS)&CSF_DEFINED)
            flag |= TYPE_B(RECORD_TYPE(record),TYPE_C_PTR_QUALS)==4 ? 0x98 : 0x18;
        PUT_CODE_STRING(STR_DEBUG_F);
        PUT_CODE_STRING(NAME_TEXT_COPY(CSYM_W(record,CSYM_NAME)));
        PUT_CODE_CHAR(0x20);
        EMIT_DECIMAL(TYPE_W(RECORD_TYPE(record),TYPE_C_DEBUG_INDEX));
        PUT_CODE_CHAR(0x20);
        EMIT_DECIMAL(flag);
        PUT_CODE_STRING(STR_CR_NL);
    }
}
#undef RECORD_TYPE

extern unsigned int NAME_POOL_SEG;
extern unsigned char (far pascal *SYMBOL_ELEMENT_KIND_HOOK)(unsigned int);
extern void far pascal PUT_CODE_STRING(char far *);
extern void far pascal PUT_CODE_CHAR(unsigned int);
extern void far pascal EMIT_DECIMAL(unsigned int);

/* ---- EMIT_ASM_SYMBOL_NAME (listing ovr_1dbb_afa6:FE31) ---- */
#define TEXT(n) ((char near *)(n))
#define NAME_WORD(r,n) FAR_W(NAME_POOL_SEG,FAR_W(CSYM_POOL_SEG,(r),CSYM_NAME),(n))
/* Writes the assembly spelling of symbol record node. Class 4: "d@+n" (in the data
   segment) or "b@+n" (BSS), with "w" before the "+" when SYMBOL_ELEMENT_KIND_HOOK gives
   a kind above 2. Other classes: the name is copied to BCC_DEBUG_NAME (DS:5F50); class 3
   as it is; a pascal name (0x400) in upper case; else with a leading '@' (flag 0x2000)
   or '_' (under -u). */
/* 1.01: the name is copied to BCC_DEBUG_NAME first, for every class (0330), and class 3
   is tested before class 4; a name with flag 0x2000 is written with a '$' after it
   (03FA: PUT_CODE_STRING(p), then PUT_CODE_CHAR(24h)), not an '@' before it. */
void far pascal EMIT_ASM_SYMBOL_NAME(register unsigned int node)
{
    char far *p;
    p=STRING_COPY(TEXT(BCC_DEBUG_NAME),(char far *)MK_FP(
        *((unsigned int near *)NAME_WORD(node,4)),NAME_WORD(node,2)));
    if (CSYM_B(node,CSYM_CLASS)==SC_STATIC)
        PUT_CODE_STRING(p);
    else if (CSYM_B(node,CSYM_CLASS)==SC_LOCAL_STATIC) {
        if (CSYM_W(node,CSYM_SEGMENT)==DATA_SEGMENT_ID) PUT_CODE_STRING(TEXT(STR_D));
        else PUT_CODE_STRING(TEXT(STR_B));
        if (SYMBOL_ELEMENT_KIND_HOOK(node)>TK_UCHAR) PUT_CODE_CHAR(0x77);
        PUT_CODE_CHAR(0x2B);
        EMIT_DECIMAL(CSYM_W(node,CSYM_OFFSET));
    } else if (CSYM_W(node,CSYM_FLAGS)&CSF_PASCAL) {
        while (*p) {
            PUT_CODE_CHAR(RTL_TOUPPER((int)*p));
            ++p;
        }
    } else if (CSYM_W(node,CSYM_FLAGS)&CSF_AT_NAME) {
        PUT_CODE_STRING(p);
        PUT_CODE_CHAR(0x24);
    } else {
        if (OPTION_UNDERSCORES) PUT_CODE_CHAR(0x5F);
        PUT_CODE_STRING(p);
    }
}
#undef TEXT
#undef NAME_WORD
