/* opts: -ms -G -O */
/* A type of the library on what the file itself declares. fclose takes a FILE *, so journal is
   one (cgen.Gen.library), and so are spare, which is set from it, and the parameter of note,
   which is given it: the whole file (tools/whole.py) declares the two variables and the function
   with the header's name for the type, and has the header. mark and swap use no name of the
   library: the type reaches them through what the file's functions agree on, and each brings the
   header to its own text (cgen.Gen.assemble). Of no program. */
#include <stdio.h>
extern FILE *journal;
FILE *spare;
extern void note(FILE *, int);
/* text shut: fclose(journal); */
/* text mark: extern void note(FILE *, int); */
/* text swap: FILE *fp; */
void shut(void) { fclose(journal); journal = spare; }
void mark(int n) { note(journal, n); note(spare, n + 1); }
void swap(void) { FILE *t = journal; journal = spare; spare = t; }
