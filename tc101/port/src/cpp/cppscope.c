/* cppscope.c: from tc101/tcc/src/cpp/CPPSCOPE.C (overlay ovr098): the C++ front end's basic
   tables, used by every other C++ file: record allocation for types, members, symbols, scopes,
   formal parameters and list cells; name lookup; scopes; and the "prepared" storage records
   that hand a symbol over to the code generator.  - Types (TYPE_POOL): CREATE_TYPE allocates a
   record (struct, union and enum types also get a tag body); INTERN_QUALIFIED_TYPE and
   FIND_EQUIVALENT_TYPE share identical pointer and qualified types so that type comparisons
   can often compare record offsets.  Duplicate pointer records found outside function bodies
   are kept on DUPLICATE_TYPE_FREE_LIST for reuse.  - Names: every identifier is a NAME_POOL
   record whose NAME_SYMBOLS heads a chain of the global symbols with that name; the low three
   bits of SYM_STORAGE_CLASS tell the name space (1 ordinary, 2 tag).  The global scope's name
   and tag lists hold the marker records GLOBAL_SCOPE_NAMES and GLOBAL_SCOPE_TAGS, meaning
   "search the name's global chain" (C0FIND).  Other scopes keep plain lists.  - Members:
   DECLARE_MEMBER adds to STRUCT_BODY_TYPE, the class being defined; FIND_MEMBER_BY_NAME looks
   a name up in one class through a 32-entry cache.  - Scopes: PUSH_SCOPE and POP_SCOPE;
   POP_SCOPE also warns about unused locals and parameters and fixes up label records for
   gotos.  - PREPARE_SYMBOL makes the 10-byte storage record {head, segment, intrinsic number,
   symbol, flags} for a symbol; the record offset has bit 0 set when it lives in
   STORAGE_POOL_SEG (autos and parameters) instead of CSYM_POOL_SEG.  Several searches put the
   key into record 0 first, so the loop always ends (a sentinel).  FIND_EQUIVALENT_TYPE and
   FIND_MEMBER_BY_NAME are inline assembly in the original; the port spells them in C.

   Carried from bc20/port/src/cpp/cppscope.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_TYPE_PRIMARY, C0MARK, C56_NAME_FLAGS, FIND_NAME_IN_LIST,
   FIND_SYMBOL_IN_SCOPES, LIST_CELL_FREE, LOOKUP_NAME, PUSH_SCOPE (the source the same);
   ALLOC_FORMAL_RECORD, ALLOC_JUMP_RECORD, LIST_CONS, LIST_CONS_ALT (the source the same but
   for names and constants); DECLARE_MEMBER_ALIAS (1.01's source naming fields and constants
   that 2.0's wrote as offsets and numbers); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"

/* the symbol called name in list (a scope's name or tag list), or 0; the global markers
   search the global chains */
u16 FIND_NAME_IN_LIST(u16 name, u16 list)
{
    if (list == GLOBAL_SCOPE_NAMES)
        return C0FIND(name, 1);
    if (list == GLOBAL_SCOPE_TAGS)
        return C0FIND(name, 2);
    SYM_W(0, SYM_NAME) = name;
    while (SYM_W(list, SYM_NAME) != name)
        list = SYM_W(list, SYM_NEXT);
    return list;
}

/* looks name up in the open block scopes from the innermost out, not including the global
   scope.  In C++ tags are found too, and the search stops at the function's outermost
   scope */
i16 FIND_SYMBOL_IN_SCOPES(u16 name)
{
    u16 found = 0;
    for (u16 scope = CURRENT_SCOPE; scope != GLOBAL_SCOPE; scope = SCOPE_W(scope, SCOPE_PARENT)) {
        found = FIND_NAME_IN_LIST(name, SCOPE_W(scope, SCOPE_NAMES));
        if (CPP_MODE && found == 0)
            found = FIND_NAME_IN_LIST(name, SCOPE_W(scope, SCOPE_TAGS));
        if (found != 0)
            break;
        if (CPP_MODE && SCOPE_B(scope, SCOPE_IS_FUNCTION) != 0)
            break;
    }
    return (i16)found;
}

/* full lookup of an ordinary name: block scopes, then global names, then in C++ global
   tags */
u16 LOOKUP_NAME(u16 name)
{
    u16 symbol = (u16)FIND_SYMBOL_IN_SCOPES(name);
    if (symbol == 0)
        symbol = FIND_NAME_IN_LIST(name, GLOBAL_SCOPE_NAMES);
    if (CPP_MODE && symbol == 0)
        symbol = FIND_NAME_IN_LIST(name, GLOBAL_SCOPE_TAGS);
    return symbol;
}

/* looks up a tag: the tag lists of the open block scopes, then the global chain (name
   space 2, with record 0 as the sentinel).  The tag symbol or 0 */
u16 BCC_TYPE_PRIMARY(u16 name)
{
    for (u16 scope = CURRENT_SCOPE; scope != GLOBAL_SCOPE; scope = SCOPE_W(scope, SCOPE_PARENT)) {
        u16 symbol = FIND_NAME_IN_LIST(name, SCOPE_W(scope, SCOPE_TAGS));
        if (symbol != 0)
            return symbol;
    }
    SYM_B(0, SYM_STORAGE_CLASS) = (SYM_B(0, SYM_STORAGE_CLASS) & 0xF8) | 2;
    u16 symbol = NAME_W(name, NAME_SYMBOLS);
    while ((SYM_B(symbol, SYM_STORAGE_CLASS) & 7) != 2)
        symbol = SYM_W(symbol, SYM_NEXT);
    return symbol;
}

/* opens a scope inside the current one (kind 1 for a function body).  The new scope
   starts with the enclosing scope's list of temporaries to destroy */
void PUSH_SCOPE(u8 kind)
{
    u16 scope = ALLOC_SCOPE();
    SCOPE_W(scope, SCOPE_TEMPS) = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
    SCOPE_B(scope, SCOPE_IS_FUNCTION) = kind;
    SCOPE_W(scope, SCOPE_PARENT) = CURRENT_SCOPE;
    CURRENT_SCOPE = scope;
}

/* a zeroed 10-byte pending-goto record linked on PENDING_GOTO_LIST */
u16 ALLOC_JUMP_RECORD(void)
{
    u16 block = POOL_ALLOC(LABEL_POOL_SEG_P, 10);
    RTL_MEMSET(MK_FP(LABEL_POOL_SEG, block), 0, 10);
    LABEL_W(block, GOTO_NEXT) = PENDING_GOTO_LIST;
    PENDING_GOTO_LIST = block;
    return block;
}

u16 C56_NAME_FLAGS(u16 record)
{
    return SYM_B(GET_PREPARED_SYMBOL(record), SYM_FLAGS);
}

/* a new list cell (next, value); LIST_CELL_FREE frees one.  LIST_CONS_ALT makes the same
   kind of cell in LIST_CELL_POOL_SEG */
u16 LIST_CONS(u16 next, u16 value)
{
    u16 cell = POOL_ALLOC_REUSE(CONS_CELL_POOL_SEG_P, 4);
    CONS_W(cell, CONS_NEXT) = next;
    CONS_W(cell, CONS_VALUE) = value;
    return cell;
}

void LIST_CELL_FREE(u16 cell)
{
    POOL_FREE_ITEM(CONS_CELL_POOL_SEG_P, cell);
}

u16 LIST_CONS_ALT(u16 next, u16 value)
{
    u16 cell = POOL_ALLOC_REUSE(LIST_CELL_POOL_SEG_P, 4);
    LCELL_W(cell, LCELL_NEXT) = next;
    LCELL_W(cell, LCELL_VALUE) = value;
    return cell;
}

/* records the current SCOPE_LINK10_MARK (and, with both, TYPE_POOL_LENGTH) in every open
   block scope, so closing them does not throw away records made now */
void C0MARK(u8 both)
{
    for (u16 scope = CURRENT_SCOPE; scope != GLOBAL_SCOPE; scope = SCOPE_W(scope, SCOPE_PARENT)) {
        SCOPE_W(scope, SCOPE_SAVED_LINK10_MARK) = SCOPE_LINK10_MARK;
        if (both)
            SCOPE_W(scope, SCOPE_SAVED_TYPE_LENGTH) = TYPE_POOL_LENGTH;
    }
}

/* a zeroed 10-byte formal parameter record */
u16 ALLOC_FORMAL_RECORD(void)
{
    u16 record = POOL_ALLOC(FORMAL_POOL_SEG_P, 10);
    RTL_MEMSET(MK_FP(FORMAL_POOL_SEG, record), 0, 10);
    return record;
}

/* makes the member of an anonymous union visible as a plain name in the current scope: a
   symbol of storage class 14 that refers to member of the union object record */
void DECLARE_MEMBER_ALIAS(u16 member, u16 record)
{
    u16 symbol = BCC_TYPE_CREATE(MEMBER_W(member, MEMB_NAME), 8);
    SYM_B(symbol, SYM_STORAGE_CLASS) = (SYM_B(symbol, SYM_STORAGE_CLASS) & 7) | 0x70;
    SYM_W(symbol, SYM_TYPE) = MEMBER_W(member, MEMB_TYPE);
    SYM_W(symbol, SYM_ALIAS_MEMBER) = member;
    SYM_W(symbol, SYM_ALIAS_OBJECT) = record;
}
