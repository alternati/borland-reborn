/* rmain13c.c: from tc101/tcc/src/driver/RMAIN13C.C (resident, seg001): LINE_HOOK is where TCC
   stops after a Ctrl-Break (the handler only sets CTRL_BREAK_SEEN; the lexer and two long code
   generator loops test it at points where the data is consistent): the Ctrl-C cleanup
   (RCTRL23), then EXIT(100h), whose low byte 0 is the DOS exit code.  EXIT restores the
   Ctrl-Break vector saved at start-up and ends the program through C0_TERMINATE (DOS 4Ch with
   the status's low byte); unlike the C library's exit it runs no atexit functions and flushes
   nothing.  (bc20/port/src/rtl/rinit.c translates 2.0's RINIT.C and REXIT09F.C.)

   Carried from bc20/port/src/rtl/rinit.c, TCC.EXE's code being BCC.EXE's (tools/carrylist.py):
   LINE_HOOK (the source the same); the file's other functions are not translated yet.

   Stage 10c part 3 carries, TCC.EXE's code being close to BCC.EXE's (carry.tsv: similar):
   EXIT (the same but for names and constants).

   1.01: EXIT sets the vector with RTL_SETVECT: 1.01 has no RVECSET wrapper;
   SAVED_INT1B_VECTOR is TCC's (DS:58A2; bc20/port's C named BCC's 5C9E).

   Stage 10c part 4 carries RUN_PROGRAM: RTL_SETVECT (no RVECSET), TCC's saved vectors
   (DS:589A, 589E, 58A2) and handlers (0000:0119, 003D:0004, 003D:006F).

   Stage 10d writes COMPILER_MAIN_ENTRY (1.01's name for 2.0's RMAIN13C) from 1.01's source.
   RCTRL23 and RIRQ1B, the Ctrl-C and Ctrl-Break handlers, are not translated, as in
   bc20/port (interrupt handlers; the platform layer's business, stage 10e). */
#include "port.h"
#include "data.h"
#include "protos.h"
#include "msg.h"
#include "variadic.h"

#define ENVIRONMENT_SEG W(ENVIRONMENT_SEG_P)
#define SAVED_INT23_VECTOR D(DSPTR(0x589A))   /* TCC: next to INT18/1B (58A2), seen in RUN_PROGRAM */
#define SAVED_INT18_VECTOR D(DSPTR(0x589E))     /* TCC (symbols.tsv; BCC 5C9A) */
#define CODE_LABEL(seg, off) MK_FP((seg) + (DGROUP - DGROUP_PARA), (off))
#define C0_INT_DISPATCH_HANDLER CODE_LABEL(0x0000, 0x0119)
#define CTRL_C_HANDLER_ENTRY CODE_LABEL(0x003D, 0x0004)
#define CTRL_BREAK_HANDLER_ENTRY CODE_LABEL(0x003D, 0x006F)

void LINE_HOOK(void)
{
    RCTRL23();
    EXIT(0x100);
}


void EXIT(i16 status)
{
    RTL_SETVECT(0x1B, SAVED_INT1B_VECTOR);   /* 1.01: no RVECSET wrapper */
    C0_TERMINATE(status);
}

#define COMPILER_MODE B(COMPILER_MODE_P)
#define OPTION_OVERLAY_CODE SB(OPTION_OVERLAY_CODE_P)
#define OPTION_COMPILE_VIA_ASM SB(OPTION_COMPILE_VIA_ASM_P)
/* a far pointer (RMAIN13C.C), where globals.h reads a word */
#undef OPTION_OBJECT_NAME
#define OPTION_OBJECT_NAME D(OPTION_OBJECT_NAME_P)

/* TCC's main function, called far by the start-up code (C0.ASM, cdecl) with argc and argv,
   and so the top of the whole program.  Never returns: it ends in EXIT.  Stage 10d, from
   1.01's source with bc20/port's RMAIN13C beside it.  1.01: public under this name (2.0:
   RMAIN13C); the vectors are hooked with RTL_GETVECT/RTL_SETVECT directly (2.0:
   RVECGET/RVECSET); the file loop passes every option argument over (2.0 applies a -v met
   between files and keeps OPTION_SOURCE_DEBUG around the loop).  argc and argv have their
   addresses taken (EXPAND_RESPONSE_FILES rewrites them), so they live in TCC's frame layout:
   8 bytes of locals, the saved BP and the far return address, then argc at bp+6 and argv at
   bp+8 */
void COMPILER_MAIN_ENTRY(i16 argc_value, farptr argv_value)
{
    farptr v = scratch_alloc(0x14);
    farptr argc_p = fp_add(v, 0x0E), argv_p = fp_add(v, 0x10);
#define argc SW(argc_p)
#define argv D(argv_p)
    argc = argc_value;
    argv = argv_value;
    farptr vector = RTL_GETVECT(0x18);
    SAVED_INT18_VECTOR = vector;
    RTL_SETVECT(0x18, C0_INT_DISPATCH_HANDLER);
    RTL_GETDATE(CURRENT_DATE_P);
    RTL_GETTIME(CURRENT_TIME_P);
    WRITE_STDOUT_STRING(STR_BORLAND_C_VERSION_2_0_P);
    if (argc == 1)
        PRINT_USAGE_AND_EXIT();
    vector = RTL_GETVECT(0x23);
    SAVED_INT23_VECTOR = vector;
    RTL_SETVECT(0x23, CTRL_C_HANDLER_ENTRY);
    vector = RTL_GETVECT(0x1B);
    SAVED_INT1B_VECTOR = vector;
    RTL_SETVECT(0x1B, CTRL_BREAK_HANDLER_ENTRY);
    /* the default heap size: all paragraphs between the heap start and end; -#n replaces
       it */
    HEAP_SIZE_PARAS = HEAP_END_SEG - HEAP_START_SEG;
    RARGV0F0(argv);
    INIT_MEMORY_MANAGER();
    EXPAND_RESPONSE_FILES(argc_p, argv_p);
    READ_CONFIG_AND_ARGS(argc, argv);
    INIT_EMS_EXT_BANKS();
    /* -o name: the default extension added when the name has none: .asm when compiling to
       assembly only (-S), else .obj */
    if (OPTION_OBJECT_NAME) {
        farptr name = ADD_DEFAULT_EXTENSION(OPTION_OBJECT_NAME,
                                            !OPTION_COMPILE_VIA_ASM && COMPILER_MODE != 0 ? STR_ASM_P : STR_OBJ_P);
        OPTION_OBJECT_NAME = name;
    }
    if (OPTION_LINK_OVERLAY != 0 && !OPTION_OVERLAY_CODE)
        OPTION_OVERLAY_CODE = 1;
    BCC_REVERSE_PATHS();
    /* skip the program name and the leading options (already applied); at least one file
       name must follow */
    --argc;
    argv = fp_add(argv, 4);
    while (argc > 0 && (SB(D(argv)) == '-' || SB(D(argv)) == '+')) {
        argv = fp_add(argv, 4);
        --argc;
    }
    if (argc == 0)
        FATAL_EXIT(MSG_NO_FILE_NAMES_GIVEN);
    i16 saved_count = argc;
    farptr saved_argv = argv;
    /* every file argument in order; options are passed over */
    while (argc > 0) {
        if (SB(D(argv)) != '-')
            PROCESS_FILE_ARGUMENT(D(argv));
        argv = fp_add(argv, 4);
        --argc;
    }
    /* the link step sees the full argument list again */
    RUN_LINKER(saved_count, saved_argv);
    i32 available = HEAP_SPACE_BELOW_LIMIT() - HEAP_RESERVE_BYTES;
    if (MIN_FREE_HEAP > available)
        MIN_FREE_HEAP = available;
    if (MIN_FREE_HEAP < 0)
        MIN_FREE_HEAP = 0;
    RTL_DPRINTF(STR_AVAILABLE_MEMORY_P, (long)MIN_FREE_HEAP);
    SHUTDOWN_HEAP_BANKS();
    EXIT(COMPILE_FAILED != 0);
#undef argc
#undef argv
}

/* RDRV388.C: runs pathname (searched along PATH) with the command tail command, for TASM
   (-B and .ASM files) or TLINK.  On entry command[0] is a spare byte and the text starts at
   command+1; the first byte is filled with the text length, as DOS wants in a command tail.
   Because BCC holds almost all of conventional memory as its far heap, it first shrinks
   that memory and puts back the original DOS vectors for interrupts 1Bh, 23h and 18h, so
   the child sees a normal machine; afterwards BCC's own handlers go back and the heap
   regrows.  Returns the DOS exit status of the child (low byte the child's code, high byte
   how it ended).  The EXEC parameter block (environment, far command tail, two far FCB
   pointers) sits at bp-12h in BCC's frame */
static void cannot_execute(farptr pathname)
{
    OPTION_ERROR_LIMIT = 0;
    OPTION_WARNING_LIMIT = 0;
    REPORT_ERROR(MSG_UNABLE_EXECUTE_COMMAND, pathname);
    SHUTDOWN_HEAP_BANKS();
    EXIT(1);
}

/* 1.01: the vectors are set with RTL_SETVECT (no RVECSET wrapper) */
i16 RUN_PROGRAM(farptr pathname, farptr command)
{
    u16 mark = scratch_mark();
    farptr block = scratch_alloc(0x12);
    B(command) = (u8)STRING_LENGTH(fp_add(command, 1));
    RTL_MEMSET(block, 0, 14);
    W(block) = ENVIRONMENT_SEG;
    D(fp_add(block, 2)) = command;
    farptr searched = RTL_SEARCHPATH(pathname);
    if (!searched)
        cannot_execute(pathname);
    SHRINK_MEMORY_FOR_EXEC();
    RTL_SETVECT(0x1B, SAVED_INT1B_VECTOR);
    RTL_SETVECT(0x23, SAVED_INT23_VECTOR);
    RTL_SETVECT(0x18, SAVED_INT18_VECTOR);
    i16 status = RTL_EXEC(searched, 0, block);
    RTL_SETVECT(0x18, C0_INT_DISPATCH_HANDLER);
    RTL_SETVECT(0x23, CTRL_C_HANDLER_ENTRY);
    RTL_SETVECT(0x1B, CTRL_BREAK_HANDLER_ENTRY);
    RESTORE_MEMORY_AFTER_EXEC();
    /* high byte 1: the child ended by Ctrl-C, 2: by a critical error; BCC stops as well */
    if ((status & 0xFF00) == 0x100 || (status & 0xFF00) == 0x200) {
        SHUTDOWN_HEAP_BANKS();
        EXIT(1);
    }
    /* negative: the EXEC call itself failed (not enough memory, bad file) */
    if (status < 0)
        cannot_execute(pathname);
    scratch_release(mark);
    return status;
}
