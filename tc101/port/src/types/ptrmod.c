/* ptrmod.c: from tc101/tcc/src/types/PTRMOD.C (overlay ovr131): PTR_TYPE_FOR_MODIFIER, the C
   pointer type to node for a pointer modifier: 0 none (the model's default), 1..6 a near
   pointer with that segment mode (MOD_ES, MOD_CS, MOD_SS, MOD_DS and two more), 7 _seg, 8
   near (mode by the target kind), 9 far, 10 huge.  qualifier is the pointer's const and
   volatile bits; value goes through to NEW_POINTER_TYPE.  Other modifier values leave the
   kind unset in the original; the port uses 0 (no caller passes one).

   Stage 10c part 4 carries it from bc20/port/src/types/ptrmod.c, TCC.EXE's code being close
   to BCC.EXE's (carry.tsv: similar): the same but for names (TYPE_C_KIND for TYPE_KIND; 1.01
   keeps the function flags in DX instead of a local). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "protos.h"

#define MODEL_FAR_CODE B(MODEL_FAR_CODE_P)

u16 PTR_TYPE_FOR_MODIFIER(u16 node, i8 qualifier, u16 value, i8 second)
{
    u16 kind = 0;
    i16 mode = 0;
    switch (second) {
    case 1: case 2: case 3: case 4: case 5: case 6:
        mode = second;
        kind = TK_NEAR_PTR;
        break;
    case 9: kind = TK_FAR_PTR; break;
    case 7: kind = TK_SEG_PTR; break;
    case 10: kind = TK_HUGE_PTR; break;
    case 8:
        mode = TYPE_SC(node, TYPE_C_KIND) == TK_FUNCTION ? 2 : 4;   /* PTM_CS, PTM_DS */
        kind = TK_NEAR_PTR;
        break;
    case 0:
        if (TYPE_SC(node, TYPE_C_KIND) == TK_FUNCTION) {
            if (MODEL_FAR_CODE || (TYPE_SC(node, TYPE_C_FUNC_FLAGS) & 1))   /* FF_FAR */
                kind = TK_FAR_PTR;
            else {
                mode = 2;
                kind = TK_NEAR_PTR;
            }
        } else if (MODEL_FAR_DATA)
            kind = TK_FAR_PTR;
        else {
            mode = 4;
            kind = TK_NEAR_PTR;
        }
        break;
    }
    return NEW_POINTER_TYPE(node, (u8)kind, qualifier, value, mode);
}
