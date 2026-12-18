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
   same but for names and constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   LOOKUP_MEMBER, REPORT_MULTIPLE_DECLARATION (the source the same); ADD_STRUCT_MEMBER,
   BCC_STMT_FIND2, BUILD_SYMBOL_OPERAND (the same but for names and constants).

   1.01: ADD_STRUCT_MEMBER takes MEMB_C_RECSIZE, 0Ch, word-aligned (2.0: 11).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   FIND_MEMBER_IN_STRUCT, LOOKUP_SYMBOL (the same but for names and constants).

   1.01: FIND_MEMBER_IN_STRUCT reads the member list at TYPE_C_MEMBERS (6; bc20/port's C
   named it TYPE_C_PARAMS, 5). */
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


/* the symbol name in name space kind, from scope input up to (not including) the global
   scope, then among the visible globals (flag 200h); a local extern cell gives its global */
static u16 find_in_scope(u16 scope, u16 name, u8 kind)
{
    for (u16 node = SCOPE_W(scope, SCOPE_C_SYMBOLS); node; node = CSYM_W(node, CSYM_NEXT))
        if (CSYM_W(node, CSYM_NAME) == name && CSYM_B(node, CSYM_NAMESPACE) == kind)
            return CSYM_B(node, CSYM_CLASS) == 2 ? CSYM_W(node, CSYM_TYPE) : node;
    return 0;
}

static u16 find_global(u16 name, u8 kind)
{
    u16 node = NAME_W(name, NAME_SYMBOLS);
    while (node && CSYM_B(node, CSYM_NAMESPACE) != kind)
        node = CSYM_W(node, CSYM_NEXT);
    return node && (CSYM_W(node, CSYM_FLAGS) & 0x200) ? node : 0;
}

/* as LOOKUP_SYMBOL in the one scope given (a redeclaration in the same block) */
u16 BCC_STMT_FIND2(u16 name, u16 scope, u8 kind)
{
    if (scope != C_GLOBAL_SCOPE)
        return find_in_scope(scope, name, kind);
    return find_global(name, kind);
}

/* the struct or union member name: in the given type's members, or with type 0 (the left
   operand of . or -> is not a struct, as old C allowed) in every tag visible from input,
   then all global tags, stopping at a conflicting second match */
u16 LOOKUP_MEMBER(u16 name, u16 input, u16 type)
{
    if (type) {
        u16 node = TYPE_W(type, TYPE_C_MEMBERS);
        while (node && MEMBER_W(node, MEMB_NAME) != name)
            node = MEMBER_W(node, MEMB_NEXT);
        return node;
    }
    u16 mark = scratch_mark();
    farptr found = scratch_alloc(2);
    W(found) = 0;
    u16 scope;
    for (scope = input; scope; scope = SCOPE_W(scope, SCOPE_C_PARENT))
        if (!FIND_MEMBER_IN_SCOPE(scope, name, found))
            break;
    if (!scope)
        FIND_MEMBER_IN_SCOPE(C_GLOBAL_SCOPE, name, found);
    u16 result = W(found);
    scratch_release(mark);
    return result;
}

/* add a member to a member list (head, 0 when empty): name, offset or enumerator value,
   bit offset, bit width, type, flags byte.  A duplicate is reported and returned;
   otherwise the (possibly new) head is returned. */
u16 ADD_STRUCT_MEMBER(u16 name, u16 head, u16 type, u16 flags, u8 first, u8 second, u8 third)
{
    u16 node = head;
    if (node)
        for (;;) {
            if (MEMBER_W(node, MEMB_NAME) == name) {
                REPORT_MULTIPLE_DECLARATION(name);
                return node;
            }
            if (MEMBER_W(node, MEMB_NEXT) == 0)
                break;
            node = MEMBER_W(node, MEMB_NEXT);
        }
    u16 created = POOL_ALLOC_REUSE(MEMBER_SEGMENT_P, MEMB_C_RECSIZE);  /* 1.01: 0Ch, word-aligned (2.0: 11) */
    if (node)
        MEMBER_W(node, MEMB_NEXT) = created;
    else
        head = created;
    MEMBER_W(created, MEMB_NEXT) = 0;
    MEMBER_W(created, MEMB_NAME) = name;
    MEMBER_W(created, MEMB_C_OFFSET) = flags;
    MEMBER_B(created, MEMB_C_BIT_OFFSET) = first;
    MEMBER_B(created, MEMB_C_BIT_WIDTH) = second;
    MEMBER_W(created, MEMB_C_TYPE) = type;
    MEMBER_B(created, MEMB_C_FLAGS) = third;
    return head;
}

/* the expression leaf for identifier name, through the back end's node hooks: class 7 a
   node with the symbol's offset; 10 (an intrinsic: fatal without a type) and 1-4 an
   ordinary symbol node; 5 and 6 (locals, parameters) another node mode; 9 (an enumerator)
   an int constant; anything else (a typedef name) an error and an empty node.  0 when the
   name is not declared. */
u16 BUILD_SYMBOL_OPERAND(u16 name, u16 scope, u8 kind)
{
    u16 node = LOOKUP_SYMBOL(name, scope, kind);
    if (node == 0)
        return 0;
    u16 type = CSYM_W(node, CSYM_TYPE);
    switch (CSYM_B(node, CSYM_CLASS)) {
    case 7:
        return (u16)CALL_FAR(NEW_SYMBOL_NODE_HOOK, A16(4), A16(type), A16(node), A16(CSYM_W(node, CSYM_OFFSET)),
                             A16(CSYM_W(node, CSYM_FLAGS)));
    case 10:
        if (CSYM_W(node, CSYM_TYPE) == 0)
            REPORT_FATAL(MSG_BAD_CALL_INTRINSIC);
        /* fall through */
    case 1: case 2: case 3: case 4:
        return (u16)CALL_FAR(NEW_SYMBOL_NODE_HOOK, A16(1), A16(type), A16(node), A16(0), A16(CSYM_W(node, CSYM_FLAGS)));
    case 5: case 6:
        return (u16)CALL_FAR(NEW_SYMBOL_NODE_HOOK, A16(5), A16(type), A16(node), A16(0), A16(CSYM_W(node, CSYM_FLAGS)));
    case 9: {
        u16 mode = (u16)CALL_FAR(MODE_HOOK, A16(5));
        return (u16)CALL_FAR(NEW_CONST_NODE_HOOK, A16(mode), A32((i32)(i16)CSYM_W(node, CSYM_OFFSET)));
    }
    default:
        REPORT_ERROR(MSG_IMPROPER_USE_TYPEDEF);
        return (u16)CALL_FAR(NEW_EXPR_NODE_HOOK, A16(0), A16(0), A16(0), A16(0));
    }
}


#define DIAG_NAME_BUFFER W(DIAG_NAME_BUFFER_P)

void REPORT_MULTIPLE_DECLARATION(u16 name)
{
    DIAG_NAME_BUFFER = 0;
    REPORT_ERROR(MSG_MULTIPLE_DECLARATION, NAME_TEXT_COPY(name));
}

/* look for name in the members of the tag symbol owner: the first match goes to *found;
   0 when a later match conflicts with it (another offset or type), else 1 */
i16 FIND_MEMBER_IN_STRUCT(u16 owner, u16 name, farptr found)
{
    for (u16 node = TYPE_W(CSYM_W(owner, CSYM_TYPE), TYPE_C_MEMBERS); node; node = MEMBER_W(node, MEMB_NEXT))
        if (MEMBER_W(node, MEMB_NAME) == name) {
            if (W(found) == 0) {
                W(found) = node;
                return 1;
            }
            if (MEMBER_W(W(found), MEMB_C_OFFSET) != MEMBER_W(node, MEMB_C_OFFSET) ||
                !TYPE_RECORDS_COMPATIBLE(MEMBER_W(W(found), MEMB_C_TYPE), MEMBER_W(node, MEMB_C_TYPE), 0))
                return 0;
        }
    return 1;
}

u16 LOOKUP_SYMBOL(u16 name, u16 input, u8 kind)
{
    for (u16 scope = input; scope != 0 && scope != C_GLOBAL_SCOPE; scope = SCOPE_W(scope, SCOPE_C_PARENT))
        for (u16 node = SCOPE_W(scope, SCOPE_C_SYMBOLS); node; node = CSYM_W(node, CSYM_NEXT))
            if (CSYM_W(node, CSYM_NAME) == name && CSYM_B(node, CSYM_NAMESPACE) == kind)
                return CSYM_B(node, CSYM_CLASS) == 2 ? CSYM_W(node, CSYM_TYPE) : node;
    return find_global(name, kind);
}
