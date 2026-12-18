/* switch.c: from tc101/tcc/src/codegen/SWITCH.C (overlay ovr149): switch statements.  The
   parser leaves one switch block (kind 4) per switch; LOWER_SWITCH replaces it by ordinary
   blocks (a compare tree, jump tables or a table scan).  The tables themselves are emitted
   after the function from table records: flow blocks reused as records (kind 1 value table,
   kind 2 jump table) linked through CNODE_NEXT on SWITCH_TABLE_LIST.

   Carried from bc20/port/src/codegen/switch.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): EMIT_SWITCH_TABLES, LINK_NODE (1.01's source naming fields and
   constants that 2.0's wrote as offsets and numbers); the file's other functions are not
   translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"

/* pushes table record node on SWITCH_TABLE_LIST */
void LINK_NODE(u16 node)
{
    CNODE_W(node, CNODE_NEXT) = SWITCH_TABLE_LIST;
    SWITCH_TABLE_LIST = node;
}

/* emits every table record on SWITCH_TABLE_LIST (kind 1 value table, otherwise jump
   table) */
void EMIT_SWITCH_TABLES(void)
{
    for (u16 node = SWITCH_TABLE_LIST; node != 0; node = CNODE_W(node, CNODE_NEXT)) {
        if (CNODE_W(node, CNODE_KIND) == 1)
            EMIT_SWITCH_VALUE_TABLE(node);
        else
            EMIT_SWITCH_JUMP_TABLE(node);
    }
}
