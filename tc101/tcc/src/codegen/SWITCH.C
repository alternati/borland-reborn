/* target: ovr149_C209UNIT */
/* Role: switch lowering (compare tree, table scan, jump table). Entry points: LOWER_SWITCH,
   EMIT_SWITCH_TABLES. Map of all sources: docs/SOURCE-MAP.md. */
/* Original CO05C (ovr_1d6c_a3dc) as one source. */
/* opts: -mm -G -O -Z -p -Y -a */
/* Overview: switch statements. The parser leaves one switch block (kind 4, FLOWBLK.C
   NEW_SWITCH_BLOCK) per switch: the selector's ops (CNODE_SWITCH_LOW_OP, and
   CNODE_SWITCH_HIGH_OP for a long selector, CNODE_FLAGS 4), its case list
   (CNODE_CASE_LIST: CASE_ENTRY_POOL_SEG entries sorted by value, SWCASE_*), and the
   default target (CNODE_TARGET). LOWER_SWITCH (called for each one by LOWER_SWITCHES,
   CGDRIVER.C) replaces it by ordinary blocks in one of three shapes:
   - a compare tree (LOWER_SWITCH_COMPARES): a binary search on the case values, with
     short linear runs of compares at the leaves;
   - a jump table (LOWER_SWITCH_JUMP_TABLE), used inside the compare tree for a run of
     cases dense enough (span at most three times the count): subtract the first value,
     check the range, then jump through a table of labels indexed by BX;
   - a table scan (LOWER_SWITCH_TABLE_SCAN) for long selectors and for sparse switches
     with four or more cases when not optimising for speed: a loop compares the selector
     with a table of case values and jumps through the matching entry of a label table.
   The tables themselves are emitted after the function (EMIT_SWITCH_TABLES, called by
   GENERATE_FUNCTION_CODE after the epilogue) from table records: flow blocks reused as
   records (kind 1 value table, kind 2 jump table; CNODE_CASE_LIST the first case, offset
   0x14 (named CNODE_SCOPE_OWN_REGS) the number of cases) linked through word 6, which is
   CNODE_NEXT, on SWITCH_TABLE_LIST.
   Probable meanings: code op 0x81 CMP word, 0x28 SUB word, 0x1F ADD word, 0x4D OR word,
   0x99 a copy of the selector into a register, 0xB6 a load of its left operand into BX
   and its right operand into CX (the pair CGOPER.C uses for long helper calls), 0xB0
   and 0xAF the table address load and the jump
   through the table (emitted by output hooks), 0x16 an indirect word with a segment
   override (BX with CS, register 14), constant ops 10; jump kinds 1 always, 3 signed
   greater, 5 unsigned above, 0x0A equal, 0x0B not equal, 0x17 probably LOOP (count in
   CX). The _SI/_DI/_ES register code is a shape kept for byte matching. */
#include <dos.h>
#include "DATA.H"
#include "POOL.H"
#include "BACKEND.H"
#include "CODEOP.H"



extern unsigned int FLOW_BLOCK_POOL_SEG;

/* ---- STAOV06E (listing ovr_1d6c_a3dc:3DC0) ---- */
/* LINK_NODE: pushes table record 'node' on SWITCH_TABLE_LIST (link in word 6). */
static void near pascal LINK_NODE(unsigned int node)
{
    ((unsigned int far *)MK_FP(FLOW_BLOCK_POOL_SEG, node))[6] = SWITCH_TABLE_LIST;
    SWITCH_TABLE_LIST = node;
}

static void near pascal LOWER_SWITCH_TABLE_SCAN(register unsigned int node, int amount, unsigned int value);
static void near pascal LOWER_SWITCH_COMPARES(unsigned int node, int count, unsigned int item, unsigned int out);
extern unsigned int FLOW_BLOCK_POOL_SEG;
extern unsigned char OPTION_OPTIMIZE_SPEED;
extern unsigned int far pascal NEW_BLOCK(void);
extern void far pascal SPLICE_BLOCK_CHAIN(unsigned int,unsigned int,unsigned int);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int,unsigned char,unsigned int,unsigned int);

/* ---- STAOV06F (listing ovr_1d6c_a3dc:3DDD) ---- */
/* LOWER_SWITCH: lowers switch block 'node' (see the overview for the choice of shape).
   Without cases it just becomes a code block (selector evaluated, then the default jump
   stays). For a compare tree, the selector is copied into fresh ops in a new block,
   SWITCH_BIT_200_FLAG records an unsigned selector (CNODE_FLAGS 0x200) for the signed or
   unsigned comparisons, and the compare blocks are spliced in after 'node', which becomes
   a plain block without a jump. */
void far pascal LOWER_SWITCH(register unsigned int node)
{
    /* 1.01: count is an int (jl against 4, cwd before the long multiply), and the frame
       has first_case bp-2, count bp-4, high_expr bp-6, low_expr bp-8, compare_block bp-0Ah */
    /* 1.01: 'node' and the case walker 'last' are register variables (SI, DI): the span
       compare below spills to the stack rather than take SI as a temporary */
    unsigned int first_case;
    int count;
    unsigned int high_expr,low_expr,compare_block;
    register unsigned int last;
    first_case=CNODE_W(node,CNODE_CASE_LIST);
    if (first_case==0) {
        CNODE_W(node,CNODE_KIND)=CNK_CODE;
        return;
    }
    for (count=1,last=first_case; SWCASE_W(last,SWCASE_NEXT);
         ++count,last=SWCASE_W(last,SWCASE_NEXT)) ;
    if (CNODE_W(node,CNODE_FLAGS)&CNF_LONG_SWITCH) goto simple;
    /* 1.01: the span is a long, compared unsigned with count*3 as a long (LXMUL call,
       sub/sbb, ja/jb/jae); 2.0 compares the low words */
    if ((unsigned long)(SWCASE_L(last,SWCASE_VALUE)-SWCASE_L(first_case,SWCASE_VALUE))>(long)count*3
        && OPTION_OPTIMIZE_SPEED==0 && count>=4) goto simple;
    compare_block=NEW_BLOCK();
    _AX=CNODE_W(node,CNODE_SWITCH_HIGH_OP);
    _DX=CNODE_W(node,CNODE_SWITCH_LOW_OP);
    low_expr=_DX;    /* 1.01: low stored first */
    high_expr=_AX;
    low_expr=NEW_CODE_NODE(OPC_COPY_ANY_W /* 1.01: 2.0's 0x99 */,0,low_expr,0);
    if (high_expr) high_expr=NEW_CODE_NODE(OPC_COPY_ANY_W /* 1.01: 2.0's 0x99 */,0,high_expr,0);
    CNODE_W(compare_block,CNODE_OP_COUNT)=CODE_OP_NEXT_INDEX-CNODE_W(compare_block,CNODE_FIRST_OP);
    _AX=high_expr;
    _DX=low_expr;
    CNODE_W(node,CNODE_SWITCH_LOW_OP)=_DX;    /* 1.01: low op stored first */
    CNODE_W(node,CNODE_SWITCH_HIGH_OP)=_AX;
    SWITCH_BIT_200_FLAG=CNODE_W(node,CNODE_FLAGS)&CNF_UNSIGNED_SWITCH;
    LOWER_SWITCH_COMPARES(node,count,first_case,compare_block);
    CNODE_W(node,CNODE_KIND)=CNK_CODE;
    CNODE_W(node,CNODE_JUMP_KIND)=JMP_NONE;
    CNODE_W(node,CNODE_TARGET)=0;
    SPLICE_BLOCK_CHAIN(node,compare_block,CNODE_W(node,CNODE_LOOP_WEIGHT));
    return;
simple:
    LOWER_SWITCH_TABLE_SCAN(node,count,first_case);
}

extern unsigned int FLOW_BLOCK_POOL_SEG;
extern unsigned int far pascal NEW_BLOCK(void);
extern unsigned int far pascal FIND_OR_ADD_VARIABLE(unsigned int, unsigned char, unsigned char);
extern unsigned int far pascal NEW_PLAIN_CODE_NODE(unsigned int, unsigned int, unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int, long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int, unsigned char, unsigned int, unsigned int);
extern void far pascal JOIN_BLOCK_CHAINS(unsigned int, unsigned int);
extern unsigned int far pascal NEW_JUMP_BLOCK(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
extern void far pascal SPLICE_BLOCK_CHAIN(unsigned int, unsigned int, unsigned int);

/* ---- STAOV070 (listing ovr_1d6c_a3dc:3F12) ---- */
#define LOW(v) (((volatile unsigned int near *)&(v))[0])
#define HIGH(v) (((volatile unsigned int near *)&(v))[1])

/* LOWER_SWITCH_TABLE_SCAN: table-scan lowering of switch block 'node' with 'amount' cases
   starting at case entry 'value'. Builds a value-table record, stores the selector in a
   new temporary (int, or long with two stores), and makes: a setup block (op 0xB6 with
   the case count into CX, and the table address 0xB0 into BX); a loop block
   comparing the selector with CS:[BX] (for a long selector the high word is compared with
   CS:[BX+amount*2] as well) and jumping to the dispatch block on a match; a step block
   (ADD BX,2, then jump kind 0x17 back to the loop); a jump to the default label, given
   kind 4 and the case list, probably so later passes still see the case targets as
   used; and the dispatch block, one op 0xAF that jumps through the label part of the
   table (offset amount*2, or amount*4 for longs, from BX). */
static void near pascal LOWER_SWITCH_TABLE_SCAN(register unsigned int node, int amount, unsigned int value)
{
    unsigned int setup_block,jump_block,table_block,step_block,default_label,temp_expr,high_offset;
    unsigned long bounds;
    unsigned int index_var;
    int table_node;
    register unsigned int cur;
    table_node = NEW_BLOCK();
    CNODE_W(table_node,CNODE_KIND) = CNK_SCOPE_ENTRY;
    CNODE_W(table_node,CNODE_CASE_LIST) = value;
    CNODE_W(table_node,CNODE_FLAGS) = CNODE_W(node,CNODE_FLAGS);
    CNODE_W(table_node,CNODE_CASE_COUNT) = amount;
    LINK_NODE(table_node);
    bounds = *((unsigned long far *)MK_FP(FLOW_BLOCK_POOL_SEG,node+CNODE_SWITCH_LOW_OP));
    index_var = FIND_OR_ADD_VARIABLE(0,(CNODE_W(node,CNODE_FLAGS)&CNF_LONG_SWITCH) ? TK_ULONG : TK_UINT,0);
    setup_block = NEW_BLOCK();
    temp_expr = NEW_PLAIN_CODE_NODE(OPC_VAR_W,index_var,0);
    NEW_CODE_NODE(OPC_MOV_W /* 1.01: 2.0's 0x9C */,COPF_IN_PLACE,temp_expr,LOW(bounds));
    if (CNODE_W(node,CNODE_FLAGS)&CNF_LONG_SWITCH) {
        temp_expr = NEW_PLAIN_CODE_NODE(OPC_VAR_W,index_var,2);
        NEW_CODE_NODE(OPC_MOV_W /* 1.01: 2.0's 0x9C */,COPF_IN_PLACE,temp_expr,HIGH(bounds));
    }
    NEW_CODE_NODE(OPC_TO_BX_CX /* 1.01: 2.0's 0xB6 */,0,0,NEW_CONSTANT_NODE(OPC_CONST_W,(long)amount));
    NEW_CONSTANT_NODE(OPC_SWITCH_TABLE /* 1.01: 2.0's 0xB0 */,(long)table_node);
    CNODE_W(setup_block,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(setup_block,CNODE_FIRST_OP);
    CNODE_W(setup_block,CNODE_KIND) = CNK_CODE;
    CNODE_W(setup_block,CNODE_JUMP_KIND) = JMP_ALWAYS;
    CNODE_W(setup_block,CNODE_TARGET) = 0;
    CNODE_W(node,CNODE_JUMP_KIND) = JMP_NONE;
    default_label = CNODE_W(node,CNODE_TARGET);
    CNODE_W(node,CNODE_TARGET) = 0;
    CNODE_W(node,CNODE_KIND) = CNK_CODE;
    cur = NEW_BLOCK();
    table_block = NEW_BLOCK();
    temp_expr = NEW_CODE_NODE(OPC_IND_W,0,NEW_CODE_NODE(OPC_REG_W,0,REG_BX,0),NEW_CODE_NODE(OPC_REG_W,0,REG_CS,0));
    NEW_CODE_NODE(OPC_CMP_W /* 1.01: 2.0's 0x81 */,0,temp_expr,NEW_PLAIN_CODE_NODE(OPC_VAR_W,index_var,0));
    CNODE_W(cur,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(cur,CNODE_FIRST_OP);
    if ((CNODE_W(node,CNODE_FLAGS)&CNF_LONG_SWITCH)==0) {
        CNODE_W(cur,CNODE_JUMP_KIND) = JMP_E;
        CNODE_W(cur,CNODE_TARGET) = table_block;
        step_block = NEW_BLOCK();
    } else {
        CNODE_W(cur,CNODE_JUMP_KIND) = JMP_NE;
        jump_block = NEW_BLOCK();
        high_offset = NEW_CODE_NODE(OPC_ADD_W,0,NEW_CODE_NODE(OPC_REG_W,0,REG_BX,0),NEW_CONSTANT_NODE(OPC_CONST_W,(long)(amount*2)));
        temp_expr = NEW_CODE_NODE(OPC_IND_W,0,high_offset,NEW_CODE_NODE(OPC_REG_W,0,REG_CS,0));
        NEW_CODE_NODE(OPC_CMP_W /* 1.01: 2.0's 0x81 */,0,temp_expr,NEW_PLAIN_CODE_NODE(OPC_VAR_W,index_var,2));
        CNODE_W(jump_block,CNODE_JUMP_KIND) = JMP_E;
        CNODE_W(jump_block,CNODE_TARGET) = table_block;
        CNODE_W(jump_block,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(jump_block,CNODE_FIRST_OP);
        JOIN_BLOCK_CHAINS(cur,jump_block);
        step_block = NEW_BLOCK();
        CNODE_W(cur,CNODE_TARGET) = step_block;
    }
    temp_expr = NEW_CODE_NODE(OPC_REG_W,0,REG_BX,0);
    NEW_CODE_NODE(OPC_ADD_W,COPF_IN_PLACE,temp_expr,NEW_CONSTANT_NODE(OPC_CONST_W,2L));
    CNODE_W(step_block,CNODE_JUMP_KIND) = JMP_LOOP;
    CNODE_W(step_block,CNODE_TARGET) = cur;
    CNODE_W(step_block,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(step_block,CNODE_FIRST_OP);
    JOIN_BLOCK_CHAINS(cur,step_block);
    jump_block = NEW_JUMP_BLOCK(default_label,0,0,0,0);
    CNODE_W(jump_block,CNODE_KIND) = CNK_SWITCH;
    CNODE_W(jump_block,CNODE_CASE_LIST) = value;
    JOIN_BLOCK_CHAINS(cur,jump_block);
    CNODE_W(table_block,CNODE_FIRST_OP) = CODE_OP_NEXT_INDEX;
    NEW_CONSTANT_NODE(OPC_SWITCH_JUMP /* 1.01: 2.0's 0xAF */,(long)((CNODE_W(node,CNODE_FLAGS)&CNF_LONG_SWITCH) ? amount*4 : amount*2));
    CNODE_W(table_block,CNODE_OP_COUNT) = 1;
    JOIN_BLOCK_CHAINS(cur,table_block);
    JOIN_BLOCK_CHAINS(setup_block,cur);
    SPLICE_BLOCK_CHAIN(node,setup_block,CNODE_W(node,CNODE_LOOP_WEIGHT));
    CNODE_W(setup_block,CNODE_JUMP_KIND) = JMP_NONE;
}
#undef LOW
#undef HIGH

static unsigned int near pascal LOWER_SWITCH_JUMP_TABLE(unsigned int node, unsigned int value, unsigned int start, unsigned int end);
extern unsigned int FLOW_BLOCK_POOL_SEG;
extern unsigned int far pascal NEW_BLOCK(void);
extern void far pascal JOIN_BLOCK_CHAINS(unsigned int, unsigned int);
extern unsigned int far pascal NEW_JUMP_BLOCK(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int, long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int, unsigned char, unsigned int, unsigned int);

/* ---- STAOV071 (listing ovr_1d6c_a3dc:429A) ---- */
/* LOWER_SWITCH_COMPARES: appends to block chain 'out' the compares for 'count' cases of
   switch block 'node' starting at case entry 'item' (_DI walks the cases). Up to three
   cases: compare and jump-if-equal for each (a long selector first skips on a different
   high word), then jump to the default. More cases: find the middle case and the span of
   values; if dense enough, hand the run to LOWER_SWITCH_JUMP_TABLE (with fresh copies of
   the selector ops, put back afterwards); otherwise test the middle value (jump if equal
   to its target), jump to the upper half when greater (kind 3, or 5 when unsigned), do
   the lower half recursively, and loop on the upper half. */
static void near pascal LOWER_SWITCH_COMPARES(unsigned int node, int count, unsigned int item, unsigned int out)
{
    /* 1.01: the frame has last_case bp-2 ... skip_block bp-12h, then high_expr bp-14h,
       low_expr bp-16h; span is an int (jl in the middle search) */
    unsigned int last_case,mid_case,lower_count;
    int span;
    unsigned int high_copy,low_copy,default_block,branch_block,skip_block,high_expr,low_expr;
    _DI = item;
    _BX = node;
    _ES = FLOW_BLOCK_POOL_SEG;
    _AX = ES_W(_BX,CNODE_SWITCH_HIGH_OP);
    _DX = ES_W(_BX,CNODE_SWITCH_LOW_OP);
    low_expr = _DX;    /* 1.01: low stored first */
    high_expr = _AX;
    for (;;) {
        if (count <= 3) {
            for (lower_count=0; (int)lower_count < count;) {
                if (high_expr) {
                    skip_block = NEW_BLOCK();
                    _SI = NEW_BLOCK();
                    NEW_CODE_NODE(OPC_CMP_W /* 1.01: 2.0's 0x81 */,0,high_expr,NEW_CONSTANT_NODE(OPC_CONST_W,(long)(int)*((unsigned int far *)MK_FP(CASE_ENTRY_POOL_SEG,_DI+SWCASE_VALUE_HIGH))));
                    _ES = FLOW_BLOCK_POOL_SEG;
                    ES_W(_SI,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX-ES_W(_SI,CNODE_FIRST_OP);
                    ES_W(_SI,CNODE_JUMP_KIND) = JMP_NE;
                    ES_W(_SI,CNODE_TARGET) = skip_block;
                    JOIN_BLOCK_CHAINS(out,_SI);
                }
                _SI = NEW_BLOCK();
                NEW_CODE_NODE(OPC_CMP_W /* 1.01: 2.0's 0x81 */,0,low_expr,NEW_CONSTANT_NODE(OPC_CONST_W,*((long far *)MK_FP(CASE_ENTRY_POOL_SEG,_DI+SWCASE_VALUE))));
                _ES = FLOW_BLOCK_POOL_SEG;
                ES_W(_SI,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX-ES_W(_SI,CNODE_FIRST_OP);
                ES_W(_SI,CNODE_JUMP_KIND) = JMP_E;
                _ES = CASE_ENTRY_POOL_SEG;
                _AX = ES_W(_DI,SWCASE_TARGET);
                _ES = FLOW_BLOCK_POOL_SEG;
                ES_W(_SI,CNODE_TARGET) = _AX;
                JOIN_BLOCK_CHAINS(out,_SI);
                if (high_expr) JOIN_BLOCK_CHAINS(out,skip_block);
                ++lower_count;
                _ES = CASE_ENTRY_POOL_SEG;
                _DI = ES_W(_DI,SWCASE_NEXT);
            }
            _BX = node;
            _ES = FLOW_BLOCK_POOL_SEG;
            default_block = NEW_JUMP_BLOCK(ES_W(_BX,CNODE_TARGET),0,0,0,0);
            JOIN_BLOCK_CHAINS(out,default_block);
            break;
        }
        lower_count = (unsigned int)count >> 1;
        last_case = _DI;
        for (span=1; span<count;) {
            if (span-1 == lower_count) mid_case = last_case;
            ++span;
            _ES = CASE_ENTRY_POOL_SEG;
            _BX = last_case;
            last_case = ES_W(_BX,SWCASE_NEXT);
        }
        _BX = last_case;
        _ES = CASE_ENTRY_POOL_SEG;
        span = ES_W(_BX,SWCASE_VALUE)-ES_W(_DI,SWCASE_VALUE);
        if ((unsigned int)(count*3) >= span) {
            _SI = NEW_BLOCK();
            low_copy = NEW_CODE_NODE(OPC_COPY_ANY_W /* 1.01: 2.0's 0x99 */,0,low_expr,0);
            if (high_expr) high_copy = NEW_CODE_NODE(OPC_COPY_ANY_W /* 1.01: 2.0's 0x99 */,0,high_expr,0);
            else high_copy = 0;
            _BX = node;
            _ES = FLOW_BLOCK_POOL_SEG;
            _AX = high_copy;
            _DX = low_copy;
            ES_W(_BX,CNODE_SWITCH_LOW_OP) = _DX;    /* 1.01: low op stored first */
            ES_W(_BX,CNODE_SWITCH_HIGH_OP) = _AX;
            ES_W(_SI,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX-ES_W(_SI,CNODE_FIRST_OP);
            JOIN_BLOCK_CHAINS(out,_SI);
            _SI = LOWER_SWITCH_JUMP_TABLE(node,count,_DI,last_case);
            _BX = node;
            _ES = FLOW_BLOCK_POOL_SEG;
            _AX = high_expr;
            _DX = low_expr;
            ES_W(_BX,CNODE_SWITCH_LOW_OP) = _DX;    /* 1.01: low op stored first */
            ES_W(_BX,CNODE_SWITCH_HIGH_OP) = _AX;
            JOIN_BLOCK_CHAINS(out,_SI);
            break;
        }
        _SI = NEW_BLOCK();
        NEW_CODE_NODE(OPC_CMP_W /* 1.01: 2.0's 0x81 */,0,low_expr,NEW_CONSTANT_NODE(OPC_CONST_W,*((long far *)MK_FP(CASE_ENTRY_POOL_SEG,mid_case+SWCASE_VALUE))));
        _ES = FLOW_BLOCK_POOL_SEG;
        ES_W(_SI,CNODE_JUMP_KIND) = JMP_E;
        _BX = mid_case;
        _ES = CASE_ENTRY_POOL_SEG;
        _AX = ES_W(_BX,SWCASE_TARGET);
        _ES = FLOW_BLOCK_POOL_SEG;
        ES_W(_SI,CNODE_TARGET) = _AX;
        ES_W(_SI,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX-ES_W(_SI,CNODE_FIRST_OP);
        branch_block = NEW_BLOCK();
        skip_block = NEW_BLOCK();
        if (SWITCH_BIT_200_FLAG) {
            _BX = branch_block;
            _ES = FLOW_BLOCK_POOL_SEG;
            ES_W(_BX,CNODE_JUMP_KIND) = JMP_A;
        } else {
            _BX = branch_block;
            _ES = FLOW_BLOCK_POOL_SEG;
            ES_W(_BX,CNODE_JUMP_KIND) = JMP_G;
        }
        _BX = branch_block;
        _ES = FLOW_BLOCK_POOL_SEG;
        ES_W(_BX,CNODE_TARGET) = skip_block;
        JOIN_BLOCK_CHAINS(_SI,branch_block);
        JOIN_BLOCK_CHAINS(out,_SI);
        LOWER_SWITCH_COMPARES(node,lower_count,_DI,out);
        JOIN_BLOCK_CHAINS(out,skip_block);
        count -= (int)(lower_count+1);
        _ES = CASE_ENTRY_POOL_SEG;
        _BX = mid_case;
        _DI = ES_W(_BX,SWCASE_NEXT);
    }
}

extern unsigned int FLOW_BLOCK_POOL_SEG;
extern unsigned int far pascal NEW_BLOCK(void);
extern void far pascal JOIN_BLOCK_CHAINS(unsigned int, unsigned int);
extern unsigned int far pascal NEW_CONSTANT_NODE(unsigned int, long);
extern unsigned int far pascal NEW_CODE_NODE(unsigned int, unsigned char, unsigned int, unsigned int);

/* ---- STAOV072 (listing ovr_1d6c_a3dc:45A2) ---- */
#define LOW(v) (((volatile unsigned int near *)&(v))[0])
#define HIGH(v) (((volatile unsigned int near *)&(v))[1])

/* LOWER_SWITCH_JUMP_TABLE: jump-table lowering of the 'value' cases from case entry
   'start' to 'end' of switch block 'node'; returns the first block made. The selector
   minus the first case value is checked (for a long selector the high word must become
   0, else jump to the default), loaded into BX and compared with end-start (jump to the
   default when above). The dispatch block is a switch block with CNODE_FLAGS 2, whose
   code EMIT_FUNCTION_BODY makes (SHL BX,1 and the jump through the table record kept at
   its offset 0x14), with the default as its jump for the flow passes. The case list is
   cut after 'end' (SWCASE_NEXT set to 0). */
static unsigned int near pascal LOWER_SWITCH_JUMP_TABLE(unsigned int node, unsigned int value,
                                     unsigned int start, unsigned int end)
{
    /* 1.01: bounds before table_node (frame: table_node at bp-0Ah, bounds at bp-8) */
    unsigned int operand_node,low_constant;
    unsigned long bounds;
    unsigned int table_node,head_block;
    register unsigned int cur;
    head_block = NEW_BLOCK();
    bounds = *((unsigned long far *)MK_FP(FLOW_BLOCK_POOL_SEG,node+CNODE_SWITCH_LOW_OP));
    if (CNODE_W(node,CNODE_FLAGS)&CNF_LONG_SWITCH) {
        if (SWCASE_L(start,SWCASE_VALUE)) {
            operand_node = NEW_CONSTANT_NODE(OPC_CONST_W,(long)(int)SWCASE_W(start,SWCASE_VALUE_HIGH));
            low_constant = NEW_CONSTANT_NODE(OPC_CONST_W,SWCASE_L(start,SWCASE_VALUE));
            HIGH(bounds) = NEW_CODE_NODE(OPC_SUB_W,0,HIGH(bounds),operand_node);
            LOW(bounds) = NEW_CODE_NODE(OPC_SBB_W,0,LOW(bounds),low_constant);
        }
        operand_node = HIGH(bounds);
        NEW_CODE_NODE(OPC_OR_W,0,operand_node,operand_node);
        CNODE_W(head_block,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(head_block,CNODE_FIRST_OP);
        CNODE_W(head_block,CNODE_JUMP_KIND) = JMP_NE;
        CNODE_W(head_block,CNODE_TARGET) = CNODE_W(node,CNODE_TARGET);
        cur = NEW_BLOCK();
    } else {
        if (SWCASE_L(start,SWCASE_VALUE)) {
            operand_node = NEW_CONSTANT_NODE(OPC_CONST_W,SWCASE_L(start,SWCASE_VALUE));
            LOW(bounds) = NEW_CODE_NODE(OPC_SUB_W,0,LOW(bounds),operand_node);
        }
        cur = head_block;
    }
    NEW_CODE_NODE(OPC_TO_BX_CX /* 1.01: 2.0's 0xB6 */,0,LOW(bounds),0);
    LOW(bounds) = NEW_CODE_NODE(OPC_REG_W,0,REG_BX,0);
    operand_node = NEW_CONSTANT_NODE(OPC_CONST_W,SWCASE_L(end,SWCASE_VALUE)-SWCASE_L(start,SWCASE_VALUE));
    NEW_CODE_NODE(OPC_CMP_W /* 1.01: 2.0's 0x81 */,0,LOW(bounds),operand_node);
    CNODE_W(cur,CNODE_JUMP_KIND) = JMP_A;
    CNODE_W(cur,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(cur,CNODE_FIRST_OP);
    CNODE_W(cur,CNODE_TARGET) = CNODE_W(node,CNODE_TARGET);
    if (cur != head_block) JOIN_BLOCK_CHAINS(head_block,cur);
    cur = NEW_BLOCK();
    CNODE_W(cur,CNODE_KIND) = CNK_SWITCH;
    CNODE_W(cur,CNODE_CASE_LIST) = start;
    SWCASE_W(end,SWCASE_NEXT) = 0;
    CNODE_W(cur,CNODE_OP_COUNT) = CODE_OP_NEXT_INDEX - CNODE_W(cur,CNODE_FIRST_OP);
    CNODE_W(cur,CNODE_FLAGS) = 2;
    CNODE_W(cur,CNODE_JUMP_KIND) = JMP_ALWAYS;
    CNODE_W(cur,CNODE_TARGET) = CNODE_W(node,CNODE_TARGET);
    JOIN_BLOCK_CHAINS(head_block,cur);
    table_node = NEW_BLOCK();
    CNODE_W(table_node,CNODE_KIND) = CNK_SCOPE_EXIT;
    CNODE_W(table_node,CNODE_CASE_LIST) = start;
    CNODE_W(table_node,CNODE_CASE_COUNT) = value;
    CNODE_W(table_node,CNODE_TARGET) = CNODE_W(node,CNODE_TARGET);
    LINK_NODE(table_node);
    CNODE_W(cur,CNODE_SWITCH_TABLE) = table_node;
    return head_block;
}
#undef LOW
#undef HIGH

extern unsigned int FLOW_BLOCK_POOL_SEG;
extern unsigned char BCC_PACK_FLAG;
extern void (far pascal *ALIGN_OUTPUT_HOOK)(unsigned int);
extern void (far pascal *DEFINE_NODE_LABEL_HOOK)(unsigned int);
extern void (far pascal *EMIT_LABEL_WORD_HOOK)(unsigned int);
extern void (far pascal *BYTE_HOOK)(unsigned char);

/* ---- STAOV073 (listing ovr_1d6c_a3dc:47E0) ---- */
#define VALUE_AT(r) (*((unsigned long far *)MK_FP(CASE_ENTRY_POOL_SEG, (r)+2)))

/* EMIT_SWITCH_VALUE_TABLE: emits the value table of a table-scan switch at the current
   position: word-aligned when BCC_PACK_FLAG is set, labelled with the record, then the
   low words of all case values, the high words for a long switch, then one label word
   per case target. */
static void near pascal EMIT_SWITCH_VALUE_TABLE(unsigned int node)
{
    /* 1.01: count, head, value in this order (frame: count bp-2, head bp-4, value bp-8) */
    int count;
    unsigned int head;
    unsigned long value;
    register unsigned int item;
    register int index;

    head = CNODE_W(node, CNODE_CASE_LIST);
    count = CNODE_W(node, CNODE_CASE_COUNT);
    if (BCC_PACK_FLAG)
        ALIGN_OUTPUT_HOOK(2);
    DEFINE_NODE_LABEL_HOOK(node);
    index = 0;
    item = head;
    while (index < count) {
        value = VALUE_AT(item);
        BYTE_HOOK((unsigned char)value);
        BYTE_HOOK(value >> 8);
        index++;
        item = SWCASE_W(item, SWCASE_NEXT);
    }
    if (CNODE_W(node, CNODE_FLAGS) & CNF_LONG_SWITCH) {
        index = 0;
        item = head;
        while (index < count) {
            value = VALUE_AT(item);
            BYTE_HOOK(value >> 16);
            BYTE_HOOK(value >> 24);
            index++;
            item = SWCASE_W(item, SWCASE_NEXT);
        }
    }
    index = 0;
    item = head;
    while (index < count) {
        EMIT_LABEL_WORD_HOOK(SWCASE_W(item, SWCASE_TARGET));
        index++;
        item = SWCASE_W(item, SWCASE_NEXT);
    }
}
#undef VALUE_AT

extern unsigned int FLOW_BLOCK_POOL_SEG;
extern unsigned char BCC_PACK_FLAG;
extern void (far pascal *ALIGN_OUTPUT_HOOK)(unsigned int);
extern void (far pascal *DEFINE_NODE_LABEL_HOOK)(unsigned int);
extern void (far pascal *EMIT_LABEL_WORD_HOOK)(unsigned int);

/* ---- STAOV074 (listing ovr_1d6c_a3dc:48CC) ---- */
/* EMIT_SWITCH_JUMP_TABLE: emits a jump table: one label word for every value from the
   first case to the last, the default target filling the gaps. */
static void near pascal EMIT_SWITCH_JUMP_TABLE(register unsigned int node)
{
    /* 1.01: count, emitted, position in this order (frame: count bp-2, emitted bp-6,
       position bp-0Ah) */
    int count;
    long emitted;
    long position;
    register unsigned int item;

    item = CNODE_W(node, CNODE_CASE_LIST);
    count = CNODE_W(node, CNODE_CASE_COUNT);
    if (BCC_PACK_FLAG)
        ALIGN_OUTPUT_HOOK(2);
    DEFINE_NODE_LABEL_HOOK(node);
    emitted = 0L;
    position = SWCASE_L(item, SWCASE_VALUE);
    while (emitted < count) {
        while (SWCASE_L(item, SWCASE_VALUE) > position) {
            position++;
            EMIT_LABEL_WORD_HOOK(CNODE_W(node, CNODE_TARGET));
        }
        EMIT_LABEL_WORD_HOOK(SWCASE_W(item, SWCASE_TARGET));
        position++;
        emitted++;
        item = SWCASE_W(item, SWCASE_NEXT);
    }
}

extern unsigned int FLOW_BLOCK_POOL_SEG;

/* ---- STAOV075 (listing ovr_1d6c_a3dc:4981) ---- */
/* EMIT_SWITCH_TABLES: emits every table record on SWITCH_TABLE_LIST (kind 1 value table,
   otherwise jump table). */
void far pascal EMIT_SWITCH_TABLES(void)
{
    register unsigned int node;

    node = SWITCH_TABLE_LIST;
    while (node != 0) {
        if (*(unsigned int far *)MK_FP(FLOW_BLOCK_POOL_SEG, node) == 1)
            EMIT_SWITCH_VALUE_TABLE(node);
        else
            EMIT_SWITCH_JUMP_TABLE(node);
        node = ((unsigned int far *)MK_FP(FLOW_BLOCK_POOL_SEG, node))[6];
    }
}
