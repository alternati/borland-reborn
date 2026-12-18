/* drvlink.c: from tc101/tcc/src/driver/DRVLINK.C (overlay ovr106): the resident-side driver
   that turns TCC's command line into work, used by RMAIN13C after all options are read.  -
   EXPAND_RESPONSE_FILES (start-up) replaces each @file argument by the words in that file
   (blank-separated; a ';' starts a comment to the end of the line).  The file is read whole
   into one MALLOC block, words are cut out in place (BCC_READ_FILE counts them) and a new argv
   vector is built.  - PROCESS_FILE_ARGUMENT is called for each file argument.  It adds the
   default source extension when the name has none, expands wildcards (EXPAND_WILDCARDS) and
   calls LG0A1 for every matching file, which prints "name:" and compiles the file (.c/.cpp) or
   assembles it (.asm, PATH_PROCESS); .obj files are only noted.  The first file also gives the
   name of the .exe (LINK_OUTPUT_NAME) unless one is already set.  - PATH_PROCESS builds a TASM
   command line from the memory model, calling convention, float and debug options and every -T
   argument (ARGUMENT_LIST), and runs TASM.  - RUN_LINKER writes the TLINK response file
   TURBOC.$LN through the buffered output file: start-up object, object files with /o and /v
   switches where -Yo or -v change between files, the .exe name, the linker switches collected
   from -l options, then the libraries, and runs "tlink @turboc.$ln".  Errors here set
   COMPILE_FAILED, which makes RUN_LINKER skip the link and TCC exit with status 1.  The
   wildcard walk takes a near function pointer to its callback (LG0A1, FILE_APPEND_CALLBACK,
   C51_EMIT_PATH_CALLBACK: their offsets in this module).

   Carried from bc20/port/src/driver/drvlink.c, TCC.EXE's code being BCC.EXE's
   (tools/carrylist.py): FATAL_EXIT, NESTING_CHECK, PUT_PATH, PUT_STRING, SLASH_FIX,
   STRIP_EXTENSION (the source the same); the file's other functions are not translated yet.

   Stage 10c part 2 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EXPAND_WILDCARDS, FILE_APPEND_CALLBACK, FIND_FILE, ADD_DEFAULT_EXTENSION, BCC_READ_FILE,
   C51_EMIT_PATH_CALLBACK, EXPAND_RESPONSE_FILES, HAS_LIB_EXTENSION, LG0A1 (the source the
   same).

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   COMPILE_FILE_REPORT_ERRORS (the source the same). */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "setjump.h"
#include "calls.h"
#include "msg.h"
#include "variadic.h"
#undef OPTION_OUTPUT_DIR
#undef OPTION_OBJECT_NAME
#undef LINK_OUTPUT_NAME
#undef TASM_PROGRAM_NAME

/* writes text to the open output file (here the TLINK response file) */
void PUT_STRING(farptr text)
{
    for (; SB(text) != 0; text = fp_add(text, 1))
        OUTPUT_CHAR(SB(text));
}

/* turns every '/' of path into '\' */
void SLASH_FIX(farptr path)
{
    for (; SB(path) != 0; path = fp_add(path, 1))
        if (SB(path) == '/')
            B(path) = '\\';
}

/* writes a file name with '/' turned into '\' */
void PUT_PATH(farptr path)
{
    SLASH_FIX(path);
    PUT_STRING(path);
}

/* removes the extension of path in place by writing 0 over the first '.', if the name has
   an extension (a '.' in a directory name would cut there) */
void STRIP_EXTENSION(farptr path)
{
    if (FNSPLIT(path, 0, 0, 0, 0) & 2)
        B(STRING_FIND_CHAR(path, '.')) = 0;
}

/* reports message number error (limits set to 0 so it always shows) and exits with 1 */
void FATAL_EXIT(i16 error)
{
    OPTION_ERROR_LIMIT = 0;
    OPTION_WARNING_LIMIT = 0;
    REPORT_ERROR(error);
    EXIT(1);
}

/* counts calls; every 200th call makes a DOS "check input status" call (int 21h, AH=0Bh),
   which lets DOS see Ctrl-C/Ctrl-Break during long work */
void NESTING_CHECK(void)
{
    BREAK_POLL_COUNTER++;
    if (BREAK_POLL_COUNTER > 200) {
        DOS_CALL_AH(11, 0, 0);
        BREAK_POLL_COUNTER = 0;
    }
}

#define OPTION_OUTPUT_DIR D(OPTION_OUTPUT_DIR_P)
#define SEARCH_LIST D(SEARCH_LIST_P)

/* for each matching file of an object argument: writes "+", a line break and the object
   name.  A .obj argument is written as given (without extension); a source file is
   written as output directory + base name, the object BCC made from it.  The name parts
   sit in BCC's frame (10h bytes): extension at bp-6, name at bp-10h */
i16 FILE_APPEND_CALLBACK(farptr path)
{
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x10);
    farptr extension = fp_add(v, 0x0A), name = v;
    FNSPLIT(path, 0, 0, name, extension);
    if (STRING_COMPARE(extension, STR_OBJ_2_P) == 0) {
        STRIP_EXTENSION(path);
        PUT_STRING(STR_PLUS_CRLF_P);
        PUT_PATH(path);
    } else {
        PUT_STRING(STR_PLUS_CRLF_P);
        STRING_COPY(TOKEN_TEXT_BUFFER_P, OPTION_OUTPUT_DIR);
        ADD_TRAILING_BACKSLASH(TOKEN_TEXT_BUFFER_P);
        PUT_PATH(TOKEN_TEXT_BUFFER_P);
        PUT_PATH(name);
    }
    scratch_release(mark);
    return 1;
}

/* expands a file name that may hold wildcards: for every match builds drive + directory +
   found name in lower case and calls the callback (a near offset in this module) with it.
   Returns -1 when nothing matches, 0 when the callback asked to stop, 1 otherwise.  The
   locals sit in BCC's frame (CAh bytes): directory at bp-CAh, combined at bp-86h, the find
   block at bp-34h (its name at bp-16h), drive at bp-4 */
i16 EXPAND_WILDCARDS(farptr path, u16 callback)
{
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0xCA);
    farptr directory = v, combined = fp_add(v, 0x44), search = fp_add(v, 0x96), drive = fp_add(v, 0xC6);
    i16 result = -1;
    if (FINDFIRST(path, search, 0) < 0)
        goto done;
    FNSPLIT(path, drive, directory, 0, 0);
    do {
        FNMERGE(combined, drive, directory, fp_add(search, 0x1E), 0);
        for (farptr cursor = combined; SB(cursor); cursor = fp_add(cursor, 1))
            B(cursor) = (u8)TOLOWER(SB(cursor));
        if (!(i16)CALL_NEAR("DRVLINK", callback, A32(combined))) {
            result = 0;
            goto done;
        }
    } while (FINDNEXT(search) >= 0);
    result = 1;
done:
    scratch_release(mark);
    return result;
}

/* locates a file for the link and leaves its name in TOKEN_TEXT_BUFFER.  A name with a
   drive or a leading slash is used as is.  Otherwise, if check_current is set and the file
   exists in the current directory, that is used; else each -L directory (SEARCH_LIST:
   entries of 2 reserved bytes, a far next, a far directory) is tried in turn.  If nothing
   is found, TOKEN_TEXT_BUFFER holds the bare name.  The find block sits at bp-30h */
void FIND_FILE(farptr path, i16 check_current)
{
    u16 mark = scratch_mark();
    farptr info = scratch_alloc(0x30);
    if (SB(fp_add(path, 1)) == ':' || SB(path) == '\\' || SB(path) == '/')
        STRING_COPY(TOKEN_TEXT_BUFFER_P, path);
    else if (check_current != 0 && FINDFIRST(path, info, 0) >= 0)
        STRING_COPY(TOKEN_TEXT_BUFFER_P, path);
    else {
        for (farptr entry = SEARCH_LIST; entry != 0; entry = D(fp_add(entry, 2))) {
            STRING_COPY(TOKEN_TEXT_BUFFER_P, D(fp_add(entry, 6)));
            STRING_APPEND(TOKEN_TEXT_BUFFER_P, path);
            if (FINDFIRST(TOKEN_TEXT_BUFFER_P, info, 0) >= 0)
                goto done;
        }
        STRING_COPY(TOKEN_TEXT_BUFFER_P, path);
    }
done:
    scratch_release(mark);
}

#define OPTION_FLAGS B(OPTION_FLAGS_P)
#define LINK_OUTPUT_NAME D(LINK_OUTPUT_NAME_P)

/* the n-th character of the argument vector entry entry */
#define ARG(entry, n) SB(fp_add(D(entry), (n)))

/* called once per file that matches a file argument.  .obj: only strips the extension and,
   if no .exe name is known yet, uses this name (directory included) as LINK_OUTPUT_NAME.
   Other files: prints "path:", assembles a .asm file with TASM or compiles anything else,
   then takes the bare file name as the .exe name if none is set.  A .cpp file is compiled
   with C++ forced (OPTION_FLAGS bit 0); afterwards OPTION_FLAGS gets back its old value
   plus bit 1, probably remembering that a C++ file was compiled.  Always returns 1, so the
   wildcard walk goes on.  The name parts sit in BCC's frame (12h bytes): extension at
   bp-6, base at bp-10h */
i16 LG0A1(farptr path)
{
    u16 mark = scratch_mark();
    farptr v = scratch_alloc(0x12);
    farptr extension = fp_add(v, 0x0C), base = fp_add(v, 2);
    FNSPLIT(path, 0, 0, base, extension);
    if (!STRING_COMPARE(extension, STR_OBJ_2_P)) {
        STRIP_EXTENSION(path);
        if (!LINK_OUTPUT_NAME) {
            farptr copy = MALLOC(STRING_LENGTH(path) + 1);
            LINK_OUTPUT_NAME = copy;
            STRING_COPY(LINK_OUTPUT_NAME, path);
        }
    } else {
        WRITE_STDOUT_STRING(path);
        WRITE_STDOUT_STRING(STR_COLON_CRLF_P);
        if (!STRING_COMPARE(extension, STR_ASM_EXT_P))
            PATH_PROCESS(path, 0, 1);
        else {
            u8 saved = OPTION_FLAGS;
            if (!STRING_COMPARE(extension, STR_CPP_EXT_P)) {
                OPTION_FLAGS |= 1;
                saved |= 2;
            }
            COMPILE_FILE_REPORT_ERRORS(path);
            OPTION_FLAGS = saved;
        }
        STRIP_EXTENSION(path);
        if (!LINK_OUTPUT_NAME) {
            farptr copy = MALLOC(STRING_LENGTH(base) + 1);
            LINK_OUTPUT_NAME = copy;
            STRING_COPY(LINK_OUTPUT_NAME, base);
        }
    }
    scratch_release(mark);
    return 1;
}

/* not a plain concatenation: returns first unchanged when the file name already has an
   extension (FNSPLIT flag 2), else a new MALLOC block holding first followed by second */
farptr ADD_DEFAULT_EXTENSION(farptr first, farptr second)
{
    if (!(FNSPLIT(first, 0, 0, 0, 0) & 2)) {
        farptr buffer = MALLOC(STRING_LENGTH(first) + STRING_LENGTH(second) + 1);
        STRING_COPY(buffer, first);
        STRING_APPEND(buffer, second);
        first = buffer;
    }
    return first;
}

/* for the user library list: writes the library name and "+", line break */
i16 C51_EMIT_PATH_CALLBACK(farptr path)
{
    PUT_PATH(path);
    PUT_STRING(STR_PLUS_CRLF_P);
    return 1;
}

/* 1 when path has the extension ".lib" (SPECIAL_NAME), else 0; the extension sits at bp-6
   in BCC's frame (8 bytes) */
i16 HAS_LIB_EXTENSION(farptr path)
{
    u16 mark = scratch_mark();
    farptr component = fp_add(scratch_alloc(8), 2);
    i16 result = FNSPLIT(path, 0, 0, 0, component);
    i16 found = (result & 2) && STRING_COMPARE(component, SPECIAL_NAME_P) == 0;
    scratch_release(mark);
    return found;
}

/* reads a whole response file into one MALLOC block ended by a ^Z (26) byte, stores it in
   a new LineBuffer node (far next, far text) at out and returns the number of words in it.
   Words are cut in place: the blank after each word is overwritten with 0.  Lines starting
   with ';' are comments */
u16 BCC_READ_FILE(u16 handle, farptr out)
{
    farptr node = MALLOC(8);
    D(out) = node;
    u16 count = (u16)RTL_LSEEK(handle, 0, 2);
    RTL_LSEEK(handle, 0, 0);
    farptr text = MALLOC(count + 1);
    RTL_READ(handle, text, count);
    B(fp_add(text, count)) = 26;
    D(fp_add(node, 4)) = text;
    count = 0;
    for (;;) {
        i16 ch;
        do {
            ch = SB(text);
            text = fp_add(text, 1);
        } while ((CTYPE(ch) & 1) || ch == 13 || ch == 0);
        if (ch == 26)
            break;
        if (ch == ';') {
            while (ch && ch != 10) {
                ch = SB(text);
                text = fp_add(text, 1);
            }
        } else {
            ++count;
            do {
                ch = SB(text);
                text = fp_add(text, 1);
            } while (!(CTYPE(ch) & 1) && ch != 13 && ch != 26);
            if (ch == 26)
                break;
            B(fp_add(text, -1)) = 0;
        }
    }
    return count;
}

/* replaces every "@file" argument by the words of that file and updates count and
   arguments (far pointers to the caller's argc and argv) to the new vector.  Does nothing
   when no argument starts with '@'.  A missing response file is fatal.  The first loop
   reads all files and counts the words; the second builds the new vector, taking pointers
   into the file texts.  The node BCC_READ_FILE fills sits at bp-1Eh in BCC's frame */
void EXPAND_RESPONSE_FILES(farptr count, farptr arguments)
{
    i16 original_count = SW(count);
    i16 index = 0;
    farptr original = D(arguments);
    while (index < original_count && ARG(original, 0) != '@') {
        ++index;
        original = fp_add(original, 4);
    }
    if (index == original_count)
        return;
    u16 mark = scratch_mark();
    farptr node_p = scratch_alloc(0x1E);
    farptr first = 0, last = 0;
    i16 total = original_count;
    for (; index < original_count; ++index, original = fp_add(original, 4)) {
        if (ARG(original, 0) != '@')
            continue;
        --total;
        i16 handle = RTL_OPEN(fp_add(D(original), 1), 0);
        if (handle < 0) {
            OPTION_ERROR_LIMIT = 0;
            OPTION_WARNING_LIMIT = 0;
            REPORT_ERROR(MSG_COULD_NOT_FIND_FILE, fp_add(D(original), 1));
            SHUTDOWN_HEAP_BANKS();
            EXIT(1);
        }
        total += BCC_READ_FILE(handle, node_p);
        RTL_CLOSE(handle);
        if (last != 0)
            D(last) = D(node_p);
        else
            first = D(node_p);
        last = D(node_p);
    }
    original = D(arguments);
    SW(count) = total;
    farptr output = MALLOC(total * 4);
    D(arguments) = output;
    for (index = 0; index < original_count; ++index, original = fp_add(original, 4)) {
        if (ARG(original, 0) != '@') {
            D(output) = D(original);
            output = fp_add(output, 4);
            continue;
        }
        farptr text = D(fp_add(first, 4));
        for (;;) {
            i16 value;
            do {
                value = SB(text);
                text = fp_add(text, 1);
            } while ((CTYPE(value) & 1) != 0 || value == 13 || value == 0);
            if (value == 26)
                break;
            if (value == ';') {
                while (value != 0 && value != 10) {
                    value = SB(text);
                    text = fp_add(text, 1);
                }
            } else {
                D(output) = fp_add(text, -1);
                output = fp_add(output, 4);
                do {
                    value = SB(text);
                    text = fp_add(text, 1);
                } while (value != 0 && value != 26);
                if (value == 26) {
                    B(fp_add(text, -1)) = 0;
                    break;
                }
            }
        }
        first = D(first);
    }
    scratch_release(mark);
}

#define ERROR_COUNT W(ERROR_COUNT_P)

/* compiles one C or C++ file and prints "*** n errors in Compile ***" when it failed */
void COMPILE_FILE_REPORT_ERRORS(farptr path)
{
    i16 result = COMPILE_ONE_FILE(path);
    if (result || ERROR_COUNT) {
        RTL_DPRINTF(STR_ERRORS_IN_COMPILE_P, ERROR_COUNT);
        COMPILE_FAILED = 1;
    }
}
