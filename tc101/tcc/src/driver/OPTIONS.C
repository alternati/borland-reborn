/* target: ovr100_C238UNIT */
/* opts: -mm -O -Z -p -Y -y -a */
/* Role: command-line option handlers. Entry points: COMPILE_ONE_FILE, MODE_FALLBACK,
   RECORD_SOURCE_NAME, RESET_WARNINGS_TO_DEFAULT, SAVE_WARNINGS_AS_DEFAULT, APPLY_OPTION,
   ADD_COMMAND_LINE_MACRO, REMOVE_COMMAND_LINE_MACRO (+3 more). Map of all sources:
   docs/SOURCE-MAP.md. */
/* Overview: the command-line option machinery and the per-file compile entry. Options:
   APPLY_OPTION is called for every option word (without its '-') from the configuration
   file and the command line (CONFIG.C, RMAIN13C). It walks COMMAND_OPTION_TABLE, a table of
   Option rows (letter, level, handler, variable, value) kept in the data segment; every row
   whose letter matches the first character and whose level allows the current SESSION_PHASE
   calls its handler with the rest of the word. Handlers here: on/off flags
   (HANDLE_FLAG_OPTION and its negated twin), fixed values, numbers, strings, warning
   switches (-w), name lists (-T for TASM), -l (linker switches), -D/-U macros, -I/-L
   directories, and EMS/extended-memory limits. A row with HANDLE_SUBTABLE_OPTION points to
   a second table for two-letter options. The option bytes most rows change lie in
   OPTION_BLOCK (0x86 bytes); "-x." is allowed only inside a compile (#pragma option) and
   was probably meant to restore one of them to its value at the start of the compile, but
   it copies the value in use to SAVED_OPTION_BLOCK, so it keeps it for the next files too
   (tests/bugs/DOTOPT.C). Compile: COMPILE_ONE_FILE compiles one .c/.cpp file with
   setjmp-style error recovery (C45_SETJUMP on ERROR_JUMP_BUFFER). Fatal errors and the
   error limit long-jump back with code 2. Code 3 (MODE_FALLBACK(3), raised when inline
   assembly needs it) restarts the compile writing assembly and running TASM, the
   "restarting compile using assembly" path. Options changed during a compile are undone
   afterwards by copying SAVED_OPTION_BLOCK back. Also here: the list of source file names
   of a compile (RECORD_SOURCE_NAME), the -D macro list (ADD/REMOVE_COMMAND_LINE_MACRO,
   DEFINE_COMMAND_LINE_MACROS) and the include-file search (OPEN_INCLUDE_FILE). */
#include <dos.h>
#include "RTL.H"
#include "DATA.H"
#include "MSG.H"
#include "FIELDS.H"
#include "FRONTEND.H"
/* One command-line option: letter, level, handler, variable, value. */
typedef struct Option Option;
struct Option {
    char letter;
    signed char level;
    int (near pascal *handler)(Option near *,char far *);
    void near *variable;
    unsigned int value;
};

/* ---- COMPILE_ONE_FILE (ovr100:0000) ---- */
/* The option settings and their saved copy; copied whole. */
/* 1.01: the block is 0x86 bytes (F_SCOPY@ with cx=86h). */
typedef struct OptionBlock { char data[0x86]; } OptionBlock;
extern char OPTION_BLOCK[];
/* 1.01: 2.0 declares two flags of its Windows mode here. */
extern char  OPTION_FLAGS,OPTION_COMPILE_VIA_ASM,C31_MEMORY_OPTION;
extern unsigned char  COMPILER_MODE;
extern unsigned char  ERROR_JUMP_BUFFER[];
extern unsigned int INIT_OPTION; extern unsigned int ERROR_COUNT; extern unsigned int STRING_POOL_SEG;
extern int  SESSION_PHASE;
extern void (far pascal *FINISH_COMPILATION_HOOK)(int);
extern void (far pascal *BEGIN_BACKEND_OUTPUT_HOOK)(void);
extern void far pascal SAVE_MALLOC_POOL_MARK(void);
extern signed char far pascal ALLOCATE_OWNER_TAG(void);
extern unsigned char far pascal GET_DEFAULT_OWNER_TAG(void);
extern int far pascal C45_SETJUMP(void far *);
extern unsigned int far pascal POP_INPUT_CONTEXT(unsigned int);
extern unsigned int far pascal RESTORE_MALLOC_POOL_MARK(void);
extern void far pascal BEGIN_SESSION(char far *);
extern void far pascal COMPILE_C_SOURCE(char far *);
extern void far pascal PATH_PROCESS(char far *,unsigned int,unsigned int);
extern unsigned long far pascal C31_SET_MEMORY_LIMIT(unsigned long);
extern unsigned long far pascal C31_MEMORY_LIMIT(void);
extern void far pascal ADOPT_EXTERNAL_REGIONS(unsigned int,unsigned int);
extern void far CPP_REGION_START_MARK(void),CPP_REGION_END_MARK(void),INIT_END_C_START_MARK(void),C_REGION_END_MARK(void);
extern void far pascal SET_DEFAULT_OWNER_TAG(unsigned char);

/* Compiles one source file. Returns 0 on success, 2 when there were errors or the compile
   was abandoned by a long jump with code 2, 3 when it was abandoned with code 4. The
   variable is_object is misnamed: it is 1 when the file is compiled as C++ (-P given,
   OPTION_FLAGS not 0, or the extension is .cpp), and then the C++ front end runs
   (BEGIN_SESSION), else the C front end (COMPILE_C_SOURCE). INIT_OPTION gets a new heap
   owner tag for everything the compile allocates; option_state keeps the previous default
   tag so it can be restored at the end. ASM_OUTPUT_PATH (in the string pool) is the output
   file's name; when assembly was written PATH_PROCESS(path,1,0) runs TASM on it and deletes
   the .asm file. */
int far pascal COMPILE_ONE_FILE(char far *name)
{
    int option_state;
    char path[80];
    register int result;
    register int is_object;

    FNSPLIT(name,0,0,0,TOKEN_TEXT_BUFFER);
    /* 1.01: the whole byte is tested, where 2.0 tests bit 0 (-P). LG0A1 (DRVLINK.C) leaves
       bit 1 set after a .cpp file, so a .c file that follows one is compiled by the C++
       front end, in C mode (CPP_MODE 0); see tests/bugs/CAFTER.C. */
    if(OPTION_FLAGS || STRING_COMPARE(TOKEN_TEXT_BUFFER,STR_CPP)==0)
        is_object=1;
    else
        is_object=0;
    SAVE_MALLOC_POOL_MARK();
    INIT_OPTION=ALLOCATE_OWNER_TAG();
    *(OptionBlock *)SAVED_OPTION_BLOCK=*(OptionBlock *)OPTION_BLOCK;
    option_state=GET_DEFAULT_OWNER_TAG();
    result=C45_SETJUMP(ERROR_JUMP_BUFFER);
        /* Reached through a long jump. First close every open input file and macro
           context. Codes 2 and 4: give up on this file. Any other code (3): run the
           compile again, now writing assembly (COMPILER_MODE) and assembling it. */
    if(result!=0) {
        if(CURRENT_FILE_CONTEXT!=0) {
            while(POP_INPUT_CONTEXT(1)!=0)
                ;
        }
        if(result==2 || result==4) {
            FINISH_COMPILATION_HOOK(1);
            RESTORE_MALLOC_POOL_MARK();
            /* match: result=2 restates the value: TCC.EXE has this copy (mov si,2), and the
               later result=2 paths are cross-jumped into it. */
            if(result==2)
                result=2;
            else
                result=3;
        }
        else {
            FINISH_COMPILATION_HOOK(1);
            COMPILER_MODE=OPTION_COMPILE_VIA_ASM=1;
            if(is_object)
                BEGIN_SESSION(name);
            else
                COMPILE_C_SOURCE(name);
            if(ERROR_COUNT==0) {
                BEGIN_BACKEND_OUTPUT_HOOK();
                STRING_COPY(path,(char far *)MK_FP(STRING_POOL_SEG,ASM_OUTPUT_PATH));
            }
            FINISH_COMPILATION_HOOK(ERROR_COUNT);
            if(ERROR_COUNT!=0)
                result=2;
            else {
                result=0;
                PATH_PROCESS(path,1,0);
            }
        }
    }
        /* Normal first entry from C45_SETJUMP. With -Qs- (C31_MEMORY_OPTION 0; it is 1 by
           default) reserve 100000 bytes of conventional memory for overlay code (too little
           is fatal). The first compile also calls ADOPT_EXTERNAL_REGIONS (heap/RHAPI.C)
           with the segments of two placeholder overlays, which reads the overlays between
           them in one go, as many as fit: for C the C front end and most of the back end
           (ovr123 to ovr159), for C++ the back end's part of them (ovr136 to ovr159). */
    else {
        /* 1.01: the limit is counted in paragraphs: 6250 (186Ah) of them, and the
           reserve is shifted to bytes (F_LXLSH@ by 4). */
        if(C31_MEMORY_OPTION==0) {
            if(C31_SET_MEMORY_LIMIT(6250L)<6250L)
                REPORT_FATAL(MSG_OUT_MEMORY);
        }
        HEAP_RESERVE_BYTES=(6250L-C31_MEMORY_LIMIT())<<4;
        if(COMPILE_FILE_COUNT++==0) {
            /* The arguments are the segments of four placeholder overlays of one byte each,
               relocated by the linker (see ADOPT_EXTERNAL_REGIONS, heap/RHAPI.C). */
            if(is_object)
                ADOPT_EXTERNAL_REGIONS(FP_SEG(CPP_REGION_START_MARK),FP_SEG(CPP_REGION_END_MARK));
            else
                ADOPT_EXTERNAL_REGIONS(FP_SEG(INIT_END_C_START_MARK),FP_SEG(C_REGION_END_MARK));
        }
        if(is_object)
            BEGIN_SESSION(name);
        else
            COMPILE_C_SOURCE(name);
        if(ERROR_COUNT==0) {
            BEGIN_BACKEND_OUTPUT_HOOK();
            STRING_COPY(path,(char far *)MK_FP(STRING_POOL_SEG,ASM_OUTPUT_PATH));
        }
        FINISH_COMPILATION_HOOK(ERROR_COUNT);
        if(ERROR_COUNT!=0)
            result=2;
        else {
            result=0;
            if(OPTION_COMPILE_VIA_ASM!=0)
                PATH_PROCESS(path,1,0);
        }
    }
    SESSION_PHASE=0;
    *(OptionBlock *)OPTION_BLOCK=*(OptionBlock *)SAVED_OPTION_BLOCK;
    CURRENT_FILE_NAME=0;
    CURRENT_LINE=0;
    SET_DEFAULT_OWNER_TAG(option_state);
    return result;
}

extern void far pascal C45_LONGJUMP(void far *,int);

/* ---- MODE_FALLBACK (ovr100:0235) ---- */
/* Abandons the current compile: long-jumps to COMPILE_ONE_FILE with code mode. Called
   with 3 to restart the compile through the assembler. */
void far pascal MODE_FALLBACK(unsigned int mode)
{
    C45_LONGJUMP(ERROR_JUMP_BUFFER,mode);
}

extern void (far pascal *EMIT_DEPENDENCY_HOOK)(char far *);
extern unsigned int far pascal POOL_ALLOC(unsigned int far *,unsigned int);

/* ---- RECORD_SOURCE_NAME (ovr100:0249) ---- */
#define W(o) (*(unsigned int far *)MK_FP(STRING_POOL_SEG,(o)))

/* Notes CURRENT_FILE_NAME as a source file of this compile. Before the back end runs
   (SESSION_PHASE not 2) the name is appended to SOURCE_FILE_LIST, a list in the string pool
   (link word, then the text; W() reads a word there); BEGIN_BACKEND_PHASE later hands the
   whole list to EMIT_DEPENDENCY_HOOK. Once the back end runs the name goes to
   EMIT_DEPENDENCY_HOOK at once. */
void far pascal RECORD_SOURCE_NAME(void)
{
    register unsigned int link;
    register unsigned int node;

    /* 1.01: 2.0 first notes the name for its precompiled header here. */
    if(SESSION_PHASE==2) {
        STRING_COPY(BCC_DEBUG_NAME,(char far *)MK_FP(STRING_POOL_SEG,CURRENT_FILE_NAME));
        EMIT_DEPENDENCY_HOOK(BCC_DEBUG_NAME);
    }
    else {
        node=POOL_ALLOC(&STRING_POOL_SEG,STRING_LENGTH((char far *)MK_FP(STRING_POOL_SEG,CURRENT_FILE_NAME))+3);
        W(node)=0;
        STRING_COPY((char far *)MK_FP(STRING_POOL_SEG,node+STRPOOL_SRCLIST_NAME),(char far *)MK_FP(STRING_POOL_SEG,CURRENT_FILE_NAME));
        if(SOURCE_FILE_LIST==0)
            SOURCE_FILE_LIST=node;
        else {
            link=SOURCE_FILE_LIST;
            while(W(link)!=0)
                link=W(link);
            W(link)=node;
        }
    }
}
#undef W

/* ---- RESET_WARNINGS_TO_DEFAULT (ovr100:02D7) ---- */

/* Sets the on/off state of all 59 warnings (WARNING_SWITCH_STATE) from the defaults kept in
   WARNING_SWITCH_TABLE. Each table entry is 4 bytes: the 3-letter -w code and the default
   state. */
/* 1.01: 59 warnings (cmp si,3Ah), 60 in 2.0. */
void far pascal RESET_WARNINGS_TO_DEFAULT(void)
{
    register int i;

    for(i=0;i<=58;i++)
        WARNING_SWITCH_STATE[i]=WARNING_SWITCH_TABLE[i*4+3];
}

/* ---- SAVE_WARNINGS_AS_DEFAULT (ovr100:02F6) ---- */

/* The reverse: makes the current warning states the defaults, so the -w options from
   the command line and configuration file hold for every file. */
void far pascal SAVE_WARNINGS_AS_DEFAULT(void)
{
    register int i;

    for(i=0;i<=58;i++)     /* 1.01: 59 warnings */
        WARNING_SWITCH_TABLE[i*4+3]=WARNING_SWITCH_STATE[i];
}

static int near pascal DISPATCH_OPTION_TABLE(Option near *option,char far *argument);

/* ---- APPLY_OPTION (ovr100:0315) ---- */
extern Option  COMMAND_OPTION_TABLE[];

/* Applies one option word (argument has no leading '-'). Returns nonzero when the option
   was accepted, 0 when it is unknown or bad. pass selects which options act now:
   0xFFFF (-1) only -I and -L, 0 everything except -I and -L, any other value (1, from the
   configuration file) everything; skipped options count as accepted. */
/* 1.01: pass is read from the stack (no register parameter). */
int far pascal APPLY_OPTION(char far *argument,unsigned int pass)
{
    if(*argument=='I' || *argument=='L') {
        if(pass==0)
            return 1;
    }
    else if(pass==-1)
        return 1;
    return DISPATCH_OPTION_TABLE(COMMAND_OPTION_TABLE,argument);
}

/* ---- DISPATCH_OPTION_TABLE (ovr100:034B) ---- */

/* Runs every row of the table option whose letter is argument[0] and whose level is at
   least SESSION_PHASE (so options with a low level are refused inside a compile). Returns
   0 as soon as a handler refuses, else 1 if any row matched, 0 if none did. */
static int near pascal DISPATCH_OPTION_TABLE(Option near *option,char far *argument)
{
    int found;

    found=0;
    while(option->handler!=0) {
        if(option->letter==*argument && option->level>=SESSION_PHASE) {
            if(option->handler(option,argument+1)==0)
                return 0;
            found=1;
        }
        option++;
    }
    return found;
}

/* ---- HANDLE_FLAG_OPTION (ovr100:0395) ---- */

/* Byte flag: "x" or "x+" sets it to 1, "x-" to 0. "x." (only inside a compile)
   stores the current value into SAVED_OPTION_BLOCK at the same offset, so that the value
   stays after the compile instead of being undone. Anything else is refused. */
static int near pascal HANDLE_FLAG_OPTION(Option near *option,char far *argument)
{
    int offset;

    switch(*argument) {
    case '-':
        *(char near *)option->variable=0;
        break;
    case 0:
    case '+':
        *(char near *)option->variable=1;
        break;
    case '.':
        if(SESSION_PHASE==0)
            return 0;
        offset=(char near *)option->variable-OPTION_BLOCK;
        SAVED_OPTION_BLOCK[offset]=*(char near *)option->variable;
        break;
    default:
        return 0;
    }
    return 1;
}
/* ---- HANDLE_NEGATED_FLAG_OPTION (ovr100:03F8) ---- */

/* Like HANDLE_FLAG_OPTION for options whose flag means the opposite: "x" or "x+"
   clears the byte, "x-" sets it. */
static int near pascal HANDLE_NEGATED_FLAG_OPTION(register Option near *option,char far *argument)
{
    switch(*argument) {
    case '-':
        *(char near *)option->variable=1;
        break;
    case 0:
    case '+':
        *(char near *)option->variable=0;
        break;
    default:
        return 0;
    }
    return 1;
}

/* ---- HANDLE_WARNING_OPTION (ovr100:0444) ---- */

/* -w options: "-w" / "-w-" turn all warnings on or off; "-wxxx" / "-w-xxx" one warning
   by its 3-letter code; "-w." (inside a compile) all warnings back to their defaults and
   "-w.xxx" one warning back to its default. */
static int near pascal HANDLE_WARNING_OPTION(Option near *option,char far *argument)
{
    unsigned char far *entry;
    int value;
    char first;
    register int i;

    first=*argument;
    if(*argument=='-') {
        value=0;
        argument++;
    }
    else if(*argument=='.') {
        if(SESSION_PHASE==0)
            return 0;
        argument++;
    }
    else {
        if(*argument=='+')
            argument++;
        value=1;
    }
    if(*argument==0) {
        if(first=='.')
            RESET_WARNINGS_TO_DEFAULT();
        else {
            for(i=0,entry=WARNING_SWITCH_TABLE;*entry!=0;entry+=4,i++)
                WARNING_SWITCH_STATE[i]=value;
        }
    }
    else {
        for(i=0,entry=WARNING_SWITCH_TABLE;*entry!=0;entry+=4,i++) {
            if(argument[0]==entry[0] && argument[1]==entry[1] && argument[2]==entry[2])
                WARNING_SWITCH_STATE[i]=(first=='.') ? entry[3] : value;
        }
    }
    return 1;
}

/* ---- RESTORE_OPTION_DEFAULT (ovr100:052B) ---- */

/* Same as the "." case of HANDLE_FLAG_OPTION: keeps the current value of the option byte
   past the end of the compile. Refused outside a compile. */
static int near pascal RESTORE_OPTION_DEFAULT(Option near *option,char far *argument)
{
    int offset;

    if(SESSION_PHASE==0)
        return 0;
    offset=(char near *)option->variable-OPTION_BLOCK;
    SAVED_OPTION_BLOCK[offset]=*(char near *)option->variable;
    return 1;
}

/* ---- HANDLE_SUBTABLE_OPTION (ovr100:055A) ---- */

/* For multi-letter options: the row's variable is a second option table, searched with
   the next letter. */
/* 1.01: option is not a register parameter (mov bx,[bp+8]). */
static int near pascal HANDLE_SUBTABLE_OPTION(Option near *option,char far *argument)
{
    return DISPATCH_OPTION_TABLE((Option near *)option->variable,argument);
}

/* ---- SET_OPTION_VALUE (ovr100:0572) ---- */

/* Stores the row's fixed value into its byte variable (for example a memory model). */
static int near pascal SET_OPTION_VALUE(register Option near *option,char far *argument)
{
    *(char near *)option->variable=option->value;
    return 1;
}

/* ---- IGNORE_OPTION (ovr100:058B) ---- */
/* Accepts the option and does nothing (handler of an option row that is ignored). */
static int near pascal IGNORE_OPTION(Option near *option,char far *argument)
{
    return 1;
}

/* ---- SET_STRING_OPTION (ovr100:0597) ---- */

/* Stores a MALLOC copy of the rest of the word into the row's far-pointer variable
   (file and directory names such as -o, -n, -e). */
/* 1.01: option is not a register parameter (mov bx,[bp+8]). */
static int near pascal SET_STRING_OPTION(Option near *option,char far *argument)
{
    char far *copy;

    copy=(char far *)MALLOC(STRING_LENGTH(argument)+1);
    STRING_COPY(copy,argument);
    *(char far * near *)option->variable=copy;
    return 1;
}

extern char  _CTYPE[];

/* ---- SET_BYTE_NUMBER_OPTION (ovr100:05E2) ---- */
#define isdigit(c) (_CTYPE[(c)+1]&2)

/* Decimal number option stored into a byte; refused if not a number or above the row's
   value (the maximum). The number is converted twice; the first result is only for the
   range check. */
static int near pascal SET_BYTE_NUMBER_OPTION(register Option near *option,char far *argument)
{
    unsigned int number;

    if(!isdigit(*argument))
        return 0;
    number=RTL_ATOL(argument);
    if(option->value<number)
        return 0;
    *(char near *)option->variable=RTL_ATOL(argument);
    return 1;
}

/* 1.01: 2.0 has a handler for word-sized number options here. */

typedef struct NameEntry NameEntry;

/* ---- ADD_NAME_LIST_OPTION (ovr100:0630) ---- */
struct NameEntry {
    NameEntry far *next;
    char text[1];
};
extern NameEntry far *ARGUMENT_LIST;
extern NameEntry far *ARGUMENT_LIST_TAIL;

/* Appends the text to ARGUMENT_LIST, the list of extra TASM arguments that PATH_PROCESS
   (DRVLINK.C) adds; the text "-" alone empties the list. A node is a far link (4 bytes)
   and the text, hence MALLOC(length+5). */
static int near pascal ADD_NAME_LIST_OPTION(Option near *option,char far *argument)
{
    NameEntry far *entry;

    if(argument[0]=='-' && argument[1]==0)
        ARGUMENT_LIST=0;
    else {
        entry=(NameEntry far *)MALLOC(STRING_LENGTH(argument)+5);
        if(ARGUMENT_LIST!=0)
            ARGUMENT_LIST_TAIL->next=entry;
        else
            ARGUMENT_LIST=entry;
        ARGUMENT_LIST_TAIL=entry;
        entry->next=0;
        STRING_COPY(entry->text,argument);
    }
    return 1;
}

/* 1.01: -P is a plain flag option (see COMPILE_ONE_FILE); 2.0 has a handler here, since its
   -P also takes a default extension. */

/* ---- BCC_SET_OPTION_LIBRARY (ovr100:06D2) ---- */
/* match: the pragmas switch to -G and no line records for BCC_SET_OPTION_LIBRARY, then back
   to the unit's options. */
#pragma option -G -y-
extern char LINKER_SWITCH_FLAGS[];
#define isalnum(c) (_CTYPE[(c)+1]&14)
#define isalpha(c) (_CTYPE[(c)+1]&12)
#define islower(c) (_CTYPE[(c)+1]&8)
/* -l: linker switches for RUN_LINKER. "-l-" clears them all. Otherwise each character
   (optionally preceded by '-' to turn it off) sets a flag: LINKER_SWITCH_FLAGS holds 36
   bytes, a..z at 0..25 and 0..9 at 26..35; an upper-case letter counts as its lower case
   (TOLOWER). "y?" sets the /y? flag (LINKER_Y_SWITCH_FLAGS, indexed by the lower-case
   letter). Setting /m or /s (map file) clears /x (no map). */
/* 1.01: 2.0 keeps separate flags for upper-case letters and adds /T? switches. */
static int near pascal BCC_SET_OPTION_LIBRARY(Option near *option, char far *argument)
{
    int value;
    register int index;

    if (argument[0] == '-' && argument[1] == 0) {
        RTL_MEMSET(LINKER_SWITCH_FLAGS, 0, 36);
        RTL_MEMSET(LINKER_Y_SWITCH_FLAGS + 'a', 0, 26);
    }
    else {
        while (*argument != 0) {
            value = 1;
            if (*argument == '-') {
                value = 0;
                argument++;
            }
            if (!isalnum(*argument))
                return 0;
            if (isalpha(*argument)) {
                if (*argument == 'y') {
                    argument++;
                    if (isalpha(*argument))
                        LINKER_Y_SWITCH_FLAGS[TOLOWER(*argument)] = value;
                    else {
                        /* match: an empty statement keeps the compiler from threading this
                           jump (a separate jmp, as in TCC.EXE). */
                        (void)0;
                        goto next_library_character;
                    }
                }
                else {
                    /* add ax,0FF9Fh: a negative addend (- 'a' gives sub ax,61h). */
                    index = TOLOWER(*argument) + -'a';
                    goto set_library_flag;
                }
            }
            else {
                index = *argument - '0' + 26;
set_library_flag:
                LINKER_SWITCH_FLAGS[index] = value;
                if (LINKER_SWITCH_FLAGS[12] != 0 || LINKER_SWITCH_FLAGS[18] != 0)
                    LINKER_SWITCH_FLAGS[23] = 0;
            }
next_library_character:
            argument++;
        }
    }
    return 1;
}
#pragma option -G- -y

void far pascal ADD_COMMAND_LINE_MACRO(char far *name, char far *value);

/* ---- DEFINE_MACROS_OPTION (ovr100:07DA) ---- */
/* -Dname, -Dname=value, several separated by ';' (a backslash protects the next
   character from being taken as a separator). Each one goes to ADD_COMMAND_LINE_MACRO;
   a name without "=" gets STR_EMPTY_MACRO_VALUE. The argument text is cut in place. */
static int near pascal DEFINE_MACROS_OPTION(Option near *option, char far *argument)
{
    char far *name;
    char far *value;
    char far *cursor;

    cursor = argument;
    while (*cursor != 0) {
        do {
            if (*cursor == ';') {
                *cursor = 0;
                cursor++;
                break;
            }
            if (*cursor == '\\' && cursor[1] != 0)
                cursor += 2;
            else
                cursor++;
        } while (*cursor != 0);
        value = STR_EMPTY_MACRO_VALUE;
        name = argument;
        while (*argument != 0) {
            if (*argument == '=') {
                *argument = 0;
                argument++;
                value = argument;
                break;
            }
            argument++;
        }
        ADD_COMMAND_LINE_MACRO(name, value);
        argument = cursor;
    }
    return 1;
}

void far pascal REMOVE_COMMAND_LINE_MACRO(char far *name);

/* ---- UNDEFINE_MACRO_OPTION (ovr100:0897) ---- */
/* -Uname: removes name from the -D list. */
static int near pascal UNDEFINE_MACRO_OPTION(Option near *option, char far *argument)
{
    REMOVE_COMMAND_LINE_MACRO(argument);
    return 1;
}

/* ---- BCC_SET_OPTION_INCLUDE (ovr100:08AE) ---- */
/* match: the pragmas switch to -G and no line records for the two functions below, then
   back to the unit's options. */
#pragma option -G -y-
typedef struct PathNode PathNode;
extern PathNode far *INCLUDE_DIR_LIST;
extern PathNode far *SEARCH_LIST;
static void near pascal BCC_ADD_PATHS(char far *,PathNode far * far *);
/* -I dirs: adds the directories to INCLUDE_DIR_LIST and points INCLUDE_OPTION_TEXT_PTR
   at STR_INCLUDE_GIVEN_MARK, probably to note that -I was given. */
static int near pascal BCC_SET_OPTION_INCLUDE(Option near *option,char far *argument)
{
    BCC_ADD_PATHS(argument,&INCLUDE_DIR_LIST);
    INCLUDE_OPTION_TEXT_PTR=STR_INCLUDE_GIVEN_MARK;
    return 1;
}
/* -L dirs: adds the directories to SEARCH_LIST, used by FIND_FILE in DRVLINK.C. */
static int near pascal BCC_SET_OPTION_LIBRARY_PATH(Option near *option,char far *argument)
{
    BCC_ADD_PATHS(argument,&SEARCH_LIST);
    return 1;
}
#pragma option -G- -y

static char far *near pascal BCC_COPY_PATH(char far *path);

/* ---- BCC_ADD_PATHS (ovr100:08EC) ---- */
/* match: the same pragmas as above for BCC_ADD_PATHS. */
#pragma option -G -y-

struct PathNode {
    int kind;
    PathNode far *next;
    char far *path;
};
/* Splits argument at ';' (in place) and pushes each directory, with a trailing
   backslash added by BCC_COPY_PATH, onto the front of *list. The lists therefore come out
   reversed; BCC_REVERSE_PATHS puts them back in command-line order once all options are
   read. A node is 10 bytes: kind word, far next link, far path. */
static void near pascal BCC_ADD_PATHS(char far *argument,PathNode far * far *list)
{
    PathNode far *node;
    char far *cursor;
    cursor=argument;
    while(*argument!=0) {
        while(*cursor!=0 && *cursor!=';') cursor++;
        if(*cursor!=0) {
            *cursor=0;
            cursor++;
        }
        node=(PathNode far *)MALLOC(10);
        node->path=BCC_COPY_PATH(argument);
        node->next=*list;
        *list=node;
        argument=cursor;
    }
}
#pragma option -G- -y

typedef struct DefineNode DefineNode;

/* ---- ADD_COMMAND_LINE_MACRO (ovr100:0987) ---- */
struct DefineNode {
    DefineNode far *next;
    char name[1];
};
extern DefineNode far *DEFINE_LIST_TAIL;
extern DefineNode far *DEFINE_LIST_HEAD;
/* Adds a -D macro to the list (DEFINE_LIST_HEAD/TAIL). A node holds the far link, the
   name and 0, then the value followed by the byte FBh and 0; FBh probably marks the end
   of a macro body as the preprocessor stores it. A second -D of the same name with the
   same value is ignored; with another value it warns "Redefinition of name is not
   identical" and keeps the first. */
void far pascal ADD_COMMAND_LINE_MACRO(char far *name, char far *value)
{
    DefineNode far *node;
    char far *text;
    char far *other;

    for (node = DEFINE_LIST_HEAD; node != 0; node = node->next) {
        if (COMPARE_NAME(name, node->name) == 0) {
            text = node->name;
            text += STRING_LENGTH(text) + 1;
            other = value;
            while (*text == *other) {
                text++;
                other++;
            }
            if (*text == '\xFB' && text[1] == 0 && *other == 0)
                return;
            REPORT_WARNING(MSG_REDEFINITION_NOT, name);
            return;
        }
    }
    node = (DefineNode far *)MALLOC(STRING_LENGTH(name) + STRING_LENGTH(value) + 7);
    text = node->name;
    STRING_COPY(text, name);
    text += STRING_LENGTH(text) + 1;
    STRING_COPY(text, value);
    text += STRING_LENGTH(text);
    *text++ = '\xFB';
    *text = 0;
    if (DEFINE_LIST_HEAD != 0)
        DEFINE_LIST_TAIL->next = node;
    else
        DEFINE_LIST_HEAD = node;
    DEFINE_LIST_TAIL = node;
    node->next = 0;
}

/* ---- REMOVE_COMMAND_LINE_MACRO (ovr100:0B0E) ---- */

/* Unlinks the first -D node named name, if any. The node is not freed. */
void far pascal REMOVE_COMMAND_LINE_MACRO(char far *name)
{
    DefineNode far *node;
    DefineNode far *previous;

    previous = 0;
    for (node = DEFINE_LIST_HEAD; node != 0; node = node->next) {
        if (COMPARE_NAME(name, node->name) == 0) {
            if (previous != 0)
                previous->next = node->next;
            else
                DEFINE_LIST_HEAD = node->next;
            return;
        }
        previous = node;
    }
}

/* ---- BCC_REVERSE_PATHS (ovr100:0B9B) ---- */
/* match: the same pragmas for BCC_REVERSE_PATHS. */
#pragma option -G -y-

/* Reverses INCLUDE_DIR_LIST and SEARCH_LIST in place (see BCC_ADD_PATHS). Called once
   from RMAIN13C. */
void pascal far BCC_REVERSE_PATHS(void)
{
    PathNode far *node;
    PathNode far *next;

    node = INCLUDE_DIR_LIST;
    INCLUDE_DIR_LIST = 0;
    while (node != 0) {
        next = node->next;
        node->next = INCLUDE_DIR_LIST;
        INCLUDE_DIR_LIST = node;
        node = next;
    }
    node = SEARCH_LIST;
    SEARCH_LIST = 0;
    while (node != 0) {
        next = node->next;
        node->next = SEARCH_LIST;
        SEARCH_LIST = node;
        node = next;
    }
}
#pragma option -G- -y

/* ---- BCC_COPY_PATH (ovr100:0C5D) ---- */
/* Returns a MALLOC copy of the directory path with a backslash added, unless the path is
   empty or already ends in '/', '\' or ':'. */
static char far *near pascal BCC_COPY_PATH(char far *path)
{
    char far *copy;
    int extra;

    copy = path + STRING_LENGTH(path);
    if (copy == path || copy[-1] == '/' || copy[-1] == '\\' || copy[-1] == ':')
        extra = 0;
    else
        extra = 1;
    copy = (char far *)MALLOC(STRING_LENGTH(path) + extra + 1);
    STRING_COPY(copy, path);
    if (extra)
        STRING_APPEND(copy, STR_BACKSLASH);
    return copy;
}

/* ---- OPEN_INCLUDE_FILE (ovr100:0CFA) ---- */

extern unsigned int far pascal OPEN_SOURCE_FILE(char far *);
/* Tries to open name in each -I directory in turn (the name is built in TOKEN_TEXT_BUFFER).
   Returns 1 when one opened, 0 when none did. */
int far pascal OPEN_INCLUDE_FILE(char far *name)
{
    PathNode far *node;

    for (node = INCLUDE_DIR_LIST; node != 0; node = node->next) {
        STRING_COPY(TOKEN_TEXT_BUFFER, node->path);
        STRING_APPEND(TOKEN_TEXT_BUFFER, name);
        if (OPEN_SOURCE_FILE(TOKEN_TEXT_BUFFER))
            return 1;
    }
    return 0;
}

/* ---- DEFINE_COMMAND_LINE_MACROS (ovr100:0D62) ---- */

extern unsigned int far pascal MACRO_DEFINE(char far *,char far *,signed char,unsigned int);
/* Defines every -D macro in the preprocessor at the start of a compile (called from
   OPEN_SESSION_SOURCE in INITPOOL.C). The value text follows the name's 0. */
void far pascal DEFINE_COMMAND_LINE_MACROS(void)
{
    DefineNode far *node;
    char far *text;

    for (node = DEFINE_LIST_HEAD; node != 0; node = node->next) {
        text = node->name;
        MACRO_DEFINE(text, text + STRING_LENGTH(text) + 1, -1, 0);
    }
}

/* ---- HANDLE_EMS_OPTION (ovr100:0DC2) ---- */

/* EMS use: "-" no EMS (EMS_PAGE_LIMIT -1), empty use all (0), "=n" use n KB, stored in
   16 KB pages rounded up; "=0" means none. */
/* 1.01: only "-" and empty; there is no "=n" form (no case '=' in the switch). */
static int near pascal HANDLE_EMS_OPTION(Option near *option, char far *argument)
{
    switch (*argument) {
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

/* ---- HANDLE_EXT_MEMORY_OPTION (ovr100:0DF4) ---- */
/* Extended memory use: "-" none (EXT_MEMORY_BASE -1), empty all (limit and bank size 0),
   "=n" sets the limit to (n+1024) KB in bytes, probably the top address with the first
   megabyte included, and the bank size to -1. Anything else is refused. */
/* 1.01: "=n" only; there is no ",m" bank size. */
static int near pascal HANDLE_EXT_MEMORY_OPTION(Option near *option, char far *argument)
{
    switch (*argument) {
    case '=':
        argument++;
        if (isdigit(*argument)) {
            EXT_MEMORY_BASE = (RTL_ATOL(argument) + 1024) << 10;
            EXT_MEMORY_BANK_SIZE = -1L;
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
