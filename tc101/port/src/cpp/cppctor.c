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
   constants); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ADD_HIDDEN_PARAMETER, FREE_INIT_LIST (the source the same); BUILD_DESTRUCTOR_BODY,
   BUILD_VBASE_DTORS, BUILD_VBASE_INITS (the same but for names and constants).

   1.01: BUILD_VBASE_INITS reports MSG_NOT_ACCESSIBLE, 181 in 1.01 (bc20/port wrote 2.0's
   B6h). */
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


/* comma list of destructor calls for every virtual base of type that has a destructor,
   the object being the one this-parameter symbol points to */
u16 BUILD_VBASE_DTORS(u16 type, u16 symbol)
{
    u16 result = 0;
    u16 list = COLLECT_VBASES(type);
    for (u16 param = list; param; param = BASE_W(param, BASE_NEXT)) {
        if (TYPE_B(BASE_W(param, BASE_TYPE), TYPE_ATTRS) & 8) {
            u16 tree = BUILD_BASE_ADDRESS(MAKE_SYMBOL_NODE(symbol), (i16)BASE_W(param, BASE_OFFSET), BASE_W(param, BASE_TYPE));
            result = JOIN_COMMA_EXPR(BUILD_DESTRUCTOR_CALL(tree, BASE_W(param, BASE_TYPE), 0, 0), result);
        }
    }
    FREE_PARAM_LIST(list);
    return result;
}

/* flags & bit, a test of the hidden flags parameter tree */
static u16 flag_test(u16 tree, i32 bit)
{
    u16 node = MAKE_SYMBOL_NODE(tree);
    return MAKE_BINARY_NODE(0x1B, node, MAKE_INT_CONSTANT(INT_TYPE, bit));
}

/* the code a destructor runs after its user body: destroy members and non-virtual bases,
   then, if (flags & 2), the virtual bases, then, if (flags & 1), free the object with
   operator delete (the class's own one, preferring the overload that also takes a size_t,
   or the global one).  tree is the symbol of the hidden flags parameter, symbol the this
   parameter.  When flag is set the whole thing is guarded by this != 0 */
u16 BUILD_DESTRUCTOR_BODY(u16 type, u16 symbol, u8 flag, u16 tree)
{
    u16 list = BUILD_SUBOBJECT_DTORS(MAKE_SYMBOL_NODE(symbol), type);
    u16 node = BUILD_VBASE_DTORS(type, symbol), init;
    if (node) {
        u16 test = flag_test(tree, 2);
        node = MAKE_CONDITIONAL_NODE(0x6B, test, node, MAKE_INT_CONSTANT(INT_TYPE, 0));
        list = JOIN_COMMA_EXPR(list, node);
    }
    u16 member = FIND_MEMBER_QUIET(OPERATOR_DELETE_NAME, type);
    if (member == 0) {
        u16 callee = MAKE_SYMBOL_NODE(DELETE_OPERATOR_SYMBOL);           /* pascal: left to right */
        init = MAKE_CALL_NODE(callee, BUILD_THIS_NODE(symbol), 0, 0, 0, 0);
    } else {
        u16 owner = MEMBER_W(member, MEMB_VALUE);
        if (SYM_W(owner, SYM_NEXT_OVERLOAD) && FORMAL_W(TYPE_W(SYM_W(owner, SYM_TYPE), TYPE_PARAMS), FORMAL_NEXT) == 0)
            owner = SYM_W(owner, SYM_NEXT_OVERLOAD);
        node = MAKE_SYMBOL_NODE(owner);
        E(node, EXPR_SCOPE_CLASS) = type;
        u16 object = BUILD_THIS_NODE(symbol);
        u16 size = FORMAL_W(TYPE_W(SYM_W(owner, SYM_TYPE), TYPE_PARAMS), FORMAL_NEXT) ? MAKE_INT_CONSTANT(SIZE_T_TYPE, TYPE_SIZE(type)) : 0;
        init = MAKE_CALL_NODE(node, object, size, 0, 0, 0);
    }
    u16 test = flag_test(tree, 1);
    u16 call = MAKE_CONDITIONAL_NODE(0x6B, test, init, MAKE_INT_CONSTANT(INT_TYPE, 0));
    list = JOIN_COMMA_EXPR(list, call);
    test = flag ? BUILD_THIS_NODE(symbol) : MAKE_INT_CONSTANT(INT_TYPE, 1);
    return MAKE_CONDITIONAL_NODE(0x6B, test, list, MAKE_INT_CONSTANT(INT_TYPE, 0));
}

/* the default construction of base or virtual base param of CURRENT_CLASS_TYPE, or an error
   (0 then); adjust stores the result of a base constructor that assigns to this back into
   this */
static u16 default_base_init(u16 param, u8 adjust, u8 *made)
{
    u16 symbol = FIND_DEFAULT_CTOR(BASE_W(param, BASE_TYPE), 0);
    *made = 0;
    if (symbol) {
        if (!SYMBOL_ACCESSIBLE(symbol, CURRENT_CLASS_TYPE)) {
            REPORT_DIAGNOSTIC(MSG_NOT_ACCESSIBLE, (i32)FORMAT_SYMBOL(symbol), 0);
            return 0;
        }
        u16 expr = MAKE_SYMBOL_NODE(CTOR_THIS_SYMBOL);
        expr = BUILD_BASE_CONSTRUCTOR_CALL(expr, BASE_W(param, BASE_TYPE), 0);
        if (adjust && (SYM_W(symbol, SYM_FUNC_FLAGS) & 0x10)) {
            expr = MAKE_CAST_NODE(MAKE_POINTER_TYPE(CURRENT_CLASS_TYPE, 0, 0), expr);
            expr = MAKE_BINARY_NODE(0x0B, BUILD_THIS_NODE(CTOR_THIS_SYMBOL), expr);
        }
        *made = 1;
        return expr;
    }
    if (TYPE_B(BASE_W(param, BASE_TYPE), TYPE_ATTRS) & 4)
        REPORT_DIAGNOSTIC(MSG_CANNOT_FIND_INITIALIZE, FORMAT_SPECIAL_MEMBER(5, 0, BASE_W(param, BASE_TYPE)), 0);
    return 0;
}

/* the virtual base part of a constructor: constructs each virtual base (from keys or by
   default constructor) and sets the virtual base pointers to it, the whole part guarded by
   the hidden flag parameter context: context ? 0 : (...).  Frees keys */
u16 BUILD_VBASE_INITS(u16 context, u16 keys)
{
    u16 result = 0;
    u16 list = COLLECT_VBASES(CURRENT_CLASS_TYPE);
    for (u16 param = list; param; param = BASE_W(param, BASE_NEXT)) {
        u16 found = FIND_INIT_BY_BASE(BASE_W(param, BASE_TYPE), keys);
        u8 made;
        if (found)
            result = JOIN_COMMA_EXPR(result, MINIT_W(found, MINIT_EXPR));
        else {
            u16 expr = default_base_init(param, 0, &made);
            if (made)
                result = JOIN_COMMA_EXPR(result, expr);
        }
        result = JOIN_COMMA_EXPR(BUILD_VBASE_POINTER_INITS(CURRENT_CLASS_TYPE, CTOR_THIS_SYMBOL, list, 0, param), result);
    }
    if (result) {
        u16 test = MAKE_SYMBOL_NODE(context);                           /* pascal: left to right */
        result = MAKE_CONDITIONAL_NODE(0x20, test, MAKE_INT_CONSTANT(INT_TYPE, 0), result);
    }
    FREE_PARAM_LIST(list);
    FREE_INIT_LIST(keys);
    return result;
}


/* frees a whole mem-initializer list */
void FREE_INIT_LIST(u16 list)
{
    while (list) {
        u16 node = list;
        list = MINIT_W(list, MINIT_NEXT);
        POOL_FREE_ITEM(INIT_RECORD_POOL_SEG_P, node);
    }
}

/* puts a compiler-added int parameter named TOKEN_NAMES[kind] in front of the parameter
   list of function type type: 73h for the virtual-base flag of constructors, 69h for the
   flags of destructors */
void ADD_HIDDEN_PARAMETER(u16 type, u16 kind)
{
    u16 symbol = ALLOC_FORMAL_RECORD();
    FORMAL_W(symbol, FORMAL_TYPE) = INT_TYPE;
    FORMAL_W(symbol, FORMAL_NAME) = TOKEN_NAMES_AT(kind);
    FORMAL_B(symbol, FORMAL_IS_REGISTER) = 0;
    FORMAL_W(symbol, FORMAL_DEFAULT_ARG) = 0;
    FORMAL_W(symbol, FORMAL_NEXT) = TYPE_W(type, TYPE_PARAMS);
    FORMAL_B(symbol, FORMAL_IMPLICIT) = 1;
    TYPE_W(type, TYPE_PARAMS) = symbol;
}
