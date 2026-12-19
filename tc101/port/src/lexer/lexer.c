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
   constants).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   LEX_READ (the same but for names and constants); SCAN_NUMBER_TEXT (the source the same);
   LEX_CHARACTER, NAME_VALIDATE, READ_MACRO_ARGUMENT (1.01's source says it in other
   statements).

   1.01: LEX_READ, SCAN_NUMBER_TEXT: message numbers by name; NAME_VALIDATE takes __STDC__-
   like name 1 in any language mode but 0 (2.0: ANSI only); LEX_CHARACTER builds the value
   in a long, cut to an int unless KIND_SIZE_TABLE[20] is 4; READ_MACRO_ARGUMENT does not
   test for room before marking an unexpanded name, nor end the text with a 0 at the end.

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it:
   COLLECT_MACRO_ARGUMENTS (1.01's differences in the comment above each). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "calls.h"
#include "variadic.h"
#include "fields.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"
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

#define CHAR_CLASS_PTR W(CHAR_CLASS_PTR_P)          /* near pointer into a class table */

#define CHAR_CLASS (FP_OFF(CHAR_CLASS_P))            /* the table's near address */

/* read the rest of the line as text into TOKEN_TEXT_BUFFER: mode 0 a #define body without
   expanding macros, mode 1 with macros expanded.  context is the POOL_A offset of the
   macro's parameter names (0 for none); a name found there becomes the marker 80h + its
   number.  Leaves INPUT_INDEX on the line end and reports an expansion that overflowed. */
void LEX_READ(i16 context, i16 mode)
{
    CHAR_CLASS_PTR = mode != 0 ? FP_OFF(LEX_READ_MODE1_CLASSES_P) + 1 : FP_OFF(LEX_READ_MODE0_CLASSES_P) + 1;
    B(DS(TOKEN_PTR)) = 0;
    MACRO_MODE = 1;
    for (;;) {
        i16 t = LEX_NEXT_TOKEN();
        if (t == 0)
            goto finish;
        if (t == 10)
            break;
        if (t != 49)
            continue;
        i16 value = MACRO_LOOKUP(context);
        if (value != 0)
            SCAN_WRITE((i8)(value + 128));
        else
            TOKEN_PTR += STRING_LENGTH(DS(TOKEN_PTR));
    }
    INPUT_INDEX--;
finish:
    CHAR_CLASS_PTR = CHAR_CLASS + 1;
    if (TOKEN_PTR >= FP_OFF(EMIT_LIMIT_P))
        REPORT_ERROR(MSG_MACRO_EXPANSION_TOO);
    MACRO_MODE = 0;
    TOKEN_PTR = TOKEN_TEXT;
}

#define MACRO_MARK_FC_PENDING SB(MACRO_MARK_FC_PENDING_P)

#define ANSI_CLASS (CHAR_CLASS_PTR == CHAR_CLASS + 1)

/* scan the rest of a number into the token buffer: the radix (10, 8, 16) for an integer, 0
   for a real; TOKEN_AUX gets its type */
i16 SCAN_NUMBER_TEXT(i8 c)
{
    i16 dot = 0, exp = 0, base;
    if (c == '0') {
        SCAN_EMIT_FAR('0');
        c = (i8)getbyte();
        if (c == 'x' || c == 'X') {
            MACRO_MARK_FC_PENDING = 0;
            SCAN_EMIT_FAR(c);
            c = (i8)getbyte();
            i16 cls = BASE_CLASS((u8)c);
            if (cls != -11 && ANSI_CLASS && (cls != -10 || (i16)TOLOWER(c) > 'f'))
                REPORT_ERROR(MSG_INCORRECT_NUMBER);
            base = 16;
        } else
            base = 8;
    } else
        base = 10;
    for (;;) {
        switch (c) {
        case '8':
        case '9':
            if (base == 8) {
                if (!ANSI_CLASS) {
                emit:
                    SCAN_EMIT_FAR(c);
                    break;
                }
                REPORT_ERROR(MSG_ILLEGAL_OCTAL_DIGIT);
                break;
            }
            /* fall through */
        case '0': case '1': case '2': case '3':
        case '4': case '5': case '6': case '7':
            SCAN_EMIT_FAR(c);
            break;
        case '.':
            if (ANSI_CLASS) {
                if (dot)
                    REPORT_ERROR(MSG_TOO_MANY_DECIMAL);
                if (exp)
                    REPORT_ERROR(MSG_MISPLACED_DECIMAL);
                if (base == 16)
                    REPORT_ERROR(MSG_INCORRECT_NUMBER);
            }
            dot = 1;
            base = 0;
            SCAN_EMIT_FAR(c);
            break;
        case 'E':
        case 'e':
            MACRO_MARK_FC_PENDING = 0;
            if (base != 16) {
                if (ANSI_CLASS && exp)
                    REPORT_ERROR(MSG_TOO_MANY_EXPONENTS);
                exp = 1;
                base = 0;
                SCAN_EMIT_FAR(c);
                c = (i8)getbyte();
                if (c == '-' || c == '+') {
                    SCAN_EMIT_FAR(c);
                    c = (i8)getbyte();
                }
                if (BASE_CLASS((u8)c) == -11)
                    goto emit;
                if (ANSI_CLASS)
                    REPORT_ERROR(MSG_INCORRECT_NUMBER);
                INPUT_INDEX--;
                TOKEN_AUX = 10;
                return 0;
            }
            SCAN_EMIT_FAR(c);
            break;
        case 'A': case 'B': case 'C': case 'D':
        case 'a': case 'b': case 'c': case 'd':
            if (base != 16)
                goto int_end;
            MACRO_MARK_FC_PENDING = 0;
            SCAN_EMIT_FAR(c);
            break;
        case 'F':
        case 'f':
            if (ANSI_CLASS && base != 16 && dot == 0 && exp == 0)
                REPORT_ERROR(MSG_INCORRECT_NUMBER);
            MACRO_MARK_FC_PENDING = 0;
            SCAN_EMIT_FAR(c);
            if (base == 16)
                break;
            TOKEN_AUX = 9;
            return 0;
        case 'L':
        case 'l':
            MACRO_MARK_FC_PENDING = 0;
            SCAN_EMIT_FAR(c);
            if (dot || exp) {
                TOKEN_AUX = 11;
                return 0;
            }
            TOKEN_AUX = 7;
            c = (i8)getbyte();
            if (c == 'u' || c == 'U') {
                TOKEN_AUX = 8;
                SCAN_EMIT_FAR(c);
            } else
                INPUT_INDEX--;
            return base;
        case 'U':
        case 'u':
            if (dot || exp) {
                INPUT_INDEX--;
                TOKEN_AUX = 10;
                return 0;
            }
            MACRO_MARK_FC_PENDING = 0;
            SCAN_EMIT_FAR(c);
            TOKEN_AUX = 6;
            c = (i8)getbyte();
            if (c == 'l' || c == 'L') {
                TOKEN_AUX = 8;
                SCAN_EMIT_FAR(c);
            } else
                INPUT_INDEX--;
            return base;
        default:
            if (dot || exp) {
                INPUT_INDEX--;
                TOKEN_AUX = 10;
                return 0;
            }
        int_end:
            INPUT_INDEX--;
            TOKEN_AUX = 5;
            return base;
        }
        c = (i8)getbyte();
    }
}

#define UNSIGNED_CHAR SB(UNSIGNED_CHAR_P)

#define TOKEN_CONVERT D(TOKEN_CONVERT_P)

#define TOKEN_TYPE_WORD W(TOKEN_TYPE_P)

/* a character constant after its opening quote: one character gives token 65h, its value
   sign- or zero-extended as plain char is (-K); two give an int constant (32h) holding both
   bytes; more is an error.  The value goes through TOKEN_CONVERT with type TK_INT. */
i16 LEX_CHARACTER(void)
{
    u8 bytes[2] = {0, 0};
    i16 c, count = 0;
    while ((c = DECODE_ESCAPE_CHAR(39)) != -1) {
        if (count < 2)
            bytes[count] = (u8)c;
        count++;
    }
    if (count > 2)
        REPORT_ERROR(MSG_CHARACTER_CONSTANT_TOO);
    /* 1.01: the bytes in a long, cut to an int unless KIND_SIZE_TABLE[20] is 4 */
    i32 value = (i32)(bytes[0] | bytes[1] << 8);
    if (count == 1) {
        TOKEN_TYPE_WORD = 101;
        value = UNSIGNED_CHAR != 0 ? (u8)value : (i8)value;
    }
    if (KIND_SIZE_TABLE_AT(20) != 4)
        value = (i16)value;
    TOKEN_CONST_VALUE = CALL_FAR(TOKEN_CONVERT, A32(value), A16(5));
    TOKEN_AUX = 5;
    return count == 1 ? 101 : 50;
}

#define OPTION_FLAGS SB(OPTION_FLAGS_P)

/* the predefined macro names: 0 for any other name, 1 for __STDC__ (strict ANSI only) or
   __cplusplus (C++ only, OPTION_FLAGS bit 0), 2 __FILE__, 3 __LINE__, 4 __DATE__, 5
   __TIME__.  Also used by #define and #undef to refuse redefining them. */
i16 NAME_VALIDATE(farptr text)
{
    if (SB(text) != 95 || SB(fp_add(text, 1)) != 95)
        return 0;
    text = fp_add(text, 2);
    if (COMPARE_NAME(text, PRED_NAME_1_P) == 0 && LANGUAGE_MODE != 0)    /* 1.01: any mode but 0 (2.0: ANSI only) */
        return 1;
    if (COMPARE_NAME(text, PRED_NAME_2_P) == 0 && (OPTION_FLAGS & 1))
        return 1;
    if (COMPARE_NAME(text, PRED_NAME_3_P) == 0)
        return 2;
    if (COMPARE_NAME(text, PRED_NAME_4_P) == 0)
        return 3;
    if (COMPARE_NAME(text, PRED_NAME_5_P) == 0)
        return 4;
    if (COMPARE_NAME(text, PRED_NAME_6_P) == 0)
        return 5;
    return 0;
}

#define LITERAL_CHAR_EMIT_PTR D(LITERAL_CHAR_EMIT_PTR_P)

#define MACRO_EXPANSION_DEPTH W(MACRO_EXPANSION_DEPTH_P)

#define TOKEN_END FP_OFF(TOKEN_LIMIT_P)              /* &TOKEN_LIMIT */

#define TOKEN_PREV SB(DS(TOKEN_PTR - 1))             /* TOKEN_PTR[-1] */

/* read one macro argument (up to ',' or ')' at depth 0): its raw text goes to TOKEN_POOL
   (the offset to *offset); a copy in POOL_F is pushed as input and lexed again with macros
   expanded, which leaves the expanded text in the token buffer where the argument started.
   Returns the character that ended it, or 26 at the end of input or an unterminated
   string. */
i16 READ_MACRO_ARGUMENT(farptr offset)
{
    i16 c;
    u16 saved_ptr = TOKEN_PTR, start = TOKEN_PTR;
    B(DS(TOKEN_PTR)) = 0;
    i16 depth = 0;
    for (;;) {
        switch (c = getbyte()) {
        case ')':
            depth--;
            if (depth < 0)
                goto done;
            SCAN_EMIT_FAR((i8)c);
            break;
        case ',':
            if (depth == 0)
                goto done;
            SCAN_EMIT_FAR((i8)c);
            break;
        case '(':
            depth++;
            SCAN_EMIT_FAR((i8)c);
            break;
        case '/':
            if (getbyte() != '*') {
                INPUT_INDEX--;
                SCAN_EMIT_FAR((i8)c);
                break;
            }
            COMMENT_BLOCK();
            if (!(TOKEN_PTR > start && TOKEN_PREV == ' '))
                SCAN_EMIT_FAR(' ');
            continue;
        case '\\':
            c = getbyte();
            if (c == 13 || c == 10) {
                LEX_NEWLINE((i8)c);
                if (!(TOKEN_PTR > start && TOKEN_PREV == ' '))
                    SCAN_EMIT_FAR(' ');
                continue;
            }
            INPUT_INDEX--;
            SCAN_EMIT_FAR('\\');
            break;
        case '"':
        case '\'':
            if (COPY_STRING_LITERAL((i8)c, LITERAL_CHAR_EMIT_PTR, 1))
                continue;
            SCAN_EMIT_FAR((i8)c);
            return 26;
        case 10:
        case 13:
            LEX_NEWLINE((i8)c);
            /* fall through */
        case 9:
        case ' ':
            if (!(TOKEN_PTR > start && TOKEN_PREV == ' '))
                SCAN_EMIT_FAR(' ');
            continue;
        case 0xFB:
        case 0xFC:
            SCAN_WRITE((i8)c);
            break;
        case 26:
            goto done;
        case 0xFF:
            c = getbyte();
            /* fall through */
        default:
            if (MACRO_MARK_FC_PENDING) {
                SCAN_WRITE((i8)0xFC);
                MACRO_MARK_FC_PENDING = 0;
            }
            if (BASE_CLASS(c) == -10) {
                LEX_WHITESPACE((i8)c);
                u16 symbol = BCC_SYMBOL_CREATE(DS(TOKEN_PTR), 0);
                if (HLINK_W(symbol, HLINK_MACRO) == 0 && NAME_VALIDATE(DS(TOKEN_PTR)) == 0 &&
                    TOKEN_PTR < TOKEN_END) {
                    RTL_MEMMOVE(DS(TOKEN_PTR + 1), DS(TOKEN_PTR), STRING_LENGTH(DS(TOKEN_PTR)) + 1);
                    B(DS(TOKEN_PTR)) = 0xFC;
                }
                TOKEN_PTR += STRING_LENGTH(DS(TOKEN_PTR));
                continue;
            }
            SCAN_EMIT_FAR((i8)c);
            break;
        }
    }
done:
    while (SB(DS(start)) == ' ')
        start++;
    while (TOKEN_PTR > start) {
        if (TOKEN_PREV == ' ')
            TOKEN_PREV = 0;
        else
            break;
        TOKEN_PTR--;
    }
    SCAN_EMIT_FAR(26);
    u16 raw = POOL_ALLOC(TOKEN_POOL_P, STRING_LENGTH(DS(start)) + 1);
    W(offset) = raw;
    STRING_COPY(MK_FP(TOKEN_POOL, W(offset)), DS(start));
    u16 saved_unit = POOL_F_UNIT;
    u16 length = STRING_LENGTH(DS(start)) + 1;
    length += length & 1;
    u16 expansion = POOL_ALLOC(POOL_F_P, length);
    STRING_COPY(MK_FP(POOL_F, expansion + MACDEF_TEXT), DS(start));
    MACRO_EXPANSION_DEPTH++;
    PUSH_MACRO_EXPANSION(0, 0, expansion);
    u16 saved_class = CHAR_CLASS_PTR;
    CHAR_CLASS_PTR = FP_OFF(LEX_READ_MODE1_CLASSES_P) + 1;
    TOKEN_PTR = saved_ptr;
    B(DS(TOKEN_PTR)) = 0;
    for (;;) {
        i16 t = LEX_NEXT_TOKEN();
        if (t == 8)
            break;
        if (t != 49)
            continue;
        if (MACRO_NAME_UNEXPANDED) {    /* 1.01: no room test here (2.0: TOKEN_PTR < &TOKEN_LIMIT) */
            RTL_MEMMOVE(DS(TOKEN_PTR + 1), DS(TOKEN_PTR), STRING_LENGTH(DS(TOKEN_PTR)) + 1);
            B(DS(TOKEN_PTR)) = 0xFC;
            TOKEN_PTR++;
        }
        TOKEN_PTR += STRING_LENGTH(DS(TOKEN_PTR));
    }
    if (TOKEN_PTR >= TOKEN_END)
        REPORT_ERROR(MSG_MACRO_EXPANSION_TOO);
    CHAR_CLASS_PTR = saved_class;
    /* 1.01: the text is not ended with a 0 here */
    TOKEN_PTR = saved_ptr;
    (void)getbyte();
    INPUT_INDEX--;
    MACRO_MARK_FC_PENDING = 0;
    POOL_F_USED = 0;
    POOL_F_UNIT = saved_unit;
    return c;
}

/* ---- stage 10c part 6: COLLECT_MACRO_ARGUMENTS, written from 1.01's source ---- */

static u16 skip_blanks_101(u16 text)
{
    while (SB(DS(text)) == ' ' || SB(DS(text)) == '\t')
        text++;
    return text;
}

/* 1 if the expansion was pushed, 0 if a function-like macro name was not followed by '('
   (an ordinary identifier then).  The definition (HLINK_MACRO) starts with its parameter
   count, 0xFF for an object-like macro.  Each argument goes to POOL_A as a word (the
   TOKEN_POOL offset of its raw text, for # and ##) and its expanded text; a wrong number
   of arguments is reported but the expansion goes ahead.  READ_MACRO_ARGUMENT returns 26
   when the input ended inside the list.  1.01: no look for ')' first: the first argument
   is read at once, and an empty one before ')' means no arguments */
i16 COLLECT_MACRO_ARGUMENTS(void)
{
    u16 symbol = CURRENT_SYMBOL;
    u16 token = HLINK_W(symbol, HLINK_MACRO);
    i16 count = BCC_INPUT_BYTE(token);
    i8 c;
    if (count == 0xFF) {
        MACRO_EXPANSION_DEPTH++;
        PUSH_MACRO_EXPANSION(symbol, 0, token);
        return 1;
    }
    do
        c = (i8)SCAN_NEXT(32);
    while (MACRO_MODE == 0 && (c == 10 || c == 13));
    if (c != '(') {
        INPUT_INDEX--;
        return 0;
    }
    u16 text = TOKEN_PTR;
    MACRO_EXPANSION_DEPTH++;
    /* the original frame from BP-10h: text_offset at 2 */
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x10);
    farptr text_offset = fp_add(v, 2);
    i16 result = 1;
    c = (i8)READ_MACRO_ARGUMENT(text_offset);
    if (c == 26)
        goto done;
    text = skip_blanks_101(text);
    if (SB(DS(text)) == 0 && c == ')') {
        if (count != 0)
            LEX_ERROR(symbol);
        PUSH_MACRO_EXPANSION(symbol, 0, token);
        goto done;
    }
    u16 first = POOL_ALLOC(POOL_A_P, 0);
    for (;;) {
        u16 end = text + STRING_LENGTH(DS(text)) - 1;
        while ((i16)(end - text) >= 0 && SB(DS(end)) == ' ')
            end--;
        B(DS(end + 1)) = 0;
        if (count == 0) {
            LEX_ERROR(symbol);
            MACRO_EXPANSION_DEPTH--;
            goto done;
        }
        u16 entry = POOL_ALLOC(POOL_A_P, STRING_LENGTH(DS(text)) + 3);
        u16 unit_mark = POOL_A_UNIT;
        W(MK_FP(POOL_A, entry)) = W(text_offset);
        STRING_COPY(MK_FP(POOL_A, entry + 2), DS(text));
        count--;
        if (c != ',')
            break;
        text = TOKEN_PTR;
        c = (i8)READ_MACRO_ARGUMENT(text_offset);
        if (c == 26) {
            POOL_A_USED = 0;
            POOL_A_UNIT = first;
            goto done;
        }
        text = skip_blanks_101(text);
        POOL_A_USED = 0;
        POOL_A_UNIT = unit_mark;
    }
    if (count != 0)
        LEX_ERROR(symbol);
    PUSH_MACRO_EXPANSION(symbol, first, token);
done:
    scratch_release(mark);
    return result;
}
