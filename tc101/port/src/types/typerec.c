/* typerec.c: from tc101/tcc/src/types/TYPEREC.C (overlay ovr133): the C-mode type records
   (TYPE_POOL records in the "C layout", TYPE_C_* fields) and the storage of huge arrays.

   Carried from bc20/port/src/types/typerec.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): GET_TYPE_FLAGS_ALT (1.01's source naming fields and constants that
   2.0's wrote as offsets and numbers); the file's other functions are not translated yet.

   1.01: the C layout's fields after the kind byte are one byte further on than 2.0's
   (../tcc/src/include/README.md): GET_TYPE_FLAGS_ALT reads TYPE_C_FUNC_FLAGS, byte 9 here
   (byte 8 in 2.0), by its name in fields.h. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"

#define TP(n) MK_FP(TYPE_POOL, (n))

i16 GET_TYPE_FLAGS_ALT(u16 node) { return SB(TP(node + TYPE_C_FUNC_FLAGS)); }
