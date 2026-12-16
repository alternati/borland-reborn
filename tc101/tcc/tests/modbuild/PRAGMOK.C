/* modtest: -ml -w */
/* The #pragma lines of PRAGMAS.C that are right, without errors, so that their effect reaches the
   object: startup and exit records, a code segment with a name, a group and a class, and back,
   saveregs, argsused, noretval and option. */
#pragma warn -par
#pragma warn +rvl
#pragma warn .aus
void early(void) { }
void late(void) { }
#pragma startup early 64
#pragma startup late
#pragma exit late 100
#pragma exit early
#pragma codeseg MYCODE MYGROUP "MYCLASS"
int in_my_segment(int a) { return a + 1; }
#pragma codeseg
#pragma saveregs
int kept(int a, int b) { return a; }
#pragma argsused
int unused_args(int a, int b) { return 0; }
#pragma noretval
int no_value(void) { }
#pragma option -a
int main(void) { return in_my_segment(1) + kept(2, 3) + unused_args(4, 5); }
