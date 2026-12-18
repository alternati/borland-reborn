/* options.c: from tc101/tcc/src/driver/OPTIONS.C (overlay ovr100): the command-line option
   machinery and the per-file compile entry.  Options: APPLY_OPTION is called for every option
   word (without its '-') from the configuration file and the command line.  It walks
   COMMAND_OPTION_TABLE, a table of 8-byte Option rows (letter, level, near handler, near
   variable, value) kept in the data segment; every row whose letter matches the first
   character and whose level allows the current SESSION_PHASE calls its handler with the rest
   of the word.  Handlers: on/off flags (HANDLE_FLAG_OPTION and its negated twin), fixed
   values, numbers, strings, warning switches (-w), name lists (-T for TASM), -P (C++ and the
   default extension), -l (linker switches), -D/-U macros, -I/-L directories, and
   EMS/extended-memory limits.  A row with HANDLE_SUBTABLE_OPTION points to a second table for
   two-letter options.  The option bytes most rows change lie in OPTION_BLOCK (90h bytes);
   "-x." keeps one of them past the end of the compile (in SAVED_OPTION_BLOCK) and is allowed
   only inside a compile, probably for #pragma option.  The handlers are near code in this
   module, called through the rows.  Compile: COMPILE_ONE_FILE compiles one .c/.cpp file with
   setjmp-style error recovery (C45_SETJUMP on ERROR_JUMP_BUFFER).  Fatal errors and the error
   limit long-jump back with code 2.  Code 3 (MODE_FALLBACK(3), raised when inline assembly or
   a precompiled header needs it) restarts the compile writing assembly and running TASM.
   Options changed during a compile are undone afterwards by copying SAVED_OPTION_BLOCK back.
   Also here: the list of source file names of a compile (RECORD_SOURCE_NAME), the -D macro
   list (ADD/REMOVE_COMMAND_LINE_MACRO, DEFINE_COMMAND_LINE_MACROS) and the include-file search
   (OPEN_INCLUDE_FILE).

   Carried from bc20/port/src/driver/options.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): BCC_SET_OPTION_LIBRARY_PATH, DISPATCH_OPTION_TABLE, IGNORE_OPTION,
   MODE_FALLBACK, SET_OPTION_VALUE, UNDEFINE_MACRO_OPTION (the source the same); the file's
   other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   HANDLE_WARNING_OPTION, ADD_COMMAND_LINE_MACRO, ADD_NAME_LIST_OPTION, BCC_ADD_PATHS,
   BCC_COPY_PATH, BCC_REVERSE_PATHS, BCC_SET_OPTION_INCLUDE, DEFINE_COMMAND_LINE_MACROS,
   DEFINE_MACROS_OPTION, HANDLE_FLAG_OPTION, OPEN_INCLUDE_FILE, REMOVE_COMMAND_LINE_MACRO,
   SET_BYTE_NUMBER_OPTION (the source the same).

   1.01: bc20/port named BCC's DS offsets for ARGUMENT_LIST_TAIL, DEFINE_LIST_TAIL,
   DEFINE_LIST_HEAD and INCLUDE_DIR_LIST; they are TCC's (2252, 7C94, 7C98, 7C9C:
   ../tcc/symbols.tsv and DGROUP.ASM).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   RESET_WARNINGS_TO_DEFAULT, SAVE_WARNINGS_AS_DEFAULT (the same but for names and
   constants); RESTORE_OPTION_DEFAULT (the source the same).

   1.01: 59 warning switches (2.0: 60). */
#include "port.h"
#include "data.h"
#include "pool.h"
#include "protos.h"
#include "setjump.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#undef INCLUDE_OPTION_TEXT_PTR
#define SESSION_PHASE SW(SESSION_PHASE_P)

/* an option row (a DS offset): letter, level, near handler, near variable, value */
#define ROW_LETTER(o) SB(DSPTR(o))
#define ROW_LEVEL(o) SB(DSPTR((o) + 1))
#define ROW_HANDLER(o) W(DSPTR((o) + 2))
#define ROW_VARIABLE(o) W(DSPTR((o) + 4))
#define ROW_VALUE(o) W(DSPTR((o) + 6))
#define VARIABLE_BYTE(o) SB(DSPTR(ROW_VARIABLE(o)))

/* abandons the current compile: long-jumps to COMPILE_ONE_FILE with code mode (3 to
   restart the compile through the assembler) */
void MODE_FALLBACK(u16 mode)
{
    C45_LONGJUMP(ERROR_JUMP_BUFFER_P, (i16)mode);
}

/* runs every row of the table option whose letter is argument[0] and whose level is at
   least SESSION_PHASE (so options with a low level are refused inside a compile).  Returns
   0 as soon as a handler refuses, else 1 if any row matched, 0 if none did */
i16 DISPATCH_OPTION_TABLE(u16 option, farptr argument)
{
    i16 found = 0;
    for (; ROW_HANDLER(option) != 0; option += 8)
        if (ROW_LETTER(option) == SB(argument) && ROW_LEVEL(option) >= SESSION_PHASE) {
            if (!(i16)CALL_NEAR("OPTIONS", ROW_HANDLER(option), A16(option), A32(fp_add(argument, 1))))
                return 0;
            found = 1;
        }
    return found;
}

/* stores the row's fixed value into its byte variable (for example a memory model) */
i16 SET_OPTION_VALUE(u16 option, farptr argument)
{
    (void)argument;
    VARIABLE_BYTE(option) = (i8)ROW_VALUE(option);
    return 1;
}

i16 IGNORE_OPTION(u16 option, farptr argument)
{
    (void)option;
    (void)argument;
    return 1;
}

/* -Uname: removes name from the -D list */
i16 UNDEFINE_MACRO_OPTION(u16 option, farptr argument)
{
    (void)option;
    REMOVE_COMMAND_LINE_MACRO(argument);
    return 1;
}

/* -L dirs: adds the directories to SEARCH_LIST, used by FIND_FILE */
i16 BCC_SET_OPTION_LIBRARY_PATH(u16 option, farptr argument)
{
    (void)option;
    BCC_ADD_PATHS(argument, SEARCH_LIST_P);
    return 1;
}


/* -w options: "-w" / "-w-" turn all warnings on or off; "-wxxx" / "-w-xxx" one warning by
   its 3-letter code; "-w." (inside a compile) all warnings back to their defaults and
   "-w.xxx" one warning back to its default */
i16 HANDLE_WARNING_OPTION(u16 option, farptr argument)
{
    (void)option;
    i8 first = SB(argument);
    i16 value = 0;
    if (SB(argument) == '-')
        argument = fp_add(argument, 1);
    else if (SB(argument) == '.') {
        if (SESSION_PHASE == 0)
            return 0;
        argument = fp_add(argument, 1);
    } else {
        if (SB(argument) == '+')
            argument = fp_add(argument, 1);
        value = 1;
    }
    farptr entry = WARNING_SWITCH_TABLE_P;
    if (SB(argument) == 0) {
        if (first == '.')
            RESET_WARNINGS_TO_DEFAULT();
        else
            for (i16 i = 0; B(entry) != 0; entry = fp_add(entry, 4), i++)
                WARNING_SWITCH_STATE_AT(i) = (u8)value;
    } else
        for (i16 i = 0; B(entry) != 0; entry = fp_add(entry, 4), i++)
            if (SB(argument) == SB(entry) && SB(fp_add(argument, 1)) == SB(fp_add(entry, 1)) &&
                SB(fp_add(argument, 2)) == SB(fp_add(entry, 2)))
                WARNING_SWITCH_STATE_AT(i) = first == '.' ? B(fp_add(entry, 3)) : (u8)value;
    return 1;
}

/* lists and pointers OPTIONS.C declares far (symbols.tsv) */
#define ARGUMENT_LIST D(ARGUMENT_LIST_P)
#define ARGUMENT_LIST_TAIL D(fp_add(ARGUMENT_LIST_P, 4))   /* 1.01: TCC's DS:2252, after ARGUMENT_LIST (DGROUP.ASM; BCC's 2458) */
#define DEFINE_LIST_TAIL D(DSPTR(0x7C94))     /* 1.01: TCC's offsets (../tcc/symbols.tsv; BCC's 8170, 8174, 8178) */
#define DEFINE_LIST_HEAD D(DSPTR(0x7C98))
#define INCLUDE_DIR_LIST_P DSPTR(0x7C9C)
#define INCLUDE_DIR_LIST D(INCLUDE_DIR_LIST_P)
#define INCLUDE_OPTION_TEXT_PTR D(INCLUDE_OPTION_TEXT_PTR_P)

#define ISDIGIT(c) (CTYPE(c) & 2)

/* keeps the current value of the row's option byte past the end of the compile (its copy
   in SAVED_OPTION_BLOCK at the same offset) */
static void keep_option_byte(u16 option)
{
    i16 offset = (i16)(ROW_VARIABLE(option) - FP_OFF(OPTION_BLOCK_P));
    SB(fp_add(SAVED_OPTION_BLOCK_P, offset)) = VARIABLE_BYTE(option);
}

/* a byte flag: "x" or "x+" sets it to 1, "x-" to 0, "x." (only inside a compile) keeps the
   current value after the compile.  Anything else is refused */
i16 HANDLE_FLAG_OPTION(u16 option, farptr argument)
{
    switch (SB(argument)) {
    case '-':
        VARIABLE_BYTE(option) = 0;
        break;
    case 0:
    case '+':
        VARIABLE_BYTE(option) = 1;
        break;
    case '.':
        if (SESSION_PHASE == 0)
            return 0;
        keep_option_byte(option);
        break;
    default:
        return 0;
    }
    return 1;
}

/* a decimal number option stored into a byte; refused if not a number or above the row's
   value (the maximum).  The number is converted twice; the first result is only for the
   range check */
i16 SET_BYTE_NUMBER_OPTION(u16 option, farptr argument)
{
    if (!ISDIGIT(SB(argument)))
        return 0;
    u16 number = (u16)RTL_ATOL(argument);
    if (ROW_VALUE(option) < number)
        return 0;
    i32 value = RTL_ATOL(argument);
    VARIABLE_BYTE(option) = (i8)value;
    return 1;
}

/* appends the text to ARGUMENT_LIST, the list of extra TASM arguments PATH_PROCESS adds;
   the text "-" alone empties the list.  A node is a far link (4 bytes) and the text, hence
   MALLOC(length+5) */
i16 ADD_NAME_LIST_OPTION(u16 option, farptr argument)
{
    (void)option;
    if (SB(argument) == '-' && SB(fp_add(argument, 1)) == 0) {
        ARGUMENT_LIST = 0;
        return 1;
    }
    farptr entry = MALLOC(STRING_LENGTH(argument) + 5);
    if (ARGUMENT_LIST != 0)
        D(ARGUMENT_LIST_TAIL) = entry;
    else
        ARGUMENT_LIST = entry;
    ARGUMENT_LIST_TAIL = entry;
    D(entry) = 0;
    STRING_COPY(fp_add(entry, 4), argument);
    return 1;
}

/* -Dname, -Dname=value, several separated by ';' (a backslash protects the next character
   from being taken as a separator).  Each one goes to ADD_COMMAND_LINE_MACRO; a name
   without "=" gets STR_EMPTY_MACRO_VALUE.  The argument text is cut in place */
i16 DEFINE_MACROS_OPTION(u16 option, farptr argument)
{
    (void)option;
    farptr cursor = argument;
    while (SB(cursor) != 0) {
        do {
            if (SB(cursor) == ';') {
                B(cursor) = 0;
                cursor = fp_add(cursor, 1);
                break;
            }
            cursor = fp_add(cursor, SB(cursor) == '\\' && SB(fp_add(cursor, 1)) != 0 ? 2 : 1);
        } while (SB(cursor) != 0);
        farptr value = STR_EMPTY_MACRO_VALUE_P;
        farptr name = argument;
        for (; SB(argument) != 0; argument = fp_add(argument, 1))
            if (SB(argument) == '=') {
                B(argument) = 0;
                argument = fp_add(argument, 1);
                value = argument;
                break;
            }
        ADD_COMMAND_LINE_MACRO(name, value);
        argument = cursor;
    }
    return 1;
}

/* -I dirs: adds the directories to INCLUDE_DIR_LIST and points INCLUDE_OPTION_TEXT_PTR at
   STR_INCLUDE_GIVEN_MARK, probably to note that -I was given */
i16 BCC_SET_OPTION_INCLUDE(u16 option, farptr argument)
{
    (void)option;
    BCC_ADD_PATHS(argument, INCLUDE_DIR_LIST_P);
    INCLUDE_OPTION_TEXT_PTR = STR_INCLUDE_GIVEN_MARK_P;
    return 1;
}

/* splits argument at ';' (in place) and pushes each directory, with a trailing backslash
   added by BCC_COPY_PATH, onto the front of the list at list.  The lists come out
   reversed; BCC_REVERSE_PATHS puts them back in command-line order.  A node is 10 bytes:
   kind word, far next link, far path */
void BCC_ADD_PATHS(farptr argument, farptr list)
{
    farptr cursor = argument;
    while (SB(argument) != 0) {
        while (SB(cursor) != 0 && SB(cursor) != ';')
            cursor = fp_add(cursor, 1);
        if (SB(cursor) != 0) {
            B(cursor) = 0;
            cursor = fp_add(cursor, 1);
        }
        farptr node = MALLOC(10);
        farptr path = BCC_COPY_PATH(argument);
        D(fp_add(node, 6)) = path;
        D(fp_add(node, 2)) = D(list);
        D(list) = node;
        argument = cursor;
    }
}

/* a -D node: far link, the name and 0, then the value followed by the byte FBh and 0 (FBh
   probably marks the end of a macro body as the preprocessor stores it).  A second -D of
   the same name with the same value is ignored; with another value it warns "Redefinition
   of name is not identical" and keeps the first */
void ADD_COMMAND_LINE_MACRO(farptr name, farptr value)
{
    for (farptr node = DEFINE_LIST_HEAD; node != 0; node = D(node)) {
        if (COMPARE_NAME(name, fp_add(node, 4)) != 0)
            continue;
        farptr text = fp_add(node, 4);
        text = fp_add(text, STRING_LENGTH(text) + 1);
        farptr other = value;
        while (SB(text) == SB(other)) {
            text = fp_add(text, 1);
            other = fp_add(other, 1);
        }
        if (B(text) == 0xFB && SB(fp_add(text, 1)) == 0 && SB(other) == 0)
            return;
        REPORT_WARNING(MSG_REDEFINITION_NOT, name);
        return;
    }
    farptr node = MALLOC(STRING_LENGTH(name) + STRING_LENGTH(value) + 7);
    farptr text = fp_add(node, 4);
    STRING_COPY(text, name);
    text = fp_add(text, STRING_LENGTH(text) + 1);
    STRING_COPY(text, value);
    text = fp_add(text, STRING_LENGTH(text));
    B(text) = 0xFB;
    B(fp_add(text, 1)) = 0;
    if (DEFINE_LIST_HEAD != 0)
        D(DEFINE_LIST_TAIL) = node;
    else
        DEFINE_LIST_HEAD = node;
    DEFINE_LIST_TAIL = node;
    D(node) = 0;
}

/* unlinks the first -D node named name, if any; the node is not freed */
void REMOVE_COMMAND_LINE_MACRO(farptr name)
{
    farptr previous = 0;
    for (farptr node = DEFINE_LIST_HEAD; node != 0; node = D(node)) {
        if (COMPARE_NAME(name, fp_add(node, 4)) == 0) {
            if (previous != 0)
                D(previous) = D(node);
            else
                DEFINE_LIST_HEAD = D(node);
            return;
        }
        previous = node;
    }
}

/* the list at list reversed in place (path nodes link through offset 2) */
static void reverse_paths(farptr list)
{
    farptr node = D(list);
    D(list) = 0;
    while (node != 0) {
        farptr next = D(fp_add(node, 2));
        D(fp_add(node, 2)) = D(list);
        D(list) = node;
        node = next;
    }
}

/* reverses INCLUDE_DIR_LIST and SEARCH_LIST in place (see BCC_ADD_PATHS); called once from
   RMAIN13C */
void BCC_REVERSE_PATHS(void)
{
    reverse_paths(INCLUDE_DIR_LIST_P);
    reverse_paths(SEARCH_LIST_P);
}

/* a MALLOC copy of the directory path with a backslash added, unless the path is empty or
   already ends in '/', '\' or ':' */
farptr BCC_COPY_PATH(farptr path)
{
    farptr end = fp_add(path, STRING_LENGTH(path));
    i16 extra = !(end == path || SB(fp_add(end, -1)) == '/' || SB(fp_add(end, -1)) == '\\' ||
                  SB(fp_add(end, -1)) == ':');
    farptr copy = MALLOC(STRING_LENGTH(path) + extra + 1);
    STRING_COPY(copy, path);
    if (extra)
        STRING_APPEND(copy, STR_BACKSLASH_P);
    return copy;
}

/* tries to open name in each -I directory in turn (the name is built in
   TOKEN_TEXT_BUFFER); 1 when one opened, 0 when none did */
i16 OPEN_INCLUDE_FILE(farptr name)
{
    for (farptr node = INCLUDE_DIR_LIST; node != 0; node = D(fp_add(node, 2))) {
        STRING_COPY(TOKEN_TEXT_BUFFER_P, D(fp_add(node, 6)));
        STRING_APPEND(TOKEN_TEXT_BUFFER_P, name);
        if (OPEN_SOURCE_FILE(TOKEN_TEXT_BUFFER_P))
            return 1;
    }
    return 0;
}

/* defines every -D macro in the preprocessor at the start of a compile; the value text
   follows the name's 0 */
void DEFINE_COMMAND_LINE_MACROS(void)
{
    for (farptr node = DEFINE_LIST_HEAD; node != 0; node = D(node)) {
        farptr text = fp_add(node, 4);
        MACRO_DEFINE(text, fp_add(text, STRING_LENGTH(text) + 1), -1, 0);
    }
}

/* the on/off state of all 60 warnings from the defaults kept in WARNING_SWITCH_TABLE (each
   entry 4 bytes: the 3-letter -w code and the default state) */
void RESET_WARNINGS_TO_DEFAULT(void)
{
    for (i16 i = 0; i <= 58; i++)   /* 1.01: 59 warning switches (2.0: 60) */
        WARNING_SWITCH_STATE_AT(i) = WARNING_SWITCH_TABLE_AT(i * 4 + 3);
}

/* the reverse: the current warning states become the defaults, so the -w options from the
   command line and configuration file hold for every file */
void SAVE_WARNINGS_AS_DEFAULT(void)
{
    for (i16 i = 0; i <= 58; i++)   /* 1.01: 59 warning switches (2.0: 60) */
        WARNING_SWITCH_TABLE_AT(i * 4 + 3) = WARNING_SWITCH_STATE_AT(i);
}

/* as the "." case of HANDLE_FLAG_OPTION: keeps the current value of the option byte past
   the end of the compile; refused outside a compile */
i16 RESTORE_OPTION_DEFAULT(u16 option, farptr argument)
{
    (void)argument;
    if (SESSION_PHASE == 0)
        return 0;
    keep_option_byte(option);
    return 1;
}
