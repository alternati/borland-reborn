/* #pragma startup takes a function with parameters in C, not in C++ (FIND_NAMED_FUNCTION,
   preproc/CPRAGFN.C).

   run: -S | exit 0 | says not Not an allowed type
   control: -S -P | exit 1 | says Not an allowed type
   control: -S -P -DNOARG | exit 0 | says not Not an allowed type
*/
#ifdef NOARG
void start(void) { }
#else
void start(int a) { a=a; }
#endif
#pragma startup start
