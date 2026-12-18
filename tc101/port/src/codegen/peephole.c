/* peephole.c: from tc101/tcc/src/codegen/PEEPHOLE.C (overlay ovr169): the redundant-load
   pass, run after register allocation when optimising.  It walks the function's code ops in
   block order and keeps, for each of the 16 registers, a slot (struct Slot, 4 bytes: the op
   whose value the register holds and the store stamp at that moment), the slots following
   PEEPHOLE_STORE_STAMP in DGROUP (TCC: DS:8182; BCC: DS:8762).  PEEPHOLE_STORE_STAMP counts
   stores and PEEPHOLE_MEMORY_STORE_STAMP is that of the last store through a pointer.

   Carried from bc20/port/src/codegen/peephole.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): CLEAR_REGISTER_SLOTS, CLEAR_SLOTS_BY_MASK (1.01's source stepping
   through struct Slot records where 2.0's stepped a word pointer by 2); the file's other
   functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"

#define SLOT_VALUE(n) W(fp_add(PEEPHOLE_STORE_STAMP_P, 2 + (i16)(n) * 4))

/* forgets the contents of all 16 register slots and the last pointer store */
void CLEAR_REGISTER_SLOTS(void)
{
    for (i16 n = 0; n < 16; ++n)
        SLOT_VALUE(n) = 0;
    PEEPHOLE_MEMORY_STORE_STAMP = 0;
}

/* forgets the slots of the registers whose bits are set in mask */
void CLEAR_SLOTS_BY_MASK(u16 mask)
{
    for (i16 n = 0; mask; ++n, mask >>= 1)
        if (mask & 1)
            SLOT_VALUE(n) = 0;
}
