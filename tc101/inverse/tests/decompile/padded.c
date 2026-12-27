/* opts: -ml -a -N */
/* The byte before the table of a switch under -a depends on where the function begins. An empty
   function has an odd size, but not under -N, nor in huge (padded2.c), where it saves DS.
   Invented, of no program. */
int seen;
void bump(void) { seen++; }
int pick1(int c)
{
    switch (c) { case 1: return 4; case 2: return 9; case 3: return seen; case 4: return 1;
    case 5: return 12; }
    return 0;
}
void bump2(char c) { seen = c; }
int pick2(int c)
{
    switch (c) { case 3: return 4; case 4: return 9; case 5: return seen; case 6: return 1;
    case 7: return 12; }
    return 7;
}
void bump3(void) { seen = 3; }
int pick3(char c)
{
    switch (c) { case 'a': return 4; case 'b': return 9; case 'c': seen = c; case 'd': return 1;
    case 'e': return 12; }
    return 7;
}
