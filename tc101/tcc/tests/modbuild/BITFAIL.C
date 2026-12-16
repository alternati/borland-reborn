/* modtest: -ml -O -G */
/* A post-increment of a bitfield reached through a far pointer.  Borland C++ 2.0 stops here
   with "Fatal: Register allocation failure"; Turbo C++ 1.01 does not have that fault and
   compiles it. */
struct flags { unsigned count : 7; signed level : 4; };
int post(struct flags *f)
{
    return f->count++;
}
