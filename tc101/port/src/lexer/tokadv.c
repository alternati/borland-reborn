/* tokadv.c: from tc101/tcc/src/lexer/TOKADV.C (overlay ovr099): the parser's token reader.

   The parser sees two token records: CURRENT_TOKEN_RECORD (its code is copied to
   CURRENT_TOKEN) and one token of lookahead in TOKEN_TYPE, filled on demand by PEEK_TOKEN.
   Code 82h in TOKEN_TYPE means "no lookahead read yet", 0 is end of input and 34h a string
   literal.  Tokens come from the innermost playback stream on C26_SCOPE_STACK (tokstrm.c)
   while one is being played back, otherwise from the lexer; while RECORDING_TOKENS is set each
   new token is also appended to TOKEN_RECORD_STREAM.  A string literal's characters are read
   later through NEXT_LITERAL_CHAR; STRING_TOKEN_PENDING says some are unread.

   Carried from bc20/port/src/lexer/tokadv.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): NEXT_LITERAL_CHAR (the source the same); the file's other functions
   are not translated yet. */
#include "port.h"
#include "data.h"
#include "protos.h"

/* the next character of the current string literal, or -1 at its end (which clears
   STRING_TOKEN_PENDING); mode is the index of the character */
i16 NEXT_LITERAL_CHAR(u16 mode)
{
    i16 character;
    if ((i16)SCOPE_STACK_DEPTH > 0)
        character = READ_STREAM_CHAR();
    else
        character = NEXT_POOL_CHARACTER((i16)mode);
    if (character == -1)
        STRING_TOKEN_PENDING = 0;
    return character;
}
