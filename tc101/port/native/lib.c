/* lib.c: tcc101_compile and tcc101_free (include/tcc101.h), the library call around one run
   of TCC (native.c): the job's files go into native.c's memory files, the run's own memory
   is set up afresh, and what it wrote and printed comes back in the result.  Carried from
   bc20/port's native/lib.c (stage 10g). */
#include <stdlib.h>
#include <string.h>
#include "native.h"
#include "protos.h"

int tcc101_compile(const tcc101_job *job, tcc101_result *result)
{
    const char **argv = malloc((size_t)(job->argc + 2) * sizeof *argv);
    argv[0] = "TCC.EXE";
    for (int i = 0; i < job->argc; i++)
        argv[i + 1] = job->argv[i];
    argv[job->argc + 1] = 0;
    memset(result, 0, sizeof *result);
    if (native_job_begin(job) != 0) {           /* more files than TCC101_MAX_FILES */
        free(argv);
        result->status = -1;
        return -1;
    }
    int status = native_run(job->argc + 1, argv);
    native_job_end(result);
    result->status = status;
    free(argv);
    return status;
}

void tcc101_pause_at(const char *name, void (*pause)(void *context), void *context)
{
    native_pause_at(name, pause, context);
}

int tcc101_add_file(const char *name, const void *data, size_t size)
{
    return native_add_file(name, data, size);
}

/* the run ends as if TCC had exited with status 255 (C0_TERMINATE's long jump) */
void tcc101_abandon(void)
{
    C0_TERMINATE(255);
}

void tcc101_free(tcc101_result *result)
{
    for (int i = 0; i < result->n_outputs; i++) {
        free((void *)result->outputs[i].name);
        free((void *)result->outputs[i].data);
    }
    free(result->outputs);
    free(result->console);
    memset(result, 0, sizeof *result);
}
