/* asmstmt.c: from tc101/tcc/src/parser/ASMSTMT.C (overlay ovr114): the asm statement ("asm mov
   ax,1" or "asm { ... }"), used by both front ends.  The parser calls PARSE_ASM_STATEMENT with
   the asm keyword as current token.  Assembly text is not tokenised as C: this file reads the
   characters straight from the input buffer with its own scanner SCAN_ASM_TOKEN, which knows
   mnemonics and register names from ASM_KEYWORD_TABLE (245 sorted four-byte entries: near
   name, token, flags; found by binary search).  Each statement is rebuilt as text in
   ASM_STATEMENT_BUFFER (BCC_LEX_SPECIAL appends a character; ASM_STATEMENT_CURSOR, a far
   pointer, is the end) and then stored: inside a function as an asm block in the function's
   code (NEW_ASM_STATEMENT_BLOCK), at file level written at once to the data segment through
   EMIT_ASM_STATEMENT.  C names in operands go to ASM_IDENTIFIER_HOOK and member selections
   ('.') to ASM_TOKEN_2F_HOOK, both set by the front end; a register name marks that register
   used (CODEGEN_USED_REG_MASK).  The token codes are the asm scanner's own (5 '{', 6 '}', 7
   ';', 31h name, 32h number, 7Ch end of line, 74h to 80h classes of keywords from the table,
   7Bh any other character).  In C (CPP_MODE clear) some problems are only warnings.

   Carried from bc20/port/src/parser/asmstmt.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_LEX_SKIP, BCC_NAME_COMPARE (the source the same); BCC_LEX_ADVANCE
   (the source the same but for names and constants); the file's other functions are not
   translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_LEX_SPECIAL (the source the same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   SCAN_ASM_OPERANDS (the same but for names and constants).

   1.01: a pseudo-register entry is 8 bytes (2.0: 7); the assembler's tokens one lower.

   Stage 10c part 5 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   BCC_NODE_ERROR, BCC_PARSE_DIAGNOSTIC (the source the same).

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it: SCAN_ASM_TOKEN,
   BCC_LEX_TOKEN, PARSE_ASM_STATEMENT (1.01's differences in the comment above each).

   Stage 10c part 9 writes from 1.01's source, bc20/port's C read beside it:
   PARSE_ASM_MNEMONIC. */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "msg.h"
#include "protos.h"
#include "variadic.h"
#include "calls.h"
#include "fields.h"
#include "token.h"
#include "kind.h"
#include "exprop.h"
#undef ASM_STATEMENT_CURSOR
#define TOKEN_TEXT FP_OFF(TOKEN_TEXT_BUFFER_P)

static i16 getbyte(void)
{
    return INPUT_INDEX >= INPUT_LIMIT ? INPUT_REFILL() : B(MK_FP(W(DSPTR(INPUT_BUFFER)), INPUT_INDEX++));
}

/* the comparison for the binary search of ASM_KEYWORD_TABLE: entry points at a table entry
   whose first word is the keyword's text */
i16 BCC_NAME_COMPARE(farptr name, farptr entry)
{
    return STRING_COMPARE(name, DSPTR(W(entry)));
}

/* appends the current asm token's text (TOKEN_TEXT_BUFFER) to the statement */
void BCC_LEX_ADVANCE(void)
{
    for (u16 cursor = TOKEN_TEXT; SB(DSPTR(cursor)); cursor++)
        BCC_LEX_SPECIAL(SB(DSPTR(cursor)));
}

/* skips the rest of an asm statement: up to a line end or ';' (consumed), stepping over
   quoted text and comments */
void BCC_LEX_SKIP(void)
{
    for (;;) {
        u16 ch = getbyte();
        if (ch == 13)
            return;
        if (ch == 10)
            return;
        if (ch == ';')
            return;
        if (ch == '\'') {
            do
                ch = getbyte();
            while (ch != '\'');
        } else if (ch == '/') {
            ch = getbyte();
            if (ch == '*')
                COMMENT_BLOCK();
            else if (ch == '/')
                COMMENT_LINE();
            else
                --INPUT_INDEX;
        }
    }
}

#define ASM_STATEMENT_CURSOR D(ASM_STATEMENT_CURSOR_P)         /* char far * */

/* one character onto ASM_STATEMENT_BUFFER (at most 1E0h characters).  Overflow is
   reported when the closing 0 is appended */
void BCC_LEX_SPECIAL(i8 value)
{
    if (FP_OFF(ASM_STATEMENT_CURSOR) < (u16)(FP_OFF(ASM_STATEMENT_BUFFER_P) + 0x1E0)) {
        farptr cursor = ASM_STATEMENT_CURSOR;
        SB(cursor) = value;
        ASM_STATEMENT_CURSOR = fp_add(cursor, 1);
    } else if (value == 0)
        BCC_NODE_ERROR(MSG_ASSEMBLER_STATEMENT);
}

/* copies operands to the statement text up to its end.  1 if it ended at '}' (the end of
   an asm block), 0 at a line end or ';'.  A register name (token 7Ah) is looked up as
   "_XX" in PSEUDO_REGISTER_TABLE (seven-byte entries: near name, register number word,
   type, two spare bytes) to mark the register used */
i16 SCAN_ASM_OPERANDS(void)
{
    for (;;) {
        switch (SCAN_ASM_TOKEN()) {
        case TOK_ASM_EOL:
            return 0;
        case 6:
            return 1;
        case 7:
            return 0;
        case 0x32:
            BCC_LEX_ADVANCE();
            continue;
        case TOK_ASM_REGISTER: {
            u16 mark = scratch_mark();
            farptr name = scratch_alloc(4);
            B(name) = 0x5F;
            B(fp_add(name, 1)) = (u8)RTL_TOUPPER(TOKEN_TEXT_BUFFER_AT(0));
            B(fp_add(name, 2)) = (u8)RTL_TOUPPER(TOKEN_TEXT_BUFFER_AT(1));
            B(fp_add(name, 3)) = 0;
            /* 1.01: a pseudo-register entry is 8 bytes (2.0: 7) */
            for (farptr entry = PSEUDO_REGISTER_TABLE_P; W(entry); entry = fp_add(entry, 8)) {
                if (COMPARE_NAME(DSPTR(W(entry)), name) == 0) {
                    CODEGEN_USED_REG_MASK |= (u16)(1u << (W(fp_add(entry, 2)) & 31));
                    break;
                }
            }
            scratch_release(mark);
            BCC_LEX_ADVANCE();
            continue;
        }
        case TOK_ASM_SIZE:
            BCC_LEX_ADVANCE();
            SCAN_ASM_TOKEN();
            BCC_LEX_ADVANCE();
            continue;
        case 0x31:
            CALL_FAR0(ASM_IDENTIFIER_HOOK);
            /* fall through */
        case 0x74: case TOK_ASM_REP: case TOK_ASM_STRING_OP: case TOK_ASM_JUMP:
        case TOK_ASM_LOCK: case TOK_ASM_FAR: case TOK_ASM_NEAR: case TOK_ASM_SHORT:
            BCC_LEX_ADVANCE();
            continue;
        case 0x2F: {
            i16 result = (i16)CALL_FAR0(ASM_TOKEN_2F_HOOK);
            if (!result)
                return 0;
            if (result == 1)
                BCC_LEX_ADVANCE();
            continue;
        }
        default:
            BCC_LEX_ADVANCE();
            continue;
        }
    }
}

/* ---- stage 10c part 5 ---- */

/* error, at the current token in C++ */
void BCC_NODE_ERROR(u16 error)
{
    if (CPP_MODE != 0)
        REPORT_CURRENT_TOKEN((i16)error);
    else
        REPORT_ERROR((i16)error);
}

/* error as an error in C++ and as a warning in C */
void BCC_PARSE_DIAGNOSTIC(u16 error)
{
    if (CPP_MODE)
        REPORT_CURRENT_TOKEN((i16)error);
    else
        REPORT_WARNING(error);
}

/* ---- stage 10c part 6 ---- */

#define NAME_LIMIT SB(NAME_LIMIT_P)

/* one assembler token into TOKEN_TEXT_BUFFER; returns its code.  Blanks are copied to the
   statement as a separator, comments skipped.  A name is first offered to
   CLASSIFY_IDENTIFIER, so macros expand inside asm (an expansion is rescanned); a mnemonic
   or register gives its table token and leaves its flags in ASM_MNEMONIC_FLAGS.  Numbers
   keep their assembler form; a C hex number 0x.. gets a trailing 'H'.  A character
   constant 'x' is a number.  1.01: the table has 243 entries (2.0 245), end of line is
   TOK_ASM_EOL (7Bh) and any other character TOK_ASM_OTHER (7Ah), one lower than 2.0's */
i16 SCAN_ASM_TOKEN(void)
{
    i16 value, next, hex;
restart:
    TOKEN_PTR = TOKEN_TEXT;
    value = getbyte();
dispatch:
    SCAN_EMIT_FAR((i8)value);
    hex = 0;
    switch (value) {
    case 0xFB:
        goto restart;
    case 9:
    case ' ':
        BCC_LEX_SPECIAL((i8)value);
        goto restart;
    case '{':
        return TOK_LBRACE;
    case '}':
        return TOK_RBRACE;
    case '/':
        next = getbyte();
        if (next == '*') {
            COMMENT_BLOCK();
            TOKEN_PTR = TOKEN_TEXT;
            goto restart;
        }
        if (next == '/') {
            COMMENT_LINE();
            TOKEN_PTR = TOKEN_TEXT;
            goto restart;
        }
        --INPUT_INDEX;
        break;
    case '$': case '@': case '_':
    case 'A': case 'B': case 'C': case 'D': case 'E': case 'F': case 'G': case 'H': case 'I':
    case 'J': case 'K': case 'L': case 'M': case 'N': case 'O': case 'P': case 'Q': case 'R':
    case 'S': case 'T': case 'U': case 'V': case 'W': case 'X': case 'Y': case 'Z':
    case 'a': case 'b': case 'c': case 'd': case 'e': case 'f': case 'g': case 'h': case 'i':
    case 'j': case 'k': case 'l': case 'm': case 'n': case 'o': case 'p': case 'q': case 'r':
    case 's': case 't': case 'u': case 'v': case 'w': case 'x': case 'y': case 'z': {
        TOKEN_PTR = TOKEN_TEXT;
        LEX_IDENTIFIER(value);
        TOKEN_TEXT_BUFFER_AT(NAME_LIMIT) = 0;
        if ((value = CLASSIFY_IDENTIFIER()) != -2 && value != -1)
            goto dispatch;
        farptr entry = BCC_BINARY_SEARCH(TOKEN_TEXT_BUFFER_P, ASM_KEYWORD_TABLE_P, 243, 4, ASM_KEYWORD_COMPARE_FUNC);
        if (entry) {
            ASM_MNEMONIC_FLAGS = B(fp_add(entry, 3));
            return B(fp_add(entry, 2));
        }
        return TOK_IDENT;
    }
    case '0':
        value = getbyte();
        if (value == 'x' || value == 'X')
            hex = 1;
        else
            --INPUT_INDEX;
        /* fall through */
    case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
        for (;;) {
            value = getbyte();
            if (!(CTYPE(value) & 0x12))
                break;
            SCAN_EMIT_FAR((i8)value);
        }
        if (value == '.' || value == 'h' || value == 'H')
            SCAN_EMIT_FAR((i8)value);
        else
            --INPUT_INDEX;
        if (hex)
            SCAN_EMIT_FAR('H');
        return TOK_INT_CONST;
    case ';':
        return TOK_SEMICOLON;
    case 10:
    case 13:
    case 26:
        --INPUT_INDEX;
        return TOK_ASM_EOL;
    case '(':
        return TOK_LPAREN;
    case '.':
        return TOK_DOT;
    case '\'':
        do {
            value = getbyte();
            SCAN_EMIT_FAR((i8)value);
        } while (value != '\'');
        return TOK_INT_CONST;
    }
    return TOK_ASM_OTHER;
}

/* the first token of a statement: end of line, '{' and '}' as they are; otherwise 1 for an
   instruction needing no further check, 2 for a jump (its operand PARSE_ASM_MNEMONIC
   checks), 3 for anything unknown, 4 for a '.' directive.  A lock prefix is copied first.
   1.01: no call class (2.0's token 75h, which marked the registers of mask 1055h used);
   the asm tokens one lower */
i16 BCC_LEX_TOKEN(void)
{
    i8 separator = 9;
    i16 token = SCAN_ASM_TOKEN();
    if (token == TOK_ASM_EOL || token == TOK_LBRACE || token == TOK_RBRACE)
        return token;
    if (token == TOK_ASM_LOCK) {
        BCC_LEX_SPECIAL(separator);
        BCC_LEX_ADVANCE();
        token = SCAN_ASM_TOKEN();
        separator = 0x20;
    }
    if (token == TOK_ASM_MNEMONIC || token == TOK_ASM_STRING_OP) {
        BCC_LEX_SPECIAL(separator);
        goto return_one;
    }
    if (token == TOK_ASM_JUMP) {
        BCC_LEX_SPECIAL(separator);
        BCC_LEX_ADVANCE();
        return 2;
    }
    if (token == TOK_ASM_REP) {
        BCC_LEX_SPECIAL(separator);
        BCC_LEX_ADVANCE();
        token = SCAN_ASM_TOKEN();
        if (token != TOK_ASM_STRING_OP)
            goto return_three;
return_one:
        BCC_LEX_ADVANCE();
        return 1;
    }
    if (token == TOK_DOT) {
        BCC_LEX_SPECIAL(separator);
        BCC_LEX_ADVANCE();
        return 4;
    }
    BCC_LEX_SPECIAL(separator);
return_three:
    BCC_LEX_ADVANCE();
    return 3;
}

/* ---- stage 10c part 6: PARSE_ASM_STATEMENT, written from 1.01's source ---- */

#define COMPILER_MODE_101 B(COMPILER_MODE_P)
#define OPTION_OBJECT_NAME_101 D(OPTION_OBJECT_NAME_P)
#define ASM_OUTPUT_PATH_101 W(ASM_OUTPUT_PATH_P)
#define STRING_POOL_SEG_101 W(STRING_POOL_SEG_P)
#define TOKEN_TYPE W(TOKEN_TYPE_P)
#define TOKEN_POSITION D(TOKEN_POSITION_P)

/* an asm statement (the keyword read): the line, or a braced block of lines (phase 1), each
   lexed by BCC_LEX_TOKEN and parsed into ASM_STATEMENT_BUFFER, then appended to the
   function's code as an asm block, or, outside a function, written to the data segment.
   1.01: without -B (COMPILER_MODE 0) the compile is restarted through the assembler (a
   long jump with code 3, the object name taken from ASM_OUTPUT_PATH when it is blank); the
   end-of-line token is 7Bh; the text outside a function is written by BCC_OUTPUT_STRING */
void PARSE_ASM_STATEMENT(void)
{
    i16 phase, result;
    u16 valid, parsed, value;
    if (!COMPILER_MODE_101) {
        if (FP_SEG(OPTION_OBJECT_NAME_101) | FP_OFF(OPTION_OBJECT_NAME_101))
            if (SB(OPTION_OBJECT_NAME_101) == ' ')
                OPTION_OBJECT_NAME_101 = MK_FP(STRING_POOL_SEG_101, ASM_OUTPUT_PATH_101);
        BCC_PARSE_DIAGNOSTIC(MSG_RESTARTING_ASSEMBLY);
        C45_LONGJUMP(ERROR_JUMP_BUFFER_P, 3);
    }
    TOKEN_TYPE = TOK_NONE;
    phase = 0;
    ASM_STATEMENT_FLAG = 1;
    MACRO_MODE = 1;
outer:
    valid = 1;
restart:
    parsed = 0;
    result = 0;
    ASM_STATEMENT_CURSOR = ASM_STATEMENT_BUFFER_P;
    switch (BCC_LEX_TOKEN()) {
    case 1:
        BCC_LEX_SPECIAL(9);
        /* fall through */
    case 4:
        parsed = 1;
        goto expression;
    case 2:
        parsed = PARSE_ASM_MNEMONIC();
        if (parsed)
            result = SCAN_ASM_OPERANDS();
        break;
    case 6:
        TOKEN_PTR = TOKEN_TEXT;
        result = 1;
        break;
    case 5:
        TOKEN_PTR = TOKEN_TEXT;
        if (!phase) {
            phase = 1;
            goto restart;
        }
        BCC_NODE_ERROR(MSG_INLINE_ASSEMBLY_NOT);
        goto restart;
    case TOK_ASM_EOL:
        if (phase == 1) {
            value = getbyte();
            if (value == 0x1A) {
                REPORT_ERROR(MSG_COMPOUND_STATEMENT);
                phase = 0;
                break;
            }
            LEX_HASH((i8)value);
            TOKEN_LINE = CURRENT_LINE;
            TOKEN_LENGTH = (u16)INPUT_POSITION() - (u16)TOKEN_POSITION + 1;
            TOKEN_FILE_NODE = LEX_FILE_SERIAL_NODE;
            ASM_STATEMENT_CURSOR = ASM_STATEMENT_BUFFER_P;
            TOKEN_PTR = TOKEN_TEXT;
            goto restart;
        }
        /* fall through */
    case 3:
        BCC_PARSE_DIAGNOSTIC(MSG_UNKNOWN_ASSEMBLER);
        valid = 0;
        parsed = 1;
        BCC_LEX_SPECIAL(9);
expression:
        result = SCAN_ASM_OPERANDS();
    }
    TOKEN_PTR = TOKEN_TEXT;
    if (!phase)
        phase = 2;
    if (parsed) {
        BCC_LEX_SPECIAL(0);
        if (NO_ERRORS_YET) {
            if (CURRENT_SCOPE != GLOBAL_SCOPE) {
                u16 chain = BCC_PARSE_BUFFER;           /* pascal: read before the call */
                u16 block = NEW_ASM_STATEMENT_BLOCK(FP_SEG(ASM_STATEMENT_BUFFER_P), FP_OFF(ASM_STATEMENT_BUFFER_P),
                                                    valid, TOKEN_FILE_NODE, TOKEN_LINE);
                APPEND_BLOCK_CHAIN(chain, block, LOOP_NEST_FACTOR);
            } else {
                CALL_FAR(STREAM_HOOK, A16(DATA_SEGMENT_ID));
                BCC_OUTPUT_STRING(ASM_STATEMENT_BUFFER_P);
                BCC_OUTPUT_STRING(STR_CRLF_2_P);
            }
        }
    }
    if (result) {
        if (phase != 1)
            BCC_NODE_ERROR(MSG_INLINE_ASSEMBLY_NOT);
    } else if (phase == 1)
        goto outer;
    MACRO_MODE = 0;
}

/* ---- stage 10c part 9, from 1.01's source (carry.tsv: absent) ---- */

/* reads a jump's mnemonic operand prefix ("short", "near ptr" and "far ptr" add 100h, 200h
   and 400h to ASM_MNEMONIC_FLAGS).  Inside a function, when the next token is a name or a
   keyword class listed, the instruction goes to ASM_INSTRUCTION_HOOK (jumps to C labels)
   and 0 is returned; otherwise the token is copied to the statement and 1 returned.
   1.01: a static near function; no call class in the list; the asm tokens one lower */
i16 PARSE_ASM_MNEMONIC(void)
{
    u16 flags = ASM_MNEMONIC_FLAGS;
    i16 token;
    BCC_LEX_SPECIAL(9);
    switch (token = SCAN_ASM_TOKEN()) {
    case TOK_ASM_SHORT:
        flags |= 0x100;
        BCC_LEX_ADVANCE();
        token = SCAN_ASM_TOKEN();
        break;
    case TOK_ASM_NEAR:
        if ((token = SCAN_ASM_TOKEN()) != TOK_ASM_PTR) {
            BCC_LEX_ADVANCE();
            break;
        }
        flags |= 0x200;
        BCC_LEX_ADVANCE();
        token = SCAN_ASM_TOKEN();
        break;
    case TOK_ASM_FAR:
        if ((token = SCAN_ASM_TOKEN()) != TOK_ASM_PTR) {
            BCC_LEX_ADVANCE();
            break;
        }
        flags |= 0x400;
        BCC_LEX_ADVANCE();
        token = SCAN_ASM_TOKEN();
        break;
    }
    switch (token) {
    case TOK_IDENT: case TOK_ASM_MNEMONIC: case TOK_ASM_REP: case TOK_ASM_STRING_OP: case TOK_ASM_JUMP:
    case TOK_ASM_OTHER: case TOK_ASM_EOL: case TOK_ASM_LOCK: case TOK_ASM_FAR: case TOK_ASM_NEAR: case TOK_ASM_SHORT:
        if (CURRENT_SCOPE != GLOBAL_SCOPE) {
            CALL_FAR(ASM_INSTRUCTION_HOOK, A16(flags));
            if (SCAN_ASM_OPERANDS())
                --INPUT_INDEX;
            return 0;
        }
    }
    BCC_LEX_ADVANCE();
    return 1;
}
