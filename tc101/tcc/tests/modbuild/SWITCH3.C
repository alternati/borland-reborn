/* modtest: -ml -lx -l-c -lyl -LC:\LIB;D:\LIB -Qx=64 -Qe- -nC:\ -v -vi- -D= -f- -b- -rd */
/* Switches of 1.01 that OPTIONS.C and OPTS2.C leave out: linker switches, library
   directories, extended memory kept back, output directory, and the form of an
   option with a point, in the source (-a. leaves -a as it is: both structures are padded). */
#pragma option -a -K
struct odd { char c; int i; } odd_one;
#pragma option -a. -K.
struct even { char c; int i; } even_one;
enum colour { RED, GREEN = 5, BLUE } paint;
int count(void) { register int i; for (i = 0; i < 3; i++) paint = BLUE; return odd_one.i + even_one.i; }
