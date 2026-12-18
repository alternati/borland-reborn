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
   file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   C12CHECK8 (the same but for names and constants).

   1.01: MSG_NOT_ACCESSIBLE B5h (2.0: B6h). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"
#include "fields.h"
#include "exprop.h"

/* the default constructor X(), with the hidden virtual-base flag when the class has
   virtual bases */
void C12DEFAULT(u8 inherited)
{
    u16 symbol = C12SPECIAL(5, 2, MAKE_POINTER_TYPE(STRUCT_BODY_TYPE, 0, 0), 0);
    if (inherited)
        ADD_HIDDEN_PARAMETER(SYM_W(symbol, SYM_TYPE), 0x73);
    ADD_THIS_PARAMETER(STRUCT_BODY_TYPE, SYM_W(symbol, SYM_TYPE));
}

/* for an implicit destructor: the destructor of a base or member of class type with a
   destructor must be accessible.  0 when not */
u8 C12CHECK8(u16 type)
{
    if (!(TYPE_B(type, TYPE_ATTRS) & 8))
        return 1;
    while (TYPE_W(type, TYPE_KIND) == TK_ARRAY)
        type = TYPE_W(type, TYPE_TARGET);
    u16 member = FIND_MEMBER_BY_NAME(DTOR_NAME, type);
    if (!member)
        return 1;
    if (!MEMBER_ACCESSIBLE(member, STRUCT_BODY_TYPE)) {
        REPORT_DIAGNOSTIC(MSG_NOT_ACCESSIBLE, (i32)FORMAT_SYMBOL(MEMBER_W(member, MEMB_VALUE)), 0);
        return 0;
    }
    return 1;
}
#define MODEL_FAR_CODE B(MODEL_FAR_CODE_P)
