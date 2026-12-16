/* target: ovr066_C13UNIT */
/* opts: -mm -G- -O -Z -p -Y -a */
/* Role: C++ classes: end-of-file processing: static initializer and destructor functions,
   virtual tables (with this-adjust thunks), pending inline and deferred definitions. Entry
   points: FLUSH_PENDING_INITIALIZERS, PROCESS_DEFERRED_DECLS. Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: what the C++ compiler still has to emit when the source file has been
   read. PROCESS_DEFERRED_DECLS is the driver, run once at the end of the file (only
   while code generation is on). It
   - compiles the functions queued on PENDING_DEFINITION_LIST (QUEUE_DEFERRED_SYMBOL):
     out-of-line copies of inline functions and the bodies of compiler-declared special
     members (C13DECLARATIONS, C13INITIALIZE);
   - builds the static constructor function _STCON_ from the initializations queued on
     FILE_INIT_EXPR_QUEUE (C13PENDING) and the static destructor function _STDES_ from
     TEMP_DESTRUCTOR_LIST (C13VALUES), registered in the start-up and exit tables;
   - emits the virtual tables of the classes on VTABLE_CLASS_LIST (C13CLASSES), and
     repeats until no new function was queued (emitting a table can queue functions);
   - writes the initial data of temporaries left on PENDING_INIT_LIST
     (FLUSH_PENDING_INITIALIZERS, also called from elsewhere).
   Virtual tables: one table symbol per class (TAG_VTABLE_SYMBOL) holds the parts for
   the class and for each base subobject that needs its own pointer, in the order
   BUILD_VPTR_INITS in CPPCTOR.C assumes. For each part C13INHERITED collects the
   virtual functions by slot (sorted 6-byte records key/symbol/offset, made by C13SLOT),
   C13OVERRIDE and C13PATH find the final overrider of each slot along the derivation
   path, and C13EMIT writes the entries: the function's address,
   NEAR/FAR_PURE_ERROR_SYMBOL for a pure virtual function (SYM_FUNC_FLAGS 0x20), or a
   this-adjusting thunk (C13BIND, emitted by C13BINDINGS) when the overrider lives at
   another offset. Path records (BASE_PATH_POOL_SEG, 8 bytes: 0 parent, 2 child, 4 class
   type, 6 offset) form the chain from the complete class down to the subobject being
   filled.
   1.01: the slot table is a local array of C13BUILD (128 records, `sub sp,306h`) passed
   down as a far pointer, not the C13_ORDER_BANK pool; there are no DDVT functions (no
   C13SPECIAL header, no function flag 0x100 test), no C13BASE, and thunks always go to
   segments of their own (C13LABEL does not test VTABLE_MODE).
   VTABLE_MODE is tested here like a virtual table mode, not a CPU: 1 (CPU_LEVEL_1_FLAG)
   emits no tables, 2 (CPU_IS_286) emits every table, 3 puts tables in segments of their
   own named after the mangled name; probably the -V option (external, public, smart
   virtual tables).
   Raw offsets through local macros (1.01's records, FIELDS.H): SW(n,0) SYM_OWNER_CLASS,
   SW(n,2) SYM_NAME, SW(n,4) SYM_TYPE, SB(n,6) SYM_FLAGS (1 defined, 4 used, 0x10 member,
   0x80 far), SB(n,7) SYM_STORAGE_CLASS, SB(n,10) SYM_FUNC_FLAGS, SB(n,11)
   SYM_INLINE_ACCESS, SW(n,14) SYM_FUNC_KIND, SW(n,18) SYM_NEXT_OVERLOAD, SW(n,20)
   SYM_VIRTUAL_INDEX; TW(n,2) TYPE_KIND, TB(n,4) TYPE_ATTRS, TW(n,8) TYPE_TARGET,
   TB(n,13) TYPE_FUNC_FLAGS; the class body is in the type record itself: TW(n,8)
   TAG_MEMBERS, TW(n,20) TAG_BASES, TW(n,24) TAG_VTABLE_SIZE, TW(n,26) TAG_VTABLE_SYMBOL;
   MW(n,0) MEMB_NEXT, MB(n,4) MEMB_FLAGS, MW(n,6) MEMB_VALUE, MW(n,8) MEMB_TYPE;
   PW/PB(n,0/2/4/7/8) BASE_NEXT, BASE_TYPE, BASE_OFFSET, BASE_VIRTUAL, BASE_USED; QW(n,10)/
   QW(n,12) the link and tree words of a packed-expression record; DW CONS cells;
   FW(n,0/2/4) the PENDING_INIT_LIST record (next, symbol, packed tree). */
#include <dos.h>
#include "CPPFINAL.H"
#include "POOL.H"
#include "SYMKIND.H"
#include "TOKEN.H"
#include "POOL.H"
#include "FIELDS.H"

#define BW(n,o) AT_W(C13_BIND_BANK.segment,(unsigned int)(n)+(o))

/* 0000: construct a transient symbol from the actual FAR name. */
/* C13NEW: declares a static function void name(void) (one of the start-up and exit
   functions), marks it defined and used, opens its body with no source position and
   returns its prepared storage record. */
static unsigned int near pascal C13NEW(char far *name)
{
    register unsigned int symbol;
    symbol=DECLARE_GLOBAL_SYMBOL(name,VOID_NOARG_FUNC_TYPE,0,0);
    SYM_B(symbol,SYM_STORAGE_CLASS)=(SYM_B(symbol,SYM_STORAGE_CLASS)&7)|0x18;
    SYM_B(symbol,SYM_FLAGS)|=5;
    SYM_B(symbol,SYM_FUNC_FLAGS)|=SYMF_ADDRESS_TAKEN;   /* 1.01: SYM_FUNC_FLAGS is a byte (or al,8) */
    CURRENT_TOKEN_FILE=0;
    CURRENT_TOKEN_LINE=0;
    CURRENT_SOURCE_FILE=0;
    FUNCTION_DEF_LINE=0;
    /* 1.01: FUNCTION_DEF_POSITION is one long (5D1Eh then 5D20h); 2.0 clears the high
       word (FUNC_START_CLEARED_WORD) first */
    FUNCTION_DEF_POSITION=0;
    BEGIN_FUNCTION_BODY(symbol,VOID_NOARG_FUNC_TYPE);
    return PREPARE_SYMBOL(symbol);
}

/* 006F: reverse link10, then emit each saved expression. */
/* C13PENDING: builds _STCON_, the function that runs the file's static
   initializations, from the packed-expression list head (newest first, so it is
   reversed into source order first). Registered as a start-up entry with priority
   0x20. Nothing is made when the list is empty. */
static void near pascal C13PENDING(unsigned int head)
{
    register unsigned int reversed;
    register unsigned int node;
    reversed=0;
    while(head) {
        node=head;
        head=PEXPR_W(node,PEXPR_LEFT);
        PEXPR_W(node,PEXPR_LEFT)=reversed;
        reversed=node;
    }
    STARTUP_BODY_ACTIVE=1;
    if(reversed) {
        CODE_SEGMENT_ID=DEFAULT_CODE_SEGMENT_ID;
        ADD_STARTUP_ENTRY(C13NEW(STR__STCON_),0x20);
        while(reversed) {
            APPEND_ANALYZED_EXPRESSION(UNPACK_EXPR_TREE(PEXPR_W(reversed,PEXPR_RIGHT)));
            reversed=PEXPR_W(reversed,PEXPR_LEFT);
        }
        END_FUNCTION_BODY();
        STARTUP_BODY_ACTIVE=0;
    }
}

/* 00E6: same producer, with the separate link0/value4 node arena. */
/* C13VALUES: builds _STDES_, the exit function that destroys the file's static
   objects, from the TDTOR list node (newest first, so destruction runs in reverse
   order of construction). */
static void near pascal C13VALUES(register unsigned int node)
{
    if(node) {
        CODE_SEGMENT_ID=DEFAULT_CODE_SEGMENT_ID;
        STARTUP_BODY_ACTIVE=1;
        ADD_EXIT_ENTRY(C13NEW(STR__STDES_),0x20);
        while(node) {
            APPEND_ANALYZED_EXPRESSION(UNPACK_EXPR_TREE(TDTOR_W(node,TDTOR_EXPR)));
            node=TDTOR_W(node,TDTOR_NEXT);
        }
        END_FUNCTION_BODY();
        STARTUP_BODY_ACTIVE=0;
    }
}

/* 013F */
/* C13INITIALIZE: compiles the body of a special member that the compiler declared for
   a class (default or copy constructor, assignment, destructor; see IMPLMEMB.C): the
   expression comes from BUILD_SPECIAL_MEMBER_BODY. A function returning a value gets a
   return statement (node built with token 0x5F): a constructor returns this, an
   assignment returns *this (the dereferenced expression). Warnings are suppressed. */
static void near pascal C13INITIALIZE(register unsigned int symbol)
{
    unsigned int result_type;
    unsigned char member;
    register unsigned int expression;
    ++SUPPRESS_WARNINGS_DEPTH;
    member=SYM_W(symbol,SYM_FUNC_KIND)==FK_CTOR;   /* 1.01: SYM_FUNC_KIND at 0Eh */
    CURRENT_SOURCE_FILE=0;
    FUNCTION_DEF_LINE=0;
    FUNCTION_DEF_POSITION=0;   /* 1.01: one long, as in C13NEW */
    if(SYM_B(symbol,SYM_FLAGS)&SYF_MEMBER)
        CURRENT_CLASS_TYPE=SYM_W(SYM_W(symbol,SYM_OWNER_CLASS),SYM_TYPE);
    BEGIN_FUNCTION_BODY(symbol,SYM_W(symbol,SYM_TYPE));
    CTOR_THIS_SYMBOL=LOOKUP_NAME(THIS_NAME);
    result_type=TYPE_W(CURRENT_FUNCTION_TYPE,TYPE_TARGET);   /* 1.01: TYPE_TARGET at 8 */
    expression=BUILD_SPECIAL_MEMBER_BODY(symbol);
    if(result_type==VOID_TYPE)
        APPEND_ANALYZED_EXPRESSION(expression);
    else {
        if(member)
            expression=JOIN_COMMA_EXPR(expression,BUILD_THIS_NODE(CTOR_THIS_SYMBOL));
        else
            expression=MAKE_UNARY_NODE(TOK_STAR,expression);
        expression=MAKE_BINARY_NODE(TOK_RETURN,0,expression);
        EXPR_W(expression,EXPR_TYPE)=result_type;
        /* 1.01: the return node goes in as built: no ANALYZE_AND_DECAY or
           SIMPLIFY_EXPRESSION calls */
        APPEND_RETURN_JUMP_BLOCK(expression,NO_SOURCE_LOCATION);
    }
    END_FUNCTION_BODY();
    CURRENT_CLASS_TYPE=0;
    --SUPPRESS_WARNINGS_DEPTH;
}

/* 0251: declaration initialization followed by the reverse-loop
   initialization models the two actual producer operations at0257/025B. */
/* C13DECLARATIONS: empties PENDING_DEFINITION_LIST in the order the functions were
   queued, compiling each: a recorded inline body (inline kind 1) with
   COMPILE_INLINE_BODY, otherwise a special member with C13INITIALIZE. The first
   assignment of reversed is overwritten at once; both stores are kept as in the
   original (see the note above). */
static void near pascal C13DECLARATIONS(void)
{
    register unsigned int reversed=PENDING_DEFINITION_LIST;
    register unsigned int node;
    for(reversed=0;PENDING_DEFINITION_LIST;) {
        node=PENDING_DEFINITION_LIST;
        PENDING_DEFINITION_LIST=CONS_W(PENDING_DEFINITION_LIST,CONS_NEXT);
        CONS_W(node,CONS_NEXT)=reversed;
        reversed=node;
    }
    ++SUPPRESS_WARNINGS_DEPTH;
    while(reversed) {
        if(NO_ERRORS_YET) {
            if((SYM_B(CONS_W(reversed,CONS_VALUE),SYM_INLINE_ACCESS)&3)==1)   /* 1.01: SYM_INLINE_ACCESS at 0Bh */
                COMPILE_INLINE_BODY(CONS_W(reversed,CONS_VALUE),1);
            else
                C13INITIALIZE(CONS_W(reversed,CONS_VALUE));
        }
        node=reversed;
        reversed=CONS_W(reversed,CONS_NEXT);
        LIST_CELL_FREE(node);
    }
    --SUPPRESS_WARNINGS_DEPTH;
}

/* 02DD: actual public BYTE flag occupies one Pascal WORD argument. */
/* FLUSH_PENDING_INITIALIZERS: writes the initial data of each temporary on
   PENDING_INIT_LIST (queued by MAKE_INITIALIZED_TEMP and LOWEREXP.C) into its
   symbol's segment and removes it from the list. With partial set only symbols of
   storage class 4 are done (probably those whose storage is ready now); the others
   stay queued. */
void far pascal FLUSH_PENDING_INITIALIZERS(unsigned char partial)
{
    /* 1.01: previous on the stack, expression in DI */
    register unsigned int node=PENDING_INIT_LIST;
    unsigned int previous=0;
    unsigned int saved;
    register unsigned int expression;
    for(previous=0,node=PENDING_INIT_LIST;node;node=MINIT_W(node,MINIT_NEXT)) {
        if(partial && (SYM_B(MINIT_W(node,MINIT_TARGET),SYM_STORAGE_CLASS)>>3)!=SC_LOCAL_STATIC) {
            previous=node;
            continue;
        }
        saved=SELECT_SYMBOL_STREAM(MINIT_W(node,MINIT_TARGET));
        for(expression=MINIT_W(node,MINIT_EXPR);expression;expression=PEXPR_W(expression,PEXPR_LEFT))
            EMIT_CONST_INIT_VALUE(UNPACK_EXPR_TREE(PEXPR_W(expression,PEXPR_RIGHT)));
        SET_STREAM(saved);
        if(!previous)
            PENDING_INIT_LIST=MINIT_W(node,MINIT_NEXT);
        else
            MINIT_W(previous,MINIT_NEXT)=MINIT_W(node,MINIT_NEXT);
    }
}

/* 0397: allocate the genuine six-byte binding record. */
/* C13BIND: makes the thunk symbol for a virtual table entry that must adjust this by
   offset before jumping to function symbol: a temporary symbol (far when the function
   is far), recorded with offset and function in a 6-byte entry of C13_BIND_BANK for
   C13BINDINGS. The function is queued (QUEUE_DEFERRED_SYMBOL) since its address is
   now needed. */
static unsigned int near pascal C13BIND(unsigned int offset,unsigned int symbol)
{
    unsigned int prepared;
    register unsigned int binding;   /* 1.01: binding in SI, entry in DI */
    register unsigned int entry;
    binding=CREATE_TEMP_SYMBOL(INT_TYPE,1);
    prepared=PREPARE_SYMBOL(binding);
    SET_SYMBOL_SEGMENT_HOOK(prepared,0xFFFF);
    if(TYPE_B(SYM_W(symbol,SYM_TYPE),TYPE_FUNC_FLAGS)&FF_FAR) {   /* 1.01: TYPE_FUNC_FLAGS at 0Dh */
        SYM_B(binding,SYM_FLAGS)|=SYF_FAR;
        CLEAR_PREPARED_FLAGS(prepared,4);
        SET_PREPARED_FLAGS(prepared,0x10);
    }
    entry=POOL_ALLOC(&C13_BIND_BANK.segment,VTHUNK_RECSIZE);
    BW(entry,VTHUNK_ADJUST)=offset;
    BW(entry,VTHUNK_FUNCTION)=symbol;
    QUEUE_DEFERRED_SYMBOL(symbol);
    BW(entry,VTHUNK_SYMBOL)=binding;
    return binding;
}

/* 0434: table base is the actual zero offset within ORDER_BANK.segment. */
/* C13EMIT: writes the count+1 entries of the slot table as constant data into the
   current stream; *size gets the bytes written. 1.01: the table is a far pointer
   parameter, and a positive offset is cleared before the entry is looked at. */
static void near pascal C13EMIT(int count,struct C13Slot far *table,
    unsigned int far *size)
{
    unsigned int expression;
    register unsigned int symbol;
    register int index;
    *size=0;
    for(index=0;index<=count;++index) {
        if((int)table[index].offset>0)
            table[index].offset=0;
        symbol=table[index].symbol;
        if(SYM_B(symbol,SYM_FUNC_FLAGS)&SYMF_PURE_VIRTUAL)
            symbol=(TYPE_B(SYM_W(symbol,SYM_TYPE),TYPE_FUNC_FLAGS)&FF_FAR)?FAR_PURE_ERROR_SYMBOL:NEAR_PURE_ERROR_SYMBOL;
        else if(table[index].offset)
            symbol=C13BIND(table[index].offset,symbol);
        expression=BUILD_SYMBOL_EXPR(symbol);
        *size+=(unsigned int)TYPE_SIZE(EXPR_W(expression,EXPR_TYPE));
        EMIT_CONST_INIT_VALUE(expression);
    }
}

/* 04EE: insertion in sorted six-byte records. Native record copy is the
   compiler's genuine FAR structure-assignment runtime at0:0402. */
/* C13SLOT: finds or inserts the slot record with virtual index key in the sorted table
   (binary search over *count+1 records, *count being the last index); a new record is
   cleared and *count grows. Returns the record. 1.01: the table is the caller's array,
   so the record is a far pointer, and the new record's offset is not cleared. */
static struct C13Slot far * near pascal C13SLOT(unsigned int key,
    struct C13Slot far *table,int far *count)
{
    int low;
    struct C13Slot far *position;
    struct C13Slot far *end;
    register int high;
    register int middle;
    high=*count;
    low=0;
    middle=0;
    while(low<=high) {
        middle=(low+high)/2;
        position=table+middle;
        if(position->key==key)
            return position;
        if(position->key>key)
            high=middle-1;
        else
            low=middle+1;
    }
    position=table+(high+1);
    end=table+ ++*count;
    while(end>position) {
        *end=end[-1];
        --end;
    }
    position->key=key;
    position->symbol=0;
    return position;
}

/* 05C8 */
/* C13COLLECT: enters every virtual function of class type into its slot, unless the
   slot already has a function: classes are visited most derived first, so the
   overriding function wins. 1.01: the slot gets the class's offset. */
static void near pascal C13COLLECT(unsigned int type,unsigned int offset,
    int far *count,struct C13Slot far *table)
{
    struct C13Slot far *slot;
    register unsigned int symbol;
    register unsigned int member=TAG_W(type,TAG_MEMBERS);
    for(member=TAG_W(type,TAG_MEMBERS);member;member=MEMBER_W(member,MEMB_NEXT)) {
        if((MEMBER_B(member,MEMB_FLAGS)&MBF_KIND)==MBK_FUNCTION) {
            for(symbol=MEMBER_W(member,MEMB_VALUE);symbol;symbol=SYM_W(symbol,SYM_NEXT_OVERLOAD)) {
                if(SYM_W(symbol,SYM_VIRTUAL_INDEX)>0) {
                    slot=C13SLOT(SYM_W(symbol,SYM_VIRTUAL_INDEX),table,count);
                    if(!slot->symbol) {
                        slot->symbol=symbol;
                        slot->offset=offset;
                    }
                }
            }
        }
    }
}

/* 066B */
/* C13INHERITED: fills the slot table for class type and the chain of bases that
   share its table pointer (BASE_USED); *count is the last slot index, -1 when the class
   has no virtual table. 1.01: offset follows the chain. */
static void near pascal C13INHERITED(register unsigned int type,unsigned int offset,
    int far *count,struct C13Slot far *table)
{
    register unsigned int base;
    *count=-1;
    if(TAG_W(type,TAG_VTABLE_SIZE)>0) {
        while(type) {
            C13COLLECT(type,offset,count,table);
            base=TAG_W(type,TAG_BASES);
            type=0;
            while(base) {
                if(BASE_B(base,BASE_USED)) {
                    type=BASE_W(base,BASE_TYPE);
                    offset=offset+BASE_W(base,BASE_OFFSET);
                }
                base=BASE_W(base,BASE_NEXT);
            }
        }
    }
}

/* 06D4 */
/* C13OVERRIDE: path is the chain of classes from the complete object down to the
   subobject whose table is being filled, which lies at offset. For each slot it
   searches the classes from the top (most derived) down for a function with the same
   name and signature (SAME_SIGNATURE); the first found replaces the slot's function,
   and the slot's offset becomes the difference between that class's offset and the
   subobject's, the this adjustment a thunk must make. */
static void near pascal C13OVERRIDE(unsigned int path,unsigned int offset,int count,
    struct C13Slot far *table)
{
    int index;
    unsigned int name;
    unsigned int type;
    unsigned int member;
    register unsigned int node;
    register unsigned int symbol;
    if(path) {
        for(index=0;index<=count;++index) {
            name=SYM_W(table[index].symbol,SYM_NAME);
            type=SYM_W(table[index].symbol,SYM_TYPE);
            node=path;
            while(BPATH_W(node,BPATH_PARENT))
                node=BPATH_W(node,BPATH_PARENT);
            while(node) {
                member=FIND_MEMBER_BY_NAME(name,BPATH_W(node,BPATH_TYPE));
                for(symbol=MEMBER_W(member,MEMB_VALUE);symbol;symbol=SYM_W(symbol,SYM_NEXT_OVERLOAD)) {
                    if(SAME_SIGNATURE(SYM_W(symbol,SYM_TYPE),type)) {
                        table[index].symbol=symbol;
                        table[index].offset=BPATH_W(node,BPATH_OFFSET)-offset;
                        break;
                    }
                }
                if(symbol)
                    break;
                node=BPATH_W(node,BPATH_CHILD);
            }
        }
    }
}

/* 0921 */
/* C13WALK: emits the table parts of class type (at offset in the complete class)
   and recursively of its non-virtual bases. A base that shares its derived class's
   table pointer (indirect, BASE_USED) emits nothing itself. *size adds up the bytes
   emitted. 1.01: no root or virtual base list; virtual bases are C13VIRTUAL's. */
static void near pascal C13WALK(unsigned int type,unsigned int offset,
    unsigned int parent,unsigned char indirect,struct C13Slot far *table,
    unsigned int far *size)
{
    int count;
    unsigned int emitted;
    register unsigned int base;
    register unsigned int path;
    if(!indirect) {
        C13INHERITED(type,offset,&count,table);
        C13OVERRIDE(parent,offset,count,table);
        C13EMIT(count,table,&emitted);
        *size+=emitted;
    }
    base=TAG_W(type,TAG_BASES);
    if(base) {
        path=POOL_ALLOC_REUSE(&BASE_PATH_POOL_SEG,BPATH_RECSIZE);
        BPATH_W(path,BPATH_PARENT)=parent;
        BPATH_W(path,BPATH_CHILD)=0;
        BPATH_W(path,BPATH_OFFSET)=offset;
        BPATH_W(path,BPATH_TYPE)=type;
        if(parent)
            BPATH_W(parent,BPATH_CHILD)=path;
        while(base) {
            if(!BASE_B(base,BASE_VIRTUAL))
                C13WALK(BASE_W(base,BASE_TYPE),BASE_W(base,BASE_OFFSET)+offset,path,BASE_B(base,BASE_USED),table,size);
            base=BASE_W(base,BASE_NEXT);
        }
        POOL_FREE_ITEM(&BASE_PATH_POOL_SEG,path);
        if(parent)
            BPATH_W(parent,BPATH_CHILD)=0;
    }
}

/* 0835 */
/* C13PATH: for a virtual base target, walks every derivation path from class type
   (at offset) down to it, extending the path chain (parent, linked both ways while
   the walk is inside), and runs C13OVERRIDE for each path that reaches target as a
   virtual base, so overriders declared in any branch that derives from the shared
   virtual base are found. 1.01: the path's offsets are relative to the virtual base
   (C13VIRTUAL starts at minus its offset), so no C13BASE lookup. */
static void near pascal C13PATH(unsigned int type,unsigned int offset,
    unsigned int target,unsigned int parent,int count,struct C13Slot far *table)
{
    register unsigned int path;
    register unsigned int base;
    path=POOL_ALLOC_REUSE(&BASE_PATH_POOL_SEG,BPATH_RECSIZE);
    BPATH_W(path,BPATH_PARENT)=parent;
    BPATH_W(path,BPATH_CHILD)=0;
    BPATH_W(path,BPATH_OFFSET)=offset;
    BPATH_W(path,BPATH_TYPE)=type;
    if(parent)
        BPATH_W(parent,BPATH_CHILD)=path;
    base=TAG_W(type,TAG_BASES);
    while(base) {
        if(BASE_B(base,BASE_VIRTUAL) && BASE_W(base,BASE_TYPE)==target)
            C13OVERRIDE(path,0,count,table);
        else
            C13PATH(BASE_W(base,BASE_TYPE),BASE_W(base,BASE_OFFSET)+offset,target,path,count,table);
        base=BASE_W(base,BASE_NEXT);
    }
    POOL_FREE_ITEM(&BASE_PATH_POOL_SEG,path);
    if(parent)
        BPATH_W(parent,BPATH_CHILD)=0;
}

/* 0A2F */
/* C13VIRTUAL: emits the table part of each virtual base of type. 1.01: each part is
   filled here (C13INHERITED, then C13PATH from type at minus the base's offset) and
   emitted at once, and the list is freed as it is walked. */
static void near pascal C13VIRTUAL(unsigned int type,struct C13Slot far *table,
    unsigned int far *size)
{
    int count;
    unsigned int emitted;
    register unsigned int bases;
    register unsigned int node;
    bases=COLLECT_VBASES(type);
    while(bases) {
        C13INHERITED(BASE_W(bases,BASE_TYPE),0,&count,table);
        C13PATH(type,-BASE_W(bases,BASE_OFFSET),BASE_W(bases,BASE_TYPE),0,count,table);
        C13EMIT(count,table,&emitted);
        *size+=emitted;
        node=bases;
        bases=BASE_W(bases,BASE_NEXT);
        POOL_FREE_ITEM(&BASE_LIST_SEG,node);
    }
}

/* 0A8E */
/* C13LABEL: the code segment for the class's thunks: a new segment named after the
   mangled table symbol plus STR_VSF (far thunks, special set) or STR_VSN (near).
   1.01: always; no VTABLE_MODE test. */
static unsigned int near pascal C13LABEL(unsigned int type,unsigned char special)
{
    char far *name;
    register unsigned int segment;
    segment=DEFAULT_CODE_SEGMENT_ID;
    if(special)
        segment=segment|0x8000;
    name=MANGLE_SYMBOL_NAME(TAG_W(type,TAG_VTABLE_SYMBOL));
    name=STRING_APPEND(name,special?STR_VSF:STR_VSN);
    return DEFINE_SEGMENT_FIXED_ID(OBJ_EXTERN_INDEX++ +0x4000,segment,2,
        BCC_INTERN_STRING(name));
}

/* 0B1A */
/* C13WIDTH: extra stack distance to this for a thunk of function type type: when
   the function returns a class through a hidden pointer (a class with constructors,
   or one whose size is not 1, 2 or 4), KIND_SIZE_TABLE[56] (probably the size of that
   hidden pointer), else 0. */
static int near pascal C13WIDTH(unsigned int type)
{
    register unsigned int result_type;
    register unsigned int width;
    result_type=TYPE_W(type,TYPE_TARGET);
    width=(unsigned int)TYPE_SIZE(result_type);
    if((EXPR_FLAGS[TYPE_W(result_type,TYPE_KIND)]&KF_STRUCT) &&
        ((TYPE_B(result_type,TYPE_ATTRS)&TA_CTOR) || (width!=1 && width!=2 && width!=4)))
        return KIND_SIZE_TABLE[56];   /* 1.01: DS:3581h, KIND_SIZE_TABLE+38h (2.0 [60]) */
    return 0;
}

/* 0B66 */
/* C13BINDINGS: emits each thunk recorded by C13BIND: puts the thunk symbol in a near
   or far thunk segment (C13LABEL, made on first use) and lets
   EMIT_THIS_ADJUST_THUNK_HOOK write code that adds the offset to this and jumps to the
   function. */
static void near pascal C13BINDINGS(unsigned int type)
{
    unsigned int end;
    unsigned int normal_label;   /* 1.01: normal_label on the stack, special_label in DI */
    unsigned int label;
    unsigned int saved;
    unsigned int special;
    register unsigned int position;
    register unsigned int special_label;
    normal_label=0;
    special_label=0;
    end=C13_BIND_BANK.used;
    for(position=0;position<end;position+=VTHUNK_RECSIZE) {
        special=(SYM_B(BW(position,VTHUNK_SYMBOL),SYM_FLAGS)&SYF_FAR)!=0;
        if(special) {
            if(!special_label)
                special_label=C13LABEL(type,1);
            label=special_label;
        } else {
            if(!normal_label)
                normal_label=C13LABEL(type,0);
            label=normal_label;
        }
        SET_SYMBOL_SEGMENT_HOOK(PREPARE_SYMBOL(BW(position,VTHUNK_SYMBOL)),label);
        saved=SELECT_SYMBOL_STREAM(BW(position,VTHUNK_SYMBOL));
        EMIT_THIS_ADJUST_THUNK_HOOK(PREPARE_SYMBOL(BW(position,VTHUNK_FUNCTION)),BW(position,VTHUNK_ADJUST),special,
            C13WIDTH(SYM_W(BW(position,VTHUNK_FUNCTION),SYM_TYPE)));
        SET_STREAM(saved);
    }
}

/* 0E98 */
/* C13BUILD: emits the whole virtual table of class type: in mode 3 gives the table
   symbol its own named segment, selects that stream and writes the parts of the class
   and its non-virtual bases, then those of the virtual bases, and finally the thunks.
   *size gets the table size. 1.01: the slot table is a local array; no far-table
   segment and no DDVT header. */
/* 1.01: type is not declared register (the compiler puts it in DI itself, after the
   register prepared in SI; with `register` on it type takes SI). */
static void near pascal C13BUILD(unsigned int type,
    unsigned int far *size)
{
    unsigned int saved;
    unsigned int symbol;
    unsigned int label;
    struct C13Slot table[128];
    register unsigned int prepared;
    C13_BIND_BANK.limit=0;
    C13_BIND_BANK.used=0;
    if(VTABLE_MODE==3) {
        symbol=TAG_W(type,TAG_VTABLE_SYMBOL);
        prepared=PREPARE_SYMBOL(symbol);
        if(!GET_SYMBOL_SEGMENT_HOOK(prepared)) {   /* 1.01: 0 is unset (2.0 -1) */
            label=DEFINE_SEGMENT_FIXED_ID(OBJ_EXTERN_INDEX+0x4000,DATA_SEGMENT_ID,2,
                BCC_INTERN_STRING(MANGLE_SYMBOL_NAME(symbol)));
            SET_SYMBOL_SEGMENT_HOOK(prepared,label);
            SET_SYMBOL_OFFSET_HOOK(prepared,OBJ_EXTERN_INDEX++);
            SET_PREPARED_FLAGS(prepared,0x100);
        }
    }
    saved=SELECT_SYMBOL_STREAM(TAG_W(type,TAG_VTABLE_SYMBOL));
    *size=0;
    C13WALK(type,0,0,0,table,size);
    C13VIRTUAL(type,table,size);
    SET_STREAM(saved);
    C13BINDINGS(type);
}

/* 0FE1 */
/* C13CLASSES: emits the virtual table of each class on VTABLE_CLASS_LIST whose table
   symbol is used (SYM_FLAGS 4) or always in mode 2 (CPU_IS_286), once (SYM_FLAGS 1
   marks it done), and stores the size in the table symbol's array type. */
static void near pascal C13CLASSES(void)
{
    unsigned int type;
    unsigned int size;
    register unsigned int symbol;
    register unsigned int node;
    for(node=VTABLE_CLASS_LIST;node;node=CONS_W(node,CONS_NEXT)) {
        type=SYM_W(CONS_W(node,CONS_VALUE),SYM_TYPE);
        symbol=TAG_W(type,TAG_VTABLE_SYMBOL);
        if((SYM_B(symbol,SYM_FLAGS)&SYF_USED) || CPU_IS_286) {
            if(!((unsigned int)SYM_B(symbol,SYM_FLAGS)&SYF_DEFINED)) {
                SYM_B(symbol,SYM_FLAGS)|=SYF_DEFINED;
                C13BUILD(type,&size);
                TYPE_UL(SYM_W(symbol,SYM_TYPE),TYPE_ARRAY_COUNT)=size;   /* 1.01: TYPE_ARRAY_COUNT at 0Ah */
            }
        }
    }
}

/* 1072: the genuine public whole-unit driver. */
/* PROCESS_DEFERRED_DECLS: the end-of-file driver (see the overview). Sets up the
   scratch pool C13_BIND_BANK first (1.01: no C13_ORDER_BANK). */
void far pascal PROCESS_DEFERRED_DECLS(void)
{
    LEX_FILE_SERIAL_NODE=0xFFFF;
    if(NO_ERRORS_YET) {
        C13_BIND_BANK.used=C13_BIND_BANK.spare=0;
        C13_BIND_BANK.limit=0;
        POOL_INIT(&C13_BIND_BANK.segment,0);
        ++SUPPRESS_WARNINGS_DEPTH;
        C13DECLARATIONS();
        C13PENDING(FILE_INIT_EXPR_QUEUE);
        C13VALUES(TEMP_DESTRUCTOR_LIST);
        /* Compiling functions and emitting tables can queue more functions:
           repeat until nothing is pending. */
        do {
            C13DECLARATIONS();
            if(!CPU_LEVEL_1_FLAG)
                C13CLASSES();
            FLUSH_PENDING_INITIALIZERS(0);
        } while(PENDING_DEFINITION_LIST);
        --SUPPRESS_WARNINGS_DEPTH;
    }
}
