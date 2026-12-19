/* setjump.h: C45_SETJUMP for the functions that call it (COMPILE_ONE_FILE, RUN_LINKER),
   included after protos.h.  It is the host's setjmp, expanded in the frame of the function
   that calls it.  In the native build (native/) native.c's C45_LONGJUMP jumps back.  Under
   replay the first return is still the recorded call (replay.c's replay_setjump answers it
   from the recording); a long jump TCC.EXE made back into the replayed call (its
   C45_LONGJUMP is NORETURN and more calls follow it) comes back here as the host's longjmp,
   with the value TCC.EXE's setjmp returned the second time, and the replay goes on with
   the calls TCC.EXE made from there. */
#ifndef PORT_SETJUMP_H
#define PORT_SETJUMP_H
#include "port.h"
#include "hostjmp.h"
#ifdef PORT_NATIVE
jmp_buf *native_jump_slot(farptr buffer);
#undef C45_SETJUMP
#define C45_SETJUMP(buffer) ((i16)setjmp(*native_jump_slot(buffer)))
#else
jmp_buf *replay_jump_slot(farptr buffer);
i16 replay_setjump(farptr buffer, int jumped);
#undef C45_SETJUMP
#define C45_SETJUMP(buffer) replay_setjump((buffer), setjmp(*replay_jump_slot(buffer)))
#endif
#endif
