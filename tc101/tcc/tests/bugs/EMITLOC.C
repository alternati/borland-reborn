/* __emit__ of the address of a local writes 0, not its frame offset (EMIT_INLINE_ARGUMENTS,
   codegen/INTRINS.C).  'b' is at [bp-4], the parameter at [bp+4].

   run: -S -DBUG | exit 0 | writes db 139 db 70 db 0 db 139 db 70 db 0 | writes [bp-4] | writes [bp+4]
   control: -S | exit 0 | writes db 139 db 70 db 252 db 139 db 70 db 4
*/
void __emit__();
void f(int p)
{
    int a,b,c;
    c=b=a=p;
#ifdef BUG
    __emit__(0x8B,0x46,&b);
    __emit__(0x8B,0x46,&p);
#else
    __emit__(0x8B,0x46,0xFC);
    __emit__(0x8B,0x46,0x04);
#endif
}
