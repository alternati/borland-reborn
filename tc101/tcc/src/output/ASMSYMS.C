/* target: ovr111_C56UNIT */
/* opts: -mm -G- -O -Z -p -Y -a */
/* Role: assembly text output (-S): end-of-module symbol declarations (EXTRN, PUBLIC, COMM,
   EQU), ?debug hex records and symbol name text. Entry points: DEBUG_NUMBERS, DUMP_ALL,
   C56_EMIT_NAME. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: the C++ front end's twin of ASMEXTRN.C. When BCC writes assembly text (-S,
   or -B for TASM), these write the end-of-module declarations and the symbol spellings,
   reading the C++ symbol records (SYMBOL_POOL_SEG) where ASMEXTRN.C reads the C ones.
   - DEBUG_NUMBERS writes a debug record as "?debug C xx,xx,..." lines (the same code as
     EMIT_HEX_BYTE_LIST).
   - DUMP_ALL walks every prepared storage record (GET_PREPARED_SYMBOL, 10 bytes apart)
     and DUMP_ONE writes extrn, COMM, public, publicdll and equ lines for it; with -v
     DUMP_FINISH then writes the Turbo Debugger header and one "?debug F" line per
     function.
   - C56_EMIT_NAME writes the assembly spelling of a symbol: the mangled name for C++
     names, the upper-case name for pascal ones, "_name" under -u, "d@+n"/"b@+n" for
     static data addressed from the data or BSS base labels.
   The storage class is byte 7 >> 3 of a symbol (SYM_STORAGE_CLASS); as used here: 1
   public, 2 external, 3 defined here, 4 static data at d@/b@, 11 a struct/class tag.
   Prepared-symbol flags (GET_PREPARED_FLAGS): 16 initialized data (passed to the COMM
   writer), 64 pascal name, 128 communal (COMM), 256 written with a leading '@'.
   Symbol offsets used with NW/NB: 0 SYM_NEXT, 2 SYM_NAME, 4 SYM_TYPE, 6 SYM_FLAGS,
   7 SYM_STORAGE_CLASS, 8 SYM_STORAGE, 10 SYM_FUNC_FLAGS, 12 SYM_INLINE_ACCESS, 19
   SYM_NEXT_OVERLOAD. The string name C56_STACK_EQU misleads: it is "\tequ\ts@+"
   (an offset in the string-literal block s@, not the stack). STR_BSS_BASE_LABEL is "b@",
   the BSS base label. */
/* 1.01: ASM_TYPE_NAME_TABLE holds near pointers and starts at kind 1 (DS:558C; 0271
   push ds; push word [bx+558Ah]), as ASMSYMS.H declares it. */
#include "ASMSYMS.H"
#include "SYMKIND.H"
#include "POOL.H"
#include "FIELDS.H"
/* 1.01: the COMM line is written here (2.0 calls EMIT_COMM_DECLARATION): "\t$comm\t"
   (DS:2810), "far," (DS:2818), "near," (DS:281D). */
extern char near C56_COMM[];
extern char near C56_FAR_COMMA[];
extern char near C56_NEAR_COMMA[];
#include "POOL.H"
/* Arena offsets are byte offsets into the original node/type/name records. */
#define PREDICATE_NODE(record) ((struct C56PredicateNode far *)MK_FP(SYMBOL_POOL_SEG,(record)))
/* Name records hold a near pointer to their current string-segment WORD. */
#define NAME_TEXT(record) ((char far *)MK_FP(*((C56Word near *)NAME_W(record,NAME_TEXT_BANK)),NAME_W(record,NAME_TEXT_OFFSET)))

/* Returns nonzero when symbol node gets a C++ mangled name: in C++ mode, a class member
   (flag 16) or a function with C++ linkage (SYM_LINKAGE, offset 17, equal to 1). */
static int near pascal NEEDS_CPP_MANGLING(register unsigned int node)
{
    /* 1.01: the type kind is at offset 2 (0022 cmp word [es:bx+2],12h) and the linkage
       word at 16 (002D cmp word [es:si+10h],1). */
    return CPP_MODE &&
        ((PREDICATE_NODE(node)->flags&16) ||
         (TYPE_W(PREDICATE_NODE(node)->type,TYPE_KIND)==TK_FUNCTION &&
          SYM_W(node,SYM_LINKAGE)==1));
}

/* Writes the current object record buffer (skipping its first byte) as hex values after
   "\t?debug\tC ", 20 per line, continuing with "+\r\n\t?debug\tC ". count is the record
   length; the first byte (the COMENT attribute) is skipped, so count - 1 bytes are
   written. DEBUG_STATE is -1 while writing unless the comment class is E6h. */
void far pascal DEBUG_NUMBERS(int count)
{
    int saved;
    register char near *p;
    register int printed;
    saved=DEBUG_STATE;
    p=OBJ_RECORD_BUFFER()+1;
    if(*p!=(char)0xE6) DEBUG_STATE=-1;
    PUT_CODE_STRING(DEBUG_PREFIX);
start:
    printed=0;
next:
    EMIT_HEX_BYTE(*p);
    ++printed;
    ++p;
    --count;
    if(count<=1) goto suffix;
    if(printed<20) goto next;
    PUT_CODE_STRING(DEBUG_MORE);
    goto start;
suffix:
    PUT_CODE_STRING(DEBUG_SUFFIX);
    DEBUG_STATE=saved;
}

/* Writes the declarations for one symbol of class 1, 2 or 3 that has storage and is used
   (SYM_FLAGS bits 2/4) or communal: "extrn name:type" (or a COMM line with element size
   and count for arrays) for externals; "public name" or "publicdll name" (export flag
   512) for publics, which then fall into the class-3 case; "name equ s@+n" for a
   non-function in segment 0; and, for a defined symbol whose public spelling differs
   from its plain name (pascal name with lower case, or -u on a non-mangled name),
   "public-spelling equ name". The class byte is set to 1 and back to 3 so NAME_HOOK
   writes the two spellings. */
static void near pascal DUMP_ONE(register unsigned int node)
{
    int kind;
    unsigned long count;
    unsigned int type;
    unsigned int flags;
    int state;
    char far *text;
    register unsigned int name;
    state=SYM_B(node,SYM_STORAGE_CLASS)>>3;
    if(state!=SC_EXTERN && state!=SC_GLOBAL && state!=SC_STATIC) return;
    if(SYM_W(node,SYM_STORAGE)==0) return;
    name=PREPARE_SYMBOL(node);
    flags=GET_PREPARED_FLAGS(name);
    if((SYM_B(node,SYM_FLAGS)&6)==0 && !(flags&128)) return;
    /* Storage class: 2 external, 1 public, 3 defined here. */
    switch(SYM_B(node,SYM_STORAGE_CLASS)>>3) {
    case SC_EXTERN:
        type=SYM_W(node,SYM_TYPE);
        if(flags&128) {
            /* 1.01: "\t$comm\tname,far|near,width,count" written here, always in this
               form (no "comm far name:type" for a single scalar); kind at offset 2,
               element type at 8 (01B9, 01AB). */
            PUT_CODE_STRING(C56_COMM);
            NAME_HOOK(name);
            ((C56CharacterWordTransport)PUT_CODE_CHAR)(',');
            if(flags&16)    /* push ds in each arm (0168, 016E) */
                PUT_CODE_STRING(C56_FAR_COMMA);
            else
                PUT_CODE_STRING(C56_NEAR_COMMA);
            count=1;
            while(TYPE_W(type,TYPE_KIND)==TK_ARRAY) {
                count*=TYPE_L(type,TYPE_ARRAY_COUNT);
                type=TYPE_W(type,TYPE_TARGET);
            }
            EMIT_DECIMAL((unsigned int)TYPE_SIZE(type));
            ((C56CharacterWordTransport)PUT_CODE_CHAR)(',');
            if(count>=0x10000L) {
                EMIT_HEX_BYTE((unsigned int)(count>>24));
                EMIT_HEX_BYTE((unsigned int)(count>>16));
                EMIT_HEX_BYTE((unsigned int)(count>>8));
                EMIT_HEX_BYTE((unsigned int)count);
                ((C56CharacterWordTransport)PUT_CODE_CHAR)('H');
            } else EMIT_DECIMAL((unsigned int)count);
        } else {
            PUT_CODE_STRING(C56_EXTERN);
            NAME_HOOK(name);
            ((C56CharacterWordTransport)PUT_CODE_CHAR)(':');
            kind=SYMBOL_ELEMENT_KIND_HOOK(name);
            if(kind==TK_FUNCTION && GET_SYMBOL_SEGMENT_HOOK(name)!=-1)
                PUT_CODE_STRING(C56_NEAR);
            else
                PUT_CODE_STRING(ASM_TYPE_NAME_TABLE[kind-1]);
        }
        PUT_CODE_STRING(DEBUG_SUFFIX);
        break;
    case SC_GLOBAL:
        /* 1.01: no _export, so no "publicdll" (027E push C56_PUBLIC directly). */
        PUT_CODE_STRING(C56_PUBLIC);
        NAME_HOOK(name);
        PUT_CODE_STRING(DEBUG_SUFFIX);
        /* A public declaration may also need the stack-relative definition. */
        /* (Note: C56_STACK_EQU is "\tequ\ts@+": the definition is relative to the
           string-literal block s@, not to the stack. Case 1 falls into case 3 on
           purpose.) */
    case SC_STATIC:
        if(GET_SYMBOL_SEGMENT_HOOK(name)!=0 || TYPE_W(SYM_W(node,SYM_TYPE),TYPE_KIND)==TK_FUNCTION ||
                ((SYM_B(node,SYM_FLAGS)&SYF_COMPILER_MADE)!=0 && !(SYM_B(node,SYM_FLAGS)&SYF_USED))) break;
        NAME_HOOK(name);
        PUT_CODE_STRING(C56_STACK_EQU);
        EMIT_SIGNED_DECIMAL(SYMBOL_INDEX_HOOK(name));
        PUT_CODE_STRING(DEBUG_SUFFIX);
        break;
    }
    if((SYM_B(node,SYM_STORAGE_CLASS)>>3)!=SC_STATIC || GET_SYMBOL_SEGMENT_HOOK(name)==0) return;
    if(flags&64) {
        text=NAME_TEXT(SYM_W(node,SYM_NAME));
        while(*text) {
            if(_CTYPE[(int)*text+1]&8) break;
            ++text;
        }
        if(*text==0) return;
    } else {
        if(OPTION_UNDERSCORES==0 || NEEDS_CPP_MANGLING(node)) return;
    }
    SYM_B(node,SYM_STORAGE_CLASS)=(SYM_B(node,SYM_STORAGE_CLASS)&7)|8;
    NAME_HOOK(name);
    PUT_CODE_STRING(C56_EQU);
    SYM_B(node,SYM_STORAGE_CLASS)=(SYM_B(node,SYM_STORAGE_CLASS)&7)|24;
    NAME_HOOK(name);
    PUT_CODE_STRING(DEBUG_SUFFIX);
}

/* End of module: declarations for every prepared symbol, then the -v debug lines. The
   loop walks the prepared records (10 bytes each, from 10; STORAGE_RECORD_COUNT of
   them). */
void far pascal DUMP_ALL(void)
{
    register unsigned int node;
    register unsigned int i;

    /* 1.01: counts the records (STORAGE_RECORD_COUNT, DS:6046) in DI instead of
       comparing the offset with NODE_COUNT (03C9 mov di,1 ... 03DC cmp di,[6046h]; jbe). */
    node = 0;
    for (node += CSYM_PREP_RECSIZE, i = 1; i <= STORAGE_RECORD_COUNT; i++, node += CSYM_PREP_RECSIZE)
        DUMP_ONE(GET_PREPARED_SYMBOL(node));
    if (OPTION_SOURCE_DEBUG)
        DUMP_FINISH();
}

/* Writes "\t?debug\tF name typeindex flags" for function symbol node, unless its
   prepared flags have 0x100. flags is 18h, or 98h when the function type's calling
   convention byte (offset 11) is 4, for symbols with prepared flag 0x20; else 0. */
static void near pascal DUMP_NODE(register unsigned int node)
{
    unsigned char kind;
    unsigned int name;
    register int flags;

    /* 1.01: name on the stack and flags in DI (0402 mov [bp-4],ax; 040D mov di,ax); the
       calling convention byte at 12 (042B); the debug id read from the type directly
       (0461 push word [es:bx]). */
    name = PREPARE_SYMBOL(node);
    flags = GET_PREPARED_FLAGS(name);
    if (flags & 0x100)
        return;
    kind = 0;
    if (flags & 0x20) {
        kind = TYPE_B(SYM_W(node,SYM_TYPE),TYPE_CALL_CONV) == CC_INTERRUPT ?
               0x98 : 0x18;
    }
    PUT_CODE_STRING(DEBUG_NODE_PREFIX);
    NAME_HOOK(name);
    ((C56CharacterWordTransport)PUT_CODE_CHAR)(32);
    EMIT_DECIMAL(TYPE_W(SYM_W(node,SYM_TYPE),TYPE_DEBUG_ID));
    ((C56CharacterWordTransport)PUT_CODE_CHAR)(32);
    EMIT_DECIMAL(kind);
    PUT_CODE_STRING(DEBUG_SUFFIX);
}

/* Writes "\t?debug\tC EA" + version ("05" in C++, "01" in C) + memory model with the
   -u flag in bit 3, calls DEBUG_HEADER_DONE_HOOK, then walks every name of the name hash
   table (1024 buckets, chains in HASH_CHAIN_LINK_SEG, symbols of each name) and writes a
   ?debug F line for each function (class 3) and, in C++, each overload of it
   (SYM_NEXT_OVERLOAD). For a class tag (class 11) with tag flag 1, member functions
   (member kind 3, not flag 0x80) are walked too and their overloads with inline kind 1
   and function flag 2 are written. */
static void near pascal DUMP_FINISH(void)
{
    int bucket;
    unsigned int chain;
    unsigned int member;
    unsigned int associated;
    register unsigned int node;
    register unsigned int head;
    PUT_CODE_STRING(DEBUG_PREFIX);
    EMIT_HEX_BYTE(234);
    PUT_CODE_STRING(CPP_MODE?C56_VERSION_EXTENDED:C56_VERSION_BASE);
    EMIT_HEX_BYTE((signed char)OPTION_MEMORY_MODEL|((int)(signed char)OPTION_UNDERSCORES<<3));
    PUT_CODE_STRING(DEBUG_SUFFIX);
    DEBUG_HEADER_DONE_HOOK();
    for(bucket=0;bucket<1024;++bucket) {
        for(chain=NAME_HASH_TABLE[bucket];chain;chain=HLINK_W(chain,HLINK_NEXT)) {
            for(head=NAME_W(chain,NAME_SYMBOLS);head;head=SYM_W(head,SYM_NEXT)) {
                node=head;
                do {
                    switch(SYM_B(node,SYM_STORAGE_CLASS)>>3) {
                    /* 1.01: the type kind at offset 2; the tag body is the type
                       record itself (class flags byte at 20h, members at 8); the
                       symbol's inline kind at 11, function flags tested as a byte,
                       next overload at 18 (0534, 0575, 058B, 05C1, 05CF, 05E3). */
                    case SC_STATIC:
                        if(TYPE_W(SYM_W(node,SYM_TYPE),TYPE_KIND)==TK_FUNCTION) DUMP_NODE(node);
                        break;
                    case SC_TAG:
                        if(CPP_MODE && (EXPR_FLAGS[TYPE_W(SYM_W(node,SYM_TYPE),TYPE_KIND)]&KF_STRUCT) &&
                                (TYPE_B(SYM_W(node,SYM_TYPE),TAG_CLASS_FLAGS)&1)) {
                            for(member=TAG_W(SYM_W(node,SYM_TYPE),TAG_MEMBERS);member;member=MEMBER_W(member,MEMB_NEXT)) {
                                if((MEMBER_B(member,MEMB_FLAGS)&MBF_KIND)!=MBK_FUNCTION || (MEMBER_B(member,MEMB_FLAGS)&128)!=0) continue;
                                for(associated=MEMBER_W(member,MEMB_VALUE);associated;associated=SYM_W(associated,SYM_NEXT_OVERLOAD)) {
                                    if((SYM_B(associated,SYM_INLINE_ACCESS)&3)==1 && (SYM_B(associated,SYM_FUNC_FLAGS)&2))
                                        DUMP_NODE(associated);
                                }
                            }
                        }
                        break;
                    }
                } while(CPP_MODE && TYPE_W(SYM_W(node,SYM_TYPE),TYPE_KIND)==TK_FUNCTION && ((node=SYM_W(node,SYM_NEXT_OVERLOAD))!=0));
            }
        }
    }
}

/* Writes the assembly spelling of prepared symbol name (see the overview). Class 3 is
   written as is (after an optional '@'); class 4 as "d@+n", "b@+n", or with "w+" for
   kinds above 2; a pascal name (C56_NAME_FLAGS 64) in upper case; else '_' is added
   under -u unless the name is mangled. */
void far pascal C56_EMIT_NAME(unsigned int name)
{
    char far *text;
    int special;
    register unsigned int node;
    node=GET_PREPARED_SYMBOL(name);
    special=NEEDS_CPP_MANGLING(node);
    if(special)
        text=MANGLE_SYMBOL_NAME(node);
    else
        text=STRING_COPY(BCC_DEBUG_NAME,NAME_TEXT(SYM_W(node,SYM_NAME)));
    if(GET_PREPARED_FLAGS(name)&256) ((C56CharacterWordTransport)PUT_CODE_CHAR)('@');
    if((SYM_B(node,SYM_STORAGE_CLASS)>>3)==SC_STATIC) goto output;
    if((SYM_B(node,SYM_STORAGE_CLASS)>>3)==SC_LOCAL_STATIC) {
        if(GET_SYMBOL_SEGMENT_HOOK(name)==DATA_SEGMENT_ID)
            PUT_CODE_STRING(C56_DATA_MARK);
        else
            PUT_CODE_STRING(STR_BSS_BASE_LABEL);
        if(SYMBOL_ELEMENT_KIND_HOOK(name)<=TK_UCHAR)
            PUT_CODE_STRING(C56_PLUS);
        else
            PUT_CODE_STRING(C56_WORD_MARK);
        EMIT_DECIMAL(SYMBOL_INDEX_HOOK(name));
        return;
    }
    if(C56_NAME_FLAGS(name)&SYF_PASCAL) {
        while(*text) {
            ((C56CharacterWordTransport)PUT_CODE_CHAR)(RTL_TOUPPER((int)*text));
            ++text;
        }
        return;
    }
    if(!special && OPTION_UNDERSCORES) ((C56CharacterWordTransport)PUT_CODE_CHAR)('_');
output:
    PUT_CODE_STRING(text);
}
