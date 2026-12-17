/* target: ovr098_C235UNIT */
/* opts: -mm -O -Z -p -Y -y -a */
/* Role: C++ type and scope tables. Entry points: COPY_TYPE_RECORD, C9_ALLOC_MEMBER,
   TOKEN_FROM_NAME, CREATE_TYPE, ALLOC_SYMBOL_ENTRY, BCC_TYPE_CREATE, DECLARE_TAG
   (+26 more). Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: the C++ front end's basic tables, used by every other C++ file: record
   allocation for types, members, symbols, scopes, formal parameters and list cells;
   name lookup; scopes; and the "prepared" storage records that hand a symbol over to
   the code generator.
   - Types (TYPE_POOL): CREATE_TYPE allocates a record; a struct, union or enum keeps
     its body in its own type record (1.01 has no tag body pool).
   - Names: every identifier is a NAME_POOL record whose NAME_SYMBOLS heads a chain of
     the global symbols with that name; the low three bits of SYM_STORAGE_CLASS tell the
     name space (1 ordinary, 2 tag). The global scope's name and tag lists are not real
     lists: they hold the marker records GLOBAL_SCOPE_NAMES and GLOBAL_SCOPE_TAGS (made in
     driver/INITTYPE.C), and a list equal to a marker means "search the name's global
     chain" (C0FIND). Other scopes keep plain lists (SCOPE_NAMES, SCOPE_TAGS).
   - Members: DECLARE_MEMBER adds to STRUCT_BODY_TYPE, the class being defined;
     FIND_MEMBER_BY_NAME looks a name up in one class (no bases; see ACCESS.C for that).
   - Scopes (SCOPE_POOL_SEG): PUSH_SCOPE and POP_SCOPE; POP_SCOPE also warns about
     unused locals and parameters and fixes up label records for gotos.
   - PREPARE_SYMBOL makes the 10-byte storage record ({head, segment, intrinsic number,
     symbol, flags}) for a symbol; the record offset has bit 0 set when it lives in
     STORAGE_POOL_SEG (autos and parameters) instead of CSYM_POOL_SEG.
   Several searches put the key into record 0 (or the null marker record) first, so the loop
   always ends (a sentinel). 1.01: 2.0 shares equal types, caches member lookups and keeps
   class bodies in a pool of their own; 1.01 does none of that, and FIND_MEMBER_BY_NAME is a
   plain sentinel search. match: the unit is C compiled directly, without TASM: `and ax,7`
   as 25 07 00, `and bx,0FFFEh` and `or word [bp-6],1` with 16-bit immediates (TASM would
   use 83 /n), and the -a pad before PREPARE_SYMBOL's switch table. */
#include <dos.h>
#include "RTL.H"
#include "DATA.H"
#include "MSG.H"
#include "POOL.H"
#include "STRUCTS.H"
#include "SYMKIND.H"
#include "POOL.H"
#include "FIELDS.H"

extern unsigned int far pascal POOL_ALLOC(unsigned int far *,unsigned int);
extern unsigned int far pascal CREATE_TYPE(unsigned int kind);

/* TYPE_RECORD_SIZE is indexed [kind][CPP_MODE], as SYMBOL_RECORD_SIZE. */
#define TYPE_SIZE_OF(kind) TYPE_RECORD_SIZE[(kind)*2+CPP_MODE]

/* ---- COPY_TYPE_RECORD (ovr098:0000) ---- */
/* COPY_TYPE_RECORD: a new type record that is a copy of type (its kind's size).
   1.01: first in the file; the copy is made by CREATE_TYPE and filled by RTL_MEMMOVE. */
unsigned int far pascal COPY_TYPE_RECORD(unsigned int type)
{
    register unsigned int copy;    /* 1.01: copy in SI, type in DI */

    copy=CREATE_TYPE(TYPE_W(type,TYPE_KIND));
    RTL_MEMMOVE(MK_FP(TYPE_POOL,copy),MK_FP(TYPE_POOL,type),TYPE_SIZE_OF(TYPE_W(type,TYPE_KIND)));
    return copy;
}

/* ---- C9_ALLOC_MEMBER (ovr098:0045) ---- */
/* C9_ALLOC_MEMBER: a new zeroed member record of the size MEMBER_RECORD_SIZE[kind]. */
unsigned int far pascal C9_ALLOC_MEMBER(unsigned int kind)
{
    unsigned int member;

    member=POOL_ALLOC(&MEMBER_SEGMENT,MEMBER_RECORD_SIZE[kind]);
    RTL_MEMSET(MK_FP(MEMBER_SEGMENT,member),0,MEMBER_RECORD_SIZE[kind]);
    return member;
}

extern struct C9TokenName  C9_TOKEN_NAMES[];
extern struct C9TokenName far *C9_TOKEN_END;

/* ---- TOKEN_FROM_NAME (ovr098:007A) ---- */
/* TOKEN_FROM_NAME: the token code whose interned name is name, searching the
   C9_TOKEN_NAMES table backwards from C9_TOKEN_END; entry 0 is the sentinel, so a name
   that is no keyword gives entry 0's token. */
unsigned int far pascal TOKEN_FROM_NAME(unsigned int name)
{
    struct C9TokenName far *entry;

    C9_TOKEN_NAMES[0].name=name;
    for (entry=C9_TOKEN_END; entry->name!=name; --entry)
        ;
    return entry->token;
}

/* ---- ALLOC_TYPE_RECORD (ovr098:00AE) ---- */

/* ALLOC_TYPE_RECORD: a zeroed type record of kind.
   1.01: no free list of duplicate pointer types. */
static unsigned int near pascal ALLOC_TYPE_RECORD(unsigned int kind)
{
    unsigned int type;

    type=POOL_ALLOC(&TYPE_POOL,TYPE_SIZE_OF(kind));
    RTL_MEMSET(MK_FP(TYPE_POOL,type),0,TYPE_SIZE_OF(kind));
    return type;
}

/* ---- CREATE_TYPE (ovr098:00F8) ---- */

/* CREATE_TYPE: a new type record of kind.
   1.01: no tag body to allocate (a struct keeps its body in the type record). */
unsigned int far pascal CREATE_TYPE(unsigned int kind)
{
    unsigned int type;

    type=ALLOC_TYPE_RECORD(kind);
    TYPE_W(type,TYPE_KIND)=kind;
    return type;
}

extern signed char SYMBOL_RECORD_SIZE[][2];

/* ---- ALLOC_SYMBOL_ENTRY (ovr098:0116) ---- */
/* ALLOC_SYMBOL_ENTRY: a zeroed symbol record named name; its size depends on kind and
   on C or C++ mode (SYMBOL_RECORD_SIZE[kind][CPP_MODE]). */
unsigned int far pascal ALLOC_SYMBOL_ENTRY(unsigned int name,unsigned int kind)
{
    unsigned int symbol;

    symbol=POOL_ALLOC(&SYMBOL_POOL_SEG,SYMBOL_RECORD_SIZE[kind][CPP_MODE]);
    RTL_MEMSET(MK_FP(SYMBOL_POOL_SEG,symbol),0,SYMBOL_RECORD_SIZE[kind][CPP_MODE]);
    SYM_W(symbol,SYM_NAME)=name;
    return symbol;
}

extern unsigned int  SCOPE_POOL_SEG;
extern unsigned int  NAME_POOL_SEG;

/* ---- BCC_TYPE_CREATE (ovr098:0169) ---- */
/* FIND_NAME_IN_LIST is defined later in this file: a far call that TLINK rewrites. */
extern unsigned int far pascal FIND_NAME_IN_LIST(unsigned int,unsigned int);
extern void far pascal REPORT_NAME_DIAGNOSTIC(unsigned int,unsigned int);

/* BCC_TYPE_CREATE: declares an ordinary name in the current scope: allocates the
   symbol, reports MSG_MULTIPLE_DECLARATION if the scope already has the name, and
   links it into the scope's list or, at global scope, into the name's chain (name
   space 1). Despite its name it creates a symbol, not a type. */
unsigned int far pascal BCC_TYPE_CREATE(unsigned int name,unsigned int kind)
{
    unsigned int head;
    unsigned int symbol;

    symbol=ALLOC_SYMBOL_ENTRY(name,kind);
    head=SCOPE_W(CURRENT_SCOPE,SCOPE_NAMES);
    if (name!=0 && FIND_NAME_IN_LIST(name,head)!=0)
        REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,name);
    if (head==GLOBAL_SCOPE_NAMES) {
        SYM_W(symbol,SYM_NEXT)=NAME_W(SYM_W(symbol,SYM_NAME),NAME_SYMBOLS);
        NAME_W(SYM_W(symbol,SYM_NAME),NAME_SYMBOLS)=symbol;
        SYM_B(symbol,SYM_STORAGE_CLASS)=SYM_B(symbol,SYM_STORAGE_CLASS)&0xf8|1;
    } else {
        SYM_W(symbol,SYM_NEXT)=head;
        SCOPE_W(CURRENT_SCOPE,SCOPE_NAMES)=symbol;
    }
    return symbol;
}

/* ---- DECLARE_TAG (ovr098:01F9) ---- */

/* DECLARE_TAG: the same for a struct, union, enum or class tag (name space 2, the
   scope's tag list). */
unsigned int far pascal DECLARE_TAG(unsigned int name)
{
    unsigned int head;
    unsigned int symbol;

    symbol=ALLOC_SYMBOL_ENTRY(name,1);
    head=SCOPE_W(CURRENT_SCOPE,SCOPE_TAGS);
    if (FIND_NAME_IN_LIST(name,head)!=0)
        REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,name);
    if (head==GLOBAL_SCOPE_TAGS) {
        SYM_W(symbol,SYM_NEXT)=NAME_W(SYM_W(symbol,SYM_NAME),NAME_SYMBOLS);
        NAME_W(SYM_W(symbol,SYM_NAME),NAME_SYMBOLS)=symbol;
        SYM_B(symbol,SYM_STORAGE_CLASS)=SYM_B(symbol,SYM_STORAGE_CLASS)&0xf8|2;
    } else {
        SYM_W(symbol,SYM_NEXT)=head;
        SCOPE_W(CURRENT_SCOPE,SCOPE_TAGS)=symbol;
    }
    return symbol;
}

/* ---- DECLARE_MEMBER_ALIAS (ovr098:0284) ---- */

/* DECLARE_MEMBER_ALIAS: makes the member of an anonymous union visible as a plain name
   in the current scope: a symbol of storage class 14 that refers to member of the
   union object record (SYM_ALIAS_MEMBER, SYM_ALIAS_OBJECT). Uses of it become
   object.member (RESOLVE_SYMBOL_NODE). */
void far pascal DECLARE_MEMBER_ALIAS(unsigned int member,unsigned int record)
{
    unsigned int symbol;

    symbol=BCC_TYPE_CREATE(MEMBER_W(member,MEMB_NAME),8);
    SYM_B(symbol,SYM_STORAGE_CLASS)=SYM_B(symbol,SYM_STORAGE_CLASS)&7|(SC_MEMBER_ALIAS<<3);
    SYM_W(symbol,SYM_TYPE)=MEMBER_W(member,MEMB_TYPE);
    SYM_W(symbol,SYM_ALIAS_MEMBER)=member;
    SYM_W(symbol,SYM_ALIAS_OBJECT)=record;
}

/* ---- C0FIND (ovr098:02CF) ---- */

/* C0FIND: the first symbol in name's global chain with name space kind, looking at
   most at the first two links; otherwise returns the third link unchecked (probably
   relying on the chain holding at most one symbol of each name space before it). */
unsigned int far pascal C0FIND(unsigned int name,unsigned int kind)
{
    unsigned int symbol;

    symbol=NAME_W(name,NAME_SYMBOLS);
    if ((SYM_B(symbol,SYM_STORAGE_CLASS)&7)==kind) return symbol;
    symbol=SYM_W(symbol,SYM_NEXT);
    if ((SYM_B(symbol,SYM_STORAGE_CLASS)&7)==kind) return symbol;
    symbol=SYM_W(symbol,SYM_NEXT);
    return symbol;
}

/* ---- FIND_NAME_IN_LIST (ovr098:0316) ---- */

/* FIND_NAME_IN_LIST: the symbol called name in list (a scope's name or tag list), or
   0. The global markers GLOBAL_SCOPE_NAMES and GLOBAL_SCOPE_TAGS search the global chains. */
unsigned int far pascal FIND_NAME_IN_LIST(unsigned int name,unsigned int list)
{
    if (list==GLOBAL_SCOPE_NAMES) return C0FIND(name,1);
    if (list==GLOBAL_SCOPE_TAGS) return C0FIND(name,2);
    SYM_W(0,SYM_NAME)=name;
    while (SYM_W(list,SYM_NAME)!=name)
        list=SYM_W(list,SYM_NEXT);
    return list;
}

/* ---- FIND_SYMBOL_IN_SCOPES (ovr098:0362) ---- */

/* FIND_SYMBOL_IN_SCOPES: looks name up in the open block scopes from the innermost
   out, not including the global scope. In C++ tags are found too, and the search
   stops at the function's outermost scope. Returns the symbol or 0. */
int far pascal FIND_SYMBOL_IN_SCOPES(unsigned int name)
{
    unsigned int found;
    unsigned int scope;

    found=0;
    for (scope=CURRENT_SCOPE; scope!=GLOBAL_SCOPE; scope=SCOPE_W(scope,SCOPE_PARENT)) {
        found=FIND_NAME_IN_LIST(name,SCOPE_W(scope,SCOPE_NAMES));
        if (CPP_MODE && found==0)
            found=FIND_NAME_IN_LIST(name,SCOPE_W(scope,SCOPE_TAGS));
        if (found!=0) break;
        if (CPP_MODE && SCOPE_B(scope,SCOPE_IS_FUNCTION)!=0) break;
    }
    return found;
}

/* ---- LOOKUP_NAME (ovr098:03C7) ---- */

/* LOOKUP_NAME: full lookup of an ordinary name: block scopes, then global names, then
   in C++ global tags. */
unsigned int far pascal LOOKUP_NAME(unsigned int name)
{
    unsigned int symbol;

    symbol=FIND_SYMBOL_IN_SCOPES(name);
    if (symbol==0)
        symbol=FIND_NAME_IN_LIST(name,GLOBAL_SCOPE_NAMES);
    if (CPP_MODE && symbol==0)
        symbol=FIND_NAME_IN_LIST(name,GLOBAL_SCOPE_TAGS);
    return symbol;
}

/* ---- FIND_MEMBER_BY_NAME (ovr098:0403) ---- */

/* FIND_MEMBER_BY_NAME: the member called name of the class type, or 0 (member record
   0 is the sentinel).
   1.01: plain C, no member cache (2.0 has a 32-entry cache in inline assembly); the
   member list is read through the type's body link (mov bx,[es:bx+0Ch]). */
unsigned int far pascal FIND_MEMBER_BY_NAME(unsigned int name,unsigned int type)
{
    unsigned int member;

    member=TAG_W(TYPE_W(type,TYPE_TAG_BODY),TAG_MEMBERS);
    MEMBER_W(0,MEMB_NAME)=name;
    while (MEMBER_W(member,MEMB_NAME)!=name)
        member=MEMBER_W(member,MEMB_NEXT);
    return member;
}

/* ---- BCC_TYPE_PRIMARY (ovr098:043E) ---- */

/* BCC_TYPE_PRIMARY: looks up a tag (struct/union/enum/class name): the tag lists of
   the open block scopes, then the global chain (name space 2, with record 0 as the
   sentinel). Returns the tag symbol or 0. */
unsigned int far pascal BCC_TYPE_PRIMARY(unsigned int name)
{
    unsigned int symbol;
    unsigned int scope;

    scope=CURRENT_SCOPE;
    while (scope!=GLOBAL_SCOPE) {
        symbol=FIND_NAME_IN_LIST(name,SCOPE_W(scope,SCOPE_TAGS));
        if (symbol!=0) return symbol;
        scope=SCOPE_W(scope,SCOPE_PARENT);
    }
    SYM_B(0,SYM_STORAGE_CLASS)=(SYM_B(0,SYM_STORAGE_CLASS)&0xF8)|2;
    symbol=NAME_W(name,NAME_SYMBOLS);
    while ((SYM_B(symbol,SYM_STORAGE_CLASS)&7)!=2)
        symbol=SYM_W(symbol,SYM_NEXT);
    return symbol;
}

/* ---- DECLARE_MEMBER (ovr098:04AA) ---- */

/* DECLARE_MEMBER: adds a member called name of kind (0 data, 1 enumerator, 2 static,
   3 function) to the class being defined, STRUCT_BODY_TYPE, with the current access
   SCOPE_STATE. A name already declared is MSG_MULTIPLE_DECLARATION unless the old
   member has flag 0x80. Members are kept newest first.
   1.01: the member list is read straight from STRUCT_BODY_TYPE's record (no hop
   through TYPE_TAG_BODY), and there is no member cache to update. */
unsigned int far pascal DECLARE_MEMBER(unsigned int name,unsigned int kind)
{
    unsigned int member;

    member=FIND_MEMBER_BY_NAME(name,STRUCT_BODY_TYPE);
    if (member && !(MEMBER_B(member,MEMB_FLAGS)&0x80))
        REPORT_NAME_DIAGNOSTIC(MSG_MULTIPLE_DECLARATION,name);
    member=C9_ALLOC_MEMBER(kind);
    MEMBER_W(member,MEMB_NEXT)=TYPE_W(STRUCT_BODY_TYPE,TAG_MEMBERS);
    TYPE_W(STRUCT_BODY_TYPE,TAG_MEMBERS)=member;
    MEMBER_W(member,MEMB_NAME)=name;
    MEMBER_B(member,MEMB_FLAGS)=(MEMBER_B(member,MEMB_FLAGS)&0xFC)|((unsigned char)kind&3);
    MEMBER_B(member,MEMB_FLAGS)=(MEMBER_B(member,MEMB_FLAGS)&0xE3)|(((unsigned char)SCOPE_STATE&7)<<2);
    return member;
}

extern unsigned int far pascal BCC_SYMBOL_CREATE(char far *,unsigned int);

/* ---- DECLARE_GLOBAL_SYMBOL (ovr098:0537) ---- */
/* DECLARE_GLOBAL_SYMBOL: a global symbol (storage class 2) for a name given as text,
   used for compiler-made functions such as _STCON_ and run-time helpers. value goes to
   SYM_GLOBAL_FLAGS; in C++, extra is the function kind and linkage is 1.
   1.01: SYM_GLOBAL_FLAGS is stored as a byte (mov [es:si+0Ah],al). */
unsigned int far pascal DECLARE_GLOBAL_SYMBOL(char far *name,unsigned int type,unsigned int value,unsigned int extra)
{
    unsigned int symbol;

    symbol=ALLOC_SYMBOL_ENTRY(BCC_SYMBOL_CREATE(name,0),6);
    SYM_B(symbol,SYM_STORAGE_CLASS)=(SYM_B(symbol,SYM_STORAGE_CLASS)&0xF8)|1;
    SYM_B(symbol,SYM_STORAGE_CLASS)=(SYM_B(symbol,SYM_STORAGE_CLASS)&7)|(SC_EXTERN<<3);
    SYM_W(symbol,SYM_NEXT)=NAME_W(SYM_W(symbol,SYM_NAME),NAME_SYMBOLS);
    NAME_W(SYM_W(symbol,SYM_NAME),NAME_SYMBOLS)=symbol;
    SYM_W(symbol,SYM_TYPE)=type;
    SYM_W(symbol,SYM_STORAGE)=0;
    SYM_B(symbol,SYM_GLOBAL_FLAGS)=value;
    if (CPP_MODE) {
        SYM_W(symbol,SYM_FUNC_KIND)=extra;
        SYM_W(symbol,SYM_LINKAGE)=1;
        SYM_B(symbol,SYM_INLINE_ACCESS)=SYM_B(symbol,SYM_INLINE_ACCESS)&0xFC;
    }
    return symbol;
}

/* ---- ALLOC_SCOPE (ovr098:05CA) ---- */

/* ALLOC_SCOPE: a new scope record, saving the marks that POP_SCOPE restores
   (SCOPE_LINK10_MARK, TYPE_POOL_LENGTH, DECL_INIT_SERIAL) and the nesting level. */
unsigned int far pascal ALLOC_SCOPE(void)
{
    unsigned int scope;

    scope=POOL_ALLOC(&SCOPE_POOL_SEG,SCOPE_RECSIZE);    /* 1.01: 0x16 (-a; 2.0 0x15) */
    SCOPE_W(scope,SCOPE_PARENT)=0;
    SCOPE_W(scope,SCOPE_NAMES)=0;
    SCOPE_W(scope,SCOPE_TAGS)=0;
    SCOPE_W(scope,SCOPE_SAVED_LINK10_MARK)=SCOPE_LINK10_MARK;
    SCOPE_W(scope,SCOPE_SAVED_TYPE_LENGTH)=TYPE_POOL_LENGTH;
    SCOPE_W(scope,SCOPE_NEST_LEVEL)=BLOCK_NEST_LEVEL;
    SCOPE_W(scope,SCOPE_ENTER_BLOCK)=0;
    SCOPE_W(scope,SCOPE_STMT_LEVEL)=0;
    SCOPE_W(scope,SCOPE_SAVED_INIT_SERIAL)=DECL_INIT_SERIAL;
    SCOPE_W(scope,SCOPE_TEMPS)=0;
    SCOPE_B(scope,SCOPE_IS_FUNCTION)=0;
    return scope;
}

/* ---- PUSH_SCOPE (ovr098:062B) ---- */

/* PUSH_SCOPE: opens a scope inside the current one (kind 1 for a function body). The
   new scope starts with the enclosing scope's list of temporaries to destroy. */
void far pascal PUSH_SCOPE(unsigned char kind)
{
    unsigned int scope;

    scope=ALLOC_SCOPE();
    SCOPE_W(scope,SCOPE_TEMPS)=SCOPE_W(CURRENT_SCOPE,SCOPE_TEMPS);
    SCOPE_B(scope,SCOPE_IS_FUNCTION)=kind;
    SCOPE_W(scope,SCOPE_PARENT)=CURRENT_SCOPE;
    CURRENT_SCOPE=scope;
}

extern char far * far pascal NAME_TEXT_COPY(unsigned int);
extern void far pascal REPORT_DIAGNOSTIC(unsigned int,char far *,long);
extern void far pascal FREE_TEMP_ENTRY(unsigned int);

/* ---- POP_SCOPE (ovr098:065B) ---- */
/* POP_SCOPE: closes the current scope. Unless leaving is set (the scope is being
   abandoned and its temporaries handed to the parent):
   - warns about unused names: a parameter never used (MSG_PARAMETER_NEVER_USED, class
     6), an auto variable never used (MSG_DECLARED_BUT_NEVER) or set but never read
     (MSG_ASSIGNED_VALUE_THAT; a reference counts as never used);
   - moves names of storage class 2 (extern declarations inside a block) to their
     global chains so they stay known;
   - at a function's outermost scope, frees the temporaries recorded on labels and
     resets the type pool and link marks saved when the scope was opened, dropping the
     function's local type records.
   Label records whose goto serial range overlaps declarations made in this scope get
   their upper serial reset, so later checks of gotos into the scope (past
   initializations) see them (probably). */
void far pascal POP_SCOPE(unsigned char leaving)
{
    unsigned int item;
    unsigned int block;
    unsigned char outer;
    unsigned int next;
    unsigned int message;
    register unsigned int symbol;
    register unsigned int scope;

    scope=CURRENT_SCOPE;
    outer=scope==BCC_TREE_LINK || (CPP_MODE && SCOPE_B(scope,SCOPE_IS_FUNCTION));
    if (!leaving) {
        symbol=SCOPE_W(scope,SCOPE_NAMES);
        while (symbol) {
            if (SYM_W(symbol,SYM_NAME)!=0) {
                message=0;
                switch (SYM_B(symbol,SYM_STORAGE_CLASS)>>3) {
                case SC_PARAM:
                    if (!(SYM_B(symbol,SYM_FLAGS)&SYF_USED)) message=MSG_PARAMETER_NEVER_USED;
                    break;
                case SC_LOCAL_STATIC:
                case SC_AUTO:
                    if (!(SYM_B(symbol,SYM_FLAGS)&7)) message=MSG_DECLARED_BUT_NEVER;
                    else if (!(SYM_B(symbol,SYM_FLAGS)&SYF_USED))
                        message=(EXPR_FLAGS[TYPE_W(SYM_W(symbol,SYM_TYPE),TYPE_KIND)]&KF_PTR_OR_SEG) &&
                            (TYPE_B(SYM_W(symbol,SYM_TYPE),TYPE_ATTRS)&TA_REFERENCE) ? MSG_DECLARED_BUT_NEVER : MSG_ASSIGNED_VALUE_THAT;
                    break;
                }
                if (message)
                    REPORT_DIAGNOSTIC(message,NAME_TEXT_COPY(SYM_W(symbol,SYM_NAME)),0L);
            }
            symbol=SYM_W(symbol,SYM_NEXT);
        }
    }
    for (block=LABEL_LIST_HEAD; block; block=LABEL_W(block,LABEL_NEXT)) {
        if (outer && !leaving) {
            if (CPP_MODE) {
                while (LABEL_W(block,LABEL_TEMPS)) {
                    item=LABEL_W(block,LABEL_TEMPS);
                    LABEL_W(block,LABEL_TEMPS)=TDTOR_W(item,TDTOR_NEXT);
                    FREE_TEMP_ENTRY(item);
                }
            }
        } else if ((LABEL_I(block,LABEL_SERIAL_HIGH)>SCOPE_I(scope,SCOPE_SAVED_INIT_SERIAL) && LABEL_I(block,LABEL_SERIAL_HIGH)<=DECL_INIT_SERIAL) ||
            (LABEL_I(block,LABEL_SERIAL_LOW)>SCOPE_I(scope,SCOPE_SAVED_INIT_SERIAL) && LABEL_I(block,LABEL_SERIAL_LOW)<=DECL_INIT_SERIAL))
            LABEL_W(block,LABEL_SERIAL_HIGH)=SCOPE_W(scope,SCOPE_SAVED_INIT_SERIAL);
    }
    DECL_INIT_SERIAL=SCOPE_W(scope,SCOPE_SAVED_INIT_SERIAL);
    CURRENT_SCOPE=SCOPE_W(scope,SCOPE_PARENT);
    if (leaving)
        SCOPE_W(CURRENT_SCOPE,SCOPE_TEMPS)=SCOPE_W(scope,SCOPE_TEMPS);
    else {
        symbol=SCOPE_W(scope,SCOPE_NAMES);
        while (symbol) {
            next=SYM_W(symbol,SYM_NEXT);
            if ((SYM_B(symbol,SYM_STORAGE_CLASS)>>3)==SC_EXTERN) {
                SYM_B(symbol,SYM_STORAGE_CLASS)=SYM_B(symbol,SYM_STORAGE_CLASS)&0xF8;
                SYM_W(symbol,SYM_NEXT)=NAME_W(SYM_W(symbol,SYM_NAME),NAME_SYMBOLS);
                NAME_W(SYM_W(symbol,SYM_NAME),NAME_SYMBOLS)=symbol;
            }
            symbol=next;
        }
    }
    if (outer && !leaving) {
        SCOPE_LINK10_MARK_HIGH=0;
        SCOPE_LINK10_MARK=SCOPE_W(scope,SCOPE_SAVED_LINK10_MARK);
        TYPE_POOL_WORD6=0;
        TYPE_POOL_LENGTH=SCOPE_W(scope,SCOPE_SAVED_TYPE_LENGTH);
    }
}

/* ---- ALLOC_LABEL_RECORD (ovr098:08E5) ---- */

/* ALLOC_LABEL_RECORD: a zeroed label record linked on LABEL_LIST_HEAD, with
   LABEL_SERIAL_HIGH open (0x7FFF). */
unsigned int far pascal ALLOC_LABEL_RECORD(void)
{
    unsigned int block;

    block=POOL_ALLOC(&LABEL_POOL_SEG,LABEL_RECSIZE);
    RTL_MEMSET(MK_FP(LABEL_POOL_SEG,block),0,LABEL_RECSIZE);
    LABEL_W(block,LABEL_NEXT)=LABEL_LIST_HEAD;
    LABEL_LIST_HEAD=block;
    LABEL_W(block,LABEL_SERIAL_HIGH)=0x7FFF;
    return block;
}

/* ---- ALLOC_JUMP_RECORD (ovr098:0923) ---- */

/* ALLOC_JUMP_RECORD: a zeroed 10-byte pending-goto record linked on
   PENDING_GOTO_LIST. */
unsigned int far pascal ALLOC_JUMP_RECORD(void)
{
    unsigned int block;

    block=POOL_ALLOC(&LABEL_POOL_SEG,GOTO_RECSIZE);
    RTL_MEMSET(MK_FP(LABEL_POOL_SEG,block),0,GOTO_RECSIZE);
    LABEL_W(block,GOTO_NEXT)=PENDING_GOTO_LIST;
    PENDING_GOTO_LIST=block;
    return block;
}

extern unsigned int  CODE_SEGMENT_ID;
extern unsigned int far pascal DEFINE_FAR_SEGMENT(void);

/* ---- PREPARE_SYMBOL (ovr098:095B) ---- */
struct X02CTypeRecord { unsigned int head,value,extra,type,flags; };

/* PREPARE_SYMBOL: returns the storage record of symbol (cached in SYM_STORAGE), making
   it the first time. A member alias uses its union object's record. The segment word
   is CODE_SEGMENT_ID for near functions, 0xFFFF for far functions and externals that
   need it, a new far segment for far data, DATA_SEGMENT_ID for initialized data and
   BSS_SEGMENT_ID otherwise. The flag word gets 4 (near) or 0x10 (far), const 1,
   volatile 2 and flag 0x40 from the symbol. Autos and parameters (classes 5, 6) go to
   STORAGE_POOL_SEG with bit 0 set in the returned offset; others to CSYM_POOL_SEG.
   1.01: the head word is cleared before the memset (mov word [bp-0Eh],0); a far array
   gets 0xFFFF but falls through to the data-segment choice that overwrites it (2.0
   breaks out); the intrinsic number is taken for any symbol with inline kind 3 (no
   function test); no 0x200 flag for functions. */
unsigned int far pascal PREPARE_SYMBOL(register unsigned int symbol)
{
    unsigned char flags;
    int kind;
    struct X02CTypeRecord record;
    unsigned int type;

    if ((SYM_B(symbol,SYM_STORAGE_CLASS)>>3)==SC_MEMBER_ALIAS) return PREPARE_SYMBOL(SYM_W(symbol,SYM_ALIAS_OBJECT));
    if (SYM_W(symbol,SYM_STORAGE)!=0) return SYM_W(symbol,SYM_STORAGE);
    type=SYM_W(symbol,SYM_TYPE);
    flags=SYM_B(symbol,SYM_FLAGS);
    kind=SYM_B(symbol,SYM_STORAGE_CLASS)>>3;
    record.head=0;
    RTL_MEMSET((void far *)&record,0,10);
    if (TYPE_W(type,TYPE_KIND)==TK_FUNCTION)
        record.value=flags&SYF_FAR ? 0xFFFF : CODE_SEGMENT_ID;
    else switch (kind) {
    case SC_EXTERN:
        if ((flags&SYF_FAR) || DATA_BSS_GROUPS_DIFFER) {
            record.value=0xFFFF;
            break;
        }
        /* fall through */
    case SC_GLOBAL:
    case SC_STATIC:
    case SC_LOCAL_STATIC:
        if (TYPE_W(type,TYPE_KIND)==TK_ARRAY && (TYPE_B(type,TYPE_ATTRS)&TA_FAR_ARRAY))
            record.value=0xFFFF;
        if (flags&SYF_FAR) record.value=DEFINE_FAR_SEGMENT();
        else record.value=flags&SYF_DEFINED ? DATA_SEGMENT_ID : BSS_SEGMENT_ID;
        break;
    default:
        record.value=BSS_SEGMENT_ID;
    }
    record.extra=(SYM_B(symbol,SYM_INLINE_ACCESS)&3)==3 ? SYM_W(symbol,SYM_INTRINSIC_NUM) : 0;
    record.type=symbol;
    record.flags=(flags&SYF_PASCAL)|(flags&SYF_FAR ? 0x10 : 4);
    if (TYPE_B(type,TYPE_ATTRS)&TA_CONST) record.flags|=1;
    if (TYPE_B(type,TYPE_ATTRS)&TA_VOLATILE) record.flags|=2;
    /* Each branch has its own `copy` (one shared stack slot); the block locals
       keep BC from merging the two struct-copy tails, as in the original. */
    if (kind==SC_AUTO || kind==SC_PARAM) {
        unsigned int copy;

        copy=POOL_ALLOC(&STORAGE_POOL_SEG,PSTOR_RECSIZE);
        SYM_W(symbol,SYM_STORAGE)=copy|1;
        *(struct X02CTypeRecord far *)MK_FP(STORAGE_POOL_SEG,copy)=record;
    } else {
        unsigned int copy;

        copy=POOL_ALLOC(&CSYM_POOL_SEG,CSYM_PREP_RECSIZE);
        STORAGE_RECORD_COUNT++;
        SYM_W(symbol,SYM_STORAGE)=copy;
        *(struct X02CTypeRecord far *)MK_FP(CSYM_POOL_SEG,copy)=record;
    }
    return SYM_W(symbol,SYM_STORAGE);
}

/* ---- GET_PREPARED_FLAGS (ovr098:0B28) ---- */

/* GET_PREPARED_FLAGS, SET_PREPARED_FLAGS, GET_PREPARED_SYMBOL, CLEAR_PREPARED_FLAGS:
   read or change the flag word or the symbol of a prepared storage record in either
   pool (bit 0 of record selects STORAGE_POOL_SEG). */
unsigned int far pascal GET_PREPARED_FLAGS(unsigned int record)
{
    if (record&1) return PSTOR_W(record&~1,PSTOR_FLAGS);
    return CSYM_W(record,CSYM_PREP_FLAGS);
}

/* ---- SET_PREPARED_FLAGS (ovr098:0B52) ---- */
/* SET_PREPARED_FLAGS: ORs bits into the flag word of a prepared storage record. */
void far pascal SET_PREPARED_FLAGS(unsigned int record,unsigned int bits)
{
    if (record&1) PSTOR_W(record&~1,PSTOR_FLAGS)|=bits;
    else CSYM_W(record,CSYM_PREP_FLAGS)|=bits;
}

/* ---- GET_PREPARED_SYMBOL (ovr098:0B82) ---- */
/* GET_PREPARED_SYMBOL: returns the symbol a prepared storage record belongs to. */
unsigned int far pascal GET_PREPARED_SYMBOL(unsigned int record)
{
    if (record&1) return PSTOR_W(record&~1,PSTOR_SYMBOL);
    return CSYM_W(record,CSYM_PREP_SYMBOL);
}

/* ---- CLEAR_PREPARED_FLAGS (ovr098:0BAC) ---- */
/* CLEAR_PREPARED_FLAGS: clears bits in the flag word of a prepared storage record. */
void far pascal CLEAR_PREPARED_FLAGS(unsigned int record,unsigned int bits)
{
    if (record&1) PSTOR_W(record&~1,PSTOR_FLAGS)&=~bits;
    else CSYM_W(record,CSYM_PREP_FLAGS)&=~bits;
}

/* ---- SET_PREPARED_SYMBOL_FLAGS (ovr098:0BE0) ---- */

/* SET_PREPARED_SYMBOL_FLAGS / C56_NAME_FLAGS: set or read the SYM_FLAGS byte of the
   symbol a prepared record belongs to. */
void far pascal SET_PREPARED_SYMBOL_FLAGS(unsigned int record,unsigned char bits)
{
    unsigned char far *flags;

    /* 1.01: a far pointer local ([bp-4]); the byte is read through the registers just
       stored (mov bx,ax; mov es,dx) and written back through les bx,[bp-4]. */
    *flags=*(flags=&SYM_B(GET_PREPARED_SYMBOL(record),SYM_FLAGS))|bits;
}

/* ---- C56_NAME_FLAGS (ovr098:0C10) ---- */
/* C56_NAME_FLAGS: returns the SYM_FLAGS byte of the symbol a prepared record belongs to. */
unsigned int far pascal C56_NAME_FLAGS(unsigned int record)
{
    return SYM_B(GET_PREPARED_SYMBOL(record),SYM_FLAGS);
}

extern unsigned int far pascal POOL_ALLOC_REUSE(unsigned int far *,unsigned int);

/* ---- LIST_CONS (ovr098:0C2A) ---- */
/* LIST_CONS: a new CONS cell (next, value); LIST_CELL_FREE frees one. LIST_CONS_ALT
   makes the same kind of cell in LIST_CELL_POOL_SEG (the LCELL pool). */
unsigned int far pascal LIST_CONS(unsigned int next,unsigned int value)
{
    unsigned int cell;

    cell=POOL_ALLOC_REUSE(&CONS_CELL_POOL_SEG,CONS_RECSIZE);
    CONS_W(cell,CONS_NEXT)=next;
    CONS_W(cell,CONS_VALUE)=value;
    return cell;
}

extern void far pascal POOL_FREE_ITEM(unsigned int far *,unsigned int);

/* ---- LIST_CELL_FREE (ovr098:0C56) ---- */
/* LIST_CELL_FREE: returns a CONS cell to CONS_CELL_POOL_SEG (despite the name, not the LCELL pool). */
void far pascal LIST_CELL_FREE(unsigned int cell)
{
    POOL_FREE_ITEM(&CONS_CELL_POOL_SEG,cell);
}

/* ---- LIST_CONS_ALT (ovr098:0C6A) ---- */
/* LIST_CONS_ALT: a new LCELL cell (next, value) in LIST_CELL_POOL_SEG. */
unsigned int far pascal LIST_CONS_ALT(unsigned int next,unsigned int value)
{
    unsigned int cell;

    cell=POOL_ALLOC_REUSE(&LIST_CELL_POOL_SEG,LCELL_RECSIZE);
    LCELL_W(cell,LCELL_NEXT)=next;
    LCELL_W(cell,LCELL_VALUE)=value;
    return cell;
}

/* ---- C0MARK (ovr098:0C96) ---- */

/* C0MARK: records the current SCOPE_LINK10_MARK (and, with both, TYPE_POOL_LENGTH) in
   every open block scope, so closing them does not throw away records made now
   (probably records that must outlive the function, such as types of statics). */
void far pascal C0MARK(unsigned char both)
{
    unsigned int scope;

    scope=CURRENT_SCOPE;
    while (scope!=GLOBAL_SCOPE) {
        SCOPE_W(scope,SCOPE_SAVED_LINK10_MARK)=SCOPE_LINK10_MARK;
        if (both) SCOPE_W(scope,SCOPE_SAVED_TYPE_LENGTH)=TYPE_POOL_LENGTH;
        scope=SCOPE_W(scope,SCOPE_PARENT);
    }
}

/* ---- ALLOC_FORMAL_RECORD (ovr098:0CCA) ---- */

/* ALLOC_FORMAL_RECORD: a zeroed 10-byte formal parameter (FORMAL) record. */
unsigned int far pascal ALLOC_FORMAL_RECORD(void)
{
    unsigned int record;

    record=POOL_ALLOC(&FORMAL_POOL_SEG,FORMAL_RECSIZE);
    RTL_MEMSET(MK_FP(FORMAL_POOL_SEG,record),0,FORMAL_RECSIZE);
    return record;
}
