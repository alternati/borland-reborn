/* hpowntag.c: from tc101/tcc/src/heap/HPOWNTAG.C (resident, seg002): owner tags group heap
   blocks so that a part of the compiler can free all its blocks at once.  OWNER_TAG_BITMAP
   holds 256 bits, one per tag, set while the tag is in use; tag 0 is reserved (its bit is
   set in the initial data).  ALLOCATE_OWNER_TAG takes the first clear bit, 0 when every tag
   is in use.

   Carried from bc20/port/src/heap/hpowntag.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): ALLOCATE_OWNER_TAG (1.01's asm operands qualified with DGROUP:); the
   file's other functions are not translated yet.

   1.01: OWNER_TAG_BITMAP is TCC's DS:0686 (globals.h); bc20/port's C named BCC's DS:06DA in
   a #define of its own, left out here.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   FREE_OWNER_TAG (1.01's source says it in other statements).

   1.01: FREE_OWNER_TAG takes an int and uses its low byte (2.0: a char). */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "pool.h"
#include "fields.h"
#include "msg.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"

u8 ALLOCATE_OWNER_TAG(void)
{
    for (u16 word = 0; word < 16; word++) {
        farptr p = fp_add(OWNER_TAG_BITMAP_P, word * 2);
        if (W(p) == 0xFFFF)
            continue;
        for (u16 bit = 0; bit < 16; bit++)
            if (!(W(p) >> bit & 1)) {
                W(p) |= (u16)(1u << bit);
                return (u8)(word * 16 + bit);
            }
    }
    return 0;
}


void FREE_OWNER_TAG(u16 tag)    /* 1.01: an int parameter, its low byte used (2.0: char) */
{
    FREE_TAG_NODES(tag);
    B(fp_add(OWNER_TAG_BITMAP_P, (u8)tag >> 3)) &= (u8)~(1u << (tag & 7));
}
