/* typespel.c: from tc101/tcc/src/diag/TYPESPEL.C (overlay ovr086): turns types and symbols
   into readable text for message arguments, such as "int far *", "X::f(int,char *) const" or
   "operator =".  Used by the parser and the C++ code when a message names a type or a
   function.  Every public FORMAT_* function appends its text to DIAG_NAME_BUFFER (shared with
   diag.c; its text is the memory of BCC_DEBUG_NAME), adds a 0 and returns a far pointer to
   where its text starts.  Several texts can so be built for one message; the buffer is emptied
   after the message is printed (REPORT_DIAGNOSTIC_AT).  Some return the pointer as a long, the
   form REPORT_DIAGNOSTIC takes its arguments in.  Text beyond 511 bytes is dropped.  The work
   is done by APPEND_TYPE_SPELLING, which spells a type recursively, and APPEND_PARAM_LIST and
   APPEND_FUNCTION_NAME.  Records are read through the pool accessors with the original's raw
   offsets: type: 0 TYPE_KIND, 2 TYPE_ATTRS (1 const, 2 volatile, 20h reference), 3
   TYPE_MEMBER_CLASS, 5 TYPE_TAG_BODY, 7 TYPE_TARGET, 9 TYPE_PARAMS or TYPE_ARRAY_COUNT, 11
   TYPE_CALL_CONV (2 pascal), 12 TYPE_FUNC_FLAGS (1 far, 4 ellipsis, 8 no prototype), 13
   TYPE_PTR_MODE (11 member pointer); symbol: 0 SYM_OWNER_CLASS, 2 SYM_NAME, 4 SYM_TYPE, 6
   SYM_FLAGS (10h member), 7 SYM_STORAGE_CLASS (class 11 in bits 3-7 a tag name, 9 probably
   typedef), 15 SYM_FUNC_KIND; tag body: 6 TAG_SYMBOL, 24 TAG_CLASS_FLAGS (4 virtual bases);
   member: 2 MEMB_NAME, 4 MEMB_FLAGS, 6 MEMB_VALUE, 10 MEMB_CLASS; formal: 0 FORMAL_NEXT, 2
   FORMAL_TYPE; expression: 8 EXPR_TYPE, 10 EXPR_LEFT, 12 EXPR_RIGHT, 14 EXPR_SCOPE_CLASS.
   Type kinds: 13..16 pointers, 17 array, 18 function, 19 struct, 20 union, 21 enum;
   C33_TYPE_NAMES holds the word for each kind.  In C (CPP_MODE clear), "struct", "union",
   "enum" and "void" are spelled as C needs.

   Carried from bc20/port/src/diag/typespel.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): APPEND_CHAR, APPEND_TEXT (the source the same); the file's other
   functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   FORMAT_TYPE, LINKAGE_NAME (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "fields.h"
#include "protos.h"
#include "calls.h"

/* appends one byte to out; bytes past 511 are dropped */
void APPEND_CHAR(u8 value, farptr out)
{
    if (W(out) < 511) {
        B(fp_add(out, 2 + W(out))) = value;
        W(out)++;
    }
}

/* appends a 0-terminated text (without the 0) */
void APPEND_TEXT(farptr text, farptr out)
{
    for (;;) {
        u8 value = B(text);
        text = fp_add(text, 1);
        if (value == 0)
            break;
        APPEND_CHAR(value, out);
    }
}

#define BUFFER DIAG_NAME_BUFFER_P
#define BUFFER_START() fp_add(BCC_DEBUG_NAME_P, W(DIAG_NAME_BUFFER_P))

/* spells type alone, for example "unsigned int far *" */
i32 FORMAT_TYPE(u16 type)
{
    farptr start = BUFFER_START();
    APPEND_TYPE_SPELLING(type, BUFFER);
    APPEND_CHAR(0, BUFFER);
    return (i32)start;
}

/* the name of a linkage (SYM_LINKAGE): 1 "C++", 2 "C", 3 "Pascal"; others "C++" */
i32 LINKAGE_NAME(u16 language)
{
    switch (language) {
    case 1:
        return (i32)STR_C_3_P;
    case 2:
        return (i32)STR_C_4_P;
    case 3:
        return (i32)STR_PASCAL_2_P;
    }
    return (i32)STR_C_3_P;
}
