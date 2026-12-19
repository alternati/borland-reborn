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
   the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   SYMBOL_ACCESSIBLE (the source the same).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it: FIND_MEMBER_QUIET,
   FIND_MEMBER_REPORT, ACCESS_ALLOWED (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"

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

/* the same for a member symbol value1 (a member function or static member): its member
   record is found in its owner class and the access code kept in SYM_INLINE_ACCESS is
   checked */
u8 SYMBOL_ACCESSIBLE(u16 value1, u16 value2)
{
    u16 intermediate = FIND_MEMBER_BY_NAME(SYM_W(value1, SYM_NAME), SYM_W(SYM_W(value1, SYM_OWNER_CLASS), SYM_TYPE));
    return ACCESS_ALLOWED(intermediate, SYM_B(value1, SYM_INLINE_ACCESS) >> 2, SYM_W(SYM_W(value1, SYM_OWNER_CLASS), SYM_TYPE), value2);
}

/* ---- stage 10c part 6 ---- */

/* FIND_MEMBER_IN_BASES(name, the class's body record) in the original frame from BP-6:
   extra at 0, temp at 2, result at 4 */
static u16 find_member_101(u16 name, u16 type, u16 *conflict)
{
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(6);
    FIND_MEMBER_IN_BASES(name, TYPE_W(type, TYPE_TAG_BODY), fp_add(v, 2), fp_add(v, 4), v);
    u16 result = W(fp_add(v, 4));
    *conflict = W(fp_add(v, 2));
    scratch_release(mark);
    return result;
}

/* name first looked up in class second and its bases, no ambiguity reported; the member
   or 0.  1.01: the class's body record is passed */
u16 FIND_MEMBER_QUIET(u16 first, u16 second)
{
    u16 conflict;
    return find_member_101(first, second, &conflict);
}

/* as FIND_MEMBER_QUIET, an ambiguity reported */
u16 FIND_MEMBER_REPORT(u16 first, u16 second)
{
    u16 conflict;
    u16 result = find_member_101(first, second, &conflict);
    if (conflict) {
        i32 member_name = (i32)MEMBER_NAME_TEXT(result);          /* pascal: left to right */
        i32 class_name = CLASS_NAME_OF_TYPE(conflict);
        REPORT_DIAGNOSTIC(MSG_FIELD_AMBIGUOUS, member_name, class_name);
    }
    return result;
}

/* may member key with access code mode, declared in class node, be used through an object
   of class other?  Yes when node is 0 or the code is 4; friends of node (other 0 or
   derived from node) and members of node or other may use all but code 3; members of a
   class derived from node public and protected ones through their own class; friends of
   other all but 3.  1.01: the tag symbols read from the class records */
u8 ACCESS_ALLOWED(u16 key, i16 mode, u16 node, u16 other)
{
    if (node == 0 || mode == 4)
        return 1;
    if (IS_FRIEND(TYPE_W(node, TAG_SYMBOL)) && (other == 0 || IS_BASE_CLASS(node, other, 0)))
        return mode != 3;
    mode = ACCESS_MODE_VIA_BASES(mode, key, node, other);
    if (mode == 0)
        return 1;
    if (CURRENT_CLASS_TYPE != 0) {
        if (TYPES_COMPATIBLE(CURRENT_CLASS_TYPE, node, 1) || TYPES_COMPATIBLE(CURRENT_CLASS_TYPE, other, 1))
            return mode != 3;
        if (IS_BASE_CLASS(node, CURRENT_CLASS_TYPE, 0) && TYPES_COMPATIBLE(CURRENT_CLASS_TYPE, other, 1))
            return mode <= 1;
    }
    if (IS_FRIEND(TYPE_W(other, TAG_SYMBOL)))
        return mode != 3;
    return 0;
}
