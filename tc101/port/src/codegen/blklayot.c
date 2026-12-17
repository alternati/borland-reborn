/* blklayot.c: from tc101/tcc/src/codegen/BLKLAYOT.C (overlay ovr150): the last stage of a
   function's code: collecting the emitted bytes into code fragments, shortening jumps, and
   writing object bytes or assembler text.  While the body is emitted, the output layer appends
   the instruction bytes (or, with COMPILER_MODE, the assembler text, through PUT_CODE_CHAR) to
   the current fragment.  A fragment (CODE_FRAGMENT_POOL_SEG, 18h bytes, FRAG_*) is a run of
   bytes that ends with at most one jump; every label (DEFINE_LABEL) and every jump (ADD_JUMP)
   ends one, so jumps can change size without moving anything inside a fragment.  Fixups inside
   a fragment are 6-byte records allocated right after it (ADD_FIXUP).  Mark fragments
   (FRAG_FIXUP_COUNT FFFFh) only record a position for the output layer.  Jumps start in their
   long form (a near JMP is 3 bytes; a conditional jump is 5: the inverted short jump over a
   near JMP), except those that only have a short form or are fixed short.
   SHRINK_JUMPS_AND_EMIT then turns every jump whose target is in reach into a 2-byte short
   jump, repeating while that makes more of them fit, adds the final offsets to the line-number
   records and writes the function.  Jump kinds in a fragment: the block jump kind plus bit
   100h short (100h alone: no jump), and 118h, a data word holding a label's offset (for jump
   tables).  Text records of inline assembler and line marks start with FFh, 1, four letters
   'a' to 'p' giving a 16-bit line number in hex digits, and a '0'/'1' flag.

   Carried from bc20/port/src/codegen/blklayot.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): DEFINE_LABEL_ENTRY (the source the same); the file's other functions
   are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"

/* an entry point for DEFINE_LABEL */
void DEFINE_LABEL_ENTRY(u16 value)
{
    DEFINE_LABEL(value);
}
