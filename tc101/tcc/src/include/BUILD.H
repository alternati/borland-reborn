/* Constants that differ between the two builds of these sources.
   BCC.EXE is built with the defaults.  BCCX.OVY, the protected-mode compiler that
   TCC/BCC's -2 and the IDE's protected-mode mode run, is the same C with a larger stack
   and its data segment laid out a little differently; bc20/xloader defines these for it. */
#ifndef STACK_FLOOR
#define STACK_FLOOR 0x892C      /* the lowest SP the recursive parsers and code generator allow
                                   before they give up with "out of memory".  Turbo C++ 1.01's
                                   value: all seven stack checks in TCC.EXE are `cmp sp,892Ch`
                                   (2.0's eight in BCC.EXE are 8F0Ch; 1.01's
                                   PARSE_DECLARATOR_TREE has none) */
#endif
#ifndef DS_NUM
#define DS_NUM(a) (a)           /* a DGROUP address the source gives as a number, because a
                                   name would change BC's code there (map/code-numbers.tsv) */
#endif
