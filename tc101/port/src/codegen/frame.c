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

   1.01: a variable entry is VAR_RECSIZE, 1Eh (2.0: 1Dh). */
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
