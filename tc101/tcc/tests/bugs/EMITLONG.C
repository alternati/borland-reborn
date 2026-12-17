/* A long constant in __emit__ stops the compile, although the code that writes its two words is there
   (EMIT_INLINE_ARGUMENTS, codegen/INTRINS.C).

   run: -S -DBUG | exit 1 | says Bad call of intrinsic function
   control: -S | exit 0 | writes db 120 db 86 db 52 db 18
*/
void __emit__();
#ifdef BUG
void f(void) { __emit__(0x12345678L); }
#else
void f(void) { __emit__(0x5678,0x1234); }
#endif
