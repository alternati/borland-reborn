/* target: ovr172_R7MAIN */
/* opts: -mm -G -O -Z -p -Y -a -y */
/* Role: code generation: GENERATE_OPERATOR generates code for one operator node through the
   OPERATOR_RULES table, sending conversions to GENERATE_CONVERSION. Entry points:
   GENERATE_OPERATOR. Map of all sources: docs/SOURCE-MAP.md. */
/* Overview: the table-driven core of expression code generation. GENERATE_EXPRESSION
   (CGEXPR.C) handles the special shapes itself and sends ordinary operator and leaf nodes
   here. GENERATE_OPERATOR generates the operands (binary operators 8..0x2D both, the left
   one first when EXPR_NODE_FLAGS is negative, see LABEL_REGISTER_NEED; unary operators
   0x2E..0x32 the left one), then looks up a rule number in OPERATOR_RULES
   (operator*21+value kind) and builds the code ops for that rule. Results are op pairs
   (EmissionPair, EMITMAIN.H): words.low the value or low word, words.high the high word
   or segment.
   Probable meanings of the code ops used: 0x1D/0x24 and 0x26/0x30 the low and high halves
   of a 32-bit add (ADD/ADC) and subtract (SUB/SBB), with COP_FLAGS 0x10 on the low half
   and 0x20 on the high half (2 added for in-place forms); 0x9B/0x9C MOV byte/word;
   0x97/0x98 a copy into a register; 0xAA/0xAB/0xAC zero extension, CBW and CWD; 0x45 SHL
   word; 0x51 NEG, 0x59 INC, 0x52 and 0x54 NOT; 0xB5 and 0xB6 load a 32-bit pair into DX:AX
   and CX:BX, 0xBD a count into CL, for run-time helper calls whose result comes back in
   AX (op 0xC2) and DX (op 0xC3). Register ops 8 with 13 and 15 are DS and SS, register op 7
   with 1 is AH. Helper names are near pointers into DS (0x3F5C probably __AHSHIFT, the
   huge-pointer segment step used when HUGE_PTR_AHSHIFT_MODE is set; 0x3F66..0x3F8A the
   huge-pointer and struct-copy helpers); 0x1055 and 0x1040 are probably the registers each
   helper call destroys.
   2.0's source has the six helper names chosen by ?: (0x3F66..0x3F84) as numbers, since
   names change BC 2.0's code there; 1.01's compiler gives the same code for both. */
/* 1.01: the op numbers above are 2.0's; in this file every op >= 0x75 is one lower (2.0
   inserted op 0x74). 1.01 has no __AHSHIFT mode: huge pointer arithmetic always calls a
   helper, and the helper names are padd@, psub@, psba@, pada@, psbp@ and scopy@ at
   DS:3B7A..3B98 (one psbp@, no __AHSHIFT string). */
/* Complete main emitter, including its genuine 100-byte switch suffix. */
#include <dos.h>
#include "EMITMAIN.H"
#include "MSG.H"
#include "POOL.H"
#include "BACKEND.H"
#include "CODEOP.H"
extern char near STR_PADD[],near STR_PSUB[],near STR_PSBA[],near STR_PADA[],near STR_PSBP[];
#define PAYLOAD_WORD(n,o) (*(unsigned int far *)MK_FP(CODE_OPERAND_POOL_SEG,(n)*4+(o)))
#define INSTRUCTION_FLAGS(n) (*(unsigned char far *)MK_FP(CODE_OP_POOL_SEG,(n)*4+1))

/* GENERATE_OPERATOR: generates operator or leaf node 'input' (casts, op 0x35, go to
   GENERATE_CONVERSION) and returns its result op pair packed in a long. Unknown rules
   report MSG_IRREDUCIBLE_EXPRESSION. */
unsigned long far pascal GENERATE_OPERATOR(unsigned int input)
{
    /* 1.01: 'item' is a stack word ([bp-10h]) and 'chain' the second register (DI, case
       50); 'child' is the first local ([bp-2]). */
    unsigned int child;
    EmissionPair left;
    EmissionPair right;
    unsigned int first;
    unsigned int second;
    unsigned int item;
    EmissionPair result;
    EmissionPair pointer_operand;
    EmissionPair integer_operand;
    register unsigned int node=input;
    register unsigned int chain;

    if(EXPR_W(node,EXPR_OP)==EOP_CAST)
        return GENERATE_CONVERSION(node);
    if((int)EXPR_W(node,EXPR_OP)>EOP_ELLIPSIS && (int)EXPR_W(node,EXPR_OP)<=EOP_SEG_OFFSET) {
        if(EXPR_SC(node,EXPR_NODE_FLAGS)<0) {
            left.value=GENERATE_EXPRESSION(EXPR_W(node,EXPR_LEFT),1);
            right.value=GENERATE_EXPRESSION(EXPR_W(node,EXPR_RIGHT),1);
        } else {
            right.value=GENERATE_EXPRESSION(EXPR_W(node,EXPR_RIGHT),1);
            left.value=GENERATE_EXPRESSION(EXPR_W(node,EXPR_LEFT),1);
        }
    } else if((int)EXPR_W(node,EXPR_OP)>EOP_SEG_OFFSET && (int)EXPR_W(node,EXPR_OP)<=EOP_ADDR) {
        left.value=GENERATE_EXPRESSION(EXPR_W(node,EXPR_LEFT),1);
        /* 1.01: TCC.EXE keeps this call (0x0076..0x008C) instead of cross-jumping the
           binary operators' identical last statement into it: built with -y, whose
           line-number ops keep the two tails apart (without -y they are merged). */
    }
    result.words.low=result.words.high=0;
    switch(OPERATOR_RULES[EXPR_W(node,EXPR_OP)*21+EXPR_W(node,EXPR_KIND)]) {
    default:
        REPORT_FATAL(MSG_IRREDUCIBLE_EXPRESSION);
        /* fall through */
    /* Leaves. 2: a variable, as a leaf op of its kind; when EXPR_QUAL_FLAGS has 0x10 it is
       read indirectly through its offset (op 13) and segment (op 12). 3: a 32-bit variable,
       two words (the high word at offset +2). 4: a register pseudo-variable (_AX and the
       like; SYMBOL_INDEX_HOOK gives the register, 0xFFFF for _FLAGS, which is read by
       PUSHF): a register op 7 (byte) or 8 (word), and the register is marked used. 5: the far
       address of a static (offset and segment). 6-8: integer, long and floating constants.
       9: the far address of a stack variable (offset and SS). */
    case 2:
        if(EXPR_W(node,EXPR_QUAL_FLAGS)&0x10) {
            first=NEW_VARIABLE_NODE(OPC_ADDR_OFF,EXPR_W(node,EXPR_LEFT),EXPR_W(node,EXPR_RIGHT),EXPR_B(node,EXPR_QUAL_FLAGS));
            second=NEW_VARIABLE_NODE(OPC_ADDR_SEG,EXPR_W(node,EXPR_LEFT),0,EXPR_B(node,EXPR_QUAL_FLAGS));
            result.words.low=NEW_CODE_NODE(LEAF_OPCODE_KIND_OFFSET[EXPR_W(node,EXPR_KIND)]+0x15,0,first,second);
        } else
            result.words.low=NEW_VARIABLE_NODE(CODE_OP_FOR_NODE(node),EXPR_W(node,EXPR_LEFT),EXPR_W(node,EXPR_RIGHT),EXPR_B(node,EXPR_QUAL_FLAGS));
        break;
    case 3:
        if(EXPR_W(node,EXPR_QUAL_FLAGS)&0x10) {
            first=NEW_VARIABLE_NODE(OPC_ADDR_OFF,EXPR_W(node,EXPR_LEFT),EXPR_W(node,EXPR_RIGHT),EXPR_B(node,EXPR_QUAL_FLAGS));
            second=NEW_VARIABLE_NODE(OPC_ADDR_SEG,EXPR_W(node,EXPR_LEFT),0,EXPR_B(node,EXPR_QUAL_FLAGS));
            result.words.high=NEW_CODE_NODE(OPC_IND_W_NEXT,0,first,second);
            result.words.low=NEW_CODE_NODE(OPC_IND_W,0,first,second);
        } else {
            result.words.high=NEW_VARIABLE_NODE(OPC_VAR_HIGH_W,EXPR_W(node,EXPR_LEFT),EXPR_W(node,EXPR_RIGHT)+2,EXPR_B(node,EXPR_QUAL_FLAGS));
            result.words.low=NEW_PLAIN_CODE_NODE(OPC_VAR_W,PAYLOAD_WORD(result.words.high,OPND_LEFT),EXPR_W(node,EXPR_RIGHT));
        }
        break;
    case 4:
        first=SYMBOL_INDEX_HOOK(EXPR_W(node,EXPR_LEFT));
        /* Original BC20/8086 count behavior: the low-byte shift precedes the
           FFFF sentinel test, including count FF; this is target dependent. */
        CODEGEN_USED_REG_MASK|=1U<<(unsigned char)first;
        if(first==0xFFFF)
            result.words.low=NEW_CODE_NODE(OPC_PUSHF,0,0,0);
        else if((int)EXPR_W(node,EXPR_KIND)<=TK_UCHAR)
            result.words.low=NEW_CODE_NODE(OPC_REG_B,0,first,0);
        else
            result.words.low=NEW_CODE_NODE(OPC_REG_W,0,first,0);
        break;
    case 5:
        result.words.low=NEW_VARIABLE_NODE(OPC_ADDR_OFF,EXPR_W(node,EXPR_LEFT),EXPR_W(node,EXPR_RIGHT),EXPR_B(node,EXPR_QUAL_FLAGS));
        result.words.high=NEW_VARIABLE_NODE(OPC_ADDR_SEG,EXPR_W(node,EXPR_LEFT),0,EXPR_B(node,EXPR_QUAL_FLAGS));
        break;
    case 6:
        result.words.low=NEW_CONSTANT_NODE(CODE_OP_FOR_NODE(node),EXPR_UL(node,EXPR_VALUE));
        break;
    case 7:
        result.words.high=NEW_CONSTANT_NODE(OPC_CONST_W,(long)(int)EXPR_W(node,EXPR_RIGHT));
        result.words.low=NEW_CONSTANT_NODE(OPC_CONST_W,EXPR_UL(node,EXPR_VALUE));
        break;
    case 8:
        result.words.low=EMIT_FLOAT_CONSTANT(node);
        break;
    case 9:
        result.words.low=NEW_VARIABLE_NODE(OPC_ADDR_OFF,EXPR_W(node,EXPR_LEFT),EXPR_W(node,EXPR_RIGHT),EXPR_B(node,EXPR_QUAL_FLAGS));
        result.words.high=NEW_CODE_NODE(OPC_REG_W,0,REG_SS,0);
        break;
    /* Arithmetic. 10: one op for the whole value. 11: 32-bit add. 12: 8087 operation. 13: an
       op working in place on its left operand. 14: an op on the low words that keeps
       whichever operand's high word exists (probably far pointer plus integer). 15: huge
       pointer plus or minus an integer, inline with __AHSHIFT or through a helper. 16: 32-bit
       subtract. 17: op 0x32 (probably multiply); on the 8086 the operands are swapped when
       the right one was generated first. 18: a 32-bit operation through a helper chosen by
       EMIT_OPERATOR_HELPER. 19-21: division and remainder: DX is filled by CWD (signed) or
       set to 0 (unsigned), then the divide op. 22: 32-bit shift through a helper (count in
       CL). 23: shifts (OPER_OPCODE_KIND_OFFSET + 0x48). 24: a bitwise op on both words. */
    case 10:
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),0,left.words.low,right.words.low);
        break;
    case 11:
        result.words.low=NEW_CODE_NODE(OPC_ADD_LOW_W,COPF_PAIR_FIRST,left.words.low,right.words.low);
        result.words.high=NEW_CODE_NODE(OPC_ADC_W,COPF_PAIR_SECOND,left.words.high,right.words.high);
        break;
    case 12:
        result.words.low=GEN_FPU_BINARY_OP(node,left.words.low,right.words.low);
        break;
    case 13:
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),COPF_IN_PLACE,left.words.low,right.words.low);
        break;
    case 14:
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),0,left.words.low,right.words.low);
        if(left.words.high) {
            result.words.high=left.words.high;
            break;
        }
        result.words.high=right.words.high;
        break;
    case 15:
        if(EXPR_W(EXPR_W(node,EXPR_LEFT),EXPR_KIND)==TK_HUGE_PTR) {
            pointer_operand.value=left.value;
            integer_operand.value=right.value;
        } else {
            EXPR_SC(node,EXPR_NODE_FLAGS)=-EXPR_SC(node,EXPR_NODE_FLAGS);
            pointer_operand.value=right.value;
            integer_operand.value=left.value;
        }
        /* 1.01: no inline __AHSHIFT form (HUGE_PTR_AHSHIFT_MODE is never read in
           ovr172); huge pointer arithmetic always goes through the helper. Ops >= 0x75 one
           lower; helper names padd@/psub@ at DS:3B7A/3B80. */
        if(EXPR_SC(node,EXPR_NODE_FLAGS)<0) {
            NEW_CODE_NODE(OPC_TO_BX_CX,0,integer_operand.words.low,integer_operand.words.high);
            NEW_CODE_NODE(OPC_TO_AX_DX,0,pointer_operand.words.low,pointer_operand.words.high);
        } else {
            NEW_CODE_NODE(OPC_TO_AX_DX,0,pointer_operand.words.low,pointer_operand.words.high);
            NEW_CODE_NODE(OPC_TO_BX_CX,0,integer_operand.words.low,integer_operand.words.high);
        }
        EMIT_HELPER_CALL(EXPR_W(node,EXPR_OP)==EOP_ADD?STR_PADD:STR_PSUB,0x1055);
        result.words.low=NEW_CONSTANT_NODE(OPC_FROM_AX,0UL);
        result.words.high=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        break;
    case 16:
        result.words.low=NEW_CODE_NODE(OPC_SUB_LOW_W,COPF_PAIR_FIRST,left.words.low,right.words.low);
        result.words.high=NEW_CODE_NODE(OPC_SBB_W,COPF_PAIR_SECOND,left.words.high,right.words.high);
        break;
    case 17:
        if(OPTION_TARGET_CPU==0 && EXPR_SC(node,EXPR_NODE_FLAGS)>0) {
            first=left.words.low;
            left.words.low=right.words.low;
            right.words.low=first;
        }
        result.words.low=NEW_CODE_NODE(OPC_IMUL_W,0,left.words.low,right.words.low);
        break;
    case 18:
        if(EXPR_SC(node,EXPR_NODE_FLAGS)<0) {
            NEW_CODE_NODE(OPC_TO_AX_DX,0,right.words.low,right.words.high);
            NEW_CODE_NODE(OPC_TO_BX_CX,0,left.words.low,left.words.high);
        } else {
            NEW_CODE_NODE(OPC_TO_AX_DX,0,left.words.low,left.words.high);
            NEW_CODE_NODE(OPC_TO_BX_CX,0,right.words.low,right.words.high);
        }
        EMIT_OPERATOR_HELPER(node);
        result.words.low=NEW_CONSTANT_NODE(OPC_FROM_AX,0UL);
        result.words.high=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        break;
    case 19:
        NEW_CODE_NODE(OPC_CWD,COPF_PAIR_FIRST,left.words.low,0);
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),COPF_PAIR_SECOND,left.words.low,right.words.low);
        break;
    case 20:
        NEW_CODE_NODE(OPC_TO_AX_DX,COPF_PAIR_FIRST,0,NEW_CONSTANT_NODE(OPC_CONST_W,0UL));
        result.words.low=NEW_CODE_NODE(OPC_DIV_W,COPF_PAIR_SECOND,left.words.low,right.words.low);
        break;
    case 21:
        NEW_CODE_NODE(OPC_TO_AX_DX,COPF_PAIR_FIRST,0,NEW_CONSTANT_NODE(OPC_CONST_W,0UL));
        result.words.low=NEW_CODE_NODE(OPC_DIV_REM_W,COPF_PAIR_SECOND,left.words.low,right.words.low);
        break;
    case 22:
        if(EXPR_SC(node,EXPR_NODE_FLAGS)<0) {
            NEW_CODE_NODE(OPC_TO_AX_DX,0,left.words.low,left.words.high);
            NEW_CODE_NODE(OPC_TO_CL,0,right.words.low,0);
        } else {
            NEW_CODE_NODE(OPC_TO_CL,0,right.words.low,0);
            NEW_CODE_NODE(OPC_TO_AX_DX,0,left.words.low,left.words.high);
        }
        EMIT_OPERATOR_HELPER(node);
        result.words.low=NEW_CONSTANT_NODE(OPC_FROM_AX,0UL);
        result.words.high=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        break;
    case 23:
        result.words.low=NEW_CODE_NODE(OPER_OPCODE_KIND_OFFSET[EXPR_W(node,EXPR_KIND)]+0x48,0,left.words.low,right.words.low);
        break;
    case 24:
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),0,left.words.low,right.words.low);
        result.words.high=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),0,left.words.high,right.words.high);
        break;
    /* Assignments. 25: in-place op. 26: 32-bit store, two MOV words. 27: 8087 store. 28:
       32-bit +=. 29: in-place bitwise op on both words. 30: in-place op on the low word,
       high word unchanged. 31: huge pointer += and -=. 32: 32-bit -=. */
    case 25:
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),COPF_IN_PLACE,left.words.low,right.words.low);
        break;
    case 26:
        /* 1.01: the low word is stored first (TCC.EXE 0x075D), 2.0 stores the high word
           first. */
        result.words.low=NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,left.words.low,right.words.low);
        result.words.high=NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,left.words.high,right.words.high);
        break;
    case 27:
        result.words.low=FPU_STORE_NODE_6C(left.words.low,right.words.low);
        break;
    case 28:
        result.words.low=NEW_CODE_NODE(OPC_ADD_LOW_W,0x12,left.words.low,right.words.low);
        result.words.high=NEW_CODE_NODE(OPC_ADC_W,0x22,left.words.high,right.words.high);
        break;
    case 29:
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),COPF_IN_PLACE,left.words.low,right.words.low);
        result.words.high=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),COPF_IN_PLACE,left.words.high,right.words.high);
        break;
    case 30:
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),COPF_IN_PLACE,left.words.low,right.words.low);
        result.words.high=left.words.high;
        break;
    case 31:
        /* 1.01: no inline __AHSHIFT form, always the helper (psba@/pada@ at
           DS:3B86/3B8C); ops >= 0x75 one lower. */
        if(left.words.high==0)
            left.words.high=NEW_CODE_NODE(OPC_REG_W,0,REG_DS,0);
        if(EXPR_SC(node,EXPR_NODE_FLAGS)<0) {
            NEW_CODE_NODE(OPC_TO_BX_CX,0,right.words.low,right.words.high);
            NEW_CODE_NODE(OPC_TO_AX_DX,0,left.words.low,left.words.high);
        } else {
            NEW_CODE_NODE(OPC_TO_AX_DX,0,left.words.low,left.words.high);
            NEW_CODE_NODE(OPC_TO_BX_CX,0,right.words.low,right.words.high);
        }
        EMIT_HELPER_CALL(EXPR_W(node,EXPR_OP)==EOP_SUB_ASSIGN?STR_PSBA:STR_PADA,0x1055);
        result.words.low=NEW_CONSTANT_NODE(OPC_FROM_AX,0UL);
        result.words.high=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        break;
    case 32:
        result.words.low=NEW_CODE_NODE(OPC_SUB_LOW_W,0x12,left.words.low,right.words.low);
        result.words.high=NEW_CODE_NODE(OPC_SBB_W,0x22,left.words.high,right.words.high);
        break;
    /* 33-38: compound assignment on a byte (or word) done in a register: copy the target into
       a register, operate, store back with MOV; the target's 'written' flag (COP_FLAGS 4) is
       cleared because the store is a separate op. 35-38 widen a char first (CBW, or zero
       extension for unsigned with op 0x3E) for byte division; 36 and 38 take the remainder
       from AH (register op 7 with register 1). */
    case 33:
        first=NEW_CODE_NODE(OPC_COPY_B,0,left.words.low,0);
        right.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),0,first,right.words.low);
        result.words.low=NEW_CODE_NODE(OPC_MOV_B,COPF_IN_PLACE,left.words.low,right.words.low);
        INSTRUCTION_FLAGS(left.words.low)&=0xFB;
        break;
    case 34:
        first=NEW_CODE_NODE(OPC_COPY_W,0,left.words.low,0);
        right.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),0,first,right.words.low);
        result.words.low=NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,left.words.low,right.words.low);
        INSTRUCTION_FLAGS(left.words.low)&=0xFB;
        break;
    case 35:
        first=NEW_CODE_NODE(OPC_COPY_B,0,left.words.low,0);
        /* 1.01: the CBW's result is not kept; the divide takes the register copy
           (no store after the call at TCC.EXE 0x09DC). */
        NEW_CODE_NODE(OPC_CBW,COPF_PAIR_FIRST,first,0);
        right.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),COPF_PAIR_SECOND,first,right.words.low);
        result.words.low=NEW_CODE_NODE(OPC_MOV_B,COPF_IN_PLACE,left.words.low,right.words.low);
        INSTRUCTION_FLAGS(left.words.low)&=0xFB;
        break;
    case 36:
        first=NEW_CODE_NODE(OPC_COPY_B,0,left.words.low,0);
        NEW_CODE_NODE(OPC_CBW,COPF_PAIR_FIRST,first,0);   /* 1.01: as case 35 */
        right.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),0x30,first,right.words.low);
        right.words.low=NEW_CODE_NODE(OPC_REG_B,0,REG_AH,0);
        result.words.low=NEW_CODE_NODE(OPC_MOV_B,COPF_IN_PLACE,left.words.low,right.words.low);
        INSTRUCTION_FLAGS(left.words.low)&=0xFB;
        break;
    case 37:
        first=NEW_CODE_NODE(OPC_COPY_B,0,left.words.low,0);
        first=NEW_CODE_NODE(OPC_MOV_W_B,0,first,0);
        right.words.low=NEW_CODE_NODE(OPC_DIV_B,0,first,right.words.low);
        result.words.low=NEW_CODE_NODE(OPC_MOV_B,COPF_IN_PLACE,left.words.low,right.words.low);
        INSTRUCTION_FLAGS(left.words.low)&=0xFB;
        break;
    case 38:
        first=NEW_CODE_NODE(OPC_COPY_B,0,left.words.low,0);
        first=NEW_CODE_NODE(OPC_MOV_W_B,0,first,0);
        right.words.low=NEW_CODE_NODE(OPC_DIV_B,0,first,right.words.low);
        right.words.low=NEW_CODE_NODE(OPC_REG_B,0,REG_AH,0);
        result.words.low=NEW_CODE_NODE(OPC_MOV_B,COPF_IN_PLACE,left.words.low,right.words.low);
        INSTRUCTION_FLAGS(left.words.low)&=0xFB;
        break;
    /* 39: in-place shift. 40/41: the value of the left or right operand as it is. 42: SUB
       word. 43: pointer difference: huge pointers through a helper; otherwise the difference
       of the offsets as a long (high word 'SBB 0,0' of two zero constants). 44: a far pointer
       from a segment (left) and an offset (right). 45: unary op on a word. 46: 32-bit negate.
       47: op 0x52 on a word (probably NOT). 48: 32-bit complement. */
    case 39:
        result.words.low=NEW_CODE_NODE(OPER_OPCODE_KIND_OFFSET[EXPR_W(node,EXPR_KIND)]+0x48,COPF_IN_PLACE,left.words.low,right.words.low);
        break;
    case 40:
        result.value=left.value;
        break;
    case 41:
        result.value=right.value;
        break;
    case 42:
        result.words.low=NEW_CODE_NODE(OPC_SUB_W,0,left.words.low,right.words.low);
        break;
    case 43:
        if(EXPR_W(EXPR_W(node,EXPR_LEFT),EXPR_KIND)==TK_HUGE_PTR) {
            /* 1.01: one helper, psbp@ at DS:3B92 (no __AHSHIFT variant); ops >= 0x75
               one lower. */
            if(EXPR_SC(node,EXPR_NODE_FLAGS)<0) {
                NEW_CODE_NODE(OPC_TO_AX_DX,0,left.words.low,left.words.high);
                NEW_CODE_NODE(OPC_TO_BX_CX,0,right.words.low,right.words.high);
            } else {
                NEW_CODE_NODE(OPC_TO_BX_CX,0,right.words.low,right.words.high);
                NEW_CODE_NODE(OPC_TO_AX_DX,0,left.words.low,left.words.high);
            }
            EMIT_HELPER_CALL(STR_PSBP,0x1055);
            result.words.low=NEW_CONSTANT_NODE(OPC_FROM_AX,0UL);
            result.words.high=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        } else {
            first=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
            item=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
            result.words.low=NEW_CODE_NODE(OPC_SUB_LOW_W,COPF_PAIR_FIRST,left.words.low,right.words.low);
            result.words.high=NEW_CODE_NODE(OPC_SBB_W,COPF_PAIR_SECOND,first,item);
        }
        break;
    case 44:
        result.words.high=left.words.low;
        result.words.low=right.words.low;
        break;
    case 45:
        result.words.low=NEW_CODE_NODE(CODE_OP_FOR_NODE(node),0,left.words.low,0);
        break;
    case 46:
        second=NEW_CODE_NODE(OPC_NEG_W,0,left.words.high,0);
        result.words.low=NEW_CODE_NODE(OPC_NEG_W,COPF_PAIR_FIRST,left.words.low,0);
        item=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        result.words.high=NEW_CODE_NODE(OPC_SBB_W,COPF_PAIR_SECOND,second,item);
        break;
    case 47:
        result.words.low=NEW_CODE_NODE(OPC_FCHS,0,left.words.low,0);
        break;
    case 48:
        result.words.low=NEW_CODE_NODE(OPC_NOT_W,0,left.words.low,0);
        result.words.high=NEW_CODE_NODE(OPC_NOT_W,0,left.words.high,0);
        break;
    /* 49: logical not: NEG sets the carry for a nonzero value, SBB x,x turns that into -1 or
       0, INC gives 0 or 1. */
    case 49:
        first=left.words.low;
        if((int)EXPR_W(EXPR_W(node,EXPR_LEFT),EXPR_KIND)<=TK_UCHAR)
            first=NEW_CODE_NODE(OPC_CBW,0,first,0);
        /* The original deliberately overwrites the temporary using left. */
        first=NEW_CODE_NODE(OPC_NEG_W,COPF_PAIR_FIRST,left.words.low,0);
        first=NEW_CODE_NODE(OPC_SBB_W,COPF_PAIR_SECOND,first,first);
        result.words.low=NEW_CODE_NODE(OPC_INC_W,0,first,0);
        break;
    /* 50: struct copy through a helper: pushes the far addresses of the destination (SS and
       offset) and the source (DS and offset), puts the size in CX (op 0xB6), calls the helper
       named at DS:3F8A, which removes the 8 bytes of arguments itself (op 0xAE, no code). */
    case 50:
        chain=EXPR_W(node,EXPR_LEFT);
        NEW_CODE_NODE(OPC_PUSH_W,0,NEW_CODE_NODE(OPC_REG_W,0,REG_SS,0),0);
        child=EXPR_W(chain,EXPR_LEFT);
        left.words.low=NEW_VARIABLE_NODE(OPC_ADDR_OFF,EXPR_W(child,EXPR_LEFT),EXPR_W(child,EXPR_RIGHT),EXPR_B(child,EXPR_QUAL_FLAGS));
        NEW_CODE_NODE(OPC_PUSH_W,0,left.words.low,0);
        NEW_CODE_NODE(OPC_PUSH_W,0,NEW_CODE_NODE(OPC_REG_W,0,REG_DS,0),0);
        chain=EXPR_W(chain,EXPR_RIGHT);
        right.words.low=NEW_VARIABLE_NODE(OPC_ADDR_OFF,EXPR_W(chain,EXPR_LEFT),EXPR_W(chain,EXPR_RIGHT),EXPR_B(chain,EXPR_QUAL_FLAGS));
        NEW_CODE_NODE(OPC_PUSH_W,0,right.words.low,0);
        first=NEW_CONSTANT_NODE(OPC_CONST_W,EXPR_UL(EXPR_W(node,EXPR_RIGHT),EXPR_VALUE));
        NEW_CODE_NODE(OPC_TO_BX_CX,0,0,first);
        EMIT_HELPER_CALL((char near *)(STR_SCOPY_2),0x1040);
        NEW_CONSTANT_NODE(OPC_CALLEE_POPPED,8UL);
        break;
    case 51:
        REPORT_FATAL(MSG_IRREDUCIBLE_EXPRESSION);
        break;
    }
    return result.value;
}

/* ---- bc20's CGCONV.C (CODE_7_R7HELP), part of this file in 1.01. */
/* 1.01: GENERATE_CONVERSION is in the same object as GENERATE_OPERATOR, static: TCC.EXE's
   overlay stub has no entry for it (ovr172 +FA5), and its switch table follows an -a pad
   byte (00 at +1621h, table at +1622h) that appears only when the function starts at an
   odd offset of its object (+FA5 here; a separate CGCONV.OBJ starting at 0 has no pad).
   Its code op literals above 0x73 are one lower than 2.0's (2.0 inserted op 0x74): CBW
   0xAA, CWD 0xAB, zero extension 0xA9, 0x9B, 0xB3, AX/DX results 0xC1/0xC2. */
extern unsigned int (far pascal *GET_TYPE_FLAGS_ALT_HOOK)(unsigned int);
extern unsigned int far pascal FLOAT_TEMP_NODE(int,unsigned int);
extern unsigned char far pascal SEGMENT_REGISTER_CODE(unsigned int);
/* Role: code generation: GENERATE_CONVERSION generates code for a type conversion node
   through the CONVERSION_RULES table. Entry points: GENERATE_CONVERSION. Map of all
   sources: docs/SOURCE-MAP.md. */
/* Overview: code for one conversion (cast) node. GENERATE_EXPRESSION (CGEXPR.C) or
   GENERATE_OPERATOR (CGOPER.C) sends conversion nodes here. The operand is generated
   first; then CONVERSION_RULES (a byte table, 17 value kinds by 17, indexed by
   source_kind*17+destination_kind, kinds as in KIND.H) gives the rule number, and each
   case builds the code ops that turn the operand into the result. A value is returned as
   a pair of op numbers (EmissionPair, EMIT7.H): words.low for the value or its low word,
   words.high for the high word of a long or the segment of a far pointer (0 when there is
   none). The rules seen here, probably: plain reuse (1, 9, 15: same or narrower integer);
   float narrowing through a memory temporary unless OPTION_FAST_FLOAT (2); sign extension
   with 0xAB (probably CBW) and 0xAC (probably CWD, high word in DX, op 0xC3) (3, 4, 10);
   zero extension with 0xAA and constant 0 high words (6, 7, 13); integer to 8087 by
   storing the words into FLOAT_TEMP_NODE temporaries and loading them with 0x5C/0x5D/0x5E
   (probably FILD word, dword, qword; unsigned values get a zero high part) (5, 8, 11, 12,
   14, 17, 18, 20); the high word only (16, far pointer to _seg); a near pointer made far
   with the segment register its type implies (19, SEGMENT_REGISTER_CODE); a _seg value
   made far with offset 0 (21); 8087 to integer through the run-time helper named at
   DS:3F91, result in AX (op 0xC2) and/or DX (op 0xC3) (22-24). Rule 0, 25 and unknown
   rules report MSG_IRREDUCIBLE_EXPRESSION. The 0x1055 passed to EMIT_HELPER_CALL is
   probably the mask of registers a helper call destroys (CGCALL.C and CGEXPR.C pass the
   same value). */
/* Conversion emitter, including its 50-byte compiler switch table. */

/* GENERATE_CONVERSION: generates conversion node 'input' (its value kind EXPR_KIND, the
   operand EXPR_LEFT) and returns the result op pair packed in a long (low word: value or
   low half, high word: high half or 0). */
static unsigned long near pascal GENERATE_CONVERSION(unsigned int input)
{
    unsigned int source_class;
    unsigned int destination_class;
    EmissionPair operand;
    EmissionPair result;
    register unsigned int node=input;
    register unsigned int temporary;

    destination_class=EXPR_W(node,EXPR_KIND);
    source_class=EXPR_W(EXPR_W(node,EXPR_LEFT),EXPR_KIND);
    operand.value=GENERATE_EXPRESSION(EXPR_W(node,EXPR_LEFT),1);
    result.words.low=result.words.high=0;
    switch(CONVERSION_RULES[source_class*17+destination_class]) {
    default:
        REPORT_FATAL(MSG_IRREDUCIBLE_EXPRESSION);
        /* fall through */
    case 1:
        result.value=operand.value;
        break;
    case 2:
        if(OPTION_FAST_FLOAT) {
            result.value=operand.value;
            break;
        }
        NEW_CODE_NODE(EXPR_W(node,EXPR_KIND)+0x61,COPF_IN_PLACE,FLOAT_TEMP_NODE(EXPR_W(node,EXPR_KIND),0),operand.words.low);
        result.words.low=FLOAT_TEMP_NODE(EXPR_W(node,EXPR_KIND),0);
        break;
    case 3:
        result.words.low=NEW_CODE_NODE(OPC_CBW,0,operand.words.low,0);
        break;
    case 4:
        operand.words.low=NEW_CODE_NODE(OPC_CBW,0,operand.words.low,0);
        result.words.low=NEW_CODE_NODE(OPC_CWD,COPF_PAIR_FIRST,operand.words.low,0);
        result.words.high=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        break;
    case 5:
        operand.words.low=NEW_CODE_NODE(OPC_CBW,0,operand.words.low,0);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,0),operand.words.low);
        result.words.low=NEW_CODE_NODE(OPC_FILD_W,0,0,FLOAT_TEMP_NODE(TK_SHORT,0));
        break;
    case 6:
        result.words.low=NEW_CODE_NODE(OPC_MOV_W_B,0,operand.words.low,0);
        break;
    case 7:
        operand.words.low=NEW_CODE_NODE(OPC_MOV_W_B,0,operand.words.low,0);
        result.words.high=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        result.words.low=operand.words.low;
        break;
    case 8:
        operand.words.low=NEW_CODE_NODE(OPC_MOV_W_B,0,operand.words.low,0);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,0),operand.words.low);
        result.words.low=NEW_CODE_NODE(OPC_FILD_W,0,0,FLOAT_TEMP_NODE(TK_SHORT,0));
        break;
    case 9:
        result.words.low=operand.words.low;
        break;
    case 10:
        result.words.low=NEW_CODE_NODE(OPC_CWD,COPF_PAIR_FIRST,operand.words.low,0);
        result.words.high=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        break;
    case 11:
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,0),operand.words.low);
        result.words.low=NEW_CODE_NODE(OPC_FILD_W,0,0,FLOAT_TEMP_NODE(TK_SHORT,0));
        break;
    case 12:
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,2),operand.words.low);
        temporary=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,0),temporary);
        result.words.low=NEW_CODE_NODE(OPC_FILD_DW,0,0,FLOAT_TEMP_NODE(TK_LONG,0));
        break;
    case 13:
        result.words.high=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        result.words.low=operand.words.low;
        break;
    case 14:
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,0),operand.words.low);
        temporary=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,2),temporary);
        result.words.low=NEW_CODE_NODE(OPC_FILD_DW,0,0,FLOAT_TEMP_NODE(TK_LONG,0));
        break;
    case 15:
        result.words.low=operand.words.low;
        break;
    case 16:
        result.words.low=operand.words.high;
        break;
    case 17:
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,0),operand.words.low);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,2),operand.words.high);
        result.words.low=NEW_CODE_NODE(OPC_FILD_DW,0,0,FLOAT_TEMP_NODE(TK_LONG,0));
        break;
    case 18:
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,0),operand.words.low);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,2),operand.words.high);
        temporary=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,4),temporary);
        temporary=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,6),temporary);
        result.words.low=NEW_CODE_NODE(OPC_FILD_QW,0,0,FLOAT_TEMP_NODE(TK_DOUBLE,0));
        break;
    case 19:
        result.words.high=NEW_CODE_NODE(OPC_REG_W,0,(int)(signed char)SEGMENT_REGISTER_CODE(GET_TYPE_FLAGS_ALT_HOOK(EXPR_W(EXPR_W(node,EXPR_LEFT),EXPR_TYPE))),0);
        result.words.low=operand.words.low;
        break;
    case 20:
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,0),operand.words.low);
        temporary=NEW_CODE_NODE(OPC_REG_W,0,(int)(signed char)SEGMENT_REGISTER_CODE(GET_TYPE_FLAGS_ALT_HOOK(EXPR_W(EXPR_W(node,EXPR_LEFT),EXPR_TYPE))),0);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,2),temporary);
        temporary=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,4),temporary);
        temporary=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        NEW_CODE_NODE(OPC_MOV_W,COPF_IN_PLACE,FLOAT_TEMP_NODE(TK_SHORT,6),temporary);
        result.words.low=NEW_CODE_NODE(OPC_FILD_QW,0,0,FLOAT_TEMP_NODE(TK_DOUBLE,0));
        break;
    case 21:
        result.words.low=NEW_CONSTANT_NODE(OPC_CONST_W,0UL);
        result.words.high=operand.words.low;
        break;
    case 22:
        NEW_CODE_NODE(OPC_FPU_ARG,0,operand.words.low,0);
        EMIT_HELPER_CALL((char near *)(STR_FTOL),0x1055);
        result.words.low=NEW_CONSTANT_NODE(OPC_FROM_AX,0UL);
        break;
    case 23:
        NEW_CODE_NODE(OPC_FPU_ARG,0,operand.words.low,0);
        EMIT_HELPER_CALL((char near *)(STR_FTOL),0x1055);
        result.words.low=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        break;
    case 24:
        NEW_CODE_NODE(OPC_FPU_ARG,0,operand.words.low,0);
        EMIT_HELPER_CALL((char near *)(STR_FTOL),0x1055);
        result.words.low=NEW_CONSTANT_NODE(OPC_FROM_AX,0UL);
        result.words.high=NEW_CONSTANT_NODE(OPC_FROM_DX,0UL);
        break;
    case 25:
        REPORT_FATAL(MSG_IRREDUCIBLE_EXPRESSION);
        break;
    }
    return result.value;
}
