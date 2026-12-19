/* stack.h: TCC.EXE's stack checks (carried from bc20/port's include/stack.h).  The original
   stops with "Out of memory" when the 8086 SP is below STACK_LIMIT (TCC's 892Ch; BCC's
   8F0Ch) at the top of its deeply recursive functions.  STACK_CHECK compares the virtual SP
   of native/stack.c, which lowers it by the drops TCC.EXE showed from each caller to each
   callee (native/stack_table.c, measured over the corpus), in the native build from the SP
   TCC.EXE enters COMPILER_MAIN_ENTRY with and under replay from the recorded call's entry
   SP (replay.c), so a check fires where TCC.EXE's does in both: a corpus compile whose
   expressions nest deep enough (g++.other/store-expr1.C) reaches the limit in TCC.EXE, and
   PARSE_EXTERNAL_DECLARATIONS' records around it hold the "Out of memory" error (bc20/port's
   replay did nothing here: no recorded call of BCC.EXE reached its limit).
   A translation that leaves calls with its own longjmp (not C45_LONGJUMP) saves the model's
   depth with STACK_DEPTH() before its setjmp and puts it back with STACK_UNWIND after the
   jump, since the jump skips the calls' ends. */
#ifndef PORT_STACK_H
#define PORT_STACK_H
#include "port.h"
int native_stack_below(u16 limit, void *fn);
unsigned native_stack_depth(void);
void native_stack_unwind(unsigned to);
void native_stack_set_root(i32 sp);
#define STACK_CHECK(fn) do { if (native_stack_below(0x892C, (void *)(fn))) REPORT_FATAL(MSG_OUT_MEMORY); } while (0)
#define STACK_DEPTH() native_stack_depth()
#define STACK_UNWIND(depth) native_stack_unwind(depth)
#endif
