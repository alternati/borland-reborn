/* stages.h: the code generator's state between two of its passes, as text (native/stages.c).
   GENERATE_FUNCTION_CODE marks four points with STAGE_POINT:

     'O'  before RESOLVE_JUMP_TARGETS: what the front end left
     'A'  before TALLY_WEIGHTED_USES
     'B'  after the second ASSIGN_REGISTER_VARIABLES, before RESOLVE_STACK_BALANCE
     'F'  when the function's code is out: only the frame, which is laid out after B

   and, only when asked to, the library writes the state there, or puts another state O or A in
   place of the function's own and lets TCC go on from it to the object file.  Under replay
   STAGE_POINT does nothing.  The format is described in tc101/inverse/stages/README.md. */
#ifndef PORT_STAGES_H
#define PORT_STAGES_H

/* the compiles that follow call state(context, text) with each state of each function; 0
   turns it off (as at the start) */
void tcc101_stages(void (*state)(void *context, const char *text), void *context);
/* in the compiles that follow, the function the state O or A in text names starts from it; 0
   turns it off.  text is copied */
void tcc101_start_from(const char *text);
/* after a compile: 0 when the state was taken, else why it was refused (the compile was
   then ended with status 255) or that its function was never reached */
const char *tcc101_start_error(void);

#ifdef PORT_NATIVE
extern int native_staging;
void native_stage(char point);
#define STAGE_POINT(point) do { if (native_staging) native_stage(point); } while (0)
#else
#define STAGE_POINT(point) do { } while (0)
#endif
#endif
