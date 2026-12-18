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
   names and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"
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
