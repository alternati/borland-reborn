/* frame.c: from tc101/tcc/src/codegen/FRAME.C (overlay ovr156): function entry and exit code
   and the stack frame layout, called from GENERATE_FUNCTION_CODE: ASSIGN_LOCAL_OFFSETS and
   COMPUTE_PARAMS_SIZE before the body, EMIT_PROLOGUE before EMIT_FUNCTION_BODY, EMIT_EPILOGUE
   after it, and CLEAR_VARIABLE_TABLE at the end.  The frame is the usual BP frame: parameters
   above BP (from PARAM_FRAME_BASE: return address plus FRAME_HEADER_SIZE), locals below it
   (FRAME_LOCALS_SIZE), then saved SI/DI (FRAME_PUSHED_REG_BYTES).  The prologue shape depends
   on the function: interrupt functions (CODEGEN_CALL_CONV 4: push all registers, load DS, end
   with IRET), functions that save all registers (CODEGEN_FUNCTION_FLAGS 10h, probably
   _saveregs: the return value is written into the saved AX/DX slots so the pops restore it),
   Windows functions (OPTION_WINDOWS_MODE), and ordinary functions.  A frame is made only when
   something needs BP; CODEGEN_FUNCTION_FLAGS 100h records that it was.  Function flags: 1 far,
   2 load DS with DGROUP (_loadds), 10h save all registers, 20h keep AX while loading DS, 40h
   and 1 select the overlay frame marker, 80h with Windows modes 3 and 5 (probably exported).
   Conventions 2 and 3 pop their parameters with RET n; 2 also lays the parameters out in
   reverse (pascal).  Registers: 0 AX, 2 DX, 4 BX, 6 CX, 8 SI, 9 DI, 10 BP, 11 SP, 12 ES, 13
   DS, 15 SS.  Instructions, probably: 94h PUSH, 7Fh POP, 9Ch MOV word, 9Bh MOV byte, 28h SUB
   word, 59h/5Bh INC/DEC word, 95h LEA, 92h ENTER, 7Eh LEAVE, A1h RETF, A2h RET, A3h IRET, 00h
   NOP; register 14 in ENTER and RET n is a placeholder for the immediate form.

   Carried from bc20/port/src/codegen/frame.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): CLEAR_VARIABLE_TABLE (the source the same); the file's other functions
   are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   ASSIGN_LOCAL_OFFSETS (the same but for names and constants).

   1.01: a variable entry is VAR_RECSIZE, 1Eh (2.0: 1Dh).

   Stage 10c part 8, written from 1.01's source with bc20/port's C beside it (carry.tsv:
   similar): EMIT_PROLOGUE, EMIT_FRAME_ALLOCATE, EMIT_FRAME_TEARDOWN, EMIT_EPILOGUE,
   COMPUTE_PARAMS_SIZE, ASSIGN_PARAM_OFFSETS, EMIT_REGISTER_PARAM_MOVES.  1.01: no Windows
   prologue and epilogue and no stack check; the start and closing lines always go to
   LINE_NUMBER_HOOK; SUB SP,locals is a function of its own (EMIT_FRAME_ALLOCATE) and the
   overlay DEC BP is part of EMIT_FRAME_TEARDOWN; parameters are sized by their own type (2.0
   promotes the small kinds through MODE_HOOK); the save-all epilogue stores AX at
   FRAME_HEADER_SIZE itself (2.0: FRAME_HEADER_SIZE-2), and a struct of 1 or 2 bytes does
   not fall to the far test; the register parameter's word operand does not record its
   variable (OPND_VARIABLE).  1.01's instruction numbers are one lower from 7Dh on: PUSH 93h,
   POP 7Eh, MOV 9Bh/9Ah, ENTER 91h, LEAVE 7Dh, RETF A0h, RET A1h, IRET A2h. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "msg.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"
#include "codeop.h"
#include "backend.h"

/* empties the variable table and clears STACK_BALANCE_NEEDED */
void CLEAR_VARIABLE_TABLE(void)
{
    VARIABLE_TABLE_FREE_LIST = 0;
    VARIABLE_TABLE_END = 2;
    STACK_BALANCE_NEEDED = 0;
}

static u16 size_of_type(u16 type) { return (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(type)); }

/* frame offsets (VAR_FRAME_OFFSET, also told to the front end) for the used autos of scope
   node that are not in registers, going down from offset amount.  mode 0 places only
   variables of up to 10 bytes, 1 only bigger ones.  Everything but chars is word-aligned.
   Each nested scope starts again where its parent ended, so sibling scopes share stack
   space.  Sets FRAME_LOCALS_SIZE to the deepest point (rounded to a word) and returns it */
u16 ASSIGN_LOCAL_OFFSETS(u16 node, u16 amount, u16 mode)
{
    u16 needed;
    for (u16 cursor = 2; cursor < VARIABLE_TABLE_END; cursor += VAR_RECSIZE) {
        if (VAR_W(cursor, VAR_SCOPE_BLOCK) != node || VAR_B(cursor, VAR_SYMBOL_KIND) != 5 ||
            VAR_W(cursor, VAR_USE_COUNT) == 0 || (VAR_B(cursor, VAR_FLAGS) & 2))
            continue;
        if (VAR_B(cursor, VAR_TYPE_KIND) == 0x11) {
            u16 type = (u16)CALL_FAR(TYPE_HOOK, A16(VAR_W(cursor, VAR_SYMBOL)));
            VAR_W(cursor, VAR_TYPE) = type;
        }
        if (VAR_W(cursor, VAR_TYPE) && VAR_B(cursor, VAR_TYPE_KIND) > 0x10)
            needed = size_of_type(VAR_W(cursor, VAR_TYPE));
        else
            needed = (u16)(i16)KIND_SIZE_TABLE_AT(VAR_B(cursor, VAR_TYPE_KIND) * 4);
        if (needed > 10) {
            if (mode == 0)
                continue;
        } else if (mode != 0)
            continue;
        VAR_W(cursor, VAR_FRAME_OFFSET) = amount - needed;
        if (VAR_B(cursor, VAR_TYPE_KIND) > 2)
            VAR_W(cursor, VAR_FRAME_OFFSET) &= ~1;
        if (VAR_W(cursor, VAR_SYMBOL))
            CALL_FAR(SET_SYMBOL_OFFSET_HOOK, A16(VAR_W(cursor, VAR_SYMBOL)), A16(VAR_W(cursor, VAR_FRAME_OFFSET)));
        amount = VAR_W(cursor, VAR_FRAME_OFFSET);
    }
    u16 maximum = (u16)-amount;
    for (u16 child = CNODE_W(node, CNODE_SCOPE_CHILD); child; child = CNODE_W(child, CNODE_SCOPE_SIBLING)) {
        needed = ASSIGN_LOCAL_OFFSETS(child, amount, mode);
        if (needed > maximum)
            maximum = needed;
    }
    FRAME_LOCALS_SIZE = (maximum + 1) & 0xFFFE;
    return maximum;
}


/* Stage 10c part 8 (see the header). */

#define OPTION_MEMORY_MODEL B(OPTION_MEMORY_MODEL_P)
#define OPTION_SOURCE_DEBUG SB(OPTION_SOURCE_DEBUG_P)
#define COMPILER_MODE SB(COMPILER_MODE_P)
#define OPTION_TARGET_CPU SB(OPTION_TARGET_CPU_P)
#define OPTION_OPTIMIZE_SPEED SB(OPTION_OPTIMIZE_SPEED_P)
#define OPTION_OVERLAY_CODE SB(OPTION_OVERLAY_CODE_P)
#define FLAGS CODEGEN_FUNCTION_FLAGS

/* 1.01's CODEGEN.H and SYMKIND.H names */
#define CC_PASCAL 2
#define CC_REGISTER 3
#define CC_INTERRUPT 4
#define FF_FAR 1
#define FF_LOADS_DS 2
#define FF_SAVES_REGS 0x10
#define FF_NEAR 0x40
#define FF_FRAME_MADE 0x100
#define MM_HUGE 5
#define SC_PARAM 6

#define PUSH(r) EMIT_INSN_REG(OPC_PUSH_W, (r))
#define POP(r) EMIT_INSN_REG(OPC_POP, (r))

static void load_dgroup(u8 reg) { CALL_FAR(EMIT_LOAD_DGROUP_HOOK, A16(reg)); }
static u8 return_kind(void) { return (u8)CALL_FAR(GET_TYPE_KIND_HOOK, A16(CODEGEN_RETURN_TYPE)); }

/* the overlay frame marker: INC BP at entry and DEC BP at exit for near functions marked
   FF_NEAR under overlay mode 1, far ones under mode 2 */
static int overlay_marker(void)
{
    return (OPTION_OVERLAY_CODE == 1 && (FLAGS & FF_NEAR)) || (OPTION_OVERLAY_CODE == 2 && (FLAGS & FF_FAR));
}

/* the current function's entry code: the start line, the function's label, the outer
   scope's debug hook, then the prologue for its kind.  Ordinary functions: ENTER on a 186
   or better when optimising for size without overlays, else [INC BP for overlays,] PUSH BP,
   MOV BP,SP, SUB SP,locals; then PUSH SI/DI if used, and PUSH DS with a DGROUP load into
   DS for the huge model or flag 2.  Afterwards the 8087 slots, the parameter offsets, the
   locals debug hook when writing assembler with debug information, the loads of register
   parameters, and FRAME_SYMBOL_MARK_HOOK when a frame was made */
void EMIT_PROLOGUE(void)
{
    CALL_FAR(LINE_NUMBER_HOOK, A16(FUNCTION_SOURCE_FILE), A16(FUNCTION_START_LINE));
    FRAME_PUSHED_REG_BYTES = 0;
    CALL_FAR(DEFINE_SYMBOL_HERE_HOOK, A16(CODEGEN_FUNCTION_SYMBOL));
    if (FUNCTION_OUTER_SCOPE_BLOCK && OPTION_SOURCE_DEBUG)
        CALL_FAR0(SCOPE_ENTER_DEBUG_HOOK);
    FRAME_HEADER_SIZE = 0;
    CODEGEN_USED_REG_MASK |= FUNCTION_CLAIMED_REG_MASK;
    if (CODEGEN_CALL_CONV == CC_INTERRUPT) {
        FLAGS |= FF_FAR;
        FRAME_HEADER_SIZE = 18;
        CODEGEN_USED_REG_MASK |= 0x300;
        PUSH(REG_AX); PUSH(4); PUSH(6); PUSH(2); PUSH(12); PUSH(REG_DS); PUSH(8); PUSH(9); PUSH(REG_BP);
        load_dgroup(REG_BP);
        EMIT_INSN_REG_REG(OPC_MOV_W, REG_DS, REG_BP);
        if (FRAME_LOCALS_SIZE || CODEGEN_PARAMS_SIZE || STACK_BALANCE_NEEDED || OPTION_STANDARD_FRAME)
            EMIT_INSN_REG_REG(OPC_MOV_W, REG_BP, REG_SP);
        EMIT_FRAME_ALLOCATE();
        FLAGS |= FF_FRAME_MADE;
    } else if (FLAGS & FF_SAVES_REGS) {
        FRAME_HEADER_SIZE = (FLAGS & FF_FAR) ? 20 : 18;
        CODEGEN_USED_REG_MASK |= 0x300;
        PUSH(REG_AX); PUSH(6); PUSH(2); PUSH(4); PUSH(REG_SP); PUSH(REG_BP); PUSH(8); PUSH(9); PUSH(REG_DS); PUSH(12);
        if (FLAGS & FF_LOADS_DS) {
            load_dgroup(REG_BP);
            EMIT_INSN_REG_REG(OPC_MOV_W, REG_DS, REG_BP);
        }
        EMIT_INSN_REG_REG(OPC_MOV_W, REG_BP, REG_SP);
        EMIT_FRAME_ALLOCATE();
        FLAGS |= FF_FRAME_MADE;
    } else {
        if (FRAME_LOCALS_SIZE || CODEGEN_PARAMS_SIZE || (ASM_OUTPUT_FLAGS & 4) || STACK_BALANCE_NEEDED ||
            (OPTION_OVERLAY_CODE && (FLAGS & FF_FAR)) || OPTION_STANDARD_FRAME) {
            FRAME_HEADER_SIZE = 2;
            if (OPTION_TARGET_CPU && !OPTION_OPTIMIZE_SPEED && !OPTION_OVERLAY_CODE && FRAME_LOCALS_SIZE > 0)
                EMIT_INSN_REG_IMM(OPC_ENTER, 14, FRAME_LOCALS_SIZE);
            else {
                if (overlay_marker())
                    EMIT_INSN_REG(OPC_INC_W, REG_BP);
                PUSH(REG_BP);
                EMIT_INSN_REG_REG(OPC_MOV_W, REG_BP, REG_SP);
                EMIT_FRAME_ALLOCATE();
            }
            FLAGS |= FF_FRAME_MADE;
        } else
            FLAGS &= ~FF_FRAME_MADE;
        if (CODEGEN_USED_REG_MASK & 0x100) {
            PUSH(8);
            FRAME_PUSHED_REG_BYTES += 2;
        }
        if (CODEGEN_USED_REG_MASK & 0x200) {
            PUSH(9);
            FRAME_PUSHED_REG_BYTES += 2;
        }
        if (OPTION_MEMORY_MODEL == MM_HUGE || (FLAGS & FF_LOADS_DS)) {
            PUSH(REG_DS);
            FRAME_PUSHED_REG_BYTES += 2;
            if (FLAGS & 0x20) {
                PUSH(REG_AX);
                load_dgroup(REG_AX);
                EMIT_INSN_REG_REG(OPC_MOV_W, REG_DS, REG_AX);
                POP(REG_AX);
            } else {
                load_dgroup(REG_AX);
                EMIT_INSN_REG_REG(OPC_MOV_W, REG_DS, REG_AX);
            }
        }
    }
    EMIT_SAVED_REG_PUSHES();
    if (FUNCTION_OUTER_SCOPE_BLOCK) {
        ASSIGN_PARAM_OFFSETS();
        if (OPTION_SOURCE_DEBUG && COMPILER_MODE)
            CALL_FAR0(EMIT_LOCALS_DEBUG_HOOK);
        EMIT_REGISTER_PARAM_MOVES();
    }
    if (FLAGS & FF_FRAME_MADE)
        CALL_FAR(FRAME_SYMBOL_MARK_HOOK, A16(CODEGEN_FUNCTION_SYMBOL));
}

/* SUB SP,locals when there are locals (1.01: a function of its own) */
void EMIT_FRAME_ALLOCATE(void)
{
    if (FRAME_LOCALS_SIZE)
        EMIT_INSN_REG_IMM(OPC_SUB_W, REG_SP, FRAME_LOCALS_SIZE);
}

/* removes the BP frame: LEAVE on a 186 or better, else MOV SP,BP and POP BP when there are
   locals; only POP BP when there was a frame without locals.  1.01: when there was a frame,
   the overlay INC BP is undone here (DEC BP) */
void EMIT_FRAME_TEARDOWN(void)
{
    if (FRAME_LOCALS_SIZE) {
        if (OPTION_TARGET_CPU)
            EMIT_INSN_NO_OPERANDS(OPC_LEAVE);
        else {
            EMIT_INSN_REG_REG(OPC_MOV_W, REG_SP, REG_BP);
            POP(REG_BP);
        }
    } else if (FLAGS & FF_FRAME_MADE)
        POP(REG_BP);
    else
        return;
    if (overlay_marker())
        EMIT_INSN_REG(OPC_DEC_W, REG_BP);
}

/* RETF or RET, with the parameter size for the pascal and register conventions */
static void emit_return(u16 op)
{
    if ((CODEGEN_CALL_CONV == CC_PASCAL || CODEGEN_CALL_CONV == CC_REGISTER) && CODEGEN_PARAMS_SIZE)
        EMIT_INSN_REG_IMM(op, 14, CODEGEN_PARAMS_SIZE);
    else
        EMIT_INSN_NO_OPERANDS(op);
}

/* the current function's exit code; file and line are the closing source position.
   Interrupt functions pop all registers and IRET.  Save-all functions store the return value
   (AX, and DX for 3- or 4-byte structs, bigger far ones, longs and far pointers; nothing for
   floats) into the saved register slots and pop everything (BX twice: the first pop only
   discards the saved SP).  Ordinary ones pop DS, DI, SI, drop the 8087 slots, tear the frame
   down and return.  Ends the outer scope's debug records and calls EPILOGUE_DONE_HOOK */
void EMIT_EPILOGUE(u16 file, u16 line)
{
    CALL_FAR(LINE_NUMBER_HOOK, A16(file), A16(line));
    if (CODEGEN_CALL_CONV == CC_INTERRUPT) {
        EMIT_SAVED_REG_POPS(EXPR_FLAGS_AT(return_kind()) & KF_FLOATING);
        EMIT_FRAME_TEARDOWN();
        POP(9); POP(8); POP(REG_DS); POP(12); POP(2); POP(6); POP(4); POP(REG_AX);
        EMIT_INSN_NO_OPERANDS(OPC_IRET);
    } else if (FLAGS & FF_SAVES_REGS) {
        u16 store = 1;
        switch (return_kind()) {
        case TK_STRUCT:
        case TK_UNION: {
            u16 size = (u16)CALL_FAR(SIZE_OF_TYPE_CHECKED_HOOK, A16(CODEGEN_RETURN_TYPE));
            if (size <= 4) {
                if (size > 2)
                    store |= 4;
            } else if (FLAGS & FF_FAR)
                store |= 4;
            break;
        }
        case TK_LONG: case TK_ULONG: case TK_FAR_PTR: case TK_HUGE_PTR:
            store |= 4;
            break;
        case TK_FLOAT: case TK_DOUBLE: case TK_LDOUBLE:
            store = 0;
            break;
        }
        if (store) {
            EMIT_INSN_STACK_REG(OPC_MOV_W, FRAME_HEADER_SIZE, REG_AX);
            if (store & 4)
                EMIT_INSN_STACK_REG(OPC_MOV_W, (u16)(FRAME_HEADER_SIZE - 4), 2);
        }
        if (FRAME_LOCALS_SIZE)
            EMIT_INSN_REG_REG(OPC_MOV_W, REG_SP, REG_BP);
        POP(12); POP(REG_DS); POP(9); POP(8); POP(REG_BP); POP(4); POP(4); POP(2); POP(6); POP(REG_AX);
        emit_return((FLAGS & FF_FAR) ? OPC_RETF : OPC_RET);
    } else {
        if (OPTION_MEMORY_MODEL == MM_HUGE || (FLAGS & FF_LOADS_DS))
            POP(REG_DS);
        if (CODEGEN_USED_REG_MASK & 0x200)
            POP(9);
        if (CODEGEN_USED_REG_MASK & 0x100)
            POP(8);
        EMIT_SAVED_REG_POPS(EXPR_FLAGS_AT(return_kind()) & KF_FLOATING);
        EMIT_FRAME_TEARDOWN();
        emit_return((FLAGS & FF_FAR) ? OPC_RETF : OPC_RET);
    }
    if (FUNCTION_OUTER_SCOPE_BLOCK && OPTION_SOURCE_DEBUG) {
        CALL_FAR(SCOPE_EXIT_DEBUG_HOOK, A16(OUTER_SCOPE_EXIT_VALUE));
        CALL_FAR(SCOPE_EXIT_DEBUG_HOOK, A16(0xFFFE));
    }
    CALL_FAR0(EPILOGUE_DONE_HOOK);
}

/* the size of parameter item, rounded to a word: a float parameter of a function without
   prototype arrives as a double.  1.01: every other one by its own type */
static u16 param_size(u16 item)
{
    if (VAR_B(item, VAR_TYPE_KIND) == TK_FLOAT && CODEGEN_PARAM_LIST == 0)
        return 8;
    u16 size = size_of_type(VAR_W(item, VAR_TYPE));
    if (size & 1)
        ++size;
    return size;
}

/* CODEGEN_PARAMS_SIZE = the total size of the parameters */
void COMPUTE_PARAMS_SIZE(void)
{
    u16 total = 0;
    for (u16 item = 2; item < VARIABLE_TABLE_END; item += VAR_RECSIZE) {
        if (VAR_B(item, VAR_SYMBOL_KIND) != SC_PARAM)
            continue;
        if (VAR_B(item, VAR_TYPE_KIND) == TK_FLOAT && CODEGEN_PARAM_LIST == 0)
            total += 8;
        else {
            total += size_of_type(VAR_W(item, VAR_TYPE));
            if (total & 1)
                total++;
        }
    }
    CODEGEN_PARAMS_SIZE = total;
}

/* each parameter's BP-relative offset: from PARAM_FRAME_BASE (0 for interrupt functions,
   else the return address size plus FRAME_HEADER_SIZE) going up in declaration order, or
   for the pascal convention starting at the far end and going down */
void ASSIGN_PARAM_OFFSETS(void)
{
    u16 base;
    if (CODEGEN_CALL_CONV == CC_INTERRUPT)
        base = 0;
    else
        base = (u16)(((FLAGS & FF_FAR) ? 4 : 2) + FRAME_HEADER_SIZE);
    PARAM_FRAME_BASE = base;
    u16 position = CODEGEN_CALL_CONV == CC_PASCAL ? CODEGEN_PARAMS_SIZE : 0;
    for (u16 item = 2; item < VARIABLE_TABLE_END; item += VAR_RECSIZE) {
        if (VAR_B(item, VAR_SYMBOL_KIND) != SC_PARAM)
            continue;
        u16 size = param_size(item);
        if (CODEGEN_CALL_CONV == CC_PASCAL)
            position -= size;
        VAR_W(item, VAR_FRAME_OFFSET) = position + base;
        if (VAR_W(item, VAR_SYMBOL))
            CALL_FAR(SET_SYMBOL_OFFSET_HOOK, A16(VAR_W(item, VAR_SYMBOL)), A16(VAR_W(item, VAR_FRAME_OFFSET)));
        if (CODEGEN_CALL_CONV != CC_PASCAL)
            position += size;
    }
}

/* a leaf op of kind for the variable of entry item, with no register */
static u16 leaf(u8 kind, u16 item)
{
    u16 op = NEW_VARIABLE_NODE(kind, VAR_W(item, VAR_SYMBOL), 0, 0);
    COP_B(op << 2, COP_REGISTER) = REG_NONE;
    return op;
}

/* at function entry: an unprototyped float parameter, passed as a double, is narrowed in
   place (FLD qword, FSTP dword, FWAIT); then every parameter given a register is loaded into
   it from its frame slot (MOV word or byte, or FLD and FSTP to an 8087 register for
   floating ones).  VARF_IN_REGISTER is cleared meanwhile so the operand is the memory slot,
   and set again afterwards */
void EMIT_REGISTER_PARAM_MOVES(void)
{
    for (u16 item = 2; item < VARIABLE_TABLE_END; item += VAR_RECSIZE) {
        if (VAR_B(item, VAR_SYMBOL_KIND) != SC_PARAM || (VAR_B(item, VAR_FLAGS) & VARF_IN_REGISTER) ||
            VAR_B(item, VAR_TYPE_KIND) != TK_FLOAT || CODEGEN_PARAM_LIST != 0)
            continue;
        u16 first = leaf(OPC_VAR_DBL, item);
        u16 second = leaf(OPC_VAR_FLT, item);
        EMIT_INSN_NODE(OPC_FLD_DBL, first);
        EMIT_INSN_NODE(OPC_FSTP_FLT, second);
        EMIT_INSN_NO_OPERANDS(OPC_FWAIT);
    }
    for (u16 item = 2; item < VARIABLE_TABLE_END; item += VAR_RECSIZE) {
        if (VAR_B(item, VAR_SYMBOL_KIND) != SC_PARAM || (VAR_B(item, VAR_FLAGS) & VARF_IN_REGISTER) == 0)
            continue;
        u8 selected = VAR_B(item, VAR_REGISTER);
        VAR_B(item, VAR_FLAGS) &= ~VARF_IN_REGISTER;
        if (EXPR_FLAGS_AT(VAR_B(item, VAR_TYPE_KIND)) & KF_FLOATING) {
            EMIT_INSN_LOCAL((u16)(VAR_B(item, VAR_TYPE_KIND) + 0x5C), item);
            EMIT_INSN_REG(OPC_FSTP_FLT, (u8)(selected + 0xF1));
        } else if (VAR_B(item, VAR_TYPE_KIND) > TK_UCHAR)
            EMIT_INSN_REG_NODE(OPC_MOV_W, selected, leaf(OPC_VAR_W, item));
        else
            EMIT_INSN_REG_NODE(OPC_MOV_B, selected, leaf(OPC_VAR_B, item));
        VAR_B(item, VAR_FLAGS) |= VARF_IN_REGISTER;
    }
}
