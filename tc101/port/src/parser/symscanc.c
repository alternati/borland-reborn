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
   file's other functions are not translated yet.

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BEGIN_BACKEND_OUTPUT (1.01: the code segment always kind 1). */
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

/* ---- stage 10c part 5 ---- */

#define STRING_POOL_SEG W(STRING_POOL_SEG_P)
#define NEAR_HELPER_CALLS B(NEAR_HELPER_CALLS_P)
#define CODE_SEGMENT_ID W(CODE_SEGMENT_ID_P)
#define SC_STATIC 3

/* the back end started once per compile: the types the C parser needs later
   (IMPLICIT_FUNCTION_TYPE for calls to undeclared functions, C_HELPER_FUNC_TYPE for
   run-time helpers), the symbol for string literals (C_STRING_LITERAL_SYMBOL, "STR_S"),
   the back end set up with the source file's name, the code, data and BSS segments (BSS
   shares the data segment unless BSS_SEGMENT_SEPARATE), a dependency record per source
   file seen, and the name "main" (MAIN_SYMBOL).  1.01's code segment is always kind 1
   (2.0: 2 in Windows mode) */
void BEGIN_BACKEND_OUTPUT(void)
{
    if (SESSION_PHASE == 2)
        return;
    BACKEND_MODE3_TYPE = (u16)CALL_FAR(MODE_HOOK, A16(TK_SHORT));
    STRING_COPY(BCC_DEBUG_NAME_P, MK_FP(STRING_POOL_SEG, SOURCE_FILE_LIST + STRPOOL_SRCLIST_NAME));
    INIT_SEGMENT_NAMES(BCC_DEBUG_NAME_P);
    BACKEND_OUTPUT_BEGUN_FLAG = 1;
    IMPLICIT_FUNCTION_TYPE = BUILD_FUNCTION_TYPE(PLAIN_INT_TYPE, 0, 0, 8);
    C_HELPER_FUNC_TYPE = NEW_FUNCTION_TYPE(PLAIN_INT_TYPE, 0, 2, NEAR_HELPER_CALLS ? 0x40 : 1);
    RTL_MEMSET(MK_FP(SCOPE_POOL_SEG, C_FUNCTION_SCOPE), 0, SCOPE_C_RECSIZE);
    C_STRING_LITERAL_SYMBOL = DECLARE_SYMBOL(BCC_SYMBOL_CREATE(STR_S_P, 0), C_FUNCTION_SCOPE, 0, SC_STATIC, PLAIN_INT_TYPE, 0, 0xE4);
    SESSION_PHASE = 2;
    STRING_COPY(BCC_DEBUG_NAME_P, MK_FP(STRING_POOL_SEG, SOURCE_FILE_LIST + STRPOOL_SRCLIST_NAME));
    INIT_BACKEND(BCC_DEBUG_NAME_P);
    CODE_SEGMENT_ID = DEFINE_SEGMENT(1, CODE_SEGMENT_NAME, CODE_GROUP_NAME, CODE_CLASS_NAME);
    DEFAULT_CODE_SEGMENT_ID = CODE_SEGMENT_ID;
    DATA_SEGMENT_ID = DEFINE_SEGMENT(2, DATA_SEGMENT_NAME, DATA_GROUP_NAME, DATA_CLASS_NAME);
    CSYM_W(C_STRING_LITERAL_SYMBOL, CSYM_SEGMENT) = DATA_SEGMENT_ID;
    BSS_SEGMENT_ID = BSS_SEGMENT_SEPARATE ? DEFINE_SEGMENT(2, BSS_SEGMENT_NAME, BSS_GROUP_NAME, BSS_CLASS_NAME) : DATA_SEGMENT_ID;
    for (u16 entry = SOURCE_FILE_LIST; entry; entry = FAR_W(STRING_POOL_SEG, entry, STRPOOL_CHAR)) {
        STRING_COPY(BCC_DEBUG_NAME_P, MK_FP(STRING_POOL_SEG, entry + STRPOOL_SRCLIST_NAME));
        CALL_FAR(D(EMIT_DEPENDENCY_HOOK_P), A32(BCC_DEBUG_NAME_P));
    }
    MAIN_SYMBOL = BCC_SYMBOL_CREATE(STR_MAIN_P, 0x31);
}
