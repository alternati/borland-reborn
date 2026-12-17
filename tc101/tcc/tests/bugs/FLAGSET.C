/* An assignment to _FLAGS writes to address 0 of the data segment and leaves the flags alone
   (GENERATE_EXPRESSION, codegen/CGEXPR.C).

   run: -S -DBUG | exit 0 | writes mov word ptr ds:[0],3 | writes not popf
   control: -S | exit 0 | writes mov ax,3 | writes pushf pop ax | writes not ds:[0]
*/
int x;
#ifdef BUG
void f(void) { _FLAGS=3; }
#else
void f(void) { _AX=3; }
#endif
void g(void) { x=_FLAGS; }
