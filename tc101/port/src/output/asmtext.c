/* asmtext.c: from tc101/tcc/src/output/ASMTEXT.C (overlay ovr176): the core of TCC's
   assembly-text output, used when COMPILER_MODE is set (-S, or -B where TASM assembles the
   result).  The back end calls everything through a table of output hooks: for assembly output
   CREATE_ASM_OUTPUT copies ASM_TEXT_DEFAULT_HOOKS (96 bytes of far function pointers) over the
   live table that starts at EMIT_DEPENDENCY_HOOK.  So most functions here have an object-file
   twin with the same job.  What is written, in file order: - CREATE_ASM_OUTPUT: creates
   <name>.asm, writes .286/.287 or .286p for the CPU and float options and the header (a dummy
   ?debug macro for assemblers other than TASM, then ?debug S "file"); EMIT_DEPENDENCY_RECORD
   adds a ?debug C E9 line (file time and name) per source file unless auto-dependencies are
   off.  - EMIT_ASM_HEADER (on first output): group directives, "assume cs:..,ds:..", and the
   d@/d@w and b@/b@w base labels of the data and BSS segments.  - per instruction:
   EMIT_ASM_INSTRUCTION writes one line from the opcode number and the two operands
   FIRST_ASM_OPERAND / SECOND_ASM_OPERAND, and adds the instruction's length (INSTRUCTION_SIZE)
   to the segment size, since the assembly path must know offsets without assembling.  -
   EMIT_ASM_TRAILER (end): the string-literal block "s@ label byte" with every literal byte as
   db lines (printable runs quoted, up to 61 characters), extrn DGROUP@ and __turboFloat when
   needed, then "end".  Segment and group names are passed to PUT_FAR_STRING as string-pool
   offsets with the address of the string-pool segment word.  Opcode numbers index
   OPCODE_DESCRIPTOR_TABLE (19-byte entries: mnemonic, length class, flags; flag 2 marks x87
   instructions).

   Carried from bc20/port/src/output/asmtext.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): ADD_JUMP_ASM, DEFINE_LABEL_ASM (the source the same); the file's other
   functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

/* assembly-output hook entries that just pass on to the common code */
void DEFINE_LABEL_ASM(u16 value)
{
    DEFINE_LABEL(value);
}

void ADD_JUMP_ASM(u16 kind, u16 node, u16 flag)
{
    ADD_JUMP(kind, node, flag);
}
