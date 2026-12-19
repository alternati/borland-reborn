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
   PROCESS_DEFERRED_DECLS, C13VALUES (1.01's differences in the comment above each).

   Stage 10c part 7 writes from 1.01's source, bc20/port's C read beside it: C13NEW,
   C13INITIALIZE, FLUSH_PENDING_INITIALIZERS, C13EMIT, C13WALK, C13LABEL, C13BUILD,
   C13CLASSES (1.01's differences in the comment above each).

   Stage 10c part 9 writes from 1.01's source, bc20/port's C read beside it: C13SLOT,
   C13COLLECT, C13INHERITED, C13OVERRIDE, C13PATH, C13VIRTUAL (1.01's differences in the
   comment above each). */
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

/* ---- stage 10c part 7 ---- */

#define FW_101(n, o) AT_W(INIT_RECORD_POOL_SEG, (n) + (o))
#define NOWHERE_101 W(fp_add(NO_SOURCE_LOCATION_P, 4)), W(fp_add(NO_SOURCE_LOCATION_P, 2)), W(NO_SOURCE_LOCATION_P)
/* a 6-byte slot record of the caller's table: key 0, symbol 2, offset 4 */
#define SLOT_SYMBOL_101(table, i) W(fp_add((table), (i) * 6 + 2))
#define SLOT_OFFSET_101(table, i) W(fp_add((table), (i) * 6 + 4))

/* declares a static function void name(void) (one of the start-up and exit functions),
   marks it defined and used, opens its body with no source position and returns its
   prepared storage record.  1.01: SYM_FUNC_FLAGS a byte; FUNCTION_DEF_POSITION one long
   (2.0 clears another word first) */
u16 C13NEW(farptr name)
{
    u16 symbol = DECLARE_GLOBAL_SYMBOL(name, VOID_NOARG_FUNC_TYPE, 0, 0);
    SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x18;
    SYM_B(symbol, SYM_FLAGS) |= 5;
    SYM_B(symbol, SYM_FUNC_FLAGS) |= 8;
    CURRENT_TOKEN_FILE = 0;
    CURRENT_TOKEN_LINE = 0;
    CURRENT_SOURCE_FILE = 0;
    FUNCTION_DEF_LINE = 0;
    W(FUNCTION_DEF_POSITION_P) = 0;
    W(fp_add(FUNCTION_DEF_POSITION_P, 2)) = 0;
    BEGIN_FUNCTION_BODY(symbol, VOID_NOARG_FUNC_TYPE);
    return PREPARE_SYMBOL(symbol);
}

/* compiles the body of a special member that the compiler declared for a class (default
   or copy constructor, assignment, destructor): the expression comes from
   BUILD_SPECIAL_MEMBER_BODY.  A function returning a value gets a return statement: a
   constructor returns this, an assignment *this.  Warnings are suppressed.  1.01: the
   return node goes in as built (no ANALYZE_AND_DECAY or SIMPLIFY_EXPRESSION);
   FUNCTION_DEF_POSITION one long */
void C13INITIALIZE(u16 symbol)
{
    ++SUPPRESS_WARNINGS_DEPTH;
    u8 member = SYM_W(symbol, SYM_FUNC_KIND) == 3;
    CURRENT_SOURCE_FILE = 0;
    FUNCTION_DEF_LINE = 0;
    W(FUNCTION_DEF_POSITION_P) = 0;
    W(fp_add(FUNCTION_DEF_POSITION_P, 2)) = 0;
    if (SYM_B(symbol, SYM_FLAGS) & 0x10)
        CURRENT_CLASS_TYPE = SYM_W(SYM_W(symbol, SYM_OWNER_CLASS), SYM_TYPE);
    BEGIN_FUNCTION_BODY(symbol, SYM_W(symbol, SYM_TYPE));
    CTOR_THIS_SYMBOL = LOOKUP_NAME(THIS_NAME);
    u16 result_type = TYPE_W(CURRENT_FUNCTION_TYPE, TYPE_TARGET);
    u16 expression = BUILD_SPECIAL_MEMBER_BODY(symbol);
    if (result_type == VOID_TYPE)
        APPEND_ANALYZED_EXPRESSION(expression);
    else {
        if (member)
            expression = JOIN_COMMA_EXPR(expression, BUILD_THIS_NODE(CTOR_THIS_SYMBOL));
        else
            expression = MAKE_UNARY_NODE(TOK_STAR, expression);
        expression = MAKE_BINARY_NODE(TOK_RETURN, 0, expression);
        EXPR_W(expression, EXPR_TYPE) = result_type;
        APPEND_RETURN_JUMP_BLOCK(expression, NOWHERE_101);
    }
    END_FUNCTION_BODY();
    CURRENT_CLASS_TYPE = 0;
    --SUPPRESS_WARNINGS_DEPTH;
}

/* writes the initial data of each temporary on PENDING_INIT_LIST into its symbol's segment
   and removes it from the list.  With partial set only symbols of storage class 4 are
   done; the others stay queued */
void FLUSH_PENDING_INITIALIZERS(u8 partial)
{
    u16 previous = 0;
    for (u16 node = PENDING_INIT_LIST; node; node = FW_101(node, MINIT_NEXT)) {
        if (partial && (SYM_B(FW_101(node, MINIT_TARGET), SYM_STORAGE_CLASS) >> 3) != 4) {
            previous = node;
            continue;
        }
        u16 saved = SELECT_SYMBOL_STREAM(FW_101(node, MINIT_TARGET));
        for (u16 expression = FW_101(node, MINIT_EXPR); expression; expression = QW(expression, PEXPR_LEFT))
            EMIT_CONST_INIT_VALUE(UNPACK_EXPR_TREE(QW(expression, PEXPR_RIGHT)));
        SET_STREAM(saved);
        if (!previous)
            PENDING_INIT_LIST = FW_101(node, MINIT_NEXT);
        else
            FW_101(previous, MINIT_NEXT) = FW_101(node, MINIT_NEXT);
    }
}

/* writes the count+1 entries of slot table table as constant data into the current
   stream; *size gets the bytes written.  1.01: the table a far pointer parameter; a
   positive offset is cleared before the entry is looked at; the function flags a byte */
void C13EMIT(i16 count, farptr table, farptr size)
{
    W(size) = 0;
    for (i16 index = 0; index <= count; ++index) {
        if ((i16)SLOT_OFFSET_101(table, index) > 0)
            SLOT_OFFSET_101(table, index) = 0;
        u16 symbol = SLOT_SYMBOL_101(table, index);
        if (SYM_B(symbol, SYM_FUNC_FLAGS) & 0x20)
            symbol = (TYPE_B(SYM_W(symbol, SYM_TYPE), TYPE_FUNC_FLAGS) & 1) ? FAR_PURE_ERROR_SYMBOL : NEAR_PURE_ERROR_SYMBOL;
        else if (SLOT_OFFSET_101(table, index))
            symbol = C13BIND(SLOT_OFFSET_101(table, index), symbol);
        u16 expression = BUILD_SYMBOL_EXPR(symbol);
        W(size) += (u16)TYPE_SIZE(EXPR_W(expression, EXPR_TYPE));
        EMIT_CONST_INIT_VALUE(expression);
    }
}

/* emits the table parts of class type (at offset in the complete class) and recursively
   of its non-virtual bases.  A base that shares its derived class's table pointer
   (indirect) emits nothing itself.  *size adds up the bytes emitted.  1.01: no root or
   virtual base list (virtual bases are C13VIRTUAL's); the slot table the caller's.  The
   original frame from BP-4: emitted at 0, count at 2 */
void C13WALK(u16 type, u16 offset, u16 parent, u8 indirect, farptr table, farptr size)
{
    if (!indirect) {
        u16 mark = scratch_mark();
        farptr v = scratch_alloc(4);
        farptr emitted = v, count = fp_add(v, 2);
        C13INHERITED(type, offset, count, table);
        C13OVERRIDE(parent, offset, SW(count), table);
        C13EMIT(SW(count), table, emitted);
        W(size) += W(emitted);
        scratch_release(mark);
    }
    u16 base = TYPE_W(type, TAG_BASES);
    if (base) {
        u16 path = POOL_ALLOC_REUSE(BASE_PATH_POOL_SEG_P, BPATH_RECSIZE);
        BPATH_W(path, BPATH_PARENT) = parent;
        BPATH_W(path, BPATH_CHILD) = 0;
        BPATH_W(path, BPATH_OFFSET) = offset;
        BPATH_W(path, BPATH_TYPE) = type;
        if (parent)
            BPATH_W(parent, BPATH_CHILD) = path;
        while (base) {
            if (!BASE_B(base, BASE_VIRTUAL))
                C13WALK(BASE_W(base, BASE_TYPE), (u16)(BASE_W(base, BASE_OFFSET) + offset), path, BASE_B(base, BASE_USED), table, size);
            base = BASE_W(base, BASE_NEXT);
        }
        POOL_FREE_ITEM(BASE_PATH_POOL_SEG_P, path);
        if (parent)
            BPATH_W(parent, BPATH_CHILD) = 0;
    }
}

/* the code segment for the class's thunks: a new segment named after the mangled table
   symbol plus "@VSF" (far thunks, special set) or "@VSN" (near).  1.01: always; no
   VTABLE_MODE test */
u16 C13LABEL(u16 type, u8 special)
{
    u16 segment = DEFAULT_CODE_SEGMENT_ID;
    if (special)
        segment |= 0x8000;
    farptr name = MANGLE_SYMBOL_NAME(TYPE_W(type, TAG_VTABLE_SYMBOL));
    name = STRING_APPEND(name, special ? STR_VSF_P : STR_VSN_P);
    u16 id = (u16)(OBJ_EXTERN_INDEX++ + 0x4000);                   /* pascal: left to right */
    return DEFINE_SEGMENT_FIXED_ID(id, segment, 2, BCC_INTERN_STRING(name));
}

/* emits the whole virtual table of class type: in mode 3 gives the table symbol its own
   named segment, selects that stream and writes the parts of the class and its
   non-virtual bases, then those of the virtual bases, and finally the thunks.  *size gets
   the table size.  1.01: the slot table a local array (128 records); one bank; no far
   table segment or dispatch header; segment 0 is unset (2.0: FFFFh).  The original frame
   from BP-306h: the table at 0 */
void C13BUILD(u16 type, farptr size)
{
    u16 mark = scratch_mark();
    farptr table = scratch_alloc(0x306);
    BANK_LIMIT_101(C13_BIND_BANK_P) = 0;
    BANK_USED(C13_BIND_BANK_P) = 0;
    if (VTABLE_MODE == 3) {
        u16 symbol = TYPE_W(type, TAG_VTABLE_SYMBOL);
        u16 prepared = PREPARE_SYMBOL(symbol);
        if (!(u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(prepared))) {
            u16 id = (u16)(OBJ_EXTERN_INDEX + 0x4000);               /* pascal: left to right */
            u16 label = DEFINE_SEGMENT_FIXED_ID(id, DATA_SEGMENT_ID, 2, BCC_INTERN_STRING(MANGLE_SYMBOL_NAME(symbol)));
            CALL_FAR(SET_SYMBOL_SEGMENT_HOOK, A16(prepared), A16(label));
            CALL_FAR(SET_SYMBOL_OFFSET_HOOK, A16(prepared), A16(OBJ_EXTERN_INDEX++));
            SET_PREPARED_FLAGS(prepared, 0x100);
        }
    }
    u16 saved = SELECT_SYMBOL_STREAM(TYPE_W(type, TAG_VTABLE_SYMBOL));
    W(size) = 0;
    C13WALK(type, 0, 0, 0, table, size);
    C13VIRTUAL(type, table, size);
    SET_STREAM(saved);
    C13BINDINGS(type);
    scratch_release(mark);
}

/* emits the virtual table of each class on VTABLE_CLASS_LIST whose table symbol is used
   (SYM_FLAGS 4) or always in mode 2, once (SYM_FLAGS 1 marks it done), and stores the size
   in the table symbol's array type.  1.01: the table symbol in the class record.  The
   original frame from BP-4: size at 0 */
void C13CLASSES(void)
{
    for (u16 node = VTABLE_CLASS_LIST; node; node = DW(node, 0)) {
        u16 type = SYM_W(DW(node, 2), SYM_TYPE);
        u16 symbol = TYPE_W(type, TAG_VTABLE_SYMBOL);
        if (((SYM_B(symbol, SYM_FLAGS) & 4) || CPU_IS_286) && !(SYM_B(symbol, SYM_FLAGS) & 1)) {
            SYM_B(symbol, SYM_FLAGS) |= 1;
            u16 mark = scratch_mark();
            farptr size = scratch_alloc(4);
            C13BUILD(type, size);
            TYPE_UL(SYM_W(symbol, SYM_TYPE), TYPE_ARRAY_COUNT) = W(size);
            scratch_release(mark);
        }
    }
}

/* ---- stage 10c part 9, from 1.01's source (carry.tsv: absent) ---- */

#define SLOT_KEY_101(table, i) W(fp_add((table), (i) * 6))
#define MBF_KIND 3              /* SYMKIND.H */
#define MBK_FUNCTION 3

/* finds or inserts the slot record with virtual index key in the sorted table (binary
   search over *count+1 records, *count the last index); a new record gets key and symbol 0
   and *count grows.  1.01: the table is the caller's array, so the record is a far
   pointer, and the new record's offset is not cleared */
farptr C13SLOT(u16 key, farptr table, farptr count)
{
    i16 high = SW(count), low = 0, middle = 0;
    while (low <= high) {
        middle = (i16)((low + high) / 2);
        if (SLOT_KEY_101(table, middle) == key)
            return fp_add(table, (u16)middle * 6);
        if (SLOT_KEY_101(table, middle) > key)
            high = (i16)(middle - 1);
        else
            low = (i16)(middle + 1);
    }
    i16 position = (i16)(high + 1);
    i16 end = ++SW(count);
    for (; end > position; --end)
        for (int i = 0; i < 6; i += 2)
            W(fp_add(table, (u16)end * 6 + i)) = W(fp_add(table, (u16)(end - 1) * 6 + i));
    SLOT_KEY_101(table, position) = key;
    SLOT_SYMBOL_101(table, position) = 0;
    return fp_add(table, (u16)position * 6);
}

/* enters every virtual function of class type into its slot unless the slot already has
   one: classes are visited most derived first, so the overrider wins.  1.01: the slot
   gets the class's offset */
void C13COLLECT(u16 type, u16 offset, farptr count, farptr table)
{
    for (u16 member = TYPE_W(type, TAG_MEMBERS); member; member = MEMBER_W(member, MEMB_NEXT)) {
        if ((MEMBER_B(member, MEMB_FLAGS) & MBF_KIND) != MBK_FUNCTION)
            continue;
        for (u16 symbol = MEMBER_W(member, MEMB_VALUE); symbol; symbol = SYM_W(symbol, SYM_NEXT_OVERLOAD)) {
            if ((i16)SYM_W(symbol, SYM_VIRTUAL_INDEX) > 0) {
                farptr slot = C13SLOT(SYM_W(symbol, SYM_VIRTUAL_INDEX), table, count);
                if (!W(fp_add(slot, 2))) {
                    W(fp_add(slot, 2)) = symbol;
                    W(fp_add(slot, 4)) = offset;
                }
            }
        }
    }
}

/* fills the slot table for class type and the chain of bases sharing its table pointer
   (BASE_USED); *count is the last slot index, -1 when the class has no virtual table.
   1.01: offset follows the chain */
void C13INHERITED(u16 type, u16 offset, farptr count, farptr table)
{
    SW(count) = -1;
    if ((i16)TYPE_W(type, TAG_VTABLE_SIZE) <= 0)
        return;
    while (type) {
        C13COLLECT(type, offset, count, table);
        u16 base = TYPE_W(type, TAG_BASES);
        type = 0;
        for (; base; base = BASE_W(base, BASE_NEXT))
            if (BASE_B(base, BASE_USED)) {
                type = BASE_W(base, BASE_TYPE);
                offset = (u16)(offset + BASE_W(base, BASE_OFFSET));
            }
    }
}

/* path is the chain of classes from the complete object down to the subobject at offset
   whose table is being filled.  For each slot the classes are searched from the top down
   for a function of the same name and signature; the first found replaces the slot's
   function, and the slot's offset becomes that class's offset less the subobject's */
void C13OVERRIDE(u16 path, u16 offset, i16 count, farptr table)
{
    if (!path)
        return;
    for (i16 index = 0; index <= count; ++index) {
        u16 name = SYM_W(SLOT_SYMBOL_101(table, index), SYM_NAME);
        u16 type = SYM_W(SLOT_SYMBOL_101(table, index), SYM_TYPE);
        u16 node = path;
        while (BPATH_W(node, BPATH_PARENT))
            node = BPATH_W(node, BPATH_PARENT);
        while (node) {
            u16 member = FIND_MEMBER_BY_NAME(name, BPATH_W(node, BPATH_TYPE));
            u16 symbol;
            for (symbol = MEMBER_W(member, MEMB_VALUE); symbol; symbol = SYM_W(symbol, SYM_NEXT_OVERLOAD))
                if (SAME_SIGNATURE(SYM_W(symbol, SYM_TYPE), type)) {
                    SLOT_SYMBOL_101(table, index) = symbol;
                    SLOT_OFFSET_101(table, index) = (u16)(BPATH_W(node, BPATH_OFFSET) - offset);
                    break;
                }
            if (symbol)
                break;
            node = BPATH_W(node, BPATH_CHILD);
        }
    }
}

/* for virtual base target, walks every derivation path from class type (at offset) down
   to it, extending the path chain, and runs C13OVERRIDE for each path that reaches target
   as a virtual base.  1.01: offsets relative to the virtual base, no C13BASE lookup */
void C13PATH(u16 type, u16 offset, u16 target, u16 parent, i16 count, farptr table)
{
    u16 path = POOL_ALLOC_REUSE(BASE_PATH_POOL_SEG_P, BPATH_RECSIZE);
    BPATH_W(path, BPATH_PARENT) = parent;
    BPATH_W(path, BPATH_CHILD) = 0;
    BPATH_W(path, BPATH_OFFSET) = offset;
    BPATH_W(path, BPATH_TYPE) = type;
    if (parent)
        BPATH_W(parent, BPATH_CHILD) = path;
    for (u16 base = TYPE_W(type, TAG_BASES); base; base = BASE_W(base, BASE_NEXT)) {
        if (BASE_B(base, BASE_VIRTUAL) && BASE_W(base, BASE_TYPE) == target)
            C13OVERRIDE(path, 0, count, table);
        else
            C13PATH(BASE_W(base, BASE_TYPE), (u16)(BASE_W(base, BASE_OFFSET) + offset), target, path, count, table);
    }
    POOL_FREE_ITEM(BASE_PATH_POOL_SEG_P, path);
    if (parent)
        BPATH_W(parent, BPATH_CHILD) = 0;
}

/* emits the table part of each virtual base of type, filled here (C13INHERITED, then
   C13PATH from type at minus the base's offset) and emitted at once; the list is freed as
   it is walked.  The original frame from BP-4: emitted at 0, count at 2 */
void C13VIRTUAL(u16 type, farptr table, farptr size)
{
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(4);
    farptr emitted = v, count = fp_add(v, 2);
    u16 bases = COLLECT_VBASES(type);
    while (bases) {
        C13INHERITED(BASE_W(bases, BASE_TYPE), 0, count, table);
        C13PATH(type, (u16)-BASE_W(bases, BASE_OFFSET), BASE_W(bases, BASE_TYPE), 0, SW(count), table);
        C13EMIT(SW(count), table, emitted);
        W(size) += W(emitted);
        u16 node = bases;
        bases = BASE_W(bases, BASE_NEXT);
        POOL_FREE_ITEM(BASE_LIST_SEG_P, node);
    }
    scratch_release(mark);
}
