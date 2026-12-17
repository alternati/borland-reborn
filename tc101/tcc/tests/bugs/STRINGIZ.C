/* A backslash outside quotes in an argument written with # is spelt wrong: \n gives the bytes FCh 'n'
   (LEX_STRING_ESCAPE, lexer/LEXER.C), and in C++ \\ gives two backslashes, in C one
   (NEXT_POOL_CHARACTER there).

   run: -S | exit 0 | writes db -4 db 'n' db 0
   run: -S -P -DTWO | exit 0 | writes db 'a\\b' db 0
   control: -S -DTWO | exit 0 | writes db 'a\b' db 0
   control: -S -DQUOTED | exit 0 | writes db '"\n"' db 0
   control: -S -P -DQUOTED | exit 0 | writes db '"\n"' db 0
*/
#define S(x) #x
#ifdef TWO
char *p = S(a\\b);
#else
#ifdef QUOTED
char *p = S("\n");
#else
char *p = S(\n);
#endif
#endif
