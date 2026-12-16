/* target: ovr156_C207UNIT */
/* Role: prologue/epilogue and frame offsets. Entry points: EMIT_PROLOGUE, EMIT_EPILOGUE,
   CLEAR_VARIABLE_TABLE, ASSIGN_LOCAL_OFFSETS, COMPUTE_PARAMS_SIZE.
   Map of all sources: docs/SOURCE-MAP.md. */
/* Original CO063 (ovr_1d90_a8f5) as one source. */
/* opts: -mm -G -O -Z -p -Y -a -y */
/* Overview: function entry and exit code and the stack frame layout, called from
   GENERATE_FUNCTION_CODE (CGDRIVER.C): ASSIGN_LOCAL_OFFSETS and COMPUTE_PARAMS_SIZE before
   the body, EMIT_PROLOGUE before EMIT_FUNCTION_BODY, EMIT_EPILOGUE after it, and
   CLEAR_VARIABLE_TABLE at the end. The frame is the usual BP frame: parameters above BP
   (from PARAM_FRAME_BASE: return address plus FRAME_HEADER_SIZE), locals below it
   (FRAME_LOCALS_SIZE), then saved SI/DI (FRAME_PUSHED_REG_BYTES). The prologue shape
   depends on the function: interrupt functions (CODEGEN_CALL_CONV 4: push all registers,
   load DS, end with IRET), functions that save all registers (CODEGEN_FUNCTION_FLAGS 0x10,
   probably _saveregs: the return value is written into the saved AX/DX slots so the pops
   restore it), and ordinary functions. A frame
   is made only when something needs BP (locals, parameters, pushed float arguments, a
   standard-frame option, overlays); CODEGEN_FUNCTION_FLAGS 0x100 records that it was.
   Function flags used: 1 far, 2 load DS with DGROUP (probably _loadds), 0x10 save all
   registers, 0x20 keep AX while loading DS, 0x40 and 1 select the overlay frame marker.
   Calling conventions
   2 and 3 pop their parameters with RET n; 2 also lays the parameters out in reverse
   (probably pascal).
   Register numbers: 0 AX, 2 DX, 4 BX, 6 CX, 8 SI, 9 DI, 10 BP, 11 SP, 12 ES, 13 DS, 15 SS,
   as the push order of the interrupt and save-all prologues confirms. Instruction numbers
   (1.01's: 2.0 inserted op 0x74, so 2.0's ops from 0x75 are one lower here),
   probably: 0x93 PUSH, 0x7E POP, 0x9B MOV word, 0x9A MOV byte, 0x28 SUB word, 0x59/0x5B
   INC/DEC word, 0x91 ENTER, 0x7D LEAVE, 0xA0 RETF, 0xA1 RET, 0xA2 IRET; register 14
   in the ENTER and 'RET n' calls is probably only a placeholder for the immediate form.
   1.01: no Windows prologue and epilogue (OPTION_WINDOWS_MODE, EMIT_FRAME_SETUP), no
   stack check in the prologue; the line number is always passed to LINE_NUMBER_HOOK;
   SUB SP,locals is a helper of its own (EMIT_FRAME_ALLOCATE) and the overlay DEC BP is
   part of EMIT_FRAME_TEARDOWN; ASSIGN_PARAM_OFFSETS is a near static function; small
   parameter kinds are not promoted through MODE_HOOK. */
#include <dos.h>
#include "DATA.H"
#include "POOL.H"
#include "CODEGEN.H"
#include "BACKEND.H"
#include "CODEOP.H"
#include "SYMKIND.H"

static void near pascal ASSIGN_PARAM_OFFSETS(void);
static void near pascal EMIT_REGISTER_PARAM_MOVES(void);
static void near pascal EMIT_FRAME_ALLOCATE(void);

extern unsigned char OPTION_MEMORY_MODEL;
extern signed char OPTION_TARGET_CPU,OPTION_SOURCE_DEBUG,OPTION_LINE_NUMBERS,OPTION_OPTIMIZE_SPEED,OPTION_OVERLAY_CODE,COMPILER_MODE;
extern void (far pascal *LINE_NUMBER_HOOK)(unsigned int,unsigned int);
extern void (far pascal *DEFINE_SYMBOL_HERE_HOOK)(unsigned int);
extern void (far pascal *SCOPE_ENTER_DEBUG_HOOK)(void);
extern void (far pascal *EMIT_LOAD_DGROUP_HOOK)(unsigned char);
extern void (far pascal *EMIT_LOCALS_DEBUG_HOOK)(void);
extern void (far pascal *FRAME_SYMBOL_MARK_HOOK)(unsigned int);
extern void far pascal EMIT_SAVED_REG_PUSHES(void);
extern void far pascal EMIT_INSN_REG(unsigned int,unsigned char);
extern void far pascal EMIT_INSN_REG_IMM(unsigned int,unsigned char,unsigned int);
extern void far pascal EMIT_INSN_REG_REG(unsigned int,unsigned char,unsigned char);

/* ---- STAOV0D4 (listing ovr_1d90_a8f5:9537) ---- */
#define OP(r) EMIT_INSN_REG(0x93,(r))   /* 1.01: PUSH is op 0x93 (2.0 0x94) */

/* EMIT_PROLOGUE: emits the current function's entry code: the start line, the function's
   label (DEFINE_SYMBOL_HERE_HOOK), the outer scope's debug hook, then the prologue for
   its kind (see the overview). Ordinary functions: ENTER on a 186 or better when
   optimising for size without overlays, else [INC BP for overlays,] PUSH BP, MOV BP,SP,
   SUB SP,locals; then PUSH SI/DI if used (CODEGEN_USED_REG_MASK 0x100/0x200), and PUSH DS
   with a DGROUP load into DS for flag 2 or the huge model. Afterwards: the 8087 slots
   (EMIT_SAVED_REG_PUSHES), parameter offsets, the locals debug hook when writing assembler
   with debug information, and the loads of register parameters; FRAME_SYMBOL_MARK_HOOK
   when a frame was made. */
void far pascal EMIT_PROLOGUE(void)
{
    /* 1.01: the start line is passed whatever the line-number options */
    LINE_NUMBER_HOOK(FUNCTION_SOURCE_FILE,FUNCTION_START_LINE);
    FRAME_PUSHED_REG_BYTES=0;
    DEFINE_SYMBOL_HERE_HOOK(CODEGEN_FUNCTION_SYMBOL);
    if(FUNCTION_OUTER_SCOPE_BLOCK && OPTION_SOURCE_DEBUG) SCOPE_ENTER_DEBUG_HOOK();
    FRAME_HEADER_SIZE=0;
    CODEGEN_USED_REG_MASK|=FUNCTION_CLAIMED_REG_MASK;
    if(CODEGEN_CALL_CONV==CC_INTERRUPT) {
        CODEGEN_FUNCTION_FLAGS|=FF_FAR;
        FRAME_HEADER_SIZE=18;
        CODEGEN_USED_REG_MASK|=0x300;
        OP(0); OP(4); OP(6); OP(2); OP(12); OP(13); OP(8); OP(9); OP(10);
        EMIT_LOAD_DGROUP_HOOK(REG_BP);
        EMIT_INSN_REG_REG(OPC_MOV_W,REG_DS,REG_BP);
        if(FRAME_LOCALS_SIZE || CODEGEN_PARAMS_SIZE || STACK_BALANCE_NEEDED || OPTION_STANDARD_FRAME)
            EMIT_INSN_REG_REG(OPC_MOV_W,REG_BP,REG_SP);
        EMIT_FRAME_ALLOCATE();
        CODEGEN_FUNCTION_FLAGS|=FF_FRAME_MADE;
    } else if(CODEGEN_FUNCTION_FLAGS&FF_SAVES_REGS) {
        if(CODEGEN_FUNCTION_FLAGS&FF_FAR) FRAME_HEADER_SIZE=20;
        else FRAME_HEADER_SIZE=18;
        CODEGEN_USED_REG_MASK|=0x300;
        OP(0); OP(6); OP(2); OP(4); OP(11); OP(10); OP(8); OP(9); OP(13); OP(12);
        if(CODEGEN_FUNCTION_FLAGS&FF_LOADS_DS) {
            EMIT_LOAD_DGROUP_HOOK(REG_BP);
            EMIT_INSN_REG_REG(OPC_MOV_W,REG_DS,REG_BP);
        }
        EMIT_INSN_REG_REG(OPC_MOV_W,REG_BP,REG_SP);
        EMIT_FRAME_ALLOCATE();
        CODEGEN_FUNCTION_FLAGS|=FF_FRAME_MADE;
    } else {
        if(FRAME_LOCALS_SIZE || CODEGEN_PARAMS_SIZE || (ASM_OUTPUT_FLAGS&4) || STACK_BALANCE_NEEDED ||
           (OPTION_OVERLAY_CODE && (CODEGEN_FUNCTION_FLAGS&FF_FAR)) || OPTION_STANDARD_FRAME) {
            FRAME_HEADER_SIZE=2;
            if(OPTION_TARGET_CPU && !OPTION_OPTIMIZE_SPEED && !OPTION_OVERLAY_CODE && FRAME_LOCALS_SIZE>0)
                EMIT_INSN_REG_IMM(OPC_ENTER,14,FRAME_LOCALS_SIZE);   /* 1.01: ENTER 0x91 (2.0 0x92) */
            else {
                if((OPTION_OVERLAY_CODE==1 && (CODEGEN_FUNCTION_FLAGS&FF_NEAR)) ||
                   (OPTION_OVERLAY_CODE==2 && (CODEGEN_FUNCTION_FLAGS&FF_FAR)))
                    EMIT_INSN_REG(OPC_INC_W,REG_BP);
                OP(10);
                EMIT_INSN_REG_REG(OPC_MOV_W,REG_BP,REG_SP);
                EMIT_FRAME_ALLOCATE();
            }
            CODEGEN_FUNCTION_FLAGS|=FF_FRAME_MADE;
        } else CODEGEN_FUNCTION_FLAGS&=~FF_FRAME_MADE;
        if(CODEGEN_USED_REG_MASK&0x100) {
            OP(8);
            FRAME_PUSHED_REG_BYTES+=2;
        }
        if(CODEGEN_USED_REG_MASK&0x200) {
            OP(9);
            FRAME_PUSHED_REG_BYTES+=2;
        }
        /* 1.01: the memory model is tested first */
        if(OPTION_MEMORY_MODEL==MM_HUGE || (CODEGEN_FUNCTION_FLAGS&FF_LOADS_DS)) {
            OP(13);
            FRAME_PUSHED_REG_BYTES+=2;
            if(CODEGEN_FUNCTION_FLAGS&0x20) {
                OP(0);
                EMIT_LOAD_DGROUP_HOOK(REG_AX);
                EMIT_INSN_REG_REG(OPC_MOV_W,REG_DS,REG_AX);
                EMIT_INSN_REG(OPC_POP,REG_AX);
            } else {
                EMIT_LOAD_DGROUP_HOOK(REG_AX);
                EMIT_INSN_REG_REG(OPC_MOV_W,REG_DS,REG_AX);
            }
        }
    }
    EMIT_SAVED_REG_PUSHES();
    if(FUNCTION_OUTER_SCOPE_BLOCK) {
        ASSIGN_PARAM_OFFSETS();
        if(OPTION_SOURCE_DEBUG && COMPILER_MODE) EMIT_LOCALS_DEBUG_HOOK();
        EMIT_REGISTER_PARAM_MOVES();
    }
    if(CODEGEN_FUNCTION_FLAGS&FF_FRAME_MADE) FRAME_SYMBOL_MARK_HOOK(CODEGEN_FUNCTION_SYMBOL);
}
#undef OP

/* EMIT_FRAME_ALLOCATE: SUB SP,locals when there are locals. 1.01: a function of its
   own (TCC.EXE calls it from the three prologues); 2.0 writes the test inline. The
   name is not the original's. */
static void near pascal EMIT_FRAME_ALLOCATE(void)
{
    if (FRAME_LOCALS_SIZE) EMIT_INSN_REG_IMM(OPC_SUB_W, REG_SP, FRAME_LOCALS_SIZE);
}

extern void far pascal EMIT_INSN_REG(unsigned int first, unsigned char second);
extern void far pascal EMIT_INSN_REG_REG(unsigned int first, unsigned char second,
                                    unsigned char third);

/* ---- EMIT_FRAME_TEARDOWN (listing ovr_1d90_a8f5:9915) ---- */
/* EMIT_FRAME_TEARDOWN: removes the BP frame: LEAVE on a 186 or better, else MOV SP,BP
   and POP BP when there are locals; only POP BP when there was a frame without locals.
   1.01: when there was a frame, the overlay INC BP is undone here (DEC BP). */
static void near pascal EMIT_FRAME_TEARDOWN(void)
{
    if (FRAME_LOCALS_SIZE) {
        if (OPTION_TARGET_CPU) {
            EMIT_INSN_NO_OPERANDS(OPC_LEAVE);            /* 1.01: LEAVE 0x7D (2.0 0x7E) */
        } else {
            EMIT_INSN_REG_REG(OPC_MOV_W, REG_SP, REG_BP);    /* 1.01: MOV 0x9B (2.0 0x9C) */
            EMIT_INSN_REG(OPC_POP, REG_BP);              /* 1.01: POP 0x7E (2.0 0x7F) */
            _AX = _AX;
        }
    } else if (CODEGEN_FUNCTION_FLAGS & FF_FRAME_MADE) {
        EMIT_INSN_REG(OPC_POP, REG_BP);
    } else return;
    if ((OPTION_OVERLAY_CODE==1 && (CODEGEN_FUNCTION_FLAGS&FF_NEAR)) ||
        (OPTION_OVERLAY_CODE==2 && (CODEGEN_FUNCTION_FLAGS&FF_FAR))) EMIT_INSN_REG(OPC_DEC_W,REG_BP);
}

extern unsigned char (far pascal *GET_TYPE_KIND_HOOK)(unsigned int);
extern unsigned int (far pascal *SIZE_OF_TYPE_CHECKED_HOOK)(unsigned int);
extern void far pascal EMIT_INSN_REG(unsigned int,unsigned char);
extern void far pascal EMIT_INSN_REG_REG(unsigned int,unsigned char,unsigned char);
extern void far pascal EMIT_INSN_REG_IMM(unsigned int,unsigned char,unsigned int);
extern void (far pascal *EPILOGUE_DONE_HOOK)(void);

/* ---- STAOV0D6 (listing ovr_1d90_a8f5:9966) ---- */
/* EMIT_EPILOGUE: emits the current function's exit code; 'first'/'second' are the closing
   source file and line (GENERATE_FUNCTION_CODE passes them as one far-pointer argument).
   Interrupt functions pop all registers and IRET. Save-all functions store the return
   value (AX, and DX for 3- or 4-byte structs, longs and far pointers; not for floats)
   into the saved register slots and pop everything (BX twice: the first pop only
   discards the saved SP). Ordinary ones pop DS, DI, SI, drop the 8087 slots, tear the
   frame down (undoing the overlay INC BP) and return (RETF/RET, 'n' for conventions 2
   and 3). Ends the outer scope's debug records and calls EPILOGUE_DONE_HOOK. */
void far pascal EMIT_EPILOGUE(unsigned int first,unsigned int second)
{
    unsigned int size;
    /* 1.01: the closing line is passed whatever the line-number options */
    LINE_NUMBER_HOOK(first,second);
    if (CODEGEN_CALL_CONV==CC_INTERRUPT) {
        EMIT_SAVED_REG_POPS(EXPR_FLAGS[GET_TYPE_KIND_HOOK(CODEGEN_RETURN_TYPE)]&KF_FLOATING);
        EMIT_FRAME_TEARDOWN();
        EMIT_INSN_REG(OPC_POP,REG_DI);
        EMIT_INSN_REG(OPC_POP,REG_SI);
        EMIT_INSN_REG(OPC_POP,REG_DS);
        EMIT_INSN_REG(OPC_POP,REG_ES);
        EMIT_INSN_REG(OPC_POP,REG_DX);
        EMIT_INSN_REG(OPC_POP,REG_CX);
        EMIT_INSN_REG(OPC_POP,REG_BX);
        EMIT_INSN_REG(OPC_POP,REG_AX);
        EMIT_INSN_NO_OPERANDS(OPC_IRET);    /* 1.01: IRET 0xA2 (2.0 0xA3) */
    } else if (CODEGEN_FUNCTION_FLAGS&FF_SAVES_REGS) {
        _SI=1;
        switch (GET_TYPE_KIND_HOOK(CODEGEN_RETURN_TYPE)) {
        case TK_STRUCT: case TK_UNION:
            /* 1.01: the size is a local of the frame, not DI */
            size=SIZE_OF_TYPE_CHECKED_HOOK(CODEGEN_RETURN_TYPE);
            /* 1.01: a size of 1 or 2 does not fall to the far test */
            if (size<=4) {
                if (size>2) _SI|=4;
            } else if (CODEGEN_FUNCTION_FLAGS&FF_FAR) _SI|=4;
            break;
        case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
            _SI|=4;
            break;
        case TK_FLOAT: case TK_DOUBLE: case TK_LDOUBLE:   /* 1.01: no case 12 (its table entry is the default) */
            _SI=0;
            break;
        }
        if (_SI) {
            /* 1.01: AX goes to FRAME_HEADER_SIZE itself (2.0 FRAME_HEADER_SIZE-2) */
            EMIT_INSN_STACK_REG(OPC_MOV_W,FRAME_HEADER_SIZE,REG_AX);
            if (_SI&4) EMIT_INSN_STACK_REG(OPC_MOV_W,FRAME_HEADER_SIZE-4,REG_DX);
        }
        if (FRAME_LOCALS_SIZE) EMIT_INSN_REG_REG(OPC_MOV_W,REG_SP,REG_BP);
        EMIT_INSN_REG(OPC_POP,REG_ES);
        EMIT_INSN_REG(OPC_POP,REG_DS);
        EMIT_INSN_REG(OPC_POP,REG_DI);
        EMIT_INSN_REG(OPC_POP,REG_SI);
        EMIT_INSN_REG(OPC_POP,REG_BP);
        EMIT_INSN_REG(OPC_POP,REG_BX);
        EMIT_INSN_REG(OPC_POP,REG_BX);
        EMIT_INSN_REG(OPC_POP,REG_DX);
        EMIT_INSN_REG(OPC_POP,REG_CX);
        EMIT_INSN_REG(OPC_POP,REG_AX);
        _DI=(CODEGEN_FUNCTION_FLAGS&FF_FAR) ? 0xA0:0xA1;     /* 1.01: RETF 0xA0, RET 0xA1 */
        if ((CODEGEN_CALL_CONV==CC_PASCAL || CODEGEN_CALL_CONV==CC_REGISTER) && CODEGEN_PARAMS_SIZE)
            EMIT_INSN_REG_IMM(_DI,14,CODEGEN_PARAMS_SIZE);
        else {
            EMIT_INSN_NO_OPERANDS(_DI);
            /* 1.01: -y on the opts line (a line-number op) keeps this call's tail
               apart; 2.0's no-op _AX=_AX is not needed (without both, it is merged). */
        }
    } else {
        /* 1.01: the memory model is tested first */
        if (OPTION_MEMORY_MODEL==MM_HUGE || (CODEGEN_FUNCTION_FLAGS&FF_LOADS_DS)) EMIT_INSN_REG(OPC_POP,REG_DS);
        if (CODEGEN_USED_REG_MASK&0x200) EMIT_INSN_REG(OPC_POP,REG_DI);
        if (CODEGEN_USED_REG_MASK&0x100) EMIT_INSN_REG(OPC_POP,REG_SI);
        EMIT_SAVED_REG_POPS(EXPR_FLAGS[GET_TYPE_KIND_HOOK(CODEGEN_RETURN_TYPE)]&KF_FLOATING);
        EMIT_FRAME_TEARDOWN();
        /* 1.01: DI, not SI */
        _DI=(CODEGEN_FUNCTION_FLAGS&FF_FAR) ? 0xA0:0xA1;
        if ((CODEGEN_CALL_CONV==CC_PASCAL || CODEGEN_CALL_CONV==CC_REGISTER) && CODEGEN_PARAMS_SIZE)
            EMIT_INSN_REG_IMM(_DI,14,CODEGEN_PARAMS_SIZE);
        else EMIT_INSN_NO_OPERANDS(_DI);
    }
    if (FUNCTION_OUTER_SCOPE_BLOCK && OPTION_SOURCE_DEBUG) {
        SCOPE_EXIT_DEBUG_HOOK(OUTER_SCOPE_EXIT_VALUE);
        SCOPE_EXIT_DEBUG_HOOK(0xFFFE);
    }
    EPILOGUE_DONE_HOOK();
}

/* ---- CLEAR_VARIABLE_TABLE (listing ovr_1d90_a8f5:9C9D) ---- */

/* CLEAR_VARIABLE_TABLE: empties the variable table and clears STACK_BALANCE_NEEDED (the
   last step of GENERATE_FUNCTION_CODE). */
void far pascal CLEAR_VARIABLE_TABLE(void)
{
    VARIABLE_TABLE_FREE_LIST = 0;
    VARIABLE_TABLE_END = 2;
    STACK_BALANCE_NEEDED = 0;
}

extern unsigned int FLOW_BLOCK_POOL_SEG; extern unsigned int VARIABLE_TABLE_SEG;
extern unsigned int (far pascal *TYPE_HOOK)(unsigned int);
extern unsigned int (far pascal *SIZE_OF_TYPE_CHECKED_HOOK)(unsigned int);
extern void (far pascal *SET_SYMBOL_OFFSET_HOOK)(unsigned int,unsigned int);

/* ---- STAOV0D8 (listing ovr_1d90_a8f5:9CB3) ---- */
/* ASSIGN_LOCAL_OFFSETS: gives frame offsets (VAR_FRAME_OFFSET, also told to the front end
   through SET_SYMBOL_OFFSET_HOOK) to the used autos of scope 'node' that are not in
   registers, going down from offset 'amount'. 'mode' 0 places only variables of up to
   10 bytes, 1 only bigger ones. Everything but chars is word-aligned. Each nested scope
   starts again where its parent ended, so sibling scopes share stack space. Sets
   FRAME_LOCALS_SIZE to the deepest point (rounded to a word) and returns it. */
unsigned int far pascal ASSIGN_LOCAL_OFFSETS(unsigned int node,unsigned int amount,unsigned int mode)
{
    unsigned int child,maximum;
    register unsigned int cursor,needed;
    for(cursor=2;cursor<VARIABLE_TABLE_END;cursor+=0x1E) {  /* 1.01: entries are 1Eh bytes */
        _ES=VARIABLE_TABLE_SEG;
        if(ES_W(cursor,VAR_SCOPE_BLOCK)!=node) continue;
        _ES=VARIABLE_TABLE_SEG;
        if(ES_B(cursor,VAR_SYMBOL_KIND)!=SC_AUTO) continue;
        _ES=VARIABLE_TABLE_SEG;
        if(ES_W(cursor,VAR_USE_COUNT)==0) continue;
        if(ES_B(cursor,VAR_FLAGS)&VARF_IN_REGISTER) continue;
        _ES=VARIABLE_TABLE_SEG;
        if(ES_B(cursor,VAR_TYPE_KIND)==TK_ARRAY) {
            _AX=TYPE_HOOK(ES_W(cursor,VAR_SYMBOL));
            _ES=VARIABLE_TABLE_SEG;
            ES_W(cursor,VAR_TYPE)=_AX;
        }
        _ES=VARIABLE_TABLE_SEG;
        if(ES_W(cursor,VAR_TYPE) && ES_B(cursor,VAR_TYPE_KIND)>TK_HUGE_PTR)
            needed=SIZE_OF_TYPE_CHECKED_HOOK(ES_W(cursor,VAR_TYPE));
        else {
            _ES=VARIABLE_TABLE_SEG;
            needed=KIND_SIZE_TABLE[ES_B(cursor,VAR_TYPE_KIND)*4];
        }
        if(needed>10) {
            if(mode==0) continue;
        } else if(mode!=0) continue;
        _ES=VARIABLE_TABLE_SEG;
        ES_W(cursor,VAR_FRAME_OFFSET)=amount-needed;
        if(ES_B(cursor,VAR_TYPE_KIND)>TK_UCHAR) ES_W(cursor,VAR_FRAME_OFFSET)&=~1;
        _ES=VARIABLE_TABLE_SEG;
        if(ES_W(cursor,VAR_SYMBOL)) SET_SYMBOL_OFFSET_HOOK(ES_W(cursor,VAR_SYMBOL),ES_W(cursor,VAR_FRAME_OFFSET));
        _ES=VARIABLE_TABLE_SEG;
        amount=ES_W(cursor,VAR_FRAME_OFFSET);
    }
    maximum=-amount;
    _BX=node;
    _ES=FLOW_BLOCK_POOL_SEG;
    child=ES_W(_BX,CNODE_SCOPE_CHILD);
    while(child) {
        needed=ASSIGN_LOCAL_OFFSETS(child,amount,mode);
        if(needed>maximum) maximum=needed;
        _BX=child;
        _ES=FLOW_BLOCK_POOL_SEG;
        child=ES_W(_BX,CNODE_SCOPE_SIBLING);
    }
    FRAME_LOCALS_SIZE=(maximum+1)&0xFFFE;
    return maximum;
}

extern unsigned int VARIABLE_TABLE_SEG;

/* ---- COMPUTE_PARAMS_SIZE (listing ovr_1d90_a8f5:9DF2) ---- */
extern unsigned int (far pascal *SIZE_OF_TYPE_CHECKED_HOOK)(unsigned int);

/* COMPUTE_PARAMS_SIZE: CODEGEN_PARAMS_SIZE = total size of the parameters, each rounded to
   a word; a float parameter of a function without prototype (no CODEGEN_PARAM_LIST)
   arrives as a double (8 bytes). 1.01: every other parameter is sized by its own type
   (2.0 promotes the small kinds through MODE_HOOK first). */
void far pascal COMPUTE_PARAMS_SIZE(void)
{
    _DI = 0;
    _SI = 2;
    while (_SI < VARIABLE_TABLE_END) {
        _ES = VARIABLE_TABLE_SEG;
        if (*((unsigned char far *)MK_FP(_ES, _SI + VAR_SYMBOL_KIND)) == SC_PARAM) {
            _ES = VARIABLE_TABLE_SEG;
            if (*((unsigned char far *)MK_FP(_ES, _SI + VAR_TYPE_KIND)) == TK_FLOAT &&
                CODEGEN_PARAM_LIST == 0) {
                _DI += 8;
            } else {
                _ES = VARIABLE_TABLE_SEG;
                _AX = SIZE_OF_TYPE_CHECKED_HOOK(*((unsigned int far *)MK_FP(_ES, _SI + VAR_TYPE)));
                _DI += _AX;
                if (_DI & 1)
                    _DI++;
            }
        }
        _SI += 0x1E;    /* 1.01: entries are 1Eh bytes */
    }
    CODEGEN_PARAMS_SIZE = _DI;
}

extern unsigned int VARIABLE_TABLE_SEG;
extern unsigned int (far pascal *SIZE_OF_TYPE_CHECKED_HOOK)(unsigned int);
extern void (far pascal *SET_SYMBOL_OFFSET_HOOK)(unsigned int,unsigned int);

/* ---- ASSIGN_PARAM_OFFSETS (listing ovr_1d90_a8f5:9E5F) ---- */
/* ASSIGN_PARAM_OFFSETS: gives each parameter its BP-relative offset: from PARAM_FRAME_BASE
   (0 for interrupt functions, else the return address size plus FRAME_HEADER_SIZE) going
   up in declaration order, or for convention 2 starting at the far end and going down.
   1.01: near and static (only EMIT_PROLOGUE calls it); no MODE_HOOK promotion. */
static void near pascal ASSIGN_PARAM_OFFSETS(void)
{
    unsigned int type,position,base;
    register unsigned int item;
    register unsigned int size;
    if (CODEGEN_CALL_CONV==CC_INTERRUPT) base=0;
    else {
        if (CODEGEN_FUNCTION_FLAGS&FF_FAR) base=4;
        else base=2;
        base+=FRAME_HEADER_SIZE;
    }
    PARAM_FRAME_BASE=base;
    if (CODEGEN_CALL_CONV==CC_PASCAL) position=CODEGEN_PARAMS_SIZE;
    else position=0;
    for (item=2;item<VARIABLE_TABLE_END;item+=0x1E) {
        if (VAR_B(item,VAR_SYMBOL_KIND)!=SC_PARAM) continue;
        type=VAR_W(item,VAR_TYPE);
        if (VAR_B(item,VAR_TYPE_KIND)==TK_FLOAT && CODEGEN_PARAM_LIST==0) size=8;
        else {
            size=SIZE_OF_TYPE_CHECKED_HOOK(type);
            if (size&1) ++size;
        }
        if (CODEGEN_CALL_CONV==CC_PASCAL) {
            position-=size;
            VAR_W(item,VAR_FRAME_OFFSET)=position+base;
            if (VAR_W(item,VAR_SYMBOL)) SET_SYMBOL_OFFSET_HOOK(VAR_W(item,VAR_SYMBOL),VAR_W(item,VAR_FRAME_OFFSET));
        } else {
            VAR_W(item,VAR_FRAME_OFFSET)=position+base;
            if (VAR_W(item,VAR_SYMBOL)) SET_SYMBOL_OFFSET_HOOK(VAR_W(item,VAR_SYMBOL),VAR_W(item,VAR_FRAME_OFFSET));
            position+=size;
        }
    }
}

extern unsigned int VARIABLE_TABLE_SEG;
extern unsigned int far pascal NEW_VARIABLE_NODE(unsigned int,unsigned int,unsigned int,unsigned char);
extern void far pascal EMIT_INSN_REG(unsigned int,unsigned char);

/* ---- EMIT_REGISTER_PARAM_MOVES (listing ovr_1d90_a8f5:9F63) ---- */
/* EMIT_REGISTER_PARAM_MOVES: at function entry: an unprototyped float parameter, passed
   as a double, is narrowed in place (FLD qword, FSTP dword, FWAIT: ops 0x66, 0x6A, 0x57);
   then every parameter given a register is loaded into it from its frame slot (MOV word
   or byte, or FLD and op 0x6A to an 8087 register for floating ones). VAR_FLAGS 2 is
   cleared meanwhile so the operand is the memory slot, and set again afterwards.
   1.01: the word operand's node does not record the variable (OPND_VARIABLE). */
static void near pascal EMIT_REGISTER_PARAM_MOVES(void)
{
    unsigned int first;
    unsigned char selected;
    for (_SI=2;_SI<VARIABLE_TABLE_END;_SI+=0x1E) {
        _ES=VARIABLE_TABLE_SEG;
        if (ES_B(_SI,VAR_SYMBOL_KIND)!=SC_PARAM) continue;
        _ES=VARIABLE_TABLE_SEG;
        if (ES_B(_SI,VAR_FLAGS)&VARF_IN_REGISTER) continue;
        _ES=VARIABLE_TABLE_SEG;
        if (ES_B(_SI,VAR_TYPE_KIND)!=TK_FLOAT || CODEGEN_PARAM_LIST!=0) continue;
        first=NEW_VARIABLE_NODE(OPC_VAR_DBL,ES_W(_SI,VAR_SYMBOL),0,0);
        _BX=first;
        _BX<<=2;
        _ES=CODE_OP_POOL_SEG;
        ES_B(_BX,COP_REGISTER)=REG_NONE;
        _DI=NEW_VARIABLE_NODE(OPC_VAR_FLT,*((unsigned int far *)MK_FP(VARIABLE_TABLE_SEG,_SI)),0,0);
        _BX=_DI;
        _BX<<=2;
        _ES=CODE_OP_POOL_SEG;
        ES_B(_BX,COP_REGISTER)=REG_NONE;
        EMIT_INSN_NODE(OPC_FLD_DBL,first);
        EMIT_INSN_NODE(OPC_FSTP_FLT,_DI);
        EMIT_INSN_NO_OPERANDS(OPC_FWAIT);
    }
    for (_SI=2;_SI<VARIABLE_TABLE_END;_SI+=0x1E) {
        _ES=VARIABLE_TABLE_SEG;
        if (ES_B(_SI,VAR_SYMBOL_KIND)!=SC_PARAM) continue;
        _ES=VARIABLE_TABLE_SEG;
        if ((ES_B(_SI,VAR_FLAGS)&VARF_IN_REGISTER)==0) continue;
        _ES=VARIABLE_TABLE_SEG;
        selected=ES_B(_SI,VAR_REGISTER);
        ES_B(_SI,VAR_FLAGS)&=~VARF_IN_REGISTER;
        if (EXPR_FLAGS[ES_B(_SI,VAR_TYPE_KIND)]&KF_FLOATING) {
            EMIT_INSN_LOCAL(ES_B(_SI,VAR_TYPE_KIND)+0x5C,_SI);
            EMIT_INSN_REG(OPC_FSTP_FLT,selected+0xF1);
        } else {
            _ES=VARIABLE_TABLE_SEG;
            if (ES_B(_SI,VAR_TYPE_KIND)>TK_UCHAR) {
                _DI=NEW_VARIABLE_NODE(OPC_VAR_W,ES_W(_SI,VAR_SYMBOL),0,0);
                _BX=_DI;
                _BX<<=2;
                _ES=CODE_OP_POOL_SEG;
                ES_B(_BX,COP_REGISTER)=REG_NONE;
                EMIT_INSN_REG_NODE(OPC_MOV_W,selected,_DI);  /* 1.01: MOV word 0x9B (2.0 0x9C) */
            } else {
                _DI=NEW_VARIABLE_NODE(OPC_VAR_B,*((unsigned int far *)MK_FP(VARIABLE_TABLE_SEG,_SI)),0,0);
                _BX=_DI;
                _BX<<=2;
                _ES=CODE_OP_POOL_SEG;
                ES_B(_BX,COP_REGISTER)=REG_NONE;
                EMIT_INSN_REG_NODE(OPC_MOV_B,selected,_DI);  /* 1.01: MOV byte 0x9A (2.0 0x9B) */
            }
        }
        _ES=VARIABLE_TABLE_SEG;
        ES_B(_SI,VAR_FLAGS)|=VARF_IN_REGISTER;
    }
}
