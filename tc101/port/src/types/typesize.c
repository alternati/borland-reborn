/* typesize.c: from tc101/tcc/src/types/TYPESIZE.C (overlay ovr063): pointer types,
   compatibility and sizes of the C++-layout type records (TYPE_* fields of FIELDS.H, a
   different shape from the C layout of typerec.c).

   Carried from bc20/port/src/types/typesize.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): TYPE_ALIGNMENT (the source the same); the file's other functions are
   not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "protos.h"

#define BCC_PACK_FLAG B(BCC_PACK_FLAG_P)

/* 2 when word alignment is on and the type is bigger than a byte, else 1 */
u16 TYPE_ALIGNMENT(u16 type)
{
    return BCC_PACK_FLAG && TYPE_SIZE(type) > 1 ? 2 : 1;
}
