/* implmemb.c: from tc101/tcc/src/cpp/IMPLMEMB.C (overlay ovr065): runs once when the closing
   brace of a class body has been read (DECLARE_IMPLICIT_MEMBERS, called from DECLSPEC.C);
   STRUCT_BODY_TYPE is the class.  It works out the class's summary bits from its bases and
   members (TYPE_ATTRS 4 needs a constructor, 8 has a destructor, 10h has operator=; class
   flags 1 and 40h not a plain C struct, 2 the layouts where old-style constructors may assign
   to this, 4 virtual bases, 80h pure virtual functions, 8/100h/10h far, huge, near class, 400h
   a virtual destructor or operator=, 800h dynamically dispatched functions); sets the class
   size (TAG_SIZE with the virtual bases, TAG_OWN_SIZE without; an empty class without a vtable
   gets size 2); declares the special members the programmer did not write (operator=, the
   default and copy constructors, the destructor; inline kind 2, their bodies made later by
   CPPFINAL.C); creates the virtual table symbol of a class that needs one; checks that pure
   virtual functions of abstract bases are overridden; and finally checks the recorded inline
   member function bodies, now that the class is complete.

   Carried from bc20/port/src/cpp/implmemb.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): C12DEFAULT (the source the same but for names and constants); the
   file's other functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

/* the default constructor X(), with the hidden virtual-base flag when the class has
   virtual bases */
void C12DEFAULT(u8 inherited)
{
    u16 symbol = C12SPECIAL(5, 2, MAKE_POINTER_TYPE(STRUCT_BODY_TYPE, 0, 0), 0);
    if (inherited)
        ADD_HIDDEN_PARAMETER(SYM_W(symbol, SYM_TYPE), 0x73);
    ADD_THIS_PARAMETER(STRUCT_BODY_TYPE, SYM_W(symbol, SYM_TYPE));
}
