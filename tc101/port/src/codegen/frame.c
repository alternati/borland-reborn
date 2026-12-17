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
   are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"

/* empties the variable table and clears STACK_BALANCE_NEEDED */
void CLEAR_VARIABLE_TABLE(void)
{
    VARIABLE_TABLE_FREE_LIST = 0;
    VARIABLE_TABLE_END = 2;
    STACK_BALANCE_NEEDED = 0;
}
