/* cdeclr.c: from tc101/tcc/src/parser/CDECLR.C (overlay ovr131): declarators in the C front
   end (COMPILE_C_SOURCE).  A declarator is parsed in two steps.  PARSE_DECLARATOR_TREE reads
   it into a small tree of DCLR nodes in DECLARATOR_NODE_POOL_SEG (kind 0 the name, 0Dh
   pointer, 11h array, 12h function), the outermost operator at the root, with the modifiers
   found next to each part (near, far, huge, _cs ... _seg, cdecl, pascal, interrupt, _loadds,
   _saveregs, _export, read by BCC_STMT_BEGIN).  BCC_STMT_BIND_TYPE then walks the tree from
   the root, applying each operator to the base type ("int *a[3]": array of 3, of pointer, to
   int), and frees the nodes.  The entry points differ in the name rule: BCC_STMT_DECL_NEW
   needs a name (level 1), PARSE_PARAM_DECLARATOR allows none (level 0),
   PARSE_ABSTRACT_DECLARATOR forbids one (level -1: type names).  The declared name is left in
   DECLARATOR_NAME with its line and file.

   The modifier triple (struct Flags: three signed bytes, calling convention, distance, mask)
   is passed by value as two words, its high word (third and a pad byte) first, as a pascal
   call pushes it (README, structure arguments); BCC_STMT_BEGIN returns it through a buffer
   whose address the caller passes, in the scratch area.  PARSE_DECLARATOR_TREE's "out of
   memory" stack check is STACK_CHECK (native/stack.c).

   Carried from bc20/port/src/parser/cdeclr.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_STMT_DECL_NEW, PARSE_ABSTRACT_DECLARATOR, PARSE_PARAM_DECLARATOR
   (the source the same); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"

/* a declarator that must have a name; its DCLR tree, 0 after an error.  input permits an
   old-style identifier list "f(a, b)".  The name and its position go to C_DECLARATOR_NAME
   and C_DECL_SOURCE_* */
u16 BCC_STMT_DECL_NEW(u16 input)
{
    u16 result = PARSE_DECLARATOR_TREE(input, 1);
    if (!result)
        return 0;
    C_DECLARATOR_NAME = DECLARATOR_NAME;
    C_DECL_SOURCE_LINE = DECLARATOR_NAME_LINE;
    C_DECL_SOURCE_FILE = DECLARATOR_NAME_FILE;
    return result;
}

/* a parameter's declarator (name optional, left in PARAM_NAME) */
u16 PARSE_PARAM_DECLARATOR(void)
{
    u16 result = PARSE_DECLARATOR_TREE(0, 0);
    if (result == 0)
        return 0;
    PARAM_NAME = DECLARATOR_NAME;
    return result;
}

/* an abstract declarator (no name), for type names */
u16 PARSE_ABSTRACT_DECLARATOR(void)
{
    return PARSE_DECLARATOR_TREE(0, -1);
}
