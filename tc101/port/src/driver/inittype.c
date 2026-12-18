/* inittype.c: from tc101/tcc/src/driver/INITTYPE.C (overlay ovr062): the per-compile start of
   the parser.  INIT_PARSER is called once per source file from the external-declaration parser
   before the first token is read.  It copies option bytes into parser flags, then: - C9BANKS /
   INITTYPE create the parser's pools (symbols, storage records, types, tag bodies, list cells,
   members, formals, labels; in C++ also the temporaries, destructor and base-class pools) and
   the global scope.  Many pools get a dummy record 0 allocated at once, so that offset 0 can
   mean "none".  - C9TYPES builds the basic types: C9_TYPE_GRID[v][c][kind] holds every scalar
   kind 1..12 in four variants (v=0 volatile, c=0 const; [1][1] is the plain type, which
   BCC_TYPE_PTR points at).  Then the common derived types (char *, void *, default function
   types), the hidden return-value parameter, the start-up helpers _setargv/_setenvp, and for
   C++ the operator new/delete and vector helpers and two built-in classes: the virtual-table
   entry and the pointer-to-member layout.  - C9TOKENS declares the pseudo-register variables
   _AX, _DX ... (from PSEUDO_REGISTER_TABLE) and C9INTRINSICS the intrinsic functions such as
   __abs__ and __emit__ (from INTRINSIC_TABLE).  CPP_MODE is the C++ mode flag (OPTION_FLAGS
   bit 0); NOT_ANSI_FLAG is set when the language mode is not ANSI, and enables the
   pseudo-registers.  A pool descriptor is segment, spare (growth step), used and limit.

   Carried from bc20/port/src/driver/inittype.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): C9PARAMETER (the source the same); the file's other functions are not
   translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   C9BANKS (the same but for names and constants).

   1.01: C9BANKS clears 52h bytes from BCC_TREE_SPECIAL (2.0: 50h) and takes base-list
   record 0 of BASE_RECSIZE, 0Ah, the record padded under -a (2.0: 9). bc20/port's
   FUNCTION_BODY_DEPTH and LOOP_CONTEXT named BCC's DS:5EC0 and 5EFD; they are globals.h's
   (TCC's 6076, 5CFC). INITTYPE, a static near function in 1.01 whose row the target table
   names C9INIT, has an INNER_BODIES entry so that the recorder stops at it.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   C9BUILTIN, C9FUNCTION (the same but for names and constants).

   1.01: C9BUILTIN and C9FUNCTION use 1.01's field values by name (SYM_LINKAGE 10h,
   TYPE_FUNC_FLAGS 0Dh, TYPE_CALL_CONV 0Ch).

   Stage 10c part 4 carries C9TOKENS, INIT_PARSER, C9NAMED, C9INTRINSICS and C9POINTER.
   1.01: a pseudo-register entry is 8 bytes (-a; 2.0 7); three replay streams (2.0 four);
   CURRENT_TOKEN starts at TOK_NONE 81h; C9NAMED and C9INTRINSICS look for no earlier
   declaration; C9POINTER calls no FIND_EQUIVALENT_TYPE. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

#define OPTION_BLOCK B(OPTION_BLOCK_P)
#define LANGUAGE_MODE B(LANGUAGE_MODE_P)
#define OPTION_FLAGS B(OPTION_FLAGS_P)
#define OPTION_ENUMS_AS_INT B(OPTION_ENUMS_AS_INT_P)
#define BCC_TREE_SPECIAL W(BCC_TREE_SPECIAL_P)
#define DIAG_NAME_BUFFER W(DIAG_NAME_BUFFER_P)
#define TOKEN_STREAM_POS W(TOKEN_STREAM_POS_P)
#define BCC_TYPE_PTR D(BCC_TYPE_PTR_P)
#define BASIC_TYPE(kind) W(fp_add(BCC_TYPE_PTR, (kind) * 2))


/* a formal-parameter record of type type in front of the list next */
u16 C9PARAMETER(u16 next, u16 type)
{
    u16 result = ALLOC_FORMAL_RECORD();
    FORMAL_W(result, FORMAL_NEXT) = next;
    FORMAL_W(result, FORMAL_TYPE) = type;
    return result;
}

#define FUNCTION_NAME_TEXT W(FUNCTION_NAME_TEXT_P)
#define FUNCTION_BODY_DEPTH W(FUNCTION_BODY_DEPTH_P)     /* 1.01: TCC's DS:6076 (bc20/port named BCC's 5EC0) */
#define LOOP_CONTEXT W(LOOP_CONTEXT_P)       /* 1.01: TCC's DS:5CFC (bc20/port named BCC's 5EFD) */

/* a pool descriptor set up with growth step amount and its first segment */
static void init_bank(farptr bank, u16 amount)
{
    W(fp_add(bank, 2)) = amount;
    W(fp_add(bank, 4)) = amount;
    W(fp_add(bank, 6)) = 0;
    POOL_INIT(bank, amount);
}

/* creates the pools, the global scope with its name list and tag list, the C++-only pools
   (temporaries, base paths, destructor entries, cache, initializer records, base-class list
   with its record 0 = a public non-virtual base), and resets parser state counters */
void C9BANKS(void)
{
    INITTYPE();
    u16 scope = ALLOC_SCOPE();
    GLOBAL_SCOPE = scope;
    CURRENT_SCOPE = GLOBAL_SCOPE;
    SCOPE_W(CURRENT_SCOPE, SCOPE_NEST_LEVEL) = 0;
    u16 list = ALLOC_SYMBOL_ENTRY(0, 0);
    SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES) = list;
    GLOBAL_SCOPE_NAMES = SCOPE_W(CURRENT_SCOPE, SCOPE_NAMES);
    list = ALLOC_SYMBOL_ENTRY(0, 0);
    SCOPE_W(CURRENT_SCOPE, SCOPE_TAGS) = list;
    GLOBAL_SCOPE_TAGS = SCOPE_W(CURRENT_SCOPE, SCOPE_TAGS);
    SCOPE_B(CURRENT_SCOPE, SCOPE_IS_FUNCTION) = 0;
    if (CPP_MODE) {
        init_bank(PACKED_EXPR_POOL_SEG_P, 2);
        init_bank(BASE_PATH_POOL_SEG_P, 2);
        init_bank(TEMP_ENTRY_POOL_SEG_P, 0);
        u16 temps = ALLOC_TEMP_ENTRY();
        SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) = temps;
        TDTOR_W(SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS), TDTOR_NEXT) = 0;
        TDTOR_W(SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS), TDTOR_SERIAL) = 0;
        TDTOR_W(SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS), TDTOR_EXPR) = 0;
        DESTRUCTOR_ENTRY_SERIAL = 1;
        init_bank(CACHE_POOL_P, 2);
        CACHE_HEAD = 0;
    }
    TEMP_NAME_COUNTER = 0;
    DIAG_FUNC_NAME_HIGH = 0;
    FUNCTION_NAME_TEXT = 0;
    CURRENT_LINKAGE = 0;
    init_bank(LINKAGE_STACK_POOL_SEG_P, 2);
    LINKAGE_STACK = 0;
    CURRENT_CLASS_TYPE = 0;
    BCC_TREE_FLAG = 0;
    PARAM_LIST_DEPTH = 0;
    INLINE_BODY_QUEUE = 0;
    FUNCTION_BODY_DEPTH = 0;
    RTL_MEMSET(BCC_TREE_SPECIAL_P, 0, 0x52);   /* 1.01: 52h bytes (2.0: 50h) */
    LOOP_NEST_FACTOR = 1;
    CTOR_DTOR_MODE = 0;
    if (CPP_MODE) {
        SWITCH_STATE_SCOPE = SCOPE_W(GLOBAL_SCOPE, SCOPE_TEMPS);
        LOOP_CONTEXT = SCOPE_W(GLOBAL_SCOPE, SCOPE_TEMPS);
        LOOP_BREAK_SCOPE = SCOPE_W(GLOBAL_SCOPE, SCOPE_TEMPS);
    }
    STMT_NO_GOTO_OR_LABEL_FLAG = 1;
    LOOP_NEST_FACTOR = 1;
    if (CPP_MODE) {
        init_bank(INIT_RECORD_POOL_SEG_P, 2);
        init_bank(BASE_LIST_SEG_P, 0);
        POOL_ALLOC_REUSE(BASE_LIST_SEG_P, BASE_RECSIZE);   /* 1.01: 0Ah, the record padded under -a (2.0: 9) */
        BASE_W(0, BASE_NEXT) = 0;
        BASE_W(0, BASE_TYPE) = 0;
        BASE_W(0, BASE_OFFSET) = 0;
        BASE_B(0, BASE_PUBLIC) = 1;
        BASE_B(0, BASE_VIRTUAL) = 0;
    }
}

/* declares a global function name used by generated code (start-up helpers, new, delete,
   vector helpers) with up to two parameter types first, second, result type result and
   function flags flags.  In C++ source is stored as the symbol's linkage */
u16 C9BUILTIN(farptr name, u16 category, u16 source, u16 flags, u16 result, u16 first, u16 second)
{
    u16 parameters = 0;
    if (second)
        parameters = C9PARAMETER(parameters, second);
    if (first)
        parameters = C9PARAMETER(parameters, first);
    u16 type = C9FUNCTION(result, parameters, flags | (first == 0 ? 8 : 0), 1);
    u16 symbol = DECLARE_GLOBAL_SYMBOL(name, type, 0, category);
    SYM_B(symbol, SYM_FLAGS) |= (TYPE_B(type, TYPE_FUNC_FLAGS) & 1) ? 0x80 : 0;
    if (CPP_MODE)
        SYM_W(symbol, SYM_LINKAGE) = source;
    return symbol;
}

#define MODEL_FAR_CODE B(MODEL_FAR_CODE_P)

/* a function type returning result with parameter list parameters, calling convention
   convention (1 cdecl, 2 pascal, 3 the third convention option) and the TYPE_FUNC_FLAGS
   byte flags: 1 far, 40h near; if neither is given the model decides.  Flag 8 marks
   functions declared without parameters here, probably meaning "no prototype" */
u16 C9FUNCTION(u16 result, u16 parameters, u16 flags, u16 convention)
{
    u16 type = CREATE_TYPE(0x12);
    TYPE_W(type, TYPE_TARGET) = result;
    TYPE_W(type, TYPE_PARAMS) = parameters;
    TYPE_B(type, TYPE_FUNC_FLAGS) = (u8)flags;
    if (!(flags & 0x41))
        TYPE_B(type, TYPE_FUNC_FLAGS) |= MODEL_FAR_CODE ? 1 : 0x40;
    TYPE_B(type, TYPE_CALL_CONV) = (u8)convention;
    return type;
}

/* declares each pseudo-register variable of PSEUDO_REGISTER_TABLE (7-byte entries: near
   name, register number, type kind, debugger code) as a register-class symbol of its type;
   the register number is given to the back end as the symbol's offset */
void C9TOKENS(void)
{
    for (farptr entry = PSEUDO_REGISTER_TABLE_P; W(entry); entry = fp_add(entry, 8)) {   /* 1.01: 8-byte entries (-a pads 2.0's 7) */
        u16 symbol = C9NAMED(W(entry), BASIC_TYPE(SB(fp_add(entry, 4))));
        SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | (7 << 3);  /* SC_PSEUDO_REG */
        SYM_B(symbol, SYM_FLAGS) = 0x0E;
        u16 expression = PREPARE_SYMBOL(symbol);
        CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(expression), A16(0));
        CALL_FAR(SET_SYMBOL_OFFSET_HOOK, A16(expression), A16(W(fp_add(entry, 2))));
    }
}

/* the file's only exported entry; see the overview.  Ends by reading the first token, so
   the parser can start */
void INIT_PARSER(void)
{
    PARSER_INIT_MARK_A5 = 0xA5;
    CPP_MODE = OPTION_FLAGS & 1;
    NOT_ANSI_FLAG = LANGUAGE_MODE != 1;
    PARSER_RESET_BYTE_A = 0;
    CPU_LEVEL_1_FLAG = VTABLE_MODE == 1;
    CPU_IS_286 = VTABLE_MODE == 2;
    EXPAND_INLINES_FLAG = OPTION_EXPAND_INLINES;
    INLINE_OPTION_BLOCK_FLAG = OPTION_BLOCK;
    PARSER_RESET_BYTE_B = 0;
    ENUMS_AS_INT_FLAG = OPTION_ENUMS_AS_INT;
    IN_ERROR_RECOVERY = 0;
    SUPPRESS_WARNINGS_DEPTH = 0;
    CONDITIONAL_ARM_DEPTH = 0;
    EXPR_START_FLAG_MASK = 0x40;
    TOKEN_MASK = 0x18;
    if (CPP_MODE) {
        EXPR_START_FLAG_MASK |= 4;
        TOKEN_MASK |= 0x20;
    }
    C9BANKS();
    init_bank(TOKEN_STREAM_POOL_SEG_P, 0);
    if (CPP_MODE) {
        STREAM_CREATE(REPLAY_STREAM_1_P, 0);
        STREAM_CREATE(REPLAY_STREAM_2_P, 0);
        STREAM_CREATE(REPLAY_STREAM_3_P, 0);   /* 1.01: three replay streams (2.0: four) */
        STREAM_CREATE(TOKEN_STREAM_HANDLE_P, 0);
        STREAM_CREATE(INLINE_TOKEN_STREAM_P, TOKEN_STREAM_HANDLE);
        TOKEN_STREAM_POS = 0;
        /* each entry's name filled with the name record of its token, walking down from the
           end; the first entry is left out */
        for (farptr entry = D(C9_TOKEN_END_P); entry != C9_TOKEN_NAMES_P; entry = fp_add(entry, -4))
            W(entry) = TOKEN_NAMES_AT(W(fp_add(entry, 2)));
    }
    RECORDING_TOKENS = 0;
    SCOPE_STACK_DEPTH = 0;
    TOKEN_RECORD_STREAM = 0;
    PENDING_DEFINITION_LIST = 0;
    INLINE_FUNCTION_STACK = 0;
    INLINE_EXPANSION_DEPTH = 0;
    VTABLE_CLASS_LIST = 0;
    TOKEN_STREAM_POS = 0;
    FILE_INIT_EXPR_QUEUE = 0;
    TEMP_DESTRUCTOR_LIST = 0;
    PENDING_INIT_LIST = 0;
    TYPE_DEBUG_ID_COUNTER = 0x18;
    DEBUG_CLASS_INDEX_NEXT = 1;
    DEBUG_MEMBER_COUNTER = 0;
    RESET_EXPR_PARSER();
    DIAG_NAME_BUFFER = 0;
    CURRENT_TOKEN = 0x81;                   /* TOK_NONE; 1.01: 81h (2.0: 82h) */
    END_OF_INPUT_SEEN = 0;
    C9TYPES();
    NO_ERRORS_YET = 1;
    ENUM_BODY_TREE_FLAG = 0;
    ADVANCE_TOKEN();
}

/* the global symbol called name, made with type type if it does not exist yet (the
   pseudo-registers and the string-literal symbol) */
u16 C9NAMED(u16 name, u16 type)
{
    /* 1.01: no search for an earlier symbol of the name */
    u16 symbol = ALLOC_SYMBOL_ENTRY(BCC_SYMBOL_CREATE(DSPTR(name), 0), 5);
    SYM_W(symbol, SYM_TYPE) = type;
    SYM_W(symbol, SYM_NEXT) = NAME_W(SYM_W(symbol, SYM_NAME), NAME_SYMBOLS);
    NAME_W(SYM_W(symbol, SYM_NAME), NAME_SYMBOLS) = symbol;
    SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x18;
    SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 0xF8) | 1;
    SYM_B(symbol, SYM_FLAGS) = 7;
    return symbol;
}

/* declares each intrinsic function of INTRINSIC_TABLE (10-byte entries: near name, result
   kind, -, parameter count, -, four parameter kinds) that the program has not already
   declared; SYM_INTRINSIC_NUM is its index in the table.  __emit__ gets a void function
   type and is remembered in EMIT_INTRINSIC_SYMBOL.  Pointer parameter and result kinds in
   the table are replaced by the model's default data pointer kind */
void C9INTRINSICS(void)
{
    i16 number = 0;
    for (farptr entry = INTRINSIC_TABLE_P; W(entry); entry = fp_add(entry, 10), ++number) {
        farptr name = DSPTR(W(entry));
        /* 1.01: every intrinsic is declared, with no test for an earlier declaration */
        u16 symbol = BCC_TYPE_CREATE(BCC_SYMBOL_CREATE(name, 0), 7);
        SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x50;
        SYM_B(symbol, SYM_INLINE_ACCESS) = (SYM_B(symbol, SYM_INLINE_ACCESS) & 0xFC) | 3;
        SYM_W(symbol, SYM_INTRINSIC_NUM) = number;
        if (COMPARE_NAME(name, STR___EMIT___P) == 0) {
            EMIT_INTRINSIC_SYMBOL = symbol;
            u16 type = C9FUNCTION(VOID_TYPE, 0, 4, 1);
            SYM_W(symbol, SYM_TYPE) = type;
        }
        for (i16 parameter = 0; parameter < SB(fp_add(entry, 4)); ++parameter)
            if (EXPR_FLAGS_AT(SB(fp_add(entry, 6 + parameter))) & 0x14)
                SB(fp_add(entry, 6 + parameter)) = MODEL_FAR_DATA ? 15 : 13;
        if (EXPR_FLAGS_AT(SB(fp_add(entry, 2))) & 0x14)
            SB(fp_add(entry, 2)) = MODEL_FAR_DATA ? 15 : 13;
    }
}

/* the pointer-to-type type of pointer kind kind (13 near, 15 far).  kind 0 means the
   model's default: for a function, far if MODEL_FAR_CODE; for data, far if MODEL_FAR_DATA.
   FIND_EQUIVALENT_TYPE returns an existing identical type if one exists */
u16 C9POINTER(u16 type, u16 kind)
{
    if (!kind) {
        u8 flag = TYPE_W(type, TYPE_KIND) == TK_FUNCTION ? MODEL_FAR_CODE : MODEL_FAR_DATA;
        kind = flag ? 15 : 13;
    }
    u16 result = CREATE_TYPE(kind);
    TYPE_W(result, TYPE_TARGET) = type;
    TYPE_B(result, TYPE_PTR_MODE) = TYPE_W(type, TYPE_KIND) == TK_FUNCTION ? 2 : 4;
    TYPE_W(result, TYPE_PARAMS) = 0;
    return result;   /* 1.01: no FIND_EQUIVALENT_TYPE */
}
