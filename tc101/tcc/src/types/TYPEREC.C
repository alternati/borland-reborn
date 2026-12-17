/* target: ovr133_C111UNIT */
/* Role: types: builds array, function, pointer and struct type records, type sizes,
   alignment, flags and compatibility, and reserves array storage. Entry points:
   KIND_TIMES_10, NEW_ARRAY_TYPE, MAKE_ENUM_TYPE, NEW_FUNCTION_TYPE, NEW_POINTER_TYPE,
   NEW_STRUCT_TYPE, SIZE_OF_TYPE_CHECKED, TYPE_RECORDS_COMPATIBLE (+12 more). Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: the C-mode type records and the storage of huge arrays. In C mode (not C++)
   types are 12-byte TYPE_POOL records in the "C layout" (FIELDS.H fields TYPE_C_*), a
   different shape from the C++ records that types/TYPESIZE.C works on (see
   docs/FINDINGS.md, "Two record layouts for types"). Byte 0 is always the kind (TK_*). By
   kind the other words mean:
     array: +4 element count (long), +8 element type (TYPE_C_ELEMENT), +0Ah huge flag;
     pointer: +4 pointed-to type, +6 based-pointer base name (0 if none), +8 qualifier byte,
     +9 near-pointer segment mode;
     function: +4 return type, +6 parameter list (C_PARAM_POOL_SEG records, CPARM_*), +8
     calling convention, +9 flags (1 far, 8 no prototype);
     struct/union (both TK_STRUCT): +4 size in bytes, +6 members, +8 tag symbol, +0Ah kind
     byte (1 struct, 2 union);
     enum: +4 size (2), +6 a word set by the caller (0 when created).
   The constructors are called by the C declaration parser (parser/CDECL.C, CDECLR.C) and
   the expression parser (string literal arrays). The rest of the file sizes types
   (SIZE_OF_TYPE_CHECKED, reached through SIZE_OF_TYPE_CHECKED_HOOK), compares them
   (TYPE_RECORDS_COMPATIBLE), and reserves storage for arrays larger than 64K, which must be
   split over several far segments (ARRAY_DATA_LENGTH and the RESERVE_* functions, which
   emit through the back-end hooks STREAM_HOOK, RESERVE_BYTES_HOOK and
   DEFINE_SYMBOL_HERE_HOOK). KIND_INFO_TABLE has a 4-byte row per kind: byte 2 is the
   alignment, byte 3 the size (the same byte TYPESIZE.C reads as KIND_SIZE_TABLE).
   BCC_INTEGER_COERCE is a copy of CODE_MASK in expr/TRUNCVAL.C. */
/* The whole of overlay ovr133 (2818 bytes). */
/* opts: -mm -G -O -Z -p -Y -a -y */
/* 1.01: built with -a, so the record's words are word-aligned; 2.0's record is packed into
   10 bytes. */
#include <dos.h>
#include "RTL.H"
#include "DATA.H"
#include "MSG.H"
#include "POOL.H"
#include "OVL.H"
#include "SYMKIND.H"
#include "POOL.H"
#include "FIELDS.H"

/* KIND_TIMES_10: kind times 12 in 1.01, 10 in 2.0: the C type record's size, so probably
   the offset of a kind's basic type record. */
/* ---- KIND_TIMES_10 (ovr133:0000) ---- */
int far pascal KIND_TIMES_10(unsigned char kind)
{
    return kind*12;   /* 1.01: the 12-byte record */
}

/* NEW_ARRAY_TYPE: makes a new (unshared) C array type of "extent" elements of "type". flag
   nonzero marks a huge array, which may be up to 16M bytes; others must fit in 64K, else
   MSG_ARRAY_SIZE_TOO_LARGE is reported (the type is still built). */
extern unsigned int (far pascal *SIZE_OF_TYPE_CHECKED_HOOK)(unsigned int);
extern unsigned int far pascal POOL_ALLOC_REUSE(unsigned int far *,unsigned int);

/* ---- NEW_ARRAY_TYPE (ovr133:0011) ---- */
unsigned int far pascal NEW_ARRAY_TYPE(long extent,unsigned int type,unsigned int flag)   /* new array type of extent elements */
{
    long size;
    register unsigned int node;
    /* 1.01: no register copy of type (TCC.EXE pushes [bp+8] and stores it again from the
       stack) */
    size=SIZE_OF_TYPE_CHECKED_HOOK(type);
    if(flag) {
        /* 1.01: TCC.EXE has both REPORT_ERROR calls: -y on the opts line (a line-number
           op) keeps them apart (2.0 had child=child, a register copy 1.01 does not have) */
        if(size*extent>0xFFFFFFL) REPORT_ERROR(MSG_ARRAY_SIZE_TOO_LARGE);
    } else {
        if(size*extent>0xFFFFL) REPORT_ERROR(MSG_ARRAY_SIZE_TOO_LARGE);
    }
    node=POOL_ALLOC_REUSE(&TYPE_POOL,TYPE_C_RECSIZE);   /* 1.01: 12-byte record */
    RTL_MEMSET(MK_FP(TYPE_POOL,node),0,TYPE_C_RECSIZE);
    _ES=TYPE_POOL;
    ES_B(node,TYPE_C_KIND)=TK_ARRAY;
    ES_W(node,TYPE_C_ELEMENT)=type;
    ES_L(node,TYPE_C_SIZE)=extent;
    ES_B(node,TYPE_C_ARRAY_HUGE)=(unsigned char)flag;
    return node;
}

/* MAKE_ENUM_TYPE: makes a new enum type record (TK_ENUM, size 2) with "value" in the word
   at +6; parser/CDECL.C calls it with 0 for each new enum tag. */
extern unsigned int far pascal POOL_ALLOC_REUSE(unsigned int far *,unsigned int);

/* ---- MAKE_ENUM_TYPE (ovr133:00CD) ---- */
struct Cell10 { unsigned char kind,reserved1[2]; unsigned int flags,value; unsigned char reserved7[3]; };
unsigned int far pascal MAKE_ENUM_TYPE(unsigned int value)   /* new enum type record */
{
    register unsigned int node;
    node=POOL_ALLOC_REUSE(&TYPE_POOL,sizeof(struct Cell10));
    RTL_MEMSET(MK_FP(TYPE_POOL,node),0,sizeof(struct Cell10));
    ((struct Cell10 far *)MK_FP(TYPE_POOL,node))->kind=TK_ENUM;
    ((struct Cell10 far *)MK_FP(TYPE_POOL,node))->value=value;
    ((struct Cell10 far *)MK_FP(TYPE_POOL,node))->flags=2;
    return node;
}

/* NEW_FUNCTION_TYPE: makes a C function type: first = return type (+4), second = parameter
   list (+6), third = calling convention (+8), fourth = flags (+9). */
extern unsigned int far pascal POOL_ALLOC_REUSE(unsigned int far *,unsigned int);

/* ---- NEW_FUNCTION_TYPE (ovr133:010E) ---- */
struct Cell10_STOVR101 { unsigned char kind,reserved1[2]; unsigned int first,second; unsigned char third,fourth,reserved9; };
unsigned int far pascal NEW_FUNCTION_TYPE(unsigned int first,unsigned int second,unsigned char third,int fourth)   /* new function type record */
{
    register unsigned int node;
    node=POOL_ALLOC_REUSE(&TYPE_POOL,sizeof(struct Cell10_STOVR101));
    RTL_MEMSET(MK_FP(TYPE_POOL,node),0,sizeof(struct Cell10_STOVR101));
    ((struct Cell10_STOVR101 far *)MK_FP(TYPE_POOL,node))->kind=TK_FUNCTION;
    ((struct Cell10_STOVR101 far *)MK_FP(TYPE_POOL,node))->first=first;
    ((struct Cell10_STOVR101 far *)MK_FP(TYPE_POOL,node))->second=second;
    ((struct Cell10_STOVR101 far *)MK_FP(TYPE_POOL,node))->fourth=fourth;
    ((struct Cell10_STOVR101 far *)MK_FP(TYPE_POOL,node))->third=third;
    return node;
}

/* NEW_POINTER_TYPE: makes a C pointer type. owner = pointed-to type (TYPE_C_TARGET), kind =
   TK_NEAR_PTR..TK_HUGE_PTR, qualifier = const and volatile bits, value = based-pointer base
   name (TYPE_C_PTR_BASE), flags = near-pointer segment mode. Called by
   PTR_TYPE_FOR_MODIFIER (types/PTRMOD.C). */
/* ---- NEW_POINTER_TYPE (ovr133:015E) ---- */
unsigned int far pascal NEW_POINTER_TYPE(unsigned int owner,unsigned char kind,
                                  int qualifier,unsigned int value,int flags)
{
    register unsigned int node=POOL_ALLOC_REUSE((char far *)&TYPE_POOL,TYPE_C_RECSIZE);   /* 1.01: 12 bytes */
    RTL_MEMSET(MK_FP(TYPE_POOL,node),0,TYPE_C_RECSIZE);
    TYPE_B(node,TYPE_C_KIND)=kind;
    TYPE_B(node,TYPE_C_PTR_QUALS)=(unsigned char)qualifier;
    TYPE_W(node,TYPE_C_PTR_BASE)=value;
    TYPE_B(node,TYPE_C_FUNC_FLAGS)=(unsigned char)flags;
    TYPE_W(node,TYPE_C_TARGET)=owner;
    return node;
}

/* NEW_STRUCT_TYPE: makes an empty struct record (TK_STRUCT, size 0 until the body is
   declared); value, the kind the caller in parser/CDECL.C passes (1 struct, 2 union), is
   kept in TYPE_C_STRUCT_KIND. */
/* ---- NEW_STRUCT_TYPE (ovr133:01B0) ---- */
/* match: -Z keeps ES across far stores into the same segment. */
unsigned int far pascal NEW_STRUCT_TYPE(signed char value)
{
    register unsigned int node=POOL_ALLOC_REUSE((char far *)&TYPE_POOL,TYPE_C_RECSIZE);   /* 1.01: 12 bytes */
    RTL_MEMSET(MK_FP(TYPE_POOL,node),0,TYPE_C_RECSIZE);
    TYPE_B(node,TYPE_C_KIND)=TK_STRUCT;
    TYPE_B(node,TYPE_C_STRUCT_KIND)=value;
    return node;
}

/* SIZE_OF_TYPE_CHECKED: size in bytes of a C type (1 for a null type). Arrays multiply
   their counts down to the element type. A struct/union whose size is still 0 has not
   been defined: MSG_UNDEFINED_STRUCTURE is reported with its tag name and the size is set
   to 1 so the error is given only once. Enums use their own size word; other kinds take
   the size from KIND_INFO_TABLE. */
extern unsigned int DIAG_NAME_BUFFER;
extern signed char KIND_INFO_TABLE[];
extern char far * far pascal NAME_TEXT_COPY(unsigned int);

/* ---- SIZE_OF_TYPE_CHECKED (ovr133:01EB) ---- */
long far pascal SIZE_OF_TYPE_CHECKED(unsigned int node)   /* size in bytes; reports undefined structs */
{
    long length;
    register unsigned int current=node;
    register unsigned int factor;
    if (!current) return 1L;
    length=1L;
    while(TYPE_B(current,TYPE_C_KIND)==TK_ARRAY) {
        length*=TYPE_L(current,TYPE_C_SIZE);
        current=TYPE_W(current,TYPE_C_ELEMENT);
    }
    switch((unsigned int)TYPE_B(current,TYPE_C_KIND)) {
    case TK_STRUCT: case TK_UNION:
        factor=TYPE_W(current,TYPE_C_SIZE);
        if (!factor) {
            DIAG_NAME_BUFFER=0;
            REPORT_ERROR(MSG_UNDEFINED_STRUCTURE,NAME_TEXT_COPY(CSYM_W(TYPE_W(current,TYPE_C_TAG_SYMBOL),CSYM_NAME)));
            TYPE_W(current,TYPE_C_SIZE)=1;
        }
        break;
    /* 1.01: no enum case (TCC.EXE compares 13h and 14h only): an enum's size comes from
       KIND_INFO_TABLE like the other kinds. */
    default:
        factor=KIND_INFO_TABLE[(unsigned int)TYPE_B(current,TYPE_C_KIND)*4+3];
    }
    return length*factor;
}

/* PARAMS_UNCHANGED_BY_PROMOTE: returns 1 when every parameter of the C function type
   node keeps its type under the default argument promotions, so a declaration without
   a prototype can agree with it. float parameters always fail; char and short ones
   (kind < TK_INT) fail only when LANGUAGE_MODE is 1 (probably strict ANSI mode, -A). */
extern unsigned char LANGUAGE_MODE;

/* ---- PARAMS_UNCHANGED_BY_PROMOTE (ovr133:02B8) ---- */
#define KIND(n) (TYPE_B(CPARM_W(n,CPARM_TYPE),TYPE_C_KIND))
static int near pascal PARAMS_UNCHANGED_BY_PROMOTE(unsigned int node)   /* 1 if no parameter changes under promotion */
{
    register unsigned int item;
    _BX=node;
    item=TYPE_W(_BX,TYPE_C_PARAMS);
    while(item) {
        if(KIND(item)<TK_INT) {
            if(LANGUAGE_MODE==LANG_ANSI)
                return 0;
        } else {
            if(KIND(item)==TK_FLOAT)
                return 0;
        }
        item=CPARM_W(item,CPARM_NEXT);
    }
    return 1;
}
#undef KIND

/* TYPE_RECORDS_COMPATIBLE: the C-mode type compatibility test, a loop that walks both
   types downwards (array element, function return type, pointer target) and recurses
   only for function parameters. Returns 1 if compatible.
   mode 0: pointer qualifier bytes must be equal at every level.
   mode 1: the left side may not have a const or volatile bit the right side lacks
           (probably the assignment rule "may add qualifiers, not drop them").
   mode 2: like 1 but the first level is not checked (it becomes 1 after one step).
   mode 3: qualifiers must be equal, but void * matches char * / unsigned char *; passed
           on to parameters as well.
   Struct, union and enum records are only compatible when they are the same record. */
/* ---- TYPE_RECORDS_COMPATIBLE (ovr133:0312) ---- */
#define K(n) (TYPE_B(n,TYPE_C_KIND))
int far pascal TYPE_RECORDS_COMPATIBLE(register unsigned int left,unsigned int right,signed char mode)   /* C type compatibility test */
{
 signed char a,b;
 unsigned int p,q;
 int nested;
 do {
  if(left==right) return 1;
  if(K(left)!=K(right)) return 0;
  switch(K(left)) {
  case TK_ARRAY:
   if(TYPE_L(left,TYPE_C_SIZE)!=TYPE_L(right,TYPE_C_SIZE) && TYPE_L(left,TYPE_C_SIZE) && TYPE_L(right,TYPE_C_SIZE)) return 0;
   left=TYPE_W(left,TYPE_C_ELEMENT);
   right=TYPE_W(right,TYPE_C_ELEMENT);
   break;
  case TK_STRUCT:case TK_UNION:case TK_ENUM:
   return 0;
  case TK_FUNCTION:
   if(TYPE_SC(left,TYPE_C_CALL_CONV)!=TYPE_SC(right,TYPE_C_CALL_CONV)) return 0;
   a=TYPE_SC(left,TYPE_C_FUNC_FLAGS); b=TYPE_SC(right,TYPE_C_FUNC_FLAGS);
   /* left has no prototype: other flags must agree, and an unprototyped right side or
      promotion-safe parameters make it compatible (the mirror case follows) */
   if(a&FF_NO_PROTOTYPE) {
    if((a&~FF_NO_PROTOTYPE)!=(b&~FF_NO_PROTOTYPE)) return 0;
    if((b&FF_NO_PROTOTYPE) || PARAMS_UNCHANGED_BY_PROMOTE(right)) goto parameters_done;
    return 0;
   } else if(b&FF_NO_PROTOTYPE) {
    if((b&~FF_NO_PROTOTYPE)!=(a&~FF_NO_PROTOTYPE)) return 0;
    if((a&FF_NO_PROTOTYPE) || PARAMS_UNCHANGED_BY_PROMOTE(left)) goto parameters_done;
    return 0;
   } else {
    if(a!=b) return 0;
    /* both prototyped: compare parameters in step (mode 3 is passed on, others become 0) */
    nested=mode;
    if(mode!=3) nested=0;
    for(p=TYPE_W(left,TYPE_C_PARAMS),q=TYPE_W(right,TYPE_C_PARAMS);p&&q;p=CPARM_W(p,CPARM_NEXT),q=CPARM_W(q,CPARM_NEXT))
     if(!TYPE_RECORDS_COMPATIBLE(CPARM_W(p,CPARM_TYPE),CPARM_W(q,CPARM_TYPE),(signed char)nested)) return 0;
    if(p!=q) return 0;
   }
parameters_done:
   _AX=_AX;
   goto children;
  /* near pointer: based pointers must have the same base name, then fall through */
  case TK_NEAR_PTR:
   if(!TYPE_W(left,TYPE_C_PTR_BASE)) {
    if(TYPE_W(right,TYPE_C_PTR_BASE)) return 0;
   } else {
    if(!TYPE_W(right,TYPE_C_PTR_BASE)) return 0;
    _ES=TYPE_POOL;
    /* 1.01: the base names are in STRING_POOL_SEG; 2.0 has a separate pool for them */
    if(COMPARE_NAME(MK_FP(STRING_POOL_SEG,ES_W(left,TYPE_C_PTR_BASE)),MK_FP(STRING_POOL_SEG,ES_W(right,TYPE_C_PTR_BASE)))) return 0;
   }
  case TK_SEG_PTR:case TK_FAR_PTR:case TK_HUGE_PTR:
   if(TYPE_SC(left,TYPE_C_FUNC_FLAGS)!=TYPE_SC(right,TYPE_C_FUNC_FLAGS)) return 0;
   if(mode==0 && TYPE_SC(left,TYPE_C_PTR_QUALS)!=TYPE_SC(right,TYPE_C_PTR_QUALS)) return 0;
   if(mode==3) {
    if(TYPE_SC(left,TYPE_C_PTR_QUALS)!=TYPE_SC(right,TYPE_C_PTR_QUALS)) return 0;
    if((K(TYPE_W(left,TYPE_C_TARGET))==TK_VOID && K(TYPE_W(right,TYPE_C_TARGET))<=TK_UCHAR) ||
       (K(TYPE_W(left,TYPE_C_TARGET))<=TK_UCHAR && K(TYPE_W(right,TYPE_C_TARGET))==TK_VOID)) return 1;
   } else if(mode==1) {
    if((TYPE_SC(left,TYPE_C_PTR_QUALS)&1)>(TYPE_SC(right,TYPE_C_PTR_QUALS)&1) || (TYPE_SC(left,TYPE_C_PTR_QUALS)&2)>(TYPE_SC(right,TYPE_C_PTR_QUALS)&2)) return 0;
   }
/* step down to the target / return type (TYPE_C_TARGET) */
children:
   left=TYPE_W(left,TYPE_C_TARGET);
   right=TYPE_W(right,TYPE_C_TARGET);
  }
  if(mode==2) mode=1;
 } while(left && right);
 return left==right;
}
#undef K

/* BCC_INTEGER_COERCE: truncates a constant to an integer width; same body and mode
   numbers as CODE_MASK in expr/TRUNCVAL.C (1/2 signed/unsigned int, 3/4 char,
   5/6 long). */
extern long MASK_C;

/* ---- BCC_INTEGER_COERCE (ovr133:0600) ---- */
long far pascal BCC_INTEGER_COERCE(long value, unsigned char mode)   /* truncates value to the width of mode */
{
    switch (mode) {
    case 1:
        value &= INT_LIMIT;
        if (value & ((INT_LIMIT + 1) >> 1)) {
            value |= ~INT_LIMIT;
        }
        break;
    case 2:
        value &= INT_LIMIT;
        break;
    case 3:
        value &= MASK_B;
        if (value & ((MASK_B + 1) >> 1)) {
            value |= ~MASK_B;
        }
        break;
    case 4:
        value &= MASK_B;
        break;
    case 5:
        value &= MASK_C;
        if (value & ((MASK_C + 1) >> 1)) {
            value |= ~MASK_C;
        }
        break;
    case 6:
        value &= MASK_C;
        break;
    }
    return value;
}

/* ARRAY_DATA_LENGTH: total bytes of the array type node (all dimensions times the
   element size). Arrays over 64K are huge arrays split into 64K segments: when the
   element size is not a power of two (LOG2_POWER_OF_TWO returns < 0), an element would
   straddle a segment boundary, so 0x10000 % element-size padding bytes are put in front
   and returned in *adjustment (0 otherwise); more than 128K with padding is reported as
   too large. */
extern unsigned int (far pascal *SIZE_OF_TYPE_CHECKED_HOOK)(unsigned int);
extern int far pascal LOG2_POWER_OF_TWO(unsigned long);

/* ---- ARRAY_DATA_LENGTH (ovr133:06F0) ---- */
static long far pascal ARRAY_DATA_LENGTH(unsigned int node,unsigned int far *adjustment)   /* array bytes, with huge-array padding */
{
    unsigned int alignment;
    long length;
    register unsigned int current=node;
    register int padding;
    length=1L;
    while(TYPE_B(current,TYPE_C_KIND)==TK_ARRAY) {
        length*=TYPE_L(current,TYPE_C_SIZE);
        current=TYPE_W(current,TYPE_C_ELEMENT);
    }
    alignment=SIZE_OF_TYPE_CHECKED_HOOK(current);
    length*=alignment;
    *adjustment=0;
    if(length<=0x10000L) return length;
    padding=LOG2_POWER_OF_TWO((unsigned long)alignment);
    if(padding<0) {
        padding=(int)(0x10000L%(long)alignment);
        if(length+padding>0x20000L) REPORT_ERROR(MSG_ARRAY_SIZE_TOO_LARGE);
        length+=padding;
        *adjustment=padding;
    }
    return length;
}

/* ALLOC_ARRAY_SEGMENTS: defines one far segment for each started 64K of the array type
   node and returns the first one. *result is used only as scratch for the padding. */
extern unsigned int far pascal DEFINE_FAR_SEGMENT(void);

/* ---- ALLOC_ARRAY_SEGMENTS (ovr133:07DC) ---- */
unsigned int far pascal ALLOC_ARRAY_SEGMENTS(unsigned int node)   /* defines the far segments of a huge array */
{
    long length;
    unsigned int result;
    length=ARRAY_DATA_LENGTH(node,&result);
    result=DEFINE_FAR_SEGMENT();
    while(length>0x10000L) {
        DEFINE_FAR_SEGMENT();
        length-=0x10000L;
    }
    return result;
}

/* RESERVE_ARRAY_STORAGE: emits uninitialised storage for the huge array variable
   "node" (a C symbol, CSYM): the padding first, then the symbol's label, then the bytes
   in 64K pieces, selecting the next segment (STREAM_HOOK) for each piece starting from
   the symbol's CSYM_SEGMENT. A full 64K piece is reserved as two 0x8000 calls because
   the hook takes a 16-bit count. */
extern void (far pascal *DEFINE_SYMBOL_HERE_HOOK)(unsigned int);
extern int (far pascal *STREAM_HOOK)(unsigned int);
extern void (far pascal *RESERVE_BYTES_HOOK)(unsigned int);

/* ---- RESERVE_ARRAY_STORAGE (ovr133:0822) ---- */
void far pascal RESERVE_ARRAY_STORAGE(unsigned int node)   /* emits uninitialised huge-array storage */
{
    long remaining;
    unsigned int adjustment;
    long chunk;
    register unsigned int item;
    register unsigned int record=node;
    remaining=ARRAY_DATA_LENGTH(CSYM_W(record,CSYM_TYPE),&adjustment);
    if(adjustment) {
        RESERVE_BYTES_HOOK(adjustment);
        chunk=0x10000L-adjustment;
        remaining-=adjustment;
    } else chunk=0x10000L;
    DEFINE_SYMBOL_HERE_HOOK(record);
    item=CSYM_W(record,CSYM_SEGMENT);
    while(remaining) {
        STREAM_HOOK(item);
        if(chunk>remaining) chunk=remaining;
        if(chunk==0x10000L) {
            RESERVE_BYTES_HOOK(0x8000);
            RESERVE_BYTES_HOOK(0x8000);
        } else RESERVE_BYTES_HOOK((unsigned int)chunk);
        remaining-=chunk;
        chunk=0x10000L;
        item++;
    }
}

/* ---- ADVANCE_IF_SEGMENT_FULL (ovr133:08F2) ---- */
/* ADVANCE_IF_SEGMENT_FULL: when the current output segment holds exactly 64K, switches
   output to the next segment (STREAM_HOOK(0) probably returns the current one). */
void far pascal ADVANCE_IF_SEGMENT_FULL(void)   /* moves output on when the segment holds 64K */
{
    int stream;
    if (CURRENT_SEGMENT_SIZE()==0x10000L) {
        stream=STREAM_HOOK(0);
        STREAM_HOOK(stream+1);
    }
}

/* RESERVE_ARRAY_REMAINDER: after an initializer has filled the first "offset" elements
   of the huge array type node, reserves the space of the remaining elements, filling the
   current segment first and moving on segment by segment. */
extern void (far pascal *RESERVE_BYTES_HOOK)(unsigned int);

/* ---- RESERVE_ARRAY_REMAINDER (ovr133:0916) ---- */
void far pascal RESERVE_ARRAY_REMAINDER(unsigned int node,unsigned int offset)   /* reserves the uninitialised tail of a huge array */
{
    long chunk;
    long remaining;
    unsigned int adjustment;
    register unsigned int current=node;
    remaining=ARRAY_DATA_LENGTH(TYPE_W(current,TYPE_C_ELEMENT),&adjustment);
    remaining-=adjustment;
    remaining*=TYPE_L(current,TYPE_C_SIZE)-offset;
    chunk=0x10000L-CURRENT_SEGMENT_SIZE();
    for(;;) {
        if(chunk>remaining) chunk=remaining;
        if(chunk==0x10000L) {
            RESERVE_BYTES_HOOK(0x8000);
            RESERVE_BYTES_HOOK(0x8000);
        } else RESERVE_BYTES_HOOK((unsigned int)chunk);
        remaining-=chunk;
        if(!remaining) break;
        chunk=0x10000L;
        ADVANCE_IF_SEGMENT_FULL();
    }
}

/* TYPE_ALIGNMENT_OR_HUGE_PAD: for a huge array returns its padding byte count
   (see ARRAY_DATA_LENGTH); otherwise the alignment of the innermost element kind from
   KIND_INFO_TABLE. */
extern signed char KIND_INFO_TABLE[];

/* ---- TYPE_ALIGNMENT_OR_HUGE_PAD (ovr133:09E2) ---- */
int far pascal TYPE_ALIGNMENT_OR_HUGE_PAD(register unsigned int node)   /* huge-array padding, else element alignment */
{
    unsigned int result;
    if(TYPE_B(node,TYPE_C_KIND)==TK_ARRAY && TYPE_B(node,TYPE_C_ARRAY_HUGE)!=0) {
        ARRAY_DATA_LENGTH(node,&result);
        return result;
    }
    while(TYPE_B(node,TYPE_C_KIND)==TK_ARRAY) node=TYPE_W(node,TYPE_C_ELEMENT);
    return KIND_INFO_TABLE[(unsigned int)TYPE_B(node,TYPE_C_KIND)*4+2];
}

/* GET_TYPE_FLAGS, GET_TYPE_FLAGS_ALT (identical), IS_BASED_POINTER, GET_TYPE_QUALIFIERS,
   GET_TYPE_KIND: small accessors of the C layout, probably for code that cannot use the
   field macros. match: the _BX loads. */
/* ---- GET_TYPE_FLAGS (ovr133:0A34) ---- */
int far pascal GET_TYPE_FLAGS(unsigned int node)
{
    _BX=node;
    return TYPE_SC(_BX,TYPE_C_FUNC_FLAGS);
}
/* IS_BASED_POINTER: 1 when node is a near pointer with a based-pointer base name. */
/* ---- IS_BASED_POINTER (ovr133:0A47) ---- */
int far pascal IS_BASED_POINTER(register unsigned int node)
{
    return TYPE_B(node,TYPE_C_KIND)==TK_NEAR_PTR && TYPE_W(node,TYPE_C_PTR_BASE)!=0;
}
/* GET_TYPE_QUALIFIERS: returns the pointer qualifier byte (const and volatile bits) of
   node. */
/* ---- GET_TYPE_QUALIFIERS (ovr133:0A6B) ---- */
int far pascal GET_TYPE_QUALIFIERS(unsigned int node)
{
    _BX=node;
    return TYPE_SC(_BX,TYPE_C_PTR_QUALS);
}
/* GET_TYPE_FLAGS_ALT: same as GET_TYPE_FLAGS, returns the signed flags byte of node. */
/* ---- GET_TYPE_FLAGS_ALT (ovr133:0A7E) ---- */
int far pascal GET_TYPE_FLAGS_ALT(unsigned int node)
{
    _BX=node;
    return TYPE_SC(_BX,TYPE_C_FUNC_FLAGS);
}
/* GET_TYPE_KIND: returns the kind byte (TK_*) of node. */
/* ---- GET_TYPE_KIND (ovr133:0A91) ---- */
/* 1.01: node is not a register parameter (TCC.EXE: mov es,[TYPE_POOL]; mov bx,[bp+6]). */
unsigned char far pascal GET_TYPE_KIND(unsigned int node)
{
    return TYPE_B(node,TYPE_C_KIND);
}

/* COUNT_PARAMETERS: number of parameters of the C function type input, or 0x7FFF for a
   function without a prototype (any count accepted). One is added for the hidden
   return-slot pointer when the function returns a struct that is not 1, 2 or 4 bytes. */
/* ---- COUNT_PARAMETERS (ovr133:0AA2) ---- */
int far pascal COUNT_PARAMETERS(unsigned int node)
{
    /* 1.01: no register copy of the parameter: count and item are the register
       variables (DI, SI) and the compiler keeps node in DX (mov dx,[bp+6]; mov bx,dx) */
    register unsigned int item;
    register int count;
    if(TYPE_B(node,TYPE_C_FUNC_FLAGS)&FF_NO_PROTOTYPE) return 0x7FFF;
    count=0;
    item=TYPE_W(node,TYPE_C_PARAMS);
    while(item) {
        item=CPARM_W(item,CPARM_NEXT);
        count++;
    }
    node=TYPE_W(node,TYPE_C_TARGET);
    if(TYPE_B(node,TYPE_C_KIND)==TK_STRUCT && (TYPE_W(node,TYPE_C_SIZE)>4 || TYPE_W(node,TYPE_C_SIZE)==3)) count++;
    return count;
}
