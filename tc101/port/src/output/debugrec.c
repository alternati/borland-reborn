/* debugrec.c: from tc101/tcc/src/output/DEBUGREC.C (overlay ovr119): Turbo Debugger
   information (-v) for C++ compiles; OBJSYMS.C does the same for C.  The records are OMF
   COMENT records (88h) built with the OMFWRITE.C helpers; in assembly mode they come out as
   "?debug C" lines.  Comment classes used (the word E300h etc. passed to OBJ_PUT_WORD is a 0
   attribute byte followed by the class): E2h struct/class members, E3h a type, E4h enum
   members, E5h scope start, E6h a list of symbols, E7h scope end, EBh external with type, ECh
   public with type, EDh a class description (bases), F8h the class of the function being
   compiled.  Types: EMIT_DEBUG_TYPE writes a type once, after the types it uses, giving it the
   next debug id (TYPE_DEBUG_ID_COUNTER, read and set through GET/SET_TYPE_DEBUG_ID).  Its mode
   argument is a scope's symbol list: a class declared in another scope is only marked (bit 15
   of TAG_DEBUG_CLASS_INDEX) and written when its own scope is reached; GLOBAL_SCOPE_TAGS (the
   global tag list) means file scope.  Type codes beyond C's: 2Dh member function, 2Eh class,
   30h based pointer, 33h member pointer, 34h/35h near/far reference.  Symbols: E6h lists hold
   name, type id and a storage byte (0 static + group, segment, offset; 2 auto + frame offset;
   4 register + register code; 5 constant + long value; 6 typedef; 7 tag; with 8 added for a
   parameter).  Whole-module walks (BCC_SYMBOL_SWEEP at the end of the object,
   EMIT_DEBUG_GLOBALS) visit every name of the name hash table (1024 buckets, chains in
   HASH_CHAIN_LINK_SEG, symbols of a name linked by word 0), and for C++ functions also each
   overload (word 19).  Symbol offsets: 2 name, 4 type, 6 flags (2 defined, 4 used, 10h member,
   20h not referenced), 7 storage class in bits 3-7 (1 public, 2 extern, 3 defined here, 4
   static, 5 auto, 6 parameter, 8 typedef, 9 enum constant, 11 tag, 14 member alias, 15
   skipped), 8 storage, 10 function flags, 12 inline access, 15 function kind, 21 virtual
   index.

   Carried from bc20/port/src/output/debugrec.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): TYPE_MEMCHECK (the source the same); BCC_TYPE_PARAM0 (1.01's source
   naming fields and constants that 2.0's wrote as offsets and numbers); the file's other
   functions are not translated yet.

   Stage 10c part 4 carries EMIT_DEBUG_ENUM_MEMBERS, EMIT_DEBUG_PARAM_LIST and
   EMIT_DEBUG_END_SCOPE, written from 1.01's source: the member list in the enum's type
   record (TAG_MEMBERS; 2.0 through the tag body), enumerators chained by
   SYM_NEXT_ENUMERATOR, type ids read from TYPE_DEBUG_ID.

   Stage 10c part 9 writes the rest from 1.01's source, bc20/port's C read beside it:
   BCC_SYMBOL_SWEEP, BCC_TYPE_EMIT_SPECIAL, EMIT_DEBUG_CLASS, EMIT_DEBUG_GLOBALS,
   EMIT_DEBUG_METHOD_TYPE, EMIT_DEBUG_SCOPE_SYMBOLS, EMIT_DEBUG_STRUCT_MEMBERS (carry.tsv:
   similar), and EMIT_DEBUG_TYPE, EMIT_DEBUG_MEMBER_PTR_TYPE, EMIT_DEBUG_BEGIN_SCOPE,
   EMIT_DEBUG_TREE_LOCALS (no carry.tsv row).  1.01 differences: the debug id is word 0 of
   the type record, read and set in place (2.0: GET/SET_TYPE_DEBUG_ID); no tag body pool (a
   struct's members, symbol, class index, bases and class flags are in its type record,
   FIELDS.H's TAG_ names, after EMIT_DEBUG_TYPE has gone to the record TYPE_TAG_BODY names
   and copied the id back); a struct with no body takes id 1 and keeps the counter's
   increment (2.0: void's id, the counter put back); the symbol's next overload at 12h and
   its inline bit 2 of the flag byte at 0Ah; the do-while walks do not test for typedefs;
   EMIT_DEBUG_MEMBER_PTR_TYPE writes the function type before the class; no 50h entry for
   static member functions and no far-vtable flag 2 in a class description. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

/* SYMKIND.H's values this file uses */
#define SC_GLOBAL 1
#define SC_EXTERN 2
#define SC_STATIC 3
#define SC_LOCAL_STATIC 4
#define SC_AUTO 5
#define SC_PARAM 6
#define SC_TYPEDEF 8
#define SC_CONSTANT 9
#define SC_TAG 11
#define SC_MEMBER_ALIAS 14
#define SC_ENUMERATOR 15
#define SYF_ASSIGNED 2
#define SYF_USED 4
#define SYF_MEMBER 0x10
#define SYF_COMPILER_MADE 0x20
#define FK_OPERATOR 1
#define FK_CONVERSION 2
#define FK_CTOR 3
#define FK_DTOR 4
#define TA_REFERENCE 0x20
#define FF_FAR 1
#define FF_ELLIPSIS 4
#define CC_INTERRUPT 4
#define MBF_KIND 3
#define MBK_FIELD 0
#define MBK_ENUMERATOR 1
#define MBK_STATIC 2
#define MBK_FUNCTION 3
#define MBF_BITFIELD 0x40
#define COMPILER_MODE SB(COMPILER_MODE_P)

#define SYMBOL_CLASS(n) (SYM_B((n), SYM_STORAGE_CLASS) >> 3)
#define NAME_HASH(i) NAME_HASH_TABLE_AT(i)
#define DEBUG_ID(t) TYPE_W((t), TYPE_DEBUG_ID)

/* in C++, a function symbol's next overload (the do-while walks of the sweeps), or 0 */
static int next_overload(u16 *item)
{
    return CPP_MODE && TYPE_W(SYM_W(*item, SYM_TYPE), TYPE_KIND) == TK_FUNCTION &&
           (*item = SYM_W(*item, SYM_NEXT_OVERLOAD)) != 0;
}

/* keeps a COMENT record under about 4000 bytes: when the body is longer, writes it and
   starts a new one with the same attribute/class word value */
void TYPE_MEMCHECK(u16 value)
{
    if (OBJ_RECORD_LENGTH() > 0x0FA0) {
        OBJ_WRITE_RECORD(0x88);
        OBJ_RESET_RECORD();
        OBJ_PUT_WORD(value);
    }
}

/* MEMB_VALUE of the member BCC_MEMBER_LOOKUP finds for class type value, or 0; probably
   the offset of the virtual table pointer */
u16 BCC_TYPE_PARAM0(u16 value)
{
    u16 member = BCC_MEMBER_LOOKUP(value);
    if (!member)
        return 0;
    return MEMBER_W(member, MEMB_VALUE);
}

/* the name text of name record name (its bank's segment and its offset) */
static farptr name_text(u16 name)
{
    return MK_FP(W(DSPTR(NAME_W(name, NAME_TEXT_BANK))), NAME_W(name, NAME_TEXT_OFFSET));
}

/* the E4h record of enum type's members, last one flagged 80h: a class's member enum
   (TA_MEMBER_ENUM) walks MEMBER records to the one flagged 20h, a plain enum its
   enumerator symbols.  1.01: the member list is in the type record itself (TAG_MEMBERS;
   2.0 went through the tag body), and enumerators chain through SYM_NEXT_ENUMERATOR */
void EMIT_DEBUG_ENUM_MEMBERS(u16 type)
{
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE400);
    u16 first = TYPE_W(type, TAG_MEMBERS);
    if (TYPE_B(type, TYPE_ATTRS) & 0x40)   /* TA_MEMBER_ENUM */
        for (u16 m = first; m; m = (MEMBER_B(m, MEMB_FLAGS) & 0x20) ? 0 : MEMBER_W(m, MEMB_NEXT)) {
            TYPE_MEMCHECK(0xE400);
            OBJ_PUT_BYTE((MEMBER_B(m, MEMB_FLAGS) & 0x20) ? 0x80 : 0);
            OBJ_PUT_NAME(MANGLE_MEMBER_NAME(m));
            OBJ_PUT_WORD(MEMBER_W(m, MEMB_VALUE));
        }
    else
        for (u16 m = first; m; m = SYM_W(m, SYM_NEXT_ENUMERATOR)) {
            TYPE_MEMCHECK(0xE400);
            OBJ_PUT_BYTE(SYM_W(m, SYM_NEXT_ENUMERATOR) == 0 ? 0x80 : 0);
            OBJ_PUT_NAME(STRING_COPY(BCC_DEBUG_NAME_P, name_text(SYM_W(m, SYM_NAME))));
            OBJ_PUT_WORD(SYM_W(m, SYM_STORAGE));
        }
    OBJ_WRITE_RECORD(0x88);
}

/* the parameters of a function's E6h list, last first (recursion): name, type id (15 for
   an unprototyped float), 2 for this or 10, and the symbol index; returns count plus the
   number written.  1.01: the type id read straight from TYPE_DEBUG_ID (2.0 called
   GET_TYPE_DEBUG_ID) */
i16 EMIT_DEBUG_PARAM_LIST(u16 node, i16 count)
{
    if (!node)
        return count;
    count = EMIT_DEBUG_PARAM_LIST(FORMAL_W(node, FORMAL_NEXT), count);
    OBJ_PUT_NAME(FORMAL_W(node, FORMAL_NAME) ? STRING_COPY(BCC_DEBUG_NAME_P, name_text(FORMAL_W(node, FORMAL_NAME)))
                                             : BCC_DEBUG_EMPTY_P);
    if (TYPE_W(FORMAL_W(node, FORMAL_TYPE), TYPE_KIND) == TK_FLOAT &&
        (TYPE_B(FORMAL_W(node, FORMAL_TYPE), TYPE_FUNC_FLAGS) & 8))
        OBJ_PUT_BYTE(15);
    else
        OBJ_PUT_INDEX(TYPE_W(FORMAL_W(node, FORMAL_TYPE), TYPE_DEBUG_ID));
    OBJ_PUT_BYTE(CPP_MODE && FORMAL_W(node, FORMAL_NAME) == W(THIS_NAME_P) ? 2 : 10);
    u16 handle = FIND_NAME_IN_LIST(FORMAL_W(node, FORMAL_NAME), SCOPE_W(W(BCC_TREE_LINK_P), SCOPE_NAMES));
    OBJ_PUT_WORD((u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(PREPARE_SYMBOL(handle))));
    return count + 1;
}

/* the E7h record that closes a debug scope, with the selected segment's size */
void EMIT_DEBUG_END_SCOPE(void)
{
    u16 value = SEGDEF_W(W(SELECTED_SEGDEF_ENTRY_P), SEGDEF_SIZE);
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE700);
    OBJ_PUT_WORD(value);
    OBJ_WRITE_RECORD(0x88);
}

/* the name of symbol item, copied through BCC_DEBUG_NAME */
static farptr symbol_name(u16 item)
{
    return STRING_COPY(BCC_DEBUG_NAME_P, name_text(SYM_W(item, SYM_NAME)));
}

/* the flag byte of a function's debug record: 18h, 98h for an interrupt function, when its
   prepared record has flag 20h */
static u8 function_flags(u16 type, u16 prepared_flags)
{
    if (!(prepared_flags & 0x20))
        return 0;
    return TYPE_B(type, TYPE_CALL_CONV) == CC_INTERRUPT ? 0x98 : 0x18;
}

/* the end-of-module debug information for a C++ compile (EMIT_EXTDEF_PUBDEF_RECORDS under
   -v): the class types, the types of statics, member aliases and enum constants, then E6h
   lists of the module's statics, the types of inline member functions (flag bit 1, not
   when VTABLE_MODE is 3), the typedefs and integral enum constants, and the tags.  opened
   tells whether an E6h record is pending.  1.01: the id in place, the body in the type
   record, no typedef test in the do-while walks */
void BCC_SYMBOL_SWEEP(void)
{
    i16 opened = 0;
    if (CPP_MODE)
        for (i16 bucket = 0; bucket < 0x400; ++bucket)
            for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
                for (u16 root = NAME_W(chain, NAME_SYMBOLS); root; root = SYM_W(root, SYM_NEXT)) {
                    u16 item = root;
                    do {
                        if (SYMBOL_CLASS(item) == SC_TAG && DEBUG_ID(SYM_W(item, SYM_TYPE)))
                            EMIT_DEBUG_TYPE(SYM_W(item, SYM_TYPE), GLOBAL_SCOPE_TAGS);
                    } while (next_overload(&item));
                }
    for (i16 bucket = 0; bucket < 0x400; ++bucket)
        for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 root = NAME_W(chain, NAME_SYMBOLS); root; root = SYM_W(root, SYM_NEXT)) {
                u16 item = root;
                do {
                    u16 kind = SYMBOL_CLASS(item);
                    if (kind == SC_STATIC || kind == SC_MEMBER_ALIAS || kind == SC_CONSTANT)
                        EMIT_DEBUG_TYPE(SYM_W(item, SYM_TYPE), GLOBAL_SCOPE_TAGS);
                } while (next_overload(&item));
            }
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE600);
    for (i16 bucket = 0; bucket < 0x400; ++bucket)
        for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 root = NAME_W(chain, NAME_SYMBOLS); root; root = SYM_W(root, SYM_NEXT)) {
                u16 item = root;
                do {
                    u16 kind = SYM_W(item, SYM_TYPE);
                    if (!SYM_W(item, SYM_NAME))
                        continue;
                    if (CPP_MODE && SYMBOL_CLASS(item) == SC_TAG && (EXPR_FLAGS_AT(TYPE_W(kind, TYPE_KIND)) & KF_STRUCT) &&
                        (TYPE_B(kind, TAG_CLASS_FLAGS) & 1)) {
                        for (u16 member = TAG_W(kind, TAG_MEMBERS); member; member = MEMBER_W(member, MEMB_NEXT)) {
                            if ((MEMBER_B(member, MEMB_FLAGS) & MBF_KIND) != MBK_FUNCTION)
                                continue;
                            for (u16 nested = MEMBER_W(member, MEMB_VALUE); nested; nested = SYM_W(nested, SYM_NEXT_OVERLOAD))
                                if (SYMBOL_CLASS(nested) == SC_STATIC && !(SYM_B(nested, SYM_FLAGS) & SYF_COMPILER_MADE) &&
                                    (SYM_B(nested, SYM_FUNC_FLAGS) & 2) && VTABLE_MODE != 3) {
                                    if (opened) {
                                        OBJ_WRITE_RECORD(0x88);
                                        opened = 0;
                                    }
                                    EMIT_DEBUG_METHOD_TYPE(nested, GLOBAL_SCOPE_TAGS);
                                    OBJ_RESET_RECORD();
                                    OBJ_PUT_WORD(0xE600);
                                    BCC_TYPE_EMIT_SPECIAL(nested);
                                    opened = 1;
                                }
                        }
                    } else if (SYMBOL_CLASS(item) == SC_MEMBER_ALIAS) {
                        if (!(MEMBER_B(SYM_W(item, SYM_ALIAS_MEMBER), MEMB_FLAGS) & MBF_BITFIELD)) {
                            BCC_TYPE_EMIT_SPECIAL(item);
                            opened = 1;
                        }
                    } else if (SYMBOL_CLASS(item) == SC_STATIC) {
                        if (TYPE_W(SYM_W(item, SYM_TYPE), TYPE_KIND) == TK_FUNCTION &&
                            (SYM_B(item, SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE)) {
                            if ((SYM_B(item, SYM_FUNC_FLAGS) & 2) && VTABLE_MODE != 3) {
                                if (opened) {
                                    OBJ_WRITE_RECORD(0x88);
                                    opened = 0;
                                }
                                EMIT_DEBUG_METHOD_TYPE(item, GLOBAL_SCOPE_TAGS);
                                OBJ_RESET_RECORD();
                                OBJ_PUT_WORD(0xE600);
                                BCC_TYPE_EMIT_SPECIAL(item);
                                opened = 1;
                            }
                        } else if (item != STRING_LITERAL_SYMBOL && (SYM_B(item, SYM_FLAGS) & SYF_ASSIGNED)) {
                            BCC_TYPE_EMIT_SPECIAL(item);
                            opened = 1;
                        }
                    }
                } while (next_overload(&item));
            }
    for (i16 bucket = 0; bucket < 0x400; ++bucket)
        for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 item = NAME_W(chain, NAME_SYMBOLS); item; item = SYM_W(item, SYM_NEXT)) {
                u16 kind = SYMBOL_CLASS(item);
                if (kind != SC_TYPEDEF && kind != SC_CONSTANT)
                    continue;
                if (!SYM_W(item, SYM_NAME) || !DEBUG_ID(SYM_W(item, SYM_TYPE)))
                    continue;
                if (kind == SC_CONSTANT && !(EXPR_FLAGS_AT(TYPE_W(SYM_W(item, SYM_TYPE), TYPE_KIND)) & KF_INTEGRAL))
                    continue;
                TYPE_MEMCHECK(0xE600);
                opened = 1;
                OBJ_PUT_NAME(symbol_name(item));
                OBJ_PUT_INDEX(DEBUG_ID(SYM_W(item, SYM_TYPE)));
                if (kind == SC_TYPEDEF)
                    OBJ_PUT_BYTE(6);
                else {
                    OBJ_PUT_BYTE(5);
                    OBJ_PUT_WORD((u16)SYM_L(item, SYM_STORAGE));
                    OBJ_PUT_WORD((u16)((u32)SYM_L(item, SYM_STORAGE) >> 16));
                }
            }
    for (i16 bucket = 0; bucket < 0x400; ++bucket)
        for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 item = NAME_W(chain, NAME_SYMBOLS); item; item = SYM_W(item, SYM_NEXT)) {
                u16 kind = SYM_W(item, SYM_TYPE);
                if (SYMBOL_CLASS(item) == SC_TAG && SYM_W(item, SYM_NAME) && kind && DEBUG_ID(kind)) {
                    TYPE_MEMCHECK(0xE600);
                    opened = 1;
                    OBJ_PUT_NAME(symbol_name(item));
                    OBJ_PUT_INDEX(DEBUG_ID(kind));
                    OBJ_PUT_BYTE(7);
                }
            }
    if (opened)
        OBJ_WRITE_RECORD(0x88);
}

/* writes the E3h record of C++ type node if it has no debug id yet (see the overview):
   index, name ("" or the tag name), size, type code and its operands.  A class with
   virtual functions or bases (tag flags 21h) gets a class index, its base classes first,
   the member list and the class code 2Eh with a description (EMIT_DEBUG_CLASS).  Pointers
   to members and based pointers take two ids; scalars have fixed ids and are not written.
   A class only marked in another scope (class index bit 15) is written now when this is
   its scope: the original jumps into the class case past the class index assignment, and
   so does the port.  1.01: a struct, union or enum is first replaced by the record its
   TYPE_TAG_BODY names, and the id is copied back to the type given; a struct with no body
   (the long at TAG_SIZE, which takes in TYPE_TAG_BODY too) takes id 1 */
void EMIT_DEBUG_TYPE(u16 node, u16 mode)
{
    u16 type = node, count = 0, emitted = 0, name = 0;
    if (node == 0)
        return;
    if (EXPR_FLAGS_AT(TYPE_W(node, TYPE_KIND)) & KF_STRUCT)
        node = TYPE_W(node, TYPE_TAG_BODY);
    else if (TYPE_W(node, TYPE_KIND) == TK_ENUM)
        node = TYPE_W(node, TYPE_TAG_BODY);
    if (DEBUG_ID(node)) {
        DEBUG_ID(type) = DEBUG_ID(node);
        if (CPP_MODE != 0 && (EXPR_FLAGS_AT(TYPE_W(node, TYPE_KIND)) & KF_STRUCT) != 0 &&
            (TAG_W(node, TAG_DEBUG_CLASS_INDEX) & 0x8000) != 0)
            goto parameters;
        return;
    }
    DEBUG_ID(node) = TYPE_DEBUG_ID_COUNTER++;
    DEBUG_ID(type) = DEBUG_ID(node);
    switch (TYPE_W(node, TYPE_KIND)) {
    case TK_ENUM:
        ++TYPE_DEBUG_ID_COUNTER;
        if (TAG_W(node, TAG_SYMBOL))
            name = SYM_W(TAG_W(node, TAG_SYMBOL), SYM_NAME);
        EMIT_DEBUG_ENUM_MEMBERS(node);
        break;
    case TK_STRUCT:
    case TK_UNION:
        if (CPP_MODE)
            TAG_W(node, TAG_DEBUG_CLASS_INDEX) = 0;
        if (TYPE_L(node, TAG_SIZE) == 0) {
            DEBUG_ID(node) = 1;
            return;
        } else if (CPP_MODE && (TYPE_B(node, TAG_CLASS_FLAGS) & 0x21)) {
            TAG_W(node, TAG_DEBUG_CLASS_INDEX) = DEBUG_CLASS_INDEX_NEXT++;
        parameters:
            if (mode != GLOBAL_SCOPE_TAGS) {
                u16 scope;
                for (scope = mode; scope && TAG_W(node, TAG_SYMBOL) != scope; scope = SYM_W(scope, SYM_NEXT))
                    ;
                if (scope == 0) {
                    TAG_W(node, TAG_DEBUG_CLASS_INDEX) |= 0x8000;
                    return;
                }
            }
            name = 0;
            TAG_W(node, TAG_DEBUG_CLASS_INDEX) &= 0x7FFF;
            count = 0;
            for (u16 param = TAG_W(node, TAG_BASES); param != 0; param = BASE_W(param, BASE_NEXT)) {
                ++count;
                EMIT_DEBUG_TYPE(BASE_W(param, BASE_TYPE), mode);
            }
        }
        if (TAG_W(node, TAG_SYMBOL))
            name = SYM_W(TAG_W(node, TAG_SYMBOL), SYM_NAME);
        emitted = EMIT_DEBUG_STRUCT_MEMBERS(node, mode);
        break;
    case TK_ARRAY:
        EMIT_DEBUG_TYPE(TYPE_W(node, TYPE_TARGET), mode);
        break;
    case TK_NEAR_PTR:
        if (CPP_MODE && TYPE_B(node, TYPE_PTR_MODE) == PTM_MEMBER) {
            ++TYPE_DEBUG_ID_COUNTER;
            EMIT_DEBUG_MEMBER_PTR_TYPE(TYPE_W(node, TYPE_TARGET), mode);
        } else {
            if (TYPE_W(node, TYPE_PTR_BASE))
                ++TYPE_DEBUG_ID_COUNTER;
            EMIT_DEBUG_TYPE(TYPE_W(node, TYPE_TARGET), mode);
        }
        break;
    case TK_SEG_PTR:
    case TK_FAR_PTR:
    case TK_HUGE_PTR:
    case TK_FUNCTION:
        EMIT_DEBUG_TYPE(TYPE_W(node, TYPE_TARGET), mode);
        break;
    default:
        --TYPE_DEBUG_ID_COUNTER;
        return;
    }
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE300);
    OBJ_PUT_INDEX(DEBUG_ID(node));
    OBJ_PUT_NAME(name ? STRING_COPY(BCC_DEBUG_NAME_P, name_text(name)) : BCC_DEBUG_EMPTY_P);
    OBJ_PUT_WORD((u16)TYPE_SIZE(node));
    switch (TYPE_W(node, TYPE_KIND)) {
    case TK_ENUM:
        OBJ_PUT_BYTE(0x22);
        OBJ_PUT_BYTE(0);
        OBJ_PUT_WORD(0x8000);
        OBJ_PUT_WORD(0x7FFF);
        break;
    case TK_STRUCT:
    case TK_UNION:
        if (CPP_MODE && (TYPE_B(node, TAG_CLASS_FLAGS) & 0x21))
            EMIT_DEBUG_CLASS(node, emitted, count);
        else
            OBJ_PUT_BYTE(TYPE_W(node, TYPE_KIND) == TK_STRUCT ? 0x1E : 0x1F);
        break;
    case TK_ARRAY:
        OBJ_PUT_BYTE(0x1A);
        OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(node, TYPE_TARGET)));
        break;
    case TK_NEAR_PTR: {
        u16 flags = 0x15;
        if (TYPE_W(node, TYPE_PTR_BASE))
            flags = 0x30;
        else if (CPP_MODE) {
            if (TYPE_B(node, TYPE_ATTRS) & TA_REFERENCE)
                flags = 0x34;
            else if (TYPE_B(node, TYPE_PTR_MODE) == PTM_MEMBER)
                flags = 0x33;
        }
        OBJ_PUT_BYTE((u8)flags);
        OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(node, TYPE_TARGET)));
        if (flags == 0x30)
            OBJ_PUT_NAME(STRING_COPY(BCC_DEBUG_NAME_P, MK_FP(STRING_POOL_SEG, TYPE_W(node, TYPE_PTR_BASE))));
        else if (flags == 0x33)
            OBJ_PUT_INDEX(TAG_W(TYPE_W(TYPE_W(node, TYPE_TARGET), TYPE_MEMBER_CLASS), TAG_DEBUG_CLASS_INDEX) & 0x7FFF);
        else
            OBJ_PUT_BYTE(TYPE_B(node, TYPE_PTR_MODE));
        break;
    }
    case TK_SEG_PTR:
        OBJ_PUT_BYTE(0x17);
        OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(node, TYPE_TARGET)));
        OBJ_PUT_BYTE(0);
        break;
    case TK_FAR_PTR:
        OBJ_PUT_BYTE(CPP_MODE && (TYPE_B(node, TYPE_ATTRS) & TA_REFERENCE) ? 0x35 : 0x16);
        OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(node, TYPE_TARGET)));
        OBJ_PUT_BYTE(0);
        break;
    case TK_HUGE_PTR:
        OBJ_PUT_BYTE(0x16);
        OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(node, TYPE_TARGET)));
        OBJ_PUT_BYTE(1);
        break;
    case TK_FUNCTION: {
        u16 flags = (TYPE_B(node, TYPE_CALL_CONV) - 1) & 3;
        if (TYPE_B(node, TYPE_FUNC_FLAGS) & FF_FAR)
            flags |= 4;
        OBJ_PUT_BYTE(0x23);
        OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(node, TYPE_TARGET)));
        OBJ_PUT_BYTE((u8)flags);
        OBJ_PUT_BYTE((TYPE_B(node, TYPE_FUNC_FLAGS) & FF_ELLIPSIS) ? 1 : 0);
        break;
    }
    }
    OBJ_WRITE_RECORD(0x88);
}

/* for a pointer to member function: writes the function type and the class, then node
   as a 2Dh member-function record (result type, calling convention and far bit, flags 9,
   class id, no virtual index); node takes two ids.  1.01: the function type first (2.0:
   the class) */
void EMIT_DEBUG_MEMBER_PTR_TYPE(u16 node, u16 mode)
{
    EMIT_DEBUG_TYPE(TYPE_W(node, TYPE_TARGET), mode);
    EMIT_DEBUG_TYPE(TYPE_W(node, TYPE_MEMBER_CLASS), mode);
    if (DEBUG_ID(node) != 0)
        return;
    DEBUG_ID(node) = TYPE_DEBUG_ID_COUNTER;
    TYPE_DEBUG_ID_COUNTER += 2;
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE300);
    OBJ_PUT_INDEX(DEBUG_ID(node));
    OBJ_PUT_NAME(BCC_DEBUG_EMPTY_P);
    OBJ_PUT_WORD((u16)TYPE_SIZE(node));
    OBJ_PUT_BYTE(0x2D);
    OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(node, TYPE_TARGET)));
    u16 flags = (TYPE_B(node, TYPE_CALL_CONV) - 1) & 3;
    if (TYPE_B(node, TYPE_FUNC_FLAGS) & FF_FAR)
        flags |= 4;
    OBJ_PUT_BYTE((u8)flags);
    OBJ_PUT_BYTE(9);
    OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(node, TYPE_MEMBER_CLASS)));
    OBJ_PUT_INDEX(0);
    OBJ_WRITE_RECORD(0x88);
}

/* writes the type of function symbol node as a 2Dh member-function record: result type,
   calling convention and far bit, then flags (1 member, 8 inline, 4 an operator), and for
   a member its class id, its virtual slot ((SYM_VIRTUAL_INDEX - 1) / 2) and, when not
   inline, its linker name.  The type takes two ids.  1.01: inline is bit 2 of the flag byte
   at 0Ah (2.0: inline kind 1 at 0Ch) */
void EMIT_DEBUG_METHOD_TYPE(u16 node, u16 mode)
{
    u16 type = SYM_W(node, SYM_TYPE);
    if (DEBUG_ID(type) != 0)
        return;
    EMIT_DEBUG_TYPE(TYPE_W(type, TYPE_TARGET), mode);
    DEBUG_ID(type) = TYPE_DEBUG_ID_COUNTER;
    TYPE_DEBUG_ID_COUNTER += 2;
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE300);
    OBJ_PUT_INDEX(DEBUG_ID(type));
    OBJ_PUT_NAME(BCC_DEBUG_EMPTY_P);
    OBJ_PUT_WORD((u16)TYPE_SIZE(type));
    OBJ_PUT_BYTE(0x2D);
    OBJ_PUT_INDEX(DEBUG_ID(TYPE_W(type, TYPE_TARGET)));
    u16 flags = (TYPE_B(type, TYPE_CALL_CONV) - 1) & 3;
    if (TYPE_B(type, TYPE_FUNC_FLAGS) & FF_FAR)
        flags |= 4;
    OBJ_PUT_BYTE((u8)flags);
    flags = 0;
    if (SYM_B(node, SYM_FLAGS) & SYF_MEMBER)
        flags |= 1;
    if ((SYM_B(node, SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE) &&
        (VTABLE_MODE != 3 || !(SYM_B(node, SYM_FUNC_FLAGS) & 2)))
        flags |= 8;
    if (SYM_W(node, SYM_FUNC_KIND) == FK_OPERATOR)
        flags |= 4;
    OBJ_PUT_BYTE((u8)flags);
    if (SYM_B(node, SYM_FLAGS) & SYF_MEMBER) {
        OBJ_PUT_INDEX(DEBUG_ID(SYM_W(SYM_W(node, SYM_OWNER_CLASS), SYM_TYPE)));
        u16 extra = 0;
        if (SYM_W(node, SYM_VIRTUAL_INDEX))
            extra = (SYM_W(node, SYM_VIRTUAL_INDEX) - 1) >> 1;
        OBJ_PUT_INDEX(extra);
        if (!(flags & 8))
            OBJ_PUT_SYMBOL_NAME(node, 0);
    }
    OBJ_WRITE_RECORD(0x88);
}

/* ends the E3h record of a class with code 2Eh and its class index, then starts an EDh
   class description: class index, BCC_TYPE_PARAM0, flags (1 unless tag flag 20h), the
   number of base classes and one word per base (its class index, bit 15 for a virtual
   base).  The caller writes the record; unused is not read.  1.01: no far-vtable flag 2;
   the class index, flags and bases read from the type records themselves */
void EMIT_DEBUG_CLASS(u16 type, u16 unused, u16 count)
{
    (void)unused;
    OBJ_PUT_BYTE(0x2E);
    OBJ_PUT_INDEX(TAG_W(type, TAG_DEBUG_CLASS_INDEX) & 0x7FFF);
    OBJ_WRITE_RECORD(0x88);
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xED00);
    OBJ_PUT_BYTE(0);
    OBJ_PUT_INDEX(TAG_W(type, TAG_DEBUG_CLASS_INDEX) & 0x7FFF);
    OBJ_PUT_WORD(BCC_TYPE_PARAM0(type));
    OBJ_PUT_BYTE((TYPE_B(type, TAG_CLASS_FLAGS) & 0x20) ? 0 : 1);
    OBJ_PUT_INDEX(count);
    for (u16 param = TAG_W(type, TAG_BASES); param; param = BASE_W(param, BASE_NEXT)) {
        u16 flags = TAG_W(BASE_W(param, BASE_TYPE), TAG_DEBUG_CLASS_INDEX) & 0x7FFF;
        if (BASE_B(param, BASE_VIRTUAL) != 0)
            flags |= 0x8000;
        OBJ_PUT_WORD(flags);
    }
}

/* writes the types the members of class node use, then its E2h member list, and returns
   DEBUG_MEMBER_COUNTER's value before the list.  Data members: a byte 0 (or the bit width
   for a bit field), name and type id; for a struct, gaps are written as 40h entries (new
   offset) and bit gaps as padding entries.  Member functions: 48h ordinary, 49h
   destructor, 4Ah constructor, 4Bh conversion, 4 added if virtual; then the name (mangled
   unless simple) and type id.  Static data: 60h, mangled name, type id.  The list ends
   with C0h and the class size.  Members with flag 80h are skipped.  1.01: no 50h entry
   for static member functions.  For a union's bit field TCC.EXE reads `gap` unset (stack
   garbage); the port starts it at 0 (FROM-BC20.md) */
u16 EMIT_DEBUG_STRUCT_MEMBERS(u16 node, u16 mode)
{
    for (u16 member = TAG_W(node, TAG_MEMBERS); member; member = MEMBER_W(member, MEMB_NEXT)) {
        if (MEMBER_B(member, MEMB_FLAGS) & 0x80)
            continue;
        switch (MEMBER_B(member, MEMB_FLAGS) & MBF_KIND) {
        case MBK_FUNCTION:
            for (u16 temp = MEMBER_W(member, MEMB_VALUE); temp != 0; temp = SYM_W(temp, SYM_NEXT_OVERLOAD))
                if (!(SYM_B(temp, SYM_FLAGS) & SYF_COMPILER_MADE))
                    EMIT_DEBUG_METHOD_TYPE(temp, mode);
            break;
        case MBK_STATIC:
            EMIT_DEBUG_TYPE(SYM_W(MEMBER_W(member, MEMB_VALUE), SYM_TYPE), mode);
            break;
        case MBK_FIELD:
        case MBK_ENUMERATOR:
            EMIT_DEBUG_TYPE(MEMBER_W(member, MEMB_TYPE), mode);
            break;
        }
    }
    u16 saved = DEBUG_MEMBER_COUNTER;
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE200);
    MEMBER_B(0, MEMB_FLAGS) &= 0x7F;   /* record 0's, as TCC.EXE does */
    i16 bits = 0, gap = 0;
    u16 cursor = 0, distance = 0;
    for (u16 member = TAG_W(node, TAG_MEMBERS); member; member = MEMBER_W(member, MEMB_NEXT)) {
        if (MEMBER_B(member, MEMB_FLAGS) & 0x80)
            continue;
        ++DEBUG_MEMBER_COUNTER;
        switch (MEMBER_B(member, MEMB_FLAGS) & MBF_KIND) {
        case MBK_FIELD:
            if (TYPE_W(node, TYPE_KIND) == TK_STRUCT) {
                distance = MEMBER_W(member, MEMB_VALUE) - cursor;
                gap = 0;
                if ((MEMBER_B(member, MEMB_FLAGS) & MBF_BITFIELD) && (MEMBER_B(member, MEMB_BITFIELD) & 7) > bits) {
                    gap = (MEMBER_B(member, MEMB_BITFIELD) & 7) - bits;
                    if (bits + gap >= 8) {
                        bits += gap;
                        gap = 0;
                        do {
                            ++distance;
                            bits -= 8;
                        } while (bits >= 8);
                    }
                }
                if (distance) {
                    if (distance > 1 || bits == 0) {
                        u16 temp = MEMBER_W(member, MEMB_VALUE) - (bits > 0 ? 1 : 0);
                        OBJ_PUT_BYTE(0x40);
                        OBJ_PUT_BYTE((u8)temp);
                        OBJ_PUT_BYTE((u8)(temp >> 8));
                        OBJ_PUT_BYTE(0);
                        OBJ_PUT_BYTE(0);
                        distance = 1;
                    }
                    if (bits > 0) {
                        OBJ_PUT_BYTE((u8)((distance << 3) - bits));
                        OBJ_PUT_BYTE(0);
                        OBJ_PUT_BYTE(0);
                        bits = 0;
                    }
                    cursor = MEMBER_W(member, MEMB_VALUE);
                }
            }
            TYPE_MEMCHECK(0xE200);
            if (MEMBER_B(member, MEMB_FLAGS) & MBF_BITFIELD) {
                if (gap > 0) {
                    OBJ_PUT_BYTE((u8)gap);
                    OBJ_PUT_BYTE(0);
                    OBJ_PUT_BYTE(0);
                    bits += gap;
                }
                i16 width = MEMBER_B(member, MEMB_BITFIELD) >> 3;
                bits += width;
                OBJ_PUT_BYTE((u8)width);
                while (bits >= 8) {
                    ++cursor;
                    bits -= 8;
                }
            } else {
                OBJ_PUT_BYTE(0);
                cursor += (u16)TYPE_SIZE(MEMBER_W(member, MEMB_TYPE));
                bits = 0;
            }
            OBJ_PUT_NAME(STRING_COPY(BCC_DEBUG_NAME_P, name_text(MEMBER_W(member, MEMB_NAME))));
            OBJ_PUT_INDEX(DEBUG_ID(MEMBER_W(member, MEMB_TYPE)));
            break;
        case MBK_FUNCTION:
            for (u16 fn = MEMBER_W(member, MEMB_VALUE); fn; fn = SYM_W(fn, SYM_NEXT_OVERLOAD)) {
                u16 temp = 0;
                u8 simple = !(SYM_B(fn, SYM_FUNC_FLAGS) & 6);
                u16 queried = DEBUG_ID(SYM_W(fn, SYM_TYPE));
                if (SYM_B(fn, SYM_FLAGS) & SYF_COMPILER_MADE)
                    continue;
                switch (SYM_W(fn, SYM_FUNC_KIND)) {
                case FK_CONVERSION:
                    temp |= 0x4B;
                    break;
                case FK_CTOR:
                    temp |= 0x4A;
                    break;
                case FK_DTOR:
                    temp |= 0x49;
                    break;
                default:
                    temp |= 0x48;
                    break;
                }
                if (SYM_W(fn, SYM_VIRTUAL_INDEX))
                    temp |= 4;
                OBJ_PUT_BYTE((u8)temp);
                if (simple)
                    OBJ_PUT_SYMBOL_NAME(fn, 0);
                else
                    OBJ_PUT_NAME(MANGLE_SYMBOL_NAME(fn));
                OBJ_PUT_INDEX(queried);
                TYPE_MEMCHECK(0xE200);
            }
            break;
        case MBK_STATIC:
            OBJ_PUT_BYTE(0x60);
            OBJ_PUT_NAME(MANGLE_SYMBOL_NAME(MEMBER_W(member, MEMB_VALUE)));
            OBJ_PUT_INDEX(DEBUG_ID(SYM_W(MEMBER_W(member, MEMB_VALUE), SYM_TYPE)));
            break;
        }
    }
    u16 size = (u16)TYPE_SIZE(node);
    OBJ_PUT_BYTE(0xC0);
    OBJ_PUT_BYTE((u8)size);
    OBJ_PUT_BYTE((u8)(size >> 8));
    OBJ_PUT_BYTE(0);
    OBJ_PUT_BYTE(0);
    OBJ_WRITE_RECORD(0x88);
    return saved;
}

/* the group index of segment record segment's group, or 0 */
static u16 group_index(u16 segment)
{
    return SEGDEF_W(segment, SEGDEF_GROUP) ? SEGDEF_W(SEGDEF_W(segment, SEGDEF_GROUP), SEGGRP_INDEX) : 0;
}

/* appends one static symbol to the pending E6h list: name (without '_'), type id, flag
   byte (18h, 98h for an interrupt function, when its prepared flags have 20h), group,
   segment, offset.  Functions are skipped in assembly mode */
void BCC_TYPE_EMIT_SPECIAL(u16 node)
{
    u16 handle = PREPARE_SYMBOL(node);
    TYPE_MEMCHECK(0xE600);
    u8 flags = 0;
    if (TYPE_W(SYM_W(node, SYM_TYPE), TYPE_KIND) == TK_FUNCTION) {
        if (COMPILER_MODE)
            return;
        flags |= function_flags(SYM_W(node, SYM_TYPE), CSYM_W(handle, CSYM_PREP_FLAGS));
    }
    OBJ_PUT_SYMBOL_NAME(node, 1);
    OBJ_PUT_INDEX(DEBUG_ID(SYM_W(node, SYM_TYPE)));
    OBJ_PUT_BYTE(flags);
    u16 segment = FIND_SEGMENT((u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(handle)));
    OBJ_PUT_INDEX(group_index(segment));
    OBJ_PUT_INDEX(SEGDEF_W(segment, SEGDEF_INDEX));
    OBJ_PUT_WORD((u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(handle)));
}

/* COMENT E5h: a scope begins at offset value of the code segment */
void EMIT_DEBUG_BEGIN_SCOPE(u16 value)
{
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE500);
    OBJ_PUT_INDEX(W(CODE_SEGMENT_ID_P));
    OBJ_PUT_WORD(value);
    OBJ_WRITE_RECORD(0x88);
}

/* the storage byte and frame word or register of an auto, alias or parameter: base 2 for
   a frame offset, 4 for a register (its code) */
static void put_frame_storage(u16 symbol, u8 base)
{
    u16 prepared = PREPARE_SYMBOL(symbol);
    if (GET_PREPARED_FLAGS(prepared) & 8) {
        OBJ_PUT_BYTE(base | 4);
        OBJ_PUT_BYTE((u8)BCC_TOKEN_FLAG((i8)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(prepared))));
    } else {
        OBJ_PUT_BYTE(base | 2);
        OBJ_PUT_WORD((u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(prepared)));
    }
}

/* writes the symbols of C++ scope frame as an E6h list and closes the scope with E7h (not
   in assembly mode); frame FFFEh only closes.  Skipped: externals, statics, enumerators,
   unused autos, bit-field aliases, non-integral constants, compiler-made symbols.  "this"
   in a function scope gets a plain pointer to its class (MAKE_POINTER_TYPE).  Parameters
   get storage 10 or 12, "this" 2 or 4 */
void EMIT_DEBUG_SCOPE_SYMBOLS(u16 frame)
{
    u16 current;
    i16 kind;
    if (frame == 0xFFFE) {
        if (!COMPILER_MODE)
            EMIT_DEBUG_END_SCOPE();
        return;
    }
    for (current = SCOPE_W(frame, SCOPE_TAGS); current; current = SYM_W(current, SYM_NEXT))
        EMIT_DEBUG_TYPE(SYM_W(current, SYM_TYPE), SCOPE_W(frame, SCOPE_TAGS));
    for (current = SCOPE_W(frame, SCOPE_NAMES); current; current = SYM_W(current, SYM_NEXT)) {
        u16 type = SYM_W(current, SYM_TYPE);
        kind = SYMBOL_CLASS(current);
        if (kind == SC_EXTERN || kind == SC_STATIC || kind == SC_ENUMERATOR)
            continue;
        if (kind == SC_AUTO && !(SYM_B(current, SYM_FLAGS) & 7))
            continue;
        if (type == 0)
            continue;
        if (CPP_MODE && SCOPE_B(frame, SCOPE_IS_FUNCTION) && SYM_W(current, SYM_NAME) == THIS_NAME)
            type = SYM_W(current, SYM_TYPE) =
                MAKE_POINTER_TYPE(TYPE_W(type, TYPE_TARGET), TYPE_W(type, TYPE_KIND), 0);
        EMIT_DEBUG_TYPE(type, SCOPE_W(frame, SCOPE_TAGS));
    }
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE600);
    i16 count = 1;
    for (current = SCOPE_W(frame, SCOPE_NAMES); current; current = SYM_W(current, SYM_NEXT)) {
        if (SYM_W(current, SYM_TYPE) == 0 || (SYM_B(current, SYM_FLAGS) & SYF_COMPILER_MADE))
            continue;
        kind = SYMBOL_CLASS(current);
        if (kind == SC_EXTERN || kind == SC_STATIC || kind == SC_ENUMERATOR)
            continue;
        if (kind == SC_AUTO && !(SYM_B(current, SYM_FLAGS) & 7))
            continue;
        if (kind == SC_MEMBER_ALIAS && (MEMBER_B(SYM_W(current, SYM_ALIAS_MEMBER), MEMB_FLAGS) & MBF_BITFIELD))
            continue;
        if (kind == SC_CONSTANT && !(EXPR_FLAGS_AT(TYPE_W(SYM_W(current, SYM_TYPE), TYPE_KIND)) & KF_INTEGRAL))
            continue;
        if (OBJ_RECORD_LENGTH() > 4000)
            count = 1;
        TYPE_MEMCHECK(0xE600);
        ++count;
        OBJ_PUT_NAME(SYM_W(current, SYM_NAME) ? symbol_name(current) : BCC_DEBUG_EMPTY_P);
        OBJ_PUT_INDEX(DEBUG_ID(SYM_W(current, SYM_TYPE)));
        switch (SYMBOL_CLASS(current)) {
        case SC_LOCAL_STATIC: {
            OBJ_PUT_BYTE(0);
            u16 prepared = PREPARE_SYMBOL(current);
            u16 segment = FIND_SEGMENT((u16)CALL_FAR(GET_SYMBOL_SEGMENT_HOOK, A16(prepared)));
            OBJ_PUT_INDEX(group_index(segment));
            OBJ_PUT_INDEX(SEGDEF_W(segment, SEGDEF_INDEX));
            OBJ_PUT_WORD((u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(prepared)));
            break;
        }
        case SC_CONSTANT:
            OBJ_PUT_BYTE(5);
            OBJ_PUT_WORD((u16)SYM_L(current, SYM_CONST_VALUE));
            OBJ_PUT_WORD((u16)((u32)SYM_L(current, SYM_CONST_VALUE) >> 16));
            break;
        case SC_AUTO:
        case SC_MEMBER_ALIAS:
            put_frame_storage(current, 0);
            break;
        case SC_PARAM:
            put_frame_storage(current, !CPP_MODE || SYM_W(current, SYM_NAME) != THIS_NAME ? 8 : 0);
            break;
        case SC_TYPEDEF:
            OBJ_PUT_BYTE(6);
            break;
        case SC_TAG:
            OBJ_PUT_BYTE(7);
            break;
        }
    }
    if (count > 1)
        OBJ_WRITE_RECORD(0x88);
    if (!COMPILER_MODE)
        EMIT_DEBUG_END_SCOPE();
}

/* debug information for the parameters of the function being compiled: an F8h record
   with the function's name when it is a class member (CURRENT_CLASS_TYPE), the parameter
   types, then their E6h list */
void EMIT_DEBUG_TREE_LOCALS(void)
{
    if (CURRENT_CLASS_TYPE != 0) {
        OBJ_RESET_RECORD();
        OBJ_PUT_WORD(0xF800);
        OBJ_PUT_SYMBOL_NAME(W(BCC_TREE_SPECIAL_P), 0);
        OBJ_WRITE_RECORD(0x88);
    }
    for (u16 sym = TYPE_W(CURRENT_FUNCTION_TYPE, TYPE_PARAMS); sym != 0; sym = FORMAL_W(sym, FORMAL_NEXT))
        EMIT_DEBUG_TYPE(FORMAL_W(sym, FORMAL_TYPE), 0);
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE600);
    u16 sym = TYPE_W(CURRENT_FUNCTION_TYPE, TYPE_PARAMS);
    if (sym != 0 && EMIT_DEBUG_PARAM_LIST(sym, 1) > 1)
        OBJ_WRITE_RECORD(0x88);
}

/* module-level debug records for assembly output (TASM writes the EXTDEF and PUBDEF
   records): class types, EBh for used externals, ECh for publics and for statics whose
   prepared flags have 100h, member-function types and E6h entries of statics, ECh records
   for defined member functions, then typedefs and tags.  1.01: BCC_SYMBOL_SWEEP's
   differences */
void EMIT_DEBUG_GLOBALS(void)
{
    if (CPP_MODE)
        for (i16 bucket = 0; bucket < 0x400; ++bucket)
            for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
                for (u16 root = NAME_W(chain, NAME_SYMBOLS); root; root = SYM_W(root, SYM_NEXT)) {
                    u16 item = root;
                    do {
                        if (SYMBOL_CLASS(item) == SC_TAG && DEBUG_ID(SYM_W(item, SYM_TYPE)))
                            EMIT_DEBUG_TYPE(SYM_W(item, SYM_TYPE), GLOBAL_SCOPE_TAGS);
                    } while (next_overload(&item));
                }
    for (i16 bucket = 0; bucket < 0x400; ++bucket)
        for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 root = NAME_W(chain, NAME_SYMBOLS); root; root = SYM_W(root, SYM_NEXT)) {
                u16 item = root;
                do {
                    switch (SYMBOL_CLASS(item)) {
                    case SC_EXTERN:
                        if (SYM_B(item, SYM_FLAGS) & SYF_USED) {
                            EMIT_DEBUG_TYPE(SYM_W(item, SYM_TYPE), GLOBAL_SCOPE_TAGS);
                            OBJ_RESET_RECORD();
                            OBJ_PUT_WORD(0xEB00);
                            OBJ_PUT_SYMBOL_NAME(item, 0);
                            OBJ_PUT_INDEX(DEBUG_ID(SYM_W(item, SYM_TYPE)));
                            OBJ_WRITE_RECORD(0x88);
                        }
                        break;
                    case SC_STATIC:
                        /* without prepared flag 100h only the type; with it, as a public */
                        if (SYM_W(item, SYM_STORAGE) == 0 || (GET_PREPARED_FLAGS(PREPARE_SYMBOL(item)) & 0x100) == 0) {
                            EMIT_DEBUG_TYPE(SYM_W(item, SYM_TYPE), GLOBAL_SCOPE_TAGS);
                            break;
                        }
                        /* fall through */
                    case SC_GLOBAL:
                        EMIT_DEBUG_TYPE(SYM_W(item, SYM_TYPE), GLOBAL_SCOPE_TAGS);
                        OBJ_RESET_RECORD();
                        OBJ_PUT_WORD(0xEC00);
                        OBJ_PUT_SYMBOL_NAME(item, 0);
                        OBJ_PUT_INDEX(DEBUG_ID(SYM_W(item, SYM_TYPE)));
                        OBJ_PUT_BYTE(TYPE_W(SYM_W(item, SYM_TYPE), TYPE_KIND) == TK_FUNCTION
                                         ? function_flags(SYM_W(item, SYM_TYPE), GET_PREPARED_FLAGS(PREPARE_SYMBOL(item)))
                                         : 0);
                        OBJ_WRITE_RECORD(0x88);
                        break;
                    }
                } while (next_overload(&item));
            }
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE600);
    i16 opened = 0;
    for (i16 bucket = 0; bucket < 0x400; ++bucket)
        for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 root = NAME_W(chain, NAME_SYMBOLS); root; root = SYM_W(root, SYM_NEXT)) {
                u16 item = root;
                do {
                    if (SYMBOL_CLASS(item) == SC_STATIC) {
                        if (TYPE_W(SYM_W(item, SYM_TYPE), TYPE_KIND) == TK_FUNCTION &&
                            (SYM_B(item, SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE)) {
                            if (SYM_B(item, SYM_FUNC_FLAGS) & 2) {
                                if (opened) {
                                    OBJ_WRITE_RECORD(0x88);
                                    opened = 0;
                                }
                                EMIT_DEBUG_METHOD_TYPE(item, GLOBAL_SCOPE_TAGS);
                                OBJ_RESET_RECORD();
                                OBJ_PUT_WORD(0xE600);
                            }
                        } else if (item != STRING_LITERAL_SYMBOL && (SYM_B(item, SYM_FLAGS) & SYF_ASSIGNED)) {
                            BCC_TYPE_EMIT_SPECIAL(item);
                            opened = 1;
                        }
                    } else if (CPP_MODE && (EXPR_FLAGS_AT(TYPE_W(SYM_W(item, SYM_TYPE), TYPE_KIND)) & KF_STRUCT) &&
                               (TYPE_B(SYM_W(item, SYM_TYPE), TAG_CLASS_FLAGS) & 1)) {
                        for (u16 member = TAG_W(SYM_W(item, SYM_TYPE), TAG_MEMBERS); member; member = MEMBER_W(member, MEMB_NEXT)) {
                            if ((MEMBER_B(member, MEMB_FLAGS) & MBF_KIND) != MBK_FUNCTION)
                                continue;
                            for (u16 nested = MEMBER_W(member, MEMB_VALUE); nested; nested = SYM_W(nested, SYM_NEXT_OVERLOAD)) {
                                if (SYM_B(nested, SYM_FLAGS) & SYF_COMPILER_MADE)
                                    continue;
                                if ((SYM_B(nested, SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE) && (SYM_B(nested, SYM_FUNC_FLAGS) & 2)) {
                                    if (opened) {
                                        OBJ_WRITE_RECORD(0x88);
                                        opened = 0;
                                    }
                                    EMIT_DEBUG_METHOD_TYPE(nested, GLOBAL_SCOPE_TAGS);
                                    OBJ_RESET_RECORD();
                                    OBJ_PUT_WORD(0xE600);
                                } else if (!(SYM_B(nested, SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE) &&
                                           (SYM_B(nested, SYM_FLAGS) & SYF_ASSIGNED)) {
                                    u16 type = SYM_W(nested, SYM_TYPE);
                                    if (opened) {
                                        OBJ_WRITE_RECORD(0x88);
                                        opened = 0;
                                    }
                                    EMIT_DEBUG_TYPE(type, GLOBAL_SCOPE_TAGS);
                                    OBJ_RESET_RECORD();
                                    OBJ_PUT_WORD(0xEC00);
                                    OBJ_PUT_SYMBOL_NAME(nested, 0);
                                    OBJ_PUT_INDEX(DEBUG_ID(type));
                                    OBJ_PUT_BYTE(function_flags(type, GET_PREPARED_FLAGS(PREPARE_SYMBOL(nested))));
                                    OBJ_WRITE_RECORD(0x88);
                                }
                            }
                        }
                    }
                } while (next_overload(&item));
            }
    for (i16 bucket = 0; bucket < 0x400; ++bucket)
        for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 item = NAME_W(chain, NAME_SYMBOLS); item; item = SYM_W(item, SYM_NEXT))
                if (SYMBOL_CLASS(item) == SC_TYPEDEF && SYM_W(item, SYM_NAME) && DEBUG_ID(SYM_W(item, SYM_TYPE))) {
                    TYPE_MEMCHECK(0xE600);
                    opened = 1;
                    OBJ_PUT_NAME(symbol_name(item));
                    OBJ_PUT_INDEX(DEBUG_ID(SYM_W(item, SYM_TYPE)));
                    OBJ_PUT_BYTE(6);
                }
    for (i16 bucket = 0; bucket < 0x400; ++bucket)
        for (u16 chain = NAME_HASH(bucket); chain; chain = HLINK_W(chain, HLINK_NEXT))
            for (u16 item = NAME_W(chain, NAME_SYMBOLS); item; item = SYM_W(item, SYM_NEXT))
                if (SYMBOL_CLASS(item) == SC_TAG && SYM_W(item, SYM_TYPE) && DEBUG_ID(SYM_W(item, SYM_TYPE)) &&
                    SYM_W(item, SYM_NAME)) {
                    TYPE_MEMCHECK(0xE600);
                    opened = 1;
                    OBJ_PUT_NAME(symbol_name(item));
                    OBJ_PUT_INDEX(DEBUG_ID(SYM_W(item, SYM_TYPE)));
                    OBJ_PUT_BYTE(7);
                }
    if (opened)
        OBJ_WRITE_RECORD(0x88);
}
