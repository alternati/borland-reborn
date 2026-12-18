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
   translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   LEX_DEFINED, LEX_COMPARE, LEX_ERROR, LEX_IDENTIFIER, LEX_NEWLINE, LEX_STRING_ESCAPE,
   LEX_WARNING (the source the same); CONVERT_NUMBER_TOKEN (the same but for names and
   constants). */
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

#define LANGUAGE_MODE B(LANGUAGE_MODE_P)
#define TOKEN_CONST_VALUE D(TOKEN_CONST_VALUE_P)
#define TOKEN_AUX SB(TOKEN_AUX_P)
#define MASK_C D(MASK_C_P)
#define BCC_ENUM_LIMIT_LO D(BCC_ENUM_LIMIT_LO_P)

#define DS(o) DSPTR(o)                               /* a near pointer as a far one */
#define BASE_CLASS(c) SB(fp_add(CHAR_CLASS_P, (c) + 1))
#define TOKEN_TEXT FP_OFF(TOKEN_TEXT_BUFFER_P)

/* defined in #if: reads "name" or "(name)" and returns '1' if the name is a macro, else
   '0', for the caller to rescan as a number; a syntax error gives '0' */
i16 LEX_DEFINED(void)
{
    i16 value = SCAN_NEXT(32), parentheses = 0;
    if (value == 26)
        goto syntax_error;
    if (value == 40) {
        parentheses = 1;
        value = SCAN_NEXT(32);
        if (value == 26)
            goto syntax_error;
    }
    if (BASE_CLASS(value) != -10)
        goto syntax_error;
    value = SCAN_TOKEN(value);
    if (parentheses) {
        value = SCAN_NEXT(value);
        if (value != 41) {
            REPORT_ERROR(MSG_EXPRESSION_SYNTAX);
            INPUT_INDEX--;
        }
    } else
        INPUT_INDEX--;
    return MACRO_DEFINED(NAME_BUFFER_P) != 0 ? 49 : 48;
syntax_error:
    REPORT_ERROR(MSG_EXPRESSION_SYNTAX);
    return 48;
}

/* convert the number in TOKEN_TEXT_BUFFER (radix from SCAN_NUMBER_TEXT, 0 a real) into
   TOKEN_CONST_VALUE and pick its type: 33h for a real (rounded to float or double by its
   suffix; out of range an error in strict ANSI mode), 32h for an integer, widened as C
   requires when it has no suffix (decimal to long then unsigned long; octal and hex to
   unsigned, long, unsigned long), with the warning "constant is long" */
i16 CONVERT_NUMBER_TOKEN(i16 base)
{
    TOKEN_PTR = TOKEN_TEXT;
    if (base == 0) {
        RTL_SCAN_LDOUBLE(TOKEN_TEXT_BUFFER_P, TOKEN_CONST_VALUE_P);
        if (TOKEN_AUX == 9)
            RTL_LDOUBLE_ROUND_TO_FLOAT(TOKEN_CONST_VALUE_P);
        else if (TOKEN_AUX == 10)
            RTL_LDOUBLE_ROUND_TO_DOUBLE(TOKEN_CONST_VALUE_P);
        if (LANGUAGE_MODE == 1 && LEX_COMPARE(TOKEN_CONST_VALUE_P)) {
            REPORT_ERROR(MSG_NUMERIC_CONSTANT_TOO);
            RTL_MEMSET(TOKEN_CONST_VALUE_P, 0, 10);
        }
        return 51;
    }
    TOKEN_CONST_VALUE = 0;
    u16 p = base == 16 ? TOKEN_TEXT + 2 : TOKEN_TEXT;
    while (SB(DS(p)) != 0) {
        i16 c = (i16)TOLOWER(SB(DS(p)));
        if (c == 'l' || c == 'u')
            break;
        if (BASE_CLASS(c) == -10)
            c += 10 - 'a';
        else
            c -= '0';
        TOKEN_CONST_VALUE = TOKEN_CONST_VALUE * (u32)(i32)base + (u32)(i32)c;
        p++;
    }
    i16 c = TOKEN_AUX;
    switch (TOKEN_AUX) {
    case 5:
        if (base == 10) {
            if (TOKEN_CONST_VALUE > LONG_MAX_VALUE)
                TOKEN_AUX = 8;
            else if (TOKEN_CONST_VALUE > BCC_ENUM_LIMIT_LO)
                TOKEN_AUX = 7;
        } else {
            if (TOKEN_CONST_VALUE > LONG_MAX_VALUE)
                TOKEN_AUX = 8;
            else if (TOKEN_CONST_VALUE > MASK_C)
                TOKEN_AUX = 7;
            else if (TOKEN_CONST_VALUE > BCC_ENUM_LIMIT_LO)
                TOKEN_AUX = 6;
        }
        break;
    case 6:
        if (TOKEN_CONST_VALUE > MASK_C)
            TOKEN_AUX = 8;
        break;
    case 7:
        if (TOKEN_CONST_VALUE > LONG_MAX_VALUE)
            TOKEN_AUX = 8;
    }
    if (TOKEN_AUX >= 7 && c < 7)
        REPORT_WARNING(MSG_CONSTANT_LONG);
    return 50;
}

#define TOKEN_POSITION SD(TOKEN_POSITION_P)
#define NAME_LIMIT SB(NAME_LIMIT_P)

static u8 getbyte(void)
{
    return INPUT_INDEX >= INPUT_LIMIT ? INPUT_REFILL() : B(MK_FP(W(DS(INPUT_BUFFER)), INPUT_INDEX++));
}

/* "wrong number of arguments" for the macro whose name node is value */
void LEX_ERROR(i16 value)
{
    REPORT_ERROR(MSG_WRONG_NUMBER_ARGUMENTS, NAME_TEXT_COPY((u16)value));
}

/* consume a line end whose first character value was read (CR LF or LF CR count as one):
   advance CURRENT_LINE and LOGICAL_LINE and note where the line starts.  Once per line a
   Ctrl-Break seen by the handler ends the program (LINE_HOOK). */
void LEX_NEWLINE(i8 value)
{
    i16 c = getbyte();
    if (value == 13) {
        if (c != 10)
            INPUT_INDEX--;
    } else if (c != 13)
        INPUT_INDEX--;
    CURRENT_LINE++;
    LOGICAL_LINE = CURRENT_LINE;
    if (CTRL_BREAK_SEEN != 0)
        LINE_HOOK();
    TOKEN_POSITION = (i32)INPUT_POSITION();
}

/* plain C copy of an identifier into the token buffer, at most NAME_LIMIT characters;
   letters, digits, '@' and '$' count; extra characters are skipped */
void LEX_IDENTIFIER(i16 value)
{
    u16 p = TOKEN_PTR;
    i16 remaining = NAME_LIMIT;
    do {
        B(DS(p++)) = (u8)value;
        value = getbyte();
        remaining--;
    } while (remaining != 0 && (BASE_CLASS(value) == -10 || BASE_CLASS(value) == -11 ||
                                value == 64 || value == 36));
    B(DS(p)) = 0;
    while (BASE_CLASS(value) == -10 || BASE_CLASS(value) == -11 || value == 36 || value == 64)
        value = getbyte();
    INPUT_INDEX--;
}

/* nonzero if the 10 bytes at text equal PREDEFINED_1 (probably the long double the
   run-time scanner gives on overflow, so an out-of-range real is detected) */
i16 LEX_COMPARE(farptr text)
{
    farptr input = text, entry = PREDEFINED_1_P;
    u16 end = FP_OFF(PREDEFINED_1_P) + 10;
    while (FP_OFF(entry) < end) {
        if (SB(entry) != SB(input))
            break;
        entry = fp_add(entry, 1);
        input = fp_add(input, 1);
    }
    return FP_OFF(entry) >= end;
}

/* despite its name, an error: "unterminated string or character constant" */
void LEX_WARNING(void)
{
    REPORT_ERROR(MSG_UNTERMINATED_STRING);
}

#define POOL_BYTE(o) B(MK_FP(TOKEN_POOL, (o)))

/* escape decoding as DECODE_ESCAPE_CHAR, for text already in TOKEN_POOL: *position is
   the offset of the backslash and is left on the last character used.  As in the original,
   \x re-reads the 'x' itself, so it yields 'x' and consumes no hex digits. */
i8 LEX_STRING_ESCAPE(farptr position)
{
    i16 value, count;
    u16 offset = W(position) + 1;
    i16 c = POOL_BYTE(offset);
    W(position) = offset;
    switch (c) {
    case 'a': return 7;
    case 't': return 9;
    case 'n': return 10;
    case 'b': return 8;
    case 'r': return 13;
    case 'f': return 12;
    case 'v': return 11;
    case 'x':
        c = POOL_BYTE(offset);
        offset++;
        if (!(CTYPE(c) & 0x12))
            return 'x';
        value = 0;
        count = 1;
        for (;;) {
            value = (i16)(value << 4);
            value = (i16)(value + ((CTYPE(c) & 2) ? c - 48 : (i16)TOLOWER(c) - 87));
            if ((i32)value > INT_LIMIT) {
                LOGICAL_LINE = CURRENT_LINE;
                REPORT_ERROR(MSG_NUMERIC_CONSTANT_TOO);
                value = 0;
            }
            c = POOL_BYTE(offset);
            if (!(CTYPE(c) & 0x12)) {
                W(position) = offset - 1;
                if (count > 2)
                    REPORT_WARNING(MSG_HEXADECIMAL_VALUE);
                return (i8)value;
            }
            offset++;
            count++;
        }
    case '0': case '1': case '2': case '3':
    case '4': case '5': case '6': case '7':
        offset++;
        value = 0;
        count = 0;
        while (count < 3) {
            value = (i16)(value * 8 + c - 48);
            if ((i32)value > INT_LIMIT) {
                LOGICAL_LINE = CURRENT_LINE;
                REPORT_ERROR(MSG_NUMERIC_CONSTANT_TOO);
                value = 0;
            }
            c = POOL_BYTE(offset);
            if (c >= '0' && c <= '7') {
                W(position) = offset;
                offset++;
                count++;
            } else
                break;
        }
        return (i8)value;
    default:
        return (i8)c;
    }
}
