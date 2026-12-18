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
   functions are not translated yet.

   Stage 10c part 4 carries EMIT_DEBUG_ENUM_MEMBERS, EMIT_DEBUG_PARAM_LIST and
   EMIT_DEBUG_END_SCOPE, written from 1.01's source: the member list in the enum's type
   record (TAG_MEMBERS; 2.0 through the tag body), enumerators chained by
   SYM_NEXT_ENUMERATOR, type ids read from TYPE_DEBUG_ID. */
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

/* the name text of name record name (its bank's segment and its offset) */
static farptr name_text(u16 name)
{
    return MK_FP(W(DSPTR(NAME_W(name, NAME_TEXT_BANK))), NAME_W(name, NAME_TEXT_OFFSET));
}

/* the E4h record of enum type's members, last one flagged 80h: a class's member enum
   (TA_MEMBER_ENUM) walks MEMBER records to the one flagged 20h, a plain enum its
   enumerator symbols.  1.01: the member list is in the type record itself (TAG_MEMBERS;
   2.0 went through the tag body), and enumerators chain through SYM_NEXT_ENUMERATOR */
void EMIT_DEBUG_ENUM_MEMBERS(u16 type)
{
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE400);
    u16 first = TYPE_W(type, TAG_MEMBERS);
    if (TYPE_B(type, TYPE_ATTRS) & 0x40)   /* TA_MEMBER_ENUM */
        for (u16 m = first; m; m = (MEMBER_B(m, MEMB_FLAGS) & 0x20) ? 0 : MEMBER_W(m, MEMB_NEXT)) {
            TYPE_MEMCHECK(0xE400);
            OBJ_PUT_BYTE((MEMBER_B(m, MEMB_FLAGS) & 0x20) ? 0x80 : 0);
            OBJ_PUT_NAME(MANGLE_MEMBER_NAME(m));
            OBJ_PUT_WORD(MEMBER_W(m, MEMB_VALUE));
        }
    else
        for (u16 m = first; m; m = SYM_W(m, SYM_NEXT_ENUMERATOR)) {
            TYPE_MEMCHECK(0xE400);
            OBJ_PUT_BYTE(SYM_W(m, SYM_NEXT_ENUMERATOR) == 0 ? 0x80 : 0);
            OBJ_PUT_NAME(STRING_COPY(BCC_DEBUG_NAME_P, name_text(SYM_W(m, SYM_NAME))));
            OBJ_PUT_WORD(SYM_W(m, SYM_STORAGE));
        }
    OBJ_WRITE_RECORD(0x88);
}

/* the parameters of a function's E6h list, last first (recursion): name, type id (15 for
   an unprototyped float), 2 for this or 10, and the symbol index; returns count plus the
   number written.  1.01: the type id read straight from TYPE_DEBUG_ID (2.0 called
   GET_TYPE_DEBUG_ID) */
i16 EMIT_DEBUG_PARAM_LIST(u16 node, i16 count)
{
    if (!node)
        return count;
    count = EMIT_DEBUG_PARAM_LIST(FORMAL_W(node, FORMAL_NEXT), count);
    OBJ_PUT_NAME(FORMAL_W(node, FORMAL_NAME) ? STRING_COPY(BCC_DEBUG_NAME_P, name_text(FORMAL_W(node, FORMAL_NAME)))
                                             : BCC_DEBUG_EMPTY_P);
    if (TYPE_W(FORMAL_W(node, FORMAL_TYPE), TYPE_KIND) == TK_FLOAT &&
        (TYPE_B(FORMAL_W(node, FORMAL_TYPE), TYPE_FUNC_FLAGS) & 8))
        OBJ_PUT_BYTE(15);
    else
        OBJ_PUT_INDEX(TYPE_W(FORMAL_W(node, FORMAL_TYPE), TYPE_DEBUG_ID));
    OBJ_PUT_BYTE(CPP_MODE && FORMAL_W(node, FORMAL_NAME) == W(THIS_NAME_P) ? 2 : 10);
    u16 handle = FIND_NAME_IN_LIST(FORMAL_W(node, FORMAL_NAME), SCOPE_W(W(BCC_TREE_LINK_P), SCOPE_NAMES));
    OBJ_PUT_WORD((u16)CALL_FAR(SYMBOL_INDEX_HOOK, A16(PREPARE_SYMBOL(handle))));
    return count + 1;
}

/* the E7h record that closes a debug scope, with the selected segment's size */
void EMIT_DEBUG_END_SCOPE(void)
{
    u16 value = SEGDEF_W(W(SELECTED_SEGDEF_ENTRY_P), SEGDEF_SIZE);
    OBJ_RESET_RECORD();
    OBJ_PUT_WORD(0xE700);
    OBJ_PUT_WORD(value);
    OBJ_WRITE_RECORD(0x88);
}
