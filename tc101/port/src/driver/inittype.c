/* inittype.c: from tc101/tcc/src/driver/INITTYPE.C (overlay ovr062): the per-compile start of
   the parser.  INIT_PARSER is called once per source file from the external-declaration parser
   before the first token is read.  It copies option bytes into parser flags, then: - C9BANKS /
   INITTYPE create the parser's pools (symbols, storage records, types, tag bodies, list cells,
   members, formals, labels; in C++ also the temporaries, destructor and base-class pools) and
   the global scope.  Many pools get a dummy record 0 allocated at once, so that offset 0 can
   mean "none".  - C9TYPES builds the basic types: C9_TYPE_GRID[v][c][kind] holds every scalar
   kind 1..12 in four variants (v=0 volatile, c=0 const; [1][1] is the plain type, which
   BCC_TYPE_PTR points at).  Then the common derived types (char *, void *, default function
   types), the hidden return-value parameter, the start-up helpers _setargv/_setenvp, and for
   C++ the operator new/delete and vector helpers and two built-in classes: the virtual-table
   entry and the pointer-to-member layout.  - C9TOKENS declares the pseudo-register variables
   _AX, _DX ... (from PSEUDO_REGISTER_TABLE) and C9INTRINSICS the intrinsic functions such as
   __abs__ and __emit__ (from INTRINSIC_TABLE).  CPP_MODE is the C++ mode flag (OPTION_FLAGS
   bit 0); NOT_ANSI_FLAG is set when the language mode is not ANSI, and enables the
   pseudo-registers.  A pool descriptor is segment, spare (growth step), used and limit.

   Carried from bc20/port/src/driver/inittype.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): C9PARAMETER (the source the same); the file's other functions are not
   translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

/* a formal-parameter record of type type in front of the list next */
u16 C9PARAMETER(u16 next, u16 type)
{
    u16 result = ALLOC_FORMAL_RECORD();
    FORMAL_W(result, FORMAL_NEXT) = next;
    FORMAL_W(result, FORMAL_TYPE) = type;
    return result;
}
