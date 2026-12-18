/* emithist.c: from tc101/tcc/src/codegen/EMITHIST.C (overlay ovr159).

   Carried from bc20/port/src/codegen/emithist.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EMIT_REGISTER_HISTORY (the same but for names and constants).

   1.01: code ops one lower (OPC_POP 7Eh, OPC_PUSH_W 93h, OPC_XCHG 99h, OPC_MOV_B 9Ah,
   OPC_MOV_W 9Bh); a history entry is RHIST_RECSIZE, 0Ah (2.0: 9). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "fields.h"
#include "msg.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"
#include "calls.h"
#include "variadic.h"

#define SWAP_OPCODE_FLAG B(SWAP_OPCODE_FLAG_P)

/* emits every history entry at REGISTER_HISTORY_CURSOR tagged with op number index,
   advancing the cursor past them.  Action 5 (reload) also sets SWAP_OPCODE_FLAG from the
   entry's register byte, which makes the emitter use the operand-swapped form of the next
   instruction */
void EMIT_REGISTER_HISTORY(u16 index)
{
    while (REGISTER_HISTORY_CURSOR < HISTORY_END_OFFSET && RHIST_W(REGISTER_HISTORY_CURSOR, RHIST_INSN_INDEX) == index) {
        u16 entry = REGISTER_HISTORY_CURSOR;
        u16 node = RHIST_W(entry, RHIST_VALUE_OP) * 4;
        u8 saved = RHIST_B(entry, RHIST_REGISTER);
        switch (RHIST_B(entry, RHIST_ACTION)) {
        case 6:                                 /* exchange with the partner op */
            EMIT_INSN_REG_REG(0x99 /* 1.01: OPC_XCHG (2.0: 9Ah) */, (i8)saved, (i8)COP_B(node, COP_REGISTER));
            COP_B(RHIST_W(REGISTER_HISTORY_CURSOR, RHIST_PARTNER) << 2, COP_REGISTER) = COP_B(node, COP_REGISTER);
            COP_B(node, COP_REGISTER) = saved;
            break;
        case 1:                                 /* push */
            EMIT_INSN_REG(0x93 /* 1.01: OPC_PUSH_W (2.0: 94h) */, COP_B(node, COP_REGISTER));
            break;
        case 2:                                 /* pop into saved */
            COP_B(node, COP_REGISTER) = saved;
            EMIT_INSN_REG(0x7E /* 1.01: OPC_POP (2.0: 7Fh) */, saved);
            break;
        case 3:                                 /* move into saved */
            EMIT_INSN_REG_REG((RHIST_B(REGISTER_HISTORY_CURSOR, RHIST_IS_WORD) & 1) ? 0x9B /* 1.01: OPC_MOV_W (2.0: 9Ch) */ : 0x9A /* 1.01: OPC_MOV_B (2.0: 9Bh) */, (i8)saved, (i8)COP_B(node, COP_REGISTER));
            COP_B(node, COP_REGISTER) = saved;
            break;
        case 4:                                 /* spill an 8087 value to its temporary */
            EMIT_INSN_LOCAL(0x6C, RHIST_W(REGISTER_HISTORY_CURSOR, RHIST_PARTNER));
            break;
        case 5:                                 /* reload it */
            EMIT_INSN_LOCAL(0x67, RHIST_W(REGISTER_HISTORY_CURSOR, RHIST_PARTNER));
            SWAP_OPCODE_FLAG = saved;
            break;
        }
        REGISTER_HISTORY_CURSOR += RHIST_RECSIZE;
    }
}
