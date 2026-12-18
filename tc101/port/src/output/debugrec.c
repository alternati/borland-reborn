/* debugrec.c: from tc101/tcc/src/output/DEBUGREC.C (overlay ovr119): Turbo Debugger
   information (-v) for C++ compiles; OBJSYMS.C does the same for C.  The records are OMF
   COMENT records (88h) built with the OMFWRITE.C helpers; in assembly mode they come out as
   "?debug C" lines.  Comment classes used (the word E300h etc. passed to OBJ_PUT_WORD is a 0
   attribute byte followed by the class): E2h struct/class members, E3h a type, E4h enum
   members, E5h scope start, E6h a list of symbols, E7h scope end, EBh external with type, ECh
   public with type, EDh a class description (bases), F8h the class of the function being
   compiled.  Types: EMIT_DEBUG_TYPE writes a type once, after the types it uses, giving it the
   next debug id (TYPE_DEBUG_ID_COUNTER, read and set through GET/SET_TYPE_DEBUG_ID).  Its mode
   argument is a scope's symbol list: a class declared in another scope is only marked (bit 15
   of TAG_DEBUG_CLASS_INDEX) and written when its own scope is reached; GLOBAL_SCOPE_TAGS (the
   global tag list) means file scope.  Type codes beyond C's: 2Dh member function, 2Eh class,
   30h based pointer, 33h member pointer, 34h/35h near/far reference.  Symbols: E6h lists hold
   name, type id and a storage byte (0 static + group, segment, offset; 2 auto + frame offset;
   4 register + register code; 5 constant + long value; 6 typedef; 7 tag; with 8 added for a
   parameter).  Whole-module walks (BCC_SYMBOL_SWEEP at the end of the object,
   EMIT_DEBUG_GLOBALS) visit every name of the name hash table (1024 buckets, chains in
   HASH_CHAIN_LINK_SEG, symbols of a name linked by word 0), and for C++ functions also each
   overload (word 19).  Symbol offsets: 2 name, 4 type, 6 flags (2 defined, 4 used, 10h member,
   20h not referenced), 7 storage class in bits 3-7 (1 public, 2 extern, 3 defined here, 4
   static, 5 auto, 6 parameter, 8 typedef, 9 enum constant, 11 tag, 14 member alias, 15
   skipped), 8 storage, 10 function flags, 12 inline access, 15 function kind, 21 virtual
   index.

   Carried from bc20/port/src/output/debugrec.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): TYPE_MEMCHECK (the source the same); BCC_TYPE_PARAM0 (1.01's source
   naming fields and constants that 2.0's wrote as offsets and numbers); the file's other
   functions are not translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "calls.h"
#include "kind.h"

/* keeps a COMENT record under about 4000 bytes: when the body is longer, writes it and
   starts a new one with the same attribute/class word value */
void TYPE_MEMCHECK(u16 value)
{
    if (OBJ_RECORD_LENGTH() > 0x0FA0) {
        OBJ_WRITE_RECORD(0x88);
        OBJ_RESET_RECORD();
        OBJ_PUT_WORD(value);
    }
}

/* MEMB_VALUE of the member BCC_MEMBER_LOOKUP finds for class type value, or 0; probably
   the offset of the virtual table pointer */
u16 BCC_TYPE_PARAM0(u16 value)
{
    u16 member = BCC_MEMBER_LOOKUP(value);
    if (!member)
        return 0;
    return MEMBER_W(member, MEMB_VALUE);
}
