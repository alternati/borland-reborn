/* classdef.c: from tc101/tcc/src/cpp/CLASSDEF.C (overlay ovr117).

   Carried from bc20/port/src/cpp/classdef.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   TYPE_SCOPE (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "fields.h"
#include "exprop.h"

#define SPEC_LOW(p) (u16)(B(p) | (B(fp_add((p), 1)) << 8))

#define SPEC_THIRD(p) B(fp_add((p), 2))
#define TOKEN_TYPE W(TOKEN_TYPE_P)

/* an access specifier followed by ':' sets SCOPE_STATE (not allowed in a union) */
void TYPE_SCOPE(void)
{
    if (CLASS_KEY_TOKEN == 0x43)
        REPORT_CURRENT_TOKEN(MSG_ACCESS_SPECIFIER_FOUND);
    if (CURRENT_TOKEN == TOK_PRIVATE)
        SCOPE_STATE = 2;
    else if (CURRENT_TOKEN == TOK_PROTECTED)
        SCOPE_STATE = 1;
    else
        SCOPE_STATE = 0;
    PEEK_TOKEN();
    if (TOKEN_TYPE != 0x21)
        REPORT_CURRENT_TOKEN(MSG_EXPECTED_AFTER);
    else
        ADVANCE_TOKEN();
    ADVANCE_TOKEN();
}
