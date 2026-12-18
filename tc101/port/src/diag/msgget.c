/* msgget.c: from tc101/tcc/src/diag/MSGGET.C (resident seg004).

   Carried from bc20/port/src/diag/diagfmt.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_MESSAGE_TEXT (1.01's source says it in other statements).

   1.01: the message image's stub is at TCC's paragraph 084Eh (bc20/port's C named BCC's
   0C5Bh). */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "variadic.h"
#include "pool.h"
#include "fields.h"
#include "msg.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"
#include "calls.h"

/* the message image's overlay stub (load-relative paragraph from symbols.tsv) */
#define BCC_MESSAGE_IMAGE_P MK_FP(0x084E + (DGROUP - DGROUP_PARA), 0)   /* 1.01: TCC's stub paragraph 084Eh (BCC's 0C5Bh) */

/* a far pointer to the printf format text of message number index; valid while the image
   stays loaded (the caller uses it at once) */
farptr BCC_MESSAGE_TEXT(u16 index)
{
    farptr table = OVR_ENSURE_IMAGE_LOADED(BCC_MESSAGE_IMAGE_P);
    return MK_FP(FP_SEG(table), W(fp_add(table, index * 2)));
}
