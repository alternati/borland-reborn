/* segnames.c: from tc101/tcc/src/driver/SEGNAMES.C (overlay ovr107): names and set-up that
   depend on the memory model and the -z options, done once per module when the back end
   starts, plus a few small services used later, among them BCC_INTERN_STRING, which copies
   a string into STRING_POOL_SEG.

   Carried from bc20/port/src/driver/segnames.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_INTERN_STRING (1.01's STRING_POOL_SEG a plain word where 2.0's is
   a structure's member); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ADD_EXIT_ENTRY, ADD_STARTUP_ENTRY, BCC_TOKEN_FLAG, REGISTER_NAME (the source the same).

   1.01: a pseudo-register entry (struct C9Token) is 8 bytes, its 7 padded under -a (2.0:
   7), so REGISTER_NAME and BCC_TOKEN_FLAG step by PREG_RECSIZE. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

#define POOL_TEXT(offset) MK_FP(STRING_POOL_SEG, (offset))

/* copies text into the string pool and returns its offset there */
u16 BCC_INTERN_STRING(farptr text)
{
    u16 offset = POOL_ALLOC(STRING_POOL_SEG_P, STRING_LENGTH(text) + 1);
    STRING_COPY(POOL_TEXT(offset), text);
    return offset;
}


/* #pragma startup: function, then priority.  Interns the segment and class names _INIT_
   and INITDATA on first use */
void ADD_STARTUP_ENTRY(u16 function, u16 priority)
{
    if (SYMBOL_A1 == 0) {
        SYMBOL_A1 = BCC_INTERN_STRING(NAME_A1_P);
        SYMBOL_A2 = BCC_INTERN_STRING(NAME_A2_P);
    }
    EMIT_STARTUP_EXIT_RECORD(function, (u8)priority, SYMBOL_A1, SYMBOL_A2);
}

/* #pragma exit: as ADD_STARTUP_ENTRY with _EXIT_ and EXITDATA */
void ADD_EXIT_ENTRY(u16 function, u16 priority)
{
    if (SYMBOL_B1 == 0) {
        SYMBOL_B1 = BCC_INTERN_STRING(NAME_B1_P);
        SYMBOL_B2 = BCC_INTERN_STRING(NAME_B2_P);
    }
    EMIT_STARTUP_EXIT_RECORD(function, (u8)priority, SYMBOL_B1, SYMBOL_B2);
}

/* a pseudo-register table entry */
#define PREG_RECSIZE 8   /* 1.01: struct C9Token, 7 bytes padded to 8 under -a (2.0: 7) */
#define PREG(i) fp_add(PSEUDO_REGISTER_TABLE_P, (i) * PREG_RECSIZE)
#define PREG_NAME(e) W(e)
#define PREG_FLAGS(e) W(fp_add((e), 2))
#define PREG_TYPE(e) SB(fp_add((e), 4))
#define PREG_CODE(e) SB(fp_add((e), 5))

/* the lower-case assembler name ("ax", "dl" ...) of register number kind for an operand of
   type kind suffix (the pseudo-register entry whose register field is kind and whose type
   is suffix), built in TOKEN_TEXT from the entry's name without its leading '_'; 0 when
   there is no such entry */
farptr REGISTER_NAME(i8 kind, i8 suffix)
{
    for (farptr entry = PREG(0); PREG_NAME(entry); entry = fp_add(entry, PREG_RECSIZE))
        if (PREG_FLAGS(entry) == (u16)(i16)kind && PREG_TYPE(entry) == suffix) {
            TOKEN_TEXT_AT(2) = 0;
            TOKEN_TEXT_AT(0) = (i8)TOLOWER(SB(DSPTR(PREG_NAME(entry) + 1)));
            TOKEN_TEXT_AT(1) = (i8)TOLOWER(SB(DSPTR(PREG_NAME(entry) + 2)));
            return TOKEN_TEXT_P;
        }
    return 0;
}

/* the debugger register code of the first pseudo-register entry for register number kind,
   or 0 (for register variables in Turbo Debugger records) */
i16 BCC_TOKEN_FLAG(i8 kind)
{
    for (farptr entry = PREG(0); PREG_NAME(entry); entry = fp_add(entry, PREG_RECSIZE))
        if (PREG_FLAGS(entry) == (u16)(i16)kind)
            return PREG_CODE(entry);
    return 0;
}
