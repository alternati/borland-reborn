/* A null pointer to member function in static data refers to a symbol without a name (INIT_SCALAR,
   parser/INITLIST.C).

   run: -S -DBUG | exit 0 | writes _p label word db 0 db 0 db 0 db 0 dw DGROUP:_ _DATA ends
   control: -S | exit 0 | writes _p label word db 0 db 0 db 0 db 0 dw @A@f$qv db 0 db 0 | writes not dw DGROUP:_ _DATA
*/
struct A { int f(); };
#ifdef BUG
int (A::*p)() = 0;
#else
int (A::*p)() = &A::f;
#endif
