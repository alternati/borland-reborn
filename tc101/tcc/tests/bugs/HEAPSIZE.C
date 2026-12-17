/* The switch -# (a heap size, read before the heap is set up) cannot be used (RARGV0F0,
   driver/RMAIN13C.C).

   run: -S -#60 | exit 1 | says Error:
   run: -S -#20000 | exit 1 | says Incorrect command line option: -#20000
   control: -S | exit 0 | says not Error
*/
int x;
