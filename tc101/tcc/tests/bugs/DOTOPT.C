/* "#pragma option -x." does not put the option back: HANDLE_FLAG_OPTION (driver/OPTIONS.C) copies
   the value in use over the saved one, instead of the saved one over the value in use.  So -K
   (char is unsigned) still holds in f, and for the files that follow (DOTNEXT.C).

   run: -S | exit 0 | writes mov ah,0 | writes not cbw
   control: -S -DMINUS | exit 0 | writes cbw | writes not mov ah,0
*/
#pragma option -K
#ifdef MINUS
#pragma option -K-
#else
#pragma option -K.
#endif

int f(char c)
{
    return c;
}
