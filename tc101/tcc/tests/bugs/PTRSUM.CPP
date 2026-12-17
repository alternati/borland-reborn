/* C++ refuses an address plus a variable as a file-scope initialiser (IS_CONSTANT_INITIALIZER,
   parser/INITLIST.C).

   run: -S -DBUG | exit 1 | says Illegal initialization
   run: -S -DBUG -DINDEX | exit 1 | says Illegal initialization
   control: -S | exit 0 | says not Illegal
   control: -S -DINDEX | exit 0 | says not Illegal
*/
int i = 1;
char a[5];
char *b = a;
#ifdef BUG
#define FROM a
#else
#define FROM b
#endif
#ifdef INDEX
char *p = &FROM[i];
#else
char *p = FROM + i;
#endif
