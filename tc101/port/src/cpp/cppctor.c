/* cppctor.c: from tc101/tcc/src/cpp/CPPCTOR.C (overlay ovr068): the expression builders behind
   C++ object lifetime.  Nothing here parses; callers in CTORBODY.C, CPPINIT.C, CPPEXPCK.C,
   SPECMEMB.C, BASECONV.C and the statement parser ask for ready-made expression trees: -
   constructor and destructor calls (BUILD_CONSTRUCTOR_CALL, BUILD_DESTRUCTOR_CALL,
   BUILD_SPECIAL_MEMBER_CALL), including arrays through the vector delete helper; - the pieces
   of a constructor body: base, virtual-base and member initializers (BUILD_BASE_INITS,
   BUILD_VBASE_INITS, BUILD_MEMBER_INITS) and the stores of virtual table pointers
   (BUILD_VPTR_INITS); and of a destructor body (BUILD_DESTRUCTOR_BODY); - temporaries that
   need destroying: REGISTER_TEMP_DESTRUCTOR keeps a list of packed destructor calls with
   serial numbers, and BUILD_TEMP_DESTRUCTORS emits the calls between two points of that list;
   - base-class questions (IS_BASE_CLASS, IS_UNIQUE_BASE, COLLECT_VBASES) and lookups of the
   default constructor, copy constructor and copy assignment.  Trees are built with token
   codes: 0Bh '=', 16h '+', 18h unary '*', 1Bh binary '&', 1Dh unary '&', 2Fh '.', 5
   initialization, and MAKE_CONDITIONAL_NODE(6Bh or 20h, c, a, b) for c ? a : b.  TOKEN_NAMES[]
   doubles as the table of special member names: [5] constructors, [6] destructors, [0Bh]
   operator=, [72h] the this parameter, [73h] the hidden virtual table pointer member and the
   constructors' hidden virtual-base flag.  A class with virtual bases gets one more hidden int
   parameter in its constructors (0 for a complete object, 1 for a base subobject); destructors
   get a flag parameter too (bit 1 call operator delete, bit 2 destroy virtual bases).  Base
   lists are 9-byte BASE records; the mem-initializer list is MINIT records.

   Carried from bc20/port/src/cpp/cppctor.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BUILD_TEMP_DESTRUCTORS, COPY_MEMBER_RECORD, FIND_INIT_BY_BASE,
   FIND_INIT_BY_MEMBER, FREE_PARAM_ITEM, FREE_TEMP_ENTRY (the source the same);
   ALLOC_INIT_ENTRY, FIND_COPY_ASSIGN, FIND_COPY_CTOR (the source the same but for names and
   constants); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "exprop.h"
#include "protos.h"
#include "calls.h"

#define E(n, o) EXPR_W((n), (o))

void FREE_TEMP_ENTRY(u16 node)
{
    POOL_FREE_ITEM(TEMP_ENTRY_POOL_SEG_P, node);
}

/* comma expression of the destructor calls for every entry on the list from that is newer
   than the list position to, newest first; the result gets the current token's
   position */
u16 BUILD_TEMP_DESTRUCTORS(u16 from, u16 to)
{
    u16 result = 0;
    while (TDTOR_W(to, TDTOR_SERIAL) > TDTOR_W(from, TDTOR_SERIAL))
        to = TDTOR_W(to, TDTOR_NEXT);
    while (TDTOR_W(from, TDTOR_SERIAL) > TDTOR_W(to, TDTOR_SERIAL)) {
        result = JOIN_COMMA_EXPR(result, UNPACK_EXPR_TREE(TDTOR_W(from, TDTOR_EXPR)));
        from = TDTOR_W(from, TDTOR_NEXT);
    }
    if (result) {
        E(result, EXPR_SRC_FILE) = CURRENT_TOKEN_FILE;
        E(result, EXPR_SRC_LINE) = CURRENT_TOKEN_LINE;
        E(result, EXPR_SRC_WORD3) = CURRENT_TOKEN_LOC_WORD3;
    }
    return result;
}

/* copies the 12-byte member record source into a new record, linked before next, with
   the access bits 2-4 replaced by kind and MEMB_VALUE replaced by type */
u16 COPY_MEMBER_RECORD(u16 source, u16 type, u16 next, u16 kind)
{
    u16 member = C9_ALLOC_MEMBER(0);
    for (int i = 0; i < 12; i += 2)
        MEMBER_W(member, i) = MEMBER_W(source, i);
    MEMBER_W(member, MEMB_NEXT) = next;
    MEMBER_B(member, MEMB_FLAGS) = (MEMBER_B(member, MEMB_FLAGS) & 0xE3) | ((kind & 7) << 2);
    MEMBER_W(member, MEMB_VALUE) = type;
    return member;
}

u16 FIND_COPY_CTOR(u16 type, u8 any)
{
    return FIND_COPY_MEMBER(5, type, any);
}

u16 FIND_COPY_ASSIGN(u16 type, u8 any)
{
    return FIND_COPY_MEMBER(0x0B, type, any);
}

/* the entry of the mem-initializer list node whose target is key (a member record, or a
   base class type), or 0 */
u16 FIND_INIT_BY_MEMBER(u16 key, u16 node)
{
    while (node) {
        if (MINIT_W(node, MINIT_TARGET) == key)
            return node;
        node = MINIT_W(node, MINIT_NEXT);
    }
    return 0;
}

u16 FIND_INIT_BY_BASE(u16 key, u16 node)
{
    while (node) {
        if (MINIT_W(node, MINIT_TARGET) == key)
            return node;
        node = MINIT_W(node, MINIT_NEXT);
    }
    return 0;
}

/* a new zeroed mem-initializer record linked in front of the list key */
u16 ALLOC_INIT_ENTRY(u16 key)
{
    u16 node = POOL_ALLOC_REUSE(INIT_RECORD_POOL_SEG_P, 6);
    RTL_MEMSET(MK_FP(INIT_RECORD_POOL_SEG, node), 0, 6);
    MINIT_W(node, MINIT_NEXT) = key;
    return node;
}

/* frees one BASE record */
void FREE_PARAM_ITEM(u16 param)
{
    POOL_FREE_ITEM(BASE_LIST_SEG_P, param);
}
