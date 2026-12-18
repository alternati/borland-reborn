/* regmovop.c: from tc101/tcc/src/codegen/REGMOVOP.C (overlay ovr159).

   Carried from bc20/port/src/codegen/emitsmall.c; the file's other functions are not translated
   yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   REG_MOVE_OPCODE (the same but for names and constants).

   1.01: OPC_MOV_W 9Bh and OPC_MOV_B 9Ah (2.0: 9Ch, 9Bh), read from 20-byte descriptor
   entries' size byte at 8. */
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
#include "variadic.h"

/* REGMOVOP.C: the register-to-register move instruction for code op kind: 9Bh (MOV byte)
   when the op's operand size is 1, otherwise 9Ch (MOV word) */
i16 REG_MOVE_OPCODE(i16 kind)
{
    /* 1.01: 20-byte entries, bytes8[0] at 8 (2.0: 19, 7); OPC_MOV_W 9Bh, OPC_MOV_B 9Ah (2.0: 9Ch, 9Bh) */
    return B(fp_add(OPCODE_DESCRIPTOR_TABLE_P, kind * OPINFO_RECSIZE + OPINFO_SIZE)) != 1 ? 0x9B : 0x9A;
}
