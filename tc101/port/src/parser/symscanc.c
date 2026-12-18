/* symscanc.c: from tc101/tcc/src/parser/SYMSCANC.C (overlay ovr123): the start and end of a compile by the C
   front end.  COMPILE_C_SOURCE installs the C front end's hook table, opens the file and
   sets up every table (INIT_COMPILER_TABLES: pools, keyword names, the pseudo-register
   symbols _AX..., the intrinsics), loads a precompiled header if one applies and parses
   the file.  BEGIN_BACKEND_OUTPUT (through BEGIN_BACKEND_OUTPUT_HOOK, from several places)
   opens the back end once: segment names, the code, data and BSS segments, the dependency
   records, and a few types and symbols the parser needs.  FINISH_COMPILATION runs the
   end-of-file symbol scan, shuts the back end down and frees the compile's memory.
   SESSION_PHASE: 1 once the source is open, 2 once the back end has started.

   Carried from bc20/port/src/parser/symscanc.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): FINISH_COMPILATION (the source the same); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"

#define SESSION_PHASE W(SESSION_PHASE_P)
#define INIT_OPTION W(INIT_OPTION_P)

/* the end of a C compile; status is the error count.  The lowest free heap seen is kept
   (MIN_FREE_HEAP, for the statistics); on success the back end is opened if need be and
   the end-of-file scan run.  Then the back end is closed if it was started and the memory
   of the compile's owner tag INIT_OPTION freed */
void FINISH_COMPILATION(u16 status)
{
    i32 elapsed = (i32)((u32)HEAP_SPACE_BELOW_LIMIT() - (u32)HEAP_RESERVE_BYTES);
    if (MIN_FREE_HEAP > elapsed)
        MIN_FREE_HEAP = elapsed;
    if (!status) {
        CALL_FAR0(BEGIN_BACKEND_OUTPUT_HOOK);
        SCAN_FILE_SYMBOLS_C();
    }
    if (SESSION_PHASE == 2)
        SHUT_DOWN_BACKEND(status);
    FREE_TAG_NODES((u8)INIT_OPTION);
    FREE_OWNER_TAG((u8)INIT_OPTION);
    RESTORE_MALLOC_POOL_MARK();
}
