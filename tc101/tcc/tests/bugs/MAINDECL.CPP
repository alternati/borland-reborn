/* main declared and then defined is refused in C++ (BCC_TYPE_MATCH, cpp/FUNCDECL.C).

   run: -S -DBUG | exit 1 | says Cannot overload 'main'
   control: -S | exit 0 | says not Cannot overload
   control: -S -P- -DBUG -DNOTMAIN | exit 0 | says not Cannot overload
*/
#ifdef NOTMAIN
#define main other
#endif
#ifdef BUG
int main(void);
#endif
int main(void) { return 0; }
