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

   1.01: 59 warning switches (2.0: 60).

   Stage 10c part 4 carries RECORD_SOURCE_NAME, SET_STRING_OPTION and COMPILE_ONE_FILE.
   1.01: no ADD_PCH_DEPENDENCY; COMPILE_ONE_FILE takes the whole OPTION_FLAGS byte for C++,
   folds no Windows mode in, keeps 6250 paragraphs free (2.0 100000 bytes) and passes the
   region marks at TCC's stub paragraphs 091Dh, 0994h, 08DAh, 0991h; the option block is 86h
   bytes (2.0 90h); COMMAND_OPTION_TABLE is TCC's DS:1704.  HANDLE_SUBTABLE_OPTION was left: a
   recorded call reached an option handler at 0000:0DC2 that named no known function.

   Stage 10c part 6 writes from 1.01's source, bc20/port's C read beside it: APPLY_OPTION,
   HANDLE_EXT_MEMORY_OPTION, BCC_SET_OPTION_LIBRARY (1.01's differences in the comment above
   each).

   Stage 10c part 9 adds HANDLE_SUBTABLE_OPTION and HANDLE_EMS_OPTION: the handler at
   0000:0DC2 is HANDLE_EMS_OPTION (ovr100:0DC2, DGROUP.ASM's option table), which has no
   target table row; tools/record.py's INNER_BODIES gives its offset. */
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

#define STRING_POOL_SEG W(STRING_POOL_SEG_P)
#define COMMAND_OPTION_TABLE 0x1704     /* TCC (symbols.tsv; BCC 177E) */
#define SEARCH_LIST D(SEARCH_LIST_P)
#define STUB_SEG(para) ((u16)((para) + (DGROUP - DGROUP_PARA)))
/* the placeholder overlays' stubs bounding the C++ and C regions: TCC's paragraphs.
   COMPILE_ONE_FILE's code pushes segment-table entries times 8 (0438h, 0508h, 03D0h, 0500h:
   entries 87h, A1h, 7Ah, A0h), which the overlay's fixups turn into those entries' stub
   paragraphs (link.py's stub table; 08DAh is INIT_MEMORY_MANAGER's INIT_END_C_START_MARK
   too; BCC's 0D2D, 0DA3, 0CEA, 0DA0) */
#define CPP_REGION_START_MARK_SEG STUB_SEG(0x091D)
#define CPP_REGION_END_MARK_SEG STUB_SEG(0x0994)
#define INIT_END_C_START_MARK_SEG STUB_SEG(0x08DA)
#define C_REGION_END_MARK_SEG STUB_SEG(0x0991)
#define OPTION_FLAGS SB(OPTION_FLAGS_P)
#define OPTION_COMPILE_VIA_ASM SB(OPTION_COMPILE_VIA_ASM_P)
#define C31_MEMORY_OPTION SB(C31_MEMORY_OPTION_P)
#define COMPILER_MODE B(COMPILER_MODE_P)
#define INIT_OPTION W(INIT_OPTION_P)
#define ERROR_COUNT W(ERROR_COUNT_P)

/* 1.01's OptionBlock is 86h bytes (2.0: 90h) */
static void copy_option_block(farptr to, farptr from) { memmove(at(to), at(from), 0x86); }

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

/* for multi-letter options: the row's variable is a second option table, searched with
   the next letter.  Stage 10c part 9: part 4 set it aside because a recorded call reached
   a handler at 0000:0DC2 the replay knew no function for; that is HANDLE_EMS_OPTION
   (ovr100:0DC2), a handler with no target table row, now in record.py's INNER_BODIES */
i16 HANDLE_SUBTABLE_OPTION(u16 option, farptr argument)
{
    return DISPATCH_OPTION_TABLE(ROW_VARIABLE(option), argument);
}

/* EMS use: "-" no EMS (EMS_PAGE_LIMIT -1), empty all of it (0).  Stage 10c part 9, from
   1.01's source (carry.tsv: absent): 1.01 has no "=n" form */
i16 HANDLE_EMS_OPTION(u16 option, farptr argument)
{
    (void)option;
    switch (SB(argument)) {
    case '-':
        EMS_PAGE_LIMIT = -1;
        break;
    case 0:
        EMS_PAGE_LIMIT = 0;
        break;
    default:
        return 0;
    }
    return 1;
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

/* notes CURRENT_FILE_NAME as a source file of this compile (1.01: no ADD_PCH_DEPENDENCY
   first, there being no precompiled headers).  Before the back end runs the name is appended to SOURCE_FILE_LIST, a list in the string
   pool (link word, then the text); BEGIN_BACKEND_PHASE later hands the whole list to
   EMIT_DEPENDENCY_HOOK.  Once the back end runs the name goes to EMIT_DEPENDENCY_HOOK at
   once */
void RECORD_SOURCE_NAME(void)
{
#define POOL_WORD(o) W(MK_FP(STRING_POOL_SEG, (o)))
    if (SESSION_PHASE == 2) {
        STRING_COPY(BCC_DEBUG_NAME_P, MK_FP(STRING_POOL_SEG, CURRENT_FILE_NAME));
        CALL_FAR(D(EMIT_DEPENDENCY_HOOK_P), A32(BCC_DEBUG_NAME_P));
        return;
    }
    u16 node = POOL_ALLOC(STRING_POOL_SEG_P, STRING_LENGTH(MK_FP(STRING_POOL_SEG, CURRENT_FILE_NAME)) + 3);
    POOL_WORD(node) = 0;
    STRING_COPY(MK_FP(STRING_POOL_SEG, node + STRPOOL_SRCLIST_NAME), MK_FP(STRING_POOL_SEG, CURRENT_FILE_NAME));
    if (SOURCE_FILE_LIST == 0)
        SOURCE_FILE_LIST = node;
    else {
        u16 link = SOURCE_FILE_LIST;
        while (POOL_WORD(link) != 0)
            link = POOL_WORD(link);
        POOL_WORD(link) = node;
    }
#undef POOL_WORD
}

/* stores a MALLOC copy of the rest of the word into the row's far-pointer variable (file
   and directory names such as -o, -n, -e) */
i16 SET_STRING_OPTION(u16 option, farptr argument)
{
    farptr copy = MALLOC(STRING_LENGTH(argument) + 1);
    STRING_COPY(copy, argument);
    D(DSPTR(ROW_VARIABLE(option))) = copy;
    return 1;
}


/* compiles one source file.  Returns 0 on success, 2 when there were errors or the compile
   was abandoned by a long jump with code 2, 3 when abandoned with code 4.  is_cpp is 1 when
   the file is compiled as C++ (-P given, OPTION_FLAGS bit 0, or the extension is .cpp), and
   then the C++ front end runs (BEGIN_SESSION), else the C front end (COMPILE_C_SOURCE).
   INIT_OPTION gets a new heap owner tag for everything the compile allocates; option_state
   keeps the previous default tag so it can be restored at the end.  ASM_OUTPUT_PATH is the
   output name without extension; when assembly was written PATH_PROCESS(path,1,0) runs TASM
   on it and deletes the .asm file.  The 80-byte path sits at bp-52h in BCC's frame */
i16 COMPILE_ONE_FILE(farptr name)
{
    u16 mark = scratch_mark();
    farptr path = scratch_alloc(0x52);
    FNSPLIT(name, 0, 0, 0, TOKEN_TEXT_BUFFER_P);
    /* 1.01: the whole OPTION_FLAGS byte (2.0: bit 0) */
    i16 is_cpp = OPTION_FLAGS || STRING_COMPARE(TOKEN_TEXT_BUFFER_P, STR_CPP_P) == 0;
    SAVE_MALLOC_POOL_MARK_BODY();
    u8 tag = ALLOCATE_OWNER_TAG();
    INIT_OPTION = (u16)(i16)(i8)tag;
    copy_option_block(SAVED_OPTION_BLOCK_P, OPTION_BLOCK_P);   /* 1.01: no Windows mode to fold in */
    u8 option_state = GET_DEFAULT_OWNER_TAG();
    i16 result = C45_SETJUMP(ERROR_JUMP_BUFFER_P);
    if (result != 0) {
        /* reached through a long jump: every open input file and macro context closed
           first; codes 2 and 4 give up on this file; any other code (3) runs the compile
           again, now writing assembly and assembling it */
        if (CURRENT_FILE_CONTEXT != 0)
            while (POP_INPUT_CONTEXT(1) != 0)
                ;
        if (result == 2 || result == 4) {
            CALL_FAR(FINISH_COMPILATION_HOOK, A16(1));
            RESTORE_MALLOC_POOL_MARK();
            result = result == 2 ? 2 : 3;
        } else {
            CALL_FAR(FINISH_COMPILATION_HOOK, A16(1));
            OPTION_COMPILE_VIA_ASM = 1;
            COMPILER_MODE = 1;
            if (is_cpp)
                BEGIN_SESSION(name);
            else
                COMPILE_C_SOURCE(name);
            if (ERROR_COUNT == 0) {
                CALL_FAR0(BEGIN_BACKEND_OUTPUT_HOOK);
                STRING_COPY(path, MK_FP(STRING_POOL_SEG, ASM_OUTPUT_PATH));
            }
            CALL_FAR(FINISH_COMPILATION_HOOK, A16(ERROR_COUNT));
            if (ERROR_COUNT != 0)
                result = 2;
            else {
                result = 0;
                PATH_PROCESS(path, 1, 0);
            }
        }
    } else {
        /* the first entry: unless a memory limit was given, 100000 bytes of conventional
           memory are kept free (too little is fatal).  The first compile also hands the
           heap the program image between two one-byte placeholder overlays: those that
           bound the C++ region for a C++ compile, those of the C region otherwise */
        /* 1.01: in paragraphs, 6250 (100000/16), the shortfall shifted left by 4 to bytes */
        if (C31_MEMORY_OPTION == 0 && C31_SET_MEMORY_LIMIT(6250L) < 6250L)
            REPORT_FATAL(MSG_OUT_MEMORY);
        HEAP_RESERVE_BYTES = (i32)((u32)(6250L - (i32)C31_MEMORY_LIMIT()) << 4);
        if (COMPILE_FILE_COUNT++ == 0) {
            if (is_cpp)
                ADOPT_EXTERNAL_REGIONS(CPP_REGION_START_MARK_SEG, CPP_REGION_END_MARK_SEG);
            else
                ADOPT_EXTERNAL_REGIONS(INIT_END_C_START_MARK_SEG, C_REGION_END_MARK_SEG);
        }
        if (is_cpp)
            BEGIN_SESSION(name);
        else
            COMPILE_C_SOURCE(name);
        if (ERROR_COUNT == 0) {
            CALL_FAR0(BEGIN_BACKEND_OUTPUT_HOOK);
            STRING_COPY(path, MK_FP(STRING_POOL_SEG, ASM_OUTPUT_PATH));
        }
        CALL_FAR(FINISH_COMPILATION_HOOK, A16(ERROR_COUNT));
        if (ERROR_COUNT != 0)
            result = 2;
        else {
            result = 0;
            if (OPTION_COMPILE_VIA_ASM != 0)
                PATH_PROCESS(path, 1, 0);
        }
    }
    SESSION_PHASE = 0;
    copy_option_block(OPTION_BLOCK_P, SAVED_OPTION_BLOCK_P);
    CURRENT_FILE_NAME = 0;
    CURRENT_LINE = 0;
    SET_DEFAULT_OWNER_TAG(option_state);
    scratch_release(mark);
    return result;
}

/* ---- stage 10c part 6 ---- */

#define ISALNUM(c) (CTYPE(c) & 14)
#define ISALPHA(c) (CTYPE(c) & 12)

/* applies one command-line or configuration argument (its text after the switch
   character) in pass: 0 the first, 0xFFFF the second.  -I and -L are applied only in the
   second pass, every other option only in the first */
i16 APPLY_OPTION(farptr argument, u16 pass)
{
    if (SB(argument) == 'I' || SB(argument) == 'L') {
        if (pass == 0)
            return 1;
    } else if (pass == 0xFFFF)
        return 1;
    return DISPATCH_OPTION_TABLE(COMMAND_OPTION_TABLE, argument);
}

/* -Qx: "=n" the extended memory start (n K above 1 M) and no bank size, "-" none, alone
   all of it.  1.01: no ",m" bank size */
i16 HANDLE_EXT_MEMORY_OPTION(u16 option, farptr argument)
{
    (void)option;
    switch (SB(argument)) {
    case '=':
        argument = fp_add(argument, 1);
        if (ISDIGIT(SB(argument))) {
            EXT_MEMORY_BASE = (RTL_ATOL(argument) + 1024) << 10;
            EXT_MEMORY_BANK_SIZE = 0xFFFFFFFFu;
            break;
        }
        return 0;
    case '-':
        EXT_MEMORY_BASE = -1L;
        break;
    case 0:
        EXT_MEMORY_BASE = 0;
        EXT_MEMORY_BANK_SIZE = 0;
        break;
    default:
        return 0;
    }
    return 1;
}

/* -l: linker switches.  "-" alone clears them all; otherwise each letter or digit (a '-'
   before it turns it off) sets a flag: LINKER_SWITCH_FLAGS holds 36 (a to z, then 0 to 9)
   and "y" with a letter sets a /y? flag (LINKER_Y_SWITCH_FLAGS, indexed by the lower-case
   letter).  /m or /s turns /x off.  1.01: upper and lower case are one flag, and there are
   no /T? switches */
i16 BCC_SET_OPTION_LIBRARY(u16 option, farptr argument)
{
    (void)option;
    if (SB(argument) == '-' && SB(fp_add(argument, 1)) == 0) {
        RTL_MEMSET(LINKER_SWITCH_FLAGS_P, 0, 36);
        RTL_MEMSET(fp_add(LINKER_Y_SWITCH_FLAGS_P, 'a'), 0, 26);
        return 1;
    }
    for (; SB(argument) != 0; argument = fp_add(argument, 1)) {
        i16 value = 1, index;
        if (SB(argument) == '-') {
            value = 0;
            argument = fp_add(argument, 1);
        }
        if (!ISALNUM(SB(argument)))
            return 0;
        if (ISALPHA(SB(argument))) {
            if (SB(argument) == 'y') {
                argument = fp_add(argument, 1);
                if (ISALPHA(SB(argument)))
                    B(fp_add(LINKER_Y_SWITCH_FLAGS_P, (i16)TOLOWER(SB(argument)))) = (u8)value;
                continue;
            }
            index = (i16)TOLOWER(SB(argument)) - 'a';
        } else
            index = SB(argument) - '0' + 26;
        B(fp_add(LINKER_SWITCH_FLAGS_P, index)) = (u8)value;
        if (B(fp_add(LINKER_SWITCH_FLAGS_P, 12)) != 0 || B(fp_add(LINKER_SWITCH_FLAGS_P, 18)) != 0)
            B(fp_add(LINKER_SWITCH_FLAGS_P, 23)) = 0;
    }
    return 1;
}

/* ---- stage 10c part 9, from 1.01's source (no row; INNER_BODIES) ---- */

/* as HANDLE_FLAG_OPTION for an option whose flag means the opposite: "x" or "x+" clears the
   byte, "x-" sets it.  No "." form */
i16 HANDLE_NEGATED_FLAG_OPTION(u16 option, farptr argument)
{
    switch (SB(argument)) {
    case '-':
        VARIABLE_BYTE(option) = 1;
        break;
    case 0:
    case '+':
        VARIABLE_BYTE(option) = 0;
        break;
    default:
        return 0;
    }
    return 1;
}
