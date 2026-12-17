/* csymtab.c: from tc101/tcc/src/types/CSYMTAB.C (overlay ovr128): the C-mode symbol table.

   C symbols are 16-byte CSYM_POOL_SEG records (CSYM_* fields).  Their name space
   (CSYM_NAMESPACE: 0 ordinary, 1 label, 2 tag) is "storage" in the parameter lists, their
   class (CSYM_CLASS) "kind".  Global symbols hang on the name record (NAME_SYMBOLS), unnamed
   ones on C_UNNAMED_GLOBAL_LIST; locals in the symbol list (SCOPE_C_SYMBOLS) of a scope cell
   in SCOPE_POOL_SEG, the cells a tree (child, sibling, parent) rooted at C_GLOBAL_SCOPE.  An
   extern declared in a block is a global symbol plus a local class-2 cell whose CSYM_TYPE
   points at it.  Flags: 20h has a definition, 40h assigned, 80h used, 200h declared at file
   level and visible, 1000h in a register (CSYM_SEGMENT the register); 10h probably "far" (a
   helper called far; CSYM_SEGMENT then FFFFh).

   Carried from bc20/port/src/types/csymtab.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): CREATE_SCOPE, GET_STRING_LITERAL_SYMBOL (the source the same);
   DECLARE_UNNAMED_SYMBOL, FIND_MEMBER_IN_SCOPE, SET_SYMBOL_SEGMENT_FLAGGED (the source the
   same but for names and constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#define HASH_HEAD(h) W(fp_add(NAME_HASH_TABLE_P, 2 * (h)))

/* a new, empty scope cell as the first child of owner */
u16 CREATE_SCOPE(u16 owner)
{
    u16 cell = POOL_ALLOC_REUSE(SCOPE_POOL_SEG_P, 8);
    RTL_MEMSET(MK_FP(SCOPE_POOL_SEG, cell), 0, 8);
    SCOPE_W(cell, SCOPE_C_PARENT) = owner;
    SCOPE_W(cell, SCOPE_C_SIBLING) = SCOPE_W(owner, SCOPE_C_CHILD);
    SCOPE_W(owner, SCOPE_C_CHILD) = cell;
    return cell;
}

/* FIND_MEMBER_IN_STRUCT over every tag (class 11) of one scope; for the global scope the
   whole name hash table and then the unnamed list.  0 stops the search (a conflict). */
i16 FIND_MEMBER_IN_SCOPE(u16 scope, u16 name, farptr found)
{
    if (scope == C_GLOBAL_SCOPE) {
        for (i16 bucket = 0; bucket < 0x400; bucket++)
            for (u16 chain = HASH_HEAD(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
                for (u16 node = NAME_W(chain, NAME_SYMBOLS); node; node = CSYM_W(node, CSYM_NEXT))
                    if (CSYM_B(node, CSYM_CLASS) == 11 && !FIND_MEMBER_IN_STRUCT(node, name, found))
                        return 0;
        for (u16 c = C_UNNAMED_GLOBAL_LIST; c; c = CSYM_W(c, CSYM_NEXT))
            if (CSYM_B(c, CSYM_CLASS) == 11 && !FIND_MEMBER_IN_STRUCT(c, name, found))
                return 0;
    } else
        for (u16 c = SCOPE_W(scope, SCOPE_C_SYMBOLS); c; c = CSYM_W(c, CSYM_NEXT))
            if (CSYM_B(c, CSYM_CLASS) == 11 && !FIND_MEMBER_IN_STRUCT(c, name, found))
                return 0;
    return 1;
}

/* an unnamed class-5 symbol of the type in the current declaration scope (a temporary) */
u16 DECLARE_UNNAMED_SYMBOL(u16 type)
{
    return DECLARE_SYMBOL(0, C_DECL_SCOPE, 0, 5, type, 0, 0);
}

u16 GET_STRING_LITERAL_SYMBOL(void) { return C_STRING_LITERAL_SYMBOL; }

void SET_SYMBOL_SEGMENT_FLAGGED(u16 node, u16 value)
{
    CSYM_W(node, CSYM_SEGMENT) = value;
    CSYM_W(node, CSYM_FLAGS) |= 0x1000;
}
