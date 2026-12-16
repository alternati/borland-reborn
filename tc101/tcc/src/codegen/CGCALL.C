/* target: ovr175_C208UNIT */
/* Role: calls and argument passing. Map of all sources: docs/SOURCE-MAP.md. */
/* Original CO075 (ovr_1dd7_b258) as one source. */
/* opts: -mm -G -O -Z -p -Y -a -y */
/* Overview: code ops for a function call node (GENERATE_EXPRESSION, CGEXPR.C, sends call
   nodes here through a stub). GENERATE_CALL first offers the call to
   GENERATE_INTRINSIC_CALL (INTRINS.C); otherwise it pushes the arguments, emits the call
   and the stack clean-up, and returns the result op pair (the value in AX, the high word
   or segment in DX for longs and far pointers (op 0xC2), floating results on the 8087
   stack (op 0xB2)). Arguments come as a left-leaning chain of EXPR_OP 0x2B nodes. Each
   argument is pushed as whole words (PUSH_ARGUMENT: two pushes for longs and far
   pointers, high word first; 8087 values and structs through SAVEREGS.C helpers), and the
   bytes pushed are counted. CALL_KIND_HOOK and CALL_ARG_SPLIT_HOOK describe the callee's
   type: kind 1 is a plain call whose arguments the caller removes, kind 4 an interrupt
   function (PUSHF, op 0x73, before the call); for other kinds part of the argument list,
   chosen by CALL_ARG_SPLIT_COUNT, is pushed in the opposite order and removed by the
   callee (probably the pascal convention). Code ops used (1.01's numbers; 2.0's are one
   higher): 0x93 PUSH word (0x92 for a char argument), 0x76/0x77 near/far direct call,
   0x74 near and 0x75 far indirect call, 0xAC 'ADD SP,n' after the call, 0xAD a no-code
   record of bytes the callee pops. The constant ops 6 and 5 with a register mask (0x1055
   for an ordinary call) emit no code; the mask is probably the set of registers a call
   destroys.
   1.01 has a calling kind 2.0 dropped: kind 3 passes up to four words of the callee-popped
   arguments in registers (COUNT_REGISTER_ARGUMENTS numbers them in EXPR_NODE_FLAGS2,
   GENERATE_REGISTER_ARGUMENT and LOAD_REGISTER_ARGUMENT generate them and load them with
   the ops of REGISTER_ARGUMENT_LOAD_OPS), and the call's mask is then made of the
   registers used (REGISTER_ARGUMENT_MASKS) and of those the result needs. */
#include <dos.h>
#include <stdlib.h>
#include "DATA.H"
#include "POOL.H"
#include "BACKEND.H"
#include "CODEOP.H"
#include "SYMKIND.H"



static unsigned int near pascal SPLIT_ARG_LIST_BY_COUNT(register unsigned int node);
static int near pascal COUNT_REGISTER_ARGUMENTS(register unsigned int node);
static int near pascal PUSH_ARGUMENT_LIST(unsigned int value);
static unsigned int near pascal NEXT_REGISTER_ARGUMENT(register unsigned int node);
static int near pascal PUSH_ARGUMENT_CHAIN(register unsigned int value);
static unsigned int near pascal EMIT_CALL_INSTRUCTION(register unsigned int value,unsigned int mask);
static void near pascal GENERATE_REGISTER_ARGUMENT(register unsigned int node);
static void near pascal LOAD_REGISTER_ARGUMENT(register unsigned int node);
extern unsigned int EXPR_POOL_SEG;
extern unsigned int REGISTER_ARGUMENT_MASKS[];          /* DS:4FDA (1.01 only) */
extern int (far pascal *CALL_KIND_HOOK)(unsigned int);
extern int (far pascal *CALL_ARG_SPLIT_HOOK)(unsigned int);
extern int (far pascal *FLAG_HOOK)(unsigned int);
extern unsigned int (far *SIZE_OF_TYPE_CHECKED_HOOK)(unsigned int);
extern long far pascal GENERATE_INTRINSIC_CALL_STUB(unsigned int,unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int,long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);

/* ---- GENERATE_CALL (listing ovr_1dd7_b258:2580) ---- */
#define LOW(v) (*((unsigned int near *)&(v)))
#define HIGH(v) (*(((unsigned int near *)&(v))+1))
/* GENERATE_CALL: generates call node 'input' (EXPR_LEFT the function, EXPR_RIGHT the
   argument chain) and returns its result op pair packed in a long; 'other' is passed on to
   the intrinsic generator. */
long far pascal GENERATE_CALL(unsigned int input,unsigned int other)
{
    /* 1.01: public (TCC.EXE has its overlay stub, 09C4:0020); 2.0: static. */
    /* 1.01: 'input' and 'child' live on the stack (2.0: register); SI and DI hold the
       register-argument walk and the call's register mask. */
    int count,flag,kind,count2,count1;
    long result;
    unsigned int size,child,value,saved;
    register unsigned int arg,mask;
    result=GENERATE_INTRINSIC_CALL_STUB(input,other);
    if(LOW(result)!=0) return result;
    kind=CALL_KIND_HOOK(EXPR_W(EXPR_W(input,EXPR_LEFT),EXPR_TYPE));
    /* 1.01: asks FLAG_HOOK too (the value is not used). */
    flag=FLAG_HOOK(EXPR_W(EXPR_W(input,EXPR_LEFT),EXPR_TYPE));
    CALL_ARG_SPLIT_COUNT=CALL_ARG_SPLIT_HOOK(EXPR_W(EXPR_W(input,EXPR_LEFT),EXPR_TYPE));
    count2=count1=0;
    value=EXPR_W(input,EXPR_RIGHT);
    child=0;
    /* 1.01: the mask constant (op 6) comes after the split, once the mask is known. */
    if(EXPR_W(input,EXPR_RIGHT)!=0) {
        if(kind!=CC_CDECL) {
            child=SPLIT_ARG_LIST_BY_COUNT(value);
            if(CALL_ARG_SPLIT_COUNT<0) {
                if(EXPR_W(child,EXPR_OP)==EOP_LIST) {
                    saved=child;
                    child=EXPR_W(saved,EXPR_LEFT);
                    EXPR_W(saved,EXPR_LEFT)=0;
                } else child=0;
            } else value=0;
        }
        if(kind==CC_REGISTER) {
            /* 1.01: register arguments. */
            count=COUNT_REGISTER_ARGUMENTS(child);
            mask=0;
            while(count>0) mask|=REGISTER_ARGUMENT_MASKS[--count];
            switch(EXPR_W(input,EXPR_KIND)) {
            case TK_STRUCT: case TK_UNION:
                size=SIZE_OF_TYPE_CHECKED_HOOK(EXPR_W(input,EXPR_TYPE));
                if(size==4) mask|=5;
                else if(size<=2) mask|=1;
                break;
            default:
                mask|=1;
                break;
            case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
                mask|=5;
                break;
            }
            NEW_CONSTANT_NODE(OPC_LOST_REGS,(long)mask);
            count1+=PUSH_ARGUMENT_LIST(value);
            count2+=PUSH_ARGUMENT_CHAIN(child);
            while((arg=NEXT_REGISTER_ARGUMENT(child))!=0) GENERATE_REGISTER_ARGUMENT(arg);
            for(arg=child;arg && EXPR_W(arg,EXPR_OP)==EOP_LIST;arg=EXPR_W(arg,EXPR_LEFT))
                EXPR_B(EXPR_W(arg,EXPR_RIGHT),EXPR_NODE_FLAGS2)=-EXPR_B(EXPR_W(arg,EXPR_RIGHT),EXPR_NODE_FLAGS2);
            if(arg) EXPR_B(arg,EXPR_NODE_FLAGS2)=-EXPR_B(arg,EXPR_NODE_FLAGS2);
            while((arg=NEXT_REGISTER_ARGUMENT(child))!=0) LOAD_REGISTER_ARGUMENT(arg);
        } else {
            mask=0x1055;
            NEW_CONSTANT_NODE(OPC_LOST_REGS,(long)mask);
            count1+=PUSH_ARGUMENT_LIST(value);
            count2+=PUSH_ARGUMENT_CHAIN(child);
        }
    } else {
        if(kind!=CC_REGISTER) mask=0x1055;
        else mask=0;
        NEW_CONSTANT_NODE(OPC_LOST_REGS,(long)mask);
    }
    LOW(result)=EMIT_CALL_INSTRUCTION(EXPR_W(input,EXPR_LEFT),mask);
    HIGH(result)=0;
    switch(EXPR_W(input,EXPR_KIND)) {
    case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
        HIGH(result)=NEW_CONSTANT_NODE(OPC_FROM_DX,0L);        /* 1.01: 2.0's 0xC3 */
        break;
    case TK_FLOAT: case TK_DOUBLE: case TK_LDOUBLE:
        LOW(result)=NEW_CODE_NODE(OPC_FPU_RESULT,0,0,0);          /* 1.01: 2.0's 0xB3 */
        break;
    }
    /* count2: bytes the callee removes (only recorded); count1: bytes the caller removes. */
    if(count2) NEW_CONSTANT_NODE(OPC_CALLEE_POPPED,(long)count2);    /* 1.01: 2.0's 0xAE */
    if(count1) NEW_CONSTANT_NODE(OPC_ADD_SP,(long)count1);    /* 1.01: 2.0's 0xAD */
    return result;
}
#undef LOW
#undef HIGH

extern unsigned int EXPR_POOL_SEG;

/* ---- SPLIT_ARG_LIST_BY_COUNT (listing ovr_1dd7_b258:26E0) ---- */
/* SPLIT_ARG_LIST_BY_COUNT: walks down the left spine of argument chain 'node', counting
   CALL_ARG_SPLIT_COUNT down once per argument from the innermost one outwards, and
   returns the chain node where the count runs out (or the innermost result once it is
   negative); GENERATE_CALL splits the list there. */
static unsigned int near pascal SPLIT_ARG_LIST_BY_COUNT(register unsigned int node)
{
    unsigned int result;

    if (*(unsigned int far *)MK_FP(EXPR_POOL_SEG, node) == EOP_LIST) {
        result = SPLIT_ARG_LIST_BY_COUNT(((unsigned int far *)MK_FP(EXPR_POOL_SEG, node))[5]);
        if (CALL_ARG_SPLIT_COUNT >= 0) {
            CALL_ARG_SPLIT_COUNT--;
            return node;
        }
        return result;
    }
    CALL_ARG_SPLIT_COUNT--;
    return node;
}

/* ---- COUNT_REGISTER_ARGUMENTS (1.01 only) ---- */
/* COUNT_REGISTER_ARGUMENTS: numbers the arguments of chain 'node' that go in registers,
   from the innermost (first) one outwards, storing each one's first register number + 1 in
   its EXPR_NODE_FLAGS2 byte; a word takes one register, a long or far pointer two; floats
   and structs never, and the count stops at four. Returns the registers used. */
static int near pascal COUNT_REGISTER_ARGUMENTS(register unsigned int node)
{
    int count;
    if(EXPR_W(node,EXPR_OP)==EOP_LIST) {
        count=COUNT_REGISTER_ARGUMENTS(EXPR_W(node,EXPR_LEFT));
        node=EXPR_W(node,EXPR_RIGHT);
    } else count=0;
    if(count>3) return count;
    switch(EXPR_W(node,EXPR_KIND)) {
    default:
        EXPR_B(node,EXPR_NODE_FLAGS2)=count+1;
        return count+1;
    case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
        if(count>2) return count;
        EXPR_B(node,EXPR_NODE_FLAGS2)=count+1;
        return count+2;
    case TK_FLOAT: case TK_DOUBLE: case TK_LDOUBLE: case TK_STRUCT: case TK_UNION:
        break;
    }
    return count;
}

static unsigned int near pascal ARGUMENT_STACK_SIZE(unsigned int node);
static void near pascal PUSH_ARGUMENT(register unsigned int value);
extern unsigned int EXPR_POOL_SEG;

/* ---- PUSH_ARGUMENT_LIST (listing ovr_1dd7_b258:271A) ---- */
/* PUSH_ARGUMENT_LIST: pushes the arguments of chain 'value' right operand first (the last
   argument first, as C wants) and returns the number of bytes pushed, each argument
   rounded up to whole words. */
static int near pascal PUSH_ARGUMENT_LIST(unsigned int value)
{
    /* 1.01: 'value' is not a register parameter (it is copied to DI). */
    register unsigned int total;
    if(!value)
        return 0;
    if(*(unsigned int far *)MK_FP(EXPR_POOL_SEG,value)==EOP_LIST) {
        total=PUSH_ARGUMENT_LIST(*(unsigned int far *)MK_FP(EXPR_POOL_SEG,value+EXPR_RIGHT));
        total+=PUSH_ARGUMENT_LIST(*(unsigned int far *)MK_FP(EXPR_POOL_SEG,value+EXPR_LEFT));
    } else {
        total=ARGUMENT_STACK_SIZE(value);
        PUSH_ARGUMENT(value);
        if(total&1)
            ++total;
    }
    return total;
}

/* ---- NEXT_REGISTER_ARGUMENT (1.01 only) ---- */
/* NEXT_REGISTER_ARGUMENT: the argument of chain 'node' still to be done (EXPR_NODE_FLAGS2
   positive) with the largest register need (EXPR_NODE_FLAGS, sign dropped), or 0. */
static unsigned int near pascal NEXT_REGISTER_ARGUMENT(register unsigned int node)
{
    register unsigned int found;
    if(!node) return 0;
    if(EXPR_W(node,EXPR_OP)==EOP_LIST) {
        found=NEXT_REGISTER_ARGUMENT(EXPR_W(node,EXPR_LEFT));
        node=EXPR_W(node,EXPR_RIGHT);
    } else found=0;
    if(EXPR_SC(node,EXPR_NODE_FLAGS2)<=0) return found;
    if(!found) return node;
    if(abs(EXPR_SC(node,EXPR_NODE_FLAGS))>abs(EXPR_SC(found,EXPR_NODE_FLAGS))) return node;
    return found;
}

extern unsigned int EXPR_POOL_SEG;

/* ---- PUSH_ARGUMENT_CHAIN (listing ovr_1dd7_b258:2767) ---- */
/* PUSH_ARGUMENT_CHAIN: the same in the opposite order (left operand first); arguments
   whose EXPR_NODE_FLAGS2 byte is set are skipped. */
static int near pascal PUSH_ARGUMENT_CHAIN(register unsigned int value)
{
    unsigned int result;

    if (!value)
        return 0;
    if (*((unsigned int far *)MK_FP(EXPR_POOL_SEG, value)) == EOP_LIST) {
        result = PUSH_ARGUMENT_CHAIN(*((unsigned int far *)MK_FP(EXPR_POOL_SEG, value + EXPR_LEFT)));
        result += PUSH_ARGUMENT_CHAIN(*((unsigned int far *)MK_FP(EXPR_POOL_SEG, value + EXPR_RIGHT)));
        return result;
    }
    if (*((unsigned char far *)MK_FP(EXPR_POOL_SEG, value + EXPR_NODE_FLAGS2)) != 0)
        return 0;
    result = ARGUMENT_STACK_SIZE(value);
    PUSH_ARGUMENT(value);
    if (result & 1)
        result++;
    return result;
}

extern unsigned int EXPR_POOL_SEG;
extern int (far pascal *CALL_KIND_HOOK)(unsigned int);
extern int (far pascal *FLAG_HOOK)(unsigned int);
extern unsigned long far pascal GENERATE_EXPRESSION(unsigned int,unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int,long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);
extern unsigned int far pascal NEW_VARIABLE_NODE(unsigned int,unsigned int,unsigned int,unsigned char);

/* ---- EMIT_CALL_INSTRUCTION (listing ovr_1dd7_b258:27C3) ---- */
#define LOW(v) (((volatile unsigned int near *)&(v))[0])
#define HIGH(v) (((volatile unsigned int near *)&(v))[1])
/* EMIT_CALL_INSTRUCTION: emits the call itself for function expression 'value' and
   returns the call op; 'mask' is the call's register mask (GENERATE_CALL). A call through
   a pointer (EXPR_OP 0x31): a near pointer to a far function gets PUSH CS and a near
   indirect call; a far pointer gets op 0x75. A direct call names the function symbol in a
   near or far call op (FLAG_HOOK bit 1: far function). */
static unsigned int near pascal EMIT_CALL_INSTRUCTION(register unsigned int value,unsigned int mask)
{
    /* 1.01: the mask is a parameter (2.0: the constant 0x1055), and a far pointer held in a
       variable is not forced to memory (2.0's VAR_FLAGS 4). */
    unsigned int size,flag;
    unsigned long operand;
    register unsigned int result;
    size=CALL_KIND_HOOK(EXPR_W(value,EXPR_TYPE));
    flag=FLAG_HOOK(EXPR_W(value,EXPR_TYPE))&1;
    if (EXPR_W(value,EXPR_OP)==EOP_DEREF) {
        value=EXPR_W(value,EXPR_LEFT);
        NEW_CONSTANT_NODE(OPC_CALL_REGS,(long)mask);
        operand=GENERATE_EXPRESSION(value,1);
        if (size==4) NEW_CODE_NODE(OPC_PUSHF,0,0,0);
        if (EXPR_W(value,EXPR_KIND)==TK_NEAR_PTR) {
            if (flag) NEW_CODE_NODE(OPC_PUSH_W,0,NEW_CODE_NODE(OPC_REG_W,0,REG_CS,0),0);
            result=NEW_CODE_NODE(OPC_CALL_IND_NEAR,0,LOW(operand),0);
        } else if (!flag) {
            result=NEW_CODE_NODE(OPC_CALL_IND_NEAR,0,LOW(operand),0);
        } else {
            result=NEW_CODE_NODE(OPC_CALL_IND_FAR,0,LOW(operand),HIGH(operand));
        }
    } else {
        if (size==4) NEW_CODE_NODE(OPC_PUSHF,0,0,0);
        result=NEW_VARIABLE_NODE(flag?OPC_CALL_FAR:OPC_CALL_NEAR,EXPR_W(value,EXPR_LEFT),mask,EXPR_B(value,EXPR_QUAL_FLAGS));
    }
    return result;
}
#undef LOW
#undef HIGH

extern unsigned int EXPR_POOL_SEG;
extern unsigned int (far *SIZE_OF_TYPE_CHECKED_HOOK)(unsigned int);

/* ---- ARGUMENT_STACK_SIZE (listing ovr_1dd7_b258:292B) ---- */
/* ARGUMENT_STACK_SIZE: size of argument 'node''s type (word 4 is EXPR_TYPE), rounded up
   to an even number of bytes. */
static unsigned int near pascal ARGUMENT_STACK_SIZE(unsigned int node)
{
    /* 1.01: 'node' is not a register parameter. */
    return (SIZE_OF_TYPE_CHECKED_HOOK(EXPR_W(node,EXPR_TYPE)) + 1) & 0xFFFE;
}

static void near pascal PUSH_ADDRESS_ARGUMENT(register unsigned int input);
extern unsigned int EXPR_POOL_SEG;
extern unsigned int (far pascal *GET_TYPE_FLAGS_ALT_HOOK)(unsigned int);
extern unsigned long far pascal GENERATE_EXPRESSION(unsigned int,unsigned int);
extern signed char far pascal SEGMENT_REGISTER_CODE(unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int,long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);
extern void far pascal PUSH_FLOAT_ARGUMENT(unsigned int);
extern int far pascal PUSH_STRUCT_VALUE(unsigned int);

/* ---- PUSH_ARGUMENT (listing ovr_1dd7_b258:2949) ---- */
#define LOW(v) (((volatile unsigned int near *)&(v))[0])
#define HIGH(v) (((volatile unsigned int near *)&(v))[1])
/* PUSH_ARGUMENT: generates argument 'value' and pushes it. Special cases for 32-bit
   values: '&x' as a far pointer pushes segment and offset of x without computing it
   (PUSH_ADDRESS_ARGUMENT); op 45 (0x2D, probably a segment:offset pair) pushes both parts;
   a near pointer cast to far (op 53 = 0x35, a cast) pushes the segment register its type
   implies, then the offset; a _seg value cast to far pushes it and offset 0. A struct
   argument that PUSH_STRUCT_VALUE reports as fitting a scalar is pushed again as that
   scalar. Taking the address of a floating object sets CODE_OUTPUT_FLAGS bit 2 (probably
   'floating point used'). */
static void near pascal PUSH_ARGUMENT(register unsigned int value)
{
    signed char reg;
    unsigned long operand;
    if (EXPR_W(value,EXPR_OP)==EOP_ADDR) {
        if (EXPR_FLAGS[EXPR_W(EXPR_W(value,EXPR_LEFT),EXPR_KIND)]&KF_FLOATING) CODE_OUTPUT_FLAGS|=2;
    }
again:
    switch(EXPR_W(value,EXPR_KIND)) {
    case TK_FAR_PTR: case TK_HUGE_PTR:
        if (EXPR_W(value,EXPR_OP)==EOP_ADDR) {
            PUSH_ADDRESS_ARGUMENT(EXPR_W(value,EXPR_LEFT));
            break;
        }
        if (EXPR_W(value,EXPR_OP)==EOP_SEG_OFFSET) {
            PUSH_ARGUMENT(EXPR_W(value,EXPR_LEFT));
            PUSH_ARGUMENT(EXPR_W(value,EXPR_RIGHT));
            break;
        }
    case TK_LONG: case TK_ULONG:
        if (EXPR_W(value,EXPR_OP)==EOP_CAST && EXPR_W(EXPR_W(value,EXPR_LEFT),EXPR_KIND)==TK_NEAR_PTR) {
            value=EXPR_W(value,EXPR_LEFT);
            reg=SEGMENT_REGISTER_CODE(GET_TYPE_FLAGS_ALT_HOOK(EXPR_W(value,EXPR_TYPE)));
            NEW_CODE_NODE(OPC_PUSH_W,0,NEW_CODE_NODE(OPC_REG_W,0,(int)reg,0),0);     /* 1.01: 2.0's 0x94 */
            operand=GENERATE_EXPRESSION(value,1);
            NEW_CODE_NODE(OPC_PUSH_W,0,LOW(operand),0);
        } else if (EXPR_W(value,EXPR_OP)==EOP_CAST && EXPR_W(EXPR_W(value,EXPR_LEFT),EXPR_KIND)==TK_SEG_PTR) {
            operand=GENERATE_EXPRESSION(EXPR_W(value,EXPR_LEFT),1);
            NEW_CODE_NODE(OPC_PUSH_W,0,LOW(operand),0);
            LOW(operand)=NEW_CONSTANT_NODE(OPC_CONST_W,0L);
            NEW_CODE_NODE(OPC_PUSH_W,0,LOW(operand),0);
        } else {
            operand=GENERATE_EXPRESSION(value,1);
            NEW_CODE_NODE(OPC_PUSH_W,0,HIGH(operand),0);
            NEW_CODE_NODE(OPC_PUSH_W,0,LOW(operand),0);
        }
        break;
    case TK_SHORT: case TK_USHORT: case TK_INT: case TK_UINT: case TK_NEAR_PTR: case TK_SEG_PTR:
        operand=GENERATE_EXPRESSION(value,1);
        NEW_CODE_NODE(OPC_PUSH_W,0,LOW(operand),0);
        break;
    case TK_CHAR: case TK_UCHAR:
        operand=GENERATE_EXPRESSION(value,1);
        NEW_CODE_NODE(OPC_PUSH_B,0,LOW(operand),0);                   /* 1.01: 2.0's 0x93 */
        break;
    case TK_FLOAT: case TK_DOUBLE: case TK_LDOUBLE:
        PUSH_FLOAT_ARGUMENT(value);
        break;
    case TK_STRUCT: case TK_UNION:
        if (PUSH_STRUCT_VALUE(value)) goto again;
        break;
    }
}
#undef LOW
#undef HIGH

extern unsigned int EXPR_POOL_SEG;
extern unsigned long far pascal GENERATE_EXPRESSION(unsigned int,unsigned int);

/* ---- GENERATE_REGISTER_ARGUMENT (1.01 only) ---- */
#define LOW(v) (((volatile unsigned int near *)&(v))[0])
#define HIGH(v) (((volatile unsigned int near *)&(v))[1])
/* GENERATE_REGISTER_ARGUMENT: generates register argument 'node' (marking it done by
   negating its EXPR_NODE_FLAGS2 number) and keeps its result op pair in the node's
   operand words. */
static void near pascal GENERATE_REGISTER_ARGUMENT(register unsigned int node)
{
    unsigned long operand;
    EXPR_B(node,EXPR_NODE_FLAGS2)=-EXPR_B(node,EXPR_NODE_FLAGS2);
    operand=GENERATE_EXPRESSION(node,1);
    EXPR_W(node,EXPR_LEFT)=LOW(operand);
    EXPR_W(node,EXPR_RIGHT)=HIGH(operand);
}
#undef LOW
#undef HIGH

extern unsigned int EXPR_POOL_SEG;
extern unsigned char REGISTER_ARGUMENT_LOAD_OPS[];      /* DS:4FD0 (1.01 only) */
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);

/* ---- LOAD_REGISTER_ARGUMENT (1.01 only) ---- */
/* LOAD_REGISTER_ARGUMENT: loads the result op pair GENERATE_REGISTER_ARGUMENT kept in
   'node' into its registers (number EXPR_NODE_FLAGS2, and the next one for the high
   word), with the load ops of REGISTER_ARGUMENT_LOAD_OPS. */
static void near pascal LOAD_REGISTER_ARGUMENT(register unsigned int node)
{
    register int reg;
    reg=EXPR_SC(node,EXPR_NODE_FLAGS2);
    EXPR_B(node,EXPR_NODE_FLAGS2)=-EXPR_B(node,EXPR_NODE_FLAGS2);
    if(EXPR_W(node,EXPR_RIGHT))
        NEW_CODE_NODE(REGISTER_ARGUMENT_LOAD_OPS[reg+1],0,EXPR_W(node,EXPR_RIGHT),0);
    NEW_CODE_NODE(REGISTER_ARGUMENT_LOAD_OPS[reg],0,EXPR_W(node,EXPR_LEFT),0);
}

extern unsigned int EXPR_POOL_SEG;
extern unsigned int far pascal NEW_VARIABLE_NODE(unsigned int,unsigned int,unsigned int,unsigned char);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int,long);

/* ---- PUSH_ADDRESS_ARGUMENT (listing ovr_1dd7_b258:2B55) ---- */
/* PUSH_ADDRESS_ARGUMENT: pushes the far address of object 'input': for a global symbol
   (op 1) its segment (op 12) and offset (op 13); for others SS (register 15) and the
   offset: of the object (op 13), or for expression op 7 the parameter-area address
   (op 14, probably the address of the variable arguments). */
static void near pascal PUSH_ADDRESS_ARGUMENT(register unsigned int input)
{
    register unsigned int result;
    if(EXPR_W(input,EXPR_OP)==EOP_SYMBOL) {
        result=NEW_VARIABLE_NODE(OPC_ADDR_SEG,EXPR_W(input,EXPR_LEFT),0,EXPR_B(input,EXPR_QUAL_FLAGS));
        NEW_CODE_NODE(OPC_PUSH_W,0,result,0);
        result=NEW_VARIABLE_NODE(OPC_ADDR_OFF,EXPR_W(input,EXPR_LEFT),EXPR_W(input,EXPR_RIGHT),EXPR_B(input,EXPR_QUAL_FLAGS));
    } else {
        if(EXPR_W(input,EXPR_OP)==EOP_ELLIPSIS) {
            NEW_CODE_NODE(OPC_PUSH_W,0,NEW_CODE_NODE(OPC_REG_W,0,REG_SS,0),0);
            result=NEW_CONSTANT_NODE(OPC_PARAMS_ADDR,0L);
        } else {
            NEW_CODE_NODE(OPC_PUSH_W,0,NEW_CODE_NODE(OPC_REG_W,0,REG_SS,0),0);
            result=NEW_VARIABLE_NODE(OPC_ADDR_OFF,EXPR_W(input,EXPR_LEFT),EXPR_W(input,EXPR_RIGHT),EXPR_B(input,EXPR_QUAL_FLAGS));
        }
    }
    NEW_CODE_NODE(OPC_PUSH_W,0,result,0);
}
