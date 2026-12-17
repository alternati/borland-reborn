/* access.c: from tc101/tcc/src/cpp/ACCESS.C (overlay ovr164): name lookup in a class and its
   bases, and the C++ access rules.  FIND_MEMBER_IN_BASES looks a name up in a class type with
   FIND_MEMBER_BY_NAME and, if it is not declared there, in each base class in turn.  Finding
   it along two different paths is an ambiguity, unless the two finds are the same member
   reached through virtual bases, or both are member functions (member kind 3) and one class is
   a base of the other along a virtual path (the derived one dominates).  MEMBER_ACCESSIBLE and
   SYMBOL_ACCESSIBLE answer whether a member may be used from the code being compiled
   (CURRENT_CLASS_TYPE) when reached through an object of class value.  Access codes (bits 2-4
   of MEMB_FLAGS, of SYM_INLINE_ACCESS for a symbol): 0 public, 1 protected, 2 private, 3 not
   accessible at all (a private member of a base), 4 always accessible.  In C++ the word
   RETURN_FORM_SEEN holds, while a function is compiled, the list of classes that made it a
   friend.  The out-parameters passed by address live in the scratch area.

   Carried from bc20/port/src/cpp/access.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): MEMBER_RESULT_TYPE (the source the same but for names and constants);
   the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"

/* the class a member belongs to: MEMB_CLASS for a data member or enumerator, the owner
   class of the symbol for a static member or a function */
u16 MEMBER_RESULT_TYPE(u16 value)
{
    switch (MEMBER_B(value, MEMB_FLAGS) & 3) {
    case 0:
    case 1:
        return MEMBER_W(value, MEMB_CLASS);
    default:
        return SYM_W(SYM_W(MEMBER_W(value, MEMB_VALUE), SYM_OWNER_CLASS), SYM_TYPE);
    }
}
