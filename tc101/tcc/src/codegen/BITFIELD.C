/* target: ovr174_C215UNIT */
/* Role: bitfield load, store and increment. Entry points: GENERATE_BITFIELD_STORE,
   GENERATE_BITFIELD_OP_ASSIGN, GENERATE_BITFIELD_INC_DEC, NEW_SHIFT_NODE. Map of all
   sources: docs/SOURCE-MAP.md. */
/* Original CO074 (ovr_1dd3_b1f8) as one source. */
/* opts: -mm -G -O -Z -p -Y -a -y */
/* Overview: code for bit-field accesses, called from GENERATE_EXPRESSION (CGEXPR.C) when
   it meets a bit-field node (EXPR_OP 0x33: EXPR_LEFT the containing storage unit,
   EXPR_BIT_SHIFT the bit offset, EXPR_BIT_WIDTH the width). A field that fits in the low
   byte (shift+width <= 8) is accessed as a char, otherwise as an int. Loading extracts
   the field with shifts (signed: shift left to the top, then arithmetic right) or shift
   and mask (unsigned, EXPR_FLAGS bit 0x20 of the field's kind, probably 'unsigned').
   Storing clears the field with AND and sets it with OR; increments read, add, mask and
   merge. Results are returned as an op pair packed in a long (low word: the op number of
   the value; high word 0). Code ops used, probably: 0x45 SHL word, 0x47 SHR word, 0x49 SAR
   word, 0x4A/0x4B AND byte/word, 0x4C/0x4D OR byte/word, 0x1F ADD word, 0x28 SUB word,
   0x98 a copy into a register, constants 9 (byte, also shift counts) and 10 (word).
   COP_FLAGS 2 on an AND/OR means it works on its left operand in place (a read-modify-write
   of the storage unit). The _DI/_ES register code is a shape kept for byte matching. */
#include <dos.h>
#include "DATA.H"
#include "POOL.H"
#include "BACKEND.H"
#include "CODEOP.H"
#include "POOL.H"
#include "FIELDS.H"



unsigned int far pascal NEW_SHIFT_NODE(unsigned int start, unsigned int value, int flag);
extern unsigned int EXPR_POOL_SEG;
extern unsigned long far pascal GENERATE_EXPRESSION(unsigned int,unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int,long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);

/* ---- GENERATE_BITFIELD_LOAD (listing ovr_1dd3_b1f8:1F80) ---- */
/* GENERATE_BITFIELD_LOAD: generates the value of bit-field node 'input'. Retypes the
   storage-unit node to char or int first, then generates it and isolates the field as
   described in the overview. */
static long far pascal GENERATE_BITFIELD_LOAD(unsigned int input)
{
    /* 1.01: the node is a register variable and 'input' stays on the stack; no _DI/_ES
       register code (TCC.EXE: mov bx,[bp+6] for each read of 'input', node in DI, a
       0Ch-byte frame) */
    int mask;
    int shift,width;
    long value;
    unsigned int constant;
    register int amount;
    register unsigned int node;
    shift=EXPR_SC(input,EXPR_BIT_SHIFT);
    width=EXPR_SC(input,EXPR_BIT_WIDTH);
    node=EXPR_W(input,EXPR_LEFT);
    if(shift+width<=8) {
        EXPR_W(node,EXPR_KIND)=TK_CHAR;
        mask=255;
    } else {
        EXPR_W(node,EXPR_KIND)=TK_INT;
        mask=-1;
    }
    value=GENERATE_EXPRESSION(node,1);
    if(!(EXPR_FLAGS[EXPR_W(input,EXPR_KIND)]&KF_UNSIGNED)) {
        amount=16-(shift+width);
        if(amount) LOW_WORD(value)=NEW_SHIFT_NODE(LOW_WORD(value),OPC_SHL_W,amount);
        amount=16-width;
        if(amount) {
            LOW_WORD(value)=NEW_SHIFT_NODE(LOW_WORD(value),OPC_SAR_W,amount);
            /* 1.01: -y on the opts line (a line-number op) keeps this store apart;
               2.0's no-op amount=amount is not needed (without both, it is merged). */
        }
    } else {
        amount=(1<<width)-1;
        if(shift) LOW_WORD(value)=NEW_SHIFT_NODE(LOW_WORD(value),OPC_SHR_W,shift);
        constant=NEW_CONSTANT_NODE(OPC_CONST_W,(long)(amount&mask));
        LOW_WORD(value)=NEW_CODE_NODE(OPC_AND_W,0,LOW_WORD(value),constant);
    }
    return value;
}

extern unsigned int EXPR_POOL_SEG;
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int,long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);

/* ---- GENERATE_BITFIELD_STORE (listing ovr_1dd3_b1f8:2091) ---- */
/* GENERATE_BITFIELD_STORE: generates 'dest = source' for bit-field node 'dest'; 'keep'
   non-zero means the assigned value is needed as the result (it is then returned, masked
   to the field width). A one-bit field set from a constant becomes a single OR or AND; a
   constant source is shifted at compile time; other sources are masked, shifted into
   place and ORed in after the field is cleared. */
unsigned long far pascal GENERATE_BITFIELD_STORE(register unsigned int dest,register unsigned int source,unsigned int keep)
{
    /* 1.01: 'dest' is a register parameter (DI) and the locals are declared in another
       order (TCC.EXE's frame: temp -2, mask -4, clear -6, first -0Ah, second -0Eh,
       result -12h, shift -14h, width -16h, type -18h, orop -1Ah, andop -1Ch); the width is
       read before the shift (+0Ch, then +0Dh) */
    unsigned int temp;
    int mask,clear;
    unsigned long first,second,result;
    int shift,width;
    unsigned int type,orop,andop;
    width=EXPR_SC(dest,EXPR_BIT_WIDTH);
    shift=EXPR_SC(dest,EXPR_BIT_SHIFT);
    mask=(1<<width)-1;
    clear=~(mask<<shift);
    if (shift+width<=8) {
        EXPR_W(EXPR_W(dest,EXPR_LEFT),EXPR_KIND)=TK_CHAR;
        type=OPC_CONST_B;orop=OPC_OR_B;andop=OPC_AND_B;
        clear&=0xFF;mask&=0xFF;
    } else {type=OPC_CONST_W;orop=OPC_OR_W;andop=OPC_AND_W;}
    if (width==1 && EXPR_W(source,EXPR_OP)==EOP_CONST) {
        second=GENERATE_EXPRESSION(EXPR_W(dest,EXPR_LEFT),1);
        EXPR_L(source,EXPR_VALUE)&=1L;
        if (EXPR_L(source,EXPR_VALUE)) {
            temp=NEW_CONSTANT_NODE(type,(long)(1<<shift));
            VOLATILE_LOW(second)=NEW_CODE_NODE(orop,COPF_IN_PLACE,VOLATILE_LOW(second),temp);
        } else {
            temp=NEW_CONSTANT_NODE(type,(long)clear);
            VOLATILE_LOW(second)=NEW_CODE_NODE(andop,COPF_IN_PLACE,VOLATILE_LOW(second),temp);
        }
        VOLATILE_LOW(result)=NEW_CONSTANT_NODE(OPC_CONST_W,EXPR_L(source,EXPR_VALUE));
    } else {
        if (EXPR_W(source,EXPR_OP)!=EOP_CONST) {
            first=GENERATE_EXPRESSION(source,1);
            VOLATILE_LOW(first)=NEW_CODE_NODE(OPC_AND_W,0,VOLATILE_LOW(first),NEW_CONSTANT_NODE(OPC_CONST_W,(long)mask));
        }
        second=GENERATE_EXPRESSION(EXPR_W(dest,EXPR_LEFT),1);
        temp=NEW_CONSTANT_NODE(type,(long)clear);
        NEW_CODE_NODE(andop,COPF_IN_PLACE,VOLATILE_LOW(second),temp);
        clear=shift;
        if (EXPR_W(source,EXPR_OP)==EOP_CONST) {
            EXPR_L(source,EXPR_VALUE)&=(long)mask;
            clear=EXPR_W(source,EXPR_LEFT)<<clear;
            if (clear) {
                VOLATILE_LOW(first)=NEW_CONSTANT_NODE(type,(long)clear);
                NEW_CODE_NODE(orop,COPF_IN_PLACE,VOLATILE_LOW(second),VOLATILE_LOW(first));
            }
            if (keep) VOLATILE_LOW(result)=NEW_CONSTANT_NODE(OPC_CONST_W,EXPR_L(source,EXPR_VALUE));
        } else {
            /* 1.01: op 0x97 (2.0 0x98; TCC.EXE: mov ax,97h) */
            if (keep) VOLATILE_LOW(result)=NEW_CODE_NODE(OPC_COPY_W,0,VOLATILE_LOW(first),0);
            VOLATILE_LOW(first)=NEW_SHIFT_NODE(VOLATILE_LOW(first),OPC_SHL_W,clear);
            NEW_CODE_NODE(orop,COPF_IN_PLACE,VOLATILE_LOW(second),VOLATILE_LOW(first));
        }
    }
    VOLATILE_HIGH(result)=0;
    return result;
}

extern unsigned int (far pascal *EXPAND_COMPOUND_ASSIGN_HOOK)(unsigned int);

/* ---- GENERATE_BITFIELD_OP_ASSIGN (listing ovr_1dd3_b1f8:22D9) ---- */
/* GENERATE_BITFIELD_OP_ASSIGN: compound assignment to a bit-field: rewritten by
   EXPAND_COMPOUND_ASSIGN_HOOK into 'field = field op value' and generated normally;
   'second' is the keep-result flag. */
unsigned long far pascal GENERATE_BITFIELD_OP_ASSIGN(unsigned int first, unsigned int second)
{
    return GENERATE_EXPRESSION(EXPAND_COMPOUND_ASSIGN_HOOK(first), second);
}

extern unsigned int EXPR_POOL_SEG;
extern int (far pascal *TREE_HAS_SIDE_EFFECTS_HOOK)(unsigned int);
extern unsigned int (far pascal *EXPAND_INC_DEC_HOOK)(unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int,long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);

/* ---- GENERATE_BITFIELD_INC_DEC (listing ovr_1dd3_b1f8:22F0) ---- */
/* GENERATE_BITFIELD_INC_DEC: x++ or x-- (EXPR_OP 0x23/0x24; 19/20 are += and -=) on a
   bit-field. When the storage unit's address has side effects the node is rewritten
   through the hooks instead, so the address is evaluated once. Otherwise: copy the unit,
   add or subtract 1<<shift, mask to the field, clear the field in memory, OR the new bits
   in. With 'keep', the result is the old value (postfix) or the new one, extracted like
   GENERATE_BITFIELD_LOAD does. */
unsigned long far pascal GENERATE_BITFIELD_INC_DEC(unsigned int node,unsigned int keep)
{
    /* 1.01: declared in another order (TCC.EXE's frame: value -2, op -4, child -6,
       operand -0Ah, result -0Eh, temp -12h, mask -14h) */
    int value;
    unsigned int op;
    unsigned int child;
    unsigned long operand,result,temp;
    unsigned int mask;
    _SI=node;
    _ES=EXPR_POOL_SEG;
    _DI=ES_W(_SI,EXPR_LEFT);
    child=ES_W(_DI,EXPR_LEFT);
    if (TREE_HAS_SIDE_EFFECTS_HOOK(child)) {
        _ES=EXPR_POOL_SEG;
        if (ES_W(_SI,EXPR_OP)==EOP_ADD_ASSIGN || ES_W(_SI,EXPR_OP)==EOP_SUB_ASSIGN)
            return GENERATE_EXPRESSION(EXPAND_COMPOUND_ASSIGN_HOOK(_SI),keep);
        return GENERATE_EXPRESSION(EXPAND_INC_DEC_HOOK(_SI),keep);
    }
    _ES=EXPR_POOL_SEG;
    value=1<<ES_SC(_DI,EXPR_BIT_SHIFT);
    operand=GENERATE_EXPRESSION(child,1);
    _ES=EXPR_POOL_SEG;
    mask=((1<<ES_SC(_DI,EXPR_BIT_WIDTH))-1)<<ES_SC(_DI,EXPR_BIT_SHIFT);
    VOLATILE_HIGH(temp)=VOLATILE_HIGH(result)=0;
    /* 1.01: op 0x97 (2.0 0x98; TCC.EXE: mov ax,97h, twice) */
    VOLATILE_LOW(temp)=NEW_CODE_NODE(OPC_COPY_W,0,VOLATILE_LOW(operand),0);
    if (keep) {
        _ES=EXPR_POOL_SEG;
        if ((int)ES_W(_SI,EXPR_OP)>EOP_SUB_ASSIGN) VOLATILE_LOW(result)=NEW_CODE_NODE(OPC_COPY_W,0,VOLATILE_LOW(temp),0);
    }
    _ES=EXPR_POOL_SEG;
    if (ES_W(_SI,EXPR_OP)==EOP_POSTINC || ES_W(_SI,EXPR_OP)==EOP_ADD_ASSIGN) op=OPC_ADD_W;
    else op=OPC_SUB_W;
    VOLATILE_LOW(temp)=NEW_CODE_NODE(op,0,VOLATILE_LOW(temp),NEW_CONSTANT_NODE(OPC_CONST_W,(long)value));
    VOLATILE_LOW(temp)=NEW_CODE_NODE(OPC_AND_W,0,VOLATILE_LOW(temp),NEW_CONSTANT_NODE(OPC_CONST_W,(long)mask));
    operand=GENERATE_EXPRESSION(child,1);
    NEW_CODE_NODE(OPC_AND_W,COPF_IN_PLACE,VOLATILE_LOW(operand),NEW_CONSTANT_NODE(OPC_CONST_W,(long)(unsigned int)~mask));
    operand=GENERATE_EXPRESSION(child,1);
    NEW_CODE_NODE(OPC_OR_W,COPF_IN_PLACE,VOLATILE_LOW(operand),VOLATILE_LOW(temp));
    if (keep) {
        _ES=EXPR_POOL_SEG;
        if ((int)ES_W(_SI,EXPR_OP)<=EOP_SUB_ASSIGN) VOLATILE_LOW(result)=VOLATILE_LOW(temp);
        _ES=EXPR_POOL_SEG;
        _BX=ES_W(_DI,EXPR_KIND);
        if (EXPR_FLAGS[_BX]&KF_UNSIGNED) {
            value=(1<<ES_SC(_DI,EXPR_BIT_WIDTH))-1;
            VOLATILE_LOW(result)=NEW_SHIFT_NODE(VOLATILE_LOW(result),OPC_SHR_W,(int)ES_SC(_DI,EXPR_BIT_SHIFT));
            VOLATILE_LOW(result)=NEW_CODE_NODE(OPC_AND_W,0,VOLATILE_LOW(result),NEW_CONSTANT_NODE(OPC_CONST_W,(long)value));
        } else {
            _ES=EXPR_POOL_SEG;
            value=16-(ES_SC(_DI,EXPR_BIT_SHIFT)+ES_SC(_DI,EXPR_BIT_WIDTH));
            VOLATILE_LOW(result)=NEW_SHIFT_NODE(VOLATILE_LOW(result),OPC_SHL_W,value);
            _ES=EXPR_POOL_SEG;
            value=16-ES_SC(_DI,EXPR_BIT_WIDTH);
            VOLATILE_LOW(result)=NEW_SHIFT_NODE(VOLATILE_LOW(result),OPC_SAR_W,value);
        }
    }
    return result;
}

extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int, long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int, unsigned char, unsigned int, unsigned int);

/* ---- NEW_SHIFT_NODE (listing ovr_1dd3_b1f8:2541) ---- */
/* NEW_SHIFT_NODE: returns op 'start' shifted by shift op 'value' (0x45, 0x47 or 0x49) by
   'flag' bits, or 'start' itself when 'flag' is 0. */
unsigned int far pascal NEW_SHIFT_NODE(unsigned int start, unsigned int value, int flag)
{
    /* 1.01: no register parameters (TCC.EXE: no SI/DI saved, reads [bp+6], [bp+0Ah]) */
    if (flag == 0)
        return start;
    return NEW_CODE_NODE(value, 0, start, NEW_CONSTANT_NODE(OPC_CONST_B, (long)(int)flag));
}
