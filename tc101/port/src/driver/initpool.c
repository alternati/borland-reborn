/* initpool.c: from tc101/tcc/src/driver/INITPOOL.C (overlay ovr084): the start and end of one compile
   ("session") of the C++ front end, which COMPILE_ONE_FILE uses for .cpp files and -P (C
   files go through COMPILE_C_SOURCE instead).
   BEGIN_SESSION reserves conventional memory for the overlays, installs the default
   back-end hook table (OBJ_RECORD_HOOK, a 196-byte block of far function pointers copied
   from C31_DEFAULT_DISPATCH), opens the source file and runs the whole parse.  Opening the
   source (OPEN_SESSION_SOURCE) first resets the front end: INIT_POOLS_AND_KEYWORDS sets up
   the symbol, name, hash, expression and string pools and enters every keyword into the
   name table (TOKEN_NAMES[token] = its name record), and the lexer and precompiled-header
   state are reset.  SESSION_PHASE tracks the session: 0 none, 1 parsing, 2 back end
   running.  BEGIN_BACKEND_PHASE is the switch from 1 to 2, made once when the first code
   or data must be written: it sets up segment names, starts the back end and defines the
   code, data and BSS segments; then it passes every source file name seen so far
   (SOURCE_FILE_LIST in the string pool) to EMIT_DEPENDENCY_HOOK.  END_SESSION records the
   free-memory low-water mark, shuts the back end down and frees everything allocated under
   the session's owner tag (INIT_OPTION).  A pool descriptor is segment, growth step
   ("capacity"), unit ("used") and an extra word.

   Carried from bc20/port/src/driver/initpool.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): END_SESSION (the source the same); the file's
   other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#define INIT_OPTION W(INIT_OPTION_P)
#define SESSION_PHASE W(SESSION_PHASE_P)

/* status: nonzero when the compile failed (passed to SHUT_DOWN_BACKEND, which then deletes
   the output file).  The free heap left now goes into MIN_FREE_HEAP when it is the lowest
   seen, printed at the end as "Available memory" */
void END_SESSION(u16 status)
{
    i32 left = HEAP_SPACE_BELOW_LIMIT() - HEAP_RESERVE_BYTES;
    if (MIN_FREE_HEAP > left)
        MIN_FREE_HEAP = left;
    if (SESSION_PHASE == 2)
        SHUT_DOWN_BACKEND(status);
    FREE_TAG_NODES((u8)INIT_OPTION);
    FREE_OWNER_TAG((u8)INIT_OPTION);
    RESTORE_MALLOC_POOL_MARK();
}
