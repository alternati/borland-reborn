/* target: ovr158_C104UNIT */
/* Role: instruction emitters (EMIT_INSN_*). Entry points: EMIT_INSN_NO_OPERANDS,
   EMIT_INSN_STACK_REG, EMIT_INSN_VAR_REG, EMIT_INSN_REG, EMIT_INSN_NODE,
   EMIT_INSN_REG_REG, EMIT_INSN_REG_NODE, EMIT_INSN_REG_IMM (+5 more). Map of all sources:
   docs/SOURCE-MAP.md. */
/* Original CO065 (ovr_1d98_aa29) as one source. */
/* opts: -mm -G -O -Z -p -Y -a */
/* Overview: the bottom of the code generator's emit path. Every instruction the back end
   produces goes through one of the EMIT_INSN_* builders here: each fills the two operand
   records FIRST_ASM_OPERAND and SECOND_ASM_OPERAND (the same records the inline assembler
   uses) and passes an instruction number to EMIT_INSN_OPTIMIZED, which applies a few
   last-moment rewrites and calls EMIT_INSTRUCTION_HOOK (object bytes or assembly text,
   chosen by the output layer). Callers: EMITBLK.C, EMITBIN.C, EMITHIST.C, EMITHELP.C,
   EMITFPU.C, FRAME.C, SAVEREGS.C and others.
   An operand record is 9 bytes in 2.0 (10 in 1.01, value +6 and symbol +8: DATA.H): kind word (0 none, 1 register, 2 offset of a symbol plus
   displacement, 3 segment of a symbol (both immediates the output layer fixes up, probably;
   CGCALL.C pushes op 12 then op 13 for a far address), 4 immediate, 5 memory), segment
   override register (+2, FIRST_OPERAND_SEG_REG), index register (+3), base or plain
   register (+4, FIRST_OPERAND_REG), displacement or immediate (+5, FIRST_OPERAND_VALUE),
   symbol (+7); 0xFF means no register. The bytes are seg_reg, index_reg and reg in struct Operand.
   Register numbers, probably: 0 AX, 2 DX, 4 BX, 6 CX, 8 SI, 9 DI, 10 BP, 11 SP, 12 ES,
   13 DS, 14 CS, 15 SS. Instruction numbers share the numbering of code ops
   (CODE_OP_INFO_TABLE); probable meanings are given where the code shows them.
   OPERAND_FROM_NODE turns a code op (with its assigned register, variable, frame offset
   or address arithmetic) into an operand record; ADD_NODE_TO_OPERAND folds address
   arithmetic (constants, variables, op 31 additions) into one record. */
#include <dos.h>
#include "RTL.H"
#include "DATA.H"
#include "POOL.H"
#include "STRUCTS.H"
#include "CODEGEN.H"
#include "BACKEND.H"
#include "CODEOP.H"
#include "SYMKIND.H"
/* 1.01: the code ops above 0x73 are numbered one lower than 2.0's (2.0 inserted op 0x74,
   popf; tools/codes101.py), and CODE_OP_INFO_TABLE's entries are 20 bytes, not 19. The
   literals below are 1.01's; the comments keep 2.0's numbers. */

extern struct Operand FIRST_ASM_OPERAND;

static void near pascal EMIT_INSN_OPTIMIZED(register int kind);

/* ---- EMIT_INSN_NO_OPERANDS (listing ovr_1d98_aa29:A290) ---- */
/* EMIT_INSN_NO_OPERANDS: emits instruction 'value' with no operands. */
void far pascal EMIT_INSN_NO_OPERANDS(unsigned int value)
{
    FIRST_ASM_OPERAND.kind = OPK_NONE;
    SECOND_ASM_OPERAND.kind = OPK_NONE;
    EMIT_INSN_OPTIMIZED(value);
}

/* ---- EMIT_INSN_STACK_REG (listing ovr_1d98_aa29:A2A9) ---- */
/* EMIT_INSN_STACK_REG: emits instruction 'value1' with operands [BP+value2] (register 10
   as base, no index, no segment override) and register 'value3'. */
void far pascal EMIT_INSN_STACK_REG(unsigned int value1, unsigned int value2, unsigned char value3)
{
    RTL_MEMSET(&FIRST_ASM_OPERAND, 0, 10); /* 1.01: 10-byte record */
    FIRST_OPERAND_INDEX_REG = 0xFF;
    FIRST_OPERAND_SEG_REG = 0xFF;
    FIRST_ASM_OPERAND.kind = OPK_MEMORY;
    FIRST_OPERAND_REG = REG_BP;
    FIRST_OPERAND_VALUE = value2;
    SECOND_ASM_OPERAND.kind = OPK_REGISTER;
    SECOND_OPERAND_REG = value3;
    EMIT_INSN_OPTIMIZED(value1);
}

void far pascal EMIT_INSN_VAR_REG(unsigned int value, unsigned int variable, unsigned char mode);
extern unsigned int VARIABLE_TABLE_SEG;

/* ---- EMIT_INSN_VAR_REG (TCC.EXE ovr158+5Eh) ---- */
/* EMIT_INSN_VAR_REG: 1.01 has this where 2.0 has EMIT_INSN_REG_STACK (the same place in
   the file, the last stub entry of the overlay; the name is descriptive): emits 'value'
   with variable-table entry 'variable' as first operand (its register when it is a
   register variable, VAR_FLAGS 2, else its frame slot [BP+VAR_FRAME_OFFSET]) and register
   'mode' as second, or no second operand when 'mode' is 0xFF. */
void far pascal EMIT_INSN_VAR_REG(unsigned int value, register unsigned int variable, unsigned char mode)
{
    if (VAR_B(variable,VAR_FLAGS)&VARF_IN_REGISTER) {
        FIRST_ASM_OPERAND.kind = OPK_REGISTER;
        FIRST_OPERAND_REG = VAR_B(variable,VAR_REGISTER);
    } else {
        RTL_MEMSET(&FIRST_ASM_OPERAND, 0, 10);
        FIRST_ASM_OPERAND.kind = OPK_MEMORY;
        FIRST_OPERAND_REG = REG_BP;
        FIRST_OPERAND_INDEX_REG = 0xFF;
        FIRST_OPERAND_SEG_REG = 0xFF;
        FIRST_OPERAND_VALUE = VAR_W(variable,VAR_FRAME_OFFSET);
    }
    if (mode != 0xFF) {
        SECOND_ASM_OPERAND.kind = OPK_REGISTER;
        SECOND_OPERAND_REG = mode;
    } else
        SECOND_ASM_OPERAND.kind = OPK_NONE;
    EMIT_INSN_OPTIMIZED(value);
}

void far pascal EMIT_INSN_REG(unsigned int value, unsigned char mode);

/* ---- EMIT_INSN_REG (listing ovr_1d98_aa29:A333) ---- */
/* EMIT_INSN_REG: emits instruction 'value' with the single register operand 'mode'. */
void far pascal EMIT_INSN_REG(unsigned int value, unsigned char mode)
{
    FIRST_ASM_OPERAND.kind = OPK_REGISTER;
    FIRST_OPERAND_REG = mode;
    SECOND_ASM_OPERAND.kind = OPK_NONE;
    EMIT_INSN_OPTIMIZED(value);
}

static void near pascal OPERAND_FROM_NODE(char near *output,unsigned int node);

/* ---- EMIT_INSN_NODE (listing ovr_1d98_aa29:A352) ---- */
/* EMIT_INSN_NODE: emits instruction 'first' whose one operand is code op 'second' (an op
   number), converted by OPERAND_FROM_NODE. */
void far pascal EMIT_INSN_NODE(unsigned int first, unsigned int second)
{
    OPERAND_FROM_NODE((char near *)&FIRST_ASM_OPERAND, second);
    SECOND_ASM_OPERAND.kind = OPK_NONE;
    EMIT_INSN_OPTIMIZED(first);
}

void far pascal EMIT_INSN_REG_REG(unsigned int value, signed char second, signed char third);

/* ---- EMIT_INSN_REG_REG (listing ovr_1d98_aa29:A36F) ---- */
/* EMIT_INSN_REG_REG: emits 'value' with register operands 'second' (destination) and
   'third'. When both are segment registers (12 and up) there is no such move on the x86,
   so it becomes PUSH third / POP second (0x94 / 0x7F). */
void far pascal EMIT_INSN_REG_REG(unsigned int value, signed char second, signed char third)
{
    /* 1.01: no test that the two registers differ (2.0 added it: TCC.EXE pushes and pops
       at once) */
    if (second >= REG_ES && third >= REG_ES) {
        EMIT_INSN_REG(OPC_PUSH_W,(unsigned char)third);  /* 1.01: 2.0's 0x94 */
        EMIT_INSN_REG(OPC_POP,(unsigned char)second); /* 1.01: 2.0's 0x7F */
        return;
    }
    FIRST_ASM_OPERAND.kind = OPK_REGISTER;
    FIRST_OPERAND_REG = second;
    SECOND_ASM_OPERAND.kind = OPK_REGISTER;
    SECOND_OPERAND_REG = third;
    EMIT_INSN_OPTIMIZED(value);
}

/* ---- EMIT_INSN_REG_NODE (listing ovr_1d98_aa29:A3C2) ---- */
/* EMIT_INSN_REG_NODE: emits 'value' with register 'mode' and code op 'flags' (an op
   number, despite the name). 1.01 emits it directly; 2.0 added the detour through
   EMIT_INSN_REG_REG when the op sits in a register (TCC.EXE has no test and no register
   copy of 'value'). */
void far pascal EMIT_INSN_REG_NODE(unsigned int value,unsigned char mode,unsigned int flags)
{
    FIRST_ASM_OPERAND.kind=OPK_REGISTER;
    FIRST_OPERAND_REG=mode;
    OPERAND_FROM_NODE((char near *)&SECOND_ASM_OPERAND,flags);
    EMIT_INSN_OPTIMIZED(value);
}

void far pascal EMIT_INSN_REG_IMM(unsigned int value, unsigned char mode, unsigned int detail);

/* ---- EMIT_INSN_REG_IMM (listing ovr_1d98_aa29:A3FE) ---- */
/* EMIT_INSN_REG_IMM: emits 'value' with register 'mode' and immediate 'detail'. */
void far pascal EMIT_INSN_REG_IMM(unsigned int value, unsigned char mode, unsigned int detail)
{
    FIRST_ASM_OPERAND.kind = OPK_REGISTER;
    FIRST_OPERAND_REG = mode;
    SECOND_ASM_OPERAND.kind = OPK_IMMEDIATE;
    SECOND_OPERAND_VALUE = detail;
    EMIT_INSN_OPTIMIZED(value);
}

/* ---- EMIT_INSN_NODE_REG (listing ovr_1d98_aa29:A423) ---- */
/* EMIT_INSN_NODE_REG: emits 'value' with code op 'index' then register 'mode'. */
void far pascal EMIT_INSN_NODE_REG(unsigned int value, unsigned int index, unsigned char mode)
{
    OPERAND_FROM_NODE((char near *)&FIRST_ASM_OPERAND, index);
    SECOND_ASM_OPERAND.kind = OPK_REGISTER;
    SECOND_OPERAND_REG = mode;
    EMIT_INSN_OPTIMIZED(value);
}

/* ---- EMIT_INSN_NODE_NODE (listing ovr_1d98_aa29:A446) ---- */
/* EMIT_INSN_NODE_NODE: emits instruction 'third' with code ops 'second' (first operand)
   and 'first' (second operand); the parameter names count from the right. */
void far pascal EMIT_INSN_NODE_NODE(unsigned int third, unsigned int second, unsigned int first)
{
    OPERAND_FROM_NODE((char near *)&FIRST_ASM_OPERAND, second);
    OPERAND_FROM_NODE((char near *)&SECOND_ASM_OPERAND, first);
    EMIT_INSN_OPTIMIZED(third);
}

/* ---- EMIT_INSN_NODE_IMM (listing ovr_1d98_aa29:A467) ---- */
/* EMIT_INSN_NODE_IMM: emits 'value' with code op 'index' and immediate 'detail'. */
void far pascal EMIT_INSN_NODE_IMM(unsigned int value, unsigned int index, unsigned int detail)
{
    OPERAND_FROM_NODE((char near *)&FIRST_ASM_OPERAND, index);
    SECOND_ASM_OPERAND.kind = OPK_IMMEDIATE;
    SECOND_OPERAND_VALUE = detail;
    EMIT_INSN_OPTIMIZED(value);
}

/* ---- EMIT_INSN_LOCAL (listing ovr_1d98_aa29:A48A) ---- */
/* EMIT_INSN_LOCAL: emits 'value1' with one operand, the frame slot [BP+offset] of
   variable-table entry 'value2' (VAR_FRAME_OFFSET). Used for 8087 spill temporaries
   (EMITHIST.C). 1.01: 'value2' is not a register parameter (TCC.EXE reads it into BX). */
void far pascal EMIT_INSN_LOCAL(unsigned int value1, unsigned int value2)
{
    RTL_MEMSET(&FIRST_ASM_OPERAND, 0, 10);
    FIRST_ASM_OPERAND.kind = OPK_MEMORY;
    FIRST_OPERAND_REG = REG_BP;
    FIRST_OPERAND_INDEX_REG = 0xFF;
    FIRST_OPERAND_SEG_REG = 0xFF;
    FIRST_OPERAND_VALUE = *((unsigned int far *)MK_FP(VARIABLE_TABLE_SEG, value2 + VAR_FRAME_OFFSET));
    SECOND_ASM_OPERAND.kind = OPK_NONE;
    EMIT_INSN_OPTIMIZED(value1);
}

static void near pascal FLUSH_PENDING_MARKER(register unsigned int kind);
extern signed char INSN_57_PENDING,INSN_9C_DEFERRED;

/* ---- EMIT_INSN_OPTIMIZED (listing ovr_1d98_aa29:A4D3) ---- */
/* EMIT_INSN_OPTIMIZED: last-moment rewrites of instruction 'kind' with the operands
   already in FIRST_ASM_OPERAND/SECOND_ASM_OPERAND, then the output hook. Two
   instructions are held back instead of emitted at once:
   - a 'MOV ES,memory' (0x98/0x99/0x9C with register 12 and a memory operand) is kept in
     INSN_9C_DEFERRED_OPERAND; if the next instruction is MOV word reg,[same address-2]
     the pair becomes LES reg,[address] (0x96), otherwise the held move is emitted first
     (the current operands are saved around it);
   - FWAIT (0x57) is only noted in INSN_57_PENDING and emitted by FLUSH_PENDING_MARKER
     before the next instruction that needs it.
   The other rewrites are size optimisations: compare with 0 becomes 0x4C/0x4D (probably
   OR or TEST of the register with itself), MOV reg,0 becomes 0x4F (probably XOR), a move
   of a register to itself is dropped, ADD/SUB by 1, -1 (and 2 for word registers) become
   INC/DEC instructions, and 0xAE/0xB1 emit nothing. */
static void near pascal EMIT_INSN_OPTIMIZED(register int kind)
{
    unsigned char saved[30]; /* 1.01: three 10-byte records (sub sp,1Eh; moves of 1Eh) */
    if(INSN_9C_DEFERRED) {
        if(kind==OPC_MOV_W && INSN_9C_DEFERRED_OPERAND.reg==SECOND_ASM_OPERAND.reg &&
           INSN_9C_DEFERRED_OPERAND.index_reg==SECOND_ASM_OPERAND.index_reg && INSN_9C_DEFERRED_OPERAND.seg_reg==SECOND_ASM_OPERAND.seg_reg &&
           INSN_9C_DEFERRED_OPERAND.symbol==SECOND_ASM_OPERAND.symbol && SECOND_ASM_OPERAND.value+2==INSN_9C_DEFERRED_OPERAND.value)
            kind=OPC_LES; /* 1.01: 2.0's 0x9C, 0x96 */
        else {
            RTL_MEMMOVE(saved,&FIRST_ASM_OPERAND,30);
            FIRST_ASM_OPERAND.kind=OPK_REGISTER;
            FIRST_OPERAND_REG=REG_ES;
            SECOND_ASM_OPERAND=INSN_9C_DEFERRED_OPERAND;
            EMIT_INSTRUCTION_HOOK(OPC_MOV_W); /* 1.01: 2.0's 0x9C */
            RTL_MEMMOVE(&FIRST_ASM_OPERAND,saved,30);
        }
        INSN_9C_DEFERRED=0;
    }
    switch(kind) {
    case OPC_FWAIT:
        INSN_57_PENDING=1;
        return;
    case OPC_CMP_B: case OPC_CMP_W: /* 1.01: 2.0's 0x80, 0x81; the result 0x4C/0x4D is the same */
        if(FIRST_ASM_OPERAND.kind==OPK_REGISTER && SECOND_ASM_OPERAND.kind==OPK_IMMEDIATE && SECOND_ASM_OPERAND.value==0) {
            kind+=-0x33;
            SECOND_ASM_OPERAND.kind=OPK_REGISTER;
            SECOND_ASM_OPERAND.reg=FIRST_OPERAND_REG;
        }
        break;
    case OPC_PUSH_B:       /* 1.01: 2.0's 0x93 */
        kind=OPC_PUSH_W;   /* 1.01: 2.0's 0x94 */
        break;
    case OPC_COPY_W: case OPC_COPY_ANY_W: case OPC_MOV_W: /* 1.01: 2.0's 0x98, 0x99, 0x9C */
        if(FIRST_ASM_OPERAND.kind==OPK_REGISTER && FIRST_OPERAND_REG==REG_ES && SECOND_ASM_OPERAND.kind==OPK_MEMORY) {
            INSN_9C_DEFERRED_OPERAND=SECOND_ASM_OPERAND;
            INSN_9C_DEFERRED=1;
            return;
        }
        if(FIRST_ASM_OPERAND.kind==OPK_REGISTER && SECOND_ASM_OPERAND.kind==OPK_IMMEDIATE && SECOND_ASM_OPERAND.value==0) {
            kind=OPC_XOR_W;
            SECOND_ASM_OPERAND.kind=OPK_REGISTER;
            SECOND_ASM_OPERAND.reg=FIRST_OPERAND_REG;
            break;
        }
    case OPC_COPY_B: case OPC_MOV_B: /* 1.01: 2.0's 0x97, 0x9B */
        /* MOV between registers: drop a move to the same register; a byte move whose source is
           register 8 or above (no byte form) is made a word MOV (0x9C). The self-assignment of
           FIRST_OPERAND_REG is a shape kept for byte matching. */
        if(FIRST_ASM_OPERAND.kind==OPK_REGISTER && SECOND_ASM_OPERAND.kind==OPK_REGISTER) {
            if((signed char)FIRST_OPERAND_REG==SECOND_ASM_OPERAND.reg) return;
            if(kind!=OPC_MOV_W && kind!=OPC_COPY_W && SECOND_ASM_OPERAND.reg>REG_CH) { /* 1.01: 2.0's 0x9C, 0x98 */
                kind=OPC_MOV_W;
                FIRST_OPERAND_REG=FIRST_OPERAND_REG;
            }
        }
        break;
    /* ADD byte/word (0x1E/0x1F) by 1 -> INC (0x58/0x59); word register by 2 -> two INCs (one
       emitted by the recursive call, one by the normal path); by -1 -> DEC (0x5A/0x5B). */
    case OPC_ADD_B: case OPC_ADD_W:
        if(SECOND_ASM_OPERAND.kind==OPK_IMMEDIATE) {
            if(SECOND_ASM_OPERAND.value==1) {
                SECOND_ASM_OPERAND.kind=OPK_NONE;
                kind+=0x3A;
            } else if(SECOND_ASM_OPERAND.value==2 && FIRST_ASM_OPERAND.kind==OPK_REGISTER && kind==OPC_ADD_W) {
                SECOND_ASM_OPERAND.kind=OPK_NONE;
                kind+=0x3A;
                EMIT_INSN_OPTIMIZED(kind);
            } else if(SECOND_ASM_OPERAND.value==-1) {
                SECOND_ASM_OPERAND.kind=OPK_NONE;
                kind+=0x3C;
            }
        }
        break;
    /* SUB byte/word (0x27/0x28): the same with INC and DEC exchanged. */
    case OPC_SUB_B: case OPC_SUB_W:
        if(SECOND_ASM_OPERAND.kind==OPK_IMMEDIATE) {
            if(SECOND_ASM_OPERAND.value==1) {
                SECOND_ASM_OPERAND.kind=OPK_NONE;
                kind+=0x33;
            } else if(SECOND_ASM_OPERAND.value==2 && FIRST_ASM_OPERAND.kind==OPK_REGISTER && kind==OPC_SUB_W) {
                SECOND_ASM_OPERAND.kind=OPK_NONE;
                kind+=0x33;
                EMIT_INSN_OPTIMIZED(kind);
            } else if(SECOND_ASM_OPERAND.value==-1) {
                SECOND_ASM_OPERAND.kind=OPK_NONE;
                kind+=0x31;
            }
        }
        break;
    case OPC_CALLEE_POPPED: case 0xB0: /* 1.01: 2.0's 0xAE, 0xB1 */
        return;
    }
    FLUSH_PENDING_MARKER(kind);
    EMIT_INSTRUCTION_HOOK(kind);
}

extern signed char INSN_57_PENDING;

/* ---- FLUSH_PENDING_MARKER (listing ovr_1d98_aa29:A775) ---- */
/* FLUSH_PENDING_MARKER: if an FWAIT is pending, decides before instruction 'kind' whether
   it must be emitted now: when 'kind' touches memory (an operand of kind 5), is one of
   0x7E, 0x7F (POP), 0xA1, 0xA2, 0xA3, or uses register 11 (SP). The FWAIT itself is
   skipped when 'kind' has table flag 2 (probably an 8087 instruction, which waits by
   itself); either way the pending mark is then cleared. */
static void near pascal FLUSH_PENDING_MARKER(register unsigned int kind)
{
    unsigned int first,second;
    /* 1.01: 20-byte entries, the flags long at +4 (add ax,3BA6h = CODE_OP_INFO_TABLE-4;
       read at [di+4]), computed before the pending test (TCC.EXE: imul before the test) */
    register unsigned char near *description=CODE_OP_INFO_TABLE-4+kind*20;
    /* 1.01: 2.0's 0x7E, 0x7F, 0xA3, 0xA2, 0xA1 */
    if(!INSN_57_PENDING) return;
    if(FIRST_ASM_OPERAND.kind==OPK_MEMORY || SECOND_ASM_OPERAND.kind==OPK_MEMORY || kind==OPC_LEAVE || kind==OPC_POP ||
       kind==OPC_IRET || kind==OPC_RET || kind==OPC_RETF ||
       (FIRST_ASM_OPERAND.kind==OPK_REGISTER && FIRST_OPERAND_REG==REG_SP)) {
        if((*((unsigned long near *)(description+4))&OPDF_FPU)==0L) {
            first=FIRST_ASM_OPERAND.kind;
            second=SECOND_ASM_OPERAND.kind;
            FIRST_ASM_OPERAND.kind=OPK_NONE;
            SECOND_ASM_OPERAND.kind=OPK_NONE;
            EMIT_INSTRUCTION_HOOK(OPC_FWAIT);
            FIRST_ASM_OPERAND.kind=first;
            SECOND_ASM_OPERAND.kind=second;
        }
        INSN_57_PENDING=0;
    }
}

static void near pascal ASSIGN_NODE_REGISTER(unsigned int value);
static void near pascal ADD_NODE_TO_OPERAND(register struct Operand near *output,unsigned int node);
static void near pascal SET_SEGMENT_OVERRIDE(unsigned int node, unsigned char value);
extern unsigned int VARIABLE_TABLE_SEG;

/* ---- OPERAND_FROM_NODE (listing ovr_1d98_aa29:A815) ---- */
#define OW(n) (*((unsigned int near *)(output+(n))))
#define OB(n) (*((signed char near *)(output+(n))))
/* 1.01: the record's value is at +6 and its symbol at +8 (2.0's +5 and +7), and it is
   cleared with 10 bytes. */

/* OPERAND_FROM_NODE: fills the 9-byte operand record at 'output' (OW/OB read and write its
   words and bytes) for code op 'node' (an op number). An op with an assigned register is
   a register operand. Otherwise by opcode: register ops 7/8; 0xB2 a stack slot relative
   to the frame; 13/0x7C the address of a variable (its BP-relative frame slot for autos
   and parameters, which EMITBLK.C turns into LEA, else the symbol's offset); 12/0x7B the
   segment of a symbol; 15-20 and calls 0x77/0x78 a variable
   with offset, or the register of a register variable (VAR_FLAGS 2), whose number is
   adjusted by the op's register class for byte or 8087 forms; 14 the parameter area;
   21-27 an indirect operand built from the address op, with the right operand's register
   as segment override (27 reads the word at +2); 9-11 an immediate. */
static void near pascal OPERAND_FROM_NODE(char near *output,unsigned int node)
{
    unsigned int child,symbol;
    unsigned int cell;
    RTL_MEMSET(output,0,10);
    OB(2)=-1;
    OB(4)=-1;
    OB(3)=-1;
    cell=node*4;
    if (COP_B(cell,COP_REGISTER)!=REG_NONE) {
        OW(0)=OPK_REGISTER;
        OB(4)=COP_B(cell,COP_REGISTER);
        return;
    }
    switch (COP_B(cell,COP_OPCODE)) {
    case OPC_REG_B: case OPC_REG_W:
        OW(0)=OPK_REGISTER;
        OB(4)=OPND_B(cell,OPND_LEFT);
        return;
    case OPC_ARG_SLOT: /* 1.01: 2.0's 0xB2 */
        OW(6)=OPND_W(cell,OPND_LEFT)-FRAME_LOCALS_SIZE-FRAME_PUSHED_REG_BYTES;
        OB(4)=REG_BP;
        break;
    case OPC_ADDR_OFF: case OPC_DW_OFF: /* 1.01: 2.0's 0x7C */
        OW(0)=OPK_OFFSET;
        OW(6)=OPND_W(cell,OPND_RIGHT);
        if (VAR_B(OPND_W(cell,OPND_LEFT),VAR_SYMBOL_KIND)==SC_AUTO ||
            VAR_B(OPND_W(cell,OPND_LEFT),VAR_SYMBOL_KIND)==SC_PARAM) {
            OB(4)=REG_BP;
            OW(6)=OW(6)+VAR_W(OPND_W(cell,OPND_LEFT),VAR_FRAME_OFFSET);
            break;
        }
        OW(8)=VAR_W(OPND_W(cell,OPND_LEFT),VAR_SYMBOL);
        return;
    case OPC_ADDR_SEG: case OPC_DW_SEG: /* 1.01: 2.0's 0x7B */
        OW(0)=OPK_SEGMENT;
        OW(8)=VAR_W(OPND_W(cell,OPND_LEFT),VAR_SYMBOL);
        return;
    case OPC_VAR_B: case OPC_VAR_W: case OPC_VAR_HIGH_W: case OPC_VAR_FLT: case OPC_VAR_DBL: case OPC_VAR_LDBL: case OPC_CALL_NEAR: case OPC_CALL_FAR: /* 1.01: 2.0's 0x77, 0x78 */
        symbol=OPND_W(cell,OPND_LEFT);
        if (VAR_B(symbol,VAR_SYMBOL_KIND)==SC_AUTO || VAR_B(symbol,VAR_SYMBOL_KIND)==SC_PARAM) {
            if (VAR_B(symbol,VAR_FLAGS)&VARF_IN_REGISTER) {
                OB(4)=VAR_B(symbol,VAR_REGISTER);
                OW(0)=OPK_REGISTER;
                /* 1.01: 20-byte entries; no test of OB(4)>=16 and no 0x3F mask of the
                   class (2.0 added both: TCC.EXE adds the class byte as it is) */
                if (*((unsigned long near *)(CODE_OP_INFO_TABLE+COP_B(cell,COP_OPCODE)*20))&OPDF_FPU)
                    OB(4)=COP_B(cell,COP_REG_CLASS)+OB(4)+0xF0;
                return;
            }
            OW(6)=OPND_W(cell,OPND_RIGHT)+VAR_W(symbol,VAR_FRAME_OFFSET);
            OB(4)=REG_BP;
            break;
        }
        OW(8)=VAR_W(OPND_W(cell,OPND_LEFT),VAR_SYMBOL);
        OW(6)=OPND_W(cell,OPND_RIGHT);
        break;
    case OPC_PARAMS_ADDR:
        OW(6)=CODEGEN_PARAMS_SIZE+PARAM_FRAME_BASE;
        OB(4)=REG_BP;
        break;
    case OPC_IND_B: case OPC_IND_W: case OPC_IND_HIGH_W: case OPC_IND_FLT: case OPC_IND_DBL: case OPC_IND_LDBL: case OPC_IND_W_NEXT:
        ADD_NODE_TO_OPERAND((struct Operand near *)output,OPND_W(cell,OPND_LEFT));
        if (COP_B(cell,COP_OPCODE)==OPC_IND_W_NEXT) OW(6)+=2;
        if (OPND_W(cell,OPND_RIGHT)) {
            child=OPND_W(cell,OPND_RIGHT)*4;
            ASSIGN_NODE_REGISTER(child);
            SET_SEGMENT_OVERRIDE((unsigned int)output,COP_B(child,COP_REGISTER));
        }
        /* Drop a segment override that equals the default: DS (13) unless the base is BP, SS
           (15) when the base is BP. */
        if (OB(2)==REG_DS) {
            if (OB(4)!=REG_BP) OB(2)=-1;
        } else if (OB(2)==REG_SS && OB(4)==REG_BP) OB(2)=-1;
        break;
    case OPC_CONST_B: case OPC_CONST_W: case OPC_CONST_DW:
        OW(0)=OPK_IMMEDIATE;
        OW(6)=OPND_W(cell,OPND_LEFT);
        return;
    }
    OW(0)=OPK_MEMORY;
}
#undef OW
#undef OB

extern unsigned int VARIABLE_TABLE_SEG;

/* ---- ASSIGN_NODE_REGISTER (listing ovr_1d98_aa29:AAD7) ---- */
/* ASSIGN_NODE_REGISTER: for op record 'value' (offset, not number) with no register yet,
   copies in the register of a register op (8) or of a register variable named by a leaf
   op 0x10/0x11 (VAR_FLAGS 2, register at VAR_REGISTER). Written with _SI/_AL to match the
   original code. */
static void near pascal ASSIGN_NODE_REGISTER(unsigned int value)
{
    _SI = value;
    _ES = CODE_OP_POOL_SEG;
    if (*((unsigned char far *)MK_FP(_ES, _SI + COP_REGISTER)) != 0xFF)
        return;
    if (*((unsigned char far *)MK_FP(_ES, _SI)) == OPC_REG_W) {
        _AL = *((unsigned char far *)MK_FP(CODE_OPERAND_POOL_SEG, _SI));
    } else {
        _ES = CODE_OP_POOL_SEG;
        if (*((unsigned char far *)MK_FP(_ES, _SI)) != OPC_VAR_W &&
            *((unsigned char far *)MK_FP(_ES, _SI)) != OPC_VAR_HIGH_W)
            return;
        if ((*((unsigned char far *)MK_FP(VARIABLE_TABLE_SEG,
                *((unsigned int far *)MK_FP(CODE_OPERAND_POOL_SEG, _SI)) + 0x0F)) & 2) == 0) /* 1.01: VAR_FLAGS at 0Fh */
            return;
        _AL = *((unsigned char far *)MK_FP(VARIABLE_TABLE_SEG,
                *((unsigned int far *)MK_FP(CODE_OPERAND_POOL_SEG, _SI)) + 7));
    }
    *((unsigned char far *)MK_FP(CODE_OP_POOL_SEG, _SI + COP_REGISTER)) = _AL;
}

extern unsigned int VARIABLE_TABLE_SEG;

/* ---- ADD_NODE_TO_OPERAND (listing ovr_1d98_aa29:AB38) ---- */
/* ADD_NODE_TO_OPERAND: adds address op 'node' (an op number) into operand record
   'output': a register op gives the base (BP 10 or BX 4) or index (SI 8 or DI 9); a
   constant adds to the displacement; a variable address (13) adds its frame offset with BP
   as base, or sets the symbol; op 31 (probably address addition) adds both sides
   recursively. */
static void near pascal ADD_NODE_TO_OPERAND(register struct Operand near *output,unsigned int node)
{
    register unsigned int cursor;
    cursor=node*4;
    ASSIGN_NODE_REGISTER(cursor);
    if(COP_B(cursor,COP_REGISTER)!=REG_NONE) {
        if(COP_B(cursor,COP_REGISTER)==REG_BP) output->reg=COP_B(cursor,COP_REGISTER);
        else if(COP_B(cursor,COP_REGISTER)==REG_BX) output->reg=COP_B(cursor,COP_REGISTER);
        else if(COP_B(cursor,COP_REGISTER)==REG_SI) output->index_reg=COP_B(cursor,COP_REGISTER);
        else if(COP_B(cursor,COP_REGISTER)==REG_DI) output->index_reg=COP_B(cursor,COP_REGISTER);
        return;
    }
    switch((int)COP_B(cursor,COP_OPCODE)) {
    case OPC_CONST_B: case OPC_CONST_W: case OPC_CONST_DW:
        output->value+=OPND_W(cursor,OPND_LEFT);
        break;
    case OPC_ADDR_OFF:
        output->value+=OPND_W(cursor,OPND_RIGHT);
        if(VAR_B(OPND_W(cursor,OPND_LEFT),VAR_SYMBOL_KIND)==SC_AUTO || VAR_B(OPND_W(cursor,OPND_LEFT),VAR_SYMBOL_KIND)==SC_PARAM) {
            output->reg=REG_BP;
            output->value+=VAR_W(OPND_W(cursor,OPND_LEFT),VAR_FRAME_OFFSET);
        } else
            output->symbol=VAR_W(OPND_W(cursor,OPND_LEFT),VAR_SYMBOL);
        break;
    case OPC_ADD_W:
        ADD_NODE_TO_OPERAND(output,*((unsigned int far *)MK_FP(CODE_OPERAND_POOL_SEG,cursor)));
        ADD_NODE_TO_OPERAND(output,*((unsigned int far *)MK_FP(CODE_OPERAND_POOL_SEG,cursor+OPND_RIGHT)));
        break;
    }
}

/* ---- SET_SEGMENT_OVERRIDE (listing ovr_1d98_aa29:AC5F) ---- */
/* SET_SEGMENT_OVERRIDE: stores 'value' at byte 2 of the operand record at 'node'. Byte 2 is
   the segment override register (FIRST_OPERAND_SEG_REG sits at operand+2), so this
   sets the segment override, not the index register. */
static void near pascal SET_SEGMENT_OVERRIDE(unsigned int node, unsigned char value)
/* 1.01: 'node' is not a register parameter (TCC.EXE reads it into BX) */
{
    *((unsigned char near *)(node + 2)) = value;
}

/* ---- INVERT_JUMP_KIND (listing ovr_1d98_aa29:AC73) ---- */
/* INVERT_JUMP_KIND: returns the jump kind with the opposite condition, from the table
   INVERTED_JUMP_KIND. */
unsigned int far pascal INVERT_JUMP_KIND(unsigned int index)
{
    return INVERTED_JUMP_KIND[index];
}

/* IS_WORD_REGISTER: 1.01 only (TCC.EXE ovr158+9F1h, after INVERT_JUMP_KIND; no stub entry
   and no caller in the overlay, so a near function nothing here calls; the name is
   descriptive): true for register 'reg' above 7 or one of 0, 4, 6, 2 (AX, BX, CX, DX),
   false for the byte registers 1, 3, 5, 7. */
static int near pascal IS_WORD_REGISTER(signed char reg)
{
    if (reg > REG_CH) return 1;
    return reg == 0 || reg == REG_BX || reg == REG_CX || reg == REG_DX;
}
