/* An unknown name in #pragma warn is accepted in silence (PRAGMA_WARN, preproc/PREPROC.C).

   run: -S -DBUG | exit 0 | says not Unknown preprocessor directive
   control: -S -DNOSIGN | exit 1 | says Unknown preprocessor directive: 'pragma'
   control: -S | exit 0 | says Parameter 'a' is never used
   control: -S -DOFF | exit 0 | says not Parameter 'a' is never used
*/
#ifdef BUG
#pragma warn -zzz
#endif
#ifdef NOSIGN
#pragma warn par
#endif
#ifdef OFF
#pragma warn -par
#endif
int f(int a) { return 1; }
