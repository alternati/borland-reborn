/* native.h: the native build's platform layer (native/): what native.c, heap.c, stack.c,
   lib.c and explain.c share.  Carried from bc20/port's native/native.h (stage 10e; the
   library's job since stage 10g, docs/LIBRARY.md). */
#ifndef PORT_NATIVE_H
#define PORT_NATIVE_H
#include "port.h"

/* a word in DOS memory that holds the heap's own handle (its item block) */
farptr native_item_holder(void);
/* size bytes of the program file's overlay area at offset into target */
void native_read_overlay(u32 offset, u8 *target, u16 size);

/* stack.c: the shadow stack of TCC.EXE's 8086 stack */
unsigned native_stack_depth(void);
void native_stack_unwind(unsigned to);
void native_stack_set_root(i32 sp);
/* 1 on, 0 off, -1 as TCC_STACK_LIMIT says (default on) */
void native_stack_enable(int on);

/* native.c: one run of TCC (its exit status), and the library's job around it (lib.c) */
#include "tcc101.h"
int native_run(int argc, const char *const *argv);
int native_job_begin(const tcc101_job *job);
void native_job_end(tcc101_result *result);
void native_pause_at(const char *name, void (*pause)(void *), void *context);
int native_add_file(const char *name, const void *data, size_t size);
/* explain.c: where EXPLAIN's lines go for this run */
void native_explain_begin(void (*callback)(void *, const char *), void *context);
#endif
