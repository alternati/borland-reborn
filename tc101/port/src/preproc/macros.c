/* macros.c: from tc101/tcc/src/preproc/MACROS.C (overlay ovr105): the macro table.

   A macro is attached to its name: the name's record in HASH_CHAIN_LINK_SEG has a field
   HLINK_MACRO holding the offset of the definition, 0 when the name is not a macro.  A
   definition is stored in POOL_E, or in POOL_F once POOL_E would pass 64K; POOL_E offsets are
   even and POOL_F offsets odd, so the offset says which pool (input.c, BCC_INPUT_BYTE).
   Layout: the parameter count byte (FFh for an object-like macro), the body text with its
   marker bytes, zero-terminated, and in strict ANSI mode only the parameter names (kept so a
   redefinition can be checked for identical spelling).  Definitions are never freed.

   Carried from bc20/port/src/preproc/macros.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_SYMBOL_CURRENT_TEST, BCC_SYMBOL_MATCH, MACRO_LOOKUP, MACRO_REMOVE
   (the source the same); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#define NAME_LIMIT SB(NAME_LIMIT_P)
#define TOKEN_TEXT DSPTR(TOKEN_PTR)

/* undefine the macro named text */
void MACRO_REMOVE(farptr text)
{
    u16 node = BCC_SYMBOL_CREATE(text, 0);
    HLINK_W(node, HLINK_MACRO) = 0;
}

/* look up the name just scanned (in the token buffer), leave its name record in
   CURRENT_SYMBOL, and say whether it is a macro */
i16 BCC_SYMBOL_CURRENT_TEST(void)
{
    CURRENT_SYMBOL = BCC_SYMBOL_CREATE(TOKEN_TEXT, 0);
    return HLINK_W(CURRENT_SYMBOL, HLINK_MACRO) != 0;
}

/* the 1-based position of the name in the token buffer in the parameter name list at
   offset in POOL_A, or 0 if it is not a parameter (or offset is 0, no list) */
u16 MACRO_LOOKUP(u16 offset)
{
    if (offset == 0)
        return 0;
    u16 ordinal = 1;
    while (AT_B(POOL_A, offset) != 0) {
        if (BCC_SYMBOL_MATCH(MK_FP(POOL_A, offset), TOKEN_TEXT))
            return ordinal;
        ++ordinal;
        offset += STRING_LENGTH(MK_FP(POOL_A, offset)) + 1;
    }
    return 0;
}

/* compare two names over their first NAME_LIMIT significant characters */
i16 BCC_SYMBOL_MATCH(farptr first, farptr second)
{
    for (i16 count = 0; count < NAME_LIMIT; ++count) {
        if (B(first) != B(second))
            return 0;
        if (B(first) == 0)
            break;
        first = fp_add(first, 1);
        second = fp_add(second, 1);
    }
    return 1;
}
