/* The second file of "tcc DOTOPT.C DOTNEXT.C": it has no option of its own, yet it is compiled
   with -K, which "#pragma option -K." in DOTOPT.C has made the saved value (driver/OPTIONS.C).
   With -K- there, or alone, char is signed here.

   run: -S DOTOPT.C | exit 0 | writes mov ah,0 | writes not cbw
   control: -S -DMINUS DOTOPT.C | exit 0 | writes cbw | writes not mov ah,0
   control: -S | exit 0 | writes cbw | writes not mov ah,0
*/
int g(char c)
{
    return c;
}
