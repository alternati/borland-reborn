/* meminit.c: from tc101/tcc/src/heap/MEMINIT.C (resident segment seg005, module C5INIT):
   INIT_MEMORY_MANAGER starts the far heap at start-up: bank 0 from HEAP_START_SEG for
   HEAP_SIZE_PARAS paragraphs, with OUT_OF_MEMORY_HANDLER as its error callback; failure is
   "Out of memory" and exit 1.  Then the program image between the start-up code's region
   marks is handed to the heap (ADOPT_EXTERNAL_REGIONS), and the malloc pool is created empty
   under owner tag 42h and fixed at the low end of the heap.

   Stage 10c part 4 carries, from bc20/port/src/heap/meminit.c, TCC.EXE's code being close
   to BCC.EXE's (carry.tsv: similar): INIT_MEMORY_MANAGER (the statements differ).

   1.01: no DOS extender, so the heap's top is always HEAP_START_SEG + HEAP_SIZE_PARAS (2.0
   takes EXTENDER_HEAP_TOP when DOS_HOST_MODE is 8).  The region marks are TCC.EXE's
   one-byte placeholder overlays, whose stubs are at paragraphs 08D3h
   (INIT_REGION_START_MARK, segment-table entry 78h) and 08DAh (INIT_END_C_START_MARK, entry
   7Ah): the immediates INIT_MEMORY_MANAGER pushes (BCC.EXE's 0CE3h, 0CEAh). */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

/* FP_SEG of a region mark: its stub segment, a load-relative paragraph */
#define STUB_SEG(para) ((u16)((para) + (DGROUP - DGROUP_PARA)))

void INIT_MEMORY_MANAGER(void)
{
    if (INIT_HEAP(HEAP_START_SEG, (u16)(HEAP_START_SEG + HEAP_SIZE_PARAS), 0xFE,
                  code_address("OUT_OF_MEMORY_HANDLER"), 0)) {
        REPORT_ERROR(MSG_OUT_MEMORY);
        EXIT(1);
    }
    ADOPT_EXTERNAL_REGIONS(STUB_SEG(0x08D3), STUB_SEG(0x08DA));     /* INIT_REGION_START_MARK, INIT_END_C_START_MARK */
    SET_DEFAULT_OWNER_TAG(0x42);
    POOL_INIT(MALLOC_POOL_SEG_P, 0);
    FIX_HEAP_NODE_LOW(MALLOC_POOL_SEG_P);
}
