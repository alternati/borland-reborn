/* regvars.c: from tc101/tcc/src/codegen/REGVARS.C (overlay ovr153): the code generator's
   variable table and the choice of register variables.  The variable table
   (VARIABLE_TABLE_SEG, 29-byte entries from offset 2 up to VARIABLE_TABLE_END) has one entry
   per variable a function's code ops name: FIND_OR_ADD_VARIABLE creates it the first time a
   front-end symbol is used (the symbol remembers its entry through the GET/SET_SYMBOL_VARIABLE
   hooks) or makes an unnamed temporary; RELEASE_VARIABLE_TABLE forgets all entries after the
   function.  VAR_FLAGS: 1 (flag 10h at creation), 2 lives in a register, 4 must stay in
   memory, 8 declared register, 20h assigned, 40h read, 80h (flag 2 at creation, volatile).
   ASSIGN_REGISTER_VARIABLES repeatedly picks the variable with the best score among those of
   the scope tree and gives it a register, until no candidate is left.  Scope entry blocks
   record the registers taken: CNODE_SCOPE_OWN_REGS for the scope's own variables,
   CNODE_SCOPE_REG_MASK for registers used in it or in nested scopes.

   Carried from bc20/port/src/codegen/regvars.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): LOWEST_SET_BIT_INDEX (the source the same); MARK_BLOCK_TREE_REGISTERS
   (1.01's source naming fields and constants that 2.0's wrote as offsets and numbers); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"

/* the number of the lowest set bit of value (which must not be 0), the first register in a
   register mask */
i16 LOWEST_SET_BIT_INDEX(u16 value)
{
    i8 index = 0;
    for (u16 bit = 1; (bit & value) == 0; bit <<= 1)
        index++;
    return index;
}

/* ORs register mask flags into the register mask and own-register mask of scope node, its
   siblings and all their nested scopes */
void MARK_BLOCK_TREE_REGISTERS(u16 node, u16 flags)
{
    while (node) {
        CNODE_W(node, CNODE_SCOPE_REG_MASK) |= flags;
        CNODE_W(node, CNODE_SCOPE_OWN_REGS) |= flags;
        MARK_BLOCK_TREE_REGISTERS(CNODE_W(node, CNODE_SCOPE_CHILD), flags);
        node = CNODE_W(node, CNODE_SCOPE_SIBLING);
    }
}
