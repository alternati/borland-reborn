/* ctorbody.c: from tc101/tcc/src/cpp/CTORBODY.C (overlay ovr064): the bodies of constructors
   and destructors.  FUNCDEF.C calls COMPILE_CONSTRUCTOR or COMPILE_DESTRUCTOR instead of the
   ordinary body parser when the function being defined is one; the current token is then the
   ':' of a mem-initializer list or the '{'.  Both wrap the user's statements
   (PARSE_STATEMENT_LIST) in the code the language requires, built by CPPCTOR.C.  Constructor,
   in order: if this is 0 allocate the object, and return 0 if that failed; then construct the
   virtual bases (only for the complete object, by the hidden flag parameter), the other bases,
   store the virtual table pointers, construct the members; then the body; destroy temporaries;
   return this.  Destructor: if this is 0 skip everything; store this class's virtual table
   pointers; the body; destroy temporaries; then BUILD_DESTRUCTOR_BODY.  Old-style constructors
   may assign to this, allowed for classes with class flag 2 ("hidden" here): for them the
   initialisation code is kept packed in PACKED_INIT_EXPR and CHECK_CPP_ASSIGNMENT inserts it
   after the assignment to this; if the body turns out not to assign to this, the normal
   sequence is spliced in at the start after all.  A source position is passed by value as its
   three words, the last first.

   Carried from bc20/port/src/cpp/ctorbody.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): C11FLUSH (the source the same); the file's other functions are not
   translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   C11MEMBER (the same but for names and constants). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "token.h"
#include "protos.h"
#include "calls.h"

/* skips a parenthesised argument list after an error: parsed with IN_ERROR_RECOVERY set
   and freed */
void C11FLUSH(void)
{
    u8 saved = IN_ERROR_RECOVERY;
    IN_ERROR_RECOVERY = 1;
    FREE_EXPR_TREE(PARSE_ARGUMENT_LIST(0));
    IN_ERROR_RECOVERY = saved;
}


/* one mem-initializer member(args): an entry with this->member initialised from the
   arguments (BUILD_INIT_CALL) in front of list.  A name that is not a data member, and a
   member initialised twice, are reported.  Returns the new list */
u16 C11MEMBER(u16 member, u16 list)
{
    if (MEMBER_B(member, MEMB_FLAGS) & 3)
        REPORT_NAME_DIAGNOSTIC(MSG_NOT_DATA_MEMBER_CAN_T, MEMBER_W(member, MEMB_NAME));
    for (u16 scan = list; scan; scan = MINIT_W(scan, MINIT_NEXT))
        if (MINIT_W(scan, MINIT_TARGET) == member) {
            REPORT_NAME_DIAGNOSTIC(MSG_MEMBER_INITIALIZED, MEMBER_W(member, MEMB_NAME));
            C11FLUSH();
            return list;
        }
    u16 object = MAKE_SYMBOL_NODE(CTOR_THIS_SYMBOL);
    u16 field = MAKE_FIELD_REF_NODE(member);
    u16 expression = MAKE_BINARY_NODE(0x2F, object, field);
    expression = BUILD_INIT_CALL(expression, MEMBER_W(member, MEMB_TYPE), PARSE_ARGUMENT_LIST(0), 0, 0);
    u16 entry = ALLOC_INIT_ENTRY(list);
    MINIT_W(entry, MINIT_TARGET) = member;
    MINIT_W(entry, MINIT_EXPR) = expression;
    return entry;
}
