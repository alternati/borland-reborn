/* cppfinal.c: from tc101/tcc/src/cpp/CPPFINAL.C (overlay ovr066): what the C++ compiler still has to emit when
   the source file has been read.  PROCESS_DEFERRED_DECLS is the driver, run once at the end
   of the file (only while code generation is on).  It
   - compiles the functions queued on PENDING_DEFINITION_LIST: out-of-line copies of inline
     functions and the bodies of compiler-declared special members (C13DECLARATIONS,
     C13INITIALIZE);
   - builds the static constructor function _STCON_ from the initializations queued on
     FILE_INIT_EXPR_QUEUE (C13PENDING) and the static destructor function _STDES_ from
     TEMP_DESTRUCTOR_LIST (C13VALUES), registered in the start-up and exit tables;
   - emits the virtual tables of the classes on VTABLE_CLASS_LIST (C13CLASSES), and repeats
     until no new function was queued (emitting a table can queue functions);
   - writes the initial data of temporaries left on PENDING_INIT_LIST
     (FLUSH_PENDING_INITIALIZERS, also called from elsewhere).
   Virtual tables: one table symbol per class (TAG_VTABLE_SYMBOL) holds the parts for the
   class and for each base subobject that needs its own pointer.  For each part
   C13INHERITED collects the virtual functions by slot (sorted 6-byte records key, symbol,
   offset in C13_ORDER_BANK, made by C13SLOT), C13OVERRIDE and C13PATH find the final
   overrider of each slot along the derivation path, and C13EMIT writes the entries: the
   function's address, a pure-virtual error function, or a this-adjusting thunk (C13BIND,
   emitted by C13BINDINGS) when the overrider lives at another offset.  Path records
   (BASE_PATH_POOL_SEG, 8 bytes: 0 parent, 2 child, 4 class type, 6 offset) form the chain
   from the complete class down to the subobject being filled.  A class with dynamically
   dispatched functions (class flag 800h, function flag 100h) gets a header first
   (C13SPECIAL).  VTABLE_MODE: 1 emits no tables, 2 every table, 3 puts tables, thunks and
   inline copies in segments of their own named after the mangled name.  The two banks are
   {segment, spare, used, limit} records at DS:649C (binds) and DS:64A4 (slots).

   Carried from bc20/port/src/cpp/cppfinal.c, TCC.EXE's code being close to BCC.EXE's
   (carry.tsv: similar; tools/carrylist.py): C13DECLARATIONS, C13PENDING (the same but for
   names and constants); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   C13BIND, C13BINDINGS, C13WIDTH (the same but for names and constants).

   1.01: C13WIDTH reads KIND_SIZE_TABLE at 38h (2.0: 3Ch).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   PROCESS_DEFERRED_DECLS, C13VALUES (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "msg.h"
#include "token.h"
#include "exprop.h"
#define QW(n, o) AT_W(PACKED_EXPR_POOL_SEG, (n) + (o))
#define DW(n, o) AT_W(CONS_CELL_POOL_SEG, (n) + (o))
#define CODE_SEGMENT_ID W(CODE_SEGMENT_ID_P)

/* builds _STCON_, the function that runs the file's static initializations, from the
   packed-expression list head (newest first, so it is reversed into source order first).
   Registered as a start-up entry with priority 20h.  Nothing is made when the list is
   empty */
void C13PENDING(u16 head)
{
    u16 reversed = 0;
    while (head) {
        u16 node = head;
        head = QW(node, 10);
        QW(node, 10) = reversed;
        reversed = node;
    }
    STARTUP_BODY_ACTIVE = 1;
    if (reversed) {
        CODE_SEGMENT_ID = DEFAULT_CODE_SEGMENT_ID;
        ADD_STARTUP_ENTRY(C13NEW(STR__STCON__P), 0x20);
        while (reversed) {
            APPEND_ANALYZED_EXPRESSION(UNPACK_EXPR_TREE(QW(reversed, 12)));
            reversed = QW(reversed, 10);
        }
        END_FUNCTION_BODY();
        STARTUP_BODY_ACTIVE = 0;
    }
}

/* empties PENDING_DEFINITION_LIST in the order the functions were queued, compiling each:
   a recorded inline body (inline kind 1) with COMPILE_INLINE_BODY, otherwise a special
   member with C13INITIALIZE */
void C13DECLARATIONS(void)
{
    u16 reversed = 0;
    while (PENDING_DEFINITION_LIST) {
        u16 node = PENDING_DEFINITION_LIST;
        PENDING_DEFINITION_LIST = DW(PENDING_DEFINITION_LIST, 0);
        DW(node, 0) = reversed;
        reversed = node;
    }
    ++SUPPRESS_WARNINGS_DEPTH;
    while (reversed) {
        if (NO_ERRORS_YET) {
            if ((SYM_B(DW(reversed, 2), SYM_INLINE_ACCESS) & 3) == 1)
                COMPILE_INLINE_BODY(DW(reversed, 2), 1);
            else
                C13INITIALIZE(DW(reversed, 2));
        }
        u16 node = reversed;
        reversed = DW(reversed, 0);
        LIST_CELL_FREE(node);
    }
    --SUPPRESS_WARNINGS_DEPTH;
}

#define BANK_SEGMENT(bank) W(bank)

#define BW(n, o) AT_W(BANK_SEGMENT(C13_BIND_BANK_P), (n) + (o))

/* makes the thunk symbol for a virtual table entry that must adjust this by offset before
   jumping to function symbol: a temporary symbol (far when the function is far), recorded
   with offset and function in a 6-byte entry of the bind bank for C13BINDINGS.  The
   function is queued since its address is now needed */
u16 C13BIND(u16 offset, u16 symbol)
{
    u16 binding = CREATE_TEMP_SYMBOL(INT_TYPE, 1);
    u16 prepared = PREPARE_SYMBOL(binding);
    CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(prepared), A16(0xFFFF));
    if (TYPE_B(SYM_W(symbol, SYM_TYPE), TYPE_FUNC_FLAGS) & 1) {
        SYM_B(binding, SYM_FLAGS) |= 0x80;
        CLEAR_PREPARED_FLAGS(prepared, 4);
        SET_PREPARED_FLAGS(prepared, 0x10);
    }
    u16 entry = POOL_ALLOC(C13_BIND_BANK_P, 6);
    BW(entry, VTHUNK_ADJUST) = offset;
    BW(entry, VTHUNK_FUNCTION) = symbol;
    QUEUE_DEFERRED_SYMBOL(symbol);
    BW(entry, VTHUNK_SYMBOL) = binding;
    return binding;
}

#define BANK_USED(bank) W(fp_add((bank), 4))

/* emits each thunk recorded by C13BIND: puts the thunk symbol in a near or far thunk
   segment (C13LABEL, made on first use) and lets EMIT_THIS_ADJUST_THUNK_HOOK write code
   that adds the offset to this and jumps to the function */
void C13BINDINGS(u16 type)
{
    u16 normal_label = 0, special_label = 0, label;
    u16 end = BANK_USED(C13_BIND_BANK_P);
    for (u16 position = 0; position < end; position += 6) {
        u16 special = (SYM_B(BW(position, VTHUNK_SYMBOL), SYM_FLAGS) & 0x80) != 0;
        if (special) {
            if (!special_label)
                special_label = C13LABEL(type, 1);
            label = special_label;
        } else {
            if (!normal_label)
                normal_label = C13LABEL(type, 0);
            label = normal_label;
        }
        u16 prepared = PREPARE_SYMBOL(BW(position, VTHUNK_SYMBOL));
        CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(prepared), A16(label));
        u16 saved = SELECT_SYMBOL_STREAM(BW(position, VTHUNK_SYMBOL));
        prepared = PREPARE_SYMBOL(BW(position, VTHUNK_FUNCTION));                 /* pascal: left to right */
        u16 offset = BW(position, VTHUNK_ADJUST);
        i16 width = C13WIDTH(SYM_W(BW(position, VTHUNK_FUNCTION), SYM_TYPE));
        CALL_FAR(EMIT_THIS_ADJUST_THUNK_HOOK, A16(prepared), A16(offset), A16(special), A16(width));
        SET_STREAM(saved);
    }
}

/* extra stack distance to this for a thunk of function type type: when the function
   returns a class through a hidden pointer (a class with constructors, or one whose size
   is not 1, 2 or 4), KIND_SIZE_TABLE[60], else 0 */
i16 C13WIDTH(u16 type)
{
    u16 result_type = TYPE_W(type, TYPE_TARGET);
    u16 width = (u16)TYPE_SIZE(result_type);
    if ((EXPR_FLAGS_AT(TYPE_W(result_type, TYPE_KIND)) & 0x40)
        && ((TYPE_B(result_type, TYPE_ATTRS) & 4) || (width != 1 && width != 2 && width != 4)))
        return KIND_SIZE_TABLE_AT(0x38 /* 1.01 (2.0: 3Ch) */);
    return 0;
}

/* ---- stage 10c part 6 ---- */

#define BANK_SPARE_101(bank) W(fp_add((bank), 2))
#define BANK_LIMIT_101(bank) W(fp_add((bank), 6))

/* the end-of-file driver: the scratch pool C13_BIND_BANK set up, then the pending
   declarations, initialisers, destructors and classes until nothing is queued.  1.01: one
   bank (2.0 also sets up C13_ORDER_BANK) */
void PROCESS_DEFERRED_DECLS(void)
{
    LEX_FILE_SERIAL_NODE = 0xFFFF;
    if (!NO_ERRORS_YET)
        return;
    BANK_SPARE_101(C13_BIND_BANK_P) = 0;
    BANK_USED(C13_BIND_BANK_P) = 0;
    BANK_LIMIT_101(C13_BIND_BANK_P) = 0;
    POOL_INIT(C13_BIND_BANK_P, 0);
    ++SUPPRESS_WARNINGS_DEPTH;
    C13DECLARATIONS();
    C13PENDING(FILE_INIT_EXPR_QUEUE);
    C13VALUES(TEMP_DESTRUCTOR_LIST);
    /* compiling functions and emitting tables can queue more: until nothing is pending */
    do {
        C13DECLARATIONS();
        if (!CPU_LEVEL_1_FLAG)
            C13CLASSES();
        FLUSH_PENDING_INITIALIZERS(0);
    } while (PENDING_DEFINITION_LIST);
    --SUPPRESS_WARNINGS_DEPTH;
}

/* builds _STDES_, the exit function that destroys the file's static objects, from the
   temporary-destructor list node (newest first) */
void C13VALUES(u16 node)
{
    if (!node)
        return;
    CODE_SEGMENT_ID = DEFAULT_CODE_SEGMENT_ID;
    STARTUP_BODY_ACTIVE = 1;
    ADD_EXIT_ENTRY(C13NEW(STR__STDES__P), 0x20);
    while (node) {
        APPEND_ANALYZED_EXPRESSION(UNPACK_EXPR_TREE(AT_W(TEMP_ENTRY_POOL_SEG, node + 4)));
        node = AT_W(TEMP_ENTRY_POOL_SEG, node);
    }
    END_FUNCTION_BODY();
    STARTUP_BODY_ACTIVE = 0;
}
