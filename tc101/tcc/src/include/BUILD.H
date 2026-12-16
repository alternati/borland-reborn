/* The stack's lower limit in the recursive parsers and the code generator: below it they give
   up with "out of memory".  Turbo C++ 1.01's is DS:892C: all seven stack checks in TCC.EXE are
   `cmp sp,892Ch` (2.0's eight in BCC.EXE are 8F0Ch; 1.01's PARSE_DECLARATOR_TREE has none),
   2BCh bytes above the stack's bottom (DS:8670).  It is a name, STACK_LIMIT (DGROUP.ASM), so
   that it moves with the stack in the modding build; the bytes are the same. */
#ifndef STACK_FLOOR
extern char near STACK_LIMIT[];
#define STACK_FLOOR ((unsigned)STACK_LIMIT)
#endif
