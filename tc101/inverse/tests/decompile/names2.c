/* opts: -mm -p -O -Z -G */
/* names under -p: a cdecl name and a pascal one that differ in the underscore and the case only,
   cdecl names in capitals, and a pascal one that in small letters is a keyword */
extern int cdecl count;
extern int COUNT;
extern int cdecl Total;
extern int cdecl TOTAL;
extern int total;
extern void cdecl LOG(char *text, ...);
extern void log(int level);
extern void Double(int n);

void tally(int n)
{
    count = COUNT + n;
    Total = TOTAL - total;
}

void tell(int n)
{
    LOG("n %d", n);
    log(n);
    Double(count);
}

void cdecl Tell(int n)
{
    tell(n + 1);
    Tell(COUNT);
}
