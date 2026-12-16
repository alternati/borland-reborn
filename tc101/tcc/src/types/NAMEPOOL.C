/* target: ovr101_C140UNIT */
/* opts: -mm -G- -O -Z -p -Y -a */
/* Role: types and symbols: the symbol-name pool: hashes and interns names, copying new name
   text into pool banks. Entry points: BCC_SYMBOL_CREATE, COPY_NAME_TO_BANK. Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: the identifier table. Every identifier, keyword and macro name the compiler
   sees is turned into one name record by BCC_SYMBOL_CREATE, so that two spellings of the
   same name always give the same record number and later code can compare names as
   16-bit numbers. Callers: the lexer for each identifier, the start-up code that enters
   the keywords (driver/INITTYPE.C, with their token code as value), the preprocessor
   for macro names, and code that invents names (GENERATE_TEMP_NAME in
   expr/EXPRPOOL.C, the C symbol table in types/CSYMTAB.C, the inline assembler).
   Data: NAME_HASH_TABLE (1024 chain heads), the two parallel 6-byte record pools
   NAME_POOL_SEG and HASH_CHAIN_LINK_SEG described below, and the text banks C31_BANKS
   with CURRENT_BANK_INDEX, which this file advances when a bank is nearly full (64K
   segments, so text never crosses a segment). Names are never removed. */
/* 1.01: carried from bc20/bcc's types/NAMEPOOL.C (ovr104_C140UNIT), which the carry
   survey did not pair (TCC.EXE's ovr101 was listed as code with no BCC module): 2.0
   rewrote both functions with inline assembly (strlen, block copy and compare loops; -B),
   so no instruction of theirs is left to align. 1.01's file is plain C: it measures,
   copies and compares the text with the run-time helpers STRING_LENGTH, STRING_COPY and
   COMPARE_NAME, and needs neither -B nor TASM.
   Built with -G- (as CPPFINAL.C): BCC_SYMBOL_CREATE's 'return node' in the chain search
   is cross-jumped into the one after the first allocation (TCC.EXE: jne +2; jmp 0178h).
   CROSS_JUMP_PASS (CROSSJMP.C) stops at a jumping predecessor when optimising for speed,
   so under -G the two returns stay apart. */
#include <dos.h>
#include "DATA.H"
#include "POOL.H"
#include "STRUCTS.H"
#include "POOL.H"
#include "FIELDS.H"

extern struct Pool near C31_BANKS[];
extern unsigned int NAME_POOL_SEG,HASH_CHAIN_LINK_SEG;
extern unsigned int NAME_HASH_TABLE[];
extern void far pascal POOL_INIT(unsigned int far *pool,int units);
extern unsigned int far pascal POOL_ALLOC(unsigned int far *pool,unsigned int size);
extern unsigned int far pascal STRING_LENGTH(char far *);
extern char far * far pascal STRING_COPY(char far *,char far *);
extern int far pascal COMPARE_NAME(char far *,char far *);

/* Name records live at the same offset in two pools, which are always
   allocated in lockstep (6 bytes each, initialised alike in SYMSCANC), so
   only the NAME_POOL_SEG allocation's offset is kept.
   HASH_CHAIN_LINK_SEG: +0 hash-chain link, +2 macro definition (0 if none),
               +4 value (token or keyword code).
   NAME_POOL_SEG: +0 head of the symbols bound to this name, +2 offset of the
               text, +4 near pointer to its C31_BANKS entry. */

/* The bank entry that new text goes to. */
#define CURRENT_BANK C31_BANKS[CURRENT_BANK_INDEX]
/* The next bank entry: every use advances CURRENT_BANK_INDEX. */
#define NEXT_BANK C31_BANKS[++CURRENT_BANK_INDEX]

/* Copy the text, with its NUL, into the current pool bank, opening the next
   bank when used+length reaches 0xFF00. Returns the far pointer
   bank:offset, the bank as a near pointer to its C31_BANKS entry in the high
   word and the offset of the copy within bank->segment in the low word
   (stored as NAME_TEXT_OFFSET and the bank pointer of the name record). */
/* 1.01: public and far (TCC.EXE's overlay has a stub entry for offset 0, and
   BCC_SYMBOL_CREATE calls it with push cs; call near); 2.0: static near, and given
   the length by its caller. */
/* 1.01: TCC.EXE advances CURRENT_BANK_INDEX four times when a bank fills (twice
   before setting capacity and used, once before clearing extra, once in the
   POOL_INIT argument), and only the fourth bank entry is initialised by POOL_INIT;
   written here as a NEXT_BANK macro used in each statement. 2.0 advances it once.
   Only 'length' is in a register (SI); 'bank' and 'offset' stay on the stack, which
   -r would not leave them (DI for 'bank'): -rd for this function. */
#pragma option -rd
void far * far pascal COPY_NAME_TO_BANK(char far *text)
{
    register unsigned int length;
    struct Pool near *bank;
    unsigned int offset;

    length=STRING_LENGTH(text)+1;
    if(CURRENT_BANK.unit+length>=0xFF00) {
        NEXT_BANK.unit=NEXT_BANK.step=1;
        NEXT_BANK.used=0;
        POOL_INIT(&NEXT_BANK.segment,1);
    }
    bank=&CURRENT_BANK;
    offset=POOL_ALLOC(&CURRENT_BANK.segment,length);
    STRING_COPY(MK_FP(bank->segment,offset),text);
    return MK_FP(bank,offset);
}
#pragma option -r

/* Return the record for the name text, creating it with value if it is
   new. */
/* 1.01: the hash is 2.0's taken over the length without the NUL (STRING_LENGTH): for
   two or more characters the length, the first two bytes and the last two
   characters, otherwise the first character, sign-extended. One local holds the
   length and then the hash (TCC.EXE: [bp-2] for both). The chain is searched in C
   with COMPARE_NAME (2.0: inline asm). */
unsigned int far pascal BCC_SYMBOL_CREATE(char far *text,unsigned int value)
{
    int hash;
    register unsigned int node;
    register unsigned int created;

    hash=STRING_LENGTH(text);
    if(hash>1)
        hash=((hash<<6)+*(unsigned int far *)text
              +(*(unsigned int far *)&text[hash-2]<<3))&0x3FF;
    else
        hash=*text;
    /* bucket empty: the new record becomes the chain head */
    if(NAME_HASH_TABLE[hash]==0) {
        node=POOL_ALLOC(&NAME_POOL_SEG,NAME_RECSIZE);
        POOL_ALLOC(&HASH_CHAIN_LINK_SEG,HLINK_RECSIZE);
        NAME_HASH_TABLE[hash]=node;
        HLINK_W(node,HLINK_NEXT)=0;
        NAME_W(node,NAME_SYMBOLS)=0;
        HLINK_W(node,HLINK_MACRO)=0;
        HLINK_W(node,HLINK_TOKEN)=value;
        *(void far * far *)MK_FP(NAME_POOL_SEG,node+NAME_TEXT_OFFSET)=COPY_NAME_TO_BANK(text);
        return node;
    }
    /* chain search; the compare includes the NUL */
    node=NAME_HASH_TABLE[hash];
    for(;;) {
        if(COMPARE_NAME(MK_FP(((struct Pool near *)NAME_W(node,NAME_TEXT_BANK))->segment,
                              NAME_W(node,NAME_TEXT_OFFSET)),text)==0)
            return node;
        if(HLINK_W(node,HLINK_NEXT)==0) break;
        node=HLINK_W(node,HLINK_NEXT);
    }
    /* not found: node is the last record of the chain; append a new one */
    created=POOL_ALLOC(&NAME_POOL_SEG,NAME_RECSIZE);
    POOL_ALLOC(&HASH_CHAIN_LINK_SEG,HLINK_RECSIZE);
    HLINK_W(node,HLINK_NEXT)=created;
    HLINK_W(created,HLINK_NEXT)=0;
    NAME_W(created,NAME_SYMBOLS)=0;
    HLINK_W(created,HLINK_MACRO)=0;
    HLINK_W(created,HLINK_TOKEN)=value;
    *(void far * far *)MK_FP(NAME_POOL_SEG,created+NAME_TEXT_OFFSET)=COPY_NAME_TO_BANK(text);
    return created;
}
