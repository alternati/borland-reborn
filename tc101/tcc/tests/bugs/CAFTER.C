/* A .c file that follows a .cpp file on the command line is compiled by the C++ front end (in C
   mode), not by the C one: LG0A1 (driver/DRVLINK.C) leaves a bit of OPTION_FLAGS set, and
   COMPILE_ONE_FILE (driver/OPTIONS.C) tests the whole byte.  The message below is one only
   the C++ front end gives (see STARTARG.C).

   run: -S ARRASSGN.CPP | exit 1 | says Not an allowed type
   control: -S | exit 0 | says not Not an allowed type
   control: -S EMITLOC.C | exit 0 | says not Not an allowed type
*/
void c(int);
#pragma startup c
