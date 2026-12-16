/* target: ovr173_C223UNIT */
/* Role: code generation: maps an expression node to its code operation number through
   operand-kind tables; probably refines register-variable operands. Entry points:
   CODE_OP_FOR_NODE. Map of all sources: docs/SOURCE-MAP.md. */
/* Original CO073 (ovr_1dd0_b1e7) as one source. */
/* opts: -mm -G -O -Z -p -Y -a */
/* Overview: two table lookups of the code generator. CODE_OP_FOR_NODE picks the code op
   for an expression node: code ops come in families, one per expression operator, with
   one member per value type, so the op is OPERAND_BASE_BY_KIND[operator] plus an offset
   by the node's value kind (EXPR_KIND) from LEAF_OPCODE_KIND_OFFSET (leaves: operators up
   to 7 and EOP_DEREF 0x31) or OPER_OPCODE_KIND_OFFSET (operators). Note that
   OPERAND_BASE_BY_KIND is indexed by operator, not by kind. REFINE_KIND_10_OPERAND is
   called by the register allocator (REGALLOC.C; in 1.01 it is REFINE_KIND_10_OPERAND_STUB itself) to
   make register class 10 of an operand more precise. The _DL register code
   and the '_DL=_DL' line are shapes kept for byte matching. */
#include <dos.h>
#include "DATA.H"
#include "POOL.H"
#include "BACKEND.H"
#include "CODEOP.H"
#include "SYMKIND.H"



extern unsigned int EXPR_POOL_SEG;

/* ---- CODE_OP_FOR_NODE (listing ovr_1dd0_b1e7:1E70) ---- */
/* CODE_OP_FOR_NODE: returns the code op number for expression node 'value' (operator
   EXPR_OP, value kind EXPR_KIND). Used by the expression generators (CGEXPR.C, CGOPER.C,
   SAVEREGS.C and others) before building the op with NEW_CODE_NODE. */
/* 1.01: value is read from the stack (mov bx,[bp+6]) and index is the second register
   variable (mov di,[es:bx+2]); 2.0 copies value into DI and keeps index in CX. */
unsigned int far pascal CODE_OP_FOR_NODE(unsigned int value)
{
    register unsigned int kind,index;
    kind=((unsigned int far *)MK_FP(EXPR_POOL_SEG,value))[0];
    index=((unsigned int far *)MK_FP(EXPR_POOL_SEG,value))[1];
    if((int)kind<=EOP_ELLIPSIS || kind==EOP_DEREF)
        return OPERAND_BASE_BY_KIND[kind]+LEAF_OPCODE_KIND_OFFSET[index];
    return OPERAND_BASE_BY_KIND[kind]+OPER_OPCODE_KIND_OFFSET[index];
}

extern unsigned int VARIABLE_TABLE_SEG;

/* ---- REFINE_KIND_10_OPERAND (listing ovr_1dd0_b1e7:1EB3) ---- */
/* REFINE_KIND_10_OPERAND: 'kind' is an operand's register class from the op table and
   'value' the operand op number. Classes other than 10 come back unchanged. For class 10
   (probably 'an address register') the result depends on what the operand is: 13 when it
   is already in SI or DI (a register variable leaf 16 or a register op 8; probably the
   index-register class), 32 when it is a variable leaf 13 of an auto (5) or parameter (6),
   otherwise 14.
   1.01: public, with its own overlay stub entry (09BC:0025), so it carries the name
   REGALLOC.C calls and symbols.tsv has, REFINE_KIND_10_OPERAND_STUB (2.0: a static
   REFINE_KIND_10_OPERAND); kind and value are read from the stack (cmp word [bp+8],0Ah;
   cmp word [bp+6],0) where 2.0 copies them into DI and CX. */
unsigned int far pascal REFINE_KIND_10_OPERAND_STUB(unsigned int kind,unsigned int value)
{
    if(kind!=10) return kind;
    if(value==0) goto fallback;
    _SI=value<<2;
    _ES=CODE_OP_POOL_SEG;
    if(ES_B(_SI,COP_OPCODE)==OPC_VAR_W) {
        _ES=CODE_OPERAND_POOL_SEG;_BX=ES_W(_SI,OPND_VARIABLE);_ES=VARIABLE_TABLE_SEG;
        if(ES_B(_BX,VAR_FLAGS)&VARF_IN_REGISTER) {
            _ES=CODE_OPERAND_POOL_SEG;_BX=ES_W(_SI,OPND_VARIABLE);_ES=VARIABLE_TABLE_SEG;
            _AL=ES_B(_BX,VAR_REGISTER);_DL=_AL;
            if(_DL==REG_SI || _DL==REG_DI) return 13;
            /* Retain the separate fallback edge without emitted instructions. */
            _DL=_DL;
            goto fallback;
        }
    }
    _ES=CODE_OP_POOL_SEG;
    if(ES_B(_SI,COP_OPCODE)==OPC_REG_W) {
        _ES=CODE_OPERAND_POOL_SEG;_AL=ES_B(_SI,OPND_REGISTER);_DL=_AL;
        if(_DL==REG_SI || _DL==REG_DI) return 13;
    }
    _ES=CODE_OP_POOL_SEG;
    if(ES_B(_SI,COP_OPCODE)==OPC_ADDR_OFF) {
        _ES=CODE_OPERAND_POOL_SEG;_BX=ES_W(_SI,OPND_VARIABLE);_ES=VARIABLE_TABLE_SEG;
        if(ES_B(_BX,VAR_SYMBOL_KIND)==SC_AUTO) goto thirtytwo;
        _ES=CODE_OPERAND_POOL_SEG;_BX=ES_W(_SI,OPND_VARIABLE);_ES=VARIABLE_TABLE_SEG;
        if(ES_B(_BX,VAR_SYMBOL_KIND)==SC_PARAM) {
thirtytwo:
            return 32;
        }
    }
fallback:
    return 14;
}

/* 1.01: two more publics end this module (TCC.EXE ovr173 0xFA and 0x11F, each with an
   overlay stub entry: 09BC:002F and 09BC:0020); 2.0 has neither. Their names are
   descriptive, not recovered. */
/* HIGHEST_SET_BIT: the highest set bit of 'value' as a mask, or 0 when value is 0. */
unsigned int far pascal HIGHEST_SET_BIT(register unsigned int value)
{
    register unsigned int bit;
    if(value==0) return value;
    for(bit=0x8000;;bit>>=1)
        if(bit&value) return bit;
}

/* LOWEST_SET_BIT: the lowest set bit of 'value' as a mask, or 0 when value is 0. */
unsigned int far pascal LOWEST_SET_BIT(register unsigned int value)
{
    register unsigned int bit;
    if(value==0) return value;
    for(bit=1;;bit<<=1)
        if(bit&value) return bit;
}
