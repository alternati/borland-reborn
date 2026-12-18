/* mangle.c: from tc101/tcc/src/cpp/MANGLE.C (overlay ovr067): Borland C++ name mangling, the
   link names that encode a C++ symbol's class and parameter types.  MANGLE_SYMBOL_NAME is the
   main entry, used when a symbol is written to the object file and to name per-function and
   virtual table segments; MANGLE_MEMBER_NAME does the same for a member record;
   MANGLE_PLAIN_NAME and MANGLE_FUNCTION_PREFIX also serve the type spelling for messages, and
   APPEND_DECIMAL the type spelling.  The form built is @Class@name$q<arguments>  member
   function @name$q<arguments>  ordinary function @Class@$b<op>$q... / @Class@$o<type>$q...
   operators / conversion functions @Class@name  static data member, ordinary data with 'x' and
   'w' before the 'q' for const and volatile member functions, and '0' after "@Class@" when the
   class is huge (class flag 100h) or OPTION_FLAG is set.  Argument types: one or two letters
   per type from C14_TYPE_ENCODINGS (a table of far pointers; qualifiers 'x' const, 'w'
   volatile first), 'p'/'r' near pointer/reference, 'n'/'m' far pointer/reference, 'a<count>$'
   arrays, 'q...$' functions, length-prefixed names for classes and enums, 'v' for no
   arguments, 'e' for an ellipsis, and 't<code>' to repeat an earlier argument's type (codes
   from C14_ARGUMENT_CODES).  All output goes into a buffer (a length word and at most 1FFh
   characters); MANGLE_SYMBOL_NAME and MANGLE_MEMBER_NAME use the shared C14_NAME_BUFFER and
   shorten the result to 63 characters, the last two a checksum of the cut-off part.  Kept: the
   remembered argument types share their 37th slot with the search index, as in the original
   union.

   Carried from bc20/port/src/cpp/mangle.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): C14CHAR, C14CONVERSION, C14LENGTH, C14TEXT, MANGLE_PLAIN_NAME,
   MANGLE_SYMBOL_NAME (the source the same); the file's other functions are not translated yet.
   C14LENGTH marks its buffer's text UNSET_BYTES for the stand-in C14SYMBOL (below).

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   APPEND_DECIMAL, C14SYMBOL (the source the same). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "kind.h"
#include "protos.h"
#include "calls.h"

#define LENGTH(out) W(out)
#define TEXT(out, i) SB(fp_add((out), 2 + (i)))
#define BUFFER_SIZE 516

/* a character or a zero-ended string onto out, dropping what does not fit */
void C14CHAR(i8 value, farptr out)
{
    if (LENGTH(out) < 0x1FF)
        TEXT(out, LENGTH(out)++) = value;
}

void C14TEXT(farptr text, farptr out)
{
    i8 value;
    while ((value = SB(text)) != 0) {
        text = fp_add(text, 1);
        C14CHAR(value, out);
    }
}

/* a symbol's name preceded by its length in decimal (classes and enums among the
   arguments) */
void C14LENGTH(u16 symbol, farptr out)
{
    u16 mark = scratch_mark();
    farptr temporary = scratch_alloc(BUFFER_SIZE);
    LENGTH(temporary) = 0;
    /* 1.01: C14SYMBOL is not translated (carry.tsv: similar) and replay answers it from the
       recording, which lists the text bytes it fills among those it read, with what TCC.EXE's
       stack held there: never set here, as in the original */
    UNSET_BYTES(fp_add(temporary, 2), BUFFER_SIZE - 2);
    C14SYMBOL(symbol, temporary);
    APPEND_DECIMAL(LENGTH(temporary), out);
    for (i16 index = 0; index < (i16)LENGTH(temporary); ++index)
        C14CHAR(TEXT(temporary, index), out);
    scratch_release(mark);
}

/* out = @[Class@]name, the mangled name of a data symbol, or the start of a function's */
void MANGLE_PLAIN_NAME(u16 owner, u16 symbol, farptr out)
{
    LENGTH(out) = 0;
    C14PREFIX(owner, out);
    C14SYMBOL(symbol, out);
}

/* @[Class@]$o<type> for a conversion function to type */
void C14CONVERSION(u16 owner, u16 type, farptr out)
{
    C14PREFIX(owner, out);
    C14CHAR('$', out);
    C14CHAR('o', out);
    C14TYPE(type, out);
}

/* the mangled name of symbol as a zero-ended string in C14_NAME_BUFFER (overwritten by the
   next call) */
farptr MANGLE_SYMBOL_NAME(u16 symbol)
{
    C14NAME(symbol, C14_NAME_BUFFER_P);
    C14SHORTEN(63, C14_NAME_BUFFER_P);
    TEXT(C14_NAME_BUFFER_P, LENGTH(C14_NAME_BUFFER_P)) = 0;
    return fp_add(C14_NAME_BUFFER_P, 2);
}


/* the text of name record name: a far pointer whose segment is the word a near pointer
   points at (a bank segment word) */
static farptr name_text(u16 name)
{
    u16 offset = NAME_W(name, 2), bank = NAME_W(name, 4);
    return MK_FP(W(DSPTR(bank)), offset);
}

/* the name of symbol (nothing for 0 or an unnamed symbol) */
void C14SYMBOL(u16 symbol, farptr out)
{
    if (symbol && SYM_W(symbol, SYM_NAME))
        C14TEXT(name_text(SYM_W(symbol, SYM_NAME)), out);
}

/* value in decimal */
void APPEND_DECIMAL(u32 value, farptr out)
{
    u16 digits[12];
    i16 index = 12;
    do {
        digits[--index] = (u16)(value % 10) + '0';
        value /= 10;
    } while (value != 0);
    while (index <= 11)
        C14CHAR((i8)digits[index++], out);
}
