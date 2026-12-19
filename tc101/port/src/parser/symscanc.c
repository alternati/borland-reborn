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
   BEGIN_BACKEND_OUTPUT (1.01: the code segment always kind 1).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   SCAN_FILE_SYMBOLS_C, INIT_COMPILER_TABLES (1.01's differences in the comment above each).

   Stage 10c part 9 writes from 1.01's source, bc20/port's C read beside it: COMPILE_C_SOURCE,
   BEGIN_SOURCE_FILE (an INNER_BODIES entry gives the static function its offset). */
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

/* ---- stage 10c part 6 ---- */

#define BUCKET(i) W(fp_add(NAME_HASH_TABLE_P, (i) * 2))
#define SC_GLOBAL 1
#define SC_EXTERN 2
#define SC_LOCAL_STATIC 4
#define SC_TAG 11
#define CSF_DEFINED 0x20
#define CSF_USED 0x80
#define CSF_COMMUNAL 0x800
#define DIAG_NAME_BUFFER W(DIAG_NAME_BUFFER_P)

/* reports message (an error, else a warning) naming a C symbol */
static void report_named(int error, i16 message, u16 record)
{
    DIAG_NAME_BUFFER = 0;
    farptr name = NAME_TEXT_COPY(CSYM_W(record, CSYM_NAME));
    if (error)
        REPORT_ERROR(message, name);
    else
        REPORT_WARNING((u16)message, name);
}

/* the end-of-file scan of the C front end: every name of the hash table and every C
   symbol on it, all relinked into one list headed by C_GLOBAL_SCOPE's SCOPE_C_SYMBOLS.  By
   class: a struct or union tag never defined, "undefined structure"; an extern's communal
   flag dropped when its type has no size; statics never used, "declared but never used",
   then as globals; a global not yet given storage: a used function with no body
   "undefined symbol", else a tentative definition given its storage now (BSS unless a
   segment was chosen), with "size unknown or zero" when it has none.  Huge arrays go to
   RESERVE_ARRAY_STORAGE.  1.01: the size hook's DX is not tested (2.0: or dx,dx); the C
   layout's TYPE_C_KIND, TYPE_C_SIZE and TYPE_C_ARRAY_HUGE */
void SCAN_FILE_SYMBOLS_C(void)
{
    SCOPE_W(C_GLOBAL_SCOPE, SCOPE_C_SYMBOLS) = 0;
    for (i16 bucket = 0; bucket < 0x400; bucket++)
        for (u16 chain = BUCKET(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 record = NAME_W(chain, NAME_SYMBOLS), next; record; record = next) {
                next = CSYM_W(record, CSYM_NEXT);
                CSYM_W(record, CSYM_NEXT) = SCOPE_W(C_GLOBAL_SCOPE, SCOPE_C_SYMBOLS);
                SCOPE_W(C_GLOBAL_SCOPE, SCOPE_C_SYMBOLS) = record;
                switch (CSYM_B(record, CSYM_CLASS)) {
                case SC_TAG:
                    if (TYPE_B(CSYM_W(record, CSYM_TYPE), TYPE_C_KIND) != TK_ENUM && TYPE_W(CSYM_W(record, CSYM_TYPE), TYPE_C_SIZE) == 0)
                        report_named(0, MSG_UNDEFINED_STRUCTURE_383, record);
                    break;
                case SC_EXTERN:
                    if (!(CSYM_W(record, CSYM_FLAGS) & CSF_COMMUNAL) ||
                        (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(CSYM_W(record, CSYM_TYPE))))
                        break;
                    CSYM_W(record, CSYM_FLAGS) &= (u16)~CSF_COMMUNAL;
                    break;
                case SC_STATIC: case SC_LOCAL_STATIC:
                    if (!(CSYM_W(record, CSYM_FLAGS) & CSF_USED))
                        report_named(0, MSG_DECLARED_BUT_NEVER, record);
                    /* fall through */
                case SC_GLOBAL: {
                    if (CSYM_W(record, CSYM_FLAGS) & CSF_DEFINED)
                        break;
                    if (TYPE_B(CSYM_W(record, CSYM_TYPE), TYPE_C_KIND) == TK_FUNCTION) {
                        if (CSYM_W(record, CSYM_FLAGS) & CSF_USED)
                            report_named(1, MSG_UNDEFINED_SYMBOL, record);
                        break;
                    }
                    if (CSYM_W(record, CSYM_SEGMENT) == 0xFFFF)
                        CSYM_W(record, CSYM_SEGMENT) = BSS_SEGMENT_ID;
                    CALL_FAR(STREAM_HOOK, A16(CSYM_W(record, CSYM_SEGMENT)));
                    if (TYPE_B(CSYM_W(record, CSYM_TYPE), TYPE_C_KIND) == TK_ARRAY &&
                        TYPE_B(CSYM_W(record, CSYM_TYPE), TYPE_C_ARRAY_HUGE)) {
                        RESERVE_ARRAY_STORAGE(record);
                        break;
                    }
                    u16 alignment = (u16)CALL_FAR(TYPE_ALIGNMENT_HOOK, A16(CSYM_W(record, CSYM_TYPE)));
                    CALL_FAR(ALIGN_OUTPUT_HOOK, A16(alignment));
                    CALL_FAR(DEFINE_SYMBOL_HERE_HOOK, A16(record));
                    u16 size = (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(CSYM_W(record, CSYM_TYPE)));
                    if (!size)
                        report_named(1, MSG_SIZE_UNKNOWN_ZERO, record);
                    else
                        CALL_FAR(RESERVE_BYTES_HOOK, A16(size));
                    break;
                }
                }
            }
}

/* ---- stage 10c part 6: INIT_COMPILER_TABLES, written from 1.01's source ---- */

#ifndef OPTION_MEMORY_MODEL
#define OPTION_MEMORY_MODEL SB(OPTION_MEMORY_MODEL_P)
#endif
#ifndef LANGUAGE_MODE
#define LANGUAGE_MODE SB(LANGUAGE_MODE_P)
#endif
#ifndef ERROR_COUNT
#define ERROR_COUNT W(ERROR_COUNT_P)
#endif
#ifndef DIAGNOSTIC_COUNT
#define DIAGNOSTIC_COUNT W(DIAGNOSTIC_COUNT_P)
#endif
#ifndef LOOP_BLOCK_WEIGHT
#define LOOP_BLOCK_WEIGHT W(LOOP_BLOCK_WEIGHT_P)
#endif
#ifndef UNSIGNED_CHAR
#define UNSIGNED_CHAR B(UNSIGNED_CHAR_P)
#endif
#ifndef FUNCTION_NAME_TEXT
#define FUNCTION_NAME_TEXT D(FUNCTION_NAME_TEXT_P)
#endif
#define MM_COMPACT 3
#define SC_PSEUDO_REG 7
#define SC_INTRINSIC 10
/* 1.01's basic types' image: 0x9C bytes (2.0: 0x82) */
#define INITIAL_TYPES_SIZE 0x9C
/* 1.01's TOKEN_TEXT_BUFFER cleared: 0x1086 bytes (2.0: 0x1083) */
#define TOKEN_TEXT_CLEAR 0x1086

/* a pool descriptor set to grow by size bytes, empty, and initialised */
static void init_pool_101(farptr bank, u16 size)
{
    W(fp_add(bank, 4)) = size;          /* unit */
    W(fp_add(bank, 2)) = size;          /* step */
    W(fp_add(bank, 6)) = 0;             /* used */
    POOL_INIT(bank, size);
}

static u16 mode_type_101(u16 kind) { return (u16)CALL_FAR(MODE_HOOK, A16(kind)); }

/* clears and initialises everything the C front end keeps per compile: the name hash, the
   option set, every record pool (types from INITIAL_TYPE_POOL_IMAGE), the pseudo-register
   symbols (not in strict ANSI mode), the intrinsics (pointer kinds by memory model), error
   counters, warnings, the global and function scopes, the token text buffer and the
   keyword names (groups from LANGUAGE_MODE up to 3).  1.01: a 0x9C-byte type image, one
   pool less (2.0's POOL_HASH), 0x1086 bytes of token text */
void INIT_COMPILER_TABLES(void)
{
    RTL_MEMSET(NAME_HASH_TABLE_P, 0, 2048);
    SET_DEFAULT_OWNER_TAG((u8)INIT_OPTION);
    init_pool_101(TYPE_POOL_P, INITIAL_TYPES_SIZE);
    init_pool_101(DECLARATOR_NODE_POOL_SEG_P, 2);
    RTL_MEMMOVE(MK_FP(TYPE_POOL, 0), INITIAL_TYPE_POOL_IMAGE_P, INITIAL_TYPES_SIZE);
    init_pool_101(CSYM_POOL_SEG_P, 2);
    init_pool_101(MEMBER_SEGMENT_P, 2);
    init_pool_101(SCOPE_POOL_SEG_P, 2);
    init_pool_101(NAME_POOL_SEG_P, 2);
    init_pool_101(HASH_CHAIN_LINK_SEG_P, 2);
    /* the original's macro sets CURRENT_BANK_INDEX on every use of the bank (four times) */
    CURRENT_BANK_INDEX = 0;
    init_pool_101(C31_BANKS_P, 1);
    init_pool_101(C_PARAM_POOL_SEG_P, 2);
    init_pool_101(EXPR_POOL_SEG_P, 2);
    init_pool_101(STRING_POOL_SEG_P, 1);
    init_pool_101(SRCFILE_POOL_SEG_P, 2);
    /* the pseudo-register symbols: class 7, CSYM_OFFSET the register number; 10 and 11 are
       _BP and _SP.  Entries of 8 bytes under -a (2.0: 7): name, flags, type */
    if (!LANGUAGE_MODE)
        for (farptr token = PSEUDO_REGISTER_TABLE_P; W(token); token = fp_add(token, 8)) {
            u16 symbol = BCC_SYMBOL_CREATE(DSPTR(W(token)), 0);
            u16 record = DECLARE_SYMBOL(symbol, C_GLOBAL_SCOPE, 0, SC_PSEUDO_REG,
                                        mode_type_101((u16)(i16)SB(fp_add(token, 4))), 0, 0);
            CSYM_W(record, CSYM_OFFSET) = W(fp_add(token, 2));
            if (CSYM_W(record, CSYM_OFFSET) == 10)
                PSEUDO_REG_BP_SYMBOL = record;
            else if (CSYM_W(record, CSYM_OFFSET) == 11)
                PSEUDO_REG_SP_SYMBOL = record;
        }
    /* the intrinsics (entries of 10 bytes: name, result, -, count, -, four parameters):
       models from compact up have far data pointers (kind 15, else 13) */
    i16 extended = OPTION_MEMORY_MODEL >= MM_COMPACT, number = 0;
    for (farptr entry = INTRINSIC_TABLE_P; W(entry); entry = fp_add(entry, 10), number++) {
        for (i16 index = 0; index < SB(fp_add(entry, 4)); index++) {
            farptr parameter = fp_add(entry, 6 + index);
            if (EXPR_FLAGS_AT((i16)SB(parameter)) & KF_PTR_OR_SEG)
                B(parameter) = extended ? 15 : 13;
        }
        u16 record = DECLARE_SYMBOL(BCC_SYMBOL_CREATE(DSPTR(W(entry)), 0), C_GLOBAL_SCOPE, 0, SC_INTRINSIC, 0, 0, 0);
        if (EXPR_FLAGS_AT((i16)SB(fp_add(entry, 2))) & KF_PTR_OR_SEG)
            B(fp_add(entry, 2)) = extended ? 15 : 13;
        CSYM_W(record, CSYM_OFFSET) = (u16)number;
    }
    FUNCTION_NAME_TEXT = 0;
    DIAGNOSTIC_COUNT = 0;
    ERROR_COUNT = 0;
    RESET_WARNINGS_TO_DEFAULT();
    CLEAR_BACKEND_STATE();
    INIT_LEXER_POOLS();
    C_GLOBAL_SCOPE = POOL_ALLOC(SCOPE_POOL_SEG_P, SCOPE_C_RECSIZE);
    RTL_MEMSET(MK_FP(SCOPE_POOL_SEG, C_GLOBAL_SCOPE), 0, SCOPE_C_RECSIZE);
    C_FUNCTION_SCOPE = POOL_ALLOC(SCOPE_POOL_SEG_P, SCOPE_C_RECSIZE);
    C_FUNC_DEF_SET_ONLY_FLAG = 1;
    RTL_MEMSET(TOKEN_TEXT_BUFFER_P, 0, TOKEN_TEXT_CLEAR);
    C_DECL_SCOPE = C_GLOBAL_SCOPE;
    GLOBAL_SCOPE = C_GLOBAL_SCOPE;
    CURRENT_SCOPE = GLOBAL_SCOPE;
    LOOP_BLOCK_WEIGHT = 1;
    COMPILER_TABLES_INIT_FLAG = 1;
    /* keyword groups of 6 bytes: a far pointer to {token, near text} entries, a count */
    for (i16 index = LANGUAGE_MODE; index <= 3; ++index) {
        farptr group = fp_add(C31_KEYWORD_GROUPS_P, index * 6);
        farptr words = D(group);
        for (i16 count = (i16)W(fp_add(group, 4)); count; --count, words = fp_add(words, 4))
            TOKEN_NAMES_AT(W(words)) = BCC_SYMBOL_CREATE(DSPTR(W(fp_add(words, 2))), W(words));
    }
    PLAIN_INT_TYPE = mode_type_101(TK_INT);
    STRING_CHAR_TYPE = mode_type_101(UNSIGNED_CHAR ? TK_UCHAR : TK_CHAR);
}

/* ---- stage 10c part 9, from 1.01's source (carry.tsv: absent; BEGIN_SOURCE_FILE no
   row, INNER_BODIES) ---- */


/* the C front end's entry for one source file: the C front end's hook table (196 bytes,
   copied by the run-time's struct copy) installed into OBJ_RECORD_HOOK, the file opened and
   every table set up, then the whole file parsed.  1.01: no precompiled header */
void COMPILE_C_SOURCE(farptr name)
{
    for (int i = 0; i < 196; i++)
        B(fp_add(OBJ_RECORD_HOOK_P, i)) = B(fp_add(C_FRONTEND_HOOK_TABLE_P, i));
    BEGIN_SOURCE_FILE(name);
    BCC_STATEMENT_MAIN();
}

/* prepares a C compile of the file name: error state reset, the tables and the lexer set
   up, the name copied into the string pool as CURRENT_FILE_NAME, the file opened (fatal if
   it cannot be), its name recorded for the dependency list and the command line's -D
   macros defined.  1.01: a static near function; no precompiled-header state */
void BEGIN_SOURCE_FILE(farptr name)
{
    NO_ERRORS_YET = 1;
    C_UNNAMED_GLOBAL_LIST = 0;
    INIT_COMPILER_TABLES();
    INIT_LEXER_STATE();
    CURRENT_FILE_NAME = POOL_ALLOC(STRING_POOL_SEG_P, (u16)(STRING_LENGTH(name) + 1));
    STRING_COPY(MK_FP(STRING_POOL_SEG, CURRENT_FILE_NAME), name);
    SOURCE_FILE_LIST = 0;
    if (!OPEN_SOURCE_FILE(name))
        REPORT_FATAL(MSG_UNABLE_OPEN_INPUT_FILE, name);
    SESSION_PHASE = 1;
    RECORD_SOURCE_NAME();
    DEFINE_COMMAND_LINE_MACROS();
}
