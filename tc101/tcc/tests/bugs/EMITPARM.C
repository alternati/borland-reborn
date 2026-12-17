/* One bad argument of __emit__ is reported again and again, until the limit (25 errors) stops the
   compile (CHECK_EMIT_ARGUMENT_LIST, codegen/INTRINS.C).  With no limit (-j0 -g0) it never
   ends.

   run: -S -DBUG | exit 1 | says Illegal parameter to __emit__ | says Too many error or warning messages
   control: -S | exit 0 | says not Illegal parameter
*/
void __emit__();
#ifdef BUG
void f(int p) { __emit__(0x90,p); }
#else
void f(int p) { __emit__(0x90,0x90); }
#endif
