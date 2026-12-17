/* functions.c: the hand-written adapters, and the lookup of a function by name.

   Most adapters are generated (build/adapters.c, tools/genadapters.py) from the port's
   prototypes and the original definitions' calling conventions.  A function whose original
   passes values in other registers, or that the generator gets wrong, gets an entry here,
   which takes precedence. */
#include <stdio.h>
#include <string.h>
#include "replay.h"
#include "variadic.h"

/* the variadic originals (variadic.h) are replayed through their _ARGS forms, with the
   block of arguments the original had on its stack after the fixed one (far cdecl: the
   return address takes 4 bytes).  bc20/port has four (REPORT_FATAL, REPORT_ERROR,
   REPORT_WARNING, RTL_DPRINTF); their entries come back here with their translations
   (diag/, rtl/dprintf.c), which are not carried yet. */
static const Function HAND_FUNCTIONS[] = {
    {0, 0, 0, 0, 0},
};

extern const Function GENERATED_FUNCTIONS[];

const Function *find_function(const char *name)
{
    for (const Function *f = HAND_FUNCTIONS; f->name; f++)
        if (!strcmp(f->name, name))
            return f;
    for (const Function *f = GENERATED_FUNCTIONS; f->name; f++)
        if (!strcmp(f->name, name))
            return f;
    return 0;
}

void list_functions(void)
{
    for (const Function *f = HAND_FUNCTIONS; f->name; f++)
        puts(f->name);
    for (const Function *f = GENERATED_FUNCTIONS; f->name; f++)
        if (find_function(f->name) == f)
            puts(f->name);
}
