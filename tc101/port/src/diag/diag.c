/* diag.c: from tc101/tcc/src/diag/DIAG.C (overlay ovr078): the parser's front door to the
   message printers.  Parser code reports through REPORT_DIAGNOSTIC (position of the current
   token), REPORT_DIAGNOSTIC_LINE (line only), REPORT_NAME_DIAGNOSTIC (a name as the %s
   argument) or REPORT_TOKEN_DIAGNOSTIC / REPORT_CURRENT_TOKEN (the spelling of a token as the
   argument).  All end in REPORT_DIAGNOSTIC_AT, which picks the printer from the message
   number: below 9 fatal (2.0: below 10) (REPORT_FATAL), below 14Dh an error (REPORT_ERROR), else a warning
   (REPORT_WARNING; see messages for the numbering).  For the time of the call it sets
   LOGICAL_LINE to the given line and FUNCTION_NAME_TEXT to the name of the function being
   compiled (BCC_TREE_SPECIAL), which the printer adds as "in function ...".  Message arguments
   that are names are copied into DIAG_NAME_BUFFER, a 511-byte text buffer with a count in
   front; its text is the same memory as BCC_DEBUG_NAME.  Each copy is appended after the
   previous one, so a message can take several names, and REPORT_DIAGNOSTIC_AT empties the
   buffer after printing.  typespel.c appends to the same buffer.  Also here: the
   error-recovery skips of the statement and declaration parsers, SKIP_TO_SYNC_TOKEN and
   SKIP_BRACE_GROUP.

   Carried from bc20/port/src/diag/diag.c, TCC.EXE's code being BCC.EXE's (tools/carrylist.py):
   APPEND_NAME_BYTE, APPEND_NAME_TEXT, REPORT_CURRENT_TOKEN, REPORT_DIAGNOSTIC,
   REPORT_DIAGNOSTIC_LINE, REPORT_NAME_DIAGNOSTIC (the source the same); the file's other
   functions are not translated yet.

   1.01: a token record is 20 bytes, its words aligned (DECLSPEC.H: 2.0's has 19), so its
   location words are at 4, 6 and 8 where 2.0's are at 3, 5 and 7 (CURRENT_TOKEN_RECORD at
   DS:5F4A, CURRENT_TOKEN_FILE at 5F4E).  The source and the code are the same, the
   displacements in DGROUP being explained as data addresses (carry.tsv), but bc20/port's
   TOKEN_LINE_OF and TOKEN_COLUMN_OF take 2.0's offsets: here they take 1.01's. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "fields.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#include "token.h"

#define TOKEN_LINE_OF(t) W(fp_add((t), 6))      /* 1.01: location[1] at 6 (2.0: 5) */
#define TOKEN_COLUMN_OF(t) W(fp_add((t), 8))    /* 1.01: location[2] at 8 (2.0: 7) */

/* appends one byte to the name buffer at buffer; bytes beyond 511 are dropped */
void APPEND_NAME_BYTE(u8 value, farptr buffer)
{
    if (W(buffer) < 511) {
        B(fp_add(buffer, 2 + W(buffer))) = value;
        W(buffer)++;
    }
}

/* appends the 0-terminated text (without its 0) to buffer */
void APPEND_NAME_TEXT(farptr text, farptr buffer)
{
    for (;;) {
        u8 value = B(text);
        text = fp_add(text, 1);
        if (value == 0)
            break;
        APPEND_NAME_BYTE(value, buffer);
    }
}

/* at the current token's line and column */
void REPORT_DIAGNOSTIC(i16 code, i32 first, i32 second)
{
    REPORT_DIAGNOSTIC_AT(code, first, second, TOKEN_LINE_OF(CURRENT_TOKEN_RECORD_P), TOKEN_COLUMN_OF(CURRENT_TOKEN_RECORD_P));
}

/* the same with column 0 */
void REPORT_DIAGNOSTIC_LINE(i16 code, i32 first, i32 second)
{
    REPORT_DIAGNOSTIC_AT(code, first, second, TOKEN_LINE_OF(CURRENT_TOKEN_RECORD_P), 0);
}

/* name: a NAME_POOL record; its text becomes the message's %s argument */
void REPORT_NAME_DIAGNOSTIC(i16 code, u16 name)
{
    i32 text = (i32)NAME_TEXT_COPY(name);
    REPORT_DIAGNOSTIC_AT(code, text, 0, TOKEN_LINE_OF(CURRENT_TOKEN_RECORD_P), TOKEN_COLUMN_OF(CURRENT_TOKEN_RECORD_P));
}

void REPORT_CURRENT_TOKEN(i16 code)
{
    REPORT_TOKEN_DIAGNOSTIC(CURRENT_TOKEN_RECORD_P, code);
}
