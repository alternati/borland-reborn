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
   TYPE_FUNC_FLAGS 0Dh, TYPE_CALL_CONV 0Ch). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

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
