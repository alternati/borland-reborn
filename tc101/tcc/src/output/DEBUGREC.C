/* target: ovr119_C127UNIT */
/* opts: -mm -O -Z -p -Y -y -a */
/* Role: debug information records. Entry points: BCC_SYMBOL_SWEEP, EMIT_DEBUG_TYPE,
   EMIT_DEBUG_MEMBER_PTR_TYPE, EMIT_DEBUG_METHOD_TYPE, EMIT_DEBUG_BEGIN_SCOPE,
   EMIT_DEBUG_SCOPE_SYMBOLS, EMIT_DEBUG_TREE_LOCALS, EMIT_DEBUG_GLOBALS. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: Turbo Debugger information (-v) for C++ compiles; OBJSYMS.C does the same for
   C. The records are OMF COMENT records (88h) built with the OMFWRITE.C helpers; in
   assembly mode they come out as "?debug C" lines. Comment classes used (the word
   E300h etc. passed to OBJ_PUT_WORD is a 0 attribute byte followed by the class):
   E2h struct/class members, E3h a type, E4h enum members, E5h scope start, E6h a list
   of symbols, E7h scope end, EBh external with type, ECh public with type, EDh a class
   description (bases), F8h the class of the function being compiled.
   Types: EMIT_DEBUG_TYPE writes a type once, after the types it uses, giving it the next
   debug id (TYPE_DEBUG_ID_COUNTER; 1.01 keeps the id in word 0 of the type record and
   reads and sets it in place, where 2.0 calls GET/SET_TYPE_DEBUG_ID). Its
   mode argument is a scope's symbol list: a class declared in another scope is only
   marked (bit 15 of the debug class index) and written when its own scope is reached;
   GLOBAL_SCOPE_TAGS (the global tag list) means file scope. Type codes beyond C's: 2Dh member
   function, 2Eh class, 30h based pointer, 33h member pointer, 34h/35h near/far
   reference.
   Symbols: E6h lists hold name, type id and a storage byte (0 static + group, segment,
   offset; 2 auto + frame offset; 4 register + register code; 5 constant + long value;
   6 typedef; 7 tag; with 8 added for a parameter).
   Whole-module walks (BCC_SYMBOL_SWEEP at the end of the object, EMIT_DEBUG_GLOBALS)
   visit every name of the name hash table (1024 buckets, chains in HASH_CHAIN_LINK_SEG,
   symbols of a name linked by word 0), and for C++ functions also each overload (word
   12h, SYM_NEXT_OVERLOAD). Symbols are read with raw offsets (1.01's: the fields after
   the flag byte are one lower than 2.0's): 2 SYM_NAME, 4 SYM_TYPE,
   6 SYM_FLAGS (2 defined, 4 used, 0x10 member, 0x20 not referenced), 7 storage class in
   bits 3-7 (1 public, 2 extern, 3 defined here, 4 static, 5 auto, 6 parameter, 8 typedef,
   9 enum constant, 11 tag, 14 member alias, 15 skipped), 8 SYM_STORAGE, 10
   SYM_FUNC_FLAGS (a byte; bit 2 inline), 0Eh SYM_FUNC_KIND, 14h SYM_VIRTUAL_INDEX. Some
   names: THIS_NAME is the name record of "this", CURRENT_FUNCTION_TYPE the type of the
   current function, EMIT_DEBUG_METHOD_TYPE writes a member-function type, EMIT_DEBUG_ENUM_MEMBERS an enum
   member list, EMIT_DEBUG_CLASS a class description, EMIT_DEBUG_PARAM_LIST the parameter list. */
#include <dos.h>
#include "RTL.H"
#include "DATA.H"
#include "POOL.H"
#include "OUTPUT.H"
#include "OVL.H"
#include "SYMKIND.H"
#include "POOL.H"
#include "FIELDS.H"

extern int far OBJ_RECORD_LENGTH(void);
extern void far OBJ_WRITE_RECORD(unsigned char value);
extern void far OBJ_RESET_RECORD(void);
extern void far OBJ_PUT_WORD(unsigned int value);

/* ---- TMEMCHK (listing B200) ---- */
/* Keeps a COMENT record under about 4000 bytes: when the body is longer, writes it and
   starts a new one with the same attribute/class word value. */
static void far pascal TYPE_MEMCHECK(unsigned int value)
{
    if (OBJ_RECORD_LENGTH() > 0x0FA0) {
        OBJ_WRITE_RECORD(0x88);
        OBJ_RESET_RECORD();
        OBJ_PUT_WORD(value);
    }
}

void far pascal EMIT_DEBUG_TYPE(register unsigned int node,register unsigned int mode);
extern unsigned int NAME_HASH_TABLE[]; extern unsigned int NAME_POOL_SEG; extern unsigned int HASH_CHAIN_LINK_SEG;
void far pascal EMIT_DEBUG_METHOD_TYPE(unsigned int node,unsigned int mode);
static void near pascal BCC_TYPE_EMIT_SPECIAL(unsigned int);
extern void far pascal OBJ_PUT_BYTE(unsigned char);
extern void far pascal OBJ_PUT_INDEX(unsigned int);
extern void far pascal OBJ_PUT_NAME(char far *);

/* ---- TSWEEP (listing B226) ---- */
/* 1.01: no GET/SET_TYPE_DEBUG_ID: the debug id is word 0 of the type record, read and
   written in place (cmp word [es:bx],0 with ES = TYPE_POOL). No tag body pool either: a
   struct's body is in its type record, so LINK reads the record itself at 1.01's
   offsets (FIELDS.H's TAG_ names: 8 members, 20h the class flag byte). The symbol
   record's offsets after the flag byte are one lower (12h next overload, 0Ah its flag
   byte, where bit 2 is 2.0's inline kind 1). The do-while walks do not test for
   typedefs (2.0: SYMBOL_CLASS(item)!=8). */
#define SYMBOL_CLASS(n) (SYM_B(n,SYM_STORAGE_CLASS)>>3)   /* SC_ value */
/* End-of-module debug information for a C++ compile (called from
   EMIT_EXTDEF_PUBDEF_RECORDS under -v): the class types, the types of defined symbols,
   member aliases and enum constants, then E6h lists of the module's statics, the types of
   inline member functions (SYM_FUNC_FLAGS bit 2, not when VTABLE_MODE is 3), the
   typedefs and integral enum constants, and the tags. "opened" tells whether an E6h
   record is pending. The loops are four passes of the same name-table walk. */
void far pascal BCC_SYMBOL_SWEEP(void)
{
    int opened,bucket;
    unsigned int chain,kind,member,nested;
    register unsigned int item;
    register unsigned int root;
    opened=0;
    if (CPP_MODE) {
        for(bucket=0;bucket<0x400;++bucket) {
            for(chain=NAME_HASH_TABLE[bucket];chain;chain=HLINK_W(chain,HLINK_NEXT)) {
                for(root=NAME_W(chain,NAME_SYMBOLS);root;root=SYM_W(root,SYM_NEXT)) {
                    item=root;
                    do {
                        if(SYMBOL_CLASS(item)==SC_TAG && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID))
                            EMIT_DEBUG_TYPE(SYM_W(item,SYM_TYPE),GLOBAL_SCOPE_TAGS);
                    } while(CPP_MODE && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND)==TK_FUNCTION &&
                            (item=SYM_W(item,SYM_NEXT_OVERLOAD))!=0);
                }
            }
        }
    }
    for(bucket=0;bucket<0x400;++bucket) {
        for(chain=NAME_HASH_TABLE[bucket];chain;chain=HLINK_W(chain,HLINK_NEXT)) {
            for(root=NAME_W(chain,NAME_SYMBOLS);root;root=SYM_W(root,SYM_NEXT)) {
                item=root;
                do {
                    kind=SYMBOL_CLASS(item);
                    if(kind==SC_STATIC || kind==SC_MEMBER_ALIAS || kind==SC_CONSTANT)
                        EMIT_DEBUG_TYPE(SYM_W(item,SYM_TYPE),GLOBAL_SCOPE_TAGS);
                } while(CPP_MODE && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND)==TK_FUNCTION &&
                        (item=SYM_W(item,SYM_NEXT_OVERLOAD))!=0);
            }
        }
    }
    OBJ_RESET_RECORD();OBJ_PUT_WORD(0xE600);
    for(bucket=0;bucket<0x400;++bucket) {
        for(chain=NAME_HASH_TABLE[bucket];chain;chain=HLINK_W(chain,HLINK_NEXT)) {
            for(root=NAME_W(chain,NAME_SYMBOLS);root;root=SYM_W(root,SYM_NEXT)) {
                item=root;
                do {
                    kind=SYM_W(item,SYM_TYPE);
                    if(!SYM_W(item,SYM_NAME)) continue;
                    if(CPP_MODE && SYMBOL_CLASS(item)==SC_TAG && (EXPR_FLAGS[TYPE_W(kind,TYPE_KIND)]&KF_STRUCT) && (TYPE_B(kind,TAG_CLASS_FLAGS)&1)) {
                        for(member=TAG_W(kind,TAG_MEMBERS);member;member=MEMBER_W(member,MEMB_NEXT)) {
                            if((MEMBER_B(member,MEMB_FLAGS)&MBF_KIND)!=MBK_FUNCTION) continue;
                            for(nested=MEMBER_W(member,MEMB_VALUE);nested;nested=SYM_W(nested,SYM_NEXT_OVERLOAD)) {
                                if(SYMBOL_CLASS(nested)==SC_STATIC && !(SYM_B(nested,SYM_FLAGS)&SYF_COMPILER_MADE) &&
                                   (SYM_B(nested,SYM_FUNC_FLAGS)&2) && VTABLE_MODE!=3) {
                                    if(opened) {OBJ_WRITE_RECORD(0x88);opened=0;}
                                    EMIT_DEBUG_METHOD_TYPE(nested,GLOBAL_SCOPE_TAGS);
                                    OBJ_RESET_RECORD();OBJ_PUT_WORD(0xE600);
                                    BCC_TYPE_EMIT_SPECIAL(nested);
                                    opened=1;
                                }
                            }
                        }
                    } else {
                        if(SYMBOL_CLASS(item)==SC_MEMBER_ALIAS) {
                            if(!(MEMBER_B(SYM_W(item,SYM_ALIAS_MEMBER),MEMB_FLAGS)&MBF_BITFIELD)) {
                                BCC_TYPE_EMIT_SPECIAL(item);
                                opened=1;
                            }
                        } else if(SYMBOL_CLASS(item)==SC_STATIC) {
                            if(TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND)==TK_FUNCTION && (SYM_B(item,SYM_FUNC_FLAGS)&SYMF_INLINE_ACTIVE)) {
                                if((SYM_B(item,SYM_FUNC_FLAGS)&2) && VTABLE_MODE!=3) {
                                    if(opened) {OBJ_WRITE_RECORD(0x88);opened=0;}
                                    EMIT_DEBUG_METHOD_TYPE(item,GLOBAL_SCOPE_TAGS);
                                    OBJ_RESET_RECORD();OBJ_PUT_WORD(0xE600);
                                    BCC_TYPE_EMIT_SPECIAL(item);
                                    opened=1;
                                }
                            } else if(item!=STRING_LITERAL_SYMBOL && (SYM_B(item,SYM_FLAGS)&SYF_ASSIGNED)) {
                                BCC_TYPE_EMIT_SPECIAL(item);
                                opened=1;
                            }
                        }
                    }
                } while(CPP_MODE && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND)==TK_FUNCTION &&
                        (item=SYM_W(item,SYM_NEXT_OVERLOAD))!=0);
            }
        }
    }
    /* 1.01: the id is not read ahead into member; it is tested and written in place */
    for(bucket=0;bucket<0x400;++bucket) {
        for(chain=NAME_HASH_TABLE[bucket];chain;chain=HLINK_W(chain,HLINK_NEXT)) {
            for(item=NAME_W(chain,NAME_SYMBOLS);item;item=SYM_W(item,SYM_NEXT)) {
                kind=SYMBOL_CLASS(item);
                if(kind!=SC_TYPEDEF && kind!=SC_CONSTANT) continue;
                if(!SYM_W(item,SYM_NAME) || !TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID)) continue;
                if(kind==SC_CONSTANT && !(EXPR_FLAGS[TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND)]&KF_INTEGRAL)) continue;
                TYPE_MEMCHECK(0xE600);
                opened=1;
                OBJ_PUT_NAME(STRING_COPY(BCC_DEBUG_NAME,
                    (char far *)MK_FP(*(unsigned int near *)NAME_W(SYM_W(item,SYM_NAME),NAME_TEXT_BANK),
                                     NAME_W(SYM_W(item,SYM_NAME),NAME_TEXT_OFFSET))));
                OBJ_PUT_INDEX(TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID));
                if(kind==SC_TYPEDEF) OBJ_PUT_BYTE(6);
                else {
                    OBJ_PUT_BYTE(5);
                    OBJ_PUT_WORD(SYM_L(item,SYM_STORAGE)&0xFFFFL);
                    OBJ_PUT_WORD((SYM_L(item,SYM_STORAGE)>>16)&0xFFFFL);
                }
            }
        }
    }
    for(bucket=0;bucket<0x400;++bucket) {
        for(chain=NAME_HASH_TABLE[bucket];chain;chain=HLINK_W(chain,HLINK_NEXT)) {
            for(item=NAME_W(chain,NAME_SYMBOLS);item;item=SYM_W(item,SYM_NEXT)) {
                kind=SYM_W(item,SYM_TYPE);
                if(SYMBOL_CLASS(item)==SC_TAG && SYM_W(item,SYM_NAME) && kind && TYPE_W(kind,TYPE_DEBUG_ID)) {
                    TYPE_MEMCHECK(0xE600);
                    opened=1;
                    OBJ_PUT_NAME(STRING_COPY(BCC_DEBUG_NAME,
                        (char far *)MK_FP(*(unsigned int near *)NAME_W(SYM_W(item,SYM_NAME),NAME_TEXT_BANK),
                                         NAME_W(SYM_W(item,SYM_NAME),NAME_TEXT_OFFSET))));
                    OBJ_PUT_INDEX(TYPE_W(kind,TYPE_DEBUG_ID));
                    OBJ_PUT_BYTE(7);
                }
            }
        }
    }
    if(opened) OBJ_WRITE_RECORD(0x88);
}
static unsigned int near pascal EMIT_DEBUG_STRUCT_MEMBERS(unsigned int node,unsigned int mode);
extern long far pascal TYPE_SIZE(unsigned int);
void far pascal EMIT_DEBUG_MEMBER_PTR_TYPE(unsigned int node,unsigned int mode);
static void near pascal EMIT_DEBUG_ENUM_MEMBERS(unsigned int type);
static void near pascal EMIT_DEBUG_CLASS(unsigned int type,unsigned int unused,unsigned int count);

/* ---- EMIT_DEBUG_TYPE (listing B885) ---- */
/* 1.01: the body of a struct, union or enum is in its type record (FIELDS.H's TAG_
   offsets): 8 members, 0Ah size, 0Ch the record holding the body (TYPE_TAG_BODY), 0Eh
   tag symbol, 10h debug class index, 14h bases, 20h class flag byte. */

/* Writes the E3h record of C++ type node if it has no debug id yet (see the overview):
   index, name ("" or the tag name), size, type code and its operands. A class with
   virtual functions or bases (tag flags 21h) gets a class index, its base classes first,
   the member list (EMIT_DEBUG_STRUCT_MEMBERS) and the class code 2Eh with a description
   (EMIT_DEBUG_CLASS). A struct without body takes id 1. Pointers to members and
   based pointers take two ids. Scalars have fixed ids and are not written.
   1.01: a struct, union or enum type is first replaced by the record its word 0Ch
   (TYPE_TAG_BODY) names, and the id is copied back to the type given (type). The
   "no body" test reads 0Ah as a long, so it takes in that word too. */
void far pascal EMIT_DEBUG_TYPE(register unsigned int node,unsigned int mode)
{
    unsigned int flags;
    unsigned int count;
    unsigned int emitted;
    unsigned int param;
    unsigned int type;
    register unsigned int name;

    type = node;
    if (node == 0)
        return;
    if (EXPR_FLAGS[TYPE_W(node,TYPE_KIND)] & KF_STRUCT)
        node = TYPE_W(node,TYPE_TAG_BODY);
    else if (TYPE_W(node,TYPE_KIND) == TK_ENUM)
        node = TYPE_W(node,TYPE_TAG_BODY);
    if (TYPE_W(node,TYPE_DEBUG_ID)) {
        TYPE_W(type,TYPE_DEBUG_ID) = TYPE_W(node,TYPE_DEBUG_ID);
        if (CPP_MODE != 0 && (EXPR_FLAGS[TYPE_W(node,TYPE_KIND)] & KF_STRUCT) != 0 && (TAG_W(node,TAG_DEBUG_CLASS_INDEX) & 0x8000) != 0)
            /* Already emitted: only the parameter list is emitted again (count
               and name are set on that path); the original jumps into the
               case 19/20 block past LINK(0x10)=DEBUG_CLASS_INDEX_NEXT++. */
            goto parameters;
        return;
    }
    name = 0;
    TYPE_W(node,TYPE_DEBUG_ID) = TYPE_DEBUG_ID_COUNTER++;
    TYPE_W(type,TYPE_DEBUG_ID) = TYPE_W(node,TYPE_DEBUG_ID);
    switch (TYPE_W(node,TYPE_KIND)) {
    case TK_ENUM:
        ++TYPE_DEBUG_ID_COUNTER;
        if (TAG_W(node,TAG_SYMBOL))
            name = SYM_W(TAG_W(node,TAG_SYMBOL),SYM_NAME);
        EMIT_DEBUG_ENUM_MEMBERS(node);
        break;
    case TK_STRUCT:
    case TK_UNION:
        /* 1.01: the class index is cleared first, and a struct without body takes
           id 1 and keeps the counter's increment (2.0: void's id, counter back) */
        if (CPP_MODE)
            TAG_W(node,TAG_DEBUG_CLASS_INDEX) = 0;
        if (TYPE_L(node,TAG_SIZE) == 0) {
            TYPE_W(node,TYPE_DEBUG_ID) = 1;
            return;
        } else if (CPP_MODE && (TYPE_B(node,TAG_CLASS_FLAGS) & 0x21)) {
            TAG_W(node,TAG_DEBUG_CLASS_INDEX) = DEBUG_CLASS_INDEX_NEXT++;
parameters:
            if (mode != GLOBAL_SCOPE_TAGS) {
                unsigned int scope;

                for (scope = mode; scope && TAG_W(node,TAG_SYMBOL) != scope; scope = SYM_W(scope,SYM_NEXT))
                    ;
                if (scope == 0) {
                    TAG_W(node,TAG_DEBUG_CLASS_INDEX) |= 0x8000;
                    return;
                }
            }
            name = 0;
            TAG_W(node,TAG_DEBUG_CLASS_INDEX) &= 0x7FFF;
            count = 0;
            for (param = TAG_W(node,TAG_BASES); param != 0; param = BASE_W(param,BASE_NEXT)) {
                ++count;
                EMIT_DEBUG_TYPE(BASE_W(param,BASE_TYPE),mode);
            }
        }
        if (TAG_W(node,TAG_SYMBOL))
            name = SYM_W(TAG_W(node,TAG_SYMBOL),SYM_NAME);
        emitted = EMIT_DEBUG_STRUCT_MEMBERS(node,mode);
        break;
    case TK_ARRAY:
        EMIT_DEBUG_TYPE(TYPE_W(node,TYPE_TARGET),mode);
        break;
    case TK_NEAR_PTR:
        if (CPP_MODE && TYPE_B(node,TYPE_PTR_MODE) == PTM_MEMBER) {
            ++TYPE_DEBUG_ID_COUNTER;
            EMIT_DEBUG_MEMBER_PTR_TYPE(TYPE_W(node,TYPE_TARGET),mode);
        } else {
            if (TYPE_W(node,TYPE_PTR_BASE))
                ++TYPE_DEBUG_ID_COUNTER;
            EMIT_DEBUG_TYPE(TYPE_W(node,TYPE_TARGET),mode);
        }
        break;
    case TK_SEG_PTR:
    case TK_FAR_PTR:
    case TK_HUGE_PTR:
        EMIT_DEBUG_TYPE(TYPE_W(node,TYPE_TARGET),mode);
        break;
    case TK_FUNCTION:
        EMIT_DEBUG_TYPE(TYPE_W(node,TYPE_TARGET),mode);
        break;
    default:
        --TYPE_DEBUG_ID_COUNTER;
        return;
    }
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE300);
    OBJ_PUT_INDEX(TYPE_W(node,TYPE_DEBUG_ID));
    OBJ_PUT_NAME(name ? STRING_COPY((char far *)BCC_DEBUG_NAME,
                       (char far *)MK_FP(*(unsigned int near *)NAME_W(name,NAME_TEXT_BANK),NAME_W(name,NAME_TEXT_OFFSET)))
                 : (char far *)BCC_DEBUG_EMPTY);
    OBJ_PUT_WORD((unsigned int)TYPE_SIZE(node));
    switch (TYPE_W(node,TYPE_KIND)) {
    case TK_ENUM:
        OBJ_PUT_BYTE(0x22);
        OBJ_PUT_BYTE(0);
        OBJ_PUT_WORD(0x8000);
        OBJ_PUT_WORD(0x7FFF);
        break;
    case TK_STRUCT:
    case TK_UNION:
        if (CPP_MODE && (TYPE_B(node,TAG_CLASS_FLAGS) & 0x21))
            EMIT_DEBUG_CLASS(node,emitted,count);
        else
            OBJ_PUT_BYTE(TYPE_W(node,TYPE_KIND) == TK_STRUCT ? 0x1E : 0x1F);
        break;
    case TK_ARRAY:
        OBJ_PUT_BYTE(0x1A);
        OBJ_PUT_INDEX(TYPE_W(TYPE_W(node,TYPE_TARGET),TYPE_DEBUG_ID));
        break;
    case TK_NEAR_PTR:
        flags = 0x15;
        if (TYPE_W(node,TYPE_PTR_BASE))
            flags = 0x30;
        else if (CPP_MODE) {
            if (TYPE_B(node,TYPE_ATTRS) & TA_REFERENCE)
                flags = 0x34;
            else if (TYPE_B(node,TYPE_PTR_MODE) == PTM_MEMBER)
                flags = 0x33;
        }
        OBJ_PUT_BYTE((unsigned char)flags);
        OBJ_PUT_INDEX(TYPE_W(TYPE_W(node,TYPE_TARGET),TYPE_DEBUG_ID));
        if (flags == 0x30)
            OBJ_PUT_NAME(STRING_COPY(BCC_DEBUG_NAME,
                /* Documented exception: a dummy read of the same word first, so
                   ES (TYPE_POOL) is loaded before [STRING_POOL_SEG] is pushed, as in
                   the original (mov es; push [7372]). 1.01: no POOL_HASH bank; the
                   base name is in STRING_POOL_SEG (DS:7372). */
                ((void)*(char near * far *)MK_FP(TYPE_POOL,node+TYPE_PTR_BASE),
                 MK_FP(STRING_POOL_SEG,*(char near * far *)MK_FP(TYPE_POOL,node+TYPE_PTR_BASE)))));
        else if (flags == 0x33)
            OBJ_PUT_INDEX(TAG_W(TYPE_W(TYPE_W(node,TYPE_TARGET),TYPE_MEMBER_CLASS),TAG_DEBUG_CLASS_INDEX) & 0x7FFF);
        else
            OBJ_PUT_BYTE(TYPE_B(node,TYPE_PTR_MODE));
        break;
    case TK_SEG_PTR:
        OBJ_PUT_BYTE(0x17); OBJ_PUT_INDEX(TYPE_W(TYPE_W(node,TYPE_TARGET),TYPE_DEBUG_ID)); OBJ_PUT_BYTE(0);
        break;
    case TK_FAR_PTR:
        flags = 0x16;
        if (CPP_MODE && (TYPE_B(node,TYPE_ATTRS) & TA_REFERENCE))
            flags = 0x35;
        OBJ_PUT_BYTE((unsigned char)flags); OBJ_PUT_INDEX(TYPE_W(TYPE_W(node,TYPE_TARGET),TYPE_DEBUG_ID)); OBJ_PUT_BYTE(0);
        break;
    case TK_HUGE_PTR:
        OBJ_PUT_BYTE(0x16); OBJ_PUT_INDEX(TYPE_W(TYPE_W(node,TYPE_TARGET),TYPE_DEBUG_ID)); OBJ_PUT_BYTE(1);
        break;
    case TK_FUNCTION:
        flags = (TYPE_B(node,TYPE_CALL_CONV) - 1) & 3;
        if (TYPE_B(node,TYPE_FUNC_FLAGS) & FF_FAR)
            flags |= 4;
        OBJ_PUT_BYTE(0x23);
        OBJ_PUT_INDEX(TYPE_W(TYPE_W(node,TYPE_TARGET),TYPE_DEBUG_ID));
        OBJ_PUT_BYTE((unsigned char)flags);
        OBJ_PUT_BYTE((TYPE_B(node,TYPE_FUNC_FLAGS) & FF_ELLIPSIS) ? 1 : 0);
        break;
    }
    OBJ_WRITE_RECORD(0x88);
}

/* ---- TEMIT2 (listing BD5C) ---- */

/* For a pointer to member function: writes the class and the function type node as a
   2Dh member-function record (result type, calling convention, far bit, flags 9, class
   id, no virtual index); node takes two ids.
   1.01: the function type is written before the class, and mode is not a register. */
void far pascal EMIT_DEBUG_MEMBER_PTR_TYPE(register unsigned int node, unsigned int mode)
{
    unsigned int flags;

    EMIT_DEBUG_TYPE(TYPE_W(node, TYPE_TARGET), mode);
    EMIT_DEBUG_TYPE(TYPE_W(node, TYPE_MEMBER_CLASS), mode);
    if (TYPE_W(node, TYPE_DEBUG_ID) != 0)
        return;
    TYPE_W(node, TYPE_DEBUG_ID) = TYPE_DEBUG_ID_COUNTER;
    TYPE_DEBUG_ID_COUNTER += 2;
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE300);
    OBJ_PUT_INDEX(TYPE_W(node, TYPE_DEBUG_ID));
    OBJ_PUT_NAME(BCC_DEBUG_EMPTY);
    OBJ_PUT_WORD(TYPE_SIZE(node));
    OBJ_PUT_BYTE(0x2D);
    OBJ_PUT_INDEX(TYPE_W(TYPE_W(node, TYPE_TARGET), TYPE_DEBUG_ID));
    flags = (TYPE_B(node, TYPE_CALL_CONV) - 1) & 3;
    if ((TYPE_B(node, TYPE_FUNC_FLAGS) & FF_FAR) != 0)
        flags |= 4;
    OBJ_PUT_BYTE((unsigned char)flags);
    OBJ_PUT_BYTE(9);
    OBJ_PUT_INDEX(TYPE_W(TYPE_W(node, TYPE_MEMBER_CLASS), TYPE_DEBUG_ID));
    OBJ_PUT_INDEX(0);
    OBJ_WRITE_RECORD(0x88);
}

/* ---- TEMIT3 (listing BE43) ---- */
/* Writes the type of function symbol node as a 2Dh member-function record: result type,
   calling convention and far bit, then flags (1 member, 8 inline, 4 when SYM_FUNC_KIND
   is 1), and for a member its class id, its virtual slot ((SYM_VIRTUAL_INDEX - 1) / 2)
   and, when not inline, its linker name. The type takes two ids.
   1.01: inline is bit 2 of the flag byte at 0Ah (2.0: inline kind 1 at 0Ch); node is
   not a register (DI, type SI). */
void far pascal EMIT_DEBUG_METHOD_TYPE(unsigned int node,unsigned int mode)
{
    register unsigned int type = SYM_W(node,SYM_TYPE);
    unsigned int flags, extra;
    if (TYPE_W(type,TYPE_DEBUG_ID) != 0)
        return;
    EMIT_DEBUG_TYPE(TYPE_W(type,TYPE_TARGET),mode);
    TYPE_W(type,TYPE_DEBUG_ID) = TYPE_DEBUG_ID_COUNTER;
    TYPE_DEBUG_ID_COUNTER += 2;
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE300);
    OBJ_PUT_INDEX(TYPE_W(type,TYPE_DEBUG_ID));
    OBJ_PUT_NAME(BCC_DEBUG_EMPTY);
    OBJ_PUT_WORD(TYPE_SIZE(type));
    OBJ_PUT_BYTE(0x2D);
    OBJ_PUT_INDEX(TYPE_W(TYPE_W(type,TYPE_TARGET),TYPE_DEBUG_ID));
    flags = (TYPE_B(type,TYPE_CALL_CONV)-1) & 3;
    if (TYPE_B(type,TYPE_FUNC_FLAGS) & FF_FAR) flags |= 4;
    OBJ_PUT_BYTE((unsigned char)flags);
    flags = 0;
    if (SYM_B(node,SYM_FLAGS) & SYF_MEMBER) flags |= 1;
    if ((SYM_B(node,SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE) &&
        (VTABLE_MODE != 3 || !(SYM_B(node,SYM_FUNC_FLAGS) & 2))) flags |= 8;
    if (SYM_W(node,SYM_FUNC_KIND) == FK_OPERATOR) flags |= 4;
    OBJ_PUT_BYTE((unsigned char)flags);
    if (SYM_B(node,SYM_FLAGS) & SYF_MEMBER) {
        OBJ_PUT_INDEX(TYPE_W(SYM_W(SYM_W(node,SYM_OWNER_CLASS),SYM_TYPE),TYPE_DEBUG_ID));
        extra = 0;
        if (SYM_W(node,SYM_VIRTUAL_INDEX)) extra = (SYM_W(node,SYM_VIRTUAL_INDEX)-1) >> 1;
        OBJ_PUT_INDEX(extra);
        if (!(flags & 8)) OBJ_PUT_SYMBOL_NAME(node,0);
    }
    OBJ_WRITE_RECORD(0x88);
}

/* ---- TPREP (listing BFA5) ---- */
/* Writes the E4h member list of enum type: name and value per enumerator, 80h on the
   last. With TYPE_ATTRS 0x40 the members are member records (mangled names, last one
   marked by MEMB_FLAGS 0x20); otherwise enumerator symbols chained through word 10,
   with the value in SYM_STORAGE. 1.01: the members are read from type itself, not
   through TYPE_TAG_BODY. */
static void near pascal EMIT_DEBUG_ENUM_MEMBERS(register unsigned int type)
{
    register unsigned int m;

    OBJ_RESET_RECORD();OBJ_PUT_WORD(0xE400);
    if(TYPE_B(type,TYPE_ATTRS)&TA_MEMBER_ENUM) {
        for(m=TYPE_W(type,TAG_MEMBERS);m;
            m=(MEMBER_B(m,MEMB_FLAGS)&0x20)?0:MEMBER_W(m,MEMB_NEXT)) {
            TYPE_MEMCHECK(0xE400);
            OBJ_PUT_BYTE((MEMBER_B(m,MEMB_FLAGS)&0x20)?0x80:0);
            OBJ_PUT_NAME(MANGLE_MEMBER_NAME(m));
            OBJ_PUT_WORD(MEMBER_W(m,MEMB_VALUE));
        }
    } else {
        for(m=TYPE_W(type,TAG_MEMBERS);m;m=SYM_W(m,SYM_NEXT_ENUMERATOR)) {
            TYPE_MEMCHECK(0xE400);
            OBJ_PUT_BYTE(SYM_W(m,SYM_NEXT_ENUMERATOR)==0?0x80:0);
            OBJ_PUT_NAME(STRING_COPY(BCC_DEBUG_NAME,
                (char far *)MK_FP(*(unsigned int near *)NAME_W(SYM_W(m,SYM_NAME),NAME_TEXT_BANK),NAME_W(SYM_W(m,SYM_NAME),NAME_TEXT_OFFSET))));
            OBJ_PUT_WORD(SYM_W(m,SYM_STORAGE));
        }
    }
    OBJ_WRITE_RECORD(0x88);
}
extern unsigned int far pascal BCC_MEMBER_LOOKUP(unsigned int);

/* ---- TPARAM0 (listing C0B8) ---- */
/* Returns MEMB_VALUE (word 3) of the member BCC_MEMBER_LOOKUP finds for class type value,
   or 0; probably the offset of the virtual table pointer. */
static unsigned int near pascal BCC_TYPE_PARAM0(unsigned int value)
{
    register unsigned int member=BCC_MEMBER_LOOKUP(value);
    if (!member) return 0;
    return MEMBER_W(member,MEMB_VALUE);
}

/* ---- TPARAMS (listing C0DD) ---- */
/* Ends the E3h record of a class with code 2Eh and its class index, then starts an EDh
   class description: class index, BCC_TYPE_PARAM0, flags (1 unless tag flag 20h), the
   number of base classes and one word per base (its class index, bit 15 for a virtual
   base). The caller writes the record. unused is not read.
   1.01: no flag 2 for far virtual tables (huge model, OPTION_FLAG, tag flag 100h); the
   class index, flags (a byte) and bases are read from the type records themselves, not
   through TYPE_TAG_BODY; type is not a register (DI, param SI). */
static void near pascal EMIT_DEBUG_CLASS(unsigned int type,unsigned int unused,unsigned int count)
{
    unsigned int param;
    unsigned int flags;

    OBJ_PUT_BYTE(0x2E);
    OBJ_PUT_INDEX(TYPE_W(type,TAG_DEBUG_CLASS_INDEX)&0x7FFF);
    OBJ_WRITE_RECORD(0x88);OBJ_RESET_RECORD();OBJ_PUT_WORD(0xED00);OBJ_PUT_BYTE(0);
    OBJ_PUT_INDEX(TYPE_W(type,TAG_DEBUG_CLASS_INDEX)&0x7FFF);
    OBJ_PUT_WORD(BCC_TYPE_PARAM0(type));
    flags=(TYPE_B(type,TAG_CLASS_FLAGS)&0x20)?0:1;
    OBJ_PUT_BYTE((unsigned char)flags);
    OBJ_PUT_INDEX(count);
    for(param=TYPE_W(type,TAG_BASES);param;param=BASE_W(param,BASE_NEXT)) {
        flags=TYPE_W(BASE_W(param,BASE_TYPE),TAG_DEBUG_CLASS_INDEX)&0x7FFF;
        if(BASE_B(param,BASE_VIRTUAL)!=0) flags|=0x8000;
        OBJ_PUT_WORD(flags);
    }
}
extern char far * far pascal MANGLE_SYMBOL_NAME(unsigned int);

/* ---- EMIT_DEBUG_STRUCT_MEMBERS (listing C1FC) ---- */
/* Writes the types the members of class node use, then its E2h member list, and returns
   the DEBUG_MEMBER_COUNTER value before the list. Data members: a byte 0 (or the bit
   width for a bit field), name and type id; for a struct, gaps are written as 40h
   entries (new offset) and bit gaps as padding entries. Member functions: 48h ordinary,
   49h destructor (kind 4), 4Ah constructor (3), 4Bh conversion (2), 4 added if virtual;
   then the name (mangled unless simple) and type id. Static data: 60h, mangled name,
   type id. The list ends with C0h and the class size. Members with MEMB_FLAGS 0x80 are
   skipped. 1.01: no 50h for static member functions; the first member is word 8 of
   the type record. */
static unsigned int near pascal EMIT_DEBUG_STRUCT_MEMBERS(unsigned int node,unsigned int mode)
{
    unsigned int cursor;
    unsigned int distance;
    int width;
    int bits;
    int gap;
    unsigned int size;
    unsigned int saved;
    unsigned int temp;
    unsigned char simple;
    unsigned int queried;
    register unsigned int type;
    register unsigned int member;

    for (member = TAG_W(node,TAG_MEMBERS); member; member = MEMBER_W(member,MEMB_NEXT)) {
        if (MEMBER_B(member,MEMB_FLAGS) & 0x80)
            continue;
        switch (MEMBER_B(member,MEMB_FLAGS) & MBF_KIND) {
        case MBK_FUNCTION:
            for (temp = MEMBER_W(member,MEMB_VALUE); temp != 0; temp = SYM_W(temp,SYM_NEXT_OVERLOAD))
                if (!(SYM_B(temp,SYM_FLAGS) & SYF_COMPILER_MADE))
                    EMIT_DEBUG_METHOD_TYPE(temp,mode);
            break;
        case MBK_STATIC:
            EMIT_DEBUG_TYPE(SYM_W(MEMBER_W(member,MEMB_VALUE),SYM_TYPE),mode);
            break;
        case MBK_FIELD:
            EMIT_DEBUG_TYPE(MEMBER_W(member,MEMB_TYPE),mode);
            break;
        case MBK_ENUMERATOR:
            EMIT_DEBUG_TYPE(MEMBER_W(member,MEMB_TYPE),mode);
            break;
        }
    }
    saved = DEBUG_MEMBER_COUNTER;
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE200);
    /* record 0, not member+4; 1.01: load, and, store (mov al,es:[4]; and al,7Fh) */
    MEMBER_B(0,MEMB_FLAGS) = MEMBER_B(0,MEMB_FLAGS) & 0x7F;
    bits = 0;
    cursor = distance = 0;
    for (member = TAG_W(node,TAG_MEMBERS); member; member = MEMBER_W(member,MEMB_NEXT)) {
        if (MEMBER_B(member,MEMB_FLAGS) & 0x80)
            continue;
        ++DEBUG_MEMBER_COUNTER;
        switch (MEMBER_B(member,MEMB_FLAGS) & MBF_KIND) {
        case MBK_FIELD:
            if (TYPE_W(node,TYPE_KIND) == TK_STRUCT) {
                distance = MEMBER_W(member,MEMB_VALUE) - cursor;
                gap = 0;
                if ((MEMBER_B(member,MEMB_FLAGS) & MBF_BITFIELD) && (MEMBER_B(member,MEMB_BITFIELD) & 7) > bits) {
                    gap = (MEMBER_B(member,MEMB_BITFIELD) & 7) - bits;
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
                        temp = MEMBER_W(member,MEMB_VALUE) - (bits > 0 ? 1 : 0);
                        OBJ_PUT_BYTE(0x40);
                        OBJ_PUT_BYTE(temp & 0xFF);
                        OBJ_PUT_BYTE(temp >> 8);
                        OBJ_PUT_BYTE(0);
                        OBJ_PUT_BYTE(0);
                        distance = 1;
                    }
                    if (bits > 0) {
                        OBJ_PUT_BYTE((distance << 3) - bits);
                        OBJ_PUT_BYTE(0);
                        OBJ_PUT_BYTE(0);
                        bits = 0;
                    }
                    cursor = MEMBER_W(member,MEMB_VALUE);
                }
            }
            TYPE_MEMCHECK(0xE200);
            if (MEMBER_B(member,MEMB_FLAGS) & MBF_BITFIELD) {
                /* For a union, gap is read unset here, as in the original. */
                if (gap > 0) {
                    OBJ_PUT_BYTE(gap);
                    OBJ_PUT_BYTE(0);
                    OBJ_PUT_BYTE(0);
                    bits += gap;
                }
                width = MEMBER_B(member,MEMB_BITFIELD) >> 3;
                bits += width;
                OBJ_PUT_BYTE(width);
                while (bits >= 8) {
                    ++cursor;
                    bits -= 8;
                }
            } else {
                OBJ_PUT_BYTE(0);
                cursor += (unsigned int)TYPE_SIZE(MEMBER_W(member,MEMB_TYPE));
                bits = 0;
            }
            OBJ_PUT_NAME(STRING_COPY((char far *)BCC_DEBUG_NAME,(char far *)MK_FP(
                *(unsigned int near *)NAME_W(MEMBER_W(member,MEMB_NAME),NAME_TEXT_BANK),
                NAME_W(MEMBER_W(member,MEMB_NAME),NAME_TEXT_OFFSET))));
            OBJ_PUT_INDEX(TYPE_W(MEMBER_W(member,MEMB_TYPE),TYPE_DEBUG_ID));
            break;
        case MBK_FUNCTION:
            for (type = MEMBER_W(member,MEMB_VALUE); type; type = SYM_W(type,SYM_NEXT_OVERLOAD)) {
                temp = 0;
                simple = !(SYM_B(type,SYM_FUNC_FLAGS) & 6);
                queried = TYPE_W(SYM_W(type,SYM_TYPE),TYPE_DEBUG_ID);
                if (SYM_B(type,SYM_FLAGS) & SYF_COMPILER_MADE)
                    continue;
                switch (SYM_W(type,SYM_FUNC_KIND)) {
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
                if (SYM_W(type,SYM_VIRTUAL_INDEX))
                    temp |= 4;
                OBJ_PUT_BYTE(temp);
                if (simple)
                    OBJ_PUT_SYMBOL_NAME(type,0);
                else
                    OBJ_PUT_NAME(MANGLE_SYMBOL_NAME(type));
                OBJ_PUT_INDEX(queried);
                TYPE_MEMCHECK(0xE200);
            }
            break;
        case MBK_STATIC:
            OBJ_PUT_BYTE(0x60);
            OBJ_PUT_NAME(MANGLE_SYMBOL_NAME(MEMBER_W(member,MEMB_VALUE)));
            OBJ_PUT_INDEX(TYPE_W(SYM_W(MEMBER_W(member,MEMB_VALUE),SYM_TYPE),TYPE_DEBUG_ID));
            break;
        }
    }
    size = (unsigned int)TYPE_SIZE(node);
    OBJ_PUT_BYTE(0xC0);
    OBJ_PUT_BYTE(size & 0xFF);
    OBJ_PUT_BYTE(size >> 8);
    OBJ_PUT_BYTE(0);
    OBJ_PUT_BYTE(0);
    OBJ_WRITE_RECORD(0x88);
    return saved;
}

extern signed char   COMPILER_MODE;
extern unsigned int far pascal PREPARE_SYMBOL(unsigned int);
extern unsigned int (far pascal *GET_SYMBOL_SEGMENT_HOOK)(unsigned int);
extern unsigned int far pascal FIND_SEGMENT(unsigned int);
extern int (far pascal *SYMBOL_INDEX_HOOK)(unsigned int);

/* ---- TSPECIAL (listing C667) ---- */
/* Appends one static symbol to the pending E6h list: name (without '_' prefix), type id,
   flag byte (18h/98h for functions with prepared flag 0x20), group, segment, offset.
   Functions are skipped in assembly mode. */
static void near pascal BCC_TYPE_EMIT_SPECIAL(register unsigned int node)
{
    unsigned char flags;
    unsigned int handle;
    register unsigned int opened;
    handle=PREPARE_SYMBOL(node);
    TYPE_MEMCHECK(0xE600);
    flags=0;
    if (TYPE_W(SYM_W(node,SYM_TYPE),TYPE_KIND)==TK_FUNCTION) {
        if (COMPILER_MODE) goto done;
        if (CSYM_W(handle,CSYM_PREP_FLAGS)&0x20)
            flags|=TYPE_B(SYM_W(node,SYM_TYPE),TYPE_CALL_CONV)==CC_INTERRUPT ? 0x98 : 0x18;
    }
    OBJ_PUT_SYMBOL_NAME(node,1);
    OBJ_PUT_INDEX(TYPE_W(SYM_W(node,SYM_TYPE),TYPE_DEBUG_ID));
    OBJ_PUT_BYTE(flags);
    opened=FIND_SEGMENT(GET_SYMBOL_SEGMENT_HOOK(handle));
    OBJ_PUT_INDEX(SEGDEF_W(opened,SEGDEF_GROUP) ? SEGDEF_W(SEGDEF_W(opened,SEGDEF_GROUP),SEGDEF_GROUP) : 0);
    OBJ_PUT_INDEX(SEGDEF_W(opened,SEGDEF_INDEX));
    OBJ_PUT_WORD(SYMBOL_INDEX_HOOK(handle));
done:
    ;
}

extern unsigned int  CODE_SEGMENT_ID;

/* ---- TFLUSH (listing C744) ---- */
/* COMENT E5h: a scope begins at offset value of the code segment. */
void far pascal EMIT_DEBUG_BEGIN_SCOPE(unsigned int value)
{
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE500);
    OBJ_PUT_INDEX(CODE_SEGMENT_ID);
    OBJ_PUT_WORD(value);
    OBJ_WRITE_RECORD(0x88);
}

static void near pascal EMIT_DEBUG_END_SCOPE(void);
extern unsigned int  SCOPE_POOL_SEG;
extern unsigned int far pascal MAKE_POINTER_TYPE(unsigned int,unsigned int,unsigned char);
extern unsigned int far pascal GET_PREPARED_FLAGS(unsigned int);
int far pascal BCC_TOKEN_FLAG(signed char);

/* ---- EMIT_DEBUG_SCOPE_SYMBOLS (listing C772) ---- */
/* Writes the symbols of C++ scope frame as an E6h list and closes the scope with E7h
   (not in assembly mode). frame 0xFFFE only closes. Skipped: externals, defined
   symbols, class 15, unused autos, bit-field aliases, non-integral constants. For "this"
   in a scope with byte 14h set, the symbol's type is replaced by a plain pointer to the
   class (MAKE_POINTER_TYPE). Parameters get storage 10/12 except "this" (2/4).
   1.01: frame is not a register; kind is (DI). */
void far pascal EMIT_DEBUG_SCOPE_SYMBOLS(unsigned int frame)
{
    unsigned int record;
    int count;
    unsigned int flags;
    register int kind;
    unsigned int type;
    register unsigned int current;

    if (frame == 0xFFFE) {
        if (!COMPILER_MODE)
            EMIT_DEBUG_END_SCOPE();
        return;
    }
    for (current = SCOPE_W(frame,SCOPE_TAGS); current; current = SYM_W(current,SYM_NEXT))
        EMIT_DEBUG_TYPE(SYM_W(current,SYM_TYPE),SCOPE_W(frame,SCOPE_TAGS));
    for (current = SCOPE_W(frame,SCOPE_NAMES); current; current = SYM_W(current,SYM_NEXT)) {
        type = SYM_W(current,SYM_TYPE); kind = SYM_B(current,SYM_STORAGE_CLASS) >> 3;
        if (kind == SC_EXTERN || kind == SC_STATIC || kind == SC_ENUMERATOR)
            continue;
        if (kind == SC_AUTO && !(SYM_B(current,SYM_FLAGS) & 7))
            continue;
        if (type == 0)
            continue;
        if (CPP_MODE && SCOPE_B(frame,SCOPE_IS_FUNCTION) && SYM_W(current,SYM_NAME) == THIS_NAME)
            type = SYM_W(current,SYM_TYPE) = MAKE_POINTER_TYPE(TYPE_W(type,TYPE_TARGET),TYPE_W(type,TYPE_KIND),0);
        EMIT_DEBUG_TYPE(type,SCOPE_W(frame,SCOPE_TAGS));
    }
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE600);
    count = 1;
    for (current = SCOPE_W(frame,SCOPE_NAMES); current; current = SYM_W(current,SYM_NEXT)) {
        if (SYM_W(current,SYM_TYPE) == 0 || (SYM_B(current,SYM_FLAGS) & SYF_COMPILER_MADE))
            continue;
        kind = SYM_B(current,SYM_STORAGE_CLASS) >> 3;
        if (kind == SC_EXTERN || kind == SC_STATIC || kind == SC_ENUMERATOR)
            continue;
        if (kind == SC_AUTO && !(SYM_B(current,SYM_FLAGS) & 7))
            continue;
        if (kind == SC_MEMBER_ALIAS && (MEMBER_B(SYM_W(current,SYM_ALIAS_MEMBER),MEMB_FLAGS) & MBF_BITFIELD))
            continue;
        if (kind == SC_CONSTANT && !(EXPR_FLAGS[TYPE_W(SYM_W(current,SYM_TYPE),TYPE_KIND)] & KF_INTEGRAL))
            continue;
        if (OBJ_RECORD_LENGTH() > 4000)
            count = 1;
        TYPE_MEMCHECK(0xE600);
        ++count;
        OBJ_PUT_NAME(SYM_W(current,SYM_NAME)
                    ? STRING_COPY((char far *)BCC_DEBUG_NAME,
                          (char far *)MK_FP(*(unsigned int near *)NAME_W(SYM_W(current,SYM_NAME),NAME_TEXT_BANK),
                                            NAME_W(SYM_W(current,SYM_NAME),NAME_TEXT_OFFSET)))
                    : (char far *)BCC_DEBUG_EMPTY);
        OBJ_PUT_INDEX(TYPE_W(SYM_W(current,SYM_TYPE),TYPE_DEBUG_ID));
        switch (SYM_B(current,SYM_STORAGE_CLASS) >> 3) {
        case SC_LOCAL_STATIC:
            OBJ_PUT_BYTE(0);
            type = PREPARE_SYMBOL(current);
            record = FIND_SEGMENT(GET_SYMBOL_SEGMENT_HOOK(type));
            OBJ_PUT_INDEX(SEGDEF_W(record,SEGDEF_GROUP) ? SEGDEF_W(SEGDEF_W(record,SEGDEF_GROUP),SEGGRP_INDEX) : 0);
            OBJ_PUT_INDEX(SEGDEF_W(record,SEGDEF_INDEX));
            OBJ_PUT_WORD(SYMBOL_INDEX_HOOK(type));
            break;
        case SC_CONSTANT:
            OBJ_PUT_BYTE(5);
            OBJ_PUT_WORD(SYM_L(current,SYM_CONST_VALUE) & 0xFFFFL);
            OBJ_PUT_WORD((SYM_L(current,SYM_CONST_VALUE) >> 16) & 0xFFFFL);
            break;
        case SC_AUTO:
        case SC_MEMBER_ALIAS:
            type = PREPARE_SYMBOL(current);
            if (GET_PREPARED_FLAGS(type) & 8) {
                OBJ_PUT_BYTE(4); OBJ_PUT_BYTE(BCC_TOKEN_FLAG(GET_SYMBOL_SEGMENT_HOOK(type)));
            } else {
                OBJ_PUT_BYTE(2); OBJ_PUT_WORD(SYMBOL_INDEX_HOOK(type));
            }
            break;
        case SC_PARAM:
            type = PREPARE_SYMBOL(current);
            flags = 0;
            if (!CPP_MODE || SYM_W(current,SYM_NAME) != THIS_NAME)
                flags = 8;
            if (GET_PREPARED_FLAGS(type) & 8) {
                OBJ_PUT_BYTE((unsigned char)flags | 4); OBJ_PUT_BYTE(BCC_TOKEN_FLAG(GET_SYMBOL_SEGMENT_HOOK(type)));
            } else {
                OBJ_PUT_BYTE((unsigned char)flags | 2); OBJ_PUT_WORD(SYMBOL_INDEX_HOOK(type));
            }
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

extern unsigned int far pascal FIND_NAME_IN_LIST(unsigned int,unsigned int);

/* ---- TCOUNT (listing CB2E) ---- */
/* Appends the parameters from formal list node to the E6h list, in declaration order
   (the recursion goes to the end of the list first), and returns count plus their
   number. A float parameter without prototype gets type id 15 (probably double); "this"
   gets storage 2, others 10; the frame offset comes from the parameter's symbol in the
   function's scope (BCC_TREE_LINK; in 1.01 the same word, DS:5CE0, as STMT_SCOPE_BLOCK:
   DATA.H). */
static int near pascal EMIT_DEBUG_PARAM_LIST(register unsigned int node,register int count)
{
    unsigned int handle;
    if (!node) return count;
    count=EMIT_DEBUG_PARAM_LIST(FORMAL_W(node,FORMAL_NEXT),count);
    OBJ_PUT_NAME(FORMAL_W(node,FORMAL_NAME) ?
        STRING_COPY(BCC_DEBUG_NAME,
            (char far *)MK_FP(*(unsigned int near *)NAME_W(FORMAL_W(node,FORMAL_NAME),NAME_TEXT_BANK),
                             NAME_W(FORMAL_W(node,FORMAL_NAME),NAME_TEXT_OFFSET))) :
        (char far *)BCC_DEBUG_EMPTY);
    if (TYPE_W(FORMAL_W(node,FORMAL_TYPE),TYPE_KIND)==TK_FLOAT &&
        (TYPE_B(FORMAL_W(node,FORMAL_TYPE),TYPE_FUNC_FLAGS)&FF_NO_PROTOTYPE))
        OBJ_PUT_BYTE(15);
    else OBJ_PUT_INDEX(TYPE_W(FORMAL_W(node,FORMAL_TYPE),TYPE_DEBUG_ID));
    OBJ_PUT_BYTE(CPP_MODE && FORMAL_W(node,FORMAL_NAME)==THIS_NAME ? 2 : 10);
    handle=FIND_NAME_IN_LIST(FORMAL_W(node,FORMAL_NAME),SCOPE_W(BCC_TREE_LINK,SCOPE_NAMES));
    OBJ_PUT_WORD(SYMBOL_INDEX_HOOK(PREPARE_SYMBOL(handle)));
    return count+1;
}

/* ---- TEFIN (listing CC31) ---- */

extern unsigned int  BCC_TREE_SPECIAL;
/* Debug information for the parameters of the function being compiled: an F8h record
   with the function's name when it is a member of a class (CURRENT_CLASS_TYPE), the
   parameter types, then their E6h list. */
void far pascal EMIT_DEBUG_TREE_LOCALS(void)
{
    register unsigned int sym;

    if (CURRENT_CLASS_TYPE != 0) {
        OBJ_RESET_RECORD();
        OBJ_PUT_WORD(0xF800);
        OBJ_PUT_SYMBOL_NAME(BCC_TREE_SPECIAL, 0);
        OBJ_WRITE_RECORD(0x88);
    }
    for (sym = TYPE_W(CURRENT_FUNCTION_TYPE,TYPE_PARAMS); sym != 0;
         sym = FORMAL_W(sym,FORMAL_NEXT))
        EMIT_DEBUG_TYPE(FORMAL_W(sym,FORMAL_TYPE), 0);
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE600);
    sym = TYPE_W(CURRENT_FUNCTION_TYPE,TYPE_PARAMS);
    if (sym != 0 && EMIT_DEBUG_PARAM_LIST(sym, 1) > 1)
        OBJ_WRITE_RECORD(0x88);
}
/* ---- EMIT_DEBUG_END_SCOPE (listing CCBC) ---- */

/* COMENT E7h with the selected segment's current size: the scope ends here. */
static void near pascal EMIT_DEBUG_END_SCOPE(void)
{
    unsigned int value;

    value = SEGDEF_W(SELECTED_SEGDEF_ENTRY,SEGDEF_SIZE);
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE700);
    OBJ_PUT_WORD(value);
    OBJ_WRITE_RECORD(0x88);
}

/* ---- EMIT_DEBUG_GLOBALS (listing CCF4) ---- */

/* Module-level debug records without EXTDEF/PUBDEF, probably for assembly output (TASM
   writes those): class types, EBh for used externals, ECh for publics and for defined
   symbols with prepared flag 0x100, member-function types and E6h entries of statics,
   ECh records for defined static member functions, then typedefs and tags.
   1.01: the offsets of BCC_SYMBOL_SWEEP (debug id in place, body in the type record,
   12h next overload, inline as bit 2 of the flag byte at 0Ah). */
void far pascal EMIT_DEBUG_GLOBALS(void)
{
    int opened;
    int bucket;
    unsigned int chain;
    unsigned int member;
    unsigned int nested;
    unsigned int type;
    register unsigned int item;
    register unsigned int root;

    if (CPP_MODE) {
        for (bucket = 0; bucket < 0x400; ++bucket) {
            for (chain = NAME_HASH_TABLE[bucket]; chain; chain = HLINK_W(chain,HLINK_NEXT)) {
                for (root = NAME_W(chain,NAME_SYMBOLS); root; root = SYM_W(root,SYM_NEXT)) {
                    item = root;
                    do {
                        if (SYMBOL_CLASS(item) == SC_TAG && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID))
                            EMIT_DEBUG_TYPE(SYM_W(item,SYM_TYPE),GLOBAL_SCOPE_TAGS);
                    } while (CPP_MODE && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND) == TK_FUNCTION &&
                             (item = SYM_W(item,SYM_NEXT_OVERLOAD)) != 0);
                }
            }
        }
    }
    for (bucket = 0; bucket < 0x400; ++bucket) {
        for (chain = NAME_HASH_TABLE[bucket]; chain; chain = HLINK_W(chain,HLINK_NEXT)) {
            for (root = NAME_W(chain,NAME_SYMBOLS); root; root = SYM_W(root,SYM_NEXT)) {
                item = root;
                do {
                    switch (SYMBOL_CLASS(item)) {
                    case SC_EXTERN:
                        if (SYM_B(item,SYM_FLAGS) & SYF_USED) {
                            EMIT_DEBUG_TYPE(SYM_W(item,SYM_TYPE),GLOBAL_SCOPE_TAGS);
                            OBJ_RESET_RECORD();
                            OBJ_PUT_WORD(0xEB00);
                            OBJ_PUT_SYMBOL_NAME(item,0);
                            OBJ_PUT_INDEX(TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID));
                            OBJ_WRITE_RECORD(0x88);
                        }
                        break;
                        /* A defined symbol without prepared flag 0x100 gets only its
                           type; with the flag it falls into case 1 and gets an ECh
                           record. */
                    case SC_STATIC:
                        if (SYM_W(item,SYM_STORAGE) == 0 || (GET_PREPARED_FLAGS(PREPARE_SYMBOL(item)) & 0x100) == 0) {
                            EMIT_DEBUG_TYPE(SYM_W(item,SYM_TYPE),GLOBAL_SCOPE_TAGS);
                            break;
                        }
                    case SC_GLOBAL:
                        EMIT_DEBUG_TYPE(SYM_W(item,SYM_TYPE),GLOBAL_SCOPE_TAGS);
                        OBJ_RESET_RECORD();
                        OBJ_PUT_WORD(0xEC00);
                        OBJ_PUT_SYMBOL_NAME(item,0);
                        OBJ_PUT_INDEX(TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID));
                        OBJ_PUT_BYTE((TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND) == TK_FUNCTION && (GET_PREPARED_FLAGS(PREPARE_SYMBOL(item)) & 0x20))
                                    ? (TYPE_B(SYM_W(item,SYM_TYPE),TYPE_CALL_CONV) == CC_INTERRUPT ? 0x98 : 0x18)
                                    : 0);
                        OBJ_WRITE_RECORD(0x88);
                        break;
                    }
                } while (CPP_MODE && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND) == TK_FUNCTION &&
                         (item = SYM_W(item,SYM_NEXT_OVERLOAD)) != 0);
            }
        }
    }
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE600);
    opened = 0;
    for (bucket = 0; bucket < 0x400; ++bucket) {
        for (chain = NAME_HASH_TABLE[bucket]; chain; chain = HLINK_W(chain,HLINK_NEXT)) {
            for (root = NAME_W(chain,NAME_SYMBOLS); root; root = SYM_W(root,SYM_NEXT)) {
                item = root;
                do {
                    if (SYMBOL_CLASS(item) == SC_STATIC) {
                        if (TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND) == TK_FUNCTION && (SYM_B(item,SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE)) {
                            if (SYM_B(item,SYM_FUNC_FLAGS) & 2) {
                                if (opened) {
                                    OBJ_WRITE_RECORD(0x88);
                                    opened = 0;
                                }
                                EMIT_DEBUG_METHOD_TYPE(item,GLOBAL_SCOPE_TAGS);
                                OBJ_RESET_RECORD();
                                OBJ_PUT_WORD(0xE600);
                            }
                        } else if (item != STRING_LITERAL_SYMBOL && (SYM_B(item,SYM_FLAGS) & SYF_ASSIGNED)) {
                            BCC_TYPE_EMIT_SPECIAL(item);
                            opened = 1;
                        }
                    } else if (CPP_MODE && (EXPR_FLAGS[TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND)] & KF_STRUCT) &&
                               (TYPE_B(SYM_W(item,SYM_TYPE),TAG_CLASS_FLAGS) & 1)) {
                        for (member = TAG_W(SYM_W(item,SYM_TYPE),TAG_MEMBERS); member; member = MEMBER_W(member,MEMB_NEXT)) {
                            if ((MEMBER_B(member,MEMB_FLAGS) & MBF_KIND) != MBK_FUNCTION)
                                continue;
                            for (nested = MEMBER_W(member,MEMB_VALUE); nested; nested = SYM_W(nested,SYM_NEXT_OVERLOAD)) {
                                if (!(SYM_B(nested,SYM_FLAGS) & SYF_COMPILER_MADE)) {
                                    if ((SYM_B(nested,SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE) && (SYM_B(nested,SYM_FUNC_FLAGS) & 2)) {
                                        if (opened) {
                                            OBJ_WRITE_RECORD(0x88);
                                            opened = 0;
                                        }
                                        EMIT_DEBUG_METHOD_TYPE(nested,GLOBAL_SCOPE_TAGS);
                                        OBJ_RESET_RECORD();
                                        OBJ_PUT_WORD(0xE600);
                                    } else if (!(SYM_B(nested,SYM_FUNC_FLAGS) & SYMF_INLINE_ACTIVE) && (SYM_B(nested,SYM_FLAGS) & SYF_ASSIGNED)) {
                                        type = SYM_W(nested,SYM_TYPE);
                                        if (opened) {
                                            OBJ_WRITE_RECORD(0x88);
                                            opened = 0;
                                        }
                                        EMIT_DEBUG_TYPE(type,GLOBAL_SCOPE_TAGS);
                                        OBJ_RESET_RECORD();
                                        OBJ_PUT_WORD(0xEC00);
                                        OBJ_PUT_SYMBOL_NAME(nested,0);
                                        OBJ_PUT_INDEX(TYPE_W(type,TYPE_DEBUG_ID));
                                        OBJ_PUT_BYTE((GET_PREPARED_FLAGS(PREPARE_SYMBOL(nested)) & 0x20)
                                                    ? (TYPE_B(type,TYPE_CALL_CONV) == CC_INTERRUPT ? 0x98 : 0x18)
                                                    : 0);
                                        OBJ_WRITE_RECORD(0x88);
                                    }
                                }
                            }
                        }
                    }
                } while (CPP_MODE && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_KIND) == TK_FUNCTION &&
                         (item = SYM_W(item,SYM_NEXT_OVERLOAD)) != 0);
            }
        }
    }
    /* 1.01: the id is not read ahead into member; it is tested and written in place */
    for (bucket = 0; bucket < 0x400; ++bucket) {
        for (chain = NAME_HASH_TABLE[bucket]; chain; chain = HLINK_W(chain,HLINK_NEXT)) {
            for (item = NAME_W(chain,NAME_SYMBOLS); item; item = SYM_W(item,SYM_NEXT)) {
                if (SYMBOL_CLASS(item) == SC_TYPEDEF && SYM_W(item,SYM_NAME) && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID)) {
                    TYPE_MEMCHECK(0xE600);
                    opened = 1;
                    OBJ_PUT_NAME(STRING_COPY((char far *)BCC_DEBUG_NAME,
                        (char far *)MK_FP(*(unsigned int near *)NAME_W(SYM_W(item,SYM_NAME),NAME_TEXT_BANK),
                                          NAME_W(SYM_W(item,SYM_NAME),NAME_TEXT_OFFSET))));
                    OBJ_PUT_INDEX(TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID));
                    OBJ_PUT_BYTE(6);
                }
            }
        }
    }
    for (bucket = 0; bucket < 0x400; ++bucket) {
        for (chain = NAME_HASH_TABLE[bucket]; chain; chain = HLINK_W(chain,HLINK_NEXT)) {
            for (item = NAME_W(chain,NAME_SYMBOLS); item; item = SYM_W(item,SYM_NEXT)) {
                if (SYMBOL_CLASS(item) == SC_TAG && SYM_W(item,SYM_TYPE) && TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID) &&
                    SYM_W(item,SYM_NAME)) {
                    TYPE_MEMCHECK(0xE600);
                    opened = 1;
                    OBJ_PUT_NAME(STRING_COPY((char far *)BCC_DEBUG_NAME,
                        (char far *)MK_FP(*(unsigned int near *)NAME_W(SYM_W(item,SYM_NAME),NAME_TEXT_BANK),
                                          NAME_W(SYM_W(item,SYM_NAME),NAME_TEXT_OFFSET))));
                    OBJ_PUT_INDEX(TYPE_W(SYM_W(item,SYM_TYPE),TYPE_DEBUG_ID));
                    OBJ_PUT_BYTE(7);
                }
            }
        }
    }
    if (opened)
        OBJ_WRITE_RECORD(0x88);
}
