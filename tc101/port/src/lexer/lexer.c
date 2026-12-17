/* lexer.c: from tc101/tcc/src/lexer/LEXER.C (overlay ovr103): the lexer.

   It turns the bytes of the current input (input.c) into tokens and does most of the
   preprocessor's character-level work: reading #define bodies, collecting and pre-expanding
   macro arguments, expanding the predefined macros.  LEX_NEXT_TOKEN writes the token code into
   the first word of TOKEN_TYPE, its position (TOKEN_LINE, TOKEN_LENGTH, TOKEN_FILE_NODE) and
   value (TOKEN_CONST_VALUE: an identifier's name node, an integer, or a 10-byte real;
   TOKEN_AUX: the constant's type kind).  Codes made here besides operators: 31h identifier,
   32h integer, 33h real, 34h string literal (its characters are read later,
   NEXT_POOL_CHARACTER), 65h character constant, 0 end of input.

   Every character has a class in a 256-entry table; CHAR_CLASS_PTR selects one of three:
   CHAR_CLASS+1 (C tokens), LEX_READ_MODE0_CLASSES+1 (a #define body read as text) and
   LEX_READ_MODE1_CLASSES+1 (text read with macros expanded).  In the text modes most classes
   copy characters into the token text buffer (TOKEN_PTR in TOKEN_TEXT_BUFFER, up to
   TOKEN_LIMIT) instead of returning tokens.  Marker bytes in macro text: 80h+n a parameter,
   FDh # (stringize), FEh ## (paste), FCh a name not to expand again, FFh "the next byte is
   literal", 26 the end of a text.  Predefined macros and defined() are expanded by returning a
   character for LEX_NEXT_TOKEN to rescan ('1' or '0', or '"' with PENDING_STRING_TEXT set, or
   the first digit of __LINE__ with the rest pushed back into the input).

   NEXT_POOL_CHARACTER is not translated yet: the original reads a register its caller left
   (its `quote' is uninitialised unless reset is 0), which depends on the caller's register
   allocation; the native build has to decide what to do there (docs/FINDINGS.md).

   Carried from bc20/port/src/lexer/lexer.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): LEX_HASH (the source the same); the file's other functions are not
   translated yet. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#undef PENDING_POOL

/* a line end (value is its first character): counts the line, skips blanks at the start
   of the next line and, if the first other character is '#', processes the directive, so
   directives are found only at the start of a line */
void LEX_HASH(i8 value)
{
    LEX_NEWLINE(value);
    value = (i8)SCAN_NEXT(32);
    if (value == 35)
        DIRECTIVE_START(1);
    else
        INPUT_INDEX--;
}
