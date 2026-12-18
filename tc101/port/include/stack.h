/* stack.h: TCC.EXE's stack checks (carried from bc20/port's include/stack.h).  The original
   stops with "Out of memory" when the 8086 SP is below STACK_LIMIT (TCC's 892Ch; BCC's
   8F0Ch) at the top of its deeply recursive functions.  In the native build STACK_CHECK is
   to compare the virtual SP of a native/stack.c (not carried yet); under replay it does
   nothing (no recorded call reaches the limit: tools/inject.py leaves such calls out).
   A translation that leaves calls with its own longjmp (not C45_LONGJUMP) saves the model's
   depth with STACK_DEPTH() before its setjmp and puts it back with STACK_UNWIND after the
   jump, since the jump skips the calls' ends. */
#ifndef PORT_STACK_H
#define PORT_STACK_H
#ifdef PORT_NATIVE
int native_stack_below(u16 limit, void *fn);
unsigned native_stack_depth(void);
void native_stack_unwind(unsigned to);
#define STACK_CHECK(fn) do { if (native_stack_below(0x892C, (void *)(fn))) REPORT_FATAL(MSG_OUT_MEMORY); } while (0)
#define STACK_DEPTH() native_stack_depth()
#define STACK_UNWIND(depth) native_stack_unwind(depth)
#else
#define STACK_CHECK(fn) do { } while (0)
#define STACK_DEPTH() 0u
#define STACK_UNWIND(depth) ((void)(depth))
#endif
#endif
