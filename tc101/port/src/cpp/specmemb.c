/* specmemb.c: from tc101/tcc/src/cpp/SPECMEMB.C (overlay ovr163): the bodies of the special
   members the compiler declares for a class (IMPLMEMB.C declares them; CPPFINAL.C compiles
   them when needed).  BUILD_SPECIAL_MEMBER_BODY returns, by SYM_SPECIAL_KIND, the expression
   forming the whole body: 0 operator= (assign each base and data member from the argument, by
   its own operator= where it has one, arrays of such classes element by element); 1 copy
   constructor (virtual bases, bases and members initialised from the argument's, then the
   virtual table pointers); 2 default constructor (virtual bases, bases, members default
   constructed, then the virtual table pointers); 3 destructor (BUILD_DESTRUCTOR_BODY).  The
   parameters are found by name in the current scope: this first, then the virtual-base flag of
   a constructor of a class with virtual bases, then the argument.  Constructors and the
   assignment end in &this.  INIT_VECTOR_ELEMENTS builds the run-time call that default
   constructs every element of an array.  Kept: for an array member CHECK_MEMBER_CLASS_
   CALLABLE fails even when the element's member is found, so an implicit copy of a class with
   such an array member fails.

   Carried from bc20/port/src/cpp/specmemb.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): MAKE_MEMBER_ACCESS (the source the same but for names and constants);
   the file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

/* second.member, where second is a symbol (a parameter) and first a member record */
u16 MAKE_MEMBER_ACCESS(u16 first, u16 second)
{
    u16 object = MAKE_SYMBOL_NODE(second);
    u16 field = MAKE_FIELD_REF_NODE(first);
    return MAKE_BINARY_NODE(0x2F, object, field);
}
