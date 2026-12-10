/* target: seg001_RMAIN13C */
/* opts: -mm -G -O -Z -p -a -u- */
/* Role: driver: the compiler's main function, running TASM/TLINK, the Ctrl-C and
   Ctrl-Break handlers, EXIT and the Ctrl-Break line hook. Entry points: EXIT, LINE_HOOK,
   COMPILER_MAIN_ENTRY, RUN_PROGRAM. Map of all sources: docs/SOURCE-MAP.md. */
/* 1.01: one object holds seg001:0004..0457, bc20's rtl/RCTRL23.C, rtl/REXIT09F.C,
   rtl/RINIT.C, rtl/RIRQ1B.C, rtl/RARGV0F0.C, driver/RMAIN13C.C and driver/RDRV388.C in
   that order. The calls show it: LINE_HOOK calls RCTRL23 and EXIT, COMPILER_MAIN_ENTRY
   calls RARGV0F0 and EXIT, and RUN_PROGRAM calls EXIT, all with push cs; call near
   (seg001:0061, 0069, 0183, 02F7, 0379, 041F, 044A), the compiler's call to a far
   function of the same file; RARGV0F0 is static. (2.0 builds the files apart and joins
   them through context lines.) The handlers are installed by extern names
   (CTRL_C_HANDLER_ENTRY, CTRL_BREAK_HANDLER_ENTRY: mov ax,seg; mov ax,offset, where a
   function of this file gives push cs), as in 2.0.
   Overview of the first part (bc20's RCTRL23.C, REXIT09F.C and RINIT.C):
   RCTRL23 is the Ctrl-C (INT 23h) handler and emergency cleanup: RMAIN13C installs it as
   the INT 23h vector, and RUN_PROGRAM (RDRV388.C) takes it out while TASM or TLINK runs.
   It puts back the INT 18h and INT 1Bh vectors saved at startup, closes and deletes a
   half-written output file (DISCARD_OUTPUT_FILE, RFILEIO.C) and releases the EMS and
   extended memory banks (SHUTDOWN_HEAP_BANKS), then returns far with the carry flag set;
   DOS takes a far return with carry set from an INT 23h handler as "abort the program".
   EXIT puts back the INT 1Bh vector and ends the program through C0_TERMINATE (DOS 4Ch;
   only the low byte of status reaches DOS). LINE_HOOK is what BCC does after Ctrl-Break:
   the INT 1Bh handler (RIRQ1B.C) only sets CTRL_BREAK_SEEN, and the lexer and two long
   code generator loops test the flag and call LINE_HOOK at a safe point; it runs the
   Ctrl-C cleanup, ignoring the carry, and ends with EXIT(0x100) (DOS exit code 0).
   1.01 has no RVECSET wrapper (2.0's DOS-extender path): the vectors are set with
   RTL_SETVECT directly (call far seg026:0017). */
#include <dos.h>
#include "DATA.H"
#include "HEAP.H"
#include "MSG.H"
typedef void far *RawAddress;
extern RawAddress SAVED_INT18_VECTOR;
extern void interrupt (far *SAVED_INT1B_VECTOR)(void);   /* 1.01: DS:58A2 */
extern void far pascal RTL_SETVECT(unsigned int,void far *);
extern void far pascal DISCARD_OUTPUT_FILE(void);
extern void far pascal SHUTDOWN_HEAP_BANKS(void);
/* C0.ASM's public C0_TERMINATE has no underscore, yet it is called cdecl (pop cx after
   it), and C0.ASM calls COMPILER_MAIN_ENTRY (cdecl) by that name: -u- on the opts line
   keeps the names as C0.ASM and symbols.tsv spell them; the other cdecl callees are
   written with the underscore their publics have (_REPORT_ERROR, _RTL_DPRINTF). */
extern void far cdecl C0_TERMINATE(int status);

/* Actual callback protocol: _loadds preserves DS and selects DGROUP for
   the C cleanup calls, and far-return with carry set. This is not IRET. */
/* Static, as in 2.0: COMPILER_MAIN_ENTRY and RUN_PROGRAM install it by another name
   (CTRL_C_HANDLER_ENTRY, mov ax,seg / mov ax,offset). */
static void far pascal _loadds RCTRL23(void)   /* Ctrl-C handler: restores vectors, discards the output file, releases heap banks and returns with carry set so DOS aborts. */
{
    RTL_SETVECT(0x18,SAVED_INT18_VECTOR);
    RTL_SETVECT(0x1B,SAVED_INT1B_VECTOR);
    DISCARD_OUTPUT_FILE();
    SHUTDOWN_HEAP_BANKS();
    /* 2.0: asm stc (built through TASM with -B). Here the byte is emitted directly, so the
       file compiles without -B; the bytes are the same. */
    __emit__(0xF9);     /* stc */
}

/* bc20's REXIT09F.C starts with this pragma (pop cx after C0_TERMINATE; under -G it is
   inc sp; inc sp). */
#pragma option -G-
void far pascal EXIT(int status)   /* Restores the INT 1Bh vector and ends the program with status. */
{
    RTL_SETVECT(0x1B,SAVED_INT1B_VECTOR);
    C0_TERMINATE(status);
}

/* Normal no-argument caller. The handler's carry result is ignored; EXIT
   receives the full WORD 0100h. */
void far pascal LINE_HOOK(void)
{
    RCTRL23();
    EXIT(0x100);
}

/* ---- bc20's rtl/RIRQ1B.C ---- */
/* Overview: BCC's Ctrl-Break handler.  INT 1Bh is the interrupt the BIOS
   keyboard code raises when Ctrl-Break is pressed.  RMAIN13C installs
   CTRL_BREAK_HANDLER_ENTRY as that vector, probably this function (its
   address follows LINE_HOOK in the same segment).  The handler only sets
   CTRL_BREAK_SEEN; LINE_HOOK (RINIT.C) does the real work later, at a safe
   point.  EXIT (REXIT09F.C) puts the old vector back. */
/* DOS INT 1Bh callback. The interrupt attribute preserves the interrupted
   register/DS state and returns through IRET; the handler only sets the flag.
   1.01: it then chains to the vector saved at start-up (pushf; call far
   [58A2h], the far pointer just before CTRL_BREAK_SEEN, where bc20 has
   SAVED_INT1B_VECTOR). */
static void interrupt RIRQ1B(void)   /* Ctrl-Break interrupt handler: sets CTRL_BREAK_SEEN. */
{
    CTRL_BREAK_SEEN=1;
    (*SAVED_INT1B_VECTOR)();   /* 1.01: chains to the old handler */
}

/* ---- bc20's rtl/RARGV0F0.C ---- */
/* Overview: an early command-line scan made before the memory manager
   starts.  RMAIN13C (driver/RMAIN13C.C) first sets HEAP_SIZE_PARAS to the
   whole heap area and then calls RARGV0F0 with argv.  Every argument that
   starts with "-#" sets HEAP_SIZE_PARAS to the number after it (read with
   RTL_ATOL, so decimal, and cut to 16 bits); a later one wins.
   INIT_MEMORY_MANAGER (heap/MEMINIT.C) then uses HEAP_SIZE_PARAS as the
   heap size in paragraphs under plain DOS.  The -# option is probably a
   hidden debugging or tuning switch.  The function is static and is
   called from RMAIN13C through the build's context mechanism. */
extern long far pascal RTL_ATOL(char far *);
/* argv is the NULL-terminated far argument vector.  The two text++ in the
   test step past "-" and "#", so text is left at the number. */
static void far pascal RARGV0F0(char far * far *argv)
{
    char far *text;
    while ((text = *argv++) != 0) {
        if (*text++ == '-' && *text++ == '#')
            HEAP_SIZE_PARAS = RTL_ATOL(text);
    }
}

/* ---- bc20's driver/RMAIN13C.C ---- */
/* Overview: BCC's main function (called by the start-up code, C0.ASM, with argc and
   argv) and so the top of the whole program. In order it:
   - hooks interrupt 18h, Ctrl-C (23h) and Ctrl-Break (1Bh), saving the old vectors in
     SAVED_INT18_VECTOR etc. for RUN_PROGRAM, which restores them around TASM
     and TLINK; reads the date and time once (CURRENT_DATE, CURRENT_TIME, used later for
     __DATE__ and __TIME__ probably) and prints the banner;
   - with no arguments prints the usage text and exits (PRINT_USAGE_AND_EXIT);
   - sizes the far heap (HEAP_SIZE_PARAS; RARGV0F0 lets a -#n argument override it),
     starts the memory manager, expands @response files, reads TURBOC.CFG and all options
     (READ_CONFIG_AND_ARGS in CONFIG.C) and sets up EMS and extended-memory banks;
   - fixes up option results: -o name gets a .obj (or .asm under -S) extension; a -Yo
     (OPTION_LINK_OVERLAY: overlay the files) implies -Y (OPTION_OVERLAY_CODE:
     overlay-ready code); the -I and -L lists, built back to front, are reversed;
   - walks the file arguments: each file is compiled, assembled or noted for the link by
     PROCESS_FILE_ARGUMENT (DRVLINK.C);
   - runs TLINK (RUN_LINKER), prints the lowest free memory seen during the run
     ("Available memory"), releases the heap banks and exits with 1 if any step failed
     (COMPILE_FAILED). */
#pragma option -G

typedef char far *FarText;
typedef FarText far *ArgVector;
struct WordPair { unsigned int first,second; };
typedef void far *VectorAddress;
/* The saved INT 23h vector is the first word pair of _BSS, DS:589A, which symbols.tsv and
   DGROUP.ASM name BSS_START (C0.ASM clears the BSS from there). */
extern VectorAddress BSS_START;
#define SAVED_INT23_VECTOR BSS_START
extern struct WordPair CURRENT_DATE,CURRENT_TIME;
extern char far *OPTION_OBJECT_NAME;
extern unsigned char COMPILER_MODE;
extern signed char OPTION_OVERLAY_CODE,OPTION_COMPILE_VIA_ASM;
extern unsigned char far C0_INT_DISPATCH_HANDLER[];
/* The handlers are taken by these names (mov ax,seg; mov ax,offset: an extern; a function
   of this file would be push cs): RCTRL23 (seg001:0004) and RIRQ1B (seg001:006F). */
extern unsigned char far CTRL_C_HANDLER_ENTRY[];
extern unsigned char far CTRL_BREAK_HANDLER_ENTRY[];

extern void far *far pascal RTL_GETVECT(unsigned int);
extern void far pascal RTL_GETDATE(struct WordPair far *);
extern void far pascal RTL_GETTIME(struct WordPair far *);
extern void far pascal WRITE_STDOUT_STRING(char far *);
extern void far pascal PRINT_USAGE_AND_EXIT(void);
extern void far pascal INIT_MEMORY_MANAGER(void);
extern void far pascal EXPAND_RESPONSE_FILES(int far *,ArgVector far *);
extern void far pascal READ_CONFIG_AND_ARGS(int,ArgVector);
extern void far pascal RUN_LINKER(int,ArgVector);
extern void far pascal FATAL_EXIT(int);
extern void far pascal INIT_EMS_EXT_BANKS(void);
extern char far *far pascal ADD_DEFAULT_EXTENSION(char far *,char far *);
extern void far pascal BCC_REVERSE_PATHS(void);
extern void far pascal PROCESS_FILE_ARGUMENT(char far *);
/* -u-: cdecl names are spelled as the objects have them. */
extern void far cdecl _RTL_DPRINTF(char far *,...);

/* 1.01: COMPILER_MAIN_ENTRY is public, called far by C0.ASM (cdecl: argc at [bp+6], retf).
   It hooks the vectors with RTL_GETVECT/RTL_SETVECT directly (2.0: RVECGET/RVECSET), keeps
   the argument count for RUN_LINKER in SI, and passes every option argument over in the
   file loop: 2.0's per-file -v (APPLY_OPTION, OPTION_SOURCE_DEBUG saved and restored) is
   not there. */
void far cdecl COMPILER_MAIN_ENTRY(int argc,ArgVector argv)
{
    ArgVector saved_argv;
    long available;
    register int saved_count;

    SAVED_INT18_VECTOR=RTL_GETVECT(0x18);
    RTL_SETVECT(0x18,C0_INT_DISPATCH_HANDLER);
    RTL_GETDATE(&CURRENT_DATE);
    RTL_GETTIME(&CURRENT_TIME);
    WRITE_STDOUT_STRING(STR_BORLAND_C_VERSION_2_0);
    if(argc==1) PRINT_USAGE_AND_EXIT();
    SAVED_INT23_VECTOR=RTL_GETVECT(0x23);
    RTL_SETVECT(0x23,CTRL_C_HANDLER_ENTRY);
    SAVED_INT1B_VECTOR=RTL_GETVECT(0x1B);
    RTL_SETVECT(0x1B,CTRL_BREAK_HANDLER_ENTRY);
    /* Default heap size: all paragraphs between the heap start and end; -#n replaces it. */
    HEAP_SIZE_PARAS=HEAP_END_SEG-HEAP_START_SEG;
    RARGV0F0(argv);
    INIT_MEMORY_MANAGER();
    EXPAND_RESPONSE_FILES(&argc,&argv);
    READ_CONFIG_AND_ARGS(argc,argv);
    INIT_EMS_EXT_BANKS();
    /* -o name: add the default extension when the name has none (ADD_DEFAULT_EXTENSION adds it
       only then): .asm when compiling to assembly only (-S), else .obj. */
    if(OPTION_OBJECT_NAME)
        OPTION_OBJECT_NAME=ADD_DEFAULT_EXTENSION(OPTION_OBJECT_NAME,
            !OPTION_COMPILE_VIA_ASM && COMPILER_MODE!=0 ? STR_ASM : STR_OBJ);
    if(OPTION_LINK_OVERLAY!=0 && !OPTION_OVERLAY_CODE) OPTION_OVERLAY_CODE=1;
    BCC_REVERSE_PATHS();
    /* Skip the program name and the leading options (already applied by
       READ_CONFIG_AND_ARGS); at least one file name must follow. */
    --argc;
    ++argv;
    while(argc>0 && (**argv=='-' || **argv=='+')) {
        ++argv;
        --argc;
    }
    if(argc==0) FATAL_EXIT(MSG_NO_FILE_NAMES_GIVEN);
    saved_count=argc;
    saved_argv=argv;
    /* Process every file argument in order; options are passed over. */
    while(argc>0) {
        if(**argv!='-') PROCESS_FILE_ARGUMENT(*argv);
        ++argv;
        --argc;
    }
    /* RUN_LINKER sees the full argument list again (saved_count/saved_argv). */
    RUN_LINKER(saved_count,saved_argv);
    /* Update the low-water mark of free heap once more and print it. */
    available=HEAP_SPACE_BELOW_LIMIT()-HEAP_RESERVE_BYTES;
    if(MIN_FREE_HEAP>available) MIN_FREE_HEAP=available;
    if(MIN_FREE_HEAP<0) MIN_FREE_HEAP=0;
    _RTL_DPRINTF(STR_AVAILABLE_MEMORY,MIN_FREE_HEAP);
    SHUTDOWN_HEAP_BANKS();
    EXIT(COMPILE_FAILED!=0);
}

/* ---- bc20's driver/RDRV388.C ---- */
/* Overview: RUN_PROGRAM runs an external program, TASM for -B and .ASM files
   (PATH_PROCESS in DRVLINK.C) or TLINK for the link step (RUN_LINKER), and waits for it.
   Because BCC holds almost all of conventional memory as its far heap, it first shrinks
   that memory (SHRINK_MEMORY_FOR_EXEC) and puts back the original DOS vectors for
   interrupts 1Bh (Ctrl-Break), 23h (Ctrl-C) and 18h that COMPILER_MAIN_ENTRY replaced at
   start-up, so the child sees a normal machine. Afterwards it installs BCC's own handlers
   again and regrows the heap. A program that cannot be found or started is a fatal error:
   the message is printed even if -g/-j limits are reached (the limits are set to 0 first),
   the heap banks (EMS, extended memory, swap file) are released, and BCC exits with 1. */
struct ExecutionBlock {
    unsigned int environment;
    char far *command_tail;
    void far *first_control;
    void far *second_control;
};
extern unsigned int ENVIRONMENT_SEG;
extern unsigned int far pascal STRING_LENGTH(char far *);
extern void far *far pascal RTL_MEMSET(void far *,int,unsigned int);
extern char far *far pascal RTL_SEARCHPATH(char far *);
extern int far pascal RTL_EXEC(char far *,unsigned int,struct ExecutionBlock far *);
extern void far pascal SHRINK_MEMORY_FOR_EXEC(void);
extern void far pascal RESTORE_MEMORY_AFTER_EXEC(void);
extern void far cdecl _REPORT_ERROR(int,...);
/* Runs pathname (searched along PATH) with the command tail command.
   On entry command[0] is a spare byte and the text starts at command+1; the first byte is
   filled with the text length, as DOS wants in a command tail. Returns the DOS exit status
   of the child (RTL_EXEC's value: low byte the child's code, high byte how it ended).
   1.01: public (DRVLINK.C, an overlay, calls it far), and the vectors are set with
   RTL_SETVECT directly (2.0: RVECSET). */
int far pascal RUN_PROGRAM(char far *pathname,char far *command)
{
    char far *searched;
    struct ExecutionBlock block;
    register int status;
    *command=(char)STRING_LENGTH(command+1);
    RTL_MEMSET(&block,0,sizeof(block));
    block.environment=ENVIRONMENT_SEG;
    block.command_tail=command;
    searched=RTL_SEARCHPATH(pathname);
    if(!searched) {
        OPTION_WARNING_LIMIT=OPTION_ERROR_LIMIT=0;
        _REPORT_ERROR(MSG_UNABLE_EXECUTE_COMMAND,pathname);
        SHUTDOWN_HEAP_BANKS();
        EXIT(1);
    }
    SHRINK_MEMORY_FOR_EXEC();
    RTL_SETVECT(0x1B,SAVED_INT1B_VECTOR);
    RTL_SETVECT(0x23,SAVED_INT23_VECTOR);
    RTL_SETVECT(0x18,SAVED_INT18_VECTOR);
    status=RTL_EXEC(searched,0,&block);
    RTL_SETVECT(0x18,C0_INT_DISPATCH_HANDLER);
    RTL_SETVECT(0x23,CTRL_C_HANDLER_ENTRY);
    RTL_SETVECT(0x1B,CTRL_BREAK_HANDLER_ENTRY);
    RESTORE_MEMORY_AFTER_EXEC();
    /* High byte 1 = child ended by Ctrl-C, 2 = by a critical error: stop BCC as well. */
    if((status&0xff00)==0x100 || (status&0xff00)==0x200) {
        SHUTDOWN_HEAP_BANKS();
        EXIT(1);
    }
    /* Negative: the EXEC call itself failed (not enough memory, bad file). */
    if(status<0) {
        OPTION_WARNING_LIMIT=OPTION_ERROR_LIMIT=0;
        _REPORT_ERROR(MSG_UNABLE_EXECUTE_COMMAND,pathname);
        SHUTDOWN_HEAP_BANKS();
        EXIT(1);
    }
    return status;
}
