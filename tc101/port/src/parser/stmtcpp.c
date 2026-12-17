/* stmtcpp.c: from tc101/tcc/src/parser/STMTCPP.C (overlay ovr061): the statement parser of the
   C++ front end, which also parses C when CPP_MODE is clear (every C++-only step is guarded by
   it).  PARSE_FUNCTION_BODY is called for each function body (from
   COMPILE_FUNCTION_DEFINITION, FUNCDEF.C); PARSE_STATEMENT_CPP dispatches on the current token
   to PARSE_IF_STATEMENT, PARSE_WHILE and so on, which append flow blocks to the function's
   code as they go.  Declarations may appear among statements: a type start is checked with
   IS_DECLARATION_AHEAD and parsed by PARSE_DECLARATION.

   State kept while parsing: CODE_UNREACHABLE (set after a jump, cleared by labels),
   CURRENT_SWITCH (17 bytes at DS:5EEC: depth, cases, default label, scope, break label, outer,
   kind words; active, has_default, no_fall bytes) and LOOP_CONTEXT (9 bytes at DS:5EFD: scope,
   break label, break scope, continue label words; continued byte) for the innermost switch and
   loop, saved and restored whole around nested ones, ENCLOSING_STATEMENT_KIND (1 switch, 2
   loop) for break, LOOP_NEST_FACTOR (tripled in each loop; 1 means "not in a loop"), and
   CONSTANT_TRUTH_VALUE results (0 always false, 1 always true, 2 must be tested).  C++
   destructors: each scope keeps a list of objects to destroy (SCOPE_TEMPS); leaving a scope
   normally calls them (RELEASE_SCOPE_OBJECTS); break, continue, return and goto first emit the
   destructor calls for everything between here and their target.  DECL_INIT_SERIAL counts
   initialised declarations so that a goto or case label that jumps past an initialisation can
   be reported.

   A source position (struct C77Record6: file, line, word3) is passed by value as its three
   words, the last first (README, structure arguments).

   Carried from bc20/port/src/parser/stmtcpp.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): COPY_NODE_LIST, RELEASE_SCOPE_OBJECTS, REVERSE_LIST_TO_COMMA (the
   source the same); the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "exprop.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

/* destructor calls for the objects registered in the current scope's SCOPE_TEMPS list
   down to marker (an earlier list head), as one comma expression; the entries are freed.
   Nothing is emitted when the point is unreachable */
void RELEASE_SCOPE_OBJECTS(u16 marker)
{
    while (SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) != marker) {
        u16 cursor = SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS);
        SCOPE_W(CURRENT_SCOPE, SCOPE_TEMPS) = marker;
        u16 pending = 0;
        while (cursor != marker) {
            u16 node = cursor;
            if (!CODE_UNREACHABLE)
                pending = JOIN_COMMA_EXPR(pending, UNPACK_EXPR_TREE(TDTOR_W(node, TDTOR_EXPR)));
            cursor = TDTOR_W(node, TDTOR_NEXT);
            FREE_TEMP_ENTRY(node);
        }
        if (!CODE_UNREACHABLE)
            APPEND_ANALYZED_EXPRESSION(pending);
    }
}

/* unpacks a packed list of expressions (built in reverse order) and joins them in source
   order into one comma expression */
u16 REVERSE_LIST_TO_COMMA(u16 list)
{
    u16 node = UNPACK_EXPR_TREE(list), result = 0;
    while (node) {
        result = JOIN_COMMA_EXPR(EXPR_W(node, EXPR_RIGHT), result);
        u16 previous = node;
        node = EXPR_W(node, EXPR_LEFT);
        FREE_EXPR_NODE(previous);
    }
    return result;
}

/* a copy, in the same order, of a list of destructor entries (TEMP_ENTRY_POOL_SEG records,
   six bytes), so a label or goto can remember which objects were alive at that point */
u16 COPY_NODE_LIST(u16 list)
{
    u16 reversed = 0, node, result = 0;
    while (list != 0) {
        node = ALLOC_TEMP_ENTRY();
        for (int i = 0; i < 6; i += 2)
            TDTOR_W(node, i) = TDTOR_W(list, i);
        list = TDTOR_W(list, TDTOR_NEXT);
        TDTOR_W(node, TDTOR_NEXT) = reversed;
        reversed = node;
    }
    while (reversed) {
        node = reversed;
        reversed = TDTOR_W(reversed, TDTOR_NEXT);
        TDTOR_W(node, TDTOR_NEXT) = result;
        result = node;
    }
    return result;
}
