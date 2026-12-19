/* tcc101.h: Turbo C++ 1.01's compiler as a library call (docs/LIBRARY.md; stage 10g, carried
   from bc20/port's include/bcc20.h).  tcc101_compile runs one TCC command line in-process,
   from memory to memory: the files it names come from the job (the source, headers), every
   file TCC writes (the object file, the assembly listing) comes back in the result, and so
   does the console text.  Each call starts TCC afresh (its whole memory image reloaded), so
   one compile never sees another's state.  Not reentrant: one compile at a time per
   process.

   Files TCC asks for that the job does not hold are read from the host directory root,
   which stands for drive C:'s root and the current directory (for the toolchain's headers
   and TURBOC.CFG, say); with no root they are not found.  TCC never writes to the host, with
   one exception: when it runs a DOS program (TASM, for inline assembly or -B) and the
   environment's TCC_DOS_RUNNER names a DOS emulator (emu2), the job's files are written to a
   scratch directory in the temporary directory, the program runs there, and the files it
   writes come back in the result; the directory is removed.  Without a runner the exec
   fails as for a missing program. */
#ifndef TCC101_H
#define TCC101_H
#include <stddef.h>

#define TCC101_MAX_FILES 4000   /* a job's files; tcc101_compile returns -1 for more */

typedef struct {
    const char *name;           /* a DOS name, as TCC will ask for it: "T.C", "PROJ\\X.H" */
    const void *data;
    size_t size;
} tcc101_file;

typedef struct {
    int argc;                   /* TCC's arguments, without the program's own name */
    const char *const *argv;
    const tcc101_file *files;   /* the files TCC may read */
    int n_files;                /* at most TCC101_MAX_FILES */
    const char *root;           /* host directory for any other file, or NULL */
    long long time;             /* the clock and the files' times, in seconds since 1970;
                                   0 for the host's clock */
    int stack_limit;            /* 1: stop where TCC.EXE's 8086 stack would ("Out of
                                   memory"); 0: no limit (docs/NATIVE.md, "The stack model") */
    /* the compiler explaining its choices, one line per event, or NULL: "function name=f",
       "regvar var=i reg=si score=12", "regvar_candidate ...", "reg op=7 preferred=ax
       allowed=ax,dx,bx free=dx,bx narrowed_to=ax,dx,bx chose=dx", "spill ...", "crossjump
       merged=3 ops ...", "peephole removed_load op=12 value_in=ax" (include/explain.h) */
    void (*explain)(void *context, const char *line);
    void *explain_context;
} tcc101_job;

typedef struct {
    int status;                 /* TCC's exit status */
    char *console;              /* what TCC printed (not 0-terminated) */
    size_t console_size;
    tcc101_file *outputs;       /* the files TCC wrote, data owned by the result */
    int n_outputs;
} tcc101_result;

/* runs the job; returns TCC's exit status (also in result->status), or -1 without running
   when the job has more than TCC101_MAX_FILES files */
int tcc101_compile(const tcc101_job *job, tcc101_result *result);
/* frees what tcc101_compile put in result */
void tcc101_free(tcc101_result *result);

/* Pausing a compile, for a server that keeps a paused compiler and forks a copy of it for
   each variant of the rest of a source (tcc101run --serve, PAUSE): in the compiles that
   follow, when TCC first opens a file named name (its directory ignored), pause(context) is
   called before the file is looked for.  Inside pause, tcc101_add_file gives the run another
   file (the one about to be opened, say; data must outlive the run) and tcc101_abandon ends
   the run at once (tcc101_compile then returns 255).  A NULL name stops pausing. */
void tcc101_pause_at(const char *name, void (*pause)(void *context), void *context);
int tcc101_add_file(const char *name, const void *data, size_t size);
void tcc101_abandon(void);
#endif
