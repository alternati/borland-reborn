/* target: ovr054_C76UNIT */
/* opts: -mm -G -O -Z -p -Y -rd -a */
/* Role: code generation: queries and setters for symbol storage records and type classes,
   runtime helper symbol declaration, parameter counts; probably called through back-end
   hooks. Entry points: STORAGE_INTRINSIC_NUMBER, STORAGE_SEGMENT, SYMBOL_CATEGORY,
   TYPE_CLASS_BYTE, STORAGE_TYPE_CLASS, STORAGE_FIRST_WORD, SET_STORAGE_FLAG_20,
   SET_STORAGE_ARG_COUNT (+17 more). Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: small services the back end asks of the front end, outside the back-end
   overlays. Most take a 'storage' handle: the prepared storage record of a symbol, made by
   PREPARE_SYMBOL (cpp/CPPSCOPE.C). Records of autos and parameters live in STORAGE_POOL_SEG
   and the handle is the record offset with bit 0 set; all others live in CSYM_POOL_SEG and
   the handle is the plain offset (hence the repeated 'storage&1' test). The 10-byte record
   is {head, value, extra, symbol, flags} at offsets 0, 2, 4, 6, 8: 'value' is the segment
   id, 'extra' the intrinsic number of an intrinsic function (read here as
   STORAGE_INTRINSIC_NUMBER), 'symbol' the front-end symbol, 'flags' a flag word. The rest
   are type queries (class byte, near-pointer mode, function flags, size), declaration of
   run-time helper symbols, the parameter count of a function type, an address-of node
   builder and a temporary allocator. Probably all reached through the back-end hook table
   rather than called directly. */
#include <dos.h>
#include "STORAGE.H"
#include "POOL.H"
#include "SYMKIND.H"
#include "TOKEN.H"
#include "POOL.H"
#include "FIELDS.H"


/* ---- STORAGE_INTRINSIC_NUMBER (ovr054:0000) ---- */
/* The record's 'extra' word: the number of an intrinsic function. */
unsigned int far pascal STORAGE_INTRINSIC_NUMBER(register unsigned int storage)
{
    if(storage&1) return PSTOR_W(storage&0xFFFE,PSTOR_OFFSET);
    return CSYM_W(storage,CSYM_PREP_OFFSET);
}

/* ---- STORAGE_SEGMENT (ovr054:002A) ---- */
/* The record's segment id. */
unsigned int far pascal STORAGE_SEGMENT(register unsigned int storage)
{
    if(storage&1) return PSTOR_W(storage&0xFFFE,PSTOR_SEGMENT);
    return CSYM_W(storage,CSYM_PREP_SEGMENT);
}

/* ---- SYMBOL_CATEGORY (ovr054:0054) ---- */
/* SYMBOL_CATEGORY: returns the storage class of the record's symbol (SYM_STORAGE_CLASS
   shifted right by 3). */
unsigned int far pascal SYMBOL_CATEGORY(unsigned int storage)
{
    return (int)SYM_B(GET_PREPARED_SYMBOL(storage),SYM_STORAGE_CLASS)>>3;
}

/* ---- TYPE_CLASS_BYTE (ovr054:0075) ---- */
/* TYPE_CLASS_BYTE: returns the type kind the back end works with for 'type': the kind
   itself, the base kind for an enum, and 0x13 for a near pointer of mode 0x0B (member
   pointer) to a function when CPP_MODE is set. */
unsigned char far pascal TYPE_CLASS_BYTE(register unsigned int type)
{
    if(CPP_MODE && TYPE_W(type,TYPE_KIND)==TK_NEAR_PTR && TYPE_B(type,TYPE_PTR_MODE)==PTM_MEMBER &&
       (EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG) && TYPE_W(TYPE_W(type,TYPE_TARGET),TYPE_KIND)==TK_FUNCTION)
        return TK_STRUCT;
    /* 1.01: the enum's base type is read from the type record itself (TCC.EXE:
       [es:si+0Ah]), not through TYPE_TAG_BODY. */
    if(TYPE_W(type,TYPE_KIND)==TK_ENUM) return TYPE_B(TYPE_W(type,TAG_ENUM_BASE),TYPE_KIND);
    return TYPE_B(type,TYPE_KIND);
}

/* ---- STORAGE_TYPE_CLASS (ovr054:00D1) ---- */
/* STORAGE_TYPE_CLASS: the same classification for the type TYPE_HOOK gives for
   'storage', after stripping array levels to the element type. */
unsigned char far pascal STORAGE_TYPE_CLASS(unsigned int storage)
{
    register unsigned int type;
    type=TYPE_HOOK(storage);
    while(TYPE_W(type,TYPE_KIND)==TK_ARRAY) type=TYPE_W(type,TYPE_TARGET);
    if(CPP_MODE && TYPE_W(type,TYPE_KIND)==TK_NEAR_PTR && TYPE_B(type,TYPE_PTR_MODE)==PTM_MEMBER &&
       (EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG) && TYPE_W(TYPE_W(type,TYPE_TARGET),TYPE_KIND)==TK_FUNCTION)
        return TK_STRUCT;
    if(TYPE_W(type,TYPE_KIND)==TK_ENUM) return TYPE_B(TYPE_W(type,TAG_ENUM_BASE),TYPE_KIND);
    return TYPE_B(type,TYPE_KIND);
}

/* ---- STORAGE_FIRST_WORD (ovr054:0144) ---- */
/* The record's 'head' word: the back end's variable entry of the symbol. */
unsigned int far pascal STORAGE_FIRST_WORD(register unsigned int storage)
{
    if(storage&1) return PSTOR_W(storage&0xFFFE,PSTOR_VAR_ENTRY);
    return CSYM_W(storage,CSYM_PREP_VAR_ENTRY);
}

/* ---- SET_STORAGE_FLAG_20 (ovr054:016C) ---- */
/* SET_STORAGE_FLAG_20: sets bit 0x20 in the record's flag word. */
void far pascal SET_STORAGE_FLAG_20(register unsigned int storage)
{
    if(storage&1) PSTOR_W(storage&0xFFFE,PSTOR_FLAGS)|=0x20;
    else CSYM_W(storage,CSYM_PREP_FLAGS)|=0x20;
}

/* ---- SET_STORAGE_ARG_COUNT (ovr054:019A) ---- */
/* SET_STORAGE_ARG_COUNT: stores 'value' in the record's 'extra' word (see
   STORAGE_INTRINSIC_NUMBER). */
/* 1.01: here and in the three setters below the stored value is not a register variable
   (TCC.EXE: no DI; 'mov ax,[bp+6]' at the store). */
void far pascal SET_STORAGE_ARG_COUNT(register unsigned int storage,unsigned int value)
{
    if(storage&1) PSTOR_W(storage&0xFFFE,PSTOR_OFFSET)=value;
    else CSYM_W(storage,CSYM_PREP_OFFSET)=value;
}

/* ---- SET_STORAGE_SEGMENT (ovr054:01CA) ---- */
/* SET_STORAGE_SEGMENT: sets the record's segment id. */
void far pascal SET_STORAGE_SEGMENT(register unsigned int storage,unsigned int segment)
{
    if(storage&1) PSTOR_W(storage&0xFFFE,PSTOR_SEGMENT)=segment;
    else CSYM_W(storage,CSYM_PREP_SEGMENT)=segment;
}

/* ---- SET_STORAGE_SEGMENT_FLAG_8 (ovr054:01FA) ---- */
/* SET_STORAGE_SEGMENT_FLAG_8: sets bit 8 in the flag word and the segment id. */
void far pascal SET_STORAGE_SEGMENT_FLAG_8(register unsigned int storage,unsigned int segment)
{
    if(storage&1) {
        PSTOR_W(storage&0xFFFE,PSTOR_FLAGS)|=8;
        PSTOR_W(storage&0xFFFE,PSTOR_SEGMENT)=segment;
    } else {
        CSYM_W(storage,CSYM_PREP_FLAGS)|=8;
        CSYM_W(storage,CSYM_PREP_SEGMENT)=segment;
    }
}

/* ---- SET_STORAGE_FIRST_WORD (ovr054:023C) ---- */
/* SET_STORAGE_FIRST_WORD: sets word 0 of the record. */
void far pascal SET_STORAGE_FIRST_WORD(register unsigned int storage,unsigned int value)
{
    if(storage&1) PSTOR_W(storage&0xFFFE,PSTOR_VAR_ENTRY)=value;
    else CSYM_W(storage,CSYM_PREP_VAR_ENTRY)=value;
}

/* ---- IS_BASED_NEAR_PTR (ovr054:026A) ---- */
/* IS_BASED_NEAR_PTR: true for a near pointer with a base (TYPE_PTR_BASE set). */
int far pascal IS_BASED_NEAR_PTR(register unsigned int type)
{
    return TYPE_W(type,TYPE_KIND)==TK_NEAR_PTR && TYPE_W(type,TYPE_PTR_BASE)!=0;
}

/* ---- NEAR_PTR_SUBKIND (ovr054:028F) ---- */
/* NEAR_PTR_SUBKIND: the pointer mode byte (TYPE_PTR_MODE) of a near pointer, else 0. */
int far pascal NEAR_PTR_SUBKIND(register unsigned int type)
{
    if(TYPE_W(type,TYPE_KIND)==TK_NEAR_PTR) return TYPE_SC(type,TYPE_PTR_MODE);
    return 0;
}

/* ---- TYPE_ATTR_BYTE_0B (ovr054:02AF) ---- */
/* TYPE_ATTR_BYTE_0B: the function flags byte of a function type (TYPE_FUNC_FLAGS). name:
   this one reads +0Dh (the function flags) and TYPE_ATTR_BYTE_0C +0Ch (the calling
   convention); 2.0 pairs the names the other way round. */
int far pascal TYPE_ATTR_BYTE_0B(unsigned int type)
{
    return TYPE_B(type,TYPE_FUNC_FLAGS);
}

/* ---- TYPE_ATTR_BYTE_0C (ovr054:02C3) ---- */
/* TYPE_ATTR_BYTE_0C: the calling-convention byte of a function type (TYPE_CALL_CONV). */
int far pascal TYPE_ATTR_BYTE_0C(unsigned int type)
{
    return TYPE_B(type,TYPE_CALL_CONV);
}

/* ---- STORAGE_TYPE_SIZE (ovr054:02D7) ---- */
/* The size of a type in bytes, as a long. */
long far pascal STORAGE_TYPE_SIZE(unsigned int type)
{
    return TYPE_SIZE(type);
}

/* ---- BASIC_TYPE_FOR_KIND (ovr054:02E6) ---- */
/* The basic type record of type kind index. */
unsigned int far pascal BASIC_TYPE_FOR_KIND(unsigned char index)
{
    return BCC_TYPE_PTR[index];
}

/* ---- SYMBOL_TYPE_OF_STORAGE (ovr054:02FD) ---- */
/* SYMBOL_TYPE_OF_STORAGE: the type of the record's symbol. */
unsigned int far pascal SYMBOL_TYPE_OF_STORAGE(unsigned int storage)
{
    return SYM_W(GET_PREPARED_SYMBOL(storage),SYM_TYPE);
}

/* ---- DECLARE_RUNTIME_SYMBOL (ovr054:0316) ---- */
/* DECLARE_RUNTIME_SYMBOL: returns the storage record for the run-time helper named
   'text', declaring it as a global function of type RUNTIME_HELPER_FUNC_TYPE the first
   time. The symbol gets SYM_FLAGS 4; on first declaration flag 0x40 follows 'mark', and
   with CPP_MODE the linkage is set to 2 (as for main). */
/* 1.01: 'text' is not a register variable (TCC.EXE: 'push word [bp+8]'). */
unsigned int far pascal DECLARE_RUNTIME_SYMBOL(char near *text,unsigned int mark)
{
    register unsigned int symbol;

    symbol=FIND_NAME_IN_LIST(BCC_SYMBOL_CREATE((char far *)text,0),GLOBAL_SCOPE_NAMES);
    if(symbol) SYM_B(symbol,SYM_FLAGS)|=SYF_USED;
    else {
        symbol=DECLARE_GLOBAL_SYMBOL((char far *)text,RUNTIME_HELPER_FUNC_TYPE,0,0);
        SYM_B(symbol,SYM_FLAGS)|=SYF_USED;
        if(mark) SYM_B(symbol,SYM_FLAGS)|=SYF_PASCAL;
        else SYM_B(symbol,SYM_FLAGS)&=0xBF;
        if(CPP_MODE) SYM_W(symbol,SYM_LINKAGE)=2;
        C0MARK((unsigned char)0);
    }
    return PREPARE_SYMBOL(symbol);
}

/* ---- IS_STRING_LITERAL_STORAGE (ovr054:03AB) ---- */
/* Whether storage is the record of STRING_LITERAL_SYMBOL.  In the hook table
   (data/DGROUP.ASM); no code seen calls it. */
int far pascal IS_STRING_LITERAL_STORAGE(unsigned int storage)
{
    return PREPARE_SYMBOL(STRING_LITERAL_SYMBOL)==storage;
}

/* ---- STRING_LITERAL_STORAGE (ovr054:03C7) ---- */
/* STRING_LITERAL_STORAGE: the storage record of STRING_LITERAL_SYMBOL. */
unsigned int far pascal STRING_LITERAL_STORAGE(void)
{
    return PREPARE_SYMBOL(STRING_LITERAL_SYMBOL);
}

/* ---- PARAMETER_COUNT (ovr054:03D5) ---- */
/* PARAMETER_COUNT: number of parameters of function type 'type' (or of the function a
   pointer type points to). Returns 0x7FFF when TYPE_FUNC_FLAGS has 8 (no prototype).
   One is added for a hidden parameter when the function returns a struct (EXPR_FLAGS bit
   0x40) that is not returned in registers: size above 4 or exactly 3, or a class with a
   constructor (TYPE_ATTRS 4). */
unsigned int far pascal PARAMETER_COUNT(register unsigned int type)
{
    /* 1.01: count and parameter on the frame, result_type in DI (TCC.EXE: 'mov word
       [bp-2],0', 'mov [bp-4],ax', 'mov di,[es:si+8]'). */
    unsigned int count;
    unsigned int parameter;
    register unsigned int result_type;
    unsigned int size;

    if(EXPR_FLAGS[TYPE_W(type,TYPE_KIND)]&KF_PTR_OR_SEG) type=TYPE_W(type,TYPE_TARGET);
    if(TYPE_B(type,TYPE_FUNC_FLAGS)&FF_NO_PROTOTYPE) return 0x7FFF;
    count=0;
    parameter=TYPE_W(type,TYPE_PARAMS);
    while(parameter) {
        parameter=FORMAL_W(parameter,FORMAL_NEXT);
        ++count;
    }
    result_type=TYPE_W(type,TYPE_TARGET);
    size=(unsigned int)TYPE_SIZE(result_type);
    if((EXPR_FLAGS[TYPE_W(result_type,TYPE_KIND)]&KF_STRUCT) &&
       (size>4 || size==3 || (TYPE_B(result_type,TYPE_ATTRS)&TA_CTOR)))
        ++count;
    return count;
}

/* ---- MAKE_ADDRESS_OF_TYPED (ovr054:046C) ---- */
/* MAKE_ADDRESS_OF_TYPED: builds '&expression' (TOK_AMPERSAND) whose type is a pointer to
   'type': pointer mode 0x10 with 'force', 0x0F when the expression is a symbol whose
   storage flags have 0x10, else 0. Taking the address of an auto, parameter or register
   variable (EOP_AUTO, EOP_REGISTER, EOP_ELLIPSIS) when DS is not SS (OPTION_DS_NOT_SS,
   MODEL_FAR_DATA clear) gives pointer mode 3, probably an SS-relative pointer. Returns the
   new node. */
unsigned int far pascal MAKE_ADDRESS_OF_TYPED(unsigned int type,register unsigned int expression,
    unsigned int force)
{
    unsigned int mode;
    register unsigned int node;

    mode=0;
    node=MAKE_UNARY_NODE(TOK_AMPERSAND,expression);
    EXPR_B(node,EXPR_NODE_FLAGS)=0;
    EXPR_B(node,EXPR_NODE_FLAGS2)=0;
    if(EXPR_W(expression,EXPR_OP)==EOP_SYMBOL && (GET_PREPARED_FLAGS(EXPR_W(expression,EXPR_LEFT))&0x10))
        mode=TK_FAR_PTR;
    EXPR_W(node,EXPR_TYPE)=MAKE_POINTER_TYPE(type,force?TK_HUGE_PTR:mode,(unsigned char)0);
    if((EXPR_W(expression,EXPR_OP)==EOP_AUTO || EXPR_W(expression,EXPR_OP)==EOP_REGISTER || EXPR_W(expression,EXPR_OP)==EOP_ELLIPSIS) &&
       MODEL_FAR_DATA==0 && OPTION_DS_NOT_SS)
        TYPE_B(EXPR_W(node,EXPR_TYPE),TYPE_PTR_MODE)=PTM_SS;
    EXPR_W(node,EXPR_KIND)=(unsigned int)GET_TYPE_KIND_HOOK(EXPR_W(node,EXPR_TYPE));
    return node;
}

/* ---- TEMP_STORAGE_FOR_TYPE (ovr054:0521) ---- */
/* TEMP_STORAGE_FOR_TYPE: creates a local temporary of 'type' and returns its storage
   record. */
unsigned int far pascal TEMP_STORAGE_FOR_TYPE(unsigned int type)
{
    return PREPARE_SYMBOL(CREATE_LOCAL_TEMP(type));
}

/* ---- STORAGE_IDENTITY (ovr054:0536) ---- */
/* Returns its argument.  Nothing calls it. */
unsigned int far pascal STORAGE_IDENTITY(unsigned int value)
{
    return value;
}
